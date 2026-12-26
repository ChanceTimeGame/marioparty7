#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"

/*
 * m707: 8-player minigame. Each controller is shared by two players (a pair), and the
 * pairs form 4 teams (GwPlayerConf[].grp). Each team grabs items from lids that open on the
 * stage and throws them; the team with the largest count wins (see fn_1_79C).
 */

/* Sound request queue entry; lbl_1_bss_C holds 11 of them, entry i plays SE 0x514 + i. */
typedef struct M707Se_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ f32 x[3];
    /* 0x10 */ f32 y[3];
    /* 0x1C */ s32 seNo;
} M707SE; /* size 0x20 */

/* Camera (one per team view). */
typedef struct M707Cam_s {
    /* 0x00 */ s32 id;
    /* 0x04 */ f32 fov;
    /* 0x08 */ f32 near;
    /* 0x0C */ f32 far;
    /* 0x10 */ f32 aspect;
    /* 0x14 */ f32 vx;
    /* 0x18 */ f32 vy;
    /* 0x1C */ f32 vw;
    /* 0x20 */ f32 vh;
    /* 0x24 */ f32 vnear;
    /* 0x28 */ f32 vfar;
    /* 0x2C */ Vec center;
    /* 0x38 */ Vec rot;
    /* 0x44 */ f32 zoom;
} M707CAM; /* size 0x48 */

typedef struct M707CamWork_s {
    /* 0x00 */ M707CAM *cam;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
} M707CAMWORK; /* size 8 */

typedef struct M707CamPreset_s {
    /* 0x00 */ Vec center;
    /* 0x0C */ Vec rot;
    /* 0x18 */ f32 zoom;
} M707CAMPRESET;

/* Stage gate (2 of them: the model set and its linked copy), each with 4 per-camera links. */
typedef struct M707Gate_s {
    /* 0x00 */ s16 base;
    /* 0x02 */ s16 link[4];
    /* 0x0A */ s16 mdlA;
    /* 0x0C */ s16 mdlC;
    /* 0x0E */ s16 mdlE;
    /* 0x10 */ s16 mdl10;
    /* 0x12 */ s16 mdl12;
    /* 0x14 */ s16 mdl14;
    /* 0x16 */ s16 mdl16;
    /* 0x18 */ s16 mdl18;
    /* 0x1A */ s16 mdl1A;
    /* 0x1C */ s32 state;
    /* 0x20 */ s32 camState[4];
} M707GATE; /* size 0x30 */

/* Lid / item model state machine (fn_1_3028). Also used for the per-team lid copies. */
typedef struct M707Door_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ s16 timer;
    /* 0x04 */ s16 max;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ Vec pos;
    /* 0x14 */ Mtx mtx;
    /* 0x44 */ s32 side;
    /* 0x48 */ s32 state;
    /* 0x4C */ Vec rot;
    /* 0x58 */ s16 unk58;
    /* 0x5A */ s16 unk5A;
    /* 0x5C */ s32 flag;
} M707DOOR; /* size 0x60 */

typedef struct M707Player_s M707PLAYER;

/* Per-player work (8 of them), attached to the player objects. */
struct M707Player_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 partner;
    /* 0x08 */ s32 charNo;
    /* 0x0C */ s32 team;
    /* 0x10 */ s32 padNo;
    /* 0x14 */ s32 btnMask;
    /* 0x18 */ s16 model;
    /* 0x1C */ s16 *mot;
    /* 0x20 */ s16 curMot;
    /* 0x22 */ s16 slot;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s16 timer;
    /* 0x3E */ s16 max;
    /* 0x40 */ s32 score;
    /* 0x44 */ s32 side;
    /* 0x48 */ s32 grabReady;
    /* 0x4C */ s32 holding;
    /* 0x50 */ M707DOOR *item;
    /* 0x54 */ s32 iscom;
    /* 0x58 */ s32 dif;
    /* 0x5C */ s16 comTimer;
    /* 0x5E */ s16 comMax;
    /* 0x60 */ f32 comProb;
    /* 0x64 */ s32 comActive;
    /* 0x68 */ s32 comSide;
    /* 0x6C */ s32 state;
    /* 0x70 */ s16 light;
    /* 0x72 */ GXColor lightCol;
    /* 0x78 */ s32 flash;
    /* 0x7C */ s16 flashTime;
    /* 0x7E */ s16 flashMax;
}; /* size 0x80 */

/* Team work (4 of them). */
typedef struct M707Team_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s32 phase;
    /* 0x08 */ M707PLAYER *member[2];
    /* 0x10 */ M707DOOR *item;
    /* 0x14 */ s32 idx;
    /* 0x18 */ s32 spawnA;
    /* 0x1C */ s32 spawnB;
} M707TEAM; /* size 0x20 */

#define M707_PAN(x) (0.5 + (64.0f + 63.0f * (0.25f * ((x) / 440.0f))))

/* Queue one sound request on entry idx (at most 3 pending). */
#define M707_SE_PUSH(idx)                                      \
    do {                                                       \
        if (lbl_1_bss_C[idx].count < 3) {                      \
            lbl_1_bss_C[idx].x[lbl_1_bss_C[idx].count] = 0.0f; \
            lbl_1_bss_C[idx].y[lbl_1_bss_C[idx].count] = 0.0f; \
            lbl_1_bss_C[idx].count++;                          \
        }                                                      \
    } while (0)

void fn_1_A0(OMOBJ *obj);
void fn_1_3C8(s16 mode, s16 frame);
void fn_1_5F0(s16 mode, s16 frame);
void fn_1_660(s16 mode, s16 frame);
void fn_1_6A0(s16 mode, s16 frame);
void fn_1_74C(s16 mode, s16 frame);
void fn_1_750(s16 mode, s16 frame);
void fn_1_79C(s16 mode, s16 frame);
void fn_1_C10(s16 mode, s16 frame);
void fn_1_FAC(s16 mode, s16 frame);
void fn_1_FDC(s16 mode, s16 frame);
void fn_1_1014(s32 view);
void fn_1_114C(void);
void fn_1_1448(void);
void fn_1_186C(void);
s32 fn_1_18AC(void);
void fn_1_18BC(OMOBJ *obj);
void fn_1_21A8(OMOBJ *obj);
void fn_1_2344(void);
void fn_1_2588(s32 gate, s32 state);
void fn_1_25B8(void);
void fn_1_2974(s32 gate, s32 cam, s32 state);
void fn_1_29AC(void);
void fn_1_2BB4(u32 *flags);
void fn_1_2E98(Vec *out);
s32 fn_1_2F10(void);
s16 fn_1_2F38(s16 model);
void fn_1_301C(OMOBJ *obj);
void fn_1_3028(M707DOOR *door);
void fn_1_39A0(M707DOOR *door, s32 state);
void fn_1_3A14(M707DOOR *door, Mtx mtx);
void fn_1_3ACC(void);
void fn_1_3C88(M707DOOR *door, s32 flag);
void fn_1_3D08(M707PLAYER *player);
void fn_1_45AC(M707PLAYER *player, s32 state);
void fn_1_45D8(OMOBJ *obj);
void fn_1_4A1C(OMOBJ *obj);
void fn_1_4AD8(OMOBJ *obj);
void fn_1_4CA0(OMOBJ *obj);
void fn_1_4EB4(void);
void fn_1_5018(M707PLAYER *player, M707DOOR *door);
void fn_1_5094(M707PLAYER *player);
void fn_1_52B4(M707PLAYER *player, s32 side);
void fn_1_535C(M707PLAYER *player);
void fn_1_5368(M707PLAYER *player, s32 on);
void fn_1_5540(OMOBJ *obj);
void fn_1_56C8(OMOBJ *obj);
void fn_1_5A7C(OMOBJ *obj);
void fn_1_5E70(void);

/* Data */
f32 lbl_1_data_0[4][2] = { { 47.0f, 60.0f }, { 530.0f, 60.0f }, { 47.0f, 262.0f }, { 530.0f, 262.0f } };
s32 lbl_1_data_20 = -1;
MGSEQPARAM lbl_1_data_24 = { 30, MGTIMER_POS_TOP, fn_1_3C8, fn_1_5F0, fn_1_660, fn_1_74C, fn_1_750, fn_1_79C, fn_1_C10, fn_1_FAC, fn_1_FDC };
s32 lbl_1_data_4C = 0;
M707CAMPRESET lbl_1_data_50[1] = { { { 0.0f, 120.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 500.0f } };
s32 lbl_1_data_6C = 0;
char lbl_1_data_70[16] = "mg707-mark";
Vec lbl_1_data_80[1] = { { 0.0f, 0.0f, 0.0f } };
Vec lbl_1_data_8C[2] = { { -270.0f, 500.0f, -100.0f }, { 270.0f, 500.0f, -100.0f } };
Vec lbl_1_data_A4[2] = { { -270.0f, 210.0f, -130.0f }, { 270.0f, 210.0f, -130.0f } };
f32 lbl_1_data_BC = 70.0f;

/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_200[4];
OMOBJ *lbl_1_bss_1E0[8];
OMOBJ *lbl_1_bss_1D8;
OMOBJ *lbl_1_bss_1D0;
s16 lbl_1_bss_1CC;
Vec lbl_1_bss_1C0;
OMOBJ *lbl_1_bss_1B8;
s32 lbl_1_bss_1B4;
s32 lbl_1_bss_1B0;
s16 lbl_1_bss_1A8[4];
MGSCORE *lbl_1_bss_198[4];
s32 lbl_1_bss_178[8];
s32 lbl_1_bss_174;
HUPROCESS *lbl_1_bss_170;
OMOBJ *lbl_1_bss_16C;
M707SE lbl_1_bss_C[11];
s32 lbl_1_bss_8;
s32 lbl_1_bss_0;

static s32 M707VolClamp(s32 vol)
{
    if (vol < 0) {
        return 0;
    }
    return vol >= 127 ? 127 : vol;
}

/* Per-frame sound player: pops one pending request from each queue entry. */
void fn_1_A0(OMOBJ *obj)
{
    s32 i;
    s32 seNo;
    s32 vol;

    for (i = 0; i < 11; i++) {
        s32 seTbl[11] = { 0x514, 0x515, 0x516, 0x517, 0x518, 0x519, 0x51A, 0x51B, 0x51C, 0x51D, 0x51E };
        if (lbl_1_bss_C[i].count > 3) {
            lbl_1_bss_C[i].count = 3;
        }
        if (lbl_1_bss_C[i].count > 0) {
            if (seTbl[i] != -1) {
                seNo = HuAudFXPlay(seTbl[i]);
                lbl_1_bss_C[i].seNo = seNo;
                HuAudFXPanning(seNo, M707_PAN(lbl_1_bss_C[i].x[lbl_1_bss_C[i].count - 1]));
                vol = 107;
                vol = M707VolClamp(vol);
                HuAudFXVolSet(seNo, vol);
            }
            lbl_1_bss_C[i].count--;
        }
    }
}

#pragma dont_inline on

void ObjectSetup(void)
{
    lbl_1_bss_170 = omInitObjMan(200, 0x2000);
    omGameSysInit(lbl_1_bss_170);
    fn_1_4EB4();
    fn_1_2344();
    fn_1_3ACC();
    fn_1_114C();
    fn_1_5E70();
    lbl_1_bss_16C = omAddObjEx(lbl_1_bss_170, 0x69, 0, 0, -1, fn_1_A0);
    MgSeqCreate(&lbl_1_data_24);
    MgSeqModeHookAdd(4, fn_1_6A0);
    frandom(OSGetTime() & 0xFFFFFFFF);
}

/* Unused: collect the 8 player work pointers. */
void fn_1_380(M707PLAYER **out)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        out[i] = lbl_1_bss_1E0[i]->data;
    }
}

/* Mode 1: create the score boxes and score counters (one per team). */
void fn_1_3C8(s16 mode, s16 frame)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_178[i] = 0;
    }
    lbl_1_bss_174 = 0;
    fn_1_1014(0);
    for (i = 0; i < 4; i++) {
        lbl_1_bss_1A8[i] = MgScoreBoxCreate(60, 48);
        MgScoreBoxPosSet(lbl_1_bss_1A8[i], lbl_1_data_0[i][0], lbl_1_data_0[i][1]);
        MgScoreBoxCharColorSet(lbl_1_bss_1A8[i], i);
        MgScoreBoxTPLvlSet(lbl_1_bss_1A8[i], 1.0f);
        MgScoreBoxDispSet(lbl_1_bss_1A8[i], 0);
        lbl_1_bss_198[i] = MgScoreCreate(0xBA001A, -1, 1);
        MgScoreDigitNumSet(lbl_1_bss_198[i], 2);
        MgScorePosSet(lbl_1_bss_198[i], lbl_1_data_0[i][0] - 10.0f, lbl_1_data_0[i][1]);
        MgScoreColorSet(lbl_1_bss_198[i], 0xFF, 0xD8, 0x15);
        MgScoreValueIntSet(lbl_1_bss_198[i], 0);
        MgScoreDispOff(lbl_1_bss_198[i]);
    }
    MgSeqModeNext();
}

/* Mode 2: intro. Opens the gate, then runs the camera transition. */
void fn_1_5F0(s16 mode, s16 frame)
{
    if (frame == 0) {
        fn_1_2588(0, 1);
    }
    if (frame == 150) {
        fn_1_186C();
    }
    else if (frame > 150) {
        if (fn_1_18AC()) {
            MgSeqModeNext();
        }
    }
}

/* Mode 3: BGM start. */
void fn_1_660(s16 mode, s16 frame)
{
    if (frame == 0) {
        lbl_1_data_20 = HuAudBGMPlay(0x35);
    }
}

/* Mode hook for mode 4: show the score boxes. */
void fn_1_6A0(s16 mode, s16 frame)
{
    MgScoreBoxDispSet(lbl_1_bss_1A8[0], 1);
    MgScoreBoxDispSet(lbl_1_bss_1A8[1], 1);
    MgScoreBoxDispSet(lbl_1_bss_1A8[2], 1);
    MgScoreBoxDispSet(lbl_1_bss_1A8[3], 1);
    MgScoreDispOn(lbl_1_bss_198[0]);
    MgScoreDispOn(lbl_1_bss_198[1]);
    MgScoreDispOn(lbl_1_bss_198[2]);
    MgScoreDispOn(lbl_1_bss_198[3]);
}

/* Mode 4: nothing. */
void fn_1_74C(s16 mode, s16 frame) { }

/* Mode 5 is the timed play phase (no sequence function). This is mode 6: close the gate, fade BGM. */
void fn_1_750(s16 mode, s16 frame)
{
    if (frame == 0) {
        fn_1_2588(0, 3);
        HuAudSStreamFadeOut(lbl_1_data_20, 1000);
    }
}

/*
 * Mode 7: decide the winning teams. The teams with the highest score win; if every team
 * (or none) ties for the top, nobody does. Winners go to MgSeq8PWinSet and get 10 in
 * GwPlayer +0x32 (skipped in practice mode).
 */
#pragma dont_inline reset

void fn_1_79C(s16 mode, s16 frame)
{
    M707PLAYER *players[8];
    s32 i;
    s32 j;
    s32 max;

    for (i = 0; i < 8; i++) {
        players[i] = lbl_1_bss_1E0[i]->data;
    }
    if (frame == 0) {
        max = -1;
        for (j = 0; j < 8; j++) {
            if (max < players[j]->score) {
                max = players[j]->score;
            }
        }
        for (j = 0; j < 8; j++) {
            if (max != -1 && max == players[j]->score && lbl_1_bss_178[players[j]->no] == 0) {
                lbl_1_bss_178[players[j]->no] = 1;
                lbl_1_bss_178[players[j]->partner] = 1;
                lbl_1_bss_174 += 2;
            }
        }
        if (lbl_1_bss_174 == 8 || lbl_1_bss_174 == 0) {
            MgSeqWinSet(-1, -1, -1, -1);
            for (j = 0; j < 8; j++) {
                lbl_1_bss_178[j] = 0;
            }
        }
        else {
            s16 win[6] = { -1, -1, -1, -1, -1, -1 };
            s16 slot[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
            s32 cnt2;
            s32 cnt = 0;
            s32 p;
            for (j = 0; j < 8; j++) {
                if (lbl_1_bss_178[players[j]->no] != 0) {
                    slot[GwPlayerConf[players[j]->no].grp * 2 + ((players[j]->no < players[j]->partner) ? 0 : 1)] = players[j]->charNo;
                    cnt++;
                    p = players[j]->no;
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[p].mgCoinBonus = 10;
                    }
                }
            }
            for (j = 0, cnt2 = 0; j < 8; j++) {
                if (slot[j] != -1) {
                    win[cnt2++] = slot[j];
                }
            }
            switch (lbl_1_bss_174) {
                case 2:
                    MgSeq8PWinSet(win[0], win[1], -1, -1, -1, -1, -1, -1);
                    break;
                case 4:
                    MgSeq8PWinSet(win[0], win[1], win[2], win[3], -1, -1, -1, -1);
                    break;
                case 6:
                    MgSeq8PWinSet(win[0], win[1], win[2], win[3], win[4], win[5], -1, -1);
                    break;
            }
        }
    }
    else if (frame == 60) {
        MgSeqModeNext();
    }
}

#pragma dont_inline on

/* Mode 8: result poses. */
void fn_1_C10(s16 mode, s16 frame)
{
    M707PLAYER *players[8];
    M707TEAM *team;
    M707DOOR *item;
    s32 i;
    s32 j;
    s32 k;

    for (k = 0; k < 8; k++) {
        players[k] = lbl_1_bss_1E0[k]->data;
    }
    if (frame == 0) {
        fn_1_2BB4((u32 *)lbl_1_bss_178);
        M707_SE_PUSH(9);
        for (i = 0; i < 8; i++) {
            if (lbl_1_bss_178[i] == 0) {
                team = lbl_1_bss_200[players[i]->team]->data;
                for (j = 0; j < 8; j++) {
                    item = &team->item[j];
                    fn_1_3C88(item, 0);
                }
                fn_1_535C(players[i]);
            }
        }
        if (lbl_1_bss_174 == 8 || lbl_1_bss_174 == 0) {
            if (lbl_1_bss_C[0].seNo != -1) {
                HuAudFXStop(lbl_1_bss_C[0].seNo);
            }
            for (i = 0; i < 8; i++) {
                CharMotionShiftSet(players[i]->charNo, players[i]->mot[7], 0.0f, 4.0f, 0);
                players[i]->curMot = players[i]->mot[7];
            }
        }
        else {
            for (i = 0; i < 8; i++) {
                if (lbl_1_bss_178[players[i]->no] != 0) {
                    CharModelVoiceFlagSet(players[i]->charNo, 1);
                    CharMotionShiftSet(players[i]->charNo, players[i]->mot[6], 0.0f, 4.0f, 0);
                    players[i]->curMot = players[i]->mot[6];
                }
                else {
                    CharMotionShiftSet(players[i]->charNo, players[i]->mot[7], 0.0f, 4.0f, 0);
                    players[i]->curMot = players[i]->mot[7];
                }
            }
        }
    }
}

/* Mode 9: wait one second. */
void fn_1_FAC(s16 mode, s16 frame)
{
    if (frame >= 60) {
        MgSeqModeNext();
    }
}

/* Mode 10: leave the minigame. */
void fn_1_FDC(s16 mode, s16 frame)
{
    MgSeqModeNext();
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

/* Load a camera preset into the 4 per-team cameras. */
void fn_1_1014(s32 view)
{
    M707CAMWORK *work = lbl_1_bss_1B8->data;
    s32 i;

    for (i = 0; i < 4; i++) {
        work->cam[i].zoom = CZoomM[i] = lbl_1_data_50[view].zoom;
        work->cam[i].center = CenterM[i] = lbl_1_data_50[view].center;
        work->cam[i].rot = CRotM[i] = lbl_1_data_50[view].rot;
    }
}

/* Create the 4 split-screen cameras. Only camera 0 starts with a viewport. */
void fn_1_114C(void)
{
    M707CAMWORK *work;
    M707CAM *cam;
    s32 i;

    lbl_1_bss_1B8 = omAddObjEx(lbl_1_bss_170, 0x7FDA, 0, 0, -1, omOutViewMulti);
    lbl_1_bss_1B8->work[0] = 4;
    lbl_1_bss_1B8->data = HuMemDirectMallocNum(HEAP_SYSTEM, 8, HU_MEMNUM_OVL);
    work = lbl_1_bss_1B8->data;
    work->cam = HuMemDirectMallocNum(HEAP_SYSTEM, 0x120, HU_MEMNUM_OVL);
    work->unk4 = work->unk6 = 0;
    work->cam[0].id = 1;
    work->cam[1].id = 2;
    work->cam[2].id = 4;
    work->cam[3].id = 8;
    for (i = 0; i < 4; i++) {
        cam = &work->cam[i];
        cam->fov = 45.0f;
        cam->near = 20.0f;
        cam->far = 25000.0f;
        cam->aspect = 1.2f;
        cam->center = CenterM[i];
        cam->rot = CRotM[i];
        cam->zoom = CZoomM[i];
        cam->vnear = 0.0f;
        cam->vfar = 1.0f;
        if (i == 0) {
            cam->vx = 0.0f;
            cam->vy = 0.0f;
            cam->vw = 640.0f;
            cam->vh = 480.0f;
        }
        else {
            cam->vx = 0.0f;
            cam->vy = 0.0f;
            cam->vw = 0.0f;
            cam->vh = 0.0f;
        }
        Hu3DCameraCreate(cam->id);
        Hu3DCameraPerspectiveSet(cam->id, cam->fov, cam->near, cam->far, cam->aspect);
        Hu3DCameraViewportSet(cam->id, cam->vx, cam->vy, cam->vw, cam->vh, cam->vnear, cam->vfar);
        Hu3DCameraScissorSet(cam->id, cam->vx, cam->vy, cam->vw, cam->vh);
    }
    lbl_1_bss_1B4 = 0;
}

/*
 * Camera transition process: tweens the 4 viewports from full screen into a 2x2 split over
 * 60 frames. Process functions restart after returning, so no loop is needed. Sets
 * lbl_1_bss_1B4 when done.
 */
void fn_1_1448(void)
{
    M707CAMWORK *work = lbl_1_bss_1B8->data;
    M707CAM *cam;
    f32 t;
    f32 w;
    f32 h;
    f32 rw;
    f32 rh;
    f32 fw;
    f32 fh;
    u32 hw;
    u32 hh;
    u32 rx;
    u32 ry;
    s32 i;

    if (lbl_1_bss_1B0 > 60) {
        lbl_1_bss_1B4 = 1;
        lbl_1_bss_1B0 = 0;
        HuPrcEnd();
        return;
    }
    t = lbl_1_bss_1B0 / 60.0f;
    w = 336.0f * t;
    h = 280.0f * t;
    rw = 640.0f - w;
    rh = 480.0f - h;
    fw = w + (1.0f - t) * rw;
    fh = h + (1.0f - t) * rh;
    for (i = 0; i < 4; i++) {
        cam = &work->cam[i];
        cam->vx = (i % 2 == 0) ? 0.0f : rw;
        cam->vy = (i < 2) ? 0.0f : rh;
        cam->vw = (i % 2 == 0) ? 640.0f * (1.0f - t) + w : w;
        cam->vh = (i < 2) ? 480.0f * (1.0f - t) + h : h;
        Hu3DCameraPerspectiveSet(cam->id, cam->fov, cam->near, cam->far, (f64)0.90000004f * fw / fh);
        Hu3DCameraViewportSet(cam->id, cam->vx, cam->vy, cam->vw, cam->vh, cam->vnear, cam->vfar);
        hw = 640.0f * t / 2.0f;
        hh = 480.0f * t / 2.0f;
        rx = 640 - hw;
        ry = 480 - hh;
        Hu3DCameraScissorSet(cam->id, (i % 2 == 0) ? 1 : rx + 1, (i < 2) ? 1 : ry + 1, (i % 2 == 0) ? rx - 2 : hw - 2,
            (i < 2) ? ry - 2 : hh - 2);
    }
    lbl_1_bss_1B4 = 0;
    lbl_1_bss_1B0++;
    HuPrcVSleep();
}

void fn_1_186C(void)
{
    HuPrcChildCreate(fn_1_1448, 0xF, 0x2000, 0, lbl_1_bss_170);
}

s32 fn_1_18AC(void)
{
    return lbl_1_bss_1B4;
}

/* Stage setup: creates the gate models, links one copy per camera and applies layers. */
void fn_1_18BC(OMOBJ *obj)
{
    M707GATE *g = lbl_1_bss_1D0->data;
    HSF_MATERIAL *mat;
    HSF_MATERIAL *mat2;
    Vec pos;
    Vec pos2;
    s32 i;
    s32 j;
    s32 j2;
    s32 cnt;
    s32 cnt2;

    g[0].base = Hu3DModelCreate(HuDataSelHeapReadNum(0x560008, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelShadowMapSet(g[0].base);
    Hu3DModelLayerSet(g[0].base, 0);
    Hu3DModelAttrSet(g[0].base, HU3D_MOTATTR_PAUSE);
    g[0].mdl14 = Hu3DModelCreate(HuDataSelHeapReadNum(0x560006, HU_MEMNUM_OVL, HEAP_DATA));
    g[0].mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0x560007, HU_MEMNUM_OVL, HEAP_DATA));
    g[0].mdlC = Hu3DModelCreate(HuDataSelHeapReadNum(0x560004, HU_MEMNUM_OVL, HEAP_DATA));
    g[0].mdlE = Hu3DModelCreate(HuDataSelHeapReadNum(0x56000B, HU_MEMNUM_OVL, HEAP_DATA));
    g[0].mdl10 = Hu3DModelCreate(HuDataSelHeapReadNum(0x560003, HU_MEMNUM_OVL, HEAP_DATA));
    g[0].mdl12 = Hu3DModelCreate(HuDataSelHeapReadNum(0x560005, HU_MEMNUM_OVL, HEAP_DATA));
    g[0].mdl16 = Hu3DModelCreate(HuDataSelHeapReadNum(0x560000, HU_MEMNUM_OVL, HEAP_DATA));
    g[0].mdl18 = Hu3DModelCreate(HuDataSelHeapReadNum(0x56000C, HU_MEMNUM_OVL, HEAP_DATA));
    g[0].mdl1A = Hu3DModelCreate(HuDataSelHeapReadNum(0x56000A, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DMotionTimeSet(g[0].mdl12, 248.0f);
    Hu3DModelLayerSet(g[0].mdl12, 0);
    Hu3DModelLayerSet(g[0].mdl1A, 0);
    Hu3DModelLayerSet(g[0].mdl14, 1);
    Hu3DModelLayerSet(g[0].mdlE, 2);
    Hu3DModelLayerSet(g[0].mdl10, 3);
    Hu3DModelLayerSet(g[0].mdlC, 4);
    Hu3DModelLayerSet(g[0].mdlA, 5);
    Hu3DModelLayerSet(g[0].mdl16, 6);
    Hu3DModelLayerSet(g[0].mdl18, 6);
    Hu3DModelAttrSet(g[0].mdlC, 2);
    Hu3DModelAttrSet(g[0].mdlC, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(g[0].mdlE, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(g[0].mdl10, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(g[0].mdl14, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(g[0].mdlA, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrSet(g[0].mdl12, HU3D_MOTATTR_LOOP);
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            g[0].link[i] = Hu3DModelCreate(HuDataSelHeapReadNum(0x560009, HU_MEMNUM_OVL, HEAP_DATA));
        }
        else {
            g[0].link[i] = Hu3DModelLink(g[0].link[0]);
        }
        Hu3DModelCameraSet(g[0].link[i], 1 << i);
        Hu3DModelAttrSet(g[0].link[i], HU3D_MOTATTR_PAUSE);
    }
    Hu3DModelPosGet(g[0].mdl16, &pos);
    pos.y = 106.0f;
    Hu3DModelPosSetV(g[0].mdl16, &pos);
    fn_1_2E98(&pos);
    Hu3DModelPosSetV(g[0].mdl18, &pos);
    Hu3DModelCameraSet(g[0].base, 0xF);
    Hu3DModelCameraSet(g[0].mdl14, 0xF);
    Hu3DModelCameraSet(g[0].mdlC, 0xF);
    Hu3DModelCameraSet(g[0].mdlE, 0xF);
    Hu3DModelCameraSet(g[0].mdl10, 0xF);
    Hu3DModelCameraSet(g[0].mdl12, 0xF);
    Hu3DModelCameraSet(g[0].mdl16, 0xF);
    Hu3DModelCameraSet(g[0].mdl18, 0xF);
    g[1].base = Hu3DModelLink(g[0].base);
    Hu3DModelAttrSet(g[1].base, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].base, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(g[1].base, 0.0f);
    Hu3DModelShadowMapSet(g[1].base);
    g[1].mdl14 = Hu3DModelLink(g[0].mdl14);
    g[1].mdlA = Hu3DModelLink(g[0].mdlA);
    g[1].mdlC = Hu3DModelLink(g[0].mdlC);
    g[1].mdlE = Hu3DModelLink(g[0].mdlE);
    g[1].mdl10 = Hu3DModelLink(g[0].mdl10);
    g[1].mdl12 = Hu3DModelLink(g[0].mdl12);
    g[1].mdl16 = Hu3DModelLink(g[0].mdl16);
    g[1].mdl1A = Hu3DModelCreate(HuDataSelHeapReadNum(0x56000A, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(g[1].mdl14, 0);
    Hu3DModelLayerSet(g[1].mdl12, 0);
    Hu3DModelLayerSet(g[1].mdl1A, 0);
    Hu3DModelLayerSet(g[1].mdl10, 3);
    Hu3DModelLayerSet(g[1].mdlC, 4);
    Hu3DModelLayerSet(g[1].mdlE, 2);
    Hu3DModelLayerSet(g[1].mdlA, 5);
    Hu3DModelLayerSet(g[1].mdl16, 6);
    mat = Hu3DData[g[1].mdl16].hsf->material;
    cnt = Hu3DData[g[1].mdl16].hsf->materialNum;
    j = 0;
    while (j < cnt) {
        mat->vtxMode = 1;
        j++;
        mat++;
    }
    Hu3DModelAttrSet(g[1].mdl14, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(g[1].mdlA, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(g[1].mdl12, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(g[1].mdlC, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(g[1].mdlE, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(g[1].mdl10, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(g[1].mdl16, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdl14, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(g[1].mdlA, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(g[1].mdl12, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(g[1].mdlC, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(g[1].mdlE, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(g[1].mdl10, HU3D_MOTATTR_LOOP);
    Hu3DModelAttrReset(g[1].mdl16, HU3D_MOTATTR_LOOP);
    Hu3DMotionTimeSet(g[1].mdl14, 240.0f);
    Hu3DMotionTimeSet(g[1].mdlA, 240.0f);
    Hu3DMotionTimeSet(g[1].mdl12, 320.0f);
    Hu3DMotionTimeSet(g[1].mdlC, 14.0f);
    Hu3DMotionTimeSet(g[1].mdlE, 14.0f);
    Hu3DMotionTimeSet(g[1].mdl10, 240.0f);
    Hu3DMotionTimeSet(g[1].mdl16, 82.0f);
    for (i = 0; i < 4; i++) {
        if (i == 0) {
            g[1].link[i] = Hu3DModelLink(g[0].link[0]);
        }
        else {
            g[1].link[i] = Hu3DModelLink(g[1].link[0]);
        }
        Hu3DModelCameraSet(g[1].link[i], 1 << i);
        Hu3DMotionTimeSet(g[1].link[i], 42.0f);
        Hu3DModelAttrSet(g[1].link[i], 1);
        Hu3DModelAttrSet(g[1].link[i], HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(g[1].link[i], HU3D_MOTATTR_LOOP);
        fn_1_2974(1, i, 0);
        mat2 = Hu3DData[g[1].link[i]].hsf->material;
        cnt2 = Hu3DData[g[1].link[i]].hsf->materialNum;
        j2 = 0;
        while (j2 < cnt2) {
            mat2->vtxMode = 1;
            j2++;
            mat2++;
        }
    }
    Hu3DModelPosGet(g[1].mdl16, &pos2);
    pos2.y = 106.0f;
    Hu3DModelPosSetV(g[1].mdl16, &pos2);
    Hu3DModelAttrSet(g[1].base, 1);
    Hu3DModelAttrSet(g[1].mdl14, 1);
    Hu3DModelAttrSet(g[1].mdlA, 1);
    Hu3DModelAttrSet(g[1].mdlC, 1);
    Hu3DModelAttrSet(g[1].mdlE, 1);
    Hu3DModelAttrSet(g[1].mdl10, 1);
    Hu3DModelAttrSet(g[1].mdl12, 1);
    Hu3DModelAttrSet(g[1].mdl16, 1);
    Hu3DModelAttrSet(g[1].mdl1A, 1);
    g[0].state = 0;
    g[1].state = 3;
    M707_SE_PUSH(0);
    obj->objFunc = fn_1_21A8;
}

/* Loop the gate animations. */
void fn_1_21A8(OMOBJ *obj)
{
    M707GATE *g = obj->data;
    M707GATE *gate;
    s32 i;

    fn_1_25B8();
    fn_1_29AC();
    for (i = 0; i < 4; i++) {
        gate = g;
        if (Hu3DMotionTimeGet(gate->mdl14) >= 240.0f) {
            Hu3DMotionTimeSet(gate->mdl14, 0.0f);
        }
        if (Hu3DMotionTimeGet(gate->mdlA) >= 240.0f) {
            Hu3DMotionTimeSet(gate->mdlA, 0.0f);
        }
        if (Hu3DMotionTimeGet(gate->mdl12) >= 320.0f) {
            Hu3DMotionTimeSet(gate->mdl12, 0.0f);
        }
        if (Hu3DMotionTimeGet(gate->mdlC) >= 14.0f) {
            Hu3DMotionTimeSet(gate->mdlC, 0.0f);
        }
        if (Hu3DMotionTimeGet(gate->mdlE) >= 14.0f) {
            Hu3DMotionTimeSet(gate->mdlE, 0.0f);
        }
        if (Hu3DMotionTimeGet(gate->mdl10) >= 240.0f) {
            Hu3DMotionTimeSet(gate->mdl10, 0.0f);
        }
    }
}

/* Stage object, lights and shadow. */
void fn_1_2344(void)
{
    lbl_1_bss_1D0 = omAddObjEx(lbl_1_bss_170, 0x66, 0, 0, -1, fn_1_18BC);
    lbl_1_bss_1D0->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x60, HU_MEMNUM_OVL);
    {
        Vec lightPos = { 0.0f, 1000.0f, 1000.0f };
        Vec lightAim = { 0.0f, -1.0f, -1.0f };
        Hu3DLighInit();
        lbl_1_bss_1CC = Hu3DGLightCreate(0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0, 0, 0);
        Hu3DGLightPosAimSetV(lbl_1_bss_1CC, &lightPos, &lightAim);
    }
    Hu3DGLightStaticSet(lbl_1_bss_1CC, 1);
    Hu3DGLightInfinitytSet(lbl_1_bss_1CC);
    Hu3DGLightColorSet(lbl_1_bss_1CC, 0xC0, 0xC0, 0xC0, 0xFF);
    {
        Vec shadowPos;
        Vec up;
        Vec target;

        shadowPos.x = 0.0f;
        shadowPos.y = 10000.0f;
        shadowPos.z = 0.0f;
        up.x = 0.0f;
        up.y = 1.0f;
        up.z = 0.0f;
        target.x = 0.0f;
        target.y = 0.0f;
        target.z = 5.0f;
        Hu3DShadowMultiCreate(8.0f, 5000.0f, 13000.0f, 0xF);
        Hu3DShadowMultiPosSet(&shadowPos, &up, &target, 0xF);
    }
}

#pragma dont_inline reset
void fn_1_2588(s32 gate, s32 state)
{
    M707GATE *g = lbl_1_bss_1D0->data;

    g[gate].state = state;
}
#pragma dont_inline on

/* Gate state machine: 0 closed, 1 opening, 2 open loop, 3 closing, 4 closed (end). */
void fn_1_25B8(void)
{
    M707GATE *g = lbl_1_bss_1D0->data;
    s16 a;
    s16 b;
    f32 max;
    Vec pos;
    s32 i;

    fn_1_2E98(&pos);
    Hu3DModelPosSetV(g[0].mdl18, &pos);
    for (i = 0; i < 2; i++) {
        a = g[i].mdl16;
        b = g[i].mdl18;
        switch (g[i].state) {
            case 0:
                Hu3DMotionTimeSet(a, 0.0f);
                Hu3DModelAttrSet(a, HU3D_MOTATTR_PAUSE);
                if (i == 0) {
                    Hu3DMotionTimeSet(b, 0.0f);
                    Hu3DModelAttrSet(b, HU3D_MOTATTR_PAUSE);
                }
                break;
            case 1:
                Hu3DModelAttrReset(a, HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrSet(a, HU3D_MOTATTR_LOOP);
                if (i == 0) {
                    Hu3DModelAttrReset(b, HU3D_MOTATTR_PAUSE);
                    Hu3DModelAttrSet(b, HU3D_MOTATTR_LOOP);
                }
                if (Hu3DMotionTimeGet(a) >= 30.0f) {
                    g[i].state = 2;
                }
                break;
            case 2:
                if (Hu3DMotionTimeGet(a) >= 44.0f) {
                    Hu3DMotionTimeSet(a, 30.0f);
                }
                if (i == 0) {
                    if (Hu3DMotionTimeGet(b) >= 152.0f) {
                        Hu3DMotionTimeSet(b, 30.0f);
                    }
                }
                break;
            case 3:
                if (Hu3DMotionTimeGet(a) >= 82.0f) {
                    Hu3DMotionTimeSet(a, 84.0f);
                    Hu3DModelAttrSet(a, HU3D_MOTATTR_PAUSE);
                }
                if (i == 0) {
                    if (Hu3DMotionTimeGet(b) >= 188.0f) {
                        Hu3DMotionTimeSet(b, Hu3DMotionMaxTimeGet(b));
                        Hu3DModelAttrSet(b, HU3D_MOTATTR_PAUSE);
                    }
                    else if (Hu3DMotionTimeGet(b) < 152.0f) {
                        Hu3DMotionTimeSet(b, 152.0f);
                        Hu3DModelAttrReset(b, HU3D_MOTATTR_LOOP);
                    }
                }
                break;
            case 4:
                max = Hu3DMotionMaxTimeGet(a);
                if (Hu3DMotionTimeGet(a) >= max) {
                    Hu3DMotionTimeSet(a, Hu3DMotionMaxTimeGet(a));
                    Hu3DModelAttrSet(a, HU3D_MOTATTR_PAUSE);
                    Hu3DModelAttrReset(a, HU3D_MOTATTR_LOOP);
                }
                else {
                    Hu3DModelAttrReset(a, HU3D_MOTATTR_PAUSE);
                }
                if (i == 0) {
                    max = Hu3DMotionMaxTimeGet(b);
                    if (Hu3DMotionTimeGet(b) >= max) {
                        Hu3DMotionTimeSet(b, Hu3DMotionMaxTimeGet(b));
                        Hu3DModelAttrSet(b, HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrReset(b, HU3D_MOTATTR_LOOP);
                    }
                    else {
                        Hu3DModelAttrReset(b, HU3D_MOTATTR_PAUSE);
                    }
                }
                break;
        }
    }
}

#pragma dont_inline reset
void fn_1_2974(s32 gate, s32 cam, s32 state)
{
    M707GATE *g = lbl_1_bss_1D0->data;

    g[gate].camState[cam] = state;
}
#pragma dont_inline on

/* Per-camera link state machine: 0 idle, 1 start, 2 playing, 3 close. */
void fn_1_29AC(void)
{
    M707GATE *g = lbl_1_bss_1D0->data;
    s16 mdl;
    f32 max;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 4; j++) {
            mdl = g[i].link[j];
            switch (g[i].camState[j]) {
                case 0:
                    Hu3DMotionTimeSet(mdl, 0.0f);
                    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
                    break;
                case 1:
                    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
                    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
                    g[i].camState[j] = 2;
                    break;
                case 2:
                    if (Hu3DMotionTimeGet(mdl) >= 42.0f) {
                        g[i].camState[j] = 0;
                    }
                    break;
                case 3:
                    max = Hu3DMotionMaxTimeGet(mdl);
                    if (Hu3DMotionTimeGet(mdl) >= max) {
                        Hu3DMotionTimeSet(mdl, Hu3DMotionMaxTimeGet(mdl));
                        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
                        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
                    }
                    else {
                        if (Hu3DMotionTimeGet(mdl) < 42.0f) {
                            Hu3DMotionTimeSet(mdl, 42.0f);
                        }
                        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
                    }
                    break;
            }
        }
    }
}

/*
 * Result: show only the cameras of teams that did not win. flags[i] is nonzero for winning
 * players; their team bits (GwPlayerConf[].grp) go to winMask, the rest to loseMask.
 */
#pragma dont_inline reset
void fn_1_2BB4(u32 *flags)
{
    M707GATE *g;
    u16 winMask = 0;
    u16 loseMask = 0;
    s32 i;

    g = lbl_1_bss_1D0->data;
    for (i = 0; i < 8; i++) {
        if (flags[i] != 0) {
            winMask |= 1 << GwPlayerConf[i].grp;
        }
    }
    loseMask = ~winMask & 0xF;
    fn_1_2588(1, 4);
    for (i = 0; i < 4; i++) {
        if (loseMask & (1 << i)) {
            Hu3DModelAttrSet(g[0].link[i], 1);
            Hu3DModelAttrReset(g[1].link[i], 1);
            fn_1_2974(1, i, 3);
        }
    }
    Hu3DModelAttrReset(g[1].base, 1);
    Hu3DModelAttrReset(g[1].mdl14, 1);
    Hu3DModelAttrReset(g[1].mdlA, 1);
    Hu3DModelAttrReset(g[1].mdlC, 1);
    Hu3DModelAttrReset(g[1].mdlE, 1);
    Hu3DModelAttrReset(g[1].mdl10, 1);
    Hu3DModelAttrReset(g[1].mdl12, 1);
    Hu3DModelAttrReset(g[1].mdl16, 1);
    Hu3DModelAttrReset(g[1].mdl1A, 1);
    Hu3DModelAttrReset(g[1].base, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdl14, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdlA, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdlC, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdlE, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdl10, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdl12, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdl16, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(g[1].mdl1A, HU3D_MOTATTR_PAUSE);
    Hu3DModelCameraSet(g[0].base, winMask);
    Hu3DModelCameraSet(g[0].mdl14, winMask);
    Hu3DModelCameraSet(g[0].mdlA, winMask);
    Hu3DModelCameraSet(g[0].mdlC, winMask);
    Hu3DModelCameraSet(g[0].mdlE, winMask);
    Hu3DModelCameraSet(g[0].mdl10, winMask);
    Hu3DModelCameraSet(g[0].mdl12, winMask);
    Hu3DModelCameraSet(g[0].mdl16, winMask);
    Hu3DModelCameraSet(g[1].base, loseMask);
    Hu3DModelCameraSet(g[1].mdl14, loseMask);
    Hu3DModelCameraSet(g[1].mdlA, loseMask);
    Hu3DModelCameraSet(g[1].mdlC, loseMask);
    Hu3DModelCameraSet(g[1].mdlE, loseMask);
    Hu3DModelCameraSet(g[1].mdl10, loseMask);
    Hu3DModelCameraSet(g[1].mdl12, loseMask);
    Hu3DModelCameraSet(g[1].mdl16, loseMask);
}
#pragma dont_inline on

/* Position of the "mg707-mark" object of the gate model. */
void fn_1_2E98(Vec *out)
{
    M707GATE *g = lbl_1_bss_1D0->data;

    Hu3DModelObjPosGet(g->mdl16, lbl_1_data_70, &lbl_1_bss_1C0);
    *out = lbl_1_bss_1C0;
}

s32 fn_1_2F10(void)
{
    M707GATE *g = lbl_1_bss_1D0->data;

    return g->state;
}

/* Create a static infinite light on a model. */
s16 fn_1_2F38(s16 model)
{
    Vec pos = { 0.0f, 1000.0f, 1000.0f };
    Vec aim = { 0.0f, -1.0f, -1.0f };
    GXColor color = { 0xC0, 0xC0, 0xC0, 0xFF };
    s32 light;

    light = Hu3DLLightCreateV(model, &pos, &aim, &color);
    Hu3DLLightPosAimSetV(model, light, &pos, &aim);
    Hu3DLLightInfinitytSet(model, light);
    Hu3DLLightStaticSet(model, light, 1);
    return light;
}

void fn_1_301C(OMOBJ *obj)
{
    obj->objFunc = NULL;
}

/* Lid state machine: 0 idle, 1 rise, 2 hold, 3 fall, 5 hidden, 8 fly out, 9 attach, 10 spin. */
void fn_1_3028(M707DOOR *door)
{
    lbl_1_bss_8 = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    switch (door->state) {
        case 0:
            Hu3DModelPosSetV(door->model, lbl_1_data_80);
            Hu3DModelAttrSet(door->model, 1);
            door->unk58 = 0;
            door->unk5A = 10;
            door->rot.x = door->rot.y = door->rot.z = 0.0f;
            Hu3DModelRotSetV(door->model, &door->rot);
            break;
        case 1:
            if (lbl_1_bss_8 == 2 || lbl_1_bss_8 == 5 || lbl_1_bss_8 == 6) {
                Vec p;
                Vec q;
                f32 t;
                f32 dy;

                fn_1_2E98(&p);
                p.y -= 25.0f;
                if (door->timer >= door->max) {
                    door->timer = 0;
                    door->state = 2;
                    Hu3DModelPosSetV(door->model, &p);
                    Hu3DModelRotSet(door->model, 0.0f, 0.0f, 0.0f);
                }
                else {
                    t = (f32)door->timer / (f32)door->max;
                    dy = p.y - lbl_1_data_80[0].y;
                    Hu3DModelAttrReset(door->model, 1);
                    Hu3DModelPosGet(door->model, &q);
                    q.y = lbl_1_data_80[0].y + dy * (1.0 - cos(1.5707963267948966 * t));
                    Hu3DModelPosSetV(door->model, &q);
                    if (door->side == 0) {
                        f32 ang = 360.0 * t;
                        door->rot.x = door->rot.z = 0.0f;
                        door->rot.y = ang;
                        Hu3DModelRotSetV(door->model, &door->rot);
                    }
                    else {
                        f32 ang = 360.0 * t;
                        door->rot.x = door->rot.z = 0.0f;
                        door->rot.y = ang;
                        Hu3DModelRotSetV(door->model, &door->rot);
                    }
                    door->timer++;
                }
            }
            break;
        case 2: {
            Vec p;

            fn_1_2E98(&p);
            p.y -= 25.0f;
            Hu3DModelPosSetV(door->model, &p);
            if (lbl_1_bss_8 >= 6 && lbl_1_bss_0 >= 30) {
                if (fn_1_2F10() == 3) {
                    fn_1_39A0(door, 3);
                }
            }
            break;
        }
        case 3: {
            Vec p;
            Vec q;
            f32 t;
            f32 dy;

            fn_1_2E98(&p);
            p.y -= 25.0f;
            if (door->timer >= door->max) {
                door->timer = 0;
                door->state = 4;
                Hu3DModelPosSetV(door->model, lbl_1_data_80);
                Hu3DModelRotSet(door->model, 0.0f, 0.0f, 0.0f);
                Hu3DModelAttrSet(door->model, 1);
            }
            else {
                t = (f32)door->timer / (f32)door->max;
                dy = p.y - lbl_1_data_80[0].y;
                Hu3DModelAttrReset(door->model, 1);
                Hu3DModelPosGet(door->model, &q);
                q.y = lbl_1_data_80[0].y + dy * cos(1.5707963267948966 * t);
                Hu3DModelPosSetV(door->model, &q);
                door->timer++;
            }
            break;
        }
        case 5: {
            Vec zero = { 0.0f, 0.0f, 0.0f };

            Hu3DModelPosSetV(door->model, &zero);
            break;
        }
        case 8:
            if (door->timer >= door->max) {
                door->timer = 0;
                door->state = 9;
            }
            else {
                Vec delta;
                Vec p;
                f32 t;

                t = (f32)door->timer / (f32)door->max;
                delta.x = lbl_1_data_8C[door->side].x - door->pos.x;
                delta.y = lbl_1_data_8C[door->side].y - door->pos.y;
                delta.z = lbl_1_data_8C[door->side].z - door->pos.z;
                p.x = door->pos.x + delta.x * sin(1.5707963267948966 * t);
                p.y = door->pos.y + delta.y * sin(1.5707963267948966 * t);
                p.z = door->pos.z + delta.z * sin(1.5707963267948966 * t);
                Hu3DModelPosSetV(door->model, &p);
                door->timer++;
            }
            break;
        case 9:
            Hu3DModelMtxSet(door->model, &door->mtx);
            fn_1_39A0(door, 10);
            break;
        case 10:
            if (door->timer >= door->max) {
                door->timer = 0;
                fn_1_39A0(door, 0);
            }
            else {
                Vec p;
                f32 t = (f32)door->timer / (f32)door->max;
                Vec rot = { 0.0f, 0.0f, 0.0f };
                f32 base;
                f32 ang;

                base = 1.5707964f;
                ang = 3.141592653589793 * (2.0f * t);
                if (door->side == 0) {
                    ang = ang - 1.5707963267948966;
                }
                else {
                    ang = 6.283185307179586 - ang;
                    ang += 1.5707963267948966;
                }
                p.x = lbl_1_data_BC * sin(base) * sin(ang);
                p.y = lbl_1_data_BC * cos(base);
                p.z = lbl_1_data_BC * sin(base) * cos(ang);
                p.x += lbl_1_data_A4[door->side].x;
                p.y += lbl_1_data_A4[door->side].y;
                p.z += lbl_1_data_A4[door->side].z;
                Hu3DModelPosSetV(door->model, &p);
                rot.y = 57.29578f * (2.0f * ang);
                Hu3DModelRotSetV(door->model, &rot);
                door->timer++;
            }
            break;
    }
}

/* Set the lid state and its timing. */
void fn_1_39A0(M707DOOR *door, s32 state)
{
    switch (state) {
        case 1:
            door->timer = 0;
            door->max = 10;
            break;
        case 3:
            door->timer = 0;
            door->max = 10;
            break;
        case 8:
            door->timer = 1;
            door->max = 30;
            break;
        case 10:
            door->timer = 0;
            door->max = 60;
            break;
    }
    door->state = state;
}

/* Start flying a thrown item: take its position from mtx and clear the rotation. */
void fn_1_3A14(M707DOOR *door, Mtx mtx)
{
    Mtx tmp;

    door->pos.x = mtx[0][3];
    door->pos.y = mtx[1][3];
    door->pos.z = mtx[2][3];
    Hu3DModelMtxGet(door->model, &door->mtx);
    PSMTXCopy(mtx, tmp);
    tmp[0][3] = 0.0f;
    tmp[1][3] = 0.0f;
    tmp[2][3] = 0.0f;
    Hu3DModelMtxSet(door->model, &tmp);
    door->timer = 1;
    door->max = 30;
    door->state = 8;
}

/* Create the two lid models (one per side). */
void fn_1_3ACC(void)
{
    M707DOOR *d0;
    M707DOOR *d1;
    M707DOOR *base;

    lbl_1_bss_1D8 = omAddObjEx(lbl_1_bss_170, 0x65, 0, 0, -1, fn_1_301C);
    lbl_1_bss_1D8->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xC0, HU_MEMNUM_OVL);
    base = lbl_1_bss_1D8->data;
    d0 = base;
    d1 = base + 1;
    d0->side = 0;
    d1->side = 1;
    d0->model = Hu3DModelCreate(HuDataSelHeapReadNum(0x560001, HU_MEMNUM_OVL, HEAP_DATA));
    d1->model = Hu3DModelCreate(HuDataSelHeapReadNum(0x560002, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelLayerSet(d0->model, 0);
    Hu3DModelLayerSet(d1->model, 0);
    Hu3DModelPosSetV(d0->model, lbl_1_data_80);
    Hu3DModelPosSetV(d1->model, lbl_1_data_80);
    Hu3DModelAttrSet(d0->model, 1);
    Hu3DModelAttrSet(d1->model, 1);
    Hu3DModelAttrSet(d0->model, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrSet(d1->model, HU3D_MOTATTR_PAUSE);
    d0->flag = 0;
    d1->flag = 0;
    fn_1_3C88(d0, 1);
    fn_1_3C88(d1, 1);
    d0->timer = d0->max = 0;
    d1->timer = d1->max = 0;
    d0->state = d1->state = 0;
    Hu3DModelMtxGet(d0->model, &d0->mtx);
    Hu3DModelMtxGet(d1->model, &d1->mtx);
}

/* Toggle a lid's open flag and rewind or fast-forward its motion. */
void fn_1_3C88(M707DOOR *door, s32 flag)
{
    if (door->flag != flag) {
        if (door->flag == 0) {
            door->flag = 1;
            Hu3DMotionTimeSet(door->model, 0.0f);
        }
        else {
            door->flag = 0;
            Hu3DMotionTimeSet(door->model, Hu3DMotionMaxTimeGet(door->model));
        }
    }
}

/* Character data table: 12 characters x 8 motion data numbers. */
s32 lbl_1_data_118[12][8] = {
    { 0x00B00000, 0x00B00001, 0x00AA00A6, 0x00AA00A7, 0x00AA00A8, 0x00AA00A9, 0x00B0001F, 0x00AA0031 },
    { 0x004F0000, 0x004F0001, 0x004900A6, 0x004900A7, 0x004900A8, 0x004900A9, 0x004F001F, 0x00490031 },
    { 0x00E10000, 0x00E10001, 0x00DB00A6, 0x00DB00A7, 0x00DB00A8, 0x00DB00A9, 0x00E1001F, 0x00DB0031 },
    { 0x010D0000, 0x010D0001, 0x010700A6, 0x010700A7, 0x010700A8, 0x010700A9, 0x010D001F, 0x01070031 },
    { 0x01050000, 0x01050001, 0x00FF00A6, 0x00FF00A7, 0x00FF00A8, 0x00FF00A9, 0x0105001F, 0x00FF0031 },
    { 0x00240000, 0x00240001, 0x001E00A6, 0x001E00A7, 0x001E00A8, 0x001E00A9, 0x0024001F, 0x001E0031 },
    { 0x00FE0000, 0x00FE0001, 0x00F800A6, 0x00F800A7, 0x00F800A8, 0x00F800A9, 0x00FE001F, 0x00F80031 },
    { 0x00480000, 0x00480001, 0x004200A6, 0x004200A7, 0x004200A8, 0x004200A9, 0x0048001F, 0x00420031 },
    { 0x00EE0000, 0x00EE0001, 0x00E800A6, 0x00E800A7, 0x00E800A8, 0x00E800A9, 0x00EE001F, 0x00E80031 },
    { 0x00410000, 0x00410001, 0x003B00A6, 0x003B00A7, 0x003B00A8, 0x003B00A9, 0x0041001F, 0x003B0031 },
    { 0x001D0000, 0x001D0001, 0x001700A6, 0x001700A7, 0x001700A8, 0x001700A9, 0x001D001F, 0x00170031 },
    { 0x003A0000, 0x003A0001, 0x003400A6, 0x003400A7, 0x003400A8, 0x003400A9, 0x003A001F, 0x00340031 },
};
Vec lbl_1_data_298[2] = { { -120.0f, 0.0f, 0.0f }, { 120.0f, 0.0f, 0.0f } };

/*
 * Player state machine. States: 0 idle, 1 grab, 2 carry wait, 3 throw, 5 recover, 6 throw
 * (wrong side), 7 post-throw, 8 miss, 9 end pose in, 10 end pose.
 */
void fn_1_3D08(M707PLAYER *player)
{
    s16 mot;
    f32 ang;
    f32 ang2;
    f32 t;
    f32 t2;

    switch (player->state) {
        case 0:
            player->rot.x = player->rot.z = 0.0f;
            player->rot.y = (player->no < player->partner) ? 30.0 : -30.0;
            Hu3DModelRotSetV(player->model, &player->rot);
            Hu3DModelAttrReset(player->model, HU3D_MOTATTR_REV);
            Hu3DModelAttrSet(player->model, HU3D_MOTATTR_LOOP);
            if (player->curMot != player->mot[0]) {
                CharMotionSet(player->charNo, player->mot[0]);
                player->curMot = player->mot[0];
            }
            fn_1_5368(player, 1);
            break;
        case 1:
            fn_1_5368(player, 0);
            Hu3DModelAttrReset(player->model, HU3D_MOTATTR_LOOP);
            if (player->curMot != player->mot[(player->no < player->partner) ? 3 : 2]) {
                CharMotionSet(player->charNo, player->mot[(player->no < player->partner) ? 3 : 2]);
                player->curMot = player->mot[(player->no < player->partner) ? 3 : 2];
            }
            if (Hu3DMotionEndCheck(player->model)) {
                if (player->holding) {
                    if (player->side == player->item->side) {
                        fn_1_45AC(player, 2);
                    }
                    else {
                        fn_1_45AC(player, 6);
                    }
                }
                else {
                    fn_1_45AC(player, 8);
                }
            }
            else {
                player->rot.x = player->rot.y = player->rot.z = 0.0f;
                Hu3DModelRotSetV(player->model, &player->rot);
                if (Hu3DMotionTimeGet(player->model) == 9.0f) {
                    player->grabReady = 1;
                }
                else {
                    player->grabReady = 0;
                }
            }
            break;
        case 2:
            fn_1_45AC(player, 3);
            break;
        case 3:
            if (player->curMot != player->mot[4]) {
                CharMotionSet(player->charNo, player->mot[4]);
                player->curMot = player->mot[4];
            }
            if (Hu3DMotionEndCheck(player->model)) {
                fn_1_45AC(player, 5);
                player->timer = 0;
                player->max = 5;
            }
            else if (Hu3DMotionTimeGet(player->model) == 9.0f) {
                fn_1_5094(player);
            }
            break;
        case 5:
            fn_1_5368(player, 1);
            if (player->curMot != player->mot[1]) {
                CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                player->curMot = player->mot[1];
            }
            if (player->timer >= player->max) {
                player->timer = 0;
                player->max = 0;
                fn_1_45AC(player, 0);
                if (player->curMot != player->mot[0]) {
                    CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                    player->curMot = player->mot[0];
                }
            }
            else {
                t = (f32)player->timer / (f32)player->max;
                ang = ((player->no < player->partner) ? 30.0 : -30.0);
                ang = ang * t;
                Hu3DModelRotSet(player->model, 0.0f, ang, 0.0f);
                player->timer++;
            }
            break;
        case 6:
            if (player->curMot != player->mot[5]) {
                CharMotionSet(player->charNo, player->mot[5]);
                player->curMot = player->mot[5];
            }
            if (Hu3DMotionEndCheck(player->model)) {
                mot = player->mot[(player->no < player->partner) ? 3 : 2];
                if (player->curMot != mot) {
                    Hu3DMotionSet(player->model, mot);
                    Hu3DModelAttrSet(player->model, HU3D_MOTATTR_REV);
                    Hu3DModelAttrReset(player->model, HU3D_MOTATTR_LOOP);
                    Hu3DMotionTimeSet(player->model, Hu3DMotionMaxTimeGet(player->model));
                    player->curMot = mot;
                }
                fn_1_45AC(player, 7);
            }
            break;
        case 7:
            if (Hu3DMotionEndCheck(player->model)) {
                fn_1_45AC(player, 0);
            }
            else {
                fn_1_5368(player, 1);
                if (Hu3DMotionTimeGet(player->model) == 9.0f) {
                    fn_1_5094(player);
                }
            }
            break;
        case 8:
            fn_1_45AC(player, 5);
            player->timer = 0;
            player->max = 5;
            break;
        case 9:
            if (player->curMot != player->mot[1]) {
                CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                player->curMot = player->mot[1];
            }
            if (player->timer >= player->max) {
                player->timer = 0;
                player->max = 0;
                fn_1_45AC(player, 10);
                if (player->curMot != player->mot[0]) {
                    CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, HU3D_MOTATTR_LOOP);
                    player->curMot = player->mot[0];
                }
            }
            else {
                t2 = (f32)player->timer / (f32)player->max;
                ang2 = ((player->no < player->partner) ? 30.0 : -30.0);
                ang2 = ang2 * (1.0 - t2);
                Hu3DModelRotSet(player->model, 0.0f, ang2, 0.0f);
                player->timer++;
            }
            break;
        case 10:
            player->rot.x = player->rot.y = player->rot.z = 0.0f;
            Hu3DModelRotSetV(player->model, &player->rot);
            Hu3DModelAttrReset(player->model, HU3D_MOTATTR_REV);
            if (player->curMot == player->mot[0]) {
                Hu3DModelAttrSet(player->model, HU3D_MOTATTR_LOOP);
            }
            else {
                Hu3DModelAttrReset(player->model, HU3D_MOTATTR_LOOP);
            }
            break;
    }
}

/* Set the player state; every state is listed, only 9 (return to idle) needs a timer. */
void fn_1_45AC(M707PLAYER *player, s32 state)
{
    switch (state) {
        case 0:
        case 1:
        case 2:
        case 3:
        case 4:
        case 5:
        case 6:
        case 7:
        case 8:
            break;
        case 9:
            player->max = 5;
            break;
        case 10:
            break;
    }
    player->state = state;
}

/* Player setup: model, motions, pairing with the other player on the same controller. */
void fn_1_45D8(OMOBJ *obj)
{
    M707CAMWORK *camWork = lbl_1_bss_1B8->data;
    M707PLAYER *player = obj->data;
    M707PLAYER *other;
    s32 i;

    player->score = 0;
    player->model = CharModelCreate(player->charNo, 8);
    CharEffectLayerSet(7);
    CharMotionVoiceOnSet(player->charNo, lbl_1_data_118[player->charNo][1], 0);
    CharModelVoiceFlagSet(player->charNo, 0);
    Hu3DModelCameraSet(player->model, camWork->cam[player->team].id);
    for (i = 0; i < 8; i++) {
        other = lbl_1_bss_1E0[i]->data;
        if (player->no != other->no && player->padNo == other->padNo) {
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
        if (player->team == i) {
            if (player->no < player->partner) {
                player->slot = 0;
            }
            else {
                player->slot = 1;
            }
            Hu3DModelPosSetV(player->model, &lbl_1_data_298[player->slot]);
            break;
        }
    }
    Hu3DModelPosGet(player->model, &player->pos);
    Hu3DModelLayerSet(player->model, 0);
    player->rot.x = player->rot.z = 0.0f;
    player->rot.y = (player->no < player->partner) ? 30.0 : -30.0;
    Hu3DModelRotSetV(player->model, &player->rot);
    player->mot = HuMemDirectMallocNum(HEAP_SYSTEM, 0x10, HU_MEMNUM_OVL);
    for (i = 0; i < 8; i++) {
        if (i == 2) {
            if (player->no > player->partner) {
                player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_118[player->charNo][i]);
            }
            else {
                player->mot[i] = -1;
            }
        }
        else if (i == 3) {
            if (player->no < player->partner) {
                player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_118[player->charNo][i]);
            }
            else {
                player->mot[i] = -1;
            }
        }
        else {
            player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_118[player->charNo][i]);
        }
    }
    player->state = 0;
    CharMotionSet(player->charNo, player->mot[0]);
    player->curMot = player->mot[0];
    Hu3DModelAttrSet(player->model, HU3D_MOTATTR_LOOP);
    Hu3DModelShadowSet(player->model);
    player->side = (player->no < player->partner) ? 0 : 1;
    player->holding = 0;
    player->grabReady = 0;
    player->item = NULL;
    player->comTimer = player->comMax = 0;
    player->comActive = 0;
    Hu3DModelLightBitReset(player->model, lbl_1_bss_1CC);
    player->light = fn_1_2F38(player->model);
    {
        Vec lightPos;
        Vec lightAim;
        Hu3DLLightParamGet(player->light, &lightPos, &lightAim, &player->lightCol);
    }
    player->flash = 0;
    player->flashTime = 0;
    player->flashMax = 60;
    obj->objFunc = fn_1_4A1C;
}

/* Player, before the game: ignore the player's own button. */
void fn_1_4A1C(OMOBJ *obj)
{
    M707PLAYER *player = obj->data;

    lbl_1_bss_8 = MgSeqModeGet();
    HuPadBtnDown[player->padNo] &= ~player->btnMask;
    HuPadBtn[player->padNo] &= ~player->btnMask;
    if (lbl_1_bss_8 == 3) {
        obj->objFunc = fn_1_4AD8;
    }
    fn_1_3D08(player);
}

/* Player, playing: humans press their button, COM players act after a delay. */
void fn_1_4AD8(OMOBJ *obj)
{
    M707PLAYER *player = obj->data;

    lbl_1_bss_8 = MgSeqModeGet();
    if (lbl_1_bss_8 != 5) {
        HuPadBtnDown[player->padNo] &= ~player->btnMask;
        HuPadBtn[player->padNo] &= ~player->btnMask;
    }
    else if (player->iscom != 0) {
        if (player->comActive == 1) {
            if (player->comTimer >= player->comMax) {
                if (player->state == 0) {
                    if (player->side == player->comSide || (player->side != player->comSide && frandf() < player->comProb)) {
                        player->state = 1;
                    }
                    else {
                        player->state = 0;
                    }
                }
                player->comActive = 0;
                player->comTimer = 0;
                player->comMax = 0;
            }
            else {
                player->comTimer++;
            }
        }
    }
    else {
        if (player->btnMask & HuPadBtnDown[player->padNo]) {
            if (player->state == 0) {
                player->state = 1;
            }
        }
    }
    if (lbl_1_bss_8 == 7) {
        player->max = 5;
        player->state = 9;
        obj->objFunc = fn_1_4CA0;
    }
    fn_1_3D08(player);
}

/* Player, finished: fade the losing player's light out. */
void fn_1_4CA0(OMOBJ *obj)
{
    M707PLAYER *player = obj->data;
    f32 t;

    lbl_1_bss_8 = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    fn_1_5368(player, 0);
    if (player->flash != 0) {
        if (player->flashTime == player->flashMax) {
            Hu3DLLightColorSet(player->model, player->light, 0, 0, 0, 0xFF);
            player->flashTime++;
        }
        else if (player->flashTime < player->flashMax) {
            t = (f32)player->flashTime / (f32)player->flashMax;
            Hu3DLLightColorSet(player->model, player->light, player->lightCol.r * (1.0 - t),
                player->lightCol.g * (1.0 - t), player->lightCol.b * (1.0 - t), 0xFF);
            player->flashTime++;
        }
    }
    fn_1_3D08(player);
}

/* Create the 8 player objects and read their config. */
void fn_1_4EB4(void)
{
    M707PLAYER *player;
    s32 i;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_1E0[i] = omAddObjEx(lbl_1_bss_170, 0x64, 0, 0, -1, fn_1_45D8);
        lbl_1_bss_1E0[i]->data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M707PLAYER), HU_MEMNUM_OVL);
        player = lbl_1_bss_1E0[i]->data;
        player->no = i;
        lbl_1_bss_1E0[i]->work[0] = i;
        player->charNo = GwPlayerConf[player->no].charNo;
        player->team = GwPlayerConf[player->no].grp;
        player->padNo = GwPlayerConf[player->no].padNo;
        player->iscom = GwPlayerConf[player->no].iscom;
        player->dif = GwPlayerConf[player->no].dif;
    }
}

/* Attach the lid to the player's hand hook. */
void fn_1_5018(M707PLAYER *player, M707DOOR *door)
{
    if (player->holding == 0) {
        player->holding = 1;
        player->item = door;
        Hu3DModelHookSet(player->model, CharModelItemHookGet(player->charNo, 8, 1), door->model);
        fn_1_39A0(door, 5);
    }
}

/* Release the held lid: throw it (state 3) or drop it. */
void fn_1_5094(M707PLAYER *player)
{
    Mtx mtx;

    if (player->holding == 1) {
        player->holding = 0;
        Hu3DModelHookObjReset(player->model, CharModelItemHookGet(player->charNo, 8, 1));
        if (player->state == 3) {
            Hu3DModelObjMtxGet(player->model, CharModelItemHookGet(player->charNo, 8, 1), mtx);
            fn_1_3A14(player->item, mtx);
            if (MgSeqModeGet() == 2) {
                M707_SE_PUSH(5);
            }
            else {
                M707_SE_PUSH(player->padNo + 5);
            }
        }
        else {
            fn_1_39A0(player->item, 2);
        }
        player->item = NULL;
    }
}

u32 lbl_1_data_2DC[4] = { 90, 40, 30, 20 };
f32 lbl_1_data_2EC[4] = { 0.44f, 0.33f, 0.22f, 0.11f };

/* Start a COM reaction to a lid on the given side. */
void fn_1_52B4(M707PLAYER *player, s32 side)
{
    if (player->iscom != 0 && player->comActive != 1) {
        player->comActive = 1;
        player->comSide = side;
        player->comProb = lbl_1_data_2EC[player->dif];
        player->comTimer = 0;
        player->comMax = frandmod(10) - 5 + lbl_1_data_2DC[player->dif];
    }
}

void fn_1_535C(M707PLAYER *player)
{
    player->flash = 1;
}

char lbl_1_data_2FC[14] = "null_sp_head1";
char lbl_1_data_30A[14] = "null_sp_head2";
char lbl_1_data_318[10] = "root_head";

/* Add or remove the head motion offsets that tilt a player towards its side. */
void fn_1_5368(M707PLAYER *player, s32 on)
{
    f32 deg;
    f32 tilt;

    if (on != 0) {
        if (player->charNo == 11) {
            deg = 10.0f;
            Hu3DMotionForceSet(player->model, lbl_1_data_2FC, 0x100, (player->slot == 0) ? -90.0 + deg : -90.0 - deg);
            Hu3DMotionForceSet(player->model, lbl_1_data_30A, 0x100, (player->slot == 0) ? -90.0 + deg : -90.0 - deg);
        }
        else if (player->charNo != 8) {
            tilt = 20.0f;
            Hu3DMotionForceSet(player->model, lbl_1_data_318, 0x100, (player->slot == 0) ? tilt : -tilt);
        }
    }
    else {
        if (player->charNo == 11) {
            Hu3DMotionNoMotReset(player->model, lbl_1_data_2FC, 0x380);
            Hu3DMotionNoMotReset(player->model, lbl_1_data_30A, 0x380);
        }
        else if (player->charNo != 8) {
            Hu3DMotionNoMotReset(player->model, lbl_1_data_318, 0x100);
        }
    }
}

/* Team setup: collect the team's 2 players and link 8 lid models. */
void fn_1_5540(OMOBJ *obj)
{
    M707TEAM *team = obj->data;
    M707DOOR *doors = lbl_1_bss_1D8->data;
    M707DOOR *src;
    M707PLAYER *player;
    s32 teamNo = team->no;
    s32 cnt = 0;
    s32 i;

    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_1E0[i]->data;
        if (player->team == teamNo) {
            team->member[cnt++] = player;
        }
    }
    team->item = HuMemDirectMallocNum(HEAP_SYSTEM, 0x300, HU_MEMNUM_OVL);
    for (i = 0; i < 8; i++) {
        if (i < 4) {
            src = doors;
        }
        else {
            src = doors + 1;
        }
        team->item[i].model = Hu3DModelLink(src->model);
        team->item[i].side = src->side;
        team->item[i].timer = team->item[i].max = 0;
        team->item[i].state = 0;
        Hu3DModelCameraSet(team->item[i].model, 1 << teamNo);
    }
    team->idx = 0;
    team->phase = 0;
    team->spawnA = 30;
    team->spawnB = team->spawnA / 2;
    obj->objFunc = fn_1_56C8;
}

/* Team, intro: raise the first lid and let a player grab it. */
void fn_1_56C8(OMOBJ *obj)
{
    M707TEAM *team = obj->data;
    M707DOOR *doors = lbl_1_bss_1D8->data;
    M707DOOR *cur = team->item + team->idx;
    M707PLAYER *a = team->member[0];
    s32 i;
    M707PLAYER *b = team->member[1];
    s32 n;

    lbl_1_bss_8 = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    if (team->phase < 2) {
        if (cur->side == 0) {
            if (lbl_1_bss_8 == 2 && lbl_1_bss_0 >= 60) {
                switch (cur->state) {
                    case 0:
                        fn_1_39A0(cur, 1);
                        break;
                    case 1:
                        if (cur->timer == cur->max) {
                            fn_1_45AC(a, 1);
                        }
                        else if (cur->timer == 1) {
                            fn_1_2974(0, a->team, 1);
                            M707_SE_PUSH(10);
                        }
                        break;
                    case 2:
                        if (a->grabReady != 0) {
                            fn_1_5018(a, cur);
                        }
                        break;
                    case 8:
                        if (team->idx == 0) {
                            team->idx = 4;
                        }
                        team->phase = 1;
                        break;
                }
            }
        }
        else {
            switch (cur->state) {
                case 0:
                    fn_1_39A0(cur, 1);
                    break;
                case 1:
                    if (cur->timer == cur->max) {
                        fn_1_45AC(b, 1);
                    }
                    else if (cur->timer == 1) {
                        fn_1_2974(0, a->team, 1);
                        M707_SE_PUSH(10);
                    }
                    break;
                case 2:
                    if (b->grabReady != 0) {
                        fn_1_5018(b, cur);
                    }
                    break;
                case 8:
                    n = 4;
                    if (team->idx >= n) {
                        team->idx -= n;
                    }
                    team->idx = (team->idx + 1) & 3;
                    if ((u32)frandmod(2) == 1) {
                        team->idx += n;
                    }
                    team->phase = 2;
                    break;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        fn_1_3028(team->item + i);
    }
    if (lbl_1_bss_8 == 5) {
        team->phase = 0;
        obj->objFunc = fn_1_5A7C;
    }
}

/* Team, playing: spawn lids, score the team and let the COM players react. */
void fn_1_5A7C(OMOBJ *obj)
{
    M707TEAM *team = obj->data;
    M707DOOR *doors = lbl_1_bss_1D8->data;
    M707DOOR *cur = team->item + team->idx;
    M707PLAYER *a;
    M707PLAYER *b;
    M707PLAYER *pick;
    s32 n;
    s32 i;

    lbl_1_bss_8 = MgSeqModeGet();
    lbl_1_bss_0 = MgSeqFrameNoGet();
    a = team->member[0];
    b = team->member[1];
    switch (cur->state) {
        case 0:
            if (lbl_1_bss_8 < 6) {
                fn_1_39A0(cur, 1);
            }
            break;
        case 1:
            if (cur->timer == 1) {
                fn_1_2974(0, a->team, 1);
                M707_SE_PUSH(team->no + 1);
            }
            break;
        case 2:
            fn_1_52B4(a, cur->side);
            fn_1_52B4(b, cur->side);
            if (a->grabReady != 0 || b->grabReady != 0) {
                if (a->grabReady != 0 && b->grabReady != 0) {
                    if ((u32)frandmod(2) == 0) {
                        pick = a;
                    }
                    else {
                        pick = b;
                    }
                    fn_1_5018(pick, cur);
                }
                else if (a->grabReady != 0) {
                    fn_1_5018(a, cur);
                }
                else {
                    fn_1_5018(b, cur);
                }
            }
            break;
        case 8:
            n = 4;
            if (team->phase < 99) {
                team->phase++;
                a->score = b->score = team->phase;
            }
            if (team->phase <= 99) {
                MgScoreValueIntSet(lbl_1_bss_198[team->no], team->phase);
            }
            else {
                MgScoreValueIntSet(lbl_1_bss_198[team->no], 99);
            }
            if (team->idx >= n) {
                team->idx -= n;
            }
            team->idx = (team->idx + 1) & 3;
            if ((u32)frandmod(team->spawnA) < team->spawnB || (team->spawnA == 0 && team->spawnB == 0 && frandf() < 0.5)) {
                team->spawnB -= (team->spawnB >= 1) ? 1 : 0;
                team->spawnA -= (team->spawnA >= 1) ? 1 : 0;
            }
            else {
                team->idx += n;
                team->spawnA -= (team->spawnA >= 1) ? 1 : 0;
            }
            break;
    }
    for (i = 0; i < 8; i++) {
        fn_1_3028(team->item + i);
    }
}

/* Create the 4 team objects. */
void fn_1_5E70(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_200[i] = omAddObjEx(lbl_1_bss_170, 0x67, 0, 0, -1, fn_1_5540);
        lbl_1_bss_200[i]->data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x20, HU_MEMNUM_OVL);
        ((M707TEAM *)lbl_1_bss_200[i]->data)->no = i;
    }
}
