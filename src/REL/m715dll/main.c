#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/printfunc.h"
#include "game/process.h"
#include "game/sprite.h"

/*
 * m715: voice (microphone) controlled climbing minigame.
 * Players take turns (slot 0 is the active one). The active player shouts into the mic (or presses A when no mic is
 * connected) to climb a stage of 5 steps while a boss at the top sways and eventually turns around. Whoever
 * reaches the boss' limit of hits loses their turn; the last climber standing on the stage ends the minigame.
 * All work lives in one big struct (lbl_1_bss_4) that every routine takes as its first argument.
 * Field names are guesses from use.
 */

#define M715_ATTR_DISPOFF 1

extern u8 HuPadTrigL[4];

typedef struct M715Char_s M715CHAR;
typedef struct M715Game_s M715GAME;

/* COM brain / voice source for one player (0x14). */
typedef struct M715Ctrl_s {
    /* 0x00 */ s32 iscom;
    /* 0x04 */ s32 dif;
    /* 0x08 */ M715CHAR *chr;
    /* 0x0C */ s32 state;
    /* 0x10 */ s32 wait;
} M715CTRL;

/* Per-player data (0xF0). */
struct M715Char_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 charNo;
    /* 0x04 */ s32 padNo;
    /* 0x08 */ s16 model;
    /* 0x0A */ s16 pad0A;
    /* 0x0C */ s16 *motions;
    /* 0x10 */ M715CTRL *ctrl;
    /* 0x14 */ s32 state;
    /* 0x18 */ s32 step;
    /* 0x1C */ s32 anim;
    /* 0x20 */ s32 cmd;
    /* 0x24 */ s16 count; /* steps climbed */
    /* 0x26 */ s16 slot; /* turn order, 0 is the active player */
    /* 0x28 */ Vec path[5];
    /* 0x64 */ Vec coef[5];
    /* 0xA0 */ f32 knot[5];
    /* 0xB4 */ s32 pathCount;
    /* 0xB8 */ s32 pathTime;
    /* 0xBC */ s32 pathStop;
    /* 0xC0 */ s32 pathLen;
    /* 0xC4 */ Vec pos;
    /* 0xD0 */ Vec prevPos;
    /* 0xDC */ f32 rotY;
    /* 0xE0 */ Vec dest;
    /* 0xEC */ s32 timer;
}; /* size 0xF0 */

/* The boss on top of the stage (0x2C). */
typedef struct M715Boss_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 mdl2;
    /* 0x04 */ u8 pad4[8];
    /* 0x0C */ f32 rotZ;
    /* 0x10 */ s16 sway;
    /* 0x12 */ s16 pad12;
    /* 0x14 */ s32 state;
    /* 0x18 */ s32 hits;
    /* 0x1C */ s32 limit;
    /* 0x20 */ s32 timer[2];
    /* 0x28 */ s32 anim;
} M715BOSS; /* size 0x2C */

/* Drifting background cloud (0x24). */
typedef struct M715Cloud_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 pad2;
    /* 0x04 */ Vec pos;
    /* 0x10 */ Vec vel;
    /* 0x1C */ u8 pad1C[4];
    /* 0x20 */ s16 phase;
    /* 0x22 */ s16 pad22;
} M715CLOUD; /* size 0x24 */

/* Stage, turn state machine and scene objects (0x1A8). */
typedef struct M715Stage_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ s16 links[6];
    /* 0x0E */ s16 steps[5];
    /* 0x18 */ s16 arms[2];
    /* 0x1C */ u8 pad1C[4];
    /* 0x20 */ M715CHAR *player;
    /* 0x24 */ M715BOSS *boss;
    /* 0x28 */ MGTIMER *timer;
    /* 0x2C */ u8 stepOn[5];
    /* 0x31 */ u8 pad31[3];
    /* 0x34 */ s32 shake;
    /* 0x38 */ s32 baseY;
    /* 0x3C */ s32 prevY;
    /* 0x40 */ s32 curStep;
    /* 0x44 */ s32 phase;
    /* 0x48 */ s32 step;
    /* 0x4C */ s32 anim;
    /* 0x50 */ s32 animTime;
    /* 0x54 */ s32 link;
    /* 0x58 */ s32 turns;
    /* 0x5C */ s32 wait;
    /* 0x60 */ s32 shots;
    /* 0x64 */ M715CLOUD clouds[9];
} M715STAGE; /* size 0x1A8 */

typedef struct M715Seq_s {
    /* 0x0 */ s32 step;
    /* 0x4 */ s32 timer;
} M715SEQ;

struct M715Game_s {
    /* 0x000 */ OMOBJMAN *objman;
    /* 0x004 */ s16 light;
    /* 0x006 */ s16 pad6;
    /* 0x008 */ Vec lightPos;
    /* 0x014 */ Vec lightDir;
    /* 0x020 */ GXColor lightCol;
    /* 0x024 */ OMCAMERAVIEW cam;
    /* 0x040 */ s16 models[17];
    /* 0x062 */ s16 motions[4][12];
    /* 0x0C2 */ u8 padC2[2];
    /* 0x0C4 */ M715CHAR chars[4];
    /* 0x484 */ M715CTRL ctrl[4];
    /* 0x4D4 */ M715BOSS boss;
    /* 0x500 */ M715STAGE stage;
    /* 0x6A8 */ u8 pad6A8[4];
    /* 0x6AC */ s32 micType;
    /* 0x6B0 */ s16 micCtx;
    /* 0x6B2 */ s16 pad6B2;
    /* 0x6B4 */ s32 listening;
    /* 0x6B8 */ M715SEQ seq;
}; /* size 0x6C0 */

void fn_1_F4(s16 mode, s16 frame);
void fn_1_164(s16 mode, s16 frame);
void fn_1_574(s16 mode, s16 frame);
void fn_1_5E8(s16 mode, s16 frame);
void fn_1_648(s16 mode, s16 frame);
void fn_1_6D8(s16 mode, s16 frame);
void fn_1_AB0(s16 mode, s16 frame);
void fn_1_AFC(s16 mode, s16 frame);
void fn_1_B30(s16 mode, s16 frame);

/* Data */
MGSEQPARAM lbl_1_data_0
    = { 0, MGTIMER_POS_RIGHT, fn_1_F4, fn_1_164, fn_1_574, fn_1_5E8, fn_1_648, fn_1_6D8, fn_1_AB0, fn_1_AFC, fn_1_B30 };

/* Bss, declared in reverse so it is emitted in address order. */
M715GAME lbl_1_bss_4;
s32 lbl_1_bss_0;

void fn_1_B7C(M715GAME *game);
void fn_1_119C(M715GAME *game);
void fn_1_13F4(M715GAME *game);
void fn_1_15E4(M715GAME *game);
void fn_1_1744(M715GAME *game);
void fn_1_474C(M715GAME *game);
void fn_1_FB8(M715GAME *game, Vec *eye, Vec *target);
void fn_1_2898(M715GAME *game);
void fn_1_15AC(M715GAME *game);
void fn_1_1A2C(M715GAME *game, M715STAGE *stage);
void fn_1_3D98(M715GAME *game, s16 idx);
void fn_1_3EE8(M715GAME *game);
void fn_1_3CD0(M715GAME *game);
void fn_1_35BC(M715GAME *game, M715BOSS *boss);
void fn_1_56C0(M715GAME *game, M715CHAR *chr);
void fn_1_4AE4(M715GAME *game, M715CHAR *chr);
void fn_1_53C4(M715GAME *game, M715CHAR *chr);
void fn_1_5508(M715GAME *game, s32 cmd);
M715CHAR *fn_1_5374(M715GAME *game, s16 slot);
void fn_1_598C(M715GAME *game);
void fn_1_7530(M715GAME *game);
void fn_1_78F8(M715GAME *game, M715CTRL *ctrl);
void fn_1_79B0(M715GAME *game, M715CTRL *ctrl);
s32 fn_1_7904(M715GAME *game, M715CTRL *ctrl);
void fn_1_79BC(M715GAME *game, M715CTRL *ctrl);
void fn_1_4EA0(M715CHAR *chr, s32 n);
void fn_1_4FFC(M715GAME *game, M715CHAR *chr);
void fn_1_346C(M715GAME *game, M715BOSS *boss);
void fn_1_3F60(M715GAME *game, M715STAGE *stage);
void fn_1_6030(f32 *t, Vec *pts, Vec *coef, s32 n);
Vec fn_1_665C(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n);
f32 fn_1_6954(s32 a, s32 b);
f32 fn_1_69AC(s32 a, s32 b);
f32 fn_1_6A5C(s32 a, s32 b);
f32 fn_1_6AFC(s32 a, s32 b);
Vec fn_1_6BBC(f32 t, Vec *a, Vec *b);
f32 fn_1_5FD8(f32 a);
void fn_1_12CC(MCResponse_s *res);

void ObjectSetup(void)
{
    OMOBJMAN *objman = omInitObjMan(10, 0x2000);

    lbl_1_bss_4.objman = objman;
    omGameSysInit(objman);
    MgSeqCreate(&lbl_1_data_0);
}

/* Mode INIT: build everything. */
void fn_1_F4(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;

    fn_1_B7C(game);
    fn_1_15E4(game);
    fn_1_119C(game);
    fn_1_474C(game);
    fn_1_1744(game);
    fn_1_13F4(game);
    lbl_1_bss_0 = -1;
    MgSeqModeNext();
}

/* Mode FADEIN: the camera pulls back and the players climb onto the stage. */
void fn_1_164(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;
    M715SEQ *seq = &game->seq;
    M715STAGE *stage = &game->stage;
    s32 i;
    Vec eye[3];
    Vec tgt[3];
    f32 t;

    if (frame == 0) {
        seq->step = 0;
        seq->timer = 30;
    }
    switch (seq->step) {
        case 0:
            if (seq->timer != 0) {
                seq->timer--;
            } else {
                MgSeqModeChangeOff();
                fn_1_53C4(game, stage->player);
                seq->step++;
            }
            break;
        case 1:
            if (stage->player->state == 6) {
                stage->player->state = 2;
                fn_1_5508(game, 1);
                seq->timer = 0;
                seq->step++;
            }
            break;
        case 2:
            seq->timer++;
            if (seq->timer == 25) {
                fn_1_3D98(game, 4);
                Hu3DModelAttrReset(stage->mdl, HU3D_MOTATTR_PAUSE);
                Hu3DModelAttrReset(stage->links[0], HU3D_MOTATTR_PAUSE);
                HuAudFXPlay(0x576);
            } else if (seq->timer == 35) {
            } else if (seq->timer == 45) {
            } else if (seq->timer == 75) {
                fn_1_35BC(game, stage->boss);
            } else if (seq->timer == 125) {
                fn_1_56C0(game, stage->player);
                seq->step++;
            }
            break;
        case 3:
            if (stage->player->state == 6) {
                for (i = 0; i < 4; i++) {
                    fn_1_4AE4(game, &game->chars[i]);
                }
                fn_1_3EE8(game);
                seq->step++;
                seq->timer = 0;
            }
            break;
        case 4:
            {
                Vec farEyeInit = { 0.0f, 600.0f, 1600.0f };
                Vec *pFarEye = &farEyeInit;

                eye[1] = *pFarEye;
            }
            {
                Vec farTgtInit = { 0.0f, 350.0f, 0.0f };
                Vec *pFarTgt = &farTgtInit;

                tgt[1] = *pFarTgt;
            }
            {
                Vec nearEyeInit = { -150.0f, 260.0f, 760.0f };
                Vec *pNearEye = &nearEyeInit;

                eye[0] = *pNearEye;
            }
            {
                Vec nearTgtInit = { -150.0f, 140.0f, 0.0f };
                Vec *pNearTgt = &nearTgtInit;

                tgt[0] = *pNearTgt;
            }
            t = fn_1_6AFC(seq->timer, 45);
            eye[2] = fn_1_6BBC(t, &eye[0], &eye[1]);
            tgt[2] = fn_1_6BBC(t, &tgt[0], &tgt[1]);
            fn_1_FB8(game, &eye[2], &tgt[2]);
            seq->timer++;
            if (seq->timer > 45) {
                seq->step++;
            }
            break;
        case 5:
            for (i = 0; i < 4; i++) {
                if (game->chars[i].state != 0 && game->chars[i].state != 6) {
                    break;
                }
            }
            if (i == 4) {
                MgSeqModeChangeOn();
                MgSeqModeNext();
            }
            break;
    }
    fn_1_598C(game);
    fn_1_2898(game);
    fn_1_7530(game);
}

/* Mode START. */
void fn_1_574(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;
    M715SEQ *seq = &game->seq;

    if (lbl_1_bss_0 == -1) {
        lbl_1_bss_0 = HuAudBGMPlay(0x35);
    }
    fn_1_598C(game);
    fn_1_2898(game);
    fn_1_7530(game);
}

/* Mode MAIN. */
void fn_1_5E8(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;

    if (frame == 0) {
        fn_1_1A2C(game, &game->stage);
    }
    fn_1_598C(game);
    fn_1_2898(game);
    fn_1_7530(game);
}

/* Mode FINISH. */
void fn_1_648(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;
    M715STAGE *stage = &game->stage;
    M715SEQ *seq = &game->seq;

    if (lbl_1_bss_0 != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_0, 1000);
        lbl_1_bss_0 = -1;
    }
    fn_1_598C(game);
    fn_1_2898(game);
    MgSeqModeNext();
    fn_1_7530(game);
}

/* Mode PREWIN: the last climber (slot 3) wins and gets the bonus. */
void fn_1_6D8(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;
    M715SEQ *seq = &game->seq;
    M715CHAR *chr;
    s32 i;
    s32 no;
    Vec eye[3];
    Vec tgt[3];
    f32 t;

    if (frame == 0) {
        seq->step = 0;
        seq->timer = 120;
        MgSeqModeChangeOff();
    }
    chr = fn_1_5374(game, 3);
    switch (seq->step) {
        case 0:
            seq->timer--;
            if (seq->timer == 90) {
                for (i = 0; i < 5; i++) {
                    fn_1_3D98(game, i);
                }
            } else if (seq->timer == 30) {
                CharMotionShiftSet(chr->charNo, chr->motions[1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                chr->rotY = fn_1_5FD8(chr->rotY);
            } else if (seq->timer < 30) {
                Hu3DModelRotSet(chr->model, 0.0f, chr->rotY * fn_1_6954(seq->timer, 30), 0.0f);
                if (seq->timer == 0) {
                    CharMotionShiftSet(chr->charNo, chr->motions[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
                    seq->timer = 60;
                    seq->step++;
                }
            }
            break;
        case 1:
            seq->timer--;
            {
                Vec eye0Init = { 0.0f, 600.0f, 1600.0f };
                Vec *pEye0 = &eye0Init;

                eye[0] = *pEye0;
            }
            {
                Vec tgt0Init = { 0.0f, 350.0f, 0.0f };
                Vec *pTgt0 = &tgt0Init;

                tgt[0] = *pTgt0;
            }
            {
                Vec eye1Init = { 505.0f, 279.0f, 726.0f };
                Vec *pEye1 = &eye1Init;

                eye[1] = *pEye1;
            }
            {
                Vec tgt1Init = { 505.0f, 160.0f, 90.0f };
                Vec *pTgt1 = &tgt1Init;

                tgt[1] = *pTgt1;
            }
            t = fn_1_6AFC(60 - seq->timer, 60);
            eye[2] = fn_1_6BBC(t, &eye[0], &eye[1]);
            tgt[2] = fn_1_6BBC(t, &tgt[0], &tgt[1]);
            fn_1_FB8(game, &eye[2], &tgt[2]);
            if (seq->timer == 0) {
                chr = fn_1_5374(game, 3);
                CharMotionShiftSet(chr->charNo, chr->motions[8], 0.0f, 8.0f, 0);
                MgSeqWinSet(chr->charNo, -1, -1, -1);
                no = chr->no;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[no].mgCoinBonus = 10;
                }
                MgSeqModeChangeOn();
                MgSeqModeNext();
            }
            break;
    }
    fn_1_598C(game);
    fn_1_2898(game);
    fn_1_7530(game);
}

/* Mode WINNER. */
void fn_1_AB0(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;
    M715SEQ *seq = &game->seq;

    fn_1_598C(game);
    fn_1_2898(game);
    fn_1_7530(game);
}

/* Mode FADEOUT. */
void fn_1_AFC(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;

    fn_1_2898(game);
}

/* Mode CLOSE. */
void fn_1_B30(s16 mode, s16 frame)
{
    M715GAME *game = &lbl_1_bss_4;

    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    fn_1_15AC(game);
    omOvlReturnEx(1, 1);
}

/* Camera, light and shadow setup. */
void fn_1_B7C(M715GAME *game)
{
    Vec pos;
    Vec tgt;
    Vec up;
    Vec dir;
    Vec axisX = { -1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };
    Vec eye;
    Vec target;
    OMOBJ *obj;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 45.0f, 20.0f, 30000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    obj = omAddObjEx(game->objman, 0x7FDA, 0, 0, -1, omOutViewMulti);
    obj->work[0] = 1;
    {
        Vec eyeInit = { -150.0f, 260.0f, 760.0f };
        Vec *pe = &eyeInit;

        eye = *pe;
    }
    {
        Vec targetInit = { -150.0f, 140.0f, 0.0f };
        Vec *pt = &targetInit;

        target = *pt;
    }
    PSVECSubtract(&eye, &target, &dir);
    game->cam.zoom = PSVECMag(&dir);
    PSVECNormalize(&dir, &dir);
    game->cam.center = target;
    game->cam.rot.x = (180.0f * acosf(PSVECDotProduct(&axisY, &dir))) / M_PI - 90.0;
    game->cam.rot.y = (180.0f * acosf(PSVECDotProduct(&axisX, &dir))) / M_PI - 90.0;
    game->cam.rot.z = 0.0f;
    omCameraViewSetMulti(1, &game->cam);
    Hu3DShadowMultiCreate(15.0f, 4000.0f, 5000.0f, 1);
    Hu3DShadowMultiTPLvlSet(0.3f, 1);
    {
        Vec posInit = { 0.0f, 4900.0f, 1.0f };
        Vec *pp = &posInit;

        pos = *pp;
    }
    {
        Vec upInit = { 0.0f, 1.0f, 0.0f };
        Vec *pu = &upInit;

        up = *pu;
    }
    {
        Vec tgtInit = { 0.0f, 0.0f, 0.0f };
        Vec *pg = &tgtInit;

        tgt = *pg;
    }
    Hu3DShadowMultiPosSet(&pos, &up, &tgt, 1);
    Hu3DShadowMultiSizeSet(480, 1);
}

/* Camera placement from an eye and a target point. */
void fn_1_FB8(M715GAME *game, Vec *eye, Vec *target)
{
    Vec dir;
    Vec axisX = { -1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };

    PSVECSubtract(eye, target, &dir);
    game->cam.zoom = PSVECMag(&dir);
    PSVECNormalize(&dir, &dir);
    game->cam.center = *target;
    game->cam.rot.x = (180.0f * acosf(PSVECDotProduct(&axisY, &dir))) / M_PI - 90.0;
    game->cam.rot.y = (180.0f * acosf(PSVECDotProduct(&axisX, &dir))) / M_PI - 90.0;
    game->cam.rot.z = 0.0f;
    omCameraViewSetMulti(1, &game->cam);
}

void fn_1_119C(M715GAME *game)
{
    {
        Vec pos = { 1000.0f, 3200.0f, 4000.0f };
        Vec *p = &pos;

        game->lightPos = *p;
    }
    {
        Vec dir = { -1.0f, -3.2f, -4.0f };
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

/* Mic callback: turns the recognition result into a command for the active player. */
void fn_1_12CC(MCResponse_s *res)
{
    M715GAME *game = &lbl_1_bss_4;
    s32 result = 0;

    OSReport("Callback\n ");
    if (res->status != 0 || res->count == 0) {
        result = 0;
    } else if (res->score < 1000) {
        result = 0;
    } else {
        switch (res->result[0]) {
            case 0:
                result = 1;
                break;
            case 1:
                result = 2;
                break;
            default:
                result = 1;
                break;
        }
    }
    if (game->micType == 2) {
        switch (result) {
            case 1:
                fn_1_5508(game, 1);
                break;
            case 2:
                fn_1_5508(game, 0);
                break;
        }
    } else {
        s32 cmd;

        if (result == 2) {
            cmd = 0;
        } else {
            cmd = 1;
        }
        fn_1_5508(game, cmd);
    }
}

void fn_1_13F4(M715GAME *game)
{
    static char ctxPath[0x15] = "/mic/ctx/m715_words";

    HuMCInit(0);
    game->micType = HuMCMicGet();
    HuMCConfThresholdSet(0);
    game->micCtx = HuMCContextCreate(ctxPath);
    game->listening = 0;
}

/* Starts listening for the player voice. */
void fn_1_144C(M715GAME *game, M715CHAR *chr)
{
    if (chr->ctrl->iscom == 0) {
        HuMCListenerKill();
        HuMCSessionSet(chr->padNo);
        HuMCListenerCreate(game->micCtx, fn_1_12CC, chr->padNo);
        if (game->micType == 2) {
            HuMCSelWinCreate(-10001.0f, -10002.0f);
            HuMCSelWinItemSet(0x2D0000, 1, chr->padNo);
        }
        game->listening = 1;
    }
}

void fn_1_14FC(M715GAME *game, M715CHAR *chr)
{
    if (chr->ctrl->iscom == 0) {
        if (game->micType == 2) {
            HuMCSelWinItemSet(0x2D0000, 2, chr->padNo);
        }
        game->listening = 1;
    }
}

/* Stops listening and discards the pending result. */
void fn_1_1568(M715GAME *game)
{
    if (game->listening == 1) {
        HuMCResponseGet();
        HuMCListenerKill();
        game->listening = 0;
    }
}

void fn_1_15AC(M715GAME *game)
{
    HuMCSessionClose();
    HuMCContextKill(game->micCtx);
    HuMCClose();
}

s32 lbl_1_data_48[17] = { 0x5E0000, 0x5E0001, 0x5E0002, 0x5E0003, 0x5E0004, 0x5E0005, 0x5E0006, 0x5E0007, 0x5E0008,
    0x5E0009, 0x5E000A, 0x5E000B, 0x5E000C, 0x5E000D, 0x5E000E, 0x5E000F, 0x5E0010 };

/* Loads the scene models. */
void fn_1_15E4(M715GAME *game)
{
    s32 i;
    s16 mdl;

    for (i = 0; i < 17; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_48[i], HU_MEMNUM_OVL, HEAP_DATA));
        game->models[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, M715_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
    }
    mdl = game->models[0];
    Hu3DModelAttrReset(mdl, M715_ATTR_DISPOFF);
    mdl = game->models[1];
    Hu3DModelAttrReset(mdl, M715_ATTR_DISPOFF);
    Hu3DModelShadowMapSet(mdl);
}

f32 lbl_1_data_8C[12] = { 30.0f, 30.0f, 80.0f, 30.0f, 30.0f, 80.0f, 80.0f, 0.0f, 15.0f, 0.0f, 30.0f, 35.0f };

/* Stage, steps, scenery and the boss. */
void fn_1_1744(M715GAME *game)
{
    M715STAGE *stage = &game->stage;
    M715BOSS *boss = &game->boss;
    s16 mdl;
    s32 i;

    stage->link = 0;
    for (i = 0; i < 6; i++) {
        if (i == 0) {
            stage->links[i] = mdl = game->models[4];
        } else {
            stage->links[i] = mdl = Hu3DModelLink(game->models[4]);
        }
        Hu3DModelAttrReset(mdl, M715_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionSpeedSet(mdl, 2.0f);
    }
    stage->baseY = lbl_1_data_8C[game->chars[3].charNo];
    mdl = game->models[5];
    stage->mdl = mdl;
    Hu3DModelAttrReset(mdl, M715_ATTR_DISPOFF);
    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
    Hu3DModelPosSet(mdl, 0.0f, stage->baseY, 0.0f);
    for (i = 0; i < 5; i++) {
        f32 time;
        s32 on;

        mdl = game->models[6 + i];
        stage->steps[i] = mdl;
        Hu3DModelAttrReset(mdl, M715_ATTR_DISPOFF);
        Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        if (i == 4) {
            time = 0.0f;
        } else {
            time = 24.0f;
        }
        Hu3DMotionTimeSet(mdl, time);
        if (i == 4) {
            on = 1;
        } else {
            on = 0;
        }
        stage->stepOn[i] = on;
    }
    for (i = 0; i < 2; i++) {
        mdl = game->models[11 + i];
        stage->arms[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 13000.0f);
        Hu3DModelAttrReset(mdl, M715_ATTR_DISPOFF);
    }
    stage->player = fn_1_5374(game, 0);
    stage->boss = boss;
    fn_1_346C(game, stage->boss);
    fn_1_3F60(game, stage);
    stage->timer = MgTimerCreate(0);
    stage->phase = 0;
    stage->step = 0;
    stage->anim = 0;
    stage->turns = 0;
}

/* The player turn begins. */
void fn_1_1A2C(M715GAME *game, M715STAGE *stage)
{
    stage->player = fn_1_5374(game, 0);
    fn_1_3CD0(game);
    MgTimerParamSet(stage->timer, 900, 0, 0);
    MgTimerModeOnSet(stage->timer, 1);
    stage->phase = 2;
    stage->step = 0;
}

/* Phase 2: wait until the player is ready, then start listening. */
void fn_1_1B1C(M715GAME *game, M715STAGE *stage);

void fn_1_1AA8(M715GAME *game, M715STAGE *stage)
{
    switch (stage->step) {
        case 0:
            if (stage->player->state == 6) {
                stage->step++;
            }
            break;
        case 1:
            fn_1_1B1C(game, stage);
            break;
    }
}

void fn_1_543C(M715GAME *game, M715CHAR *chr);

void fn_1_1B1C(M715GAME *game, M715STAGE *stage)
{
    fn_1_543C(game, stage->player);
    stage->phase = 3;
    stage->step = 0;
}

void fn_1_1E38(M715GAME *game, M715STAGE *stage);
void fn_1_21A8(M715GAME *game, M715STAGE *stage);
void fn_1_1F94(M715GAME *game, M715STAGE *stage);

/* Phase 3: the player is shouting. */
void fn_1_1B64(M715GAME *game, M715STAGE *stage)
{
    if (MgTimerDoneCheck(stage->timer) == 1) {
        fn_1_1568(game);
        if (stage->player->count == 0) {
            fn_1_1E38(game, stage);
        } else {
            stage->step = 2;
        }
    }
    if (stage->boss->state == 3) {
        MgTimerModeOffSet(stage->timer);
        MgTimerRecordDispOff(stage->timer);
        fn_1_21A8(game, stage);
    } else {
        switch (stage->step) {
            case 0:
                if (stage->player->state == 3) {
                    stage->anim = 1;
                    stage->animTime = 0;
                    if (stage->player->count == 5) {
                        MgTimerModeOffSet(stage->timer);
                        MgTimerRecordDispOff(stage->timer);
                        fn_1_1568(game);
                    }
                    stage->step++;
                } else if (stage->player->cmd == 0) {
                    fn_1_1568(game);
                    MgTimerModeOffSet(stage->timer);
                    MgTimerRecordDispOff(stage->timer);
                    stage->step = 2;
                }
                break;
            case 1:
                if (stage->player->state == 6) {
                    if (stage->player->count == 5) {
                        stage->step = 2;
                    } else {
                        fn_1_543C(game, stage->player);
                        stage->step = 0;
                    }
                }
                break;
            case 2:
                if (stage->anim == 0) {
                    if (stage->boss->state == 0) {
                        fn_1_1F94(game, stage);
                    }
                }
                break;
        }
    }
}

void fn_1_3E5C(M715GAME *game);
void fn_1_3584(M715GAME *game, M715BOSS *boss);

/* Step climbing animation: the stage shakes and the boss reacts. */
void fn_1_1D64(M715GAME *game, M715STAGE *stage)
{
    if (stage->anim != 0) {
        stage->animTime++;
        if (stage->animTime == 25) {
            Hu3DModelAttrReset(stage->mdl, HU3D_MOTATTR_PAUSE);
            Hu3DMotionTimeSet(stage->mdl, 0.0f);
            fn_1_3E5C(game);
            fn_1_3D98(game, stage->player->count - 1);
            HuAudFXPlay(0x576);
        } else if (stage->animTime == 35) {
        } else if (stage->animTime == 45) {
            fn_1_3584(game, stage->boss);
            stage->anim = 0;
        }
    }
}

/* The timer ran out without a command. */
void fn_1_1E38(M715GAME *game, M715STAGE *stage)
{
    stage->phase = 4;
    stage->step = 0;
    stage->wait = 30;
}

/* Phase 4: the answer is being evaluated. */
void fn_1_1E54(M715GAME *game, M715STAGE *stage)
{
    if (stage->boss->state == 3) {
        fn_1_21A8(game, stage);
    } else {
        switch (stage->step) {
            case 0:
                if (stage->wait != 0) {
                    stage->wait--;
                    if (stage->wait == 0) {
                        stage->step++;
                    }
                }
                break;
            case 1:
                fn_1_5508(game, 1);
                stage->anim = 1;
                stage->animTime = 0;
                stage->step++;
                break;
            case 2:
                if (stage->player->state == 6) {
                    if (stage->player->count == 5) {
                        stage->step = 3;
                    } else {
                        stage->step = 1;
                    }
                }
                break;
            case 3:
                if (stage->anim == 0) {
                    if (stage->boss->state == 0) {
                        fn_1_1F94(game, stage);
                    }
                }
                break;
        }
    }
}

/* The turn is over: the player slides back down. */
void fn_1_1F94(M715GAME *game, M715STAGE *stage)
{
    s32 i;

    stage->phase = 5;
    stage->turns++;
    stage->step = 0;
    fn_1_56C0(game, stage->player);
    for (i = stage->player->count; i < 5; i++) {
        fn_1_3D98(game, i);
    }
}

/* Phase 5: rotate the turn order. */
void fn_1_201C(M715GAME *game, M715STAGE *stage)
{
    s32 i;

    switch (stage->step) {
        case 0:
            if (stage->player->state == 6 || stage->player->state == 0) {
                for (i = 0; i < 4; i++) {
                    fn_1_4AE4(game, &game->chars[i]);
                }
                fn_1_3EE8(game);
                stage->step++;
            }
            break;
        case 1:
            for (i = 0; i < 4; i++) {
                if (game->chars[i].state != 0 && game->chars[i].state != 6) {
                    break;
                }
            }
            if (i == 4) {
                stage->step++;
                stage->wait = 1;
            }
            break;
        case 2:
            if (stage->wait != 0) {
                stage->wait--;
                if (stage->wait == 0) {
                    fn_1_1A2C(game, stage);
                }
            }
            break;
    }
}

void fn_1_5740(M715GAME *game, M715CHAR *chr);
void fn_1_593C(M715GAME *game, M715CHAR *chr);

/* The boss turned around: everyone gets knocked off except the last climber. */
void fn_1_21A8(M715GAME *game, M715STAGE *stage)
{
    s32 i;

    fn_1_1568(game);
    for (i = 0; i < 4; i++) {
        if (game->chars[i].slot != 3) {
            fn_1_5740(game, &game->chars[i]);
        } else {
            fn_1_593C(game, &game->chars[i]);
        }
    }
    stage->anim = 0;
    stage->phase = 6;
    stage->step = 0;
}

/* Phase 6: finale camera shake, then the minigame ends. */
void fn_1_226C(M715GAME *game, M715STAGE *stage)
{
    Vec eye;
    Vec tgt;
    f32 offX[4] = { 10.0f, 10.0f, -10.0f, -10.0f };
    f32 offY[4] = { 10.0f, -10.0f, 10.0f, -10.0f };

    switch (stage->step) {
        case 0:
            MgSeqModeNext();
            stage->shots = 10;
            stage->step++;
            break;
        case 1:
            stage->wait = 3;
            eye = (Vec){ 0.0f, 600.0f, 1600.0f };
            tgt = (Vec){ 0.0f, 350.0f, 0.0f };
            eye.x += offX[stage->shots % 4];
            tgt.x += offX[stage->shots % 4];
            eye.y += offY[stage->shots % 4];
            tgt.y += offY[stage->shots % 4];
            fn_1_FB8(game, &eye, &tgt);
            stage->step++;
            break;
        case 2:
            stage->wait--;
            if (stage->wait == 0) {
                stage->shots--;
                if (stage->shots != 0) {
                    stage->step = 1;
                } else {
                    eye = (Vec){ 0.0f, 600.0f, 1600.0f };
                    tgt = (Vec){ 0.0f, 350.0f, 0.0f };
                    fn_1_FB8(game, &eye, &tgt);
                    stage->step = 3;
                }
            }
            break;
        case 3:
            break;
    }
}

void fn_1_3870(M715GAME *game, M715BOSS *boss);
void fn_1_45CC(M715GAME *game, M715STAGE *stage);

/* Runs the turn state machine. */
void fn_1_2898(M715GAME *game)
{
    M715STAGE *stage = &game->stage;
    M715BOSS *boss = stage->boss;
    Vec pos;
    Vec rot;

    switch (stage->phase) {
        case 0:
            break;
        case 2:
            fn_1_1AA8(game, stage);
            break;
        case 3:
            fn_1_1B64(game, stage);
            break;
        case 4:
            fn_1_1E54(game, stage);
            break;
        case 5:
            fn_1_201C(game, stage);
            break;
        case 6:
            fn_1_226C(game, stage);
            break;
    }
    fn_1_1D64(game, stage);
    fn_1_3870(game, boss);
    if (stage->shake != 0) {

        stage->shake--;
        pos.y = stage->prevY + (stage->baseY - stage->prevY) * fn_1_6954(30 - stage->shake, 30);
        Hu3DModelPosSet(stage->mdl, 0.0f, pos.y, 0.0f);
    }
    Hu3DModelRotGet(stage->arms[0], &rot);
    Hu3DModelRotSet(stage->arms[0], 0.0f, 0.002 + rot.y, 0.0f);
    Hu3DModelRotGet(stage->arms[1], &rot);
    Hu3DModelRotSet(stage->arms[1], 0.0f, 0.001 + rot.y, 0.0f);
    fn_1_45CC(game, stage);
}

/* The boss is set up on the right of the stage. */
void fn_1_346C(M715GAME *game, M715BOSS *boss)
{
    s16 mdl;

    mdl = game->models[2];
    boss->mdl = mdl;
    Hu3DModelAttrReset(mdl, M715_ATTR_DISPOFF);
    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_PAUSE);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionSpeedSet(mdl, 0.02f);
    Hu3DModelPosSet(mdl, -250.0f, 212.0f, -250.0f);
    mdl = game->models[3];
    boss->mdl2 = mdl;
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    boss->state = 0;
    boss->hits = 0;
    boss->limit = frandmod(14) + 17;
    boss->timer[0] = boss->timer[1] = 0;
    boss->anim = 0;
    boss->sway = 0;
}

/* Arms the boss timer: it turns around after a delay. */
void fn_1_3584(M715GAME *game, M715BOSS *boss)
{
    boss->state = 1;
    if (boss->timer[0] == 0) {
        boss->timer[0] = 30;
    } else if (boss->timer[1] == 0) {
        boss->timer[1] = 30;
    }
}

/* The boss stays calm: advance its hit animation. */
void fn_1_35BC(M715GAME *game, M715BOSS *boss)
{
    s16 mdl;

    boss->state = 2;
    mdl = boss->mdl;
    Hu3DMotionSpeedSet(mdl, 0.02f);
    Hu3DMotionStartEndSet(mdl, boss->hits, 1.0f + boss->hits);
    Hu3DMotionTimeSet(mdl, boss->hits);
    boss->anim = 0;
    mdl = game->models[0];
    Hu3DMotionSpeedSet(mdl, 0.02f);
    Hu3DMotionStartEndSet(mdl, boss->hits, 1.0f + boss->hits);
    Hu3DMotionTimeSet(mdl, boss->hits);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    boss->hits++;
    HuAudFXPlay(0x577);
}

/* The boss turns around: the climbers are caught. */
void fn_1_378C(M715GAME *game, M715BOSS *boss)
{
    s16 mdl;

    boss->state = 3;
    Hu3DModelAttrSet(boss->mdl, M715_ATTR_DISPOFF);
    Hu3DModelAttrReset(boss->mdl2, M715_ATTR_DISPOFF);
    Hu3DModelAttrReset(boss->mdl2, HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(boss->mdl2, 0.0f);
    mdl = game->models[0];
    Hu3DMotionStartEndSet(mdl, 32.0f, 199.0f);
    Hu3DMotionTimeSet(mdl, 32.0f);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
    HuAudFXPlay(0x578);
}

/* Boss state machine and sway. */
void fn_1_3870(M715GAME *game, M715BOSS *boss)
{
    s32 i;
    f32 t;

    if (boss->hits < 16) {
        boss->sway++;
        t = fn_1_6954(boss->sway, 360);
        boss->rotZ = 2.0 * sin(M_PI * (360.0f * t) / 180.0);
        Hu3DModelRotSet(boss->mdl, 0.0f, 0.0f, boss->rotZ);
        if (boss->sway == 360) {
            boss->sway = 0;
        }
    }
    switch (boss->state) {
        case 0:
            break;
        case 1:
            for (i = 0; i < 2; i++) {
                if (boss->timer[i] != 0) {
                    boss->timer[i]--;
                    if (boss->timer[i] == 0) {
                        if (boss->hits == boss->limit) {
                            fn_1_378C(game, boss);
                        } else {
                            fn_1_35BC(game, boss);
                        }
                    }
                }
            }
            break;
        case 2:
            boss->anim++;
            t = fn_1_6A5C(boss->anim, 50);
            Hu3DMotionTimeSet(boss->mdl, boss->hits + t - 1.0f);
            if (boss->anim == 50) {
                boss->state = 0;
            }
            break;
        case 3:
            if (Hu3DMotionEndCheck(boss->mdl2) == 1) {
                Hu3DModelAttrSet(boss->mdl2, M715_ATTR_DISPOFF);
                boss->state == 0;
            }
            break;
    }
}

/* Unlocks the steps up to the current one. */
void fn_1_3CD0(M715GAME *game)
{
    M715STAGE *stage = &game->stage;
    s32 i;
    s16 mdl;

    for (i = 0; i < stage->curStep + 1; i++) {
        if (stage->stepOn[i] == 0) {
            mdl = stage->steps[i];
            Hu3DMotionStartEndSet(mdl, 24.0f, 49.0f);
            Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
            Hu3DMotionTimeSet(mdl, 24.0f);
            stage->stepOn[i] = 1;
        }
    }
}

/* Drops step idx. */
void fn_1_3D98(M715GAME *game, s16 idx)
{
    M715STAGE *stage = &game->stage;
    s16 mdl;

    if (stage->stepOn[idx] == 1) {
        stage->curStep = idx;
        mdl = stage->steps[idx];
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_PAUSE);
        Hu3DMotionStartEndSet(mdl, 0.0f, 24.0f);
        Hu3DMotionTimeSet(mdl, 0.0f);
        stage->stepOn[idx] = 0;
    }
}

void fn_1_3E5C(M715GAME *game)
{
    M715STAGE *stage = &game->stage;

    Hu3DModelAttrReset(stage->links[stage->link], HU3D_MOTATTR_PAUSE);
    Hu3DMotionTimeSet(stage->links[stage->link], 0.0f);
    stage->link++;
    if (stage->link == 6) {
        stage->link = 0;
    }
}

/* Moves the stage to the height of the new active player. */
void fn_1_3EE8(M715GAME *game)
{
    M715CHAR *chr = fn_1_5374(game, 0);

    game->stage.shake = 30;
    game->stage.prevY = game->stage.baseY;
    game->stage.baseY = lbl_1_data_8C[chr->charNo];
}

/* Spawns the drifting clouds. */
void fn_1_3F60(M715GAME *game, M715STAGE *stage)
{
    Vec vel;
    Vec velInit = { -0.0f, 2.0f, 0.0f };
    Vec *pv = &velInit;
    M715CLOUD *cloud;
    s32 i;
    s32 r;
    s32 x;
    s32 y;
    s32 z;

    vel = *pv;
    cloud = stage->clouds;
    for (i = 0; i < 3; i++) {
        r = frandmod(4);
        cloud->mdl = Hu3DModelLink(game->models[13 + r]);
        x = frandmod(0x960) - 0x4B0;
        y = frandmod(0x708) - 0x190;
        z = -0x4B0;
        cloud->pos.x = x;
        cloud->pos.y = y;
        cloud->pos.z = z;
        cloud->vel = vel;
        cloud->vel.x -= 0.05 * (u32)frandmod(5);
        cloud->vel.y += 0.1f * (u32)frandmod(5) - 0.2f;
        cloud->phase = frandmod(240);
        Hu3DModelPosSetV(cloud->mdl, &cloud->pos);
        Hu3DModelAttrReset(cloud->mdl, M715_ATTR_DISPOFF);
        Hu3DModelAttrReset(cloud->mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(cloud->mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(cloud->mdl, (u32)frandmod(100));
        cloud++;
    }
    for (i = 0; i < 3; i++) {
        r = frandmod(4);
        cloud->mdl = Hu3DModelLink(game->models[13 + r]);
        x = frandmod(0xBB8) - 0x5DC;
        y = frandmod(0x708) - 0x190;
        z = -0x6A4;
        cloud->pos.x = x;
        cloud->pos.y = y;
        cloud->pos.z = z;
        cloud->vel = vel;
        cloud->vel.x -= 0.05 * (u32)frandmod(5);
        cloud->vel.y += 0.1f * (u32)frandmod(5) - 0.2f;
        cloud->phase = frandmod(240);
        Hu3DModelPosSetV(cloud->mdl, &cloud->pos);
        Hu3DModelAttrReset(cloud->mdl, M715_ATTR_DISPOFF);
        Hu3DModelAttrReset(cloud->mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(cloud->mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(cloud->mdl, (u32)frandmod(100));
        cloud++;
    }
    for (i = 0; i < 3; i++) {
        r = frandmod(4);
        cloud->mdl = Hu3DModelLink(game->models[13 + r]);
        x = frandmod(0xD48) - 0x6A4;
        y = frandmod(0x708) - 0x190;
        z = -0x898;
        cloud->pos.x = x;
        cloud->pos.y = y;
        cloud->pos.z = z;
        cloud->vel = vel;
        cloud->vel.x -= 0.05 * (u32)frandmod(5);
        cloud->vel.y += 0.1f * (u32)frandmod(5) - 0.2f;
        cloud->phase = frandmod(240);
        Hu3DModelPosSetV(cloud->mdl, &cloud->pos);
        Hu3DModelAttrReset(cloud->mdl, M715_ATTR_DISPOFF);
        Hu3DModelAttrReset(cloud->mdl, HU3D_MOTATTR_PAUSE);
        Hu3DModelAttrSet(cloud->mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionTimeSet(cloud->mdl, (u32)frandmod(100));
        cloud++;
    }
}

/* Moves the clouds. */
void fn_1_45CC(M715GAME *game, M715STAGE *stage)
{
    s32 i;
    M715CLOUD *cloud;
    f32 sway;
    Mtx m;
    Vec v;

    for (i = 0; i < 9; i++) {
        cloud = &stage->clouds[i];
        sway = 3.0 * sin(M_PI * (360.0f * fn_1_6954(cloud->phase, 240)) / 180.0);
        PSMTXRotRad(m, 'Z', 0.017453292f * sway);
        PSMTXMultVec(m, &cloud->vel, &v);
        PSVECAdd(&cloud->pos, &v, &cloud->pos);
        Hu3DModelPosSetV(cloud->mdl, &cloud->pos);
        if (cloud->pos.y > 1200.0f) {
            cloud->pos.y -= 1600.0f;
            if (cloud->pos.x < -1700.0f) {
                cloud->pos.x += 3400.0f;
            }
        }
        cloud->phase++;
        if (cloud->phase > 240) {
            cloud->phase = 0;
        }
    }
}

s32 lbl_1_data_D8[12] = { 0xB00000, 0xB00001, 0xB00002, 0xAA00AB, 0xAA00AC, 0xAA00AD, 0xB00018, 0xAA0054, 0xB00006,
    0xB0001C, 0xAA003C, 0xB0001B };
Vec lbl_1_data_108[10] = { { -47.0f, 80.0f, 122.0f }, { -5.0f, 75.0f, 120.0f }, { 130.0f, 0.0f, 320.0f },
    { 500.0f, 0.0f, 160.0f }, { 640.0f, 0.0f, -120.0f }, { 470.0f, 0.0f, -400.0f }, { 180.0f, 75.0f, -350.0f },
    { 180.0f, 75.0f, -180.0f }, { 90.0f, 75.0f, 0.0f }, { 520.0f, 0.0f, 180.0f } };

/* Creates the four players. */
void fn_1_474C(M715GAME *game)
{
    Vec target = { -250.0f, 0.0f, -250.0f };
    s32 pos[4] = { 8, 7, 3, 0 };
    s16 slots[4] = { 1, 2, 3, 0 };
    Vec dir;
    M715CHAR *chr;
    s32 i;
    s32 j;

    for (i = 0; i < 4; i++) {
        chr = &game->chars[i];
        chr->no = i;
        chr->charNo = GwPlayerConf[i].charNo;
        chr->padNo = GwPlayerConf[i].padNo;
        chr->ctrl = &game->ctrl[i];
        chr->ctrl->iscom = GwPlayerConf[i].iscom;
        chr->ctrl->dif = GwPlayerConf[i].dif;
        chr->ctrl->chr = chr;
        chr->slot = slots[i];
        chr->state = 0;
        chr->step = 0;
        chr->anim = frandmod(90);
        if (chr->charNo != 8) {
            chr->model = CharModelCreate(chr->charNo, 2);
        } else {
            chr->model = CharModelCreate(chr->charNo, 1);
        }
        for (j = 0; j < 12; j++) {
            game->motions[i][j] = CharMotionCreate(chr->charNo, lbl_1_data_D8[j]);
        }
        CharMotionDataClose(chr->charNo);
        chr->motions = game->motions[i];
        CharMotionSet(chr->charNo, chr->motions[0]);
        CharModelAttrReset(chr->charNo, M715_ATTR_DISPOFF);
        CharModelAttrReset(chr->charNo, HU3D_MOTATTR_PAUSE);
        CharModelAttrSet(chr->charNo, HU3D_MOTATTR_LOOP);
        Hu3DModelPosSetV(chr->model, &lbl_1_data_108[pos[i]]);
        Hu3DModelScaleSet(chr->model, 1.0f, 1.0f, 1.0f);
        PSVECSubtract(&lbl_1_data_108[pos[i]], &target, &dir);
        if (i == 0) {
            chr->rotY = -67.0f;
        } else if (i == 2) {
            chr->rotY = fn_1_5FD8(90.0f + chr->rotY);
        } else {
            chr->rotY = fn_1_5FD8(180.0 * (atan2(dir.x, dir.z) / M_PI) - 90.0);
        }
        Hu3DModelRotSet(chr->model, 0.0f, chr->rotY, 0.0f);
        Hu3DModelShadowSet(chr->model);
        if (chr->ctrl->iscom != 0) {
            fn_1_78F8(game, chr->ctrl);
        }
    }
}

/* Sets up the path a player walks when the turn order rotates. */
void fn_1_4AE4(M715GAME *game, M715CHAR *chr)
{
    s32 start;
    s32 stop;

    switch (chr->slot) {
        case 0:
            chr->path[0] = lbl_1_data_108[0];
            chr->path[1] = lbl_1_data_108[1];
            chr->path[2] = lbl_1_data_108[2];
            chr->path[3] = lbl_1_data_108[9];
            chr->path[4] = lbl_1_data_108[3];
            fn_1_4EA0(chr, 5);
            chr->pathTime = 0;
            chr->pathStop = 90;
            chr->pathLen = 90;
            if (game->stage.boss->hits < 15) {
                CharMotionShiftSet(chr->charNo, chr->motions[2], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            } else {
                CharMotionShiftSet(chr->charNo, chr->motions[9], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            }
            break;
        case 1:
        case 2:
            chr->path[0] = lbl_1_data_108[6];
            chr->path[1] = lbl_1_data_108[7];
            chr->path[2] = lbl_1_data_108[8];
            chr->path[3] = lbl_1_data_108[0];
            fn_1_4EA0(chr, 4);
            if (chr->slot == 1) {
                start = 118;
            } else {
                start = 55;
            }
            chr->pathTime = start;
            if (chr->slot == 1) {
                stop = 180;
            } else {
                stop = 120;
            }
            chr->pathStop = stop;
            chr->pathLen = 180;
            CharMotionShiftSet(chr->charNo, chr->motions[1], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            break;
        case 3:
            chr->path[0] = lbl_1_data_108[3];
            chr->path[1] = lbl_1_data_108[4];
            chr->path[2] = lbl_1_data_108[5];
            chr->path[3] = lbl_1_data_108[6];
            chr->path[4] = lbl_1_data_108[7];
            fn_1_4EA0(chr, 5);
            chr->pathTime = 0;
            chr->pathStop = 90;
            chr->pathLen = 90;
            CharMotionShiftSet(chr->charNo, chr->motions[2], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            break;
    }
    chr->state = 5;
    chr->slot--;
    if (chr->slot < 0) {
        chr->slot = 3;
    }
}

/* Normalised arc length knots of the walking path. */
void fn_1_4EA0(M715CHAR *chr, s32 n)
{
    f32 total;
    f32 acc;
    s32 i;
    Vec d;

    chr->knot[0] = 0.0f;
    chr->knot[n - 1] = 1.0f;
    chr->pathCount = n;
    total = 0.0f;
    for (i = 0; i < n - 1; i++) {
        PSVECSubtract(&chr->path[i + 1], &chr->path[i], &d);
        acc = PSVECMag(&d);
        total += acc;
    }
    acc = 0.0f;
    for (i = 1; i < n - 1; i++) {
        PSVECSubtract(&chr->path[i], &chr->path[i - 1], &d);
        acc += PSVECMag(&d);
        chr->knot[i] = acc / total;
    }
    fn_1_6030(chr->knot, chr->path, chr->coef, n);
}

/* Walks a player along its spline path. */
void fn_1_4FFC(M715GAME *game, M715CHAR *chr)
{
    f32 t;
    f32 dx;
    f32 dz;
    f32 ang;
    f32 target;
    f32 diff;
    f32 at;

    chr->pathTime++;
    t = fn_1_6954(chr->pathTime, chr->pathLen);
    chr->prevPos = chr->pos;
    chr->pos = fn_1_665C(t, chr->knot, chr->path, chr->coef, chr->pathCount);
    if (chr->pos.y < 0.0f) {
        chr->pos.y = 0.0f;
    }
    dz = chr->pos.z - chr->prevPos.z;
    dx = chr->pos.x - chr->prevPos.x;
    if (dz == 0.0f) {
        if (dx >= 0.0f) {
            ang = 1.5707964f;
        } else {
            ang = -1.5707964f;
        }
    } else {
        at = atan2(dx, dz);
        ang = at;
    }
    target = fn_1_5FD8(180.0f * ang / M_PI);
    diff = fn_1_5FD8(target - chr->rotY);
    if (diff > 6.0f) {
        diff = 6.0f;
    }
    if (diff < -6.0f) {
        diff = -6.0f;
    }
    chr->rotY += diff;
    Hu3DModelPosSetV(chr->model, &chr->pos);
    Hu3DModelRotSet(chr->model, 0.0f, chr->rotY, 0.0f);
    if (chr->pathTime == chr->pathStop) {
        if (chr->slot == 0) {
            fn_1_53C4(game, chr);
        } else if (game->stage.boss->hits < 15) {
            CharMotionShiftSet(chr->charNo, chr->motions[0], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            chr->state = 0;
            chr->step = 0;
        } else if (chr->slot == 3) {
            CharMotionShiftSet(chr->charNo, chr->motions[10], 0.0f, 8.0f, HU3D_MOTATTR_LOOP);
            chr->state = 0;
            chr->timer = 90;
            chr->step = 3;
        } else {
            CharMotionShiftSet(chr->charNo, chr->motions[7], 0.0f, 8.0f, 0);
            chr->state = 0;
            chr->step = 1;
        }
    }
}

/* Finds the player at a turn slot. */
M715CHAR *fn_1_5374(M715GAME *game, s16 slot)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (game->chars[i].slot == slot) {
            break;
        }
    }
    return &game->chars[i];
}

/* The active player arrives at the bottom of the stage. */
void fn_1_53C4(M715GAME *game, M715CHAR *chr)
{
    chr->state = 1;
    chr->count = 0;
    Hu3DMotionSpeedSet(chr->model, 0.5f);
    CharMotionShiftSet(chr->charNo, chr->motions[3], 0.0f, 8.0f, 0);
}

/* The active player starts to wait for a command. */
void fn_1_543C(M715GAME *game, M715CHAR *chr)
{
    chr->state = 2;
    chr->cmd = -1;
    if (chr->count == 0) {
        fn_1_144C(game, chr);
    }
}

/* Gives the active player a command (1 = climb, 0 = stop). */
void fn_1_5508(M715GAME *game, s32 cmd)
{
    M715CHAR *player = game->stage.player;

    if (player->count != 0 || cmd != 0) {
        if (player->state == 2 || game->stage.phase == 4) {
            player->cmd = cmd;
            player->state = 3;
            player->step = 0;
        }
    }
}

/* Command reaction. Not called, the same code is in fn_1_598C. */
void fn_1_5560(M715GAME *game, M715CHAR *chr)
{
    switch (chr->step) {
        case 0:
            if (chr->cmd == 1) {
                chr->count++;
                CharMotionShiftSet(chr->charNo, chr->motions[5], 0.0f, 8.0f, 0);
                if (MgSeqModeGet() == 5 && chr->count == 1 && game->stage.phase != 4) {
                    fn_1_14FC(game, chr);
                }
                chr->step++;
            } else {
                chr->state = 6;
            }
            break;
        case 1:
            if (Hu3DMotionIDGet(chr->model) == chr->motions[5]) {
                if (Hu3DMotionEndCheck(chr->model) == 1) {
                    CharMotionSet(chr->charNo, chr->motions[4]);
                    Hu3DModelAttrSet(chr->model, HU3D_MOTATTR_LOOP);
                    chr->state = 6;
                }
            }
            break;
    }
}

/* The turn is over: the player slides back down. */
void fn_1_56C0(M715GAME *game, M715CHAR *chr)
{
    chr->state = 4;
    CharMotionShiftSet(chr->charNo, chr->motions[3], 24.0f, 8.0f, HU3D_MOTATTR_REV);
    if (chr->ctrl->iscom != 0) {
        fn_1_79B0(game, chr->ctrl);
    }
}

/* The player is knocked off the stage. */
void fn_1_5740(M715GAME *game, M715CHAR *chr)
{
    Mtx m;
    Vec from = { -250.0f, 0.0f, -250.0f };
    Vec d;
    Vec knock = { 0.0f, 500.0f, 1000.0f };
    f32 ang;

    chr->state = 7;
    PSVECSubtract(&chr->pos, &from, &d);
    ang = fn_1_5FD8(180.0 * (atan2(d.x, d.z) / M_PI));
    PSMTXRotRad(m, 'Y', 0.017453292f * ang);
    PSMTXMultVec(m, &knock, &knock);
    PSVECAdd(&chr->pos, &knock, &chr->dest);
    chr->timer = 0;
    CharMotionSet(chr->charNo, chr->motions[11]);
    Hu3DModelRotSet(chr->model, 0.0f, ang, 0.0f);
    if (game->micType == 2) {
        omVibrate(chr->no, 20, 20, 0);
    }
}

/* Knock-off flight. */
void fn_1_58AC(M715GAME *game, M715CHAR *chr)
{
    Vec v;

    chr->timer++;
    if (chr->timer <= 30) {
        v = fn_1_6BBC(fn_1_6A5C(chr->timer, 30), &chr->pos, &chr->dest);
        Hu3DModelPosSetV(chr->model, &v);
        if (chr->timer == 30) {
            CharMotionSet(chr->charNo, chr->motions[0]);
            Hu3DModelAttrSet(chr->model, M715_ATTR_DISPOFF);
        }
    }
}

/* The last climber cheers. */
void fn_1_593C(M715GAME *game, M715CHAR *chr)
{
    CharMotionSet(chr->charNo, chr->motions[6]);
    Hu3DModelAttrReset(chr->model, HU3D_MOTATTR_LOOP);
    chr->state = 6;
}

/* Per-player state machine; also reads the COM brain. */
void fn_1_598C(M715GAME *game)
{
    M715CHAR *chr;
    M715STAGE *stage;
    s32 i;
    s32 cmd;
    f32 diff;
    f32 scale;

    for (i = 0; i < 4; i++) {
        chr = &game->chars[i];
        if (chr->ctrl->iscom != 0 && chr->state == 2) {
            cmd = fn_1_7904(game, chr->ctrl);
            if (cmd != -1) {
                fn_1_5508(game, cmd);
            }
        }
        switch (chr->state) {
            case 0:
                switch (chr->step) {
                    case 0:
                        if (game->stage.boss->hits >= 15) {
                            if (chr->slot != 0) {
                                CharMotionShiftSet(chr->charNo, chr->motions[7], 0.0f, 8.0f, 0);
                                chr->step++;
                            }
                        }
                        break;
                    case 1:
                        if (Hu3DMotionEndCheck(chr->model) == 1) {
                            if (Hu3DMotionIDGet(chr->model) == chr->motions[7]) {
                                chr->step++;
                            }
                        }
                        break;
                    case 2:
                        if (chr->charNo != 8) {
                            scale = 0.98f - 0.02 * sin(M_PI * (360.0f * fn_1_6954(chr->anim, 90)) / 180.0);
                            Hu3DModelScaleSet(chr->model, 1.0f, scale, 1.0f);
                        } else {
                            scale = 0.97f - 0.01 * sin(M_PI * (360.0f * fn_1_6954(chr->anim, 90)) / 180.0);
                            Hu3DModelScaleSet(chr->model, scale, scale, scale);
                        }
                        if (chr->anim < 90) {
                            chr->anim++;
                        } else {
                            chr->anim = 0;
                        }
                        break;
                    case 3:
                        chr->timer--;
                        if (chr->timer == 0) {
                            CharMotionShiftSet(chr->charNo, chr->motions[7], 10.0f, 8.0f, 0);
                            chr->step = 1;
                        }
                        break;
                }
                break;
            case 1:
                diff = fn_1_5FD8(-67.0f - chr->rotY);
                if (diff > 6.0f) {
                    diff = 6.0f;
                }
                if (diff < -6.0f) {
                    diff = -6.0f;
                }
                chr->rotY += diff;
                Hu3DModelRotSet(chr->model, 0.0f, chr->rotY, 0.0f);
                if (Hu3DMotionIDGet(chr->model) == chr->motions[3]) {
                    if (Hu3DMotionEndCheck(chr->model) == 1) {
                        Hu3DMotionSpeedSet(chr->model, 1.0f);
                        CharMotionSet(chr->charNo, chr->motions[4]);
                        Hu3DModelAttrSet(chr->model, HU3D_MOTATTR_LOOP);
                        chr->state = 6;
                    }
                }
                break;
            case 3:
                fn_1_5560(game, chr);
                break;
            case 4:
                if (Hu3DMotionIDGet(chr->model) == chr->motions[3]) {
                    if (Hu3DMotionEndCheck(chr->model) == 1) {
                        CharMotionSet(chr->charNo, chr->motions[0]);
                        Hu3DModelAttrSet(chr->model, HU3D_MOTATTR_LOOP);
                        chr->state = 6;
                    }
                }
                break;
            case 5:
                fn_1_4FFC(game, chr);
                break;
            case 7:
                fn_1_58AC(game, chr);
                break;
        }
    }
}

/* Wraps an angle into [-180, 180). */
f32 fn_1_5FD8(f32 a)
{
    while (a >= 180.0f) {
        a -= 360.0f;
    }
    while (a < -180.0f) {
        a += 360.0f;
    }
    return a;
}
/*
 * Natural cubic spline setup over n knots t[] with 3D points pts[]. Writes the second derivatives to coef[].
 * Used for the walking paths.
 */
void fn_1_6030(f32 *t, Vec *pts, Vec *coef, s32 n)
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

/* Evaluates the spline of fn_1_6030 at x. */
Vec fn_1_665C(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n)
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
f32 fn_1_6954(s32 a, s32 b)
{
    return (f32)a / (f32)b;
}

/* 1 - cos(quarter turn * a/b). */
f32 fn_1_69AC(s32 a, s32 b)
{
    return 1.0 - cos(M_PI * (0.5f * a) / b);
}

/* sin(quarter turn * a/b). */
f32 fn_1_6A5C(s32 a, s32 b)
{
    return sin(M_PI * (0.5f * a) / b);
}

/* Smooth step: 1 - (1 + cos(pi * a/b)) / 2. */
f32 fn_1_6AFC(s32 a, s32 b)
{
    return 1.0 - 0.5 * (1.0 + cos(M_PI * a / b));
}

/* Lerp between two points. */
Vec fn_1_6BBC(f32 t, Vec *a, Vec *b)
{
    Vec out;

    out.x = a->x + t * (b->x - a->x);
    out.y = a->y + t * (b->y - a->y);
    out.z = a->z + t * (b->z - a->z);
    return out;
}

/* Debug camera driven by pad 4 (prints its values on screen). Not called. */
void fn_1_6C34(M715GAME *game)
{
    Vec v;

    fontcolor = 3;
    if (HuPadTrigL[0] == 0) {
        game->cam.rot.x -= HuPadStkY[0] / 56.0f;
        game->cam.rot.y += HuPadStkX[0] / 56.0f;
        print8(16, 60, 1.5f, "RotX (L-stk) : %.1f", game->cam.rot.x);
        print8(16, 75, 1.5f, "RotY (L-stk) : %.1f", game->cam.rot.y);
    } else {
        game->cam.center.x += HuPadStkX[0] / 56.0f;
        game->cam.center.z -= HuPadStkY[0] / 56.0f;
        if (HuPadBtn[0] & 0x800) {
            game->cam.center.y += 1.0f;
        }
        if (HuPadBtn[0] & 0x400) {
            game->cam.center.y -= 1.0f;
        }
        print8(16, 60, 1.5f, "PosX (L-trg+L-stkLR) : %.1f", game->cam.center.x);
        print8(16, 75, 1.5f, "PosZ (L-trg+L-stkUD) : %.1f", game->cam.center.z);
        print8(16, 90, 1.5f, "PosY (L-trg+Y/X-btn) : %.1f", game->cam.center.y);
    }
    game->cam.zoom = game->cam.zoom - 10.0 * (HuPadSubStkY[0] / 44.0f);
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
s32 fn_1_7158(s32 se, s16 model, s16 cam)
{
    s32 h;
    s32 panMin = 0x30;
    s32 pan;
    s32 panMax = 0x50;
    f32 scale = 576.0f / (panMax - panMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3DMODEL) + 0xCC);
    Vec scr;
    f32 sx;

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
    return h;
}

/* Same with a distance based volume. */
s32 fn_1_72E8(s32 se, s16 model, s16 cam)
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


/* Pans and fades the character voices by on-screen position; knocked-off players fade out. */
void fn_1_7530(M715GAME *game)
{
    s32 panMin = 0x30;
    s32 pan;
    s32 panMax = 0x50;
    f32 panScale = 576.0f / (panMax - panMin);
    s32 volMin = 0x68;
    s32 volMax = 0x7F;
    f32 volScale = 800.0f / (volMax - volMin);
    s32 i;
    Vec pos;
    Vec scr;
    f32 depth;
    s32 vol;
    s32 timer;
    f32 sx;
    f32 ratio;

    for (i = 0; i < 4; i++) {
        pos = *(Vec *)((u8 *)Hu3DData + game->chars[i].model * sizeof(HU3D_MODEL) + 0xCC);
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
        } else if (depth > 800.0f) {
            depth = 800.0f;
        }
        vol = volMin + (s32)(depth / volScale);
        if (game->chars[i].state == 7) {
            timer = game->chars[i].timer;
            if (timer > 45) {
                timer = 45;
            }
            ratio = timer / 45.0f;
            vol = vol - vol * ratio;
        }
        CharModelVoiceVolSet(game->chars[i].charNo, vol);
    }
}

/* COM voice brain reset. */
void fn_1_78F8(M715GAME *game, M715CTRL *ctrl)
{
    ctrl->state = 0;
}

/* COM voice brain: returns 1 while shouting, 0 once done, -1 while waiting. */
s32 fn_1_7904(M715GAME *game, M715CTRL *ctrl)
{
    s32 result = -1;

    switch (ctrl->state) {
        case 0:
            fn_1_79BC(game, ctrl);
            ctrl->state++;
            break;
        case 1:
            if (ctrl->wait != 0) {
                result = 1;
                ctrl->wait--;
            } else {
                result = 0;
                ctrl->state++;
            }
            break;
        case 2:
            break;
    }
    return result;
}

void fn_1_79B0(M715GAME *game, M715CTRL *ctrl)
{
    ctrl->state = 0;
}

/* Picks how long a COM player shouts, by difficulty. */
void fn_1_79BC(M715GAME *game, M715CTRL *ctrl)
{
    switch (ctrl->dif) {
        case 0:
            ctrl->wait = frandmod(3) + 3;
            break;
        case 1:
            ctrl->wait = frandmod(3) + 3;
            if (game->stage.boss->hits > 16) {
                if ((u32)frandmod(10) < 5) {
                    ctrl->wait = frandmod(3) + 1;
                } else {
                    ctrl->wait = frandmod(3) + 2;
                }
            }
            break;
        case 2:
            ctrl->wait = frandmod(3) + 3;
            if (game->stage.boss->hits > 16) {
                ctrl->wait = frandmod(3) + 1;
            }
            break;
        case 3:
            ctrl->wait = 1;
            if (game->stage.boss->hits < 10) {
                ctrl->wait = frandmod(3) + 3;
            } else if (game->stage.boss->hits < 17) {
                ctrl->wait = frandmod(2) + 2;
            } else if (game->stage.boss->hits < 23) {
                ctrl->wait = frandmod(2) + 1;
            }
            break;
    }
}
