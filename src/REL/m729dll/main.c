#include "math.h"
#include "REL/m729dll.h"

M729GAME lbl_1_bss_10;
s32 lbl_1_bss_C;
s32 lbl_1_bss_8;

MGSEQPARAM lbl_1_data_0 = { 30, 2, fn_1_D8, fn_1_16C, fn_1_854, fn_1_8D8, fn_1_9D4, fn_1_B28, fn_1_DE4, fn_1_1098, fn_1_10D8 };

s16 lbl_1_bss_0[4];


/* Entry point of the REL. */
void ObjectSetup(void)
{
    lbl_1_bss_10.objman = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_0);
}

/* Init mode. */
void fn_1_D8(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;

    fn_1_1124(game);
    fn_1_19C8(game);
    fn_1_1560(game);
    fn_1_1C54(game);
    fn_1_6B00(game);
    fn_1_2B10(game);
    fn_1_4884(game);
    fn_1_184C(game);
    game->seq.step = 0;
    game->seq.timer = 90;
    lbl_1_bss_C = -1;
    MgActorExec();
    MgSeqModeNext();
}

/* Fade in mode: the camera swoops in and the team players are turned to face the arena. */
void fn_1_16C(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;
    M729SEQ *seq = &game->seq;
    Vec eye[3];
    Vec tgt[3];
    Vec dir;
    Vec axisX = { -1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };
    s32 i;
    f32 t;

    switch (seq->step) {
        case 0:
            if (seq->timer == 90) {
                MgSeqModeChangeOff();
            }
            seq->timer--;
            if (seq->timer == 60) {
                fn_1_2E18(game, 0);
            }
            if (seq->timer == 0) {
                seq->step++;
            }
            break;
        case 1: {
            f32 dotY;
            f32 dotX;
            f32 acY;
            f32 ay;
            f32 acX;
            f32 ax;

            {
                Vec init = { 130.0f, 140.0f, 130.0f };
                Vec *p = &init;

                eye[0] = *p;
            }
            {
                Vec init = { 0.0f, 2000.0f, 1100.0f };
                Vec *p = &init;

                eye[1] = *p;
            }
            {
                Vec init = { -640.0f, 210.0f, -640.0f };
                Vec *p = &init;

                tgt[0] = *p;
            }
            {
                Vec init = { 0.0f, 0.0f, -135.0f };
                Vec *p = &init;

                tgt[1] = *p;
            }
            t = fn_1_882C(seq->timer, 60);
            eye[2] = fn_1_88EC(t, &eye[0], &eye[1]);
            tgt[2] = fn_1_88EC(t, &tgt[0], &tgt[1]);
            PSVECSubtract(&eye[2], &tgt[2], &dir);
            game->cam.zoom = PSVECMag(&dir);
            PSVECNormalize(&dir, &dir);
            game->cam.center = tgt[2];
            dotY = PSVECDotProduct(&axisY, &dir);
            acY = acos(dotY);
            ay = acY;
            game->cam.rot.x = (180.0f * ay) / M_PI - 90.0;
            dotX = PSVECDotProduct(&axisX, &dir);
            acX = acos(dotX);
            ax = acX;
            game->cam.rot.y = (180.0f * ax) / M_PI - 90.0;
            game->cam.rot.z = 0.0f;
            omCameraViewSetMulti(1, &game->cam);
            seq->timer++;
            if (seq->timer > 60) {
                for (i = 0; i < 3; i++) {
                    game->team[i]->mg->actor->gravity = game->team[i]->gravity;
                    seq->timer = 90;
                }
                seq->step++;
            }
            break;
        }
        case 2:
            seq->timer--;
            t = (1000.0f - game->team[0]->mg->actor->pos.y) / 950.0f;
            if (t < 0.0f) {
                t = 0.0f;
            }
            Hu3DShadowMultiTPLvlSet(0.3f * t, 1);
            if (seq->timer == 0) {
                for (i = 0; i < 3; i++) {
                    seq->rot[i] = game->team[i]->mg->actor->rotY;
                    seq->saved[i] = game->team[i]->mg->omObj->mtnId[0];
                    game->team[i]->mg->omObj->mtnId[0] = game->team[i]->mg->omObj->mtnId[1];
                    CharMotionShiftSet(game->team[i]->charNo, game->team[i]->motions[5], 0.0f, 8.0f,
                        M729_ATTR_MOT_LOOP);
                }
                Hu3DShadowMultiTPLvlSet(0.3f, 1);
                seq->timer = 30;
                seq->step++;
            }
            break;
        case 3:
            seq->timer--;
            t = fn_1_8684(seq->timer, 30);
            for (i = 0; i < 3; i++) {
                game->team[i]->mg->actor->rotY = seq->rot[i] * t;
            }
            if (seq->timer == 0) {
                for (i = 0; i < 3; i++) {
                    game->team[i]->mg->omObj->mtnId[0] = seq->saved[i];
                    CharMotionShiftSet(game->team[i]->charNo, game->team[i]->motions[0], 0.0f, 8.0f,
                        M729_ATTR_MOT_LOOP);
                }
                seq->step++;
            }
            break;
        case 4:
            seq->step = 0;
            seq->timer = 0;
            MgSeqModeChangeOn();
            MgSeqModeNext();
            break;
    }
    fn_1_3C34(game);
    MgActorExec();
    fn_1_902C(game);
}

/* Start mode: BGM and the "GO" count. */
void fn_1_854(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;
    M729SEQ *seq = &game->seq;

    if (lbl_1_bss_C == -1) {
        lbl_1_bss_C = HuAudBGMPlay(0x39);
    }
    switch (seq->step) {
        case 0:
        case 1:
        case 2:
            break;
    }
    fn_1_3C34(game);
    fn_1_902C(game);
}

/* Main mode. Ends when all three team players are caught. */
void fn_1_8D8(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;
    s32 i;

    if (frame == 0) {
        fn_1_4BE4(game);
        fn_1_1EE8(game);
        for (i = 0; i < 3; i++) {
            MgPlayerAttrReset(game->team[i]->mg, 1);
        }
        fn_1_18C8(game);
        game->seq.teamWon = 1;
    }
    for (i = 0; i < 3; i++) {
        if (game->team[i]->caught == 0) {
            break;
        }
    }
    if (i == 3) {
        MgSeqModeNext();
    }
    fn_1_2398(game);
    fn_1_3C34(game);
    fn_1_61F8(game);
    fn_1_73F4(game);
    fn_1_7824(game);
    fn_1_902C(game);
    MgActorExec();
}

/* Finish mode: time is up or everybody is caught. */
void fn_1_9D4(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;
    M729SEQ *seq = &game->seq;
    s32 i;

    if (lbl_1_bss_C != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_C, 1000);
        lbl_1_bss_C = -1;
    }
    fn_1_193C(game);
    fn_1_2074(game);
    if ((u32)MgSeqTimerValueGet() == 0) {
        fn_1_3B54(game);
    }
    fn_1_5EE8(game);
    for (i = 0; i < 3; i++) {
        if (game->team[i]->caught == 0) {
            MgPlayerAttrSet(game->team[i]->mg, 1);
        }
    }
    CharMotionShiftSet(game->solo->charNo, game->solo->motions[5], 0.0f, 8.0f, M729_ATTR_MOT_LOOP);
    fn_1_2398(game);
    fn_1_3C34(game);
    fn_1_61F8(game);
    fn_1_73F4(game);
    fn_1_7824(game);
    MgActorExec();
    fn_1_902C(game);
    MgSeqModeNext();
}

/* PreWin mode: the solo player turns to the camera, then the result is decided. */
void fn_1_B28(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;
    M729SEQ *seq = &game->seq;
    s32 ready = 0;
    s32 won;
    s32 i;

    if (frame <= 30) {
        Hu3DModelRotSet(game->solo->mdl, 0.0f, 90.0f - 45.0f * fn_1_8684(frame, 30), 0.0f);
        if (frame == 30) {
            CharMotionShiftSet(game->solo->charNo, game->solo->motions[0], 0.0f, 8.0f, M729_ATTR_MOT_LOOP);
        }
    }
    if (frame >= 180) {
        for (i = 0; i < 3; i++) {
            if (game->team[i]->state == 0) {
                break;
            }
        }
        if (i == 3) {
            ready = 1;
        }
    }
    if (ready == 1) {
        for (i = 0; i < 3; i++) {
            if (game->team[i]->caught == 0) {
                break;
            }
        }
        if (i == 3) {
            won = 0;
        } else {
            won = 1;
        }
        game->seq.teamWon = won;
        if (game->seq.teamWon == 0) {
            s32 no;

            MgSeqWinSet(game->solo->charNo, -1, -1, -1);
            no = game->solo->no;
            if (!_CheckFlag(0x10010)) {
                GwPlayer[no].mgCoinBonus = 10;
            }
        } else {
            s32 no1;
            s32 no2;
            s32 no3;

            MgSeqWinSet(game->team[0]->charNo, game->team[1]->charNo, game->team[2]->charNo, -1);
            no1 = game->team[0]->no;
            if (!_CheckFlag(0x10010)) {
                GwPlayer[no1].mgCoinBonus = 10;
            }
            no2 = game->team[1]->no;
            if (!_CheckFlag(0x10010)) {
                GwPlayer[no2].mgCoinBonus = 10;
            }
            no3 = game->team[2]->no;
            if (!_CheckFlag(0x10010)) {
                GwPlayer[no3].mgCoinBonus = 10;
            }
        }
        MgSeqModeNext();
    }
    fn_1_2398(game);
    fn_1_3C34(game);
    fn_1_61F8(game);
    fn_1_7824(game);
    fn_1_902C(game);
    MgActorExec();
}

/* Winner mode. */
void fn_1_DE4(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;
    M729SEQ *seq = &game->seq;
    s32 i;

    if (frame == 0) {
        seq->step = 0;
        seq->timer = 120;
    }
    switch (seq->step) {
        case 0:
            if (game->seq.teamWon == 0) {
                CharMotionShiftSet(game->solo->charNo, game->solo->motions[3], 0.0f, 8.0f, 0);
                Hu3DMotionShiftSet(game->spin.mdlA, game->spin.motA[1], 0.0f, 8.0f, 0);
                for (i = 0; i < 3; i++) {
                    if (game->team[i]->caught == 0) {
                        CharMotionShiftSet(game->team[i]->charNo, game->team[i]->motions[4], 0.0f, 8.0f, 0);
                    }
                }
            } else {
                CharMotionShiftSet(game->solo->charNo, game->solo->motions[4], 0.0f, 8.0f, 0);
                Hu3DMotionShiftSet(game->spin.mdlA, game->spin.motA[2], 0.0f, 8.0f, 0);
                for (i = 0; i < 3; i++) {
                    if (game->team[i]->caught == 0) {
                        CharMotionShiftSet(game->team[i]->charNo, game->team[i]->motions[3], 0.0f, 8.0f, 0);
                    }
                }
            }
            seq->step++;
            break;
        case 1:
            if (game->seq.teamWon == 1 && frame > 50 && frame < 65) {
                Vec pos;

                Hu3DModelPosGet(game->spin.mdlA, &pos);
                pos.z -= 2.0f;
                Hu3DModelPosSetV(game->spin.mdlA, &pos);
            }
            break;
    }
    fn_1_3C34(game);
    fn_1_7824(game);
    fn_1_902C(game);
    MgActorExec();
}

void fn_1_1098(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;

    fn_1_3C34(game);
    fn_1_902C(game);
    MgActorExec();
}

void fn_1_10D8(s16 mode, s16 frame)
{
    M729GAME *game = &lbl_1_bss_10;

    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    fn_1_1980(game);
    omOvlReturnEx(1, 1);
}

/* Camera setup and the shadow camera. */
void fn_1_1124(M729GAME *game)
{
    Vec shadowPos;
    Vec shadowTarget;
    Vec shadowUp;
    Vec dir;
    Vec axisX = { -1.0f, 0.0f, 0.0f };
    Vec axisY = { 0.0f, 1.0f, 0.0f };
    Vec eye;
    Vec target;
    OMOBJ *obj;
    f32 dotY;
    f32 dotX;
    f32 angY;
    f32 ax;
    f32 angX;
    f32 ay;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 35.0f, 20.0f, 30000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    obj = omAddObjEx(game->objman, 0x7FDA, 0, 0, -1, omOutViewMulti);
    obj->work[0] = 1;
    {
        Vec v = { 130.0f, 140.0f, 130.0f };
        Vec *p = &v;

        eye = *p;
    }
    {
        Vec v = { -640.0f, 210.0f, -640.0f };
        Vec *p = &v;

        target = *p;
    }
    PSVECSubtract(&eye, &target, &dir);
    game->cam.zoom = PSVECMag(&dir);
    PSVECNormalize(&dir, &dir);
    game->cam.center = target;
    dotY = PSVECDotProduct(&axisY, &dir);
    angY = acos(dotY);
    ax = angY;
    game->cam.rot.x = (180.0f * ax) / M_PI - 90.0;
    dotX = PSVECDotProduct(&axisX, &dir);
    angX = acos(dotX);
    ay = angX;
    game->cam.rot.y = (180.0f * ay) / M_PI - 90.0;
    game->cam.rot.z = 0.0f;
    omCameraViewSetMulti(1, &game->cam);
    Hu3DShadowMultiCreate(15.0f, 4000.0f, 5000.0f, 1);
    Hu3DShadowMultiTPLvlSet(0.3f, 1);
    {
        Vec v = { 0.0f, 4900.0f, 1.0f };
        Vec *p = &v;

        shadowPos = *p;
    }
    {
        Vec v = { 0.0f, 1.0f, 0.0f };
        Vec *p = &v;

        shadowUp = *p;
    }
    {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Vec *p = &v;

        shadowTarget = *p;
    }
    Hu3DShadowMultiPosSet(&shadowPos, &shadowUp, &shadowTarget, 1);
    Hu3DShadowMultiSizeSet(0x1E0, 1);
}

/* Two lights. */
void fn_1_1560(M729GAME *game)
{
    {
        Vec v = { 0.0f, 350.0f, 0.0f };
        Vec *p = &v;

        game->lightPos = *p;
    }
    {
        Vec v = { 0.0f, -1.0f, 1.0f };
        Vec *p = &v;

        game->lightDir = *p;
    }
    {
        GXColor c = { 0x7F, 0x33, 0x26, 0x00 };
        GXColor *p = &c;

        game->lightCol = *p;
    }
    PSVECNormalize(&game->lightDir, &game->lightDir);
    game->light[0] = Hu3DGLightCreateV(&game->lightPos, &game->lightDir, &game->lightCol);
    Hu3DGLightPointSet(game->light[0], 500.0f, 0.5f, 2);
    Hu3DGLightStaticSet(game->light[0], 1);
    {
        Vec v = { 0.0f, 3200.0f, 4000.0f };
        Vec *p = &v;

        game->lightPos = *p;
    }
    {
        Vec v = { 0.0f, -1.6f, -2.0f };
        Vec *p = &v;

        game->lightDir = *p;
    }
    {
        GXColor c = { 0x7F, 0x7F, 0x7F, 0x00 };
        GXColor *p = &c;

        game->lightCol = *p;
    }
    PSVECNormalize(&game->lightDir, &game->lightDir);
    game->light[1] = Hu3DGLightCreateV(&game->lightPos, &game->lightDir, &game->lightCol);
    Hu3DGLightStaticSet(game->light[1], 1);
}

/* Mic listener: one of three spoken words gives a command (score of at least 3000). */
void fn_1_1794(MCResponse_s *resp)
{
    M729GAME *game = &lbl_1_bss_10;

    if (resp->status != 0 || resp->count == 0) {
        return;
    }
    if (resp->score < 3000) {
        return;
    }
    switch (resp->result[0]) {
        case 0:
            fn_1_6FE8(game, 1);
            break;
        case 1:
            fn_1_6FE8(game, 2);
            break;
        case 2:
            fn_1_6FE8(game, 3);
            break;
    }
}

char lbl_1_data_28[] = "/mic/ctx/m729_words";

/* Mic setup (skipped when the solo player is a COM). */
void fn_1_184C(M729GAME *game)
{
    if (game->solo->com->iscom == 0) {
        game->mcHandle = HuMCInit(0);
        HuMCConfThresholdSet(100);
        HuMCSelWinCreate(-10000.0f, -10002.0f);
        game->mcContext = HuMCContextCreate(lbl_1_data_28);
    }
}

void fn_1_18C8(M729GAME *game)
{
    if (game->solo->com->iscom == 0) {
        HuMCSelWinItemSet(0x2D000D, 3, (s16)game->solo->padNo);
        HuMCListenerCreate(game->mcContext, fn_1_1794, (u8)game->solo->padNo);
    }
}

void fn_1_193C(M729GAME *game)
{
    if (game->solo->com->iscom == 0) {
        HuMCSelWinKill();
        HuMCListenerKill();
    }
}

void fn_1_1980(M729GAME *game)
{
    if (game->solo->com->iscom == 0) {
        HuMCContextKill(game->mcContext);
        HuMCClose();
    }
}

u32 lbl_1_data_3C[14] = { 0x006B0000, 0x006B0001, 0x006B0002, 0x006B0003, 0x006B0006, 0x006B0007, 0x006B0008, 0x006B0009,
    0x006B0010, 0x006B000B, 0x006B0014, 0x006B0016, 0x006B0017, 0x006B000A };
struct {
    s32 mdl;
    s32 data;
} lbl_1_data_74[8] = { { 9, 0x6B000C }, { 9, 0x6B000D }, { 9, 0x6B000E }, { 9, 0x6B000F }, { 8, 0x6B0011 },
    { 8, 0x6B0012 }, { 8, 0x6B0013 }, { 10, 0x6B0015 } };
/* Loads the stage models, the joint motions and the collision models. */
void fn_1_19C8(M729GAME *game)
{
    s32 i;
    s16 mdl;

    for (i = 0; i < 14; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_3C[i], HU_MEMNUM_OVL, HEAP_DATA));
        game->mdl[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, M729_ATTR_MOT_PAUSE);
    }
    for (i = 0; i < 8; i++) {
        game->jointMotion[i] = Hu3DJointMotion(game->mdl[lbl_1_data_74[i].mdl],
            HuDataSelHeapReadNum(lbl_1_data_74[i].data, HU_MEMNUM_OVL, HEAP_DATA));
    }
    for (i = 0; i < 2; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x6B0004 + i, HU_MEMNUM_OVL, HEAP_DATA));
        game->colMdl[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, M729_ATTR_MOT_PAUSE);
    }
    MgActorColMapInit(game->colMdl, 2, 20);
}

/* Spinner, its collision actor and the particles. */
void fn_1_1C54(M729GAME *game)
{
    M729SPIN *spin = &game->spin;
    Vec pos = { 0.0f, 200.0f, -690.0f };
    MGACTOR_PARAM param;
    s16 m;

    spin->mdl[0] = game->mdl[1];
    spin->mdl[1] = game->colMdl[0];
    spin->mdl[2] = game->mdl[3];
    spin->mdl[3] = game->mdl[2];
    spin->flip = 1;
    spin->speed = 0.0f;
    spin->angle = 0.0f;
    spin->timer = 0;
    spin->unk24 = 0;
    Hu3DModelAttrReset(game->mdl[0], 1);
    Hu3DModelAttrReset(game->mdl[0], M729_ATTR_MOT_PAUSE);
    Hu3DModelAttrSet(game->mdl[0], M729_ATTR_MOT_LOOP);
    Hu3DModelAttrReset(spin->mdl[0], 1);
    Hu3DModelAttrReset(spin->mdl[2], 1);
    Hu3DModelAttrReset(spin->mdl[3], 1);
    Hu3DModelShadowMapSet(spin->mdl[0]);
    m = game->mdl[9];
    spin->mdlA = m;
    spin->motA = game->jointMotion;
    Hu3DModelPosSetV(m, &pos);
    Hu3DModelAttrReset(m, 1);
    Hu3DModelAttrReset(m, M729_ATTR_MOT_PAUSE);
    Hu3DModelAttrSet(m, M729_ATTR_MOT_LOOP);
    Hu3DMotionSet(m, spin->motA[0]);
    m = game->mdl[6];
    spin->mdlB = m;
    Hu3DModelPosSet(m, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(m, 1);
    Hu3DModelAttrReset(m, M729_ATTR_MOT_LOOP);
    Hu3DModelAttrSet(m, M729_ATTR_MOT_PAUSE);
    Hu3DMotionTimeSet(m, 8.0f);
    fn_1_2924();
    spin->mdlLink = Hu3DModelLink(game->mdl[6]);
    Hu3DModelAttrSet(spin->mdlLink, 1);
    Hu3DModelAttrSet(spin->mdlLink, M729_ATTR_MOT_PAUSE);
    param.height = 150.0f;
    param.radius = 250.0f / 3.0f;
    param.param = 11;
    param.type = 2;
    param.attr = 2;
    param.narrowHook = NULL;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    spin->actor = MgActorCreate(&param, spin->mdlLink);
    pos.y = 0.0f;
    MgActorPosSet(spin->actor, &pos);
    spin->actor->gravity = 0.0f;
}

/* Starts the spinner (first step). */
void fn_1_1EE8(M729GAME *game)
{
    M729SPIN *spin = &game->spin;

    spin->state = 1;
    spin->timer = 16;
    Hu3DMotionTimeSet(spin->mdlB, 8.0f);
    Hu3DMotionStartEndSet(spin->mdlB, 0.0f, 15.0f);
    Hu3DModelAttrSet(spin->mdlB, M729_ATTR_MOT_PAUSE);
    Hu3DMotionShiftSet(spin->mdlA, spin->motA[3], 8.0f, 8.0f, M729_ATTR_MOT_PAUSE);
    lbl_1_bss_8 = HuAudFXPlay(0x5D6);
    HuAudFXPlay(0x5DB);
}

s32 fn_1_1FB8(M729GAME *game)
{
    M729SPIN *spin = &game->spin;

    if (spin->state == 2) {
        spin->state = 3;
        spin->timer = 8;
        spin->flip ^= 1;
        if (spin->flip == 0) {
            Hu3DModelAttrSet(spin->mdlA, 0x40000004);
            Hu3DModelAttrSet(spin->mdlB, 0x40000004);
        } else {
            Hu3DModelAttrReset(spin->mdlA, 0x40000004);
            Hu3DModelAttrReset(spin->mdlB, 0x40000004);
        }
        HuAudFXPlay(0x5DB);
        return 1;
    }
    return 0;
}

void fn_1_2074(M729GAME *game)
{
    M729SPIN *spin = &game->spin;

    spin->state = 4;
    if (spin->flip != 0) {
        Hu3DMotionStartEndSet(spin->mdlB, 8.0f, 15.0f);
        Hu3DMotionStartEndSet(spin->mdlA, 8.0f, 15.0f);
        Hu3DModelAttrSet(spin->mdlB, 0x40000004);
        Hu3DModelAttrSet(spin->mdlA, 0x40000004);
    } else {
        Hu3DMotionStartEndSet(spin->mdlB, 0.0f, 8.0f);
        Hu3DMotionStartEndSet(spin->mdlA, 0.0f, 8.0f);
        Hu3DModelAttrReset(spin->mdlB, 0x40000004);
        Hu3DModelAttrReset(spin->mdlA, 0x40000004);
    }
    Hu3DMotionSpeedSet(spin->mdlA, 0.5f);
    Hu3DMotionSpeedSet(spin->mdlB, 0.5f);
    spin->timer = 16;
    HuAudFXPlay(0x5DB);
}

/* Turns the spinner models. */
void fn_1_21B4(M729GAME *game)
{
    M729SPIN *spin = &game->spin;

    spin->angle += spin->speed;
    while (spin->angle >= 180.0f) {
        spin->angle -= 360.0f;
    }
    while (spin->angle < -180.0f) {
        spin->angle += 360.0f;
    }
    Hu3DModelRotSet(spin->mdl[0], 0.0f, spin->angle, 0.0f);
    Hu3DModelRotSet(spin->mdl[1], 0.0f, spin->angle, 0.0f);
    Hu3DModelRotSet(spin->mdl[2], 0.0f, -spin->angle, 0.0f);
    Hu3DModelRotSet(spin->mdl[3], 0.0f, spin->angle, 0.0f);
}

/* Players standing on the spinner are carried around by it. */
void fn_1_22F4(M729GAME *game)
{
    M729SPIN *spin = &game->spin;
    MGACTOR *actor;
    s32 i;

    for (i = 0; i < 3; i++) {
        actor = game->team[i]->mg->actor;

        if ((actor->colGroundAttr & 0x407F) != 0) {
            f32 rot;

            MgActorRotYGet(actor, &rot);
            rot += spin->speed;
            MgActorRotYSet(actor, rot);
        }
    }
}

/* Spinner: per-frame state machine. */
void fn_1_2398(M729GAME *game)
{
    M729SPIN *spin = &game->spin;

    switch (spin->state) {
        case 0:
            break;
        case 1:
            if (spin->motA[3] == (s16)Hu3DMotionIDGet(spin->mdlA)) {
                if (spin->timer > 16) {
                    spin->timer--;
                } else if (spin->timer == 16) {
                    Hu3DModelAttrReset(spin->mdlB, 0x40000004);
                    Hu3DModelAttrReset(spin->mdlA, M729_ATTR_MOT_PAUSE);
                    Hu3DModelAttrReset(spin->mdlB, M729_ATTR_MOT_PAUSE);
                    Hu3DMotionSpeedSet(spin->mdlA, 0.5f);
                    Hu3DMotionSpeedSet(spin->mdlB, 0.5f);
                    spin->timer--;
                } else {
                    spin->timer--;
                    spin->speed = 2.0 / M_PI * fn_1_8684(16 - spin->timer, 16);
                    if (spin->timer == 0) {
                        spin->state = 2;
                        Hu3DMotionSpeedSet(spin->mdlA, 1.0f);
                        Hu3DMotionSpeedSet(spin->mdlB, 1.0f);
                        Hu3DMotionStartEndSet(spin->mdlA, 0.0f, 15.0f);
                        Hu3DMotionStartEndSet(spin->mdlB, 0.0f, 15.0f);
                    }
                }
            }
            break;
        case 2: {
            f32 s = 0.98f - 0.02 * sin(M_PI * (360.0f * fn_1_8684(spin->unk24, 90)) / 180.0);

            Hu3DModelScaleSet(spin->mdlA, 1.0f, s, 1.0f);
            if (spin->unk24 < 90) {
                spin->unk24++;
            } else {
                spin->unk24 = 0;
            }
            break;
        }
        case 3: {
            f64 s;

            spin->timer--;
            spin->speed = 4.0 / M_PI * fn_1_8684(spin->timer, 16);
            if (spin->flip == 0) {
                s = -2.0 / M_PI + spin->speed;
            } else {
                s = 2.0 / M_PI - spin->speed;
            }
            spin->speed = s;
            if (spin->timer == 0) {
                spin->state = 2;
            }
            break;
        }
        case 4:
            if (spin->timer > 0) {
                spin->timer--;
                spin->speed = 2.0 / M_PI * fn_1_8684(spin->timer, 16);
            } else if (Hu3DMotionEndCheck(spin->mdlB) == 1) {
                if (spin->timer != 0) {
                    spin->timer--;
                } else {
                    Hu3DMotionShiftSet(spin->mdlA, spin->motA[0], 0.0f, 8.0f, M729_ATTR_MOT_LOOP);
                    Hu3DMotionSpeedSet(spin->mdlA, 1.0f);
                    spin->state = 0;
                }
                if (lbl_1_bss_8 != -1) {
                    HuAudFXStop(lbl_1_bss_8);
                    lbl_1_bss_8 = -1;
                }
            }
            break;
    }
    if (spin->state != 0) {
        fn_1_21B4(game);
        fn_1_22F4(game);
    }
}

HU3D_PARMAN_PARAM lbl_1_data_B4 = { 75, { 0, 0 }, 4.0f, 30.0f, 15.0f, { 0.0f, 0.0f, 0.0f }, 2.0f, 1.01f, 75.0f, 0.99f, 2,
    { { 0x30, 0x30, 0x08, 0xFF }, { 0x40, 0x30, 0x08, 0xFF }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } },
    { { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 }, { 0, 0, 0, 0 } } };

/* Four particle managers around the spinner. */
void fn_1_2924(void)
{
    Vec parPos[4] = { { 265.0f, 410.0f, -610.0f }, { 610.0f, 410.0f, -270.0f }, { -265.0f, 410.0f, -610.0f },
        { -610.0f, 410.0f, -270.0f } };
    ANIMDATA *anim;
    s32 i;

    Hu3DParManInit();
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x6B0018, HU_MEMNUM_OVL, HEAP_DATA));
    for (i = 0; i < 4; i++) {
        lbl_1_bss_0[i] = Hu3DParManCreate(anim, 300, &lbl_1_data_B4);
        Hu3DParManAttrSet(lbl_1_bss_0[i], 100);
        Hu3DParticleBlendModeSet(Hu3DParManModelIDGet(lbl_1_bss_0[i]), 1);
        Hu3DParManRotSet(lbl_1_bss_0[i], -90.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(Hu3DParManModelIDGet(lbl_1_bss_0[i]), 1);
        Hu3DModelLayerSet(Hu3DParManModelIDGet(lbl_1_bss_0[i]), 7);
        Hu3DParManPosSet(lbl_1_bss_0[i], parPos[i].x, parPos[i].y, parPos[i].z);
    }
}

/* Two chasers: models, attack link, sprites, particles. */
void fn_1_2B10(M729GAME *game)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        M729MOB *mob = &game->mob[i];
        s16 mdl;

        mob->no = i;
        mob->actor = NULL;
        mob->mdl = mdl = i == 0 ? game->mdl[8] : Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_3C[8], HU_MEMNUM_OVL, HEAP_DATA));
        mob->motions = game->jointMotion;
        Hu3DModelScaleSet(mdl, 1.25f, 1.25f, 1.25f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, M729_ATTR_MOT_PAUSE);
        Hu3DModelAttrSet(mdl, M729_ATTR_MOT_LOOP);
        mdl = Hu3DModelLink(game->mdl[7]);
        mob->mdlAttack = mdl;
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, i == 1 ? 0.0f : 90.0f, 0.0f);
        mob->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x6B0018, HU_MEMNUM_OVL, HEAP_DATA));
        fn_1_427C(game, i);
        fn_1_2CDC(game, i);
    }
}

/* Puts chaser no on its start spot. */
void fn_1_2CDC(M729GAME *game, s16 no)
{
    M729MOB *mob = &game->mob[no];
    Vec pos[2] = { { -650.0f, 0.0f, -650.0f }, { 650.0f, 0.0f, -650.0f } };
    f32 rot[2] = { 45.0f, -45.0f };

    mob->state = 0;
    mob->pos = pos[no];
    mob->rotY = rot[no];
    Hu3DModelPosSetV(mob->mdl, &mob->pos);
    Hu3DModelRotSet(mob->mdl, 0.0f, mob->rotY, 0.0f);
    Hu3DMotionSet(mob->mdl, mob->motions[4]);
    Hu3DModelAttrSet(mob->mdl, M729_ATTR_MOT_LOOP);
    mob->timer = frandmod(300) + 120;
}

void fn_1_2E18(M729GAME *game, s16 no)
{
    M729MOB *mob = &game->mob[no];

    mob->state = 1;
    Hu3DMotionShiftSet(mob->mdl, mob->motions[6], 0.0f, 8.0f, 0);
    Hu3DModelAttrReset(mob->mdl, M729_ATTR_MOT_LOOP);
    mob->wait = 15;
}

/* Picks which chaser may go next (-1 when none). */
s16 fn_1_2EA4(M729GAME *game)
{
    s16 pick = -1;
    s16 i;

    for (i = 0; i < 2; i++) {
        if (game->mob[i].state >= 2 && game->mob[i ^ 1].state < 2) {
            pick = i ^ 1;
            break;
        }
    }
    if (pick == -1 && game->mob[0].state < 2 && game->mob[1].state < 2) {
        pick = (u32)frandmod(10) < 5 ? 0 : 1;
    }
    return pick;
}

/* Voice command 2: sends a chaser after the team. */
s32 fn_1_2F88(M729GAME *game)
{
    s16 pick;

    if ((u32)MgSeqTimerValueGet() < 60) {
        return 0;
    }
    pick = fn_1_2EA4(game);
    if (pick != -1) {
        M729MOB *mob = &game->mob[pick];

        mob->state = 2;
        Hu3DMotionStartEndSet(mob->mdlAttack, 0.0f, 14.0f);
        Hu3DMotionTimeSet(mob->mdlAttack, 0.0f);
        Hu3DModelAttrReset(mob->mdlAttack, M729_ATTR_MOT_LOOP);
        Hu3DModelAttrReset(mob->mdlAttack, M729_ATTR_MOT_PAUSE);
        HuAudFXPlay(pick == 0 ? 0x5DC : 0x5DD);
        return 1;
    }
    return 0;
}

/* Chaser: waits for its attack motion to end. */
void fn_1_3118(M729GAME *game, M729MOB *mob)
{
    if (Hu3DMotionEndCheck(mob->mdlAttack) == 1) {
        fn_1_3160(game, mob);
    }
}

/* Chaser: starts running forward along its heading. */
void fn_1_3160(M729GAME *game, M729MOB *mob)
{
    Mtx m;

    mob->timer = 15;
    mob->state = 3;
    mob->hits = 0;
    {
        Vec dir = { 0.0f, 0.0f, 40.0f / 3.0f };
        Vec *p = &dir;

        mob->vel = *p;
    }
    PSMTXRotRad(m, 'Y', 0.017453292f * mob->rotY);
    PSMTXMultVec(m, &mob->vel, &mob->vel);
    Hu3DMotionSet(mob->mdl, mob->motions[5]);
    Hu3DModelAttrSet(mob->mdl, M729_ATTR_MOT_LOOP);
    Hu3DModelShadowSet(mob->mdl);
    fn_1_37D4(game, mob);
}

/* Chaser: the run across the arena (state 3), a sequence of hops in mob->hits phases. */
void fn_1_324C(M729GAME *game, M729MOB *mob)
{
    Vec edge[2] = { { 700.0f, 0.0f, 700.0f }, { -700.0f, 0.0f, 700.0f } };
    f32 t;
    f32 dist;

    switch (mob->hits) {
        case 0:
            mob->timer--;
            PSVECAdd(&mob->pos, &mob->vel, &mob->pos);
            MgActorPosSetRaw(mob->actor, &mob->pos);
            if (mob->timer == 0) {
                mob->from = mob->pos;
                mob->to.x = mob->to.z = -450.0 * sin(M_PI / 4.0);
                if (mob->no != 0) {
                    mob->to.x = -mob->to.x;
                }
                mob->timer = 24;
                mob->hits++;
                fn_1_4434(game, mob->no);
            }
            break;
        case 1:
            mob->timer--;
            t = fn_1_878C(24 - mob->timer, 24);
            mob->pos = fn_1_88EC(t, &mob->from, &mob->to);
            mob->pos.y = 200.0 * sin(M_PI * (180.0f * t) / 180.0);
            MgActorPosSetRaw(mob->actor, &mob->pos);
            if (mob->timer == 0) {
                fn_1_4434(game, mob->no);
                mob->timer = 15;
                mob->hits++;
            } else if (mob->timer == 7) {
                Hu3DMotionStartEndSet(mob->mdlAttack, 29.0f, 49.0f);
                Hu3DMotionTimeSet(mob->mdlAttack, 29.0f);
                HuAudFXPlay(mob->no == 0 ? 0x5DE : 0x5DF);
            }
            break;
        case 2:
            mob->timer--;
            t = fn_1_8684(15 - mob->timer, 15);
            PSVECAdd(&mob->pos, &mob->vel, &mob->pos);
            mob->pos.y = 50.0 * sin(M_PI * (180.0f * t) / 180.0);
            if (mob->pos.y) {
                mob->pos.y = -mob->pos.y;
            }
            MgActorPosSetRaw(mob->actor, &mob->pos);
            if (mob->timer == 0) {
                fn_1_4434(game, mob->no);
                mob->timer = 14;
                mob->hits++;
            }
            break;
        case 3:
            PSVECAdd(&mob->pos, &mob->vel, &mob->pos);
            MgActorPosSetRaw(mob->actor, &mob->pos);
            if (mob->timer-- == 0) {
                fn_1_4434(game, mob->no);
                mob->timer = 14;
            }
            dist = PSVECMag(&mob->pos);
            if (dist > 450.0f) {
                mob->from = mob->pos;
                mob->to = edge[mob->no];
                mob->timer = 30;
                mob->hits++;
            }
            break;
        case 4:
            mob->timer--;
            t = fn_1_8684(30 - mob->timer, 30);
            mob->pos = fn_1_88EC(t, &mob->from, &mob->to);
            mob->pos.y = 200.0 * sin(M_PI * (180.0f * t) / 180.0);
            MgActorPosSetRaw(mob->actor, &mob->pos);
            if (mob->timer == 0) {
                mob->timer = 30;
                mob->hits++;
            }
            break;
        case 5:
            mob->timer--;
            PSVECAdd(&mob->pos, &mob->vel, &mob->pos);
            MgActorPosSetRaw(mob->actor, &mob->pos);
            if (mob->timer == 0) {
                Hu3DModelAttrSet(mob->mdl, 1);
                MgPlayerColDisable(mob->actor);
                mob->actor = NULL;
                Hu3DModelShadowReset(mob->mdl);
                mob->state = 4;
                mob->timer = 255;
            }
            break;
    }
}

int fn_1_37CC(void)
{
    return 0;
}

/* Chaser: creates its collision actor. */
void fn_1_37D4(M729GAME *game, M729MOB *mob)
{
    MGACTOR_PARAM param;
    Vec pos;
    Vec rot;

    param.height = 250.0f;
    param.radius = 125.0f;
    param.param = mob->no + 4;
    param.type = 0;
    param.attr = 2;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_37CC;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    Hu3DModelPosGet(mob->mdl, &pos);
    Hu3DModelRotGet(mob->mdl, &rot);
    mob->actor = MgActorCreate(&param, mob->mdl);
    MgActorPosSet(mob->actor, &pos);
    MgActorRotYSet(mob->actor, rot.y);
    mob->actor->gravity = 0.0f;
}

/* Chaser: enters from the side. */
void fn_1_38A8(M729GAME *game, M729MOB *mob)
{
    Vec start[2] = { { -800.0f, 0.0f, -800.0f }, { 800.0f, 0.0f, -800.0f } };
    Vec stop[2] = { { -650.0f, 0.0f, -650.0f }, { 650.0f, 0.0f, -650.0f } };
    f32 rot[2] = { 45.0f, -45.0f };

    Hu3DModelAttrReset(mob->mdl, 1);
    mob->state = 5;
    mob->pos = start[mob->no];
    mob->rotY = rot[mob->no];
    mob->from = mob->pos;
    mob->to = stop[mob->no];
    Hu3DModelPosSetV(mob->mdl, &mob->pos);
    Hu3DModelRotSet(mob->mdl, 0.0f, mob->rotY, 0.0f);
    Hu3DMotionSet(mob->mdl, mob->motions[4]);
    Hu3DModelAttrSet(mob->mdl, M729_ATTR_MOT_LOOP);
    mob->timer = 45;
}

/* Chaser: slides in, then wakes up. */
void fn_1_3A40(M729GAME *game, M729MOB *mob)
{
    f32 t;

    mob->timer--;
    t = fn_1_8684(45 - mob->timer, 45);
    mob->pos = fn_1_88EC(t, &mob->from, &mob->to);
    Hu3DModelPosSetV(mob->mdl, &mob->pos);
    if (mob->timer == 0) {
        s16 no = mob->no;
        M729MOB *m = &game->mob[no];

        m->state = 1;
        Hu3DMotionShiftSet(m->mdl, m->motions[6], 0.0f, 8.0f, 0);
        Hu3DModelAttrReset(m->mdl, M729_ATTR_MOT_LOOP);
        m->wait = 15;
    }
}

/* Time is up: chasers that were running stop. */
void fn_1_3B54(M729GAME *game)
{
    s16 i;

    for (i = 0; i < 2; i++) {
        M729MOB *mob = &game->mob[i];

        if (mob->state == 3 && mob->hits < 4) {
            if (mob->actor != NULL) {
                MgPlayerColDisable(mob->actor);
            }
            mob->state = 6;
            Hu3DMotionShiftSet(mob->mdl, mob->motions[4], 0.0f, 8.0f, M729_ATTR_MOT_LOOP);
        } else if (mob->state == 2) {
            mob->state = 6;
        }
    }
}

void fn_1_3C30(void)
{
}

/* Chasers: per-frame state machine. */
void fn_1_3C34(M729GAME *game)
{
    s16 i;

    for (i = 0; i < 2; i++) {
        M729MOB *mob = &game->mob[i];

        switch (mob->state) {
            case 0:
                if (mob->timer != 0) {
                    mob->timer--;
                    if (mob->timer == 0) {
                        fn_1_2E18(game, i);
                    }
                }
                break;
            case 1:
                if (mob->wait != 0) {
                    mob->wait--;
                    if (mob->wait == 0) {
                        fn_1_8E88(0x378, mob->mdl, 1);
                    }
                }
                if (Hu3DMotionEndCheck(mob->mdl) == 1) {
                    if (mob->motions[6] == (s16)Hu3DMotionIDGet(mob->mdl)) {
                        fn_1_2CDC(game, i);
                    }
                }
                break;
            case 2:
                fn_1_3118(game, mob);
                break;
            case 3:
                fn_1_324C(game, mob);
                break;
            case 4:
                if (mob->timer != 0) {
                    mob->timer--;
                } else {
                    fn_1_38A8(game, mob);
                }
                break;
            case 5:
                fn_1_3A40(game, mob);
                break;
            case 6:
                break;
        }
    }
}

/* Chaser dust particles. */
void fn_1_427C(M729GAME *game, s16 no)
{
    M729MOB *mob = &game->mob[no];
    M729PARTICLEOBJ *obj;
    s16 par;
    M729SPARK *spark;
    s32 i;

    mob->particle = par = Hu3DParticleCreate(mob->anim, 32);
    Hu3DParticleHookSet(par, (HU3D_PARTICLE_HOOK)fn_1_4720);
    Hu3DParticleBlendModeSet(par, 0);
    Hu3DModelPosSet(par, 0.0f, 0.0f, 0.0f);
    Hu3DModelPosSet(par, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(par, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(par, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(par, 1);
    obj = (M729PARTICLEOBJ *)*(void **)((u8 *)Hu3DData + mob->particle * sizeof(HU3DMODEL) + 0x120);
    obj->user = mob;
    spark = obj->sparks;
    for (i = 0; i < 32;) {
        spark->on = 0;
        spark->decay = 0;
        spark->size = 0.0f;
        spark->vel.x = spark->vel.y = spark->vel.z = 0.0f;
        i++;
        spark++;
    }
    obj->on = 0;
    obj->age = 0;
}

/* Chaser: kicks up a ring of dust puffs. */
void fn_1_4434(M729GAME *game, s16 no)
{
    M729MOB *mob = &game->mob[no];
    M729PARTICLEOBJ *pobj = (M729PARTICLEOBJ *)*(void **)((u8 *)Hu3DData + mob->particle * sizeof(HU3DMODEL) + 0x120);
    M729SPARK *end = pobj->sparks + pobj->count;
    M729SPARK *spark;
    s32 n = 0;

    for (spark = pobj->sparks; spark != end; spark++) {
        if (spark->on == 0) {
            spark->accel = mob->pos;
            spark->vel.x = sin(M_PI * (270.0f + 45.0f * n) / 180.0) * (4.0f + (u32)frandmod(6));
            spark->vel.y = 4.0f;
            spark->vel.z = cos(M_PI * (270.0f + 45.0f * n) / 180.0) * (4.0f + (u32)frandmod(6));
            {
                GXColor c = { 0xE0, 0xE0, 0xE0, 0x7F };
                GXColor *p = &c;

                spark->col = *p;
            }
            spark->f34 = 0.0f;
            spark->size = 60.0f + (u32)frandmod(50);
            spark->f28 = spark->size;
            spark->on = 1;
            n++;
            if (n == 8) {
                break;
            }
        }
    }
    fn_1_8E88(0x377, mob->mdl, 1);
}

/* Particle hook: puffs slow down and fade. */
void fn_1_4720(void *model, M729PARTICLEOBJ *obj)
{
    M729SPARK *end = obj->sparks + obj->count;
    M729SPARK *spark = obj->sparks;
    s32 a;

    for (; spark != end; spark++) {
        if (spark->on != 0) {
            spark->vel.x *= 0.95f;
            spark->vel.y *= 0.99f;
            spark->vel.z *= 0.95f;
            PSVECAdd(&spark->vel, &spark->accel, &spark->accel);
            a = (s32)(spark->col.a - 4.0f);
            if (a < 1) {
                a = 0;
                spark->size = 0.0f;
                spark->on = 0;
            }
            spark->col.a = a;
            spark->size = spark->f28;
            spark->f28 += 1.0f;
        }
    }
    DCStoreRangeNoSync(obj->sparks, obj->count * sizeof(M729SPARK));
}

/* Two swinging objects: models, sprites, collision. */
void fn_1_4884(M729GAME *game)
{
    Vec startPos[2] = { { -730.0f, 85.0f, 0.0f }, { 730.0f, 85.0f, 0.0f } };
    f32 startRot[2] = { 90.0f, -90.0f };
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        M729OBJ *obj = &game->obj[i];
        MGACTOR_PARAM param;
        s16 m;

        obj->no = i;
        obj->motions = game->jointMotion;
        obj->state = 0;
        obj->baseRot = startRot[i];
        obj->swing = 0.0f;
        obj->swingVel = 0.0f;
        obj->dir = 0;
        obj->pos = startPos[i];
        obj->actor = NULL;
        m = Hu3DModelLink(game->mdl[10]);
        obj->mdlA = m;
        Hu3DMotionSet(m, obj->motions[7]);
        Hu3DModelPosSetV(m, &obj->pos);
        Hu3DModelRotSet(m, 0.0f, obj->baseRot, 0.0f);
        Hu3DModelAttrReset(m, M729_ATTR_MOT_PAUSE);
        Hu3DModelAttrSet(m, M729_ATTR_MOT_LOOP);
        m = Hu3DModelLink(game->mdl[4]);
        obj->mdlB = m;
        Hu3DModelPosSetV(m, &obj->pos);
        Hu3DModelRotSet(m, 0.0f, obj->baseRot, 0.0f);
        Hu3DModelAttrReset(m, 1);
        Hu3DModelAttrSet(m, M729_ATTR_MOT_PAUSE);
        Hu3DModelAttrReset(m, M729_ATTR_MOT_LOOP);
        m = Hu3DModelLink(game->mdl[5]);
        obj->mdlC = m;
        Hu3DModelPosSet(m, obj->pos.x, 0.0f, obj->pos.z);
        Hu3DModelRotSet(m, 0.0f, obj->baseRot, 0.0f);
        Hu3DModelAttrReset(m, 1);
        Hu3DModelAttrReset(m, M729_ATTR_MOT_PAUSE);
        Hu3DModelAttrSet(m, M729_ATTR_MOT_LOOP);
        for (j = 0; j < 2; j++) {
            m = Hu3DModelLink(game->mdl[j + 11]);
            obj->mdlD[j] = m;
        }
        obj->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x6B0018, HU_MEMNUM_OVL, HEAP_DATA));
        fn_1_51E0(game, i);
        param.height = 150.0f;
        param.radius = 125.0f;
        param.param = i + 9;
        param.type = 2;
        param.attr = 2;
        param.narrowHook = NULL;
        param.correctHookParam = 0;
        param.correctHook = NULL;
        obj->actor2 = MgActorCreate(&param, obj->mdlB);
        MgActorPosSet(obj->actor2, &obj->pos);
        MgActorRotYSet(obj->actor2, obj->baseRot);
        obj->actor2->gravity = 0.0f;
    }
}

/* Swinging objects start. */
void fn_1_4BE4(M729GAME *game)
{
    s16 i;

    for (i = 0; i < 2; i++) {
        game->obj[i].state = 2;
    }
}

/* Swinging object: sways between plus and minus 37.5 degrees. */
void fn_1_4C24(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];

    if (obj->dir == 0) {
        if (obj->swing < 37.5f) {
            if (obj->swingVel < 1.25f) {
                obj->swingVel += 0.20833333f;
            } else {
                obj->swingVel = 1.25f;
            }
        } else {
            obj->dir = 1;
        }
    } else {
        if (obj->swing > -37.5f) {
            if (obj->swingVel > -1.25f) {
                obj->swingVel -= 0.20833333f;
            } else {
                obj->swingVel = -1.25f;
            }
        } else {
            obj->dir = 0;
        }
    }
    obj->swing += obj->swingVel;
    obj->actor2->rotY = obj->baseRot + obj->swing;
    Hu3DModelRotSet(obj->mdlA, 0.0f, obj->baseRot + obj->swing, 0.0f);
    Hu3DModelRotSet(obj->mdlC, 0.0f, obj->baseRot - obj->swing, 0.0f);
}

/* Both objects drop once the last minute starts. */
s32 fn_1_4DC0(M729GAME *game)
{
    s16 i;

    if ((u32)MgSeqTimerValueGet() < 60) {
        return 0;
    }
    if (game->obj[0].state != 2 || game->obj[1].state != 2) {
        return 0;
    }
    for (i = 0; i < 2; i++) {
        M729OBJ *obj = &game->obj[i];

        obj->state = 3;
        obj->timer = 0;
        Hu3DModelAttrReset(obj->mdlB, M729_ATTR_MOT_PAUSE);
        Hu3DModelAttrReset(obj->mdlB, M729_ATTR_MOT_LOOP);
        Hu3DMotionTimeSet(obj->mdlB, 0.0f);
    }
    HuAudFXPlay(0x5D7);
    HuAudFXPlay(0x5D8);
    return 1;
}

/* Swinging object: drops off its pole and flies away (state 3). */
void fn_1_4EAC(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];
    f32 rot;
    Mtx m;
    Vec pos;
    Vec v;

    obj->timer++;
    if (obj->timer >= 3) {
        if (obj->timer == 3) {
            rot = obj->baseRot + obj->swing;
            obj->fallPos = obj->pos;
            {
                Vec dir = { 0.0f, 0.0f, 35.0f / 3.0f };
                Vec *p = &dir;

                obj->vel = *p;
            }
            PSMTXRotRad(m, 'Y', 0.017453292f * rot);
            PSMTXMultVec(m, &obj->vel, &obj->vel);
            Hu3DModelPosSetV(obj->mdlA, &obj->fallPos);
            Hu3DModelRotSet(obj->mdlA, 0.0f, rot, 0.0f);
            Hu3DModelAttrReset(obj->mdlA, 1);
            Hu3DModelAttrReset(obj->mdlA, M729_ATTR_MOT_PAUSE);
            Hu3DModelAttrSet(obj->mdlA, M729_ATTR_MOT_LOOP);
            Hu3DModelScaleSet(obj->mdlA, 0.1f, 0.1f, 0.1f);
            {
                Vec off = { 0.0f, 0.0f, 130.0f };
                Vec *p = &off;

                v = *p;
            }
            PSMTXRotRad(m, 'Y', 0.017453292f * rot);
            PSMTXMultVec(m, &v, &v);
            PSVECAdd(&obj->pos, &v, &pos);
            Hu3DModelPosSetV(obj->mdlD[0], &pos);
            Hu3DModelRotSet(obj->mdlD[0], 0.0f, rot, 0.0f);
            Hu3DModelAttrReset(obj->mdlD[0], 1);
            Hu3DModelAttrReset(obj->mdlD[0], M729_ATTR_MOT_PAUSE);
            Hu3DModelAttrReset(obj->mdlD[0], M729_ATTR_MOT_LOOP);
            Hu3DMotionTimeSet(obj->mdlD[0], 0.0f);
        } else if (obj->timer > 3 && obj->timer < 14) {
            f32 t = fn_1_8684(obj->timer - 3, 10);

            Hu3DModelScaleSet(obj->mdlA, t, t, t);
        } else if (obj->timer == 14) {
            fn_1_5B20(game, no);
            obj->state = 4;
            obj->unk5C = 0;
            Hu3DModelShadowSet(obj->mdlA);
        }
    }
    PSVECAdd(&obj->fallPos, &obj->vel, &obj->fallPos);
    if (obj->timer != 14) {
        Hu3DModelPosSetV(obj->mdlA, &obj->fallPos);
    } else {
        MgActorPosSetRaw(obj->actor, &obj->fallPos);
    }
}

/* Swinging object dust particles. */
void fn_1_51E0(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];
    M729PARTICLEOBJ *pobj;
    s16 par;
    M729SPARK *spark;
    s32 i;

    obj->particle = par = Hu3DParticleCreate(obj->anim, 20);
    Hu3DParticleHookSet(par, (HU3D_PARTICLE_HOOK)fn_1_5628);
    Hu3DParticleBlendModeSet(par, 0);
    Hu3DModelPosSet(par, 0.0f, 0.0f, 0.0f);
    Hu3DModelPosSet(par, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(par, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(par, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(par, 1);
    pobj = (M729PARTICLEOBJ *)*(void **)((u8 *)Hu3DData + obj->particle * sizeof(HU3DMODEL) + 0x120);
    pobj->user = obj;
    spark = pobj->sparks;
    for (i = 0; i < 20;) {
        spark->on = 0;
        spark->decay = 0;
        spark->size = 0.0f;
        spark->vel.x = spark->vel.y = spark->vel.z = 0.0f;
        i++;
        spark++;
    }
    pobj->on = 0;
    pobj->age = 0;
}

/* Swinging object: spawns one dust puff around its fall spot. */
void fn_1_5398(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];
    M729PARTICLEOBJ *pobj = (M729PARTICLEOBJ *)*(void **)((u8 *)Hu3DData + obj->particle * sizeof(HU3DMODEL) + 0x120);
    M729SPARK *end = pobj->sparks + pobj->count;
    M729SPARK *spark;
    Mtx mx;
    Mtx my;
    Mtx m;
    Vec v;
    static const Vec reach = { 0.0f, 0.0f, 25.0f };
    static const Vec back = { 0.0f, 0.0f, 90.0f };

    for (spark = pobj->sparks; spark != end; spark++) {
        if (spark->on == 0) {
            PSMTXRotRad(mx, 'X', 0.017453292f * ((u32)frandmod(180) - 90.0f));
            PSMTXRotRad(my, 'Y', 0.017453292f * ((u32)frandmod(360) - 180.0f));
            PSMTXConcat(my, mx, m);
            PSMTXMultVec(m, &reach, &v);
            PSVECAdd(&obj->fallPos, &v, &v);
            spark->accel = v;
            PSMTXRotRad(my, 'Y', 0.017453292f * (obj->baseRot + obj->swing));
            PSMTXMultVec(my, &back, &v);
            PSVECSubtract(&spark->accel, &v, &spark->accel);
            {
                GXColor c = { 0xFF, 0xFF, 0xFF, 0xC0 };
                GXColor *p = &c;

                spark->col = *p;
            }
            spark->f34 = (u32)frandmod(360);
            spark->size = (u32)frandmod(100) + 100;
            spark->on = 1;
            spark->decay = 3;
            break;
        }
    }
}

/* Particle hook: puffs fade with a fixed decay. */
void fn_1_5628(void *model, M729PARTICLEOBJ *obj)
{
    M729SPARK *end = obj->sparks + obj->count;
    M729SPARK *spark = obj->sparks;
    s32 a;

    for (; spark != end; spark++) {
        if (spark->on != 0) {
            a = spark->col.a;
            a -= spark->decay;
            if (a < 0) {
                a = 0;
                spark->size = 0.0f;
                spark->on = 0;
            }
            spark->col.a = a;
            spark->f34 = 1.0f + spark->f34;
        }
    }
    DCStoreRangeNoSync(obj->sparks, obj->count * sizeof(M729SPARK));
}

/* Swinging object: flies off after being hit; dust trail, then it is gone when too far out. */
void fn_1_56F8(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];
    Vec flat;
    f32 dist;

    PSVECAdd(&obj->fallPos, &obj->vel, &obj->fallPos);
    MgActorPosSetRaw(obj->actor, &obj->fallPos);
    if (obj->unk5C++ > 14) {
        fn_1_5398(game, no);
        obj->unk5C = 0;
    }
    flat = obj->fallPos;
    flat.y = 0.0f;
    dist = PSVECMag(&flat);
    if (dist > 650.0f) {
        fn_1_5C14(game, no);
    }
}

/* Swinging object: collision hook, a hit from a chaser or a player knocks it out. */
int fn_1_5A30(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    M729GAME *game = &lbl_1_bss_10;
    s16 no = a->paramB - 6;
    s32 hit = 1;
    M729OBJ *obj = &game->obj[no];

    if (obj->state == 8) {
        return 0;
    }
    if (b->paramB >= 4) {
        if (b->paramB >= 9 && no == b->paramB - 9) {
            hit = 0;
        }
        if (b->paramB >= 6 && b->paramB < 8 && game->obj[b->paramB - 6].state == 8) {
            hit = 0;
        }
        if (hit != 0) {
            fn_1_5C14(game, no);
        }
    }
    return 0;
}

/* Swinging object: creates its collision actor. */
void fn_1_5B20(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];
    MGACTOR_PARAM param;
    Vec pos;
    Vec rot;

    param.height = 40.0f;
    param.radius = 70.0f;
    param.param = no + 6;
    param.type = 0;
    param.attr = 2;
    param.narrowHook = fn_1_5A30;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    obj->actor = MgActorCreate(&param, obj->mdlA);
    Hu3DModelPosGet(obj->mdlA, &pos);
    MgActorPosSet(obj->actor, &pos);
    Hu3DModelRotGet(obj->mdlA, &rot);
    MgActorRotYSet(obj->actor, rot.y);
    obj->actor->gravity = 0.0f;
}

/* Swinging object: gets hit and falls over. */
void fn_1_5C14(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];

    if (obj->state != 5) {
        obj->actor != NULL;
        obj->state = 5;
        Hu3DModelAttrReset(obj->mdlD[1], 1);
        Hu3DModelAttrReset(obj->mdlD[1], M729_ATTR_MOT_PAUSE);
        Hu3DModelAttrReset(obj->mdlD[1], M729_ATTR_MOT_LOOP);
        Hu3DMotionTimeSet(obj->mdlD[1], 8.0f);
        Hu3DMotionSpeedSet(obj->mdlD[1], 0.8f);
        Hu3DModelPosSet(obj->mdlD[1], obj->fallPos.x, 0.0f, obj->fallPos.z);
        obj->timer = 0;
    }
}

/* Swinging object: wrap-up, plays its fall animation. */
void fn_1_5CF8(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];

    if (obj->timer == 0) {
        if (obj->actor != NULL) {
            MgPlayerColDisable(obj->actor);
            fn_1_5E00(game, no);
        }
        fn_1_8E88(0x5D9, obj->mdlA, 1);
    }
    if (obj->timer == 3) {
        Hu3DModelAttrSet(obj->mdlA, 1);
        Hu3DModelShadowReset(obj->mdlA);
    }
    if (obj->timer == 14) {
        MgPlayerColDisable(obj->actor);
        obj->actor = NULL;
    }
    if (Hu3DMotionEndCheck(obj->mdlD[1]) == 1) {
        Hu3DModelAttrSet(obj->mdlD[1], 1);
        obj->state = 6;
        obj->timer = 30;
    }
    obj->timer++;
}

int fn_1_5DF8(void)
{
    return 0;
}

/* Swinging object: creates the collision actor of its fallen body. */
void fn_1_5E00(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];
    MGACTOR_PARAM param;
    Vec pos;
    Vec rot;

    param.height = 200.0f;
    param.radius = 100.0f;
    param.param = 8;
    param.type = 1;
    param.attr = 2;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_5DF8;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    obj->actor = MgActorCreate(&param, obj->mdlD[1]);
    Hu3DModelPosGet(obj->mdlD[1], &pos);
    MgActorPosSet(obj->actor, &pos);
    Hu3DModelRotGet(obj->mdlD[1], &rot);
    MgActorRotYSet(obj->actor, rot.y);
    obj->actor->gravity = 0.0f;
}

/* Time is up: swinging objects stop. */
void fn_1_5EE8(M729GAME *game)
{
    s16 i;

    for (i = 0; i < 2; i++) {
        M729OBJ *obj = &game->obj[i];

        if (obj->state != 8) {
            if (obj->actor != NULL) {
                MgPlayerColDisable(obj->actor);
            }
            obj->timer = 0;
            if (obj->state == 4) {
                obj->timer = 30;
            } else if (obj->state == 5) {
                Hu3DModelAttrSet(obj->mdlA, 1);
            }
            obj->state = 7;
        }
    }
}

void fn_1_5FA8(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];

    if (obj->timer != 0) {
        f32 t;

        obj->timer--;
        t = fn_1_8684(obj->timer, 30);
        Hu3DModelTPLvlSet(obj->mdlA, t);
        if (obj->timer == 0) {
            Hu3DModelAttrSet(obj->mdlA, 1);
        }
    }
}

s32 fn_1_603C(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];

    s32 ret;

    if (obj->state != 8 && obj->state != 5) {
        obj->state = 8;
        obj->actor != NULL;
        obj->timer = 0;
    }
    if (obj->state == 8) {
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

void fn_1_60C4(M729GAME *game, s16 no)
{
    M729OBJ *obj = &game->obj[no];
    f32 t;

    if (obj->timer == 0) {
        MgPlayerColDisable(obj->actor);
        obj->actor = NULL;
        fn_1_8E88(0x5DA, obj->mdlA, 1);
    }
    obj->timer++;
    if (obj->timer <= 30) {
        t = fn_1_8684(30 - obj->timer, 30);
        Hu3DModelTPLvlSet(obj->mdlA, t);
        Hu3DModelShadowReset(obj->mdlA);
    }
    if (obj->timer <= 30) {
        t = fn_1_8684(obj->timer, 30);
        Hu3DModelPosSet(obj->mdlA, obj->fallPos.x, obj->fallPos.y + 200.0f * t, obj->fallPos.z);
    } else {
        Hu3DModelTPLvlSet(obj->mdlA, 1.0f);
        Hu3DModelAttrSet(obj->mdlA, 1);
        obj->state = 6;
        obj->timer = 30;
    }
}

/* Swinging objects: per-frame state machine. */
void fn_1_61F8(M729GAME *game)
{
    s16 i;
    s16 j;

    for (i = 0; i < 2; i++) {
        M729OBJ *obj = &game->obj[i];

        switch (obj->state) {
            case 0:
            case 1:
                break;
            case 2:
                fn_1_4C24(game, i);
                break;
            case 3:
                fn_1_4EAC(game, i);
                break;
            case 4:
                fn_1_56F8(game, i);
                break;
            case 5:
                fn_1_5CF8(game, i);
                break;
            case 6:
                if (obj->timer != 0) {
                    obj->timer--;
                } else {
                    obj->state = 1;
                }
                break;
            case 7:
                fn_1_5FA8(game, i);
                break;
            case 8:
                fn_1_60C4(game, i);
                break;
        }
    }
    if (game->obj[0].state == 1 && game->obj[1].state == 1) {
        for (j = 0; j < 2; j++) {
            game->obj[j].state = 2;
        }
    }
}

u32 lbl_1_data_144[6] = { 0x00B00000, 0x00AA007B, 0x00B0001B, 0x00B0001F, 0x00AA0031, 0x00B00001 };
/* Sets up the four players. Player 0 (no team) is the solo player. */
void fn_1_6B00(M729GAME *game)
{
    s32 teamNo = 0;
    s32 i;
    s32 j;
    M729PLAYER *p;
    Vec pos[4] = { { -570.0f, 570.0f, 0.0f }, { -200.0f, 1500.0f, 0.0f }, { 0.0f, 1500.0f, -200.0f },
        { 200.0f, 1500.0f, 0.0f } };
    f32 rot[4] = { 90.0f, -90.0f, 180.0f, 90.0f };
    f32 shadowY[12] = { 0.0f, 0.0f, 40.0f, 0.0f, 0.0f, 40.0f, 40.0f, -40.0f, -40.0f, -40.0f, 0.0f, -20.0f };
    MGACTOR_PARAM param;

    param.height = 150.0f;
    param.radius = 50.0f;
    param.param = 0;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = fn_1_74C8;
    param.correctHookParam = 0;
    param.correctHook = NULL;
    for (i = 0; i < 4; i++) {
        p = &game->playerData[i];
        p->no = i;
        p->charNo = GwPlayerConf[i].charNo;
        p->padNo = GwPlayerConf[i].padNo;
        p->com = &game->com[i];
        p->com->iscom = GwPlayerConf[i].iscom;
        p->com->dif = GwPlayerConf[i].dif;
        p->com->player = p;
        if (GwPlayerConf[i].grp == 0) {
            p->mg = NULL;
            p->mdl = CharModelCreate(p->charNo, 2);
            p->state = 0;
            p->cmd = 0;
            game->solo = p;
        } else {
            param.type = 0;
            param.param = i;
            p->mg = MgPlayerCreate(i, &param, 2, 1, 0x23, NULL);
            p->mdl = p->mg->actor->mdlId;
            game->team[teamNo++] = p;
        }
        for (j = 0; j < 6; j++) {
            game->motions[i][j] = CharMotionCreate(p->charNo, lbl_1_data_144[j]);
        }
        CharMotionDataClose(p->charNo);
        p->motions = game->motions[i];
    }
    p = game->solo;
    CharMotionSet(p->charNo, p->motions[0]);
    CharModelAttrReset(p->charNo, 1);
    CharModelAttrReset(p->charNo, M729_ATTR_MOT_PAUSE);
    CharModelAttrSet(p->charNo, M729_ATTR_MOT_LOOP);
    if (p->charNo == 3) {
        pos[0].x -= 10.0f;
    }
    if (p->charNo == 7 || p->charNo == 9) {
        pos[0].x += 20.0f;
    }
    Hu3DModelPosSetV(p->mdl, &pos[0]);
    Hu3DModelRotSet(p->mdl, 0.0f, rot[0], 0.0f);
    fn_1_9328(game, p->com);
    for (i = 0; i < 3; i++) {
        p = game->team[i];
        p->caught = 0;
        MgActorPosSet(p->mg->actor, &pos[i + 1]);
        MgActorRotYSet(p->mg->actor, rot[i + 1]);
        MgPlayerAttrSet(game->team[i]->mg, 1);
        Hu3DModelShadowSet(p->mdl);
        p->gravity = p->mg->actor->gravity;
        p->mg->actor->gravity = 0.0f;
        fn_1_C36C(game, p->com);
    }
    Hu3DModelPosSet(game->mdl[13], 0.0f, shadowY[game->solo->charNo], 0.0f);
    Hu3DModelAttrReset(game->mdl[13], 1);
}

/* Voice command handler. Returns 1 when the command was carried out. */
s32 fn_1_6FE8(M729GAME *game, s32 cmd)
{
    M729PLAYER *p = game->solo;
    s32 done = 0;

    p->cmd = cmd;
    switch (p->cmd) {
        case 0:
            break;
        case 1:
            if (fn_1_4DC0(game) == 1) {
                fn_1_735C(game);
                done = 1;
            }
            p->cmd = 0;
            break;
        case 2:
            if (fn_1_2F88(game) == 1) {
                fn_1_735C(game);
                done = 1;
            }
            p->cmd = 0;
            break;
        case 3:
            if (fn_1_1FB8(game) == 1) {
                fn_1_735C(game);
                done = 1;
            }
            p->cmd = 0;
            break;
    }
    return done;
}

/* Solo player: starts the "command" pose. */
void fn_1_735C(M729GAME *game)
{
    M729PLAYER *p = game->solo;

    if (p->state == 0) {
        p->state = 1;
        CharMotionShiftSet(p->charNo, p->motions[1], 0.0f, 8.0f, 0);
        Hu3DModelAttrReset(game->mdl[13], M729_ATTR_MOT_PAUSE);
        Hu3DMotionTimeSet(game->mdl[13], 0.0f);
    }
}

/* Solo player per frame: COM brain and pose wrap-up. */
void fn_1_73F4(M729GAME *game)
{
    M729PLAYER *p = game->solo;

    if (p->com->iscom == 1 && MgSeqModeGet() == 5) {
        fn_1_9370(game);
    }
    switch (p->state) {
        case 0:
            break;
        case 1:
            if (Hu3DMotionEndCheck(p->mdl) == 1) {
                if (p->motions[1] == (s16)Hu3DMotionIDGet(p->mdl)) {
                    CharMotionShiftSet(p->charNo, p->motions[0], 0.0f, 8.0f, M729_ATTR_MOT_LOOP);
                    p->state = 0;
                }
            }
            break;
    }
}

/* Team player collision hook: hitting a swinging object or a chaser. */
int fn_1_74C8(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b)
{
    M729GAME *game = &lbl_1_bss_10;
    M729PLAYER *p = &game->playerData[a->paramB];

    if ((p->mg->actor->colGroundAttr & 0x407F) == 0 && b->paramB >= 6 && b->paramB < 8) {
        s16 no = b->paramB - 6;

        if (fn_1_760C(game, p, no) == 1) {
            if (fn_1_603C(game, no) == 1) {
                return 1;
            }
        }
    }
    if (b->paramB >= 4 && b->paramB < 9) {
        fn_1_76F4(game, p);
    }
    return 0;
}

char lbl_1_data_15C[] = "ply:%f, ky:%f, dy:%f\n";
/* Is the player high enough above the swinging object to stomp it? */
s32 fn_1_760C(M729GAME *game, M729PLAYER *p, s16 no)
{
    Vec diff;
    Vec up = { 0.0f, 1.0f, 0.0f };
    s32 ret;

    PSVECSubtract(&p->mg->actor->pos, &game->obj[no].fallPos, &diff);
    OSReport(lbl_1_data_15C, p->mg->actor->pos.y, game->obj[no].fallPos.y, diff.y);
    if (diff.y >= 50.0f) {
        ret = 1;
    } else {
        ret = 0;
    }
    return ret;
}

/* Team player gets hit: knocked back. */
void fn_1_76F4(M729GAME *game, M729PLAYER *p)
{
    if (MgSeqModeGet() < 6 && p->state != 1) {
        p->state = 1;
        p->unk1C = 0;
        p->unk20 = 0;
        p->knockTo = p->knockFrom;
        p->knockTo.z = 1200.0f;
        p->knockTo.x *= 1.5f;
        omVibrate(p->no, 20, 20, 0);
        p->caught = 1;
    }
}

/* Team player fell off the arena. */
void fn_1_77A8(M729GAME *game, M729PLAYER *p)
{
    if (p->mg->actor->pos.y < 0.0f && p->state != 2) {
        p->state = 2;
        if (MgSeqModeGet() == 5) {
            MgPlayerAttrSet(p->mg, 1);
        }
        Hu3DModelShadowReset(p->mdl);
    }
}

/* Team players: per-frame state machine. */
void fn_1_7824(M729GAME *game)
{
    M729SEQ *seq = &game->seq;
    s32 i;
    Vec pos;

    for (i = 0; i < 3; i++) {
        M729PLAYER *p = game->team[i];

        if (p->com->iscom == 1 && MgSeqModeGet() == 5) {
            fn_1_C3F8(game, p->com);
        }
        switch (p->state) {
            case 0:
                fn_1_77A8(game, p);
                if (MgSeqModeGet() >= 6) {
                    if ((p->mg->actor->colGroundAttr & 0x407F) != 0 && p->mg->mode == 0
                        && (p->mg->modeAttr & 1) == 0) {
                        p->state = 5;
                        p->finishRot = p->mg->actor->rotY;
                        while (p->finishRot >= 180.0f) {
                            p->finishRot -= 360.0f;
                        }
                        while (p->finishRot < -180.0f) {
                            p->finishRot += 360.0f;
                        }
                        p->unk20 = 30;
                        seq->saved[i] = p->mg->omObj->mtnId[0];
                        p->mg->omObj->mtnId[0] = p->mg->omObj->mtnId[1];
                        CharMotionShiftSet(p->charNo, p->motions[5], 0.0f, 8.0f, M729_ATTR_MOT_LOOP);
                    } else {
                        MgPlayerHitModeSet(p->mg);
                    }
                }
                break;
            case 1: {
                Vec rot;

                if (p->unk20 == 0) {
                    MgPlayerColDisable(p->mg->actor);
                    CharMotionShiftSet(p->charNo, p->motions[2], 0.0f, 8.0f, M729_ATTR_MOT_LOOP);
                    Hu3DModelPosGet(p->mdl, &p->knockFrom);
                    Hu3DModelAttrReset(p->mdl, 1);
                    Hu3DModelScaleSet(p->mdl, 1.0f, 1.0f, 1.0f);
                }
                pos = fn_1_88EC(fn_1_8684(p->unk20, 45), &p->knockFrom, &p->knockTo);
                pos.y = p->knockFrom.y + 1500.0f * fn_1_878C(p->unk20, 45);
                Hu3DModelPosSetV(p->mdl, &pos);
                Hu3DModelRotGet(p->mdl, &rot);
                rot.y += 15.0f;
                Hu3DModelRotSetV(p->mdl, &rot);
                if (p->unk20 < 45) {
                    p->unk20++;
                } else {
                    Hu3DModelAttrSet(p->mdl, 1);
                    p->state = 4;
                }
                break;
            }
            case 2:
                if (p->mg->actor->pos.y < -150.0f) {
                    p->state = 3;
                    p->vy = p->mg->actor->velY;
                    MgPlayerColDisable(p->mg->actor);
                    CharMotionShiftSet(p->charNo, p->motions[2], 0.0f, 24.0f, M729_ATTR_MOT_LOOP);
                    omVibrate(p->no, 20, 20, 0);
                    p->caught = 1;
                } else {
                    break;
                }
            case 3: {
                p->vy -= p->gravity;
                Hu3DModelPosGet(p->mdl, &pos);
                pos.y += p->vy / 100.0f;
                Hu3DModelPosSetV(p->mdl, &pos);
                if (pos.y < -3000.0f) {
                    p->state = 4;
                    Hu3DModelAttrSet(p->mdl, 1);
                }
                break;
            }
            case 5:
                if (p->unk20 != 0) {
                    p->unk20--;
                    p->mg->actor->rotY = p->finishRot * fn_1_8684(p->unk20, 30);
                    if (p->unk20 == 0) {
                        p->mg->omObj->mtnId[0] = seq->saved[i];
                        CharMotionShiftSet(p->charNo, p->motions[0], 0.0f, 8.0f, M729_ATTR_MOT_LOOP);
                    }
                }
                break;
        }
    }
}

/*
 * Natural cubic spline setup over n knots t[] with 3D points pts[]. Writes the second derivatives to coef[].
 * Not called by anything in this REL (leftover camera path tool).
 */
void fn_1_7D60(f32 *t, Vec *pts, Vec *coef, s32 n)
{
    f32 *h = HuMemDirectMallocNum(HEAP_SYSTEM, n * sizeof(f32), HU_MEMNUM_OVL);
    Vec *b = HuMemDirectMallocNum(HEAP_SYSTEM, n * sizeof(Vec), HU_MEMNUM_OVL);
    s32 i;
    f32 q[3];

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

/* Evaluates the spline of fn_1_10E2C at x. */
Vec fn_1_838C(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n)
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
f32 fn_1_8684(s32 a, s32 b)
{
    return (f32)a / (f32)b;
}

/* 1 - cos(quarter turn * a/b). */
f32 fn_1_86DC(s32 a, s32 b)
{
    return 1.0 - cos(M_PI * (0.5f * a) / b);
}

/* sin(quarter turn * a/b). */
f32 fn_1_878C(s32 a, s32 b)
{
    return sin(M_PI * (0.5f * a) / b);
}

/* Smooth step: 1 - (1 + cos(pi * a/b)) / 2. */
f32 fn_1_882C(s32 a, s32 b)
{
    return 1.0 - 0.5 * (1.0 + cos(M_PI * a / b));
}

/* Lerp between two points. */
Vec fn_1_88EC(f32 t, Vec *a, Vec *b)
{
    Vec out;

    out.x = a->x + t * (b->x - a->x);
    out.y = a->y + t * (b->y - a->y);
    out.z = a->z + t * (b->z - a->z);
    return out;
}

/* Debug camera driven by pad 4 (prints its values on screen). Not called. */
void fn_1_8964(M729GAME *game)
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
s32 fn_1_8E88(s32 se, s16 model, s16 cam)
{
    s32 h;
    s32 panMin = 0x30;
    s32 pan;
    s32 panMax = 0x50;
    f32 scale = 576.0f / (panMax - panMin);
    f32 x;
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3DMODEL) + 0xCC);
    Vec scr;

    Hu3D3Dto2D(&pos, cam, &scr);
    if (scr.x < 0.0f || scr.x > 576.0f) {
        return -1;
    }
    if (scr.y < 0.0f || scr.y > 480.0f) {
        return -1;
    }
    x = scr.x;
    pan = panMin + (s32)(x / scale);
    if (MgSeqModeGet() == 9) {
        return -1;
    }
    h = HuAudFXPlay(se);
    HuAudFXPanning(h, pan);
    return h;
}

/* Voice depth range: far limit, then 0. */
static const f32 voiceDepthRange[2] = { 1300.0f, 0.0f };

/* Pans and fades the character voices by on-screen position. */
void fn_1_902C(M729GAME *game)
{
    s32 pan;
    s32 vol;
    s32 panMin = 0x30;
    s32 panMax = 0x50;
    f32 panScale = 576.0f / (panMax - panMin);
    s32 volMin = 0x68;
    s32 volMax = 0x7F;
    f32 volScale = voiceDepthRange[0] / (volMax - volMin);
    s32 i;
    Vec pos;
    Vec scr;
    f32 depth;
    f32 sx;

    for (i = 0; i < 4; i++) {
        pos = *(Vec *)((u8 *)Hu3DData + game->playerData[i].mdl * sizeof(HU3DMODEL) + 0xCC);
        Hu3D3Dto2D(&pos, 1, &scr);
        scr.x = scr.x < 0.0f ? 0.0f : scr.x;
        scr.x = scr.x > 576.0f ? 576.0f : scr.x;
        scr.y = scr.y < 0.0f ? 0.0f : scr.y;
        scr.y = scr.y > 480.0f ? 480.0f : scr.y;
        sx = scr.x;
        pan = panMin + (s32)(sx / panScale);
        CharModelVoicePanSet(game->playerData[i].charNo, pan);
        depth = 650.0f + pos.z;
        if (depth < 0.0f) {
            depth = 0.0f;
        } else if (depth > voiceDepthRange[0]) {
            depth = voiceDepthRange[0];
        }
        vol = volMin + (s32)(depth / volScale);
        CharModelVoiceVolSet(game->playerData[i].charNo, vol);
    }
}
