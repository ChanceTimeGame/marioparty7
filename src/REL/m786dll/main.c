#include "math.h"
#include "REL/m786dll.h"

/* Data */
void fn_1_D8(s16 mode, s16 frame);
void fn_1_20C(s16 mode, s16 frame);
void fn_1_274(s16 mode, s16 frame);
void fn_1_3F4(s16 mode, s16 frame);
void fn_1_4BC(s16 mode, s16 frame);
void fn_1_594(s16 mode, s16 frame);
void fn_1_90C(s16 mode, s16 frame);
void fn_1_A50(s16 mode, s16 frame);
void fn_1_AAC(s16 mode, s16 frame);

MGSEQPARAM lbl_1_data_0
    = { 300, 2, fn_1_D8, fn_1_20C, fn_1_274, fn_1_3F4, fn_1_4BC, fn_1_594, fn_1_90C, fn_1_A50, fn_1_AAC };
s32 lbl_1_data_28[45] = { 0xA40000, 0xA40001, 0xA40002, 0xA40003, 0xA40004, 0xA40005, 0xA40006, 0xA40007, 0xA40008,
    0xA40009, 0xA4000A, 0xA4000B, 0xA4000C, 0xA4000D, 0xA4000E, 0xA4000F, 0xA40012, 0xA40017, 0xA4001C, 0xA4001D,
    0xA4001E, 0xA4001F, 0xA40020, 0xA40021, 0xA40022, 0xA40023, 0xA40024, 0xA40024, 0xA40026, 0xA40027, 0xA40028,
    0xA40029, 0xA4002A, 0xA4002B, 0xA4002C, 0xA4002D, 0xA4002E, 0xA4002F, 0xA40030, 0xA40031, 0xA40011, 0xA40035,
    0xA4003A, 0xA4003B, 0xA4003C };
s32 lbl_1_data_DC[9][2] = { { 0x10, 0xA40013 }, { 0x10, 0xA40014 }, { 0x10, 0xA40015 }, { 0x10, 0xA40016 },
    { 0x11, 0xA40018 }, { 0x11, 0xA40019 }, { 0x11, 0xA4001A }, { 0x11, 0xA4001B }, { 0x2C, 0xA4003D } };

/* Bss, declared in reverse so it is emitted in address order. */
M786GAME lbl_1_bss_20;
s32 lbl_1_bss_1C;
s32 lbl_1_bss_18;
static s32 lbl_1_bss_pad[6];


#pragma dont_inline on
void ObjectSetup(void)
{
    lbl_1_bss_20.objman = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_0);
}

#pragma dont_inline reset

/* Mode 0 (init): build the scene. */
void fn_1_D8(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;
    u8 plays;

    if (_CheckFlag(0x30001)) {
        plays = 0;
    } else {
        plays = *((u8 *)&GwSystem + 0x16);
    }
    game->firstRound = plays == 0 ? 1 : 0;
    game->round = plays == 0 ? 0 : plays - 1;
    game->won = 0;
    fn_1_B20(game);
    fn_1_1154(game);
    fn_1_102C(game);
    fn_1_C594(game);
    if (game->firstRound == 0) {
        fn_1_12C4(game);
        fn_1_1530(game);
        fn_1_36A8(game);
        fn_1_7E3C(game);
        fn_1_2880(game);
    }
    fn_1_CD1C(game);
    lbl_1_bss_1C = -1;
    lbl_1_bss_18 = -1;
    MgActorExec();
    MgSeqModeNext();
}

/* Mode 1 (fade in). */
void fn_1_20C(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;

    if (game->firstRound == 1) {
        fn_1_D13C(game, frame);
    } else {
        fn_1_E33C(game, frame);
    }
    fn_1_12588(game);
}

/* Mode 2 (start). */
void fn_1_274(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;
    M786PLAYER *player = &game->player;
    s32 i;

    if (lbl_1_bss_1C == -1) {
        if (game->stage.progress < 50) {
            lbl_1_bss_1C = HuAudBGMPlay(0x46);
        } else {
            lbl_1_bss_1C = HuAudBGMPlay(0x47);
        }
    }
    if (frame == 0) {
        MgPlayerAttrReset(player->mg, 1);
    }
    if (frame == 0 && game->firstRound == 1) {
        Hu3DModelAttrReset(game->models[2], M786_ATTR_MOT_PAUSE);
        HuAudFXPlay(0x7BA);
    }
    (void)(frame == 30);
    if (frame == 60) {
        CharMotionShiftSet(player->charNo, player->motions[0], 0.0f, 16.0f, M786_ATTR_MOT_LOOP);
        for (i = 0; i < 2; i++) {
            fn_1_579C(game, &game->enemies[i], 0);
        }
    }
    fn_1_317C(game);
    fn_1_257C(game);
    fn_1_6690(game);
    fn_1_12588(game);
}

/* Mode 3 (main). Ends when the tower is full or the player failed. */
void fn_1_3F4(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;

    if (frame == 0) {
        fn_1_2D38(game);
        fn_1_B4C8(game);
    }
    if (game->player.fail == 1) {
        MgSeqModeNext();
    } else if (game->stage.busy == 0 && game->stage.progress == 100) {
        game->won = 1;
        game->player.clear = 1;
        MgSeqModeNext();
    }
    fn_1_317C(game);
    fn_1_257C(game);
    fn_1_6690(game);
    fn_1_AF24(game);
    fn_1_CA08(game);
    fn_1_B5B0(game);
    fn_1_12588(game);
    MgActorExec();
}

/* Mode 4 (finish). */
void fn_1_4BC(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;

    if (game->won == 1 && lbl_1_bss_1C != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_1C, 1000);
        lbl_1_bss_1C = -1;
    }
    if (game->player.fail == 0) {
        MgPlayerAttrSet(game->player.mg, 1);
    }
    fn_1_1F04(game);
    fn_1_5C54(game);
    fn_1_8234(game);
    fn_1_317C(game);
    fn_1_257C(game);
    fn_1_6690(game);
    fn_1_AF24(game);
    fn_1_CA08(game);
    fn_1_12588(game);
    MgActorExec();
    MgSeqModeNext();
}

/* Mode 5 (pre-win). After a win the camera and the winners are driven by fn_1_E7C8; otherwise the player runs the loss pose. */
void fn_1_594(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;
    M786SEQ *seq = &game->seq;
    M786PLAYER *player = &game->player;
    if (frame == 0) {
        MgSeqModeChangeOff();
    }
    if (game->won == 1) {
        if (frame == 0) {
            fn_1_E750(game);
        }
        fn_1_E7C8(game, frame);
    } else {
        if (frame == 0) {
            seq->step = 0;
            seq->timer = 0;
        }
        switch (seq->step) {
            case 0:
                if (frame == 60) {
                    if (player->fail == 0) {
                        MgPlayerColDisable(player->mg->actor);
                        Hu3DModelRotGet(player->mdl, &player->rot);
                        if (fabs(player->rot.y) > 5.0) {
                            CharMotionShiftSet(player->charNo, player->motions[1], 0.0f, 8.0f, M786_ATTR_MOT_LOOP);
                            seq->timer = 30;
                            seq->step = 1;
                        } else {
                            seq->step = 2;
                        }
                    } else {
                        seq->step = 2;
                    }
                }
                break;
            case 1:
                seq->timer--;
                Hu3DModelRotSet(player->mdl, 0.0f, player->rot.y * fn_1_11750(seq->timer, 30), 0.0f);
                if (seq->timer == 0) {
                    CharMotionShiftSet(player->charNo, player->motions[0], 0.0f, 8.0f, M786_ATTR_MOT_LOOP);
                    seq->step++;
                }
                break;
            case 2:
                fn_1_B7C4(game, &game->tally);
                if (game->tally.left == 0) {
                    Vec v = { 0.0f, 0.0f, 0.0f };
                    Vec *p = &v;

                    seq->vec60 = *p;
                    fn_1_52E8(game, &seq->vec60);
                    seq->step++;
                }
                break;
            case 3:
                fn_1_B7C4(game, &game->tally);
                if (game->tally.left == 0 && frame > 150) {
                    if (player->fail == 0) {
                        CharMotionShiftSet(player->charNo, player->motions[7], 0.0f, 8.0f, 0);
                    }
                    Hu3DMotionShiftSet(game->enemies[0].mdl, game->enemies[0].motions[2], 0.0f, 8.0f, 0);
                    fn_1_12110(0x352, game->enemies[0].mdl4, 1);
                    MgSeqModeNext();
                }
                break;
        }
    }
    fn_1_8234(game);
    fn_1_317C(game);
    fn_1_257C(game);
    fn_1_6690(game);
    fn_1_AF24(game);
    fn_1_CA08(game);
    fn_1_12588(game);
    MgActorExec();
}

/* Mode 6 (winner). */
void fn_1_90C(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;

    if (frame == 0) {
        MgSeqModeChangeOff();
        if (game->won == 1) {
            HuAudJinglePlay(0x6D);
        }
    }
    if (game->won == 1) {
        fn_1_FCE4(game, frame);
    }
    fn_1_317C(game);
    fn_1_6690(game);
    if (frame == 0xD1) {
        if (game->won == 1) {
            MgSeqModeChangeOff();
        } else {
            WipeCreate(2, 0x89, 0x3C);
            if (lbl_1_bss_1C != -1) {
                HuAudSStreamFadeOut(lbl_1_bss_1C, 1000);
                HuAudFXAllStop();
                lbl_1_bss_1C = -1;
            }
        }
    }
    if (frame > 0xD1 && game->won == 0 && (u8)WipeCheckEnd() == 0) {
        MgSeqModeSet(10);
    }
    if (frame == 0x168 && game->won == 1) {
        MgSeqModeNext();
    }
    fn_1_12588(game);
}

/* Mode 7 (fade out). */
void fn_1_A50(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;

    if (game->won == 1) {
        fn_1_FCE4(game, 0);
    }
    fn_1_6690(game);
    if (game->won == 0) {
        MgSeqModeNext();
    }
}

/* Mode 8 (close). Stores the tower progress for the next play and leaves. */
void fn_1_AAC(s16 mode, s16 frame)
{
    M786GAME *game = &lbl_1_bss_20;

    if (!_CheckFlag(0x30001)) {
        *((u8 *)&GwSystem + 0x16) = (u8)((u8)game->stage.progress + 1);
    }
    HuAudAllStop();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    omOvlReturnEx(1, 1);
}

/* Camera, shadow light and viewport. */
void fn_1_B20(M786GAME *game)
{
    OMOBJ *obj;
    Vec shadowPos;
    Vec shadowTarget;
    Vec shadowUp;
    Vec eye;
    Vec target;

    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, 40.0f, 10.0f, 30000.0f, 1.2f);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    obj = omAddObjEx(game->objman, 0x7FDA, 0, 0, -1, omOutViewMulti);
    obj->work[0] = 1;
    if (game->firstRound == 1) {
        {
            Vec v = { 0.0f, -40.0f, 185.0f };
            Vec *p = &v;

            eye = *p;
        }
        {
            Vec v = { 0.0f, 30.0f, 10.0f };
            Vec *p = &v;

            target = *p;
        }
    } else {
        {
            Vec v = { 0.0f, 1800.0f, 2120.0f };
            Vec *p = &v;

            eye = *p;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p = &v;

            target = *p;
        }
    }
    fn_1_E48(game, &eye, &target);
    Hu3DShadowMultiCreate(15.0f, 4000.0f, 5000.0f, 1);
    Hu3DShadowMultiTPLvlSet(0.2f, 1);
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


/* Copies a vector through a pointer local. */
/* Sets the main camera from an eye and a target point. */
void fn_1_E48(M786GAME *game, Vec *eye, Vec *target)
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

void fn_1_102C(M786GAME *game)
{
    Vec origin = { 0.0f, 0.0f, 0.0f };

    {
        Vec pos = { 1000.0f, 3200.0f, 4000.0f };
        Vec *p = &pos;

        game->lightPos = *p;
    }
    PSVECSubtract(&origin, &game->lightPos, &game->lightDir);
    PSVECNormalize(&game->lightDir, &game->lightDir);
    {
        GXColor col = { 0xFF, 0xFF, 0xFF, 0x00 };
        GXColor *p = &col;

        game->lightCol = *p;
    }
    PSVECNormalize(&game->lightDir, &game->lightDir);
    game->light = Hu3DGLightCreateV(&game->lightPos, &game->lightDir, &game->lightCol);
    Hu3DGLightStaticSet(game->light, 1);
}

/* Background models. */
void fn_1_1154(M786GAME *game)
{
    s32 i;
    s16 mdl;

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA40010, HU_MEMNUM_OVL, HEAP_DATA));
    game->bgModels[0] = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrSet(mdl, 1);
    for (i = 1; i < 5; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA40032, HU_MEMNUM_OVL, HEAP_DATA));
        game->bgModels[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrSet(mdl, 1);
    }
    MgActorColMapInit(game->bgModels, 5, 16);
    MgActorAltColSet();
}

/* Loads the stage models and the sprite sheets. */
void fn_1_12C4(M786GAME *game)
{
    s32 i;
    s16 mdl;

    for (i = 0; i < 45; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_28[i], HU_MEMNUM_OVL, HEAP_DATA));
        game->models[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrSet(mdl, M786_ATTR_MOT_PAUSE);
    }
    for (i = 0; i < 9; i++) {
        game->jmot[i] = Hu3DJointMotion(
            game->models[lbl_1_data_DC[i][0]], HuDataSelHeapReadNum(lbl_1_data_DC[i][1], HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DModelShadowMapSet(game->models[0]);
    *(s16 *)((u8 *)game + 0xB34) = game->models[44];
    *(s16 *)((u8 *)game + 0xBBC) = game->models[42];
    *(s32 *)((u8 *)game + 0xBB4) = 1;
    *(s16 *)((u8 *)game + 0xBBE) = Hu3DModelLink(game->models[43]);
    *(s16 *)((u8 *)game + 0xBC0) = Hu3DModelLink(game->models[29]);
    for (i = 2; i < 7; i++) {
        *(s32 *)((u8 *)game + i * 0x88 + 0xB2C) = i;
        *(s16 *)((u8 *)game + i * 0x88 + 0xB34) = Hu3DModelLink(game->models[42]);
        *(s16 *)((u8 *)game + i * 0x88 + 0xB36) = Hu3DModelLink(game->models[43]);
        *(s16 *)((u8 *)game + i * 0x88 + 0xB38) = Hu3DModelLink(game->models[29]);
    }
    game->anim[0] = HuSprAnimRead(HuDataSelHeapReadNum(0xA40039, HU_MEMNUM_OVL, HEAP_DATA));
    game->anim[1] = HuSprAnimRead(HuDataSelHeapReadNum(0x2B0001, HU_MEMNUM_OVL, HEAP_DATA));
}

/* Tower setup. Hides all tower segments, builds the sprite bar and places the tower at the stored progress. */
void fn_1_1530(M786GAME *game)
{
    M786STAGE *stage = &game->stage;
    ANIMDATA *anim;
    s16 mdl;
    f32 speed;
    s32 i;

    for (i = 0; i < 10; i++) {
        stage->mdl[i] = game->models[i + 5];
        Hu3DModelAttrReset(stage->mdl[i], M786_ATTR_MOT_PAUSE);
        if (i == 0 || i == 9) {
            Hu3DModelAttrReset(stage->mdl[i], M786_ATTR_MOT_PAUSE);
            Hu3DModelAttrSet(stage->mdl[i], M786_ATTR_MOT_LOOP);
            if (i == 0) {
                speed = 0.02f;
            } else {
                speed = 1.0f;
            }
            Hu3DMotionSpeedSet(stage->mdl[i], speed);
        }
    }
    stage->mdl14 = game->models[40];
    stage->mdl16 = game->models[3];
    stage->mdl18 = game->models[4];
    stage->mdl1A = game->models[15];
    stage->mdl1C = Hu3DModelLink(game->models[15]);
    Hu3DModelAttrReset(stage->mdl16, M786_ATTR_MOT_PAUSE);
    Hu3DModelAttrSet(stage->mdl16, M786_ATTR_MOT_LOOP);
    Hu3DModelAttrReset(stage->mdl18, 1);
    Hu3DModelAttrSet(stage->mdl1A, 1);
    Hu3DModelAttrReset(stage->mdl1A, M786_ATTR_MOT_PAUSE);
    Hu3DModelAttrSet(stage->mdl1A, M786_ATTR_MOT_LOOP);
    Hu3DModelAttrSet(stage->mdl1C, 1);
    Hu3DModelAttrReset(stage->mdl1C, M786_ATTR_MOT_PAUSE);
    Hu3DModelAttrSet(stage->mdl1C, M786_ATTR_MOT_LOOP);
    {
        Vec v = { -670.0f, 0.0f, -670.0f };
        Vec *p = &v;

        stage->corner[0] = *p;
    }
    {
        Vec v = { 670.0f, 0.0f, -670.0f };
        Vec *p = &v;

        stage->corner[1] = *p;
    }
    {
        Vec v = { -670.0f, 0.0f, 670.0f };
        Vec *p = &v;

        stage->corner[2] = *p;
    }
    {
        Vec v = { 670.0f, 0.0f, 670.0f };
        Vec *p = &v;

        stage->corner[3] = *p;
    }
    mdl = game->models[0];
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, M786_ATTR_MOT_LOOP);
    mdl = game->models[1];
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrReset(mdl, M786_ATTR_MOT_LOOP);
    mdl = game->models[2];
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrReset(mdl, M786_ATTR_MOT_LOOP);
    mdl = game->models[40];
    Hu3DModelAttrReset(mdl, 1);
    stage->sprGrp = HuSprGrpCreate(3);
    for (i = 0; i < 2; i++) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0xA40037 + i, HU_MEMNUM_OVL, HEAP_DATA));
        stage->spr[i] = HuSprCreate(anim, 100 - i * 2, 0);
        HuSprGrpMemberSet(stage->sprGrp, i, stage->spr[i]);
        HuSprTPLvlSet(stage->sprGrp, i, 0.75f);
    }
    HuSprPosSet(stage->sprGrp, 0, 64.0f, 236.0f);
    HuSprAttrReset(stage->sprGrp, 0, 4);
    HuSprPosSet(stage->sprGrp, 1, 41.0f, 420.0f);
    HuSprAttrReset(stage->sprGrp, 1, 4);
    stage->spr2 = HuSprCreate(anim, 99, 0);
    HuSprGrpMemberSet(stage->sprGrp, 2, stage->spr2);
    HuSprPosSet(stage->sprGrp, 2, 41.0f, 420.0f);
    HuSprAttrSet(stage->sprGrp, 2, 4);
    HuSprTPLvlSet(stage->sprGrp, 2, 0.5f);
    stage->barMove = 0;
    stage->barFrom = 400.0f * game->round;
    stage->progress = game->round;
    stage->height = 400.0f * game->round;
    stage->phase = 0;
    stage->busy = 0;
    stage->shake = 0;
    stage->se = -1;
    fn_1_1A4C(stage, stage->height);
}

/* Shows the tower segments around height h and positions the helper models and the sprite marker. */
void fn_1_1A4C(M786STAGE *stage, f32 h)
{
    f32 lo = -2000.0f;
    f32 hi = 10000.0f;
    f32 wrap;
    s32 i;

    for (i = 0; i < 10; i++) {
        if (h >= lo && h < hi) {
            Hu3DModelAttrReset(stage->mdl[i], 1);
            Hu3DModelPosSet(stage->mdl[i], 0.0f, -h, 0.0f);
        } else {
            Hu3DModelAttrSet(stage->mdl[i], 1);
        }
        lo += 4000.0f;
        hi += 4000.0f;
    }
    Hu3DModelPosSet(stage->mdl14, 0.0f, -h, 0.0f);
    Hu3DModelPosSet(stage->mdl18, 0.0f, -h, 0.0f);
    if (h > 3000.0f) {
        wrap = h;
        while (wrap > 2000.0f) {
            wrap -= 4000.0f;
        }
        if (h < 38000.0f) {
            Hu3DModelPosSet(stage->mdl1A, 0.0f, -wrap, 0.0f);
            Hu3DModelAttrReset(stage->mdl1A, 1);
        } else {
            Hu3DModelAttrSet(stage->mdl1A, 1);
        }
        if (h > 6000.0f) {
            Hu3DModelPosSet(stage->mdl1C, 0.0f, -wrap - 4000.0f, 0.0f);
            Hu3DModelAttrReset(stage->mdl1C, 1);
        }
    } else {
        Hu3DModelAttrSet(stage->mdl1A, 1);
        Hu3DModelAttrSet(stage->mdl1C, 1);
    }
    if (h >= 15200.0f && h <= 38000.0f) {
        Hu3DModelAttrReset(stage->mdl16, 1);
        Hu3DModelPosSet(stage->mdl16, 0.0f, -7000.0f * (h - 15200.0f) / 22800.0f, 0.0f);
    } else {
        Hu3DModelAttrSet(stage->mdl16, 1);
    }
    HuSprPosSet(stage->sprGrp, 1, 41.0f, 420.0f - 0.00875f * h);
}

/* Starts raising the tower by n x 400 units (n is the sum of the dice faces). */
void fn_1_1D8C(M786GAME *game, M786STAGE *stage, s32 n)
{
    if (stage->busy == 0) {
        if (stage->progress + n > 100) {
            n = 100 - stage->progress;
        }
        stage->busy = 1;
        stage->add = n;
        stage->remain = 400.0f * n;
        stage->minSpeed = 0.0f;
        stage->speed = 0.0f;
        stage->t = 0.0f;
        stage->shake = 15;
        stage->camX = game->cam.center.x;
        stage->camY = game->cam.center.y;
        stage->targetHeight = stage->height + stage->remain;
        stage->phase = 1;
        Hu3DModelAttrReset(game->models[0], M786_ATTR_MOT_PAUSE);
        Hu3DMotionSpeedSet(game->models[0], 0.001f);
        if (lbl_1_bss_18 != -1) {
            HuAudFXStop(lbl_1_bss_18);
            lbl_1_bss_18 = -1;
        }
        if (stage->se == -1) {
            stage->se = HuAudFXPlay(0x7BC);
        }
    }
}

/* Ends the raise early (used when the player fails). */
void fn_1_1F04(M786GAME *game)
{
    M786STAGE *stage = &game->stage;

    if (stage->busy != 0) {
        stage->busy = 0;
        stage->progress = stage->height / 400.0f;
        stage->phase = 0;
        Hu3DModelAttrSet(game->models[0], M786_ATTR_MOT_PAUSE);
        Hu3DModelAttrReset(game->models[1], M786_ATTR_MOT_PAUSE);
        Hu3DMotionTimeSet(game->models[1], 0.0f);
        if (stage->se != -1) {
            HuAudFXStop(stage->se);
            stage->se = -1;
        }
        HuAudFXPlay(0x7BD);
    }
}

/* Tower raise state machine: 1 speed up, 2 cruise, 3 slow down, 4 settle. */
void fn_1_1FD0(M786GAME *game, M786STAGE *stage)
{
    f32 amp;

    switch (stage->phase) {
        case 0:
            if (stage->shake != 0) {
                stage->shake--;
                amp = 12.0f * fn_1_11750(stage->shake, 15);
                game->cam.center.y = stage->camY + amp * sin(M_PI * ((stage->shake * 720) / 15) / 180.0);
                omCameraViewSetMulti(1, &game->cam);
            }
            break;
        case 1:
            stage->t += 1.0f;
            stage->speed = 33.33333206176758 - 33.33333206176758 * cos(M_PI * (90.0f * stage->t / 60.0f) / 180.0);
            if (stage->speed >= 33.333332f) {
                stage->speed = 33.333332f;
            }
            stage->minSpeed += stage->speed;
            if (stage->t >= 60.0f) {
                stage->busy = 2;
                stage->phase = 2;
            }
            Hu3DMotionSpeedSet(game->models[0], sin(M_PI * (90.0f * stage->t / 60.0f) / 180.0));
            break;
        case 2:
            break;
        case 3:
            stage->speed = 33.33333206176758 - 33.33333206176758 * cos(M_PI * (90.0f * stage->t / 60.0f) / 180.0);
            if (stage->t > 0.0f) {
                stage->t -= 1.0f;
            } else {
                stage->phase = 4;
            }
            Hu3DMotionSpeedSet(game->models[0], sin(M_PI * (90.0f * stage->t / 60.0f) / 180.0));
            break;
    }
    if (stage->phase != 0) {
        stage->height += stage->speed;
        stage->remain -= stage->speed;
        stage->progress = stage->height / 400.0f;
        if (stage->remain < stage->minSpeed && stage->phase < 3) {
            stage->busy = 3;
            stage->phase = 3;
            Hu3DModelAttrReset(game->models[1], M786_ATTR_MOT_PAUSE);
            Hu3DMotionTimeSet(game->models[1], 0.0f);
        }
        game->cam.center.y = stage->camY + 3.0f * stage->speed;
        omCameraViewSetMulti(1, &game->cam);
        if (stage->remain <= 0.0f) {
            stage->busy = 0;
            stage->remain = 0.0f;
            stage->height = stage->targetHeight;
            stage->progress = stage->height / 400.0f;
            stage->phase = 0;
            if (stage->progress != 100) {
                fn_1_2D38(game);
            }
            stage->barFrom = stage->height;
            HuSprAttrSet(stage->sprGrp, 2, 4);
            Hu3DModelAttrSet(game->models[0], M786_ATTR_MOT_PAUSE);
            if (stage->se != -1) {
                HuAudFXStop(stage->se);
                stage->se = -1;
            }
            HuAudFXPlay(0x7BD);
        }
        fn_1_1A4C(stage, stage->height);
    }
}

/* Moves the progress bar by n x 400 (clamped to 40000). */
void fn_1_24EC(M786GAME *game, s32 n)
{
    M786STAGE *stage = &game->stage;

    stage->barTimer = 0;
    stage->barMove = 1;
    stage->barTo = stage->barFrom + 400.0f * n;
    if (stage->barTo > 40000.0f) {
        stage->barTo = 40000.0f;
    }
}

/* Per frame tower logic: when all four dice stopped in the main phase, raise the tower by the face sum. */
void fn_1_257C(M786GAME *game)
{
    M786STAGE *stage = &game->stage;
    f32 d;
    f32 s;

    if (fn_1_2BCC(game) == 1 && stage->busy == 0 && MgSeqModeGet() == 5) {
        fn_1_1D8C(game, stage, fn_1_2C20(game));
    }
    if (stage->barMove == 1) {
        if (stage->barTimer == 0) {
            HuSprAttrReset(stage->sprGrp, 2, 4);
        }
        stage->barTimer++;
        d = (stage->barTo - stage->barFrom) * fn_1_11858(stage->barTimer, 15);
        HuSprPosSet(stage->sprGrp, 2, 41.0f, 420.0f - 0.00875f * (stage->barFrom + d));
        s = 0.15 * sin(M_PI * (180.0f * fn_1_11750(stage->barTimer, 15)) / 180.0);
        HuSprScaleSet(stage->sprGrp, 2, 1.0f - s, 1.0 + s);
        if (stage->barTimer == 15) {
            stage->barMove = 0;
            stage->barFrom = stage->barTo;
        }
    }
    fn_1_1FD0(game, stage);
}

/* Places the four dice blocks and their face models. */
void fn_1_2880(M786GAME *game)
{
    s32 i;
    s32 j;
    s16 m;
    M786BOX *box;

    {
        Vec v = { -475.0f, 350.0f, -475.0f };
        Vec *p = &v;

        game->box[0].home = *p;
    }
    {
        Vec v = { 475.0f, 350.0f, -475.0f };
        Vec *p = &v;

        game->box[1].home = *p;
    }
    {
        Vec v = { -475.0f, 350.0f, 475.0f };
        Vec *p = &v;

        game->box[2].home = *p;
    }
    {
        Vec v = { 475.0f, 350.0f, 475.0f };
        Vec *p = &v;

        game->box[3].home = *p;
    }
    for (i = 0; i < 4; i++) {
        box = &game->box[i];
        box->no = i;
        box->state = 0;
        box->face = 0;
        box->timer = 0;
        box->pos = box->home;
        box->scale.x = box->scale.y = box->scale.z = 1.0f;
        box->se = -1;
        for (j = 0; j < 10; j++) {
            if (i == 0) {
                m = game->models[j + 30];
                box->faces[j] = m;
            } else {
                m = Hu3DModelLink(game->models[j + 30]);
                box->faces[j] = m;
            }
            Hu3DModelAttrSet(m, 1);
            Hu3DModelPosSetV(m, &box->pos);
            Hu3DModelScaleSetV(m, &box->scale);
            Hu3DModelRotSet(m, 0.0f, 0.0f, 0.0f);
            Hu3DModelShadowSet(m);
        }
        m = game->bgModels[i + 1];
        box->mdl = m;
        Hu3DModelPosSetV(m, &box->pos);
        Hu3DModelScaleSet(m, box->scale.x, box->scale.y, box->scale.z);
        fn_1_2B1C(game, box, frandmod(10) + 1);
    }
}

/* Shows face n of a block (if the same face is already shown, the next one). */
void fn_1_2B1C(M786GAME *game, M786BOX *box, s32 n)
{
    box->prevFace = box->face;
    if (box->prevFace == n) {
        box->face = n + 1;
        if (box->face > 10) {
            box->face = 1;
        }
    } else {
        box->face = n;
    }
    if (box->prevFace != 0) {
        Hu3DModelAttrSet(box->faces[box->prevFace - 1], 1);
    }
    Hu3DModelAttrReset(box->faces[box->face - 1], 1);
}

/* All four blocks stopped? */
s32 fn_1_2BCC(M786GAME *game)
{
    s32 all = 1;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (game->box[i].state != 1) {
            all = 0;
            break;
        }
    }
    return all;
}

/* Sum of the four shown faces. */
s32 fn_1_2C20(M786GAME *game)
{
    s32 sum = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        sum += game->box[i].face;
    }
    return sum;
}

/* Stops all spinning blocks. */
void fn_1_2C68(M786GAME *game)
{
    M786BOX *box;
    s32 i;

    for (i = 0; i < 4; i++) {
        box = &game->box[i];
        if (box->state == 2) {
            box->state = 1;
            if (box->se != -1) {
                HuAudFXStop(box->se);
                box->se = -1;
            }
        }
    }
}

/* Stops one block. */
void fn_1_2CEC(M786GAME *game, M786BOX *box)
{
    box->state = 1;
    if (box->se != -1) {
        HuAudFXStop(box->se);
        box->se = -1;
    }
}

/* Starts all idle blocks spinning. */
void fn_1_2D38(M786GAME *game)
{
    M786BOX *box;
    s32 i;

    for (i = 0; i < 4; i++) {
        box = &game->box[i];
        if (box->state == 1 || box->state == 0) {
            box->state = 2;
            box->timer = 0;
            if (box->se == -1) {
                box->se = fn_1_12110(0x7BE, box->faces[0], 1);
            }
        }
    }
}

/* Spinning block: change face every 5 frames. */
void fn_1_2DD4(M786GAME *game, M786BOX *box)
{
    box->timer++;
    if (box->timer > 4) {
        box->timer = 0;
        fn_1_2B1C(game, box, frandmod(10) + 1);
    }
}

/* A player pressed the button: stop block idx, bounce it and add its face to the bar. */
void fn_1_2EAC(M786GAME *game, s32 idx)
{
    M786BOX *box = &game->box[idx];

    if (box->state == 2) {
        box->timer = 0;
        box->state = 3;
        omVibrate(game->player.no, 20, 7, 3);
        fn_1_24EC(game, box->face);
        if (box->se != -1) {
            HuAudFXStop(box->se);
            box->se = -1;
        }
        fn_1_12110(0x7BF, box->faces[0], 1);
    }
}

/* Bounce of a stopped block. */
void fn_1_2FDC(M786GAME *game, M786BOX *box)
{
    f32 s = sin(M_PI * (180.0 * fn_1_11750(box->timer, 15)) / 180.0);

    box->scale.x = 1.0f + s;
    box->scale.y = 1.0f - 0.5f * s;
    box->scale.z = 1.0f + s;
    box->pos = box->home;
    box->pos.y += 150.0f * (1.5f * s);
    Hu3DModelPosSetV(box->faces[box->face - 1], &box->pos);
    Hu3DModelScaleSetV(box->faces[box->face - 1], &box->scale);
    Hu3DModelPosSetV(box->mdl, &box->pos);
    Hu3DModelScaleSet(box->mdl, box->scale.x, box->scale.y, box->scale.z);
    box->timer++;
    if (box->timer > 15) {
        box->state = 1;
        if (box->se != -1) {
            HuAudFXStop(box->se);
            box->se = -1;
        }
    }
}

/* Per frame block update. */
void fn_1_317C(M786GAME *game)
{
    M786BOX *box;
    s32 i;

    for (i = 0; i < 4; i++) {
        box = &game->box[i];
        switch (box->state) {
            case 0:
            case 1:
                break;
            case 2:
                fn_1_2DD4(game, box);
                break;
            case 3:
                fn_1_2FDC(game, box);
                break;
        }
        fn_1_3430(game, box);
    }
}

/* Block hits actors: an actor inside the block's box gets bit (19 + box no) in its flags. */
void fn_1_3430(M786GAME *game, M786BOX *box)
{
    Vec lo;
    Vec hi;
    M786ACTOR *actor;
    s32 i;

    lo.x = box->pos.x - 75.0f * box->scale.x;
    hi.x = box->pos.x + 75.0f * box->scale.x;
    lo.y = box->pos.y - 75.0f * box->scale.y;
    hi.y = box->pos.y + 75.0f * box->scale.y;
    lo.z = box->pos.z - 75.0f * box->scale.z;
    hi.z = box->pos.z + 75.0f * box->scale.z;
    for (i = 0; i < 12; i++) {
        actor = &game->actors[i];
        switch (actor->state) {
            case 1:
                if (fn_1_9840(lo, hi, actor->pos, 50.0f) == 1) {
                    actor->flags |= 1 << (box->no + 19);
                }
                break;
            case 3:
                if (actor->sub < 2) {
                    if (fn_1_9840(lo, hi, actor->pos, 50.0f) == 1) {
                        actor->flags |= 1 << (box->no + 19);
                    }
                }
                break;
        }
    }
}

char lbl_1_data_124[] = "koopa";
char lbl_1_data_12A[10] = "rgbkoopa";

/* Creates the two chasers and their models. */
void fn_1_36A8(M786GAME *game)
{
    Vec posTbl[2] = { { 0.0f, 0.0f, -1000.0f }, { 0.0f, 0.0f, 1000.0f } };
    Vec rotTbl[2] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, -180.0f, 0.0f } };
    s32 thr[2] = { 0, 50 };
    M786ENEMY *enemy;
    s32 i;
    s32 j;
    s16 mdl;

    for (i = 0; i < 2; i++) {
        enemy = &game->enemies[i];
        enemy->pad0 = i;
        mdl = game->models[i == 0 ? 0x10 : 0x11];
        enemy->mdl = mdl;
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, 0x40000002);
        Hu3DModelAttrSet(mdl, 0x40000001);
        if (i == 0) {
            Hu3DMotionSet(mdl, game->jmot[0]);
        } else {
            Hu3DMotionSet(mdl, game->jmot[4]);
        }
        if (i == 0) {
            mdl = game->models[19];
            enemy->mdl4 = mdl;
        } else if (i == 1) {
            mdl = game->models[18];
            enemy->mdl4 = mdl;
        } else {
            mdl = Hu3DModelLink(game->models[18]);
            enemy->mdl4 = mdl;
        }
        Hu3DModelAttrReset(mdl, 0x40000002);
        Hu3DModelAttrSet(mdl, 0x40000001);
        if (i == 0) {
            Hu3DModelHookSet(mdl, lbl_1_data_124, enemy->mdl);
            Hu3DModelPosSet(enemy->mdl, 0.0f, -50.0f, -50.0f);
        } else {
            Hu3DModelHookSet(mdl, lbl_1_data_12A, enemy->mdl);
        }
        Hu3DModelPosSetV(mdl, &posTbl[i]);
        Hu3DModelRotSetV(mdl, &rotTbl[i]);
        for (j = 0; j < 3; j++) {
            if (i == 0) {
                enemy->mdls[j] = game->models[j + 0x14];
            } else {
                enemy->mdls[j] = Hu3DModelLink(game->models[j + 0x14]);
            }
            Hu3DModelAttrSet(enemy->mdls[j], 1);
            Hu3DModelAttrReset(enemy->mdls[j], 0x40000001);
            Hu3DModelAttrReset(enemy->mdls[j], 0x40000002);
            Hu3DModelPosSetV(enemy->mdls[j], &posTbl[i]);
            Hu3DModelRotSetV(enemy->mdls[j], &rotTbl[i]);
            if (0) { // MATCH HACK
                Hu3DModelAttrSet(enemy->mdls[j], 0x40000001);
                Hu3DModelAttrSet(enemy->mdls[j], 0x40000002);
                Hu3DMotionSet(enemy->mdls[j], game->jmot[j]);
            }
            if (j == 0) {
                Hu3DMotionTimeSet(enemy->mdls[j], 14.0f);
            }
        }
        enemy->motions = game->jmot;
        enemy->pos3 = posTbl[i];
        enemy->pos2 = enemy->pos3;
        enemy->pos = enemy->pos2;
        enemy->rot2 = rotTbl[i];
        enemy->rot = enemy->rot2;
        enemy->angle = enemy->rot.y;
        enemy->unk9C = 0;
        enemy->unkA0 = 0;
        enemy->speed = 50.0f;
        enemy->aiTarget = -1;
        enemy->flag108 = 0;
        if (enemy->pad0 == 0 || enemy->pad0 == 2) {
            enemy->dir = 1;
        } else {
            enemy->dir = -1;
        }
        enemy->f100 = 0.0f;
        if (game->stage.progress >= thr[i]) {
            enemy->state = 1;
            Hu3DModelAttrReset(enemy->mdl4, 1);
            Hu3DModelAttrReset(enemy->mdls[0], 1);
        } else {
            enemy->state = 0;
            Hu3DModelAttrSet(enemy->mdl4, 1);
            Hu3DModelAttrSet(enemy->mdls[0], 1);
        }
        enemy->bob = frandmod(240);
        fn_1_7884(game, enemy);
    }
}

void fn_1_3B58(M786GAME *game)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_3BB0(game, &game->enemies[i]);
    }
}

/* Interrupts an enemy and sends it back. */
void fn_1_3BB0(M786GAME *game, M786ENEMY *enemy)
{
    if (enemy->state != 0 && enemy->state != 1 && enemy->state != 8) {
        enemy->state = 1;
        enemy->speed = 50.0f;
        if (enemy->f100 > 0.0f) {
            enemy->sub = 0;
        } else {
            enemy->f100 = 0.0f;
            enemy->sub = 1;
        }
    }
}

/* Position of an enemy along its edge axis. */
static inline f32 EnemyEdgePos(M786ENEMY *enemy)
{
    if (enemy->pad0 < 2) {
        return enemy->pos.x;
    } else {
        return enemy->pos.z;
    }
}

/* Moves an enemy along its edge and sets its target one step ahead. */
void fn_1_3C2C(M786GAME *game, M786ENEMY *enemy)
{
    Mtx m;
    Vec w;
    f32 b;

    fn_1_3DB4(enemy);
    b = EnemyEdgePos(enemy);
    if (enemy->f100 > 0.0f) {
        enemy->f100 -= 0.44444445f;
        b += enemy->f100 * enemy->dir;
        if (enemy->pad0 < 2) {
            enemy->pos.x = b;
        } else {
            enemy->pos.z = b;
        }
    } else {
        enemy->f100 = 0.0f;
        enemy->sub = 1;
    }
    {
        Vec v = { 0.0f, 0.0f, 100.0f };
        Vec *p = &v;

        w = *p;
    }
    PSMTXRotRad(m, 'Y', 0.017453292f * enemy->angle);
    PSMTXMultVec(m, &w, &w);
    PSVECAdd(&enemy->pos, &w, &enemy->target);
}

/* Bobbing of an enemy (240 frame cycle). */
void fn_1_3DB4(M786ENEMY *enemy)
{
    enemy->pos.y = enemy->pos2.y + 25.0 * sin(M_PI * (360.0f * fn_1_11750(enemy->bob, 240)) / 180.0);
    if (enemy->bob < 240) {
        enemy->bob++;
    } else {
        enemy->bob = 0;
    }
}

/* Starts an enemy: places it at its side of the tower. */
void fn_1_3E60(M786GAME *game, M786ENEMY *enemy)
{
    if (enemy->state == 0) {
        enemy->state = 8;
        enemy->sub = 0;
        enemy->unkE4 = 0;
        enemy->p44 = enemy->pos2;
        enemy->p38 = enemy->p44;
        enemy->pos = enemy->p38;
        fn_1_3DB4(enemy);
        enemy->p44.y = enemy->pos.y;
        switch (enemy->pad0) {
            case 1:
                enemy->p38.x = enemy->p44.x = -game->enemies[0].pos.x;
                enemy->dir = game->enemies[0].dir * -1;
                break;
            case 2:
                enemy->p38.z = enemy->p44.z = game->enemies[0].pos.x;
                enemy->dir = game->enemies[0].dir;
                break;
            case 3:
                enemy->p38.z = enemy->p44.z = -game->enemies[0].pos.x;
                enemy->dir = game->enemies[0].dir * -1;
                break;
        }
        enemy->p38.y = -3000.0f;
    }
}

/* Enemy state 2 helper: moves the enemy to its target height, then gives up. */
void fn_1_4018(M786GAME *game, M786ENEMY *enemy)
{
    Vec w;
    f32 t;

    switch (enemy->sub) {
        case 0:
            Hu3DModelAttrReset(enemy->mdl4, 1);
            Hu3DModelAttrReset(enemy->mdls[0], 1);
            enemy->sub++;
        case 1: {
            Vec v = { 0.0f, 0.0f, 100.0f };
            Vec *p = &v;
            Mtx m;

            w = *p;
            PSMTXRotRad(m, 'Y', 0.017453292f * enemy->angle);
            PSMTXMultVec(m, &w, &w);
            PSVECAdd(&enemy->pos, &w, &enemy->target);
            t = fn_1_11858(enemy->unkE4, 120);
            enemy->pos = fn_1_119B8(t, &enemy->p38, &enemy->p44);
            enemy->unkE4++;
            if (enemy->unkE4 > 120) {
                enemy->sub++;
            }
            break;
        }
        case 2:
            enemy->state = 2;
            fn_1_3BB0(game, enemy);
            break;
    }
}

void fn_1_4204(M786GAME *game)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_425C(game, &game->enemies[i]);
    }
}

void fn_1_425C(M786GAME *game, M786ENEMY *enemy)
{
    if (enemy->state == 1) {
        enemy->state = 2;
        enemy->sub = 0;
        enemy->f100 = 0.0f;
        enemy->speed = 50.0f;
    }
}

/* Enemy state 2: walks back and forth along its edge. */
void fn_1_429C(M786GAME *game, M786ENEMY *enemy)
{
    Mtx m;
    Vec w;
    f32 a;
    f32 b;

    switch (enemy->sub) {
        case 0:
            fn_1_3DB4(enemy);
            if (enemy->pad0 < 2) {
                a = enemy->pos.x;
            } else {
                a = enemy->pos.z;
            }
            b = a;
            if ((enemy->dir == 1 && b > 400.0f) || (enemy->dir == -1 && b < -400.0f)) {
                enemy->f100 -= 0.22222222f;
                if (enemy->f100 <= 0.0f) {
                    enemy->dir *= -1;
                    enemy->f100 = 0.0f;
                }
            } else if (enemy->f100 < 6.6666665f) {
                enemy->f100 += 0.22222222f;
            } else {
                enemy->f100 = 6.6666665f;
            }
            b += enemy->f100 * enemy->dir;
            if (enemy->pad0 < 2) {
                enemy->pos.x = b;
            } else {
                enemy->pos.z = b;
            }
            enemy->target.x = enemy->target.z = 0.0f;
            enemy->target.y = enemy->pos.y;
            {
                Vec v = { 0.0f, 0.0f, 1100.0f };
                Vec *p = &v;

                w = *p;
            }
            PSMTXRotRad(m, 'Y', 0.017453292f * enemy->angle);
            PSMTXMultVec(m, &w, &w);
            PSVECAdd(&enemy->pos2, &w, &enemy->target);
            if (enemy->unkA0 == 1) {
                fn_1_5C8C(game, enemy);
            }
            break;
    }
}

void fn_1_4574(M786GAME *game, M786ENEMY *enemy, s32 a, s32 b)
{
    if (enemy->state == 1) {
        enemy->state = 3;
        enemy->sub = 0;
        enemy->arg0 = a;
        enemy->arg1 = b;
        enemy->speed = 15.0f;
    }
}

/* Enemy state 3: swoops down onto the player (arg0 and arg1 are frame counts). */
void fn_1_45AC(M786GAME *game, M786ENEMY *enemy)
{
    Vec diff;
    f32 dist;

    switch (enemy->sub) {
        case 0:
            fn_1_3DB4(enemy);
            enemy->target = game->player.mg->actor->pos;
            PSVECSubtract(&enemy->target, &enemy->pos, &diff);
            dist = PSVECMag(&diff);
            enemy->target.y = enemy->pos.y + dist * dist / 8000.0f;
            enemy->arg0--;
            if (enemy->arg0 == 0) {
                enemy->unk9C = 1;
                enemy->sub++;
            }
            break;
        case 1:
            if (fn_1_82B8(game, enemy) != 0) {
                PSVECSubtract(&enemy->target, &enemy->pos, &diff);
                PSVECNormalize(&diff, &diff);
                PSVECScale(&diff, &enemy->velB0, 25.0f);
                enemy->posA4 = enemy->pos;
                enemy->arg0 = 0;
                enemy->sub++;
                fn_1_12110(0x7C1, enemy->mdl4, 1);
            } else {
                break;
            }
        case 2:
            enemy->arg0 = 0;
            enemy->sub++;
        case 3:
            if (enemy->arg0 <= 16) {
                enemy->arg0++;
                enemy->pos.x = enemy->posA4.x - enemy->velB0.x * sin(M_PI * (180.0f * fn_1_11750(enemy->arg0, 16)) / 180.0);
                enemy->pos.y = enemy->posA4.y - enemy->velB0.y * sin(M_PI * (180.0f * fn_1_11750(enemy->arg0, 16)) / 180.0);
                enemy->pos.z = enemy->posA4.z - enemy->velB0.z * sin(M_PI * (180.0f * fn_1_11750(enemy->arg0, 16)) / 180.0);
                break;
            } else {
                enemy->pos = enemy->posA4;
                enemy->unk9C = 0;
                enemy->sub++;
            }
        case 4:
            enemy->arg1--;
            if (enemy->arg1 != 0) {
                enemy->arg0 = 16;
                enemy->sub = 0;
            } else {
                fn_1_3BB0(game, enemy);
            }
            break;
    }
    switch (enemy->sub) {
        case 0:
        case 1:
        case 4:
            if (enemy->unkA0 == 1) {
                fn_1_5C8C(game, enemy);
            }
            break;
    }
}

void fn_1_49F8(M786GAME *game)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_4A50(game, &game->enemies[i]);
    }
}

void fn_1_4A50(M786GAME *game, M786ENEMY *enemy)
{
    if (enemy->state == 1) {
        enemy->state = 4;
        enemy->sub = 0;
        enemy->speed = 8.0f;
    }
}

/* Enemy state 4: turns to face front, then runs along its edge. */
void fn_1_4A80(M786GAME *game, M786ENEMY *enemy)
{
    Mtx m;
    Vec w;

    fn_1_3DB4(enemy);
    {
        Vec v = { 0.0f, 0.0f, 1100.0f };
        Vec *p = &v;

        w = *p;
    }
    PSMTXRotRad(m, 'Y', 0.017453292f * enemy->angle);
    PSMTXMultVec(m, &w, &w);
    PSVECAdd(&enemy->pos, &w, &enemy->target);
    switch (enemy->sub) {
        case 0:
            if (fabs(enemy->rot.y - enemy->angle) < 0.01f) {
                enemy->sub++;
            }
            break;
        case 1:
            enemy->tgtActor = fn_1_8F5C(game, enemy);
            if (enemy->tgtActor != NULL) {
                if (enemy->pos.x >= 0.0f) {
                    enemy->dir = 1;
                } else {
                    enemy->dir = -1;
                }
                enemy->unkD0 = 0;
                fn_1_12110(0x7C5, enemy->mdl4, 1);
                enemy->sub++;
            }
            break;
        case 2:
            enemy->unkD0++;
            if (enemy->unkD0 > 83) {
                if ((enemy->dir == 1 && enemy->pos.x > 400.0f) || (enemy->dir == -1 && enemy->pos.x < -400.0f)) {
                    enemy->f100 -= 0.11111111f;
                    if (enemy->f100 <= 0.0f) {
                        enemy->dir *= -1;
                        enemy->f100 = 0.0f;
                    }
                } else if (enemy->f100 < 1.6666666f) {
                    enemy->f100 += 0.11111111f;
                } else {
                    enemy->f100 = 1.6666666f;
                }
                enemy->pos.x += enemy->f100 * enemy->dir;
            }
            if (enemy->tgtActor->state == 0) {
                fn_1_3BB0(game, enemy);
            }
            break;
    }
    switch (enemy->sub) {
        case 0:
            if (enemy->unkA0 == 1) {
                fn_1_5C8C(game, enemy);
            }
            break;
    }
}

void fn_1_4EA8(M786GAME *game, M786ENEMY *enemy, s32 a, s32 b)
{
    if (enemy->state == 1) {
        enemy->state = 5;
        enemy->sub = 0;
        enemy->arg2 = a;
        enemy->arg3 = b;
        enemy->speed = 15.0f;
    }
}

/* Enemy state 5: like state 3 (arg2 and arg3 are frame counts), fixed height. */
void fn_1_4EE0(M786GAME *game, M786ENEMY *enemy)
{
    Vec diff;

    switch (enemy->sub) {
        case 0:
            fn_1_3DB4(enemy);
            enemy->target = game->player.mg->actor->pos;
            enemy->target.y = enemy->pos.y;
            enemy->arg2--;
            if (enemy->arg2 == 0) {
                enemy->unk9C = 1;
                enemy->sub++;
            }
            break;
        case 1:
            if (fn_1_9DF0(game, enemy) == 0) {
                break;
            }
            PSVECSubtract(&enemy->target, &enemy->pos, &diff);
            PSVECNormalize(&diff, &diff);
            PSVECScale(&diff, &enemy->velB0, 25.0f);
            enemy->posA4 = enemy->pos;
            enemy->arg2 = 0;
            enemy->sub++;
            fn_1_12110(0x7C3, enemy->mdl4, 1);
        case 2:
            enemy->arg2 = 0;
            enemy->sub++;
        case 3:
            if (enemy->arg2 <= 16) {
                enemy->arg2++;
                enemy->pos.x = enemy->posA4.x - enemy->velB0.x * sin(M_PI * (180.0f * fn_1_11750(enemy->arg2, 16)) / 180.0);
                enemy->pos.y = enemy->posA4.y - enemy->velB0.y * sin(M_PI * (180.0f * fn_1_11750(enemy->arg2, 16)) / 180.0);
                enemy->pos.z = enemy->posA4.z - enemy->velB0.z * sin(M_PI * (180.0f * fn_1_11750(enemy->arg2, 16)) / 180.0);
                break;
            } else {
                enemy->pos = enemy->posA4;
                enemy->unk9C = 0;
                enemy->sub++;
            }
        case 4:
            enemy->arg3--;
            if (enemy->arg3 != 0) {
                enemy->arg2 = 16;
                enemy->sub = 0;
            } else {
                fn_1_3BB0(game, enemy);
            }
            break;
    }
    switch (enemy->sub) {
        case 0:
        case 1:
        case 4:
            if (enemy->unkA0 == 1) {
                fn_1_5C8C(game, enemy);
            }
            break;
    }
}

/* Starts the enemies running to x position v->x (state 6). */
void fn_1_52E8(M786GAME *game, Vec *v)
{
    M786ENEMY *e0 = &game->enemies[0];
    M786ENEMY *enemy;
    f32 dist;
    s32 dirv;
    s32 i;

    e0->p44 = e0->pos;
    e0->p38 = e0->p44;
    e0->p38.x = v->x;
    e0->state = 6;
    e0->sub = 0;
    e0->unkD8 = 0;
    dist = fabs((e0->pos.x - v->x));
    e0->unkDC = (s32)(30.0f * fn_1_11750((s32)dist, 0x415)) + 30;
    if (e0->pos.x < v->x) {
        dirv = 1;
    } else {
        dirv = -1;
    }
    e0->dir = dirv;
    for (i = 1; i < 2; i++) {
        enemy = &game->enemies[i];
        if (enemy->state == 2 || enemy->state == 1) {
            enemy->p44 = enemy->pos;
            enemy->p38 = enemy->p44;
            switch (i) {
                case 1:
                    enemy->p38.x = -e0->p38.x;
                    enemy->dir = e0->dir * -1;
                    break;
                case 2:
                    enemy->p38.z = e0->p38.x;
                    enemy->dir = e0->dir;
                    break;
                case 3:
                    enemy->p38.z = -e0->p38.x;
                    enemy->dir = e0->dir * -1;
                    break;
            }
            enemy->state = 6;
            enemy->sub = 0;
            enemy->unkD8 = 0;
            enemy->unkDC = e0->unkDC;
        }
    }
}

/* Enemy state 6: runs to p38. */
void fn_1_5514(M786GAME *game, M786ENEMY *enemy)
{
    Mtx m;
    Vec w;
    f32 t;

    switch (enemy->sub) {
        case 0: {
            Vec v = { 0.0f, 0.0f, 800.0f };
            Vec *p = &v;

            w = *p;
            PSMTXRotRad(m, 'Y', 0.017453292f * enemy->angle);
            PSMTXMultVec(m, &w, &w);
            PSVECAdd(&enemy->p38, &w, &enemy->target);
            enemy->target.y = enemy->pos.y;
            t = fn_1_118F8(enemy->unkD8, enemy->unkDC);
            enemy->pos = fn_1_119B8(t, &enemy->p44, &enemy->p38);
            fn_1_3DB4(enemy);
            enemy->unkD8++;
            if (enemy->unkD8 > enemy->unkDC) {
                fn_1_3BB0(game, enemy);
            }
            break;
        }
    }
}

void fn_1_573C(M786GAME *game, s32 arg)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_579C(game, &game->enemies[i], arg);
    }
}

void fn_1_579C(M786GAME *game, M786ENEMY *enemy, s32 arg)
{
    if (enemy->state == 1 && enemy->aiTarget != arg) {
        enemy->aiNext = arg;
        enemy->state = 7;
        if (enemy->aiTarget == -1) {
            enemy->sub = 10;
        } else {
            enemy->sub = 0;
        }
    }
}

/* Enemy state 7: switches the model set for the next ai target (aiNext). */
void fn_1_57E4(M786GAME *game, M786ENEMY *enemy)
{
    Mtx m;
    Vec w;
    f32 t;

    fn_1_3DB4(enemy);
    {
        Vec v = { 0.0f, 0.0f, 1100.0f };
        Vec *p = &v;

        w = *p;
    }
    PSMTXRotRad(m, 'Y', 0.017453292f * enemy->angle);
    PSMTXMultVec(m, &w, &w);
    PSVECAdd(&enemy->pos, &w, &enemy->target);
    switch (enemy->sub) {
        case 0:
            Hu3DModelAttrReset(enemy->mdls[0], 0x40000004);
            Hu3DModelAttrReset(enemy->mdls[0], 0x40000002);
            enemy->unkE0 = 0;
            enemy->sub++;
            break;
        case 1:
            t = fn_1_11750(enemy->unkE0, 15);
            Hu3DModelScaleSet(enemy->mdls[1], 1.0f, 1.0f, 1.0 - t);
            Hu3DModelScaleSet(enemy->mdls[2], 1.0f, 1.0f, 1.0 - t);
            enemy->unkE0++;
            if (enemy->unkE0 > 15) {
                Hu3DModelAttrSet(enemy->mdls[1], 1);
                Hu3DModelAttrSet(enemy->mdls[2], 1);
                enemy->sub++;
            }
            break;
        case 2:
            if (Hu3DMotionEndCheck(enemy->mdls[0]) == 1) {
                if (enemy->aiNext == -1) {
                    enemy->aiTarget = enemy->aiNext;
                    enemy->sub = 20;
                } else {
                    enemy->sub = 10;
                }
            }
            break;
        case 10:
            Hu3DModelAttrSet(enemy->mdls[0], 0x40000004);
            Hu3DModelAttrReset(enemy->mdls[0], 0x40000002);
            enemy->unkE0 = 0;
            Hu3DModelAttrReset(enemy->mdls[enemy->aiNext == 0 ? 2 : 1], 1);
            Hu3DModelScaleSet(enemy->mdls[1], 1.0f, 1.0f, 0.01f);
            Hu3DModelScaleSet(enemy->mdls[2], 1.0f, 1.0f, 0.01f);
            enemy->sub++;
            break;
        case 11:
            t = fn_1_11750(enemy->unkE0, 15);
            Hu3DModelScaleSet(enemy->mdls[1], 1.0f, 1.0f, t);
            Hu3DModelScaleSet(enemy->mdls[2], 1.0f, 1.0f, t);
            enemy->unkE0++;
            if (enemy->unkE0 > 15) {
                enemy->sub++;
            }
            break;
        case 12:
            if (Hu3DMotionEndCheck(enemy->mdls[0]) == 1) {
                enemy->aiTarget = enemy->aiNext;
                enemy->sub = 20;
            }
            break;
        case 20:
            fn_1_3BB0(game, enemy);
            break;
    }
}

void fn_1_5C54(M786GAME *game)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        game->enemies[i].unkA0 = 1;
    }
}

/* Same as fn_1_3BB0 but also clears +0x9C. */
void fn_1_5C8C(M786GAME *game, M786ENEMY *enemy)
{
    enemy->unk9C = 0;
    fn_1_3BB0(game, enemy);
}

void fn_1_5D10(M786ENEMY *enemy, s32 a, f32 b)
{
    enemy->flag108 = 1;
    enemy->unk10C = a;
    enemy->unk110 = 0;
    enemy->unk114 = b;
}

/* Position of an enemy including its shake (flag108). */
Vec fn_1_5D2C(M786ENEMY *enemy)
{
    Vec pos = enemy->pos;
    f32 amp;

    if (enemy->flag108 == 0) {
        return pos;
    }
    enemy->unk110++;
    amp = enemy->unk114 * sin(M_PI * (90.0f + 90.0f * fn_1_11750(enemy->unk110, enemy->unk10C)) / 180.0);
    pos.x += amp * sin(M_PI * (45 * enemy->unk110) / 180.0);
    pos.y += (amp / 2.0f) * sin(M_PI * (90 * enemy->unk110) / 180.0);
    if (enemy->unk110 >= enemy->unk10C) {
        enemy->flag108 = 0;
    }
    return pos;
}

void fn_1_5F20(M786GAME *game, M786ENEMY *enemy)
{
    enemy->state = 10;
    enemy->sub = 0;
    enemy->unkE8 = 0;
    enemy->target = enemy->pos;
    enemy->target.y -= 500.0f;
    enemy->target.x -= 50.0f;
}

/* Enemy state 10: falls down, then hides. */
void fn_1_5F84(M786GAME *game, M786ENEMY *enemy)
{
    f32 t;

    switch (enemy->sub) {
        case 0:
            fn_1_3DB4(enemy);
            t = fn_1_117A8(enemy->unkE8, 120);
            enemy->pos.y -= 800.0f * t;
            enemy->unkE8++;
            if (enemy->unkE8 > 120) {
                Hu3DModelAttrSet(enemy->mdl4, 1);
                Hu3DModelAttrSet(enemy->mdls[0], 1);
                Hu3DModelAttrSet(enemy->mdls[1], 1);
                Hu3DModelAttrSet(enemy->mdls[2], 1);
                enemy->sub++;
            }
            break;
        case 1:
            break;
    }
}

void fn_1_60DC(M786GAME *game, M786ENEMY *enemy)
{
    enemy->state = 11;
    enemy->target = enemy->pos;
    1000.0f + enemy->target.x;
    enemy->target.y -= 200.0f;
    enemy->target.z -= 10.0f;
    enemy->pos2 = enemy->pos;
    enemy->sub = 0;
    enemy->unkEC = 0;
}

/* Enemy state 11: flies away. */
void fn_1_616C(M786GAME *game, M786ENEMY *enemy)
{
    f32 t;

    switch (enemy->sub) {
        case 0:
            t = fn_1_118F8(enemy->unkEC, 60);
            enemy->pos.x = enemy->pos2.x - 400.0f * t;
            t = fn_1_117A8(enemy->unkEC, 60);
            enemy->pos.y = enemy->pos2.y + 160.0f * t;
            enemy->unkEC++;
            if (enemy->unkEC > 60) {
                enemy->unkEC = 0;
                enemy->pos2 = enemy->pos;
                enemy->sub++;
            }
            break;
        case 1:
            t = fn_1_117A8(enemy->unkEC, 60);
            enemy->pos.x = enemy->pos2.x + 1500.0f * t;
            t = fn_1_11858(enemy->unkEC, 60);
            enemy->pos.y = enemy->pos2.y + 160.0f * t;
            enemy->target = enemy->pos;
            enemy->target.x += 1000.0f;
            enemy->target.y -= 280.0f;
            enemy->target.z -= 10.0f;
            enemy->unkEC++;
            if (enemy->unkEC > 60) {
                enemy->sub++;
            }
            break;
    }
}

/* Starts enemy state 12 (arrives from the side). */
void fn_1_633C(M786GAME *game, M786ENEMY *enemy)
{
    enemy->state = 12;
    enemy->sub = 0;
    enemy->unkEC = 0;
    {
        Vec v = { 0.0f, 0.0f, -1000.0f };

        VecCopyTo(&enemy->pos2, &v);
    }
    {
        Vec v = { 0.0f, 0.0f, -1000.0f };

        VecCopyTo(&enemy->p38, &v);
    }
    {
        Vec v = { 2500.0f, 200.0f, -1000.0f };

        VecCopyTo(&enemy->p44, &v);
    }
    enemy->angle = 0.0f;
    {
        Vec v = { 0.0f, -90.0f, 0.0f };

        VecCopyTo(&enemy->rot, &v);
    }
    {
        Vec v = { 0.0f, 0.0f, -0.0f };

        VecCopyTo(&enemy->target, &v);
    }
    enemy->f100 = 0.0f;
    enemy->speed = 15.0f;
}

/* Enemy state 12: moves in from the side. */
void fn_1_64DC(M786GAME *game, M786ENEMY *enemy)
{
    f32 t;

    switch (enemy->sub) {
        case 0:
            enemy->unkEC++;
            t = fn_1_11858(enemy->unkEC, 90);
            enemy->pos = fn_1_119B8(t, &enemy->p44, &enemy->p38);
            fn_1_3DB4(enemy);
            if (enemy->unkEC > 90) {
                enemy->sub++;
            }
            break;
        case 1:
            fn_1_3BB0(game, enemy);
            break;
    }
}

/* Per-frame update of the two chasers: turns them to face their target, runs the state handler, places the models. */
void fn_1_6690(M786GAME *game)
{
    M786ENEMY *enemy;
    Mtx mX;
    Mtx mY;
    Vec d;
    Vec shake;
    f32 len;
    f32 mot;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        enemy = &game->enemies[i];
        if (enemy->unk9C == 0) {
            PSVECSubtract(&enemy->target, &enemy->pos, &d);
            PSVECNormalize(&d, &d);
            enemy->rot2.y = fn_1_10DD4(180.0 * (atan2(d.x, d.z) / M_PI));
            if (enemy->rot2.y >= -45.0f && enemy->rot2.y < 45.0f) {
                enemy->rot2.x = fn_1_10DD4(180.0 * (atan2(-d.y, d.z) / M_PI));
            } else if (enemy->rot2.y >= 45.0f && enemy->rot2.y < 135.0f) {
                enemy->rot2.x = fn_1_10DD4(180.0 * (atan2(-d.y, d.x) / M_PI));
            } else if (enemy->rot2.y >= -135.0f && enemy->rot2.y < -45.0f) {
                enemy->rot2.x = fn_1_10DD4(180.0 * (atan2(-d.y, -d.x) / M_PI));
            } else {
                enemy->rot2.x = fn_1_10DD4(180.0 * (atan2(-d.y, -d.z) / M_PI));
            }
            PSVECSubtract(&enemy->rot2, &enemy->rot, &d);
            d.x = fn_1_10DD4(d.x);
            d.y = fn_1_10DD4(d.y);
            d.z = 0.0f;
            len = PSVECMag(&d);
            if (len > 0.01f) {
                PSVECNormalize(&d, &d);
                PSVECScale(&d, &d, len / enemy->speed);
            }
            PSVECAdd(&enemy->rot, &d, &enemy->rot);
            {
                Vec v = { 0.0f, 0.0f, 1.0f };
                Vec *p = &v;

                d = *p;
            }
            PSMTXRotRad(mX, 'X', 0.017453292f * enemy->rot.x);
            PSMTXRotRad(mY, 'Y', 0.017453292f * enemy->rot.y);
            PSMTXMultVec(mX, &d, &d);
            PSMTXMultVec(mY, &d, &enemy->fwd);
        }
        switch (enemy->state) {
            case 0:
                break;
            case 1:
                fn_1_3C2C(game, enemy);
                break;
            case 8:
                fn_1_4018(game, enemy);
                break;
            case 2:
                fn_1_429C(game, enemy);
                break;
            case 3:
                fn_1_45AC(game, enemy);
                break;
            case 4:
                fn_1_4A80(game, enemy);
                break;
            case 5:
                fn_1_4EE0(game, enemy);
                break;
            case 6:
                fn_1_5514(game, enemy);
                break;
            case 7:
                fn_1_57E4(game, enemy);
                break;
            case 10:
                fn_1_5F84(game, enemy);
                break;
            case 11:
                fn_1_616C(game, enemy);
                break;
            case 12:
                fn_1_64DC(game, enemy);
                break;
        }
        if (enemy->state != 0) {
            shake = fn_1_5D2C(enemy);
            Hu3DModelPosSetV(enemy->mdl4, &shake);
            Hu3DModelRotSetV(enemy->mdl4, &enemy->rot);
            for (j = 0; j < 3; j++) {
                Hu3DModelRotSetV(enemy->mdls[j], &enemy->rot);
                Hu3DModelPosSetV(enemy->mdls[j], &shake);
            }
            PSVECSubtract(&enemy->pos3, &enemy->pos, &d);
            mot = fabs(PSVECMag(&d));
            if (game->stage.busy != 0) {
                mot += game->stage.speed / 3.0f;
            }
            if (mot < 6.6666665f) {
                mot = 1.8f;
            } else {
                mot = 1.8f + (mot - 6.6666665f) / 3.0f;
                if (mot > 3.0f) {
                    mot = 3.0f;
                }
            }
            Hu3DMotionSpeedSet(enemy->mdl4, mot);
            enemy->pos3 = enemy->pos;
        }
    }
    if (Hu3DMotionIDGet(game->enemies[0].mdl) == game->enemies[0].motions[1]) {
        if (Hu3DMotionEndCheck(game->enemies[0].mdl) == 1) {
            if (lbl_1_bss_1C != -1) {
                HuAudSStreamFadeOut(lbl_1_bss_1C, 1000);
                lbl_1_bss_1C = -1;
            }
            if (game->enemies[0].unk104 != 0) {
                game->enemies[0].unk104--;
                if (game->enemies[0].unk104 == 0) {
                    Hu3DMotionShiftSet(game->enemies[0].mdl, game->enemies[0].motions[0], 0.0f, 16.0f, M786_ATTR_MOT_LOOP);
                }
            }
        }
    }
}

/* Creates the smoke particles of an enemy. */
void fn_1_7884(M786GAME *game, M786ENEMY *enemy)
{
    M786PARTICLEOBJ *obj;
    M786SPARK *spark;
    s32 i;

    enemy->particle = Hu3DParticleCreate(game->anim[0], 12);
    Hu3DModelAttrSet(enemy->particle, 1);
    Hu3DModelLayerSet(enemy->particle, 1);
    Hu3DModelCameraSet(enemy->particle, 1);
    Hu3DParticleColSet(enemy->particle, 0xE0, 0xE0, 0xE0);
    Hu3DParticleScaleSet(enemy->particle, 1.0f);
    Hu3DParticleBlendModeSet(enemy->particle, 0);
    Hu3DParticleTPLvlSet(enemy->particle, 1.0f);
    Hu3DParticleHookSet(enemy->particle, (HU3D_PARTICLE_HOOK)fn_1_7CD8);
    obj = *(M786PARTICLEOBJ **)((u8 *)Hu3DData + enemy->particle * sizeof(HU3DMODEL) + 0x120);
    obj->user = enemy;
    spark = obj->sparks;
    for (i = 0; i < 12;) {
        spark->size = 0.0f;
        spark->on = 0;
        spark->age = 0;
        i++;
        spark++;
    }
}

/* Puffs the smoke at pos. */
void fn_1_79A0(M786GAME *game, M786ENEMY *enemy, Vec *pos)
{
    M786PARTICLEOBJ *obj = *(M786PARTICLEOBJ **)((u8 *)Hu3DData + enemy->particle * sizeof(HU3DMODEL) + 0x120);
    M786SPARK *spark;
    s32 i;
    f32 speed;
    f32 ang;

    obj->user = enemy;
    spark = obj->sparks;
    for (i = 0; i < 12;) {
        spark->on = 1;
        spark->age = 0;
        speed = 4.0 + 0.2f * sin(M_PI * (u32)frandmod(180) / 180.0);
        ang = (360.0f * i / 12.0f) + 15.0 * sin(M_PI * (u32)frandmod(180) / 180.0);
        spark->accel.x = 30.0 * cos(M_PI * ang / 180.0);
        spark->accel.y = 30.0 * sin(M_PI * ang / 180.0);
        spark->accel.z = 0.0f;
        spark->vel.x = speed * cos(M_PI * ang / 180.0);
        spark->vel.y = speed * sin(M_PI * ang / 180.0);
        spark->vel.z = 1.0f;
        spark->unk34 = 0.0f;
        spark->size = 80.0f;
        spark->col.a = 0xE0;
        i++;
        spark++;
    }
    Hu3DModelAttrReset(enemy->particle, 1);
    Hu3DModelScaleSet(enemy->particle, 1.0f, 1.0f, 1.0f);
    Hu3DModelRotSet(enemy->particle, enemy->rot.x, enemy->rot.y, enemy->rot.z);
    Hu3DModelPosSet(enemy->particle, pos->x, pos->y, pos->z);
}

/* Particle hook: ages the puffs and fades them. */
void fn_1_7CD8(void *model, M786PARTICLEOBJ *obj)
{
    M786SPARK *spark;
    s32 i;
    s32 done;
    f32 f;

    done = 0;
    spark = obj->sparks;
    for (i = 0; i < 12;) {
        if (spark->on != 0) {
            spark->age++;
            if (spark->age > 30) {
                spark->on = 0;
                done = 1;
            } else {
                f = fn_1_11858(spark->age, 30);
                PSVECAdd(&spark->accel, &spark->vel, &spark->accel);
                PSVECScale(&spark->vel, &spark->vel, 0.98f);
                spark->vel.y += 0.1f;
                spark->size *= 1.01;
                spark->col.a = 224.0f - 224.0f * fn_1_11750(spark->age, 30);
            }
        }
        i++;
        spark++;
    }
    DCStoreRangeNoSync(obj->sparks, obj->count * sizeof(M786SPARK));
    if (done != 0) {
        Hu3DModelAttrSet(((M786ENEMY *)obj->user)->particle, 1);
    }
}

/* Clears the actors and creates the effect slots. */
void fn_1_7E3C(M786GAME *game)
{
    M786ACTOR *actor;
    s32 i;

    for (i = 0; i < 12; i++) {
        actor = &game->actors[i];
        actor->no = i;
        actor->state = 0;
        actor->se = -1;
    }
    for (i = 0; i < 6; i++) {
        if (i == 0) {
            game->slots[i].id = -1;
            game->slots[i].mdl = game->models[23];
            game->slots[i].mdl2 = game->models[24];
            game->slots[i].particle = game->models[25];
        } else {
            game->slots[i].id = -1;
            game->slots[i].mdl = Hu3DModelLink(game->models[23]);
            game->slots[i].mdl2 = Hu3DModelLink(game->models[24]);
            game->slots[i].particle = Hu3DModelLink(game->models[25]);
        }
        Hu3DModelShadowSet(game->slots[i].mdl);
    }
    for (; i < 8; i++) {
        if (i == 6) {
            game->slots[i].id = -1;
            game->slots[i].mdl = game->models[26];
            game->slots[i].mdl2 = game->models[27];
        } else {
            game->slots[i].id = -1;
            game->slots[i].mdl = Hu3DModelLink(game->models[26]);
            game->slots[i].mdl2 = Hu3DModelLink(game->models[27]);
        }
    }
    for (; i < 14; i++) {
        if (i == 8) {
            game->slots[i].id = -1;
            game->slots[i].mdl = game->models[28];
            game->slots[i].mdl2 = game->models[29];
        } else {
            game->slots[i].id = -1;
            game->slots[i].mdl = Hu3DModelLink(game->models[28]);
            game->slots[i].mdl2 = Hu3DModelLink(game->models[29]);
        }
        game->slots[i].particle = fn_1_AFD4(game);
        Hu3DModelShadowSet(game->slots[i].mdl);
    }
}

/* Takes a free actor and an effect slot of the given kind (0: 0 to 5, 1: 6 and 7, 2: 8 to 13). NULL if none. */
M786ACTOR *fn_1_8094(M786GAME *game, s32 kind)
{
    M786ACTOR *actor = NULL;
    s16 id = -1;
    s32 i;
    s32 start;
    s32 end;

    for (i = 0; i < 12; i++) {
        if (game->actors[i].state == 0) {
            actor = &game->actors[i];
            break;
        }
    }
    if (actor == NULL) {
        return NULL;
    }
    switch (kind) {
        case 0:
            start = 0;
            end = 6;
            break;
        case 1:
            start = 6;
            end = 8;
            break;
        case 2:
            start = 8;
            end = 14;
            break;
    }
    for (i = start; i < end; i++) {
        if (game->slots[i].id == -1) {
            game->slots[i].id = actor->no;
            actor->mdls[0] = game->slots[i].mdl;
            actor->mdls[1] = game->slots[i].mdl2;
            actor->mdls[2] = game->slots[i].particle;
            break;
        }
    }
    if (i == end) {
        actor = NULL;
    }
    return actor;
}

/* Releases the effect slot of an actor. */
void fn_1_81D8(M786GAME *game, M786ACTOR *actor)
{
    s32 i;

    actor->state = 0;
    for (i = 0; i < 14; i++) {
        if (game->slots[i].id == actor->no) {
            game->slots[i].id = -1;
        }
    }
}

void fn_1_8234(M786GAME *game)
{
    M786ACTOR *actor;
    s32 i;

    for (i = 0; i < 12; i++) {
        actor = &game->actors[i];
        if (actor->state == 1 || actor->state == 3) {
            actor->flags |= 0x800000;
        } else if (actor->state == 2) {
            if (actor->sub < 2) {
                actor->sub = 10;
            }
        }
    }
}

/* Chaser attack: throws a ring of 12 sparks and two beam actors from the chaser. Returns 1 if an actor was free. */
s32 fn_1_82B8(M786GAME *game, M786ENEMY *enemy)
{
    M786ACTOR *actor;
    M786SPARK *spark;
    Mtx mX;
    Mtx mY;
    Vec w;
    s16 mdl;
    s32 j;
    s32 i;
    M786PARTICLEOBJ *obj;
    f32 speed;
    f32 ang;

    actor = fn_1_8094(game, 0);
    if (actor == NULL) {
        return 0;
    }
    actor->rot = enemy->rot;
    PSMTXRotRad(mY, 'Y', 0.017453292f * actor->rot.y);
    PSMTXRotRad(mX, 'X', 0.017453292f * actor->rot.x);
    {
        Vec v = { 0.0f, 100.0f, 261.0f };
        Vec *p = &v;

        w = *p;
    }
    PSMTXMultVec(mX, &w, &w);
    PSMTXMultVec(mY, &w, &w);
    PSVECAdd(&enemy->pos, &w, &actor->pos);
    {
        Vec v = { 0.0f, 0.0f, 10.0f };
        Vec *p = &v;

        w = *p;
    }
    PSMTXMultVec(mX, &w, &w);
    PSMTXMultVec(mY, &w, &w);
    actor->vel = w;
    obj = *(M786PARTICLEOBJ **)((u8 *)Hu3DData + enemy->particle * sizeof(HU3DMODEL) + 0x120);
    obj->user = enemy;
    spark = obj->sparks;
    for (i = 0; i < 12;) {
        spark->on = 1;
        spark->age = 0;
        speed = 4.0 + 0.2f * sin(M_PI * (u32)frandmod(180) / 180.0);
        ang = (360.0f * i / 12.0f) + 15.0 * sin(M_PI * (u32)frandmod(180) / 180.0);
        spark->accel.x = 30.0 * cos(M_PI * ang / 180.0);
        spark->accel.y = 30.0 * sin(M_PI * ang / 180.0);
        spark->accel.z = 0.0f;
        spark->vel.x = speed * cos(M_PI * ang / 180.0);
        spark->vel.y = speed * sin(M_PI * ang / 180.0);
        spark->vel.z = 1.0f;
        spark->unk34 = 0.0f;
        spark->size = 80.0f;
        spark->col.a = 0xE0;
        i++;
        spark++;
    }
    Hu3DModelAttrReset(enemy->particle, 1);
    Hu3DModelScaleSet(enemy->particle, 1.0f, 1.0f, 1.0f);
    Hu3DModelRotSet(enemy->particle, enemy->rot.x, enemy->rot.y, enemy->rot.z);
    Hu3DModelPosSet(enemy->particle, actor->pos.x, actor->pos.y, actor->pos.z);
    for (j = 0; j < 2; j++) {
        mdl = actor->mdls[j];
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, M786_ATTR_MOT_PAUSE);
        Hu3DModelAttrSet(mdl, M786_ATTR_MOT_LOOP);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelPosSetV(mdl, &actor->pos);
        actor->rot = enemy->rot;
        actor->rot.y = fn_1_10DD4(180.0 * (atan2(actor->vel.x, actor->vel.z) / M_PI));
        Hu3DModelRotSetV(mdl, &actor->rot);
        Hu3DModelScaleSet(mdl, 0.1f, 0.1f, 0.1f);
    }
    actor->state = 1;
    actor->enemyNo = enemy->pad0;
    actor->flags = 0;
    actor->sub = 0;
    actor->timer = 0;
    return 1;
}

/* Actor state 1 (flying shot): spins, flies on, ends when far away or after a hit. */
void fn_1_886C(M786GAME *game, M786ACTOR *actor)
{
    Mtx mX;
    Mtx mY;
    Vec w;
    f32 t;
    s32 i;

    switch (actor->sub) {
        case 0:
            actor->timer++;
            t = fn_1_11750(actor->timer, 5);
            Hu3DModelScaleSet(actor->mdls[0], t, t, t);
            Hu3DModelScaleSet(actor->mdls[1], t, t, t);
            if (actor->timer < 5) {
                break;
            }
            actor->sub++;
        case 1:
            actor->rot.x += 0.2f;
            PSMTXRotRad(mX, 'X', 0.017453292f * actor->rot.x);
            PSMTXRotRad(mY, 'Y', 0.017453292f * actor->rot.y);
            {
                Vec v = { 0.0f, 0.0f, 10.0f };
                Vec *p = &v;

                w = *p;
            }
            PSMTXMultVec(mX, &w, &w);
            PSMTXMultVec(mY, &w, &actor->vel);
            PSVECAdd(&actor->pos, &actor->vel, &actor->pos);
            Hu3DModelPosSetV(actor->mdls[0], &actor->pos);
            Hu3DModelPosSetV(actor->mdls[1], &actor->pos);
            Hu3DModelRotSetV(actor->mdls[0], &actor->rot);
            Hu3DModelRotSetV(actor->mdls[1], &actor->rot);
            actor->flags |= fn_1_8BC8(game, actor);
            w = actor->pos;
            w.y = 0.0f;
            t = PSVECMag(&w);
            if (t > 1750.0f || actor->flags != 0) {
                actor->sub++;
            }
            break;
        case 2:
            Hu3DModelAttrSet(actor->mdls[0], 1);
            Hu3DModelAttrSet(actor->mdls[1], 1);
            Hu3DModelAttrReset(actor->mdls[2], 1);
            Hu3DModelAttrReset(actor->mdls[2], M786_ATTR_MOT_PAUSE);
            Hu3DModelAttrReset(actor->mdls[2], M786_ATTR_MOT_LOOP);
            Hu3DMotionTimeSet(actor->mdls[2], 0.0f);
            Hu3DMotionSpeedSet(actor->mdls[2], 2.0f);
            Hu3DModelPosSetV(actor->mdls[2], &actor->pos);
            fn_1_12110(0x7C2, actor->mdls[0], 1);
            actor->sub++;
            break;
        case 3:
            if (Hu3DMotionEndCheck(actor->mdls[2]) == 1) {
                Hu3DModelAttrSet(actor->mdls[2], 1);
                actor->sub++;
            }
            break;
        case 4:
            actor->state = 0;
            for (i = 0; i < 14; i++) {
                if (game->slots[i].id == actor->no) {
                    game->slots[i].id = -1;
                }
            }
            break;
    }
}

/* Hit tests of a shot against the player, the chasers, other actors, the blocks and the tower. Returns the hit bits. */
u32 fn_1_8BC8(M786GAME *game, M786ACTOR *actor)
{
    Vec diff;
    Vec pp;
    M786ENEMY *enemy;
    M786ACTOR *other;
    u32 hit = 0;
    f32 dist;
    s32 i;

    if (game->player.fail == 0) {
        pp = game->player.mg->actor->pos;
        PSVECSubtract(&pp, &actor->pos, &diff);
        diff.y = 0.0f;
        dist = PSVECMag(&diff);
        if (dist < 98.0f) {
            if (fabs(pp.y - actor->pos.y) < 110.0) {
                hit = 1;
                fn_1_C830(game, actor);
            }
        }
    }
    for (i = 0; i < 2; i++) {
        enemy = &game->enemies[i];
        if (enemy->state != 0 && enemy->pad0 != actor->enemyNo) {
            PSVECSubtract(&enemy->pos, &actor->pos, &diff);
            dist = PSVECMag(&diff);
            if (dist < 300.0f) {
                hit |= 1 << (i + 1);
                enemy->flag108 = 1;
                enemy->unk10C = 30;
                enemy->unk110 = 0;
                enemy->unk114 = 7.0f;
            }
        }
    }
    for (i = 0; i < 12; i++) {
        other = &game->actors[i];
        if (actor->no != other->no && other->state == 1 && other->sub < 2) {
            PSVECSubtract(&other->pos, &actor->pos, &diff);
            dist = PSVECMag(&diff);
            if (dist < 100.0f) {
                hit |= 1 << (i + 5);
                other->flags |= 1 << (actor->no + 5);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        PSVECSubtract(&game->stage.corner[i], &actor->pos, &diff);
        diff.y = 0.0f;
        dist = PSVECMag(&diff);
        if (dist < 100.0f) {
            hit |= 0x20000;
        }
    }
    if (fn_1_9840((Vec){ 550.0f, 0.0f, 550.0f }, (Vec){ -550.0f, -100.0f, -550.0f }, actor->pos, 50.0f) == 1) {
        hit |= 0x40000;
    }
    return hit;
}

/* Chaser state 4: picks an actor (kind 1), puts it in front of the chaser, returns it. */
M786ACTOR *fn_1_8F5C(M786GAME *game, M786ENEMY *enemy)
{
    M786ACTOR *actor;
    Vec dir;
    s16 mdl;

    actor = fn_1_8094(game, 1);
    if (actor == NULL) {
        return NULL;
    }
    PSVECSubtract(&enemy->target, &enemy->pos, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECNormalize(&dir, &dir);
    PSVECScale(&dir, &dir, 373.0f);
    dir.y += 120.0f;
    actor->vel = dir;
    PSVECAdd(&enemy->pos, &dir, &actor->pos);
    mdl = actor->mdls[enemy->pad0 == 0 ? 1 : 0];
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrReset(mdl, M786_ATTR_MOT_PAUSE);
    Hu3DModelAttrReset(mdl, M786_ATTR_MOT_LOOP);
    Hu3DModelPosSetV(mdl, &actor->pos);
    Hu3DModelRotSet(mdl, 0.0f, enemy->rot.y, 0.0f);
    Hu3DMotionTimeSet(mdl, 0.0f);
    actor->state = 2;
    actor->enemyNo = enemy->pad0;
    actor->flags = 0;
    actor->sub = 0;
    actor->timer = 0;
    return actor;
}

/* Actor state 2 hit box: a box growing from the chaser along its axis. Returns hit bits. */
u32 fn_1_9104(M786GAME *game, M786ACTOR *actor)
{
    M786ACTOR *other;
    Vec pp;
    u32 hit = 0;
    s32 i;

    if (actor->timer < 0x52) {
        return hit;
    }
    if (actor->timer < 0x5B) {
        switch (actor->enemyNo) {
            case 0:
                actor->boxLo.x = actor->pos.x - 50.0f;
                actor->boxHi.x = 50.0f + actor->pos.x;
                actor->boxLo.z = actor->pos.z;
                actor->boxHi.z = actor->pos.z + 255.0f * (actor->timer - 0x52);
                actor->boxLo.y = actor->pos.y - 50.0f;
                actor->boxHi.y = 50.0f + actor->pos.y;
                break;
            case 1:
                actor->boxLo.x = actor->pos.x - 50.0f;
                actor->boxHi.x = 50.0f + actor->pos.x;
                actor->boxLo.z = actor->pos.z;
                actor->boxHi.z = actor->pos.z - 255.0f * (actor->timer - 0x52);
                actor->boxLo.y = actor->pos.y - 50.0f;
                actor->boxHi.y = 50.0f + actor->pos.y;
                break;
            case 2:
                actor->boxLo.x = actor->pos.x;
                actor->boxHi.x = actor->pos.x - 255.0f * (actor->timer - 0x52);
                actor->boxLo.z = actor->pos.z - 50.0f;
                actor->boxHi.z = 50.0f + actor->pos.z;
                actor->boxLo.y = actor->pos.y - 50.0f;
                actor->boxHi.y = 50.0f + actor->pos.y;
                break;
            case 3:
                actor->boxLo.x = actor->pos.x;
                actor->boxHi.x = actor->pos.x + 255.0f * (actor->timer - 0x52);
                actor->boxLo.z = actor->pos.z - 50.0f;
                actor->boxHi.z = 50.0f + actor->pos.z;
                actor->boxLo.y = actor->pos.y - 50.0f;
                actor->boxHi.y = 50.0f + actor->pos.y;
                break;
        }
    } else {
        switch (actor->enemyNo) {
            case 0:
                actor->boxLo.x = actor->pos.x - 50.0f;
                actor->boxHi.x = 50.0f + actor->pos.x;
                actor->boxLo.z = actor->pos.z;
                actor->boxHi.z = 2550.0f + actor->pos.z;
                actor->boxLo.y = actor->pos.y - 50.0f;
                actor->boxHi.y = 50.0f + actor->pos.y;
                break;
            case 1:
                actor->boxLo.x = actor->pos.x - 50.0f;
                actor->boxHi.x = 50.0f + actor->pos.x;
                actor->boxLo.z = actor->pos.z;
                actor->boxHi.z = actor->pos.z - 2550.0f;
                actor->boxLo.y = actor->pos.y - 50.0f;
                actor->boxHi.y = 50.0f + actor->pos.y;
                break;
        }
    }
    if (game->player.fail == 0) {
        pp = game->player.mg->actor->pos;

        if (fn_1_9840(actor->boxLo, actor->boxHi, pp, 48.0f) == 1) {
            hit = 1;
            fn_1_C830(game, actor);
        }
    }
    for (i = 0; i < 12; i++) {
        other = &game->actors[i];
        if (actor->no != other->no && other->state == 1 && other->sub < 2) {
            pp = other->pos;
            if (fn_1_9840(actor->boxLo, actor->boxHi, pp, 50.0f) == 1) {
                hit |= 1 << (i + 5);
                other->flags |= 1 << (actor->no + 5);
            }
        }
    }
    for (i = 0; i < 12; i++) {
        other = &game->actors[i];
        if (actor->no != other->no && other->state == 3 && other->sub < 2) {
            pp = other->pos;
            if (fn_1_9840(actor->boxLo, actor->boxHi, pp, 50.0f) == 1) {
                hit |= 1 << (i + 5);
                other->flags |= 1 << (actor->no + 5);
            }
        }
    }
    return hit;
}

/* Box vs sphere overlap. Returns 1 if the box [a,b] and the cube around c with half size r overlap. */
s32 fn_1_9840(Vec a, Vec b, Vec c, f32 r)
{
    s32 hit = 0;
    f32 minX, maxX, minZ, maxZ, minY, maxY;

    minX = a.x < b.x ? a.x : b.x;
    maxX = a.x < b.x ? b.x : a.x;
    minY = a.y < b.y ? a.y : b.y;
    maxY = a.y < b.y ? b.y : a.y;
    minZ = a.z < b.z ? a.z : b.z;
    maxZ = a.z < b.z ? b.z : a.z;

    if (minX < c.x + r && maxX > c.x - r && minZ < c.z + r && maxZ > c.z - r && minY < c.y + r && maxY > c.y - r) {
        hit = 1;
    }
    return hit;
}

/* Actor state 2 (beam from a chaser): follows the chaser, hit box active in a frame window. */
void fn_1_9A40(M786GAME *game, M786ACTOR *actor)
{
    M786ENEMY *enemy = &game->enemies[actor->enemyNo];
    f32 t;
    s32 i;

    PSVECAdd(&enemy->pos, &actor->vel, &actor->pos);
    Hu3DModelPosSetV(actor->mdls[actor->enemyNo == 0 ? 1 : 0], &actor->pos);
    actor->timer++;
    switch (actor->sub) {
        case 0:
            if (actor->timer == 0x52) {
                actor->se = fn_1_12110(0x7C6, actor->mdls[0], 1);
                actor->sub++;
            }
            break;
        case 1:
            if (actor->se != -1) {
                fn_1_12358(actor->se, actor->mdls[0], 1);
            }
            if (Hu3DMotionTimeGet(actor->mdls[actor->enemyNo == 0 ? 1 : 0]) < 276.0f) {
                actor->flags |= fn_1_9104(game, actor);
            }
            if (272.0f == Hu3DMotionTimeGet(actor->mdls[actor->enemyNo == 0 ? 1 : 0]) && actor->se != -1) {
                HuAudFXStop(actor->se);
                actor->se = -1;
            }
            if (Hu3DMotionEndCheck(actor->mdls[actor->enemyNo == 0 ? 1 : 0]) == 1) {
                actor->sub++;
            }
            break;
        case 2:
            Hu3DModelAttrSet(actor->mdls[actor->enemyNo == 0 ? 1 : 0], 1);
            fn_1_81D8(game, actor);
            break;
        case 10:
            actor->timer = 0;
            actor->sub++;
            if (actor->se != -1) {
                HuAudFXStop(actor->se);
                actor->se = -1;
            }
            break;
        case 11:
            t = fn_1_11750(actor->timer, 8);
            Hu3DModelScaleSet(actor->mdls[0], 1.001 - t, 1.0f, 1.0f);
            Hu3DModelScaleSet(actor->mdls[1], 1.001 - t, 1.0f, 1.0f);
            if (actor->timer == 8) {
                Hu3DModelAttrSet(actor->mdls[actor->enemyNo == 0 ? 1 : 0], 1);
                fn_1_81D8(game, actor);
            }
            break;
    }
}

/* Chaser attack (state 5): throws a ring of 12 sparks and one slow beam actor (state 3). Returns 1 if an actor was free. */
s32 fn_1_9DF0(M786GAME *game, M786ENEMY *enemy)
{
    M786ACTOR *actor;
    M786SPARK *spark;
    Mtx mX;
    Mtx mY;
    Vec w;
    s16 mdl;
    s32 i;
    M786PARTICLEOBJ *obj;
    f32 speed;
    f32 ang;

    actor = fn_1_8094(game, 2);
    if (actor == NULL) {
        return 0;
    }
    PSMTXRotRad(mY, 'Y', 0.017453292f * enemy->rot.y);
    PSMTXRotRad(mX, 'X', 0.017453292f * enemy->rot.x);
    {
        Vec v = { 0.0f, 100.0f, 261.0f };
        Vec *p = &v;

        w = *p;
    }
    PSMTXMultVec(mX, &w, &w);
    PSMTXMultVec(mY, &w, &w);
    PSVECAdd(&enemy->pos, &w, &actor->pos);
    {
        Vec v = { 0.0f, 0.0f, 5.0f };
        Vec *p = &v;

        w = *p;
    }
    PSMTXMultVec(mX, &w, &w);
    PSMTXMultVec(mY, &w, &w);
    actor->vel = w;
    obj = *(M786PARTICLEOBJ **)((u8 *)Hu3DData + enemy->particle * sizeof(HU3DMODEL) + 0x120);
    obj->user = enemy;
    spark = obj->sparks;
    for (i = 0; i < 12;) {
        spark->on = 1;
        spark->age = 0;
        speed = 4.0 + 0.2f * sin(M_PI * (u32)frandmod(180) / 180.0);
        ang = (360.0f * i / 12.0f) + 15.0 * sin(M_PI * (u32)frandmod(180) / 180.0);
        spark->accel.x = 30.0 * cos(M_PI * ang / 180.0);
        spark->accel.y = 30.0 * sin(M_PI * ang / 180.0);
        spark->accel.z = 0.0f;
        spark->vel.x = speed * cos(M_PI * ang / 180.0);
        spark->vel.y = speed * sin(M_PI * ang / 180.0);
        spark->vel.z = 1.0f;
        spark->unk34 = 0.0f;
        spark->size = 80.0f;
        spark->col.a = 0xE0;
        i++;
        spark++;
    }
    Hu3DModelAttrReset(enemy->particle, 1);
    Hu3DModelScaleSet(enemy->particle, 1.0f, 1.0f, 1.0f);
    Hu3DModelRotSet(enemy->particle, enemy->rot.x, enemy->rot.y, enemy->rot.z);
    Hu3DModelPosSet(enemy->particle, actor->pos.x, actor->pos.y, actor->pos.z);
    fn_1_B0FC((M786SLOT *)actor);
    mdl = actor->mdls[0];
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrReset(mdl, M786_ATTR_MOT_PAUSE);
    Hu3DModelAttrSet(mdl, M786_ATTR_MOT_LOOP);
    Hu3DModelPosSetV(mdl, &actor->pos);
    actor->rot = enemy->rot;
    Hu3DModelRotSetV(mdl, &actor->rot);
    actor->state = 3;
    actor->enemyNo = enemy->pad0;
    {
        Vec v = { 0.0f, 0.0f, 5.0f };
        Vec *p = &v;

        actor->acc = *p;
    }
    actor->flags = 0;
    actor->sub = 0;
    actor->timer = 0;
    return 1;
}

/* Actor state 3 (slow homing beam of chaser state 5): turns towards the player, flies on, dies far away or after a hit. */
void fn_1_A33C(M786GAME *game, M786ACTOR *actor)
{
    Vec tgt;
    Vec d;
    Mtx mX;
    Mtx mY;
    f32 len;
    f32 dist;
    s32 i;

    switch (actor->sub) {
        case 0:
            actor->timer++;
            PSVECSubtract(&game->player.mg->actor->pos, &actor->pos, &d);
            tgt.y = fn_1_10DD4(180.0 * (atan2(d.x, d.z) / M_PI));
            if (tgt.y >= -45.0f && tgt.y < 45.0f) {
                tgt.x = fn_1_10DD4(180.0 * (atan2(-d.y, d.z) / M_PI));
            } else if (tgt.y >= 45.0f && tgt.y < 135.0f) {
                tgt.x = fn_1_10DD4(180.0 * (atan2(-d.y, d.x) / M_PI));
            } else if (tgt.y >= -135.0f && tgt.y < -45.0f) {
                tgt.x = fn_1_10DD4(180.0 * (atan2(-d.y, -d.x) / M_PI));
            } else {
                tgt.x = fn_1_10DD4(180.0 * (atan2(-d.y, -d.z) / M_PI));
            }
            PSVECSubtract(&tgt, &actor->rot, &d);
            d.x = fn_1_10DD4(d.x);
            d.y = fn_1_10DD4(d.y);
            d.z = 0.0f;
            len = PSVECMag(&d);
            if (len < 120.0f && len > 1.0f) {
                PSVECNormalize(&d, &d);
                PSVECScale(&d, &d, 1.0f);
                PSVECAdd(&actor->rot, &d, &actor->rot);
            } else if (len <= 1.0f) {
                PSVECAdd(&actor->rot, &d, &actor->rot);
            }
            PSMTXRotRad(mY, 'Y', 0.017453292f * actor->rot.y);
            PSMTXRotRad(mX, 'X', 0.017453292f * actor->rot.x);
            PSMTXMultVec(mX, &actor->acc, &d);
            PSMTXMultVec(mY, &d, &actor->vel);
            if (actor->timer > 0x78) {
                actor->sub++;
            }
        case 1:
            PSVECAdd(&actor->pos, &actor->vel, &actor->pos);
            actor->acc.z += 0.13333334f;
            Hu3DModelPosSetV(actor->mdls[0], &actor->pos);
            Hu3DModelRotSetV(actor->mdls[0], &actor->rot);
            actor->flags |= fn_1_A8F0(game, actor);
            d = actor->pos;
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (dist > 1750.0f || actor->flags != 0) {
                actor->timer = 0;
                actor->sub++;
            }
            break;
        case 2:
            fn_1_B168((M786SLOT *)actor);
            Hu3DModelPosSet(actor->mdls[1], actor->pos.x, actor->pos.y - 100.0f, actor->pos.z);
            Hu3DModelAttrReset(actor->mdls[1], 1);
            Hu3DModelAttrReset(actor->mdls[1], M786_ATTR_MOT_PAUSE);
            Hu3DModelAttrReset(actor->mdls[1], M786_ATTR_MOT_LOOP);
            Hu3DMotionTimeSet(actor->mdls[1], 5.0f);
            Hu3DModelAttrSet(actor->mdls[0], 1);
            actor->timer = 0;
            fn_1_12110(0x7C4, actor->mdls[0], 1);
            actor->sub++;
            break;
        case 3:
            actor->timer++;
            if (actor->timer < 16) {
                fn_1_AE74(game, actor);
            }
            if (Hu3DMotionEndCheck(actor->mdls[1]) == 1) {
                Hu3DModelAttrSet(actor->mdls[1], 1);
                fn_1_81D8(game, actor);
            }
            break;
    }
}

/* Hit tests of the homing beam (actor state 3) against the player, the chasers, other beams, the blocks and the stage box. Returns the hit bits. */
u32 fn_1_A8F0(M786GAME *game, M786ACTOR *actor)
{
    Vec pp;
    Vec diff;
    M786ENEMY *enemy;
    M786ACTOR *other;
    u32 hit = 0;
    f32 dist;
    s32 i;

    if (game->player.fail == 0) {
        pp = game->player.mg->actor->pos;
        PSVECSubtract(&pp, &actor->pos, &diff);
        diff.y = 0.0f;
        dist = PSVECMag(&diff);
        if (dist < 86.0f) {
            if (fabs(pp.y - actor->pos.y) < 98.0) {
                hit = 1;
                fn_1_C830(game, actor);
            }
        }
    }
    for (i = 0; i < 2; i++) {
        enemy = &game->enemies[i];
        if (enemy->state != 0 && enemy->pad0 != actor->enemyNo) {
            PSVECSubtract(&enemy->pos, &actor->pos, &diff);
            dist = PSVECMag(&diff);
            if (dist < 300.0f) {
                hit |= 1 << (i + 1);
                enemy->flag108 = 1;
                enemy->unk10C = 30;
                enemy->unk110 = 0;
                enemy->unk114 = 7.0f;
            }
        }
    }
    for (i = 0; i < 12; i++) {
        other = &game->actors[i];
        if (actor->no != other->no && other->state == 3 && other->sub < 2) {
            PSVECSubtract(&other->pos, &actor->pos, &diff);
            dist = PSVECMag(&diff);
            if (dist < 100.0f) {
                hit |= 1 << (i + 5);
                other->flags |= 1 << (actor->no + 5);
            }
        }
    }
    for (i = 0; i < 4; i++) {
        PSVECSubtract(&game->stage.corner[i], &actor->pos, &diff);
        diff.y = 0.0f;
        dist = PSVECMag(&diff);
        if (dist < 100.0f) {
            hit |= 0x20000;
        }
    }
    if (fn_1_9840((Vec){ 550.0f, 0.0f, 550.0f }, (Vec){ -550.0f, -100.0f, -550.0f }, actor->pos, 50.0f) == 1) {
        hit |= 0x40000;
    }
    return hit;
}

/* Beam hit on the player: only the horizontal distance counts. */
void fn_1_AE74(M786GAME *game, M786ACTOR *actor)
{
    Vec pp;
    Vec d;
    f32 dist;

    pp = game->player.mg->actor->pos;
    PSVECSubtract(&pp, &actor->pos, &d);
    d.y = 0.0f;
    dist = PSVECMag(&d);
    if (dist < 120.0f) {
        fn_1_C830(game, actor);
    }
}

void fn_1_AF24(M786GAME *game)
{
    M786ACTOR *actor;
    s32 i;

    for (i = 0; i < 12; i++) {
        actor = &game->actors[i];
        switch (actor->state) {
            case 0:
                break;
            case 1:
                fn_1_886C(game, actor);
                break;
            case 2:
                fn_1_9A40(game, actor);
                break;
            case 3:
                fn_1_A33C(game, actor);
                break;
        }
    }
}

/* Creates a smoke particle for an effect slot. */
s16 fn_1_AFD4(M786GAME *game)
{
    s16 particle;
    M786PARTICLEOBJ *obj;
    M786SPARK *spark;
    s32 i;

    particle = Hu3DParticleCreate(game->anim[0], 32);
    Hu3DModelAttrSet(particle, 1);
    Hu3DModelLayerSet(particle, 1);
    Hu3DModelCameraSet(particle, 1);
    Hu3DParticleColSet(particle, 0xE0, 0xE0, 0xE0);
    Hu3DParticleScaleSet(particle, 1.0f);
    Hu3DParticleBlendModeSet(particle, 0);
    Hu3DParticleTPLvlSet(particle, 1.0f);
    Hu3DParticleHookSet(particle, (HU3D_PARTICLE_HOOK)fn_1_B1A0);
    obj = *(M786PARTICLEOBJ **)((u8 *)Hu3DData + particle * sizeof(HU3DMODEL) + 0x120);
    obj->on = 0;
    obj->age = 0;
    spark = obj->sparks;
    for (i = 0; i < 32;) {
        spark->size = 0.0f;
        spark->on = -1;
        spark->age = 0;
        i++;
        spark++;
    }
    return particle;
}

void fn_1_B0FC(M786SLOT *slot)
{
    M786PARTICLEOBJ *obj = *(M786PARTICLEOBJ **)((u8 *)Hu3DData + slot->particle * sizeof(HU3DMODEL) + 0x120);

    obj->user = slot;
    obj->on = 1;
    obj->age = 0;
    Hu3DModelAttrReset(slot->particle, 1);
}

void fn_1_B168(M786SLOT *slot)
{
    M786PARTICLEOBJ *obj = *(M786PARTICLEOBJ **)((u8 *)Hu3DData + slot->particle * sizeof(HU3DMODEL) + 0x120);

    obj->on = 0;
}

/* Particle hook of the beam smoke (actor state 3): spawns a puff every third frame behind the beam, fades and grows them. */
void fn_1_B1A0(void *model, M786PARTICLEOBJ *obj)
{
    M786ACTOR *actor = obj->user;
    GXColor col = { 0xE0, 0xE0, 0xE0, 0xE0 };
    M786SPARK *spark;
    Vec dir;
    s32 i;
    f32 t;

    if (obj->on == 1) {
        if (obj->age == 0) {
            spark = obj->sparks;
            for (i = 0; i < 32;) {
                if (spark->on < 0) {
                    dir = actor->vel;
                    PSVECNormalize(&dir, &dir);
                    PSVECScale(&dir, &dir, 40.0f);
                    PSVECSubtract(&actor->pos, &dir, &dir);
                    spark->accel = dir;
                    spark->vel.y = 0.0f;
                    spark->size = 75.0f;
                    spark->on = 0;
                    spark->col = col;
                    break;
                }
                i++;
                spark++;
            }
            obj->age = 2;
        } else {
            obj->age--;
        }
    }
    spark = obj->sparks;
    for (i = 0; i < 32;) {
        if (spark->on >= 0) {
            spark->on++;
            t = spark->on / 30.0f;
            spark->accel.y += spark->vel.y;
            spark->vel.y += 0.1;
            spark->col.r = 224.0f * (1.0f - t);
            spark->col.g = 224.0f * (1.0f - t);
            spark->col.b = 224.0f * (1.0f - t);
            spark->col.a = 224.0f * (1.0f - t);
            spark->size *= 1.05f;
            if (spark->on > 30) {
                spark->size = 0.0f;
                spark->on = -1;
            }
        }
        i++;
        spark++;
    }
    DCStoreRangeNoSync(obj->sparks, obj->count * sizeof(M786SPARK));
}

/* Resets the enemy counters and sends the enemies on their way. */
void fn_1_B4C8(M786GAME *game)
{
    M786TALLY *tally = &game->tally;

    tally->mode = 0;
    tally->step = 0;
    tally->frame = 0;
    tally->timer = frandmod(90) + 90;
    tally->unk18 = 0;
    tally->run2 = 0;
    tally->run3 = 0;
    tally->intro = 0;
    fn_1_4204(game);
}

/* Chaser director: picks and runs orders for the chasers. */
void fn_1_B5B0(M786GAME *game)
{
    M786TALLY *tally = &game->tally;

    tally->frame++;
    fn_1_B7C4(game, tally);
    fn_1_B9A0(game, tally);
    fn_1_B7C4(game, tally);
    switch (tally->mode) {
        case 0:
            if (tally->intro == 1) {
                s32 i;
                M786ENEMY *enemy;

                for (i = 0; i < 2; i++) {
                    enemy = &game->enemies[i];
                    if (enemy->state != 0 && enemy->state != 1 && enemy->state != 8) {
                        enemy->state = 1;
                        enemy->speed = 50.0f;
                        if (enemy->f100 > 0.0f) {
                            enemy->sub = 0;
                        } else {
                            enemy->f100 = 0.0f;
                            enemy->sub = 1;
                        }
                    }
                }
                tally->mode = 1;
            } else if (tally->frame > tally->timer) {
                tally->mode = fn_1_B85C(game, tally);
                tally->step = 0;
            } else if (tally->left == 0) {
                s32 i;
                M786ENEMY *enemy;

                for (i = 0; i < 2; i++) {
                    enemy = &game->enemies[i];
                    if (enemy->state == 1) {
                        enemy->state = 2;
                        enemy->sub = 0;
                        enemy->f100 = 0.0f;
                        enemy->speed = 50.0f;
                    }
                }
            }
            break;
        case 1:
            if (tally->left == 0) {
                tally->mode = 0;
            }
            break;
        case 2:
        case 3:
        case 5:
        case 6:
        case 7:
            fn_1_BD00(game, tally);
            break;
        case 4:
            fn_1_C230(game, tally);
            break;
    }
}

/* Counts how many enemies still have to finish (left) and how many are down. */
void fn_1_B7C4(M786GAME *game, M786TALLY *tally)
{
    s32 i;

    tally->left = 2;
    tally->down = 0;
    for (i = 0; i < 2; i++) {
        M786ENEMY *enemy = &game->enemies[i];

        if (enemy->state == 0) {
            tally->down++;
            tally->left--;
        } else if (enemy->state == 1 && enemy->sub == 1) {
            tally->left--;
        }
    }
}

u32 lbl_1_data_1BC[9] = { 0xB00000, 0xB00001, 0xB00002, 0xB00028, 0xAA0035, 0xB00013, 0xB00006, 0xAA0058, 0xAA00BA };

/* Picks the next chaser order (mode). Alternates modes 2 and 3 so neither repeats more than twice in a row. */
s32 fn_1_B85C(M786GAME *game, M786TALLY *tally)
{
    s32 mode;
    s32 r;

    if (tally->down == 0) {
        r = frandmod(10);
        if (r < 3) {
            mode = 4;
        } else if (r < 5) {
            mode = 3;
        } else if (r < 7) {
            mode = 2;
        } else {
            mode = (u32)frandmod(10) < 5 ? 6 : 7;
        }
    } else if ((u32)frandmod(10) < 5) {
        if (tally->run2 < 2) {
            mode = 2;
            tally->run2++;
            tally->run3 = 0;
        } else {
            mode = 3;
            tally->run3++;
            tally->run2 = 0;
        }
    } else {
        if (tally->run3 < 2) {
            mode = 3;
            tally->run3++;
            tally->run2 = 0;
        } else {
            mode = 2;
            tally->run2++;
            tally->run3 = 0;
        }
    }
    return mode;
}

/* Chaser director: when the tower is half done and one chaser is hidden, the second chaser enters. */
void fn_1_B9A0(M786GAME *game, M786TALLY *tally)
{
    M786ENEMY *enemy;
    M786ENEMY *enemy2;
    s32 target;

    if (tally->intro == 0 && game->stage.progress >= 50 && tally->down == 1) {
        tally->intro = 1;
        tally->introNo = 1;
        tally->introStep = 0;
    }
    if (tally->intro == 0) {
        return;
    }
    switch (tally->introStep) {
        case 0:
            if (tally->left != 0) {
                break;
            }
            Hu3DMotionShiftSet(game->enemies[0].mdl, game->enemies[0].motions[1], 0.0f, 8.0f, 0);
            game->enemies[0].unk104 = 30;
            fn_1_12110(0x34F, game->enemies[0].mdl4, 1);
            enemy = &game->enemies[tally->introNo];
            if (enemy->state == 0) {
                enemy->state = 8;
                enemy->sub = 0;
                enemy->unkE4 = 0;
                enemy->p44 = enemy->pos2;
                enemy->p38 = enemy->p44;
                enemy->pos = enemy->p38;
                enemy->pos.y = enemy->pos2.y + 25.0 * sin(M_PI * (360.0f * fn_1_11750(enemy->bob, 240)) / 180.0);
                if (enemy->bob < 240) {
                    enemy->bob++;
                } else {
                    enemy->bob = 0;
                }
                enemy->p44.y = enemy->pos.y;
                switch (enemy->pad0) {
                    case 1:
                        enemy->p38.x = enemy->p44.x = -game->enemies[0].pos.x;
                        enemy->dir = game->enemies[0].dir * -1;
                        break;
                    case 2:
                        enemy->p38.z = enemy->p44.z = game->enemies[0].pos.x;
                        enemy->dir = game->enemies[0].dir;
                        break;
                    case 3:
                        enemy->p38.z = enemy->p44.z = -game->enemies[0].pos.x;
                        enemy->dir = game->enemies[0].dir * -1;
                        break;
                }
                enemy->p38.y = -3000.0f;
            }
            tally->introStep++;
            break;
        case 1:
            if (game->enemies[tally->introNo].state == 1) {
                target = game->enemies[0].aiTarget;
                enemy2 = &game->enemies[tally->introNo];
                if (enemy2->state == 1 && enemy2->aiTarget != target) {
                    enemy2->aiNext = target;
                    enemy2->state = 7;
                    if (enemy2->aiTarget == -1) {
                        enemy2->sub = 10;
                    } else {
                        enemy2->sub = 0;
                    }
                }
                tally->introStep++;
            }
            break;
        case 2:
            if (game->enemies[tally->introNo].state == 1) {
                tally->intro = 0;
                if (lbl_1_bss_1C == -1) {
                    lbl_1_bss_1C = HuAudBGMPlay(0x47);
                }
            }
            break;
    }
}

/* Chaser director, orders 2, 3, 5, 6, 7: sends both chasers in a dive (state 3 and/or 5), waits, then schedules the next pick. */
void fn_1_BD00(M786GAME *game, M786TALLY *tally)
{
    s32 i;
    s32 j;
    M786ENEMY *enemy;
    M786ENEMY *enemy2;
    s32 t2;
    s32 t3;
    s32 t5;
    s32 t6;
    s32 t7;

    switch (tally->step) {
        case 0:
            if (tally->left == 0) {
                tally->step++;
            } else {
                for (i = 0; i < 2; i++) {
                    enemy = &game->enemies[i];
                    if (enemy->state != 0 && enemy->state != 1 && enemy->state != 8) {
                        enemy->state = 1;
                        enemy->speed = 50.0f;
                        if (enemy->f100 > 0.0f) {
                            enemy->sub = 0;
                        } else {
                            enemy->f100 = 0.0f;
                            enemy->sub = 1;
                        }
                    }
                }
            }
            break;
        case 1:
            if (game->enemies[0].aiTarget != 0) {
                for (j = 0; j < 2; j++) {
                    enemy2 = &game->enemies[j];
                    if (enemy2->state == 1 && enemy2->aiTarget != 0) {
                        enemy2->aiNext = 0;
                        enemy2->state = 7;
                        if (enemy2->aiTarget == -1) {
                            enemy2->sub = 10;
                        } else {
                            enemy2->sub = 0;
                        }
                    }
                }
                tally->step++;
            } else {
                tally->step = 3;
            }
            break;
        case 2:
            if (tally->left == 0) {
                tally->step++;
            }
            break;
        case 3:
            if (tally->mode == 2) {
                if (game->enemies[0].state == 1) {
                    game->enemies[0].state = 3;
                    game->enemies[0].sub = 0;
                    game->enemies[0].arg0 = 60;
                    game->enemies[0].arg1 = 3;
                    game->enemies[0].speed = 15.0f;
                }
                t2 = frandmod(4) * 34 + 60;
                if (game->enemies[1].state == 1) {
                    game->enemies[1].state = 3;
                    game->enemies[1].sub = 0;
                    game->enemies[1].arg0 = t2;
                    game->enemies[1].arg1 = 3;
                    game->enemies[1].speed = 15.0f;
                }
                tally->step += 2;
            } else if (tally->mode == 3) {
                if (game->enemies[0].state == 1) {
                    game->enemies[0].state = 5;
                    game->enemies[0].sub = 0;
                    game->enemies[0].arg2 = 60;
                    game->enemies[0].arg3 = 3;
                    game->enemies[0].speed = 15.0f;
                }
                t3 = frandmod(4) * 34 + 60;
                if (game->enemies[1].state == 1) {
                    game->enemies[1].state = 5;
                    game->enemies[1].sub = 0;
                    game->enemies[1].arg2 = t3;
                    game->enemies[1].arg3 = 3;
                    game->enemies[1].speed = 15.0f;
                }
                tally->step += 2;
            } else {
                switch (tally->mode) {
                    case 5:
                        if (game->enemies[0].state == 1) {
                            game->enemies[0].state = 3;
                            game->enemies[0].sub = 0;
                            game->enemies[0].arg0 = 60;
                            game->enemies[0].arg1 = 3;
                            game->enemies[0].speed = 15.0f;
                        }
                        t5 = frandmod(3) * 34 + 60;
                        if (game->enemies[1].state == 1) {
                            game->enemies[1].state = 3;
                            game->enemies[1].sub = 0;
                            game->enemies[1].arg0 = t5;
                            game->enemies[1].arg1 = 3;
                            game->enemies[1].speed = 15.0f;
                        }
                        break;
                    case 6:
                        if (game->enemies[0].state == 1) {
                            game->enemies[0].state = 3;
                            game->enemies[0].sub = 0;
                            game->enemies[0].arg0 = 60;
                            game->enemies[0].arg1 = 3;
                            game->enemies[0].speed = 15.0f;
                        }
                        t6 = frandmod(3) * 34 + 60;
                        if (game->enemies[1].state == 1) {
                            game->enemies[1].state = 5;
                            game->enemies[1].sub = 0;
                            game->enemies[1].arg2 = t6;
                            game->enemies[1].arg3 = 3;
                            game->enemies[1].speed = 15.0f;
                        }
                        break;
                    case 7:
                        if (game->enemies[0].state == 1) {
                            game->enemies[0].state = 5;
                            game->enemies[0].sub = 0;
                            game->enemies[0].arg2 = 60;
                            game->enemies[0].arg3 = 3;
                            game->enemies[0].speed = 15.0f;
                        }
                        t7 = frandmod(3) * 34 + 60;
                        if (game->enemies[1].state == 1) {
                            game->enemies[1].state = 3;
                            game->enemies[1].sub = 0;
                            game->enemies[1].arg0 = t7;
                            game->enemies[1].arg1 = 3;
                            game->enemies[1].speed = 15.0f;
                        }
                        break;
                }
                tally->step += 2;
            }
            break;
        case 5:
            if (tally->left == 0) {
                tally->frame = 0;
                if (tally->unk18 == 0) {
                    tally->timer = frandmod(90) + 90;
                } else {
                    tally->timer = frandmod(60) + 120;
                }
                tally->unk18 ^= 1;
                tally->mode = 0;
            }
            break;
    }
}

/* Chaser director, order 4: both chasers run to the side of the player (state 6, 52E8), then walk the edge (state 4). */
void fn_1_C230(M786GAME *game, M786TALLY *tally)
{
    M786PLAYER *player = &game->player;
    s32 i;
    s32 j;
    s32 k;
    M786ENEMY *enemy;
    M786ENEMY *enemy2;
    M786ENEMY *enemy3;
    Vec v;

    switch (tally->step) {
        case 0:
            if (tally->left == 0) {
                tally->step++;
            } else {
                for (i = 0; i < 2; i++) {
                    enemy = &game->enemies[i];
                    if (enemy->state != 0 && enemy->state != 1 && enemy->state != 8) {
                        enemy->state = 1;
                        enemy->speed = 50.0f;
                        if (enemy->f100 > 0.0f) {
                            enemy->sub = 0;
                        } else {
                            enemy->f100 = 0.0f;
                            enemy->sub = 1;
                        }
                    }
                }
            }
            break;
        case 1:
            if (game->enemies[0].aiTarget != 1) {
                for (j = 0; j < 2; j++) {
                    enemy2 = &game->enemies[j];
                    if (enemy2->state == 1 && enemy2->aiTarget != 1) {
                        enemy2->aiNext = 1;
                        enemy2->state = 7;
                        if (enemy2->aiTarget == -1) {
                            enemy2->sub = 10;
                        } else {
                            enemy2->sub = 0;
                        }
                    }
                }
                tally->step++;
            } else {
                tally->step = 3;
            }
            break;
        case 2:
            if (tally->left == 0) {
                tally->step++;
            }
            break;
        case 3:
            if (fabs(player->mg->actor->pos.x) < 140.0) {
                v.z = v.y = 0.0f;
                v.x = player->mg->actor->pos.x > 0.0f ? 140.0f : -140.0f;
            } else {
                v = player->mg->actor->pos;
            }
            fn_1_52E8(game, &v);
            tally->step++;
            break;
        case 4:
            if (tally->left == 0) {
                for (k = 0; k < 2; k++) {
                    enemy3 = &game->enemies[k];
                    if (enemy3->state == 1) {
                        enemy3->state = 4;
                        enemy3->sub = 0;
                        enemy3->speed = 8.0f;
                    }
                }
                tally->step++;
            }
            break;
        case 5:
            if (tally->left == 0) {
                tally->frame = 0;
                tally->timer = frandmod(90) + 90;
                tally->mode = 0;
            }
            break;
    }
}

/* Creates the player character. */
void fn_1_C594(M786GAME *game)
{
    Vec pos = { 0.0f, 0.0f, 400.0f };
    f32 rotY = -180.0f;
    MGACTOR_PARAM param;
    M786PLAYER *player;
    s32 i;
    s32 j;

    param.height = 120.0f;
    param.radius = 60.0f;
    param.param = 0;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = 0;
    param.correctHookParam = 0;
    param.correctHook = 0;
    i = 0;
    player = &game->player;
    player->no = i;
    player->charNo = GwPlayerConf[i].charNo;
    player->padNo = GwPlayerConf[i].padNo;
    player->clear = 0;
    *(s32 *)((u8 *)player + 0x20) = 0;
    *(s32 *)((u8 *)player + 0x24) = 0;
    player->unk14 = (s32)&game->com;
    ((M786COM *)player->unk14)->iscom = GwPlayerConf[i].iscom;
    ((M786COM *)player->unk14)->player = player;
    if (player->charNo == 6) {
        param.height *= 1.2;
        param.radius *= 1.5;
    }
    player->mg = MgPlayerCreate(i, &param, 2, 1, 3, 0);
    player->mdl = player->mg->actor->mdlId;
    if (player->charNo == 6) {
        Hu3DModelScaleSet(player->mdl, 0.9f, 0.9f, 0.9f);
    }
    for (j = 0; j < 9; j++) {
        game->playerMot[j] = CharMotionCreate(player->charNo, lbl_1_data_1BC[j]);
    }
    player->motions = game->playerMot;
    CharMotionDataClose(player->charNo);
    MgActorPosSet(player->mg->actor, &pos);
    MgActorRotYSet(player->mg->actor, rotY);
    MgPlayerAttrSet(player->mg, 1);
    Hu3DModelShadowSet(player->mdl);
    if (((M786COM *)player->unk14)->iscom != 0) {
        fn_1_17C2C(game, (M786COM *)player->unk14);
    }
}

/* The player was hit by an actor: the round is lost (player.fail). */
void fn_1_C830(M786GAME *game, M786ACTOR *actor)
{
    M786PLAYER *player = &game->player;
    s32 kind;
    s32 mot;

    if (*(s32 *)((u8 *)game + 0x1204) == 0 && player->clear != 1 && player->hitState == 0) {
        player->hitMask |= 1 << actor->no;
        if (actor->state == 1) {
            kind = 1;
        } else {
            kind = 0;
        }
        player->hitKind = kind;
        player->hitState = 2;
        player->hitTimer = 0;
        player->fail = 1;
        MgPlayerColDisable(player->mg->actor);
        if (player->hitKind != 0) {
            mot = 5;
        } else {
            mot = 4;
        }
        CharMotionShiftSet(player->charNo, player->motions[mot], 0.0f, 8.0f, M786_ATTR_MOT_LOOP);
        Hu3DModelPosGet(player->mdl, &player->hitPos);
        player->hitVel = player->hitPos;
        player->hitVel.x = 0.0f;
        player->hitVel.z = 2000.0f;
        omVibrate(player->no, 20, 20, 0);
    }
}

/* The tower is full: the player cheers. */
void fn_1_C988(M786GAME *game)
{
    M786PLAYER *player = &game->player;

    if (player->hitState == 0) {
        MgPlayerColDisable(player->mg->actor);
        CharMotionShiftSet(player->charNo, player->motions[0], 0.0f, 8.0f, M786_ATTR_MOT_LOOP);
        player->clear = 1;
    }
}

/* Per frame player update: COM brain, block hit from below, and the fall after a hit by an actor. */
void fn_1_CA08(M786GAME *game)
{
    M786PLAYER *player = &game->player;
    Vec v;
    Vec rot;
    f32 y;

    if (((M786COM *)player->unk14)->iscom != 0 && MgSeqModeGet() == 5) {
        fn_1_17D18(game, (M786COM *)player->unk14);
    }
    switch (player->hitState) {
        case 0:
            if ((player->mg->actor->colGroundAttr & 0x400) && player->mg->actor->colMesh != 0) {
                y = 50.0f + player->mg->actor->pos.y;
                if (player->mg->actor->velY > 1400.0f && y <= 275.0f) {
                    player->mg->actor->velY = 0.0f;
                    player->mg->timer = 0.0f;
                    player->mg->subMode = 2;
                    fn_1_2EAC(game, (u16)(player->mg->actor->colMesh - 1));
                }
            }
            break;
        case 2:
            v = fn_1_119B8(fn_1_11750(player->hitTimer, 45), &player->hitPos, &player->hitVel);
            v.y = player->hitPos.y + 1200.0f * fn_1_11858(player->hitTimer, 45);
            Hu3DModelPosSetV(player->mdl, &v);
            if (player->hitKind == 0) {
                Hu3DModelRotGet(player->mdl, &rot);
                rot.y += 15.0f;
                Hu3DModelRotSetV(player->mdl, &rot);
            }
            if (player->hitTimer < 45) {
                player->hitTimer++;
            } else {
                CharMotionSet(player->charNo, player->motions[0]);
                CharModelAttrSet(player->charNo, 1);
                player->hitState = 3;
            }
            break;
        case 3:
            break;
    }
}

/* Builds the intro/ending props of the seq (three models and the player scale), or rewinds the idle motion. */
void fn_1_CD1C(M786GAME *game)
{
    M786SEQ *seq = &game->seq;
    s16 mdl;

    seq->pad0 = 0;
    seq->step = 0;
    seq->flag438 = 0;
    if (game->firstRound == 1) {
        Hu3DCameraPerspectiveSet(1, 60.0f, 10.0f, 30000.0f, 1.2f);
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA40033, HU_MEMNUM_OVL, HEAP_DATA));
        seq->mdl78 = mdl;
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, M786_ATTR_MOT_PAUSE);
        Hu3DModelAttrSet(mdl, M786_ATTR_MOT_LOOP);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA40034, HU_MEMNUM_OVL, HEAP_DATA));
        seq->mdl7A = mdl;
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, M786_ATTR_MOT_PAUSE);
        Hu3DModelAttrReset(mdl, M786_ATTR_MOT_LOOP);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA40036, HU_MEMNUM_OVL, HEAP_DATA));
        seq->mdl7C = mdl;
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, M786_ATTR_MOT_PAUSE);
        Hu3DModelAttrSet(mdl, M786_ATTR_MOT_LOOP);
        Hu3DModelCameraSet(mdl, 1);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        {
            Vec w;
            Vec v = { 0.0f, -58.0f, 200.0f };
            Vec *p = &v;

            w = *p;
            mdl = game->player.mdl;
            Hu3DModelPosSetV(mdl, &w);
        }
        Hu3DModelScaleSet(mdl, 0.066f, 0.066f, 0.066f);
        Hu3DModelRotSet(mdl, 0.0f, -180.0f, 0.0f);
        Hu3DModelAttrSet(mdl, 1);
    } else {
        Hu3DMotionTimeSet(game->models[2], 19.0f);
    }
}

/* Mode 1 (fade in), first round: intro demo. Steps: 1 wait, 2 camera flies in, 10 to 13 wipe and camera, 20 and 21 character walks in,
 * 30 and 31 wipe, 40 to 43 builds the stage, 50 to 53 character walks to the tower; from step 42 the blocks, tower and chasers run. */
void fn_1_D13C(M786GAME *game, s16 frame)
{
    M786SEQ *seq = &game->seq;
    Vec pp;
    f32 t;

    if (frame == 0) {
        seq->eyeA = (Vec){ 0.0f, -40.0f, 185.0f };
        seq->tgtA = (Vec){ 0.0f, 30.0f, 10.0f };
        Hu3DModelPosSet(seq->mdl7C, seq->eyeA.x, seq->eyeA.y, seq->eyeA.z - 20.0f);
        MgSeqModeChangeOff();
        HuAudJinglePlay(0x6C);
        if (lbl_1_bss_18 == -1) {
            lbl_1_bss_18 = HuAudFXPlay(0x7B6);
        }
    }
    if (frame == 0) {
        seq->step = 2;
        seq->timer = 0;
    }
    switch (seq->step) {
        case 1:
            seq->timer++;
            if (seq->timer > 60) {
                seq->timer = 0;
                seq->step++;
            }
            break;
        case 2:
            t = fn_1_117A8(seq->timer, 420);
            seq->eyeA = (Vec){ 0.0f, -40.0f, 185.0f };
            seq->tgtA = (Vec){ 0.0f, 30.0f, 10.0f };
            seq->eyeB = (Vec){ 0.0f, -115.0f, 1100.0f };
            seq->tgtB = (Vec){ 0.0f, 230.0f, 10.0f };
            seq->eye = fn_1_119B8(t, &seq->eyeA, &seq->eyeB);
            seq->tgt = fn_1_119B8(t, &seq->tgtA, &seq->tgtB);
            fn_1_E48(game, &seq->eye, &seq->tgt);
            Hu3DModelPosSet(seq->mdl7C, seq->eye.x, seq->eye.y, seq->eye.z - 20.0f);
            seq->timer++;
            if (seq->timer == 360) {
                WipeCreate(2, 0, 60);
            }
            if (seq->timer > 420) {
                seq->step = 10;
            }
            break;
        case 10:
            seq->step++;
            break;
        case 11:
            if (WipeCheckEnd() == 0) {
                seq->step++;
            }
            break;
        case 12:
            seq->eyeA = (Vec){ 0.0f, 40.0f, 170.0f };
            seq->tgtA = (Vec){ 0.0f, -70.0f, -40.0f };
            fn_1_E48(game, &seq->eyeA, &seq->tgtA);
            Hu3DModelAttrSet(seq->mdl7C, 1);
            Hu3DModelAttrReset(game->player.mdl, 1);
            WipeCreate(1, 0, 60);
            seq->step++;
            break;
        case 13:
            seq->step = 20;
            break;
        case 20:
            CharMotionSet(game->player.charNo, game->player.motions[2]);
            seq->vec60 = (Vec){ 0.0f, -58.0f, 250.0f };
            seq->vec6C = (Vec){ 0.0f, -58.0f, -60.0f };
            seq->timer = 0;
            seq->step++;
            break;
        case 21:
            if (seq->timer == 100) {
                Hu3DModelAttrReset(seq->mdl7A, M786_ATTR_MOT_PAUSE);
                Hu3DMotionSpeedSet(seq->mdl7A, 0.2f);
                HuAudFXPlay(0x7B8);
            }
            t = fn_1_11750(seq->timer, 250);
            pp = fn_1_119B8(t, &seq->vec60, &seq->vec6C);
            Hu3DModelPosSetV(game->player.mdl, &pp);
            Hu3DModelRotSet(game->player.mdl, 0.0f, -180.0f, 0.0f);
            if (seq->timer == 220) {
                WipeCreate(2, 0, 60);
                if (lbl_1_bss_18 != -1) {
                    HuAudFXStop(lbl_1_bss_18);
                    lbl_1_bss_18 = -1;
                }
            }
            seq->timer++;
            if (seq->timer > 250) {
                seq->step = 30;
            }
            break;
        case 30:
            seq->step++;
            break;
        case 31:
            if (WipeCheckEnd() == 0) {
                seq->step = 40;
            }
            break;
        case 40:
            Hu3DModelKill(seq->mdl78);
            Hu3DModelKill(seq->mdl7A);
            seq->step++;
            break;
        case 41:
            fn_1_12C4(game);
            fn_1_1530(game);
            fn_1_36A8(game);
            fn_1_7E3C(game);
            fn_1_2880(game);
            seq->eyeA = (Vec){ 0.0f, 1800.0f, 2120.0f };
            seq->tgtA = (Vec){ 0.0f, 0.0f, 0.0f };
            fn_1_E48(game, &seq->eyeA, &seq->tgtA);
            Hu3DCameraPerspectiveSet(1, 40.0f, 10.0f, 30000.0f, 1.2f);
            seq->vec60 = (Vec){ 0.0f, 0.0f, 1400.0f };
            if (game->player.charNo == 6) {
                Hu3DModelScaleSet(game->player.mdl, 0.9f, 0.9f, 0.9f);
            } else {
                Hu3DModelScaleSet(game->player.mdl, 1.0f, 1.0f, 1.0f);
            }
            Hu3DModelPosSetV(game->player.mdl, &seq->vec60);
            Hu3DModelAttrReset(game->models[41], 1);
            seq->step++;
            break;
        case 42:
            WipeCreate(1, 0, 60);
            if (lbl_1_bss_18 == -1) {
                lbl_1_bss_18 = HuAudFXPlay(0x7BB);
            }
            seq->step++;
            break;
        case 43:
            seq->step = 50;
            break;
        case 50:
            seq->vec6C = (Vec){ 0.0f, 1.0f, 400.0f };
            seq->timer = 0;
            seq->step++;
            break;
        case 51:
            t = fn_1_11750(seq->timer, 90);
            pp = fn_1_119B8(t, &seq->vec60, &seq->vec6C);
            Hu3DModelPosSetV(game->player.mdl, &pp);
            seq->timer++;
            if (seq->timer > 90) {
                seq->step++;
            }
            break;
        case 52:
            CharMotionShiftSet(game->player.charNo, game->player.motions[3], 0.0f, 8.0f, 0);
            Hu3DModelAttrReset(game->models[41], M786_ATTR_MOT_PAUSE);
            HuAudFXPlay(0x7B9);
            seq->timer = 0;
            seq->step++;
            break;
        case 53:
            seq->timer++;
            if (seq->timer == 60) {
                Hu3DModelAttrSet(game->models[41], 1);
                MgSeqModeChangeOn();
                MgSeqModeNext();
            }
            break;
    }
    if (seq->step >= 42) {
        fn_1_317C(game);
        fn_1_257C(game);
        fn_1_6690(game);
    }
    fn_1_E2E4(seq);
}

/* Plays a sound at two points of a counter. */
void fn_1_E2E4(M786SEQ *seq)
{
    seq->flag438++;
    switch (seq->flag438) {
        case 0x78:
        case 0x102:
            HuAudFXPlay(0x7B7);
            break;
    }
}

/* Mode 1 (fade in), not the first round: music and character motion, then the blocks, tower and chasers run. */
void fn_1_E33C(M786GAME *game, s16 frame)
{
    Vec v = { 0.0f, 0.0f, 400.0f }; // unused in the original too (frame size)

    if (frame == 0 && game->stage.progress < 5 && lbl_1_bss_18 == -1) {
        lbl_1_bss_18 = HuAudFXPlay(0x7BB);
    }
    if (frame == 30) {
        CharMotionShiftSet(game->player.charNo, game->player.motions[3], 0.0f, 8.0f, 0);
    }
    if (frame == 90) {
        MgSeqModeChangeOn();
        MgSeqModeNext();
    }
    fn_1_317C(game);
    fn_1_257C(game);
    fn_1_6690(game);
}

void fn_1_E750(M786GAME *game)
{
    M786SEQ *seq = &game->seq;
    s32 i;

    seq->step = 0;
    seq->timer = 0;
    for (i = 1; i < 7; i++) {
        M786ELEM *elem = &seq->elem[i];

        elem->state = 0;
        elem->unk70 = 0;
        elem->unk50 = 0;
        elem->se = -1;
    }
}

s32 lbl_1_data_2B8[28] = { 1, 60, 60, 10, 9, 8, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7, 7 };
char lbl_1_data_328[] = "a-itemhook-body";

/* Win script (mode 5 after a win): the player walks to the middle, an item flies in, the boss arrives and is chased off. */
void fn_1_E7C8(M786GAME *game, s16 frame)
{
    M786SEQ *seq = &game->seq;
    M786PLAYER *player = &game->player;
    M786ELEM *elem;
    f32 t;
    f32 ang;
    s32 no;

    switch (seq->step) {
        case 0:
            seq->timer++;
            if (seq->timer == 60) {
                seq->step++;
            }
            break;
        case 1:
            fn_1_B7C4(game, &game->tally);
            if (game->tally.left == 0 && player->mg->mode == 0) {
                Vec v = { 0.0f, 0.0f, 0.0f };
                Vec *p = &v;

                seq->vec60 = *p;
                fn_1_52E8(game, &seq->vec60);
                seq->step++;
            }
            break;
        case 2:
            if (MgActorVecChase(player->mg, &seq->vec60, 10.0f, 5.0f) == 1) {
                MgPlayerColDisable(player->mg->actor);
                Hu3DModelRotGet(player->mdl, &player->rot);
                player->rot.y = fn_1_10DD4(player->rot.y);
                CharMotionShiftSet(player->charNo, player->motions[0], 0.0f, 8.0f, M786_ATTR_MOT_LOOP);
                seq->timer = 8;
                seq->step++;
            }
            break;
        case 3:
            fn_1_B7C4(game, &game->tally);
            if (seq->timer > 0) {
                seq->timer--;
                if (player->rot.y >= 0.0f) {
                    ang = 180.0f - (180.0f - player->rot.y) * fn_1_11858(seq->timer, 8);
                } else {
                    ang = -180.0f - (-180.0f - player->rot.y) * fn_1_11858(seq->timer, 8);
                }
                Hu3DModelRotSet(player->mdl, 0.0f, ang, 0.0f);
            } else if (game->tally.left == 0 && frame > 150) {
                seq->step++;
            }
            break;
        case 4:
            CharMotionShiftSet(player->charNo, player->motions[8], 0.0f, 8.0f, 0);
            seq->step++;
            seq->timer = 20;
            break;
        case 5:
            seq->timer--;
            if (seq->timer == 0) {
                elem = &seq->elem[0];
                {
                    Vec v = { 0.0f, 0.0f, 0.0f };
                    Vec *p = &v;

                    elem->rot = *p;
                }
                elem->scale = 0.01f;
                Hu3DModelObjPosGet(player->mdl, lbl_1_data_328, &elem->from);
                elem->from.y += 50.0f;
                elem->from.z -= 20.0f;
                elem->to = elem->from;
                elem->to.y += 300.0f;
                Hu3DModelScaleSet(elem->mdl, elem->scale, elem->scale, elem->scale);
                Hu3DModelAttrReset(elem->mdl, 1);
                Hu3DModelAttrReset(elem->mdl, M786_ATTR_MOT_PAUSE);
                Hu3DModelAttrSet(elem->mdl, M786_ATTR_MOT_LOOP);
                elem->pos = elem->from;
                fn_1_10944(game, elem);
                elem->se = fn_1_12110(0x21, elem->mdl, 1);
                fn_1_12110(0x22, elem->mdl, 1);
                elem->timer = 0;
                seq->step++;
            }
            break;
        case 6:
            elem = &seq->elem[0];
            elem->timer++;
            elem = &seq->elem[0];
            t = fn_1_11858(elem->timer, 30);
            {
                Vec pos;

                pos = fn_1_119B8(t, &elem->from, &elem->to);

                elem->pos = pos;
            }
            if (elem->timer <= 15) {
                elem->scale = fn_1_11750(elem->timer, 15);
            }
            elem->rot.y = 720.0f * fn_1_11750(elem->timer, 30);
            Hu3DModelPosSetV(elem->mdl, &elem->pos);
            Hu3DModelRotSetV(elem->mdl, &elem->rot);
            Hu3DModelScaleSet(elem->mdl, elem->scale, elem->scale, elem->scale);
            if (elem->timer == 30) {
                seq->timer = 0;
                seq->count = 0;
                elem->timer = 0;
                seq->step++;
            }
            break;
        case 7:
            elem = &seq->elem[0];
            fn_1_FEF0((u8 *)elem);
            seq->timer++;
            if (seq->timer != 90) {
                break;
            }
            {
                seq->count = 0;
                seq->timer = 0;
                seq->step++;
                {
                    Vec v = { 0.0f, 1800.0f, 2120.0f };
                    Vec *p = &v;

                    seq->eyeA = *p;
                }
                {
                    Vec v = { 0.0f, 0.0f, 0.0f };
                    Vec *p = &v;

                    seq->tgtA = *p;
                }
                {
                    Vec v = { 0.0f, 1250.0f, 2220.0f };
                    Vec *p = &v;

                    seq->eyeB = *p;
                }
                {
                    Vec v = { 0.0f, 250.0f, 0.0f };
                    Vec *p = &v;

                    seq->tgtB = *p;
                }
            }
        case 8:
            elem = &seq->elem[0];
            fn_1_FEF0((u8 *)elem);
            elem->rotSpeed = 45.0f * fn_1_11750(seq->count, 90);
            elem->rot.y += elem->rotSpeed;
            Hu3DModelRotSetV(elem->mdl, &elem->rot);
            seq->count++;
            if (seq->count > 90) {
                seq->count = 0;
                seq->step++;
            }
            break;
        case 9:
            elem = &seq->elem[0];
            fn_1_FEF0((u8 *)elem);
            elem->rot.y += elem->rotSpeed;
            Hu3DModelRotSetV(elem->mdl, &elem->rot);
            seq->timer++;
            if (seq->timer > 30) {
                seq->timer = 0;
                seq->step++;
                CharMotionShiftSet(player->charNo, player->motions[0], 0.0f, 60.0f, M786_ATTR_MOT_LOOP);
                HuAudFXStop(elem->se);
                fn_1_12110(0x1f, elem->mdl, 1);
            }
            break;
        case 10:
            if (seq->timer < 30) {
                Vec eye;
                Vec tgt;

                seq->timer++;
                t = fn_1_118F8(seq->timer, 30);
                eye = fn_1_119B8(t, &seq->eyeA, &seq->eyeB);
                seq->eye = eye;
                tgt = fn_1_119B8(t, &seq->tgtA, &seq->tgtB);
                seq->tgt = tgt;
                fn_1_E48(game, &seq->eye, &seq->tgt);
            }
            elem = &seq->elem[0];
            fn_1_FEF0((u8 *)elem);
            elem->rot.y += elem->rotSpeed;
            elem->pos.y += 2000.0f * fn_1_11750(seq->count, 30);
            Hu3DModelPosSetV(elem->mdl, &elem->pos);
            Hu3DModelRotSetV(elem->mdl, &elem->rot);
            seq->count++;
            if (seq->count > 30) {
                Hu3DModelAttrSet(elem->mdl, 1);
                fn_1_10A70(elem);
                seq->timer = 0;
                seq->step++;
            }
            break;
        case 11:
            seq->timer++;
            if (seq->timer > 60) {
                seq->timer = 0;
                seq->count = 0;
                seq->count2 = 0;
                seq->step++;
            }
            break;
        case 12:
            if (fn_1_1038C(game) == 1) {
                seq->count2++;
                if (seq->count2 < 4) {
                    game->enemies[0].flag108 = 1;
                    game->enemies[0].unk10C = 30;
                    game->enemies[0].unk110 = 0;
                    game->enemies[0].unk114 = 20.0f;
                } else if (seq->count2 == 4) {
                    game->enemies[0].flag108 = 1;
                    game->enemies[0].unk10C = 600;
                    game->enemies[0].unk110 = 0;
                    game->enemies[0].unk114 = 20.0f;
                }
                if (seq->count2 == 1) {
                    Hu3DMotionShiftSet(game->enemies[0].mdl, game->enemies[0].motions[3], 78.0f, 8.0f, 0);
                    fn_1_12110(0x351, game->enemies[0].mdl4, 1);
                    Hu3DMotionShiftSet(game->enemies[1].mdl, game->enemies[1].motions[5], 0.0f, 8.0f, 0);
                }
                if (seq->count2 == 2) {
                    Hu3DMotionShiftSet(game->enemies[0].mdl, game->enemies[0].motions[3], 78.0f, 8.0f, 0);
                    fn_1_12110(0x351, game->enemies[0].mdl4, 1);
                }
                if (seq->count2 == 21) {
                    seq->pad43C = HuAudFXPlay(0x7CB);
                }
                if (seq->count2 > 20) {
                    fn_1_10324(game);
                }
            }
            if (game->enemies[1].motions[5] == Hu3DMotionIDGet(game->enemies[1].mdl)
                && Hu3DMotionEndCheck(game->enemies[1].mdl) == 1 && game->enemies[1].state != 11) {
                fn_1_60DC(game, &game->enemies[1]);
            }
            seq->timer++;
            if (seq->timer == lbl_1_data_2B8[seq->count]) {
                seq->timer = 0;
                fn_1_FFA4(seq);
                seq->count++;
                if (seq->count == 28) {
                    seq->timer = 0;
                    seq->step = 15;
                }
            }
            break;
        case 15:
            if (fn_1_1038C(game) == 1) {
                fn_1_10324(game);
            }
            seq->timer++;
            if (seq->timer > 120) {
                fn_1_5F20(game, &game->enemies[0]);
                fn_1_12110(0x354, game->enemies[0].mdl4, 1);
                seq->timer = 0;
                seq->step++;
            }
            break;
        case 16:
            fn_1_1038C(game);
            seq->timer++;
            if (seq->timer > 120) {
                seq->eyeA = seq->eyeB;
                seq->tgtA = seq->tgtB;
                {
                    Vec v = { 0.0f, 465.0f, 1025.0f };
                    Vec *p = &v;

                    seq->eyeB = *p;
                }
                {
                    Vec v = { 0.0f, 250.0f, 0.0f };
                    Vec *p = &v;

                    seq->tgtB = *p;
                }
                CharMotionShiftSet(game->player.charNo, game->player.motions[1], 0.0f, 8.0f, M786_ATTR_MOT_LOOP);
                fn_1_633C(game, &game->enemies[1]);
                fn_1_108DC(seq);
                HuAudFXStop(seq->pad43C);
                seq->timer = 0;
                seq->step++;
            }
            break;
        case 17:
            t = fn_1_118F8(seq->timer, 30);
            seq->eye = fn_1_119B8(t, &seq->eyeA, &seq->eyeB);
            seq->tgt = fn_1_119B8(t, &seq->tgtA, &seq->tgtB);
            fn_1_E48(game, &seq->eye, &seq->tgt);
            Hu3DModelRotSet(game->player.mdl, 0.0f, 180.0f - 180.0f * fn_1_118F8(seq->timer, 30), 0.0f);
            seq->timer++;
            if (seq->timer == 22) {
                CharMotionShiftSet(game->player.charNo, game->player.motions[0], 0.0f, 8.0f, M786_ATTR_MOT_LOOP);
            }
            if (seq->timer > 30) {
                seq->step++;
            }
            break;
        case 18:
            CharMotionShiftSet(game->player.charNo, game->player.motions[6], 0.0f, 8.0f, 0);
            if (_CheckFlag(0x30001)) {
                MgSeqWinSet(game->player.charNo, -1, -1, -1);
            }
            no = game->player.no;
            if (!_CheckFlag(0x10010)) {
                GwPlayer[no].mgCoinBonus = 10;
            }
            MgSeqModeNext();
            seq->step = 0;
            break;
    }
}

/* Winner mode: the boss reacts and walks off. */
void fn_1_FCE4(M786GAME *game, s16 frame)
{
    M786SEQ *seq = &game->seq;
    M786PLAYER *player = &game->player;
    M786ENEMY *enemy = &game->enemies[1];

    switch (seq->step) {
        case 0:
            if (enemy->state == 1) {
                seq->timer = 0;
                seq->step++;
            }
        case 1:
            seq->timer++;
            if (seq->timer > 60) {
                Hu3DMotionShiftSet(enemy->mdl, enemy->motions[6], 0.0f, 8.0f, 0);
                seq->timer = 0;
                seq->step++;
            }
            break;
        case 2:
            fn_1_FFA4(seq);
            seq->step++;
            break;
        case 3:
            if (fn_1_1038C(game) == 1) {
                Hu3DMotionShiftSet(enemy->mdl, enemy->motions[7], 0.0f, 8.0f, 0);
                fn_1_5F20(game, enemy);
                if (*(f32 *)((u8 *)seq + 0x13C) > 0.0f) {
                    enemy->target.x = enemy->pos.x - 50.0f;
                } else {
                    enemy->target.x = 50.0f + enemy->pos.x;
                }
                seq->step++;
            }
            break;
        case 4:
            fn_1_1038C(game);
            break;
    }
}

/* Hover bob of an object (180 frame cycle). */
void fn_1_FEF0(u8 *obj)
{
    *(f32 *)(obj + 0x18) = *(f32 *)(obj + 0x44) + 50.0 * sin(M_PI * (360.0f * fn_1_11750(*(s32 *)(obj + 0x2C), 180)) / 180.0);
    Hu3DModelPosSetV(*(s16 *)(obj + 0xC), (Vec *)(obj + 0x14));
    (*(s32 *)(obj + 0x2C))++;
    if (*(s32 *)(obj + 0x2C) > 180) {
        *(s32 *)(obj + 0x2C) = 0;
    }
}

/* Creates a flying creature in a free slot: random start above the field, lands near the middle (mode 8) or behind. */
void fn_1_FFA4(M786SEQ *seq)
{
    M786ELEM *elem;
    Vec d;
    s32 i;

    for (i = 1; i < 7; i++) {
        elem = &seq->elem[i];
        if (elem->state == 0) {
            elem->from.x = (u32)frandmod(2000) - 1000.0f;
            elem->from.y = 1500.0f;
            elem->from.z = (u32)frandmod(2000) - 2000.0f;
            if (MgSeqModeGet() == 8) {
                elem->to.x = 0.0f;
                elem->to.y = 350.0f;
                elem->to.z = -800.0f;
            } else {
                elem->to.x = (u32)frandmod(150);
                if (elem->from.x < 0.0f) {
                    elem->to.x *= -1.0f;
                }
                elem->to.y = (u32)(frandmod(150) + 200);
                elem->to.z = -800.0f;
            }
            PSVECSubtract(&elem->to, &elem->from, &d);
            elem->rot.x = elem->rot.y = 0.0f;
            elem->rot.z = 180.0 * (atan2(d.x, -d.y) / M_PI);
            Hu3DModelRotSetV(elem->mdl, &elem->rot);
            Hu3DModelPosSetV(elem->mdl, &elem->from);
            Hu3DModelAttrReset(elem->mdl, 1);
            Hu3DModelAttrReset(elem->mdl, M786_ATTR_MOT_PAUSE);
            Hu3DModelAttrReset(elem->mdl, M786_ATTR_MOT_LOOP);
            Hu3DMotionSpeedSet(elem->mdl, 1.0f);
            Hu3DModelScaleSet(elem->mdl, 1.5f, 1.5f, 1.5f);
            Hu3DModelScaleSet(elem->mdl2, 1.5f, 1.5f, 1.5f);
            Hu3DMotionTimeSet(elem->mdl, 0.0f);
            elem->state = 1;
            elem->timer = 0;
            elem->phase = 0;
            break;
        }
    }
}

/* Starts a free slot of the seq (type 2 at +0x70) at pos. */
void fn_1_102A4(M786GAME *game, Vec *pos)
{
    M786SEQ *seq = &game->seq;
    M786ELEM *elem;
    s32 i;

    for (i = 1; i < 7; i++) {
        elem = &seq->elem[i];
        if (elem->unk70 == 0) {
            elem->unk70 = 1;
            elem->step74 = 0;
            elem->pos78 = *pos;
            break;
        }
    }
}

/* Starts a free slot of the seq (type 1 at +0x50). */
void fn_1_10324(M786GAME *game)
{
    M786SEQ *seq = &game->seq;
    M786ELEM *elem;
    s32 i;

    for (i = 1; i < 7; i++) {
        elem = &seq->elem[i];
        if (elem->unk50 == 0) {
            elem->unk50 = 1;
            elem->step54 = 0;
            break;
        }
    }
}

/* Per frame: flying creatures (to their landing), landing bursts and sparks near the first chaser. Returns 1 if one landed. */
s32 fn_1_1038C(M786GAME *game)
{
    M786ELEM *elem;
    Vec scr;
    Vec ret;
    Vec land;
    s32 landed = 0;
    s32 i;
    f32 t;

    for (i = 1; i < 7; i++) {
        elem = &game->seq.elem[i];
        if (elem->state != 0) {
            switch (elem->phase) {
                case 0:
                    t = fn_1_11750(elem->timer, 40);
                    ret = fn_1_119B8(t, &elem->from, &elem->to);
                    elem->pos = ret;
                    Hu3DModelPosSetV(elem->mdl, &elem->pos);
                    elem->timer++;
                    Hu3D3Dto2D(&elem->pos, 1, &scr);
                    if (scr.x >= 0.0f && scr.x <= 576.0f && scr.y >= 0.0f && scr.y <= 480.0f && elem->se == -1) {
                        elem->se = fn_1_12110(0x7C9, elem->mdl, 1);
                    }
                    if (elem->timer > 40) {
                        Hu3DModelAttrSet(elem->mdl, 1);
                        landed = 1;
                        elem->state = 0;
                        land = elem->pos;
                        fn_1_102A4(game, &land);
                        fn_1_12110(0x7CA, elem->mdl, 1);
                        elem->se = -1;
                        }
                    break;
            }
        }
    }
    for (i = 1; i < 7; i++) {
        elem = &game->seq.elem[i];
        if (elem->unk70 != 0) {
            switch (elem->step74) {
                case 0:
                    Hu3DModelAttrReset(elem->mdl2, 1);
                    Hu3DModelAttrReset(elem->mdl2, M786_ATTR_MOT_PAUSE);
                    Hu3DModelAttrReset(elem->mdl2, M786_ATTR_MOT_LOOP);
                    Hu3DMotionTimeSet(elem->mdl2, 0.0f);
                    Hu3DModelPosSetV(elem->mdl2, &elem->pos78);
                    elem->step74++;
                case 1:
                    if (Hu3DMotionEndCheck(elem->mdl2) == 1) {
                        Hu3DModelAttrSet(elem->mdl2, 1);
                        elem->unk70 = 0;
                    }
                    break;
            }
        }
    }
    for (i = 1; i < 7; i++) {
        elem = &game->seq.elem[i];
        if (elem->unk50 != 0) {
            switch (elem->step54) {
                case 0:
                    Hu3DModelAttrReset(elem->mdl3, 1);
                    Hu3DModelAttrReset(elem->mdl3, M786_ATTR_MOT_PAUSE);
                    Hu3DModelAttrReset(elem->mdl3, M786_ATTR_MOT_LOOP);
                    elem->step54++;
                case 1:
                    elem->offX = 50.0f * (u32)frandmod(8) - 200.0f;
                    elem->offY = 50.0f * (u32)frandmod(8) - 200.0f;
                    elem->base = game->enemies[0].pos;
                    elem->base.y += 150.0f;
                    elem->base.z += 200.0f;
                    Hu3DMotionTimeSet(elem->mdl3, 0.0f);
                    Hu3DModelPosSet(elem->mdl3, elem->base.x + elem->offX, elem->base.y + elem->offY, elem->base.z);
                    Hu3DModelScaleSet(elem->mdl3, 1.0f, 1.0f, 1.0f);
                    elem->step54++;
                    break;
                case 2:
                    elem->base = game->enemies[0].pos;
                    elem->base.y += 150.0f;
                    elem->base.z += 200.0f;
                    Hu3DModelPosSet(elem->mdl3, elem->base.x + elem->offX, elem->base.y + elem->offY, elem->base.z);
                    if (Hu3DMotionEndCheck(elem->mdl3) == 1) {
                        elem->step54 = 1;
                    }
                    break;
            }
        }
    }
    return landed;
}

/* Hides all seq slots of the second kind. */
void fn_1_108DC(M786SEQ *seq)
{
    s32 i;

    for (i = 1; i < 7; i++) {
        M786ELEM *elem = &seq->elem[i];

        elem->state = 0;
        Hu3DModelAttrSet(elem->mdl3, 1);
    }
}

/* Creates the particle model of a slot (64 sparks). */
void fn_1_10944(M786GAME *game, M786ELEM *elem)
{
    M786PARTICLEOBJ *obj;
    M786SPARK *spark;
    s32 i;

    elem->particle = Hu3DParticleCreate(game->anim[1], 64);
    Hu3DModelAttrReset(elem->particle, 1);
    Hu3DModelLayerSet(elem->particle, 1);
    Hu3DModelCameraSet(elem->particle, 1);
    Hu3DParticleColSet(elem->particle, 0xFF, 0xFF, 0xC0);
    Hu3DParticleScaleSet(elem->particle, 1.0f);
    Hu3DParticleBlendModeSet(elem->particle, 1);
    Hu3DParticleTPLvlSet(elem->particle, 1.0f);
    Hu3DParticleHookSet(elem->particle, (HU3D_PARTICLE_HOOK)fn_1_10AA0);
    obj = *(M786PARTICLEOBJ **)((u8 *)Hu3DData + elem->particle * sizeof(HU3DMODEL) + 0x120);
    obj->user = elem;
    spark = obj->sparks;
    for (i = 0; i < 64; i++, spark++) {
        spark->vel.y = 0.0f;
        spark->size = 0.0f;
        spark->on = 0;
        spark->age = -1;
    }
}

void fn_1_10A70(M786ELEM *elem)
{
    Hu3DModelKill(elem->particle);
}

/* Particle hook of the landing sparks: respawns free sparks around the slot and fades them. */
void fn_1_10AA0(void *model, M786PARTICLEOBJ *obj)
{
    GXColor col = { 0xFF, 0xFF, 0xC0, 0xC0 };
    M786ELEM *elem = obj->user;
    M786SPARK *spark = obj->sparks;
    Vec v;
    s32 i;
    f32 t;

    for (i = 0; i < 64; i++, spark++) {
        if (spark->age < 0) {
            v.x = (u32)frandmod(100) - 50.0f;
            v.y = (u32)frandmod(100) - 50.0f;
            v.z = (u32)frandmod(100) - 50.0f;
            PSVECNormalize(&v, &v);
            PSVECScale(&v, &v, 100.0f * elem->scale);
            spark->accel.x = v.x + elem->pos.x;
            spark->accel.y = v.y + elem->pos.y;
            spark->accel.z = v.z + elem->pos.z;
            spark->vel.y = 0.0f;
            spark->size = elem->scale * (20.0f + (u32)frandmod(20));
            spark->age = elem->scale * (u32)(frandmod(12) + 18);
            spark->on = 0;
        }
        spark->on++;
        t = spark->on / spark->age;
        spark->accel.y += 0.016666668f * spark->vel.y;
        spark->vel.y += -16.333334f;
        spark->col.a = 192.0f * (1.0f - t);
        if (spark->on > spark->age) {
            spark->size = 0.0f;
            spark->age = -1;
        }
    }
    DCStoreRangeNoSync(obj->sparks, obj->count * sizeof(M786SPARK));
}

/* Wraps an angle in degrees into [-180, 180). */
f32 fn_1_10DD4(f32 ang)
{
    while (ang >= 180.0f) {
        ang -= 360.0f;
    }
    while (ang < -180.0f) {
        ang += 360.0f;
    }
    return ang;
}

/*
 * Natural cubic spline setup over n knots t[] with 3D points pts[]. Writes the second derivatives to coef[].
 * Not called by anything in this REL (leftover camera path tool).
 */
void fn_1_10E2C(f32 *t, Vec *pts, Vec *coef, s32 n)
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
Vec fn_1_11458(f32 x, f32 *t, Vec *pts, Vec *coef, s32 n)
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
f32 fn_1_11750(s32 a, s32 b)
{
    return (f32)a / (f32)b;
}

/* 1 - cos(quarter turn * a/b). */
f32 fn_1_117A8(s32 a, s32 b)
{
    return 1.0 - cos(M_PI * (0.5f * a) / b);
}

/* sin(quarter turn * a/b). */
f32 fn_1_11858(s32 a, s32 b)
{
    return sin(M_PI * (0.5f * a) / b);
}

/* Smooth step: 1 - (1 + cos(pi * a/b)) / 2. */
f32 fn_1_118F8(s32 a, s32 b)
{
    return 1.0 - 0.5 * (1.0 + cos(M_PI * a / b));
}

/* Lerp between two points. */
Vec fn_1_119B8(f32 t, Vec *a, Vec *b)
{
    Vec out;

    out.x = a->x + t * (b->x - a->x);
    out.y = a->y + t * (b->y - a->y);
    out.z = a->z + t * (b->z - a->z);
    return out;
}

/* Debug camera driven by pad 4 (prints its values on screen). Not called. */
void fn_1_11A30(M786GAME *game)
{
    Vec v;

    fontcolor = 3;
    if (HuPadTrigL[0] == 0 && HuPadTrigR[0] == 0) {
        game->cam.rot.x -= HuPadSubStkY[0] / 44.0f;
        game->cam.rot.y += HuPadSubStkX[0] / 44.0f;
        print8(16, 60, 1.5f, "RotX (L-stk) : %.1f", game->cam.rot.x);
        print8(16, 75, 1.5f, "RotY (L-stk) : %.1f", game->cam.rot.y);
    } else if (HuPadTrigL[0] != 0) {
        game->cam.center.x += HuPadSubStkX[0] / 44.0f;
        game->cam.center.z -= HuPadSubStkY[0] / 44.0f;
        if (HuPadBtn[0] & 0x800) {
            game->cam.center.y += 1.0f;
        }
        if (HuPadBtn[0] & 0x400) {
            game->cam.center.y -= 1.0f;
        }
        print8(16, 60, 1.5f, "PosX (L-trg+L-stkLR) : %.1f", game->cam.center.x);
        print8(16, 75, 1.5f, "PosZ (L-trg+L-stkUD) : %.1f", game->cam.center.z);
        print8(16, 90, 1.5f, "PosY (L-trg+Y/X-btn) : %.1f", game->cam.center.y);
    } else {
        game->cam.zoom = game->cam.zoom - 10.0 * (HuPadSubStkY[0] / 44.0f);
    }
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
s32 fn_1_11F80(s32 se, s16 model, s16 cam)
{
    s32 h;
    s32 pan;
    s32 panMin = 0x30;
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
s32 fn_1_12110(s32 se, s16 model, s16 cam)
{
    s32 pan;
    s32 vol;
    s32 panMin = 0x30;
    s32 panMax = 0x50;
    f32 scale = 576.0f / (panMax - panMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3DMODEL) + 0xCC);
    Vec scr;
    f32 depth;
    f32 x;
    s32 h;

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
        scale = 1400.0f / (volMax - volMin);

        depth = 700.0f + pos.z;
        if (depth < 0.0f) {
            depth = 0.0f;
        } else if (depth > 1400.0f) {
            depth = 1400.0f;
        }
        vol = volMin + (s32)(depth / scale);
        HuAudFXVolSet(h, vol);
    }
    return h;
}

/* Pans and sets the volume of a running sound by the on-screen position of a model. */
void fn_1_12358(s32 h, s16 model, s16 cam)
{
    s32 pan;
    s32 vol;
    s32 panMin = 0x30;
    s32 panMax = 0x50;
    f32 scale = 576.0f / (panMax - panMin);
    Vec pos = *(Vec *)((u8 *)Hu3DData + model * sizeof(HU3DMODEL) + 0xCC);
    Vec scr;
    f32 depth;
    f32 x;

    Hu3D3Dto2D(&pos, cam, &scr);
    if (scr.x < 0.0f || scr.x > 576.0f) {
        return;
    }
    if (scr.y < 0.0f || scr.y > 480.0f) {
        return;
    }
    x = scr.x;
    pan = panMin + (s32)(x / scale);
    HuAudFXPanning(h, pan);
    {
        s32 volMin = 0x68;
        s32 volMax = 0x7F;
        scale = 1400.0f / (volMax - volMin);

        depth = 700.0f + pos.z;
        if (depth < 0.0f) {
            depth = 0.0f;
        } else if (depth > 1400.0f) {
            depth = 1400.0f;
        }
        vol = volMin + (s32)(depth / scale);
        HuAudFXVolSet(h, vol);
    }
}

/* Pans and fades the player voice by the on-screen position of the player model. */
void fn_1_12588(M786GAME *game)
{
    s32 pan;
    s32 vol;
    s32 panMin = 0x30;
    s32 panMax = 0x50;
    f32 panScale = 576.0f / (panMax - panMin);
    s32 volMin = 0x68;
    s32 volMax = 0x7F;
    f32 volScale;
    Vec pos;
    Vec scr;
    f32 depth;
    f32 x;

    pos = *(Vec *)((u8 *)Hu3DData + game->player.mdl * sizeof(HU3DMODEL) + 0xCC);
    Hu3D3Dto2D(&pos, 1, &scr);
    scr.x = scr.x < 0.0f ? 0.0f : scr.x;
    scr.x = scr.x > 576.0f ? 576.0f : scr.x;
    if (MgSeqModeGet() >= 5) {
        scr.y = scr.y < 0.0f ? 0.0f : scr.y;
        scr.y = scr.y > 480.0f ? 480.0f : scr.y;
    } else if (scr.y < 0.0f || scr.y > 480.0f) {
        CharModelVoiceVolSet(game->player.charNo, 0);
        return;
    }
    x = scr.x;
    pan = panMin + (s32)(x / panScale);
    CharModelVoicePanSet(game->player.charNo, pan);
    if (MgSeqModeGet() >= 5) {
        depth = 550.0f + pos.z;
        if (depth < 0.0f) {
            depth = 0.0f;
        } else if (depth > 1100.0f) {
            depth = 1100.0f;
        }
        volScale = 1100.0f / (volMax - volMin);
    } else {
        volScale = 480.0f / (volMax - volMin);
        depth = scr.y;
    }
    vol = volMin + (s32)(depth / volScale);
    CharModelVoiceVolSet(game->player.charNo, vol);
}

void fn_1_128F4(s32 *p, s32 a, s32 b)
{
    p[2] = a;
    p[3] = b;
}

