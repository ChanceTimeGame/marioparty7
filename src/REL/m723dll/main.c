/* m723: the game object: setup, stage models and the sequence modes. */
#include "REL/m723dll.h"

extern M723VFUNC lbl_1_data_D0[3];
extern M723VFUNC lbl_1_data_DC[3];
extern M723VFUNC lbl_1_data_E8[4];

MGSEQPARAM lbl_1_data_0 = { 0, MGTIMER_POS_RIGHT, fn_1_1D4, fn_1_1F4, fn_1_1F8, fn_1_1FC, fn_1_200, fn_1_204, fn_1_208, fn_1_20C, fn_1_210 };

/* 0x0A0: sequence setup. Creates object manager, timer and MgSeq; registers fn_1_344 as mode hook. */
void ObjectSetup(void)
{
    OSReport("******* Sequence Manager Example ObjectSetup *********\n");
    memset(&lbl_1_bss_0, 0, 0x40);
    lbl_1_bss_0.objMan = omInitObjMan(0x50, 0x2000);
    omGameSysInit(lbl_1_bss_0.objMan);
    fn_1_190();
    lbl_1_bss_0.timer = NULL;
    lbl_1_bss_0.timer = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_0.timer, 0x708, 0, 0);
    MgTimerPosSet(lbl_1_bss_0.timer, 524.0f, 61.0f);
    MgSeqCreate(&lbl_1_data_0);
    MgSeqModeHookAdd(4, fn_1_344);
}

void fn_1_190(void)
{
    M723GAME *game = fn_1_3A84(0x38);

    if (game) {
        game = fn_1_694(game);
    }
}

void fn_1_1D4(s16 mode, s16 frame)
{
    MgSeqModeNext();
}

void fn_1_1F4(s16 mode, s16 frame) { }

void fn_1_1F8(s16 mode, s16 frame) { }

void fn_1_1FC(s16 mode, s16 frame) { }

void fn_1_200(s16 mode, s16 frame) { }

void fn_1_204(s16 mode, s16 frame) { }

void fn_1_208(s16 mode, s16 frame) { }

void fn_1_20C(s16 mode, s16 frame) { }

/* Close phase: delete every object, kill the timer and sound. */
void fn_1_210(s16 mode, s16 frame)
{
    s32 i;
    s32 j;

    fn_1_7BD8(lbl_1_bss_0.unk3C, 1);
    fn_1_137F8(lbl_1_bss_0.unk38, 1);
    fn_1_12B54(lbl_1_bss_0.unk34, 1);
    fn_1_94DC(lbl_1_bss_0.unk10, 1);
    for (i = 0; i < 3; i++) {
        fn_1_B2E0(lbl_1_bss_0.unk14[i], 1);
    }
    fn_1_EF70(lbl_1_bss_0.unk20, 1);
    for (j = 0; j < 3; j++) {
        fn_1_DB2C(lbl_1_bss_0.unk24[j], 1);
    }
    fn_1_778(lbl_1_bss_0.game, 1);
    fn_1_4068();
    if (lbl_1_bss_0.timer) {
        MgTimerKill(lbl_1_bss_0.timer);
    }
    GMesClose();
    HuAudAllStop();
}

void fn_1_344(s16 mode, s16 frame)
{
    s32 frameNo = MgSeqFrameNoGet();

    if (frameNo == 0 && lbl_1_bss_0.timer) {
        MgTimerModeOnSet(lbl_1_bss_0.timer, 1);
    }
}

M723BASE *fn_1_3A0(M723BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt)
{
    s32 i;

    self->vtbl = lbl_1_data_E8;
    self->prio = prio;
    self->mdlcnt = mdlcnt;
    self->mtncnt = mtncnt;
    self->obj = omAddObjEx(lbl_1_bss_0.objMan, prio, mdlcnt, mtncnt, -1, fn_1_504);
    self->obj->work[0] = (u32)self;
    for (i = 0; i < mdlcnt; i++) {
        self->obj->mdlId[i] = -1;
    }
    return self;
}

M723BASE *fn_1_458(M723BASE *self, s16 del)
{
    s32 i;

    if (self) {
        self->vtbl = lbl_1_data_E8;
        for (i = 0; i < self->mdlcnt; i++) {
            Hu3DModelKill(self->obj->mdlId[i]);
        }
        if (self->obj) {
            omDelObjEx(lbl_1_bss_0.objMan, self->obj);
        }
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

#pragma cplusplus on
extern "C" void fn_1_504(OMOBJ *obj)
{
    M723BaseV *self = (M723BaseV *)obj->work[0];

    self->update();
}
#pragma cplusplus reset

M723HOOK *fn_1_54C(M723HOOK *self, s16 layer)
{
    s16 mdl;

    self->vtbl = lbl_1_data_DC;
    memset(self, 0, 8);
    mdl = Hu3DHookFuncCreate(fn_1_644);
    self->model = &Hu3DData[mdl];
    self->model->hookData = self;
    Hu3DModelLayerSet(mdl, layer);
    self->mdl = mdl;
    return self;
}

M723HOOK *fn_1_5E4(M723HOOK *self, s16 del)
{
    if (self) {
        self->vtbl = lbl_1_data_DC;
        Hu3DModelKill(self->mdl);
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

#pragma cplusplus on
extern "C" void fn_1_644(HU3DMODEL *model, Mtx *mtx)
{
    M723HookV *self = (M723HookV *)model->hookData;

    self->draw(mtx);
}
#pragma cplusplus reset

M723GAME *fn_1_694(M723GAME *game)
{
    fn_1_3A0(&game->base, 0x6D, 0x41, 3);
    game->base.vtbl = lbl_1_data_D0;
    memset(&game->anim, 0, 0x28);
    lbl_1_bss_0.game = game;
    fn_1_888(game);
    return game;
}

M723GAME *fn_1_778(M723GAME *game, s16 del)
{
    s32 i;

    if (game) {
        game->base.vtbl = lbl_1_data_D0;
        for (i = 0; i < 1; i++) {
            if (game->anim[i]) {
                HuSprAnimKill(game->anim[i]);
                game->anim[i] = NULL;
            }
        }
        fn_1_458(&game->base, 0);
        if (del > 0) {
            fn_1_3AE4(game);
        }
    }
    return game;
}

char lbl_1_data_60[12] = "mg723-ship";

char *lbl_1_data_6C[2] = { lbl_1_data_60, NULL };

const M723MODEL lbl_1_rodata_18[65] = {
    { 0x650000, -1, 0, 0, 0x1, { 0.0f, 0.0f, -5000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650001, -1, 0, 0, 0x1, { 0.0f, 0.0f, -5000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65001B, 3, 1, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, lbl_1_data_6C },
    { 0x65001C, 1, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65001D, 3, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650020, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650021, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650022, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650023, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650024, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650025, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650026, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650027, 3, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650028, 3, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650029, 3, 0, 0, 0x40000002, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65002A, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65003C, 3, 0, 0, 0x1, { 2300.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65003D, 3, 0, 0, 0x1, { 2300.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65003E, 3, 0, 0, 0x1, { 2300.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65003F, 3, 0, 0, 0x1, { 2300.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650033, 3, 0, 0, 0x40000002, { 2000.0f, 1000.0f, 0.0f }, { 60.0f, 0.0f, 0.0f }, NULL },
    { 0x650034, 3, 0, 0, 0x40000002, { 3000.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650035, 3, 0, 0, 0x40000002, { 2000.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650036, 3, 0, 0, 0x40000002, { 3000.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650037, 3, 0, 0, 0x40000002, { 2000.0f, 1000.0f, 0.0f }, { -60.0f, 0.0f, 0.0f }, NULL },
    { 0x650038, 3, 0, 0, 0x40000002, { 3000.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650039, 3, 0, 0, 0x40000001, { 2000.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65003A, 1, 0, 0, 0x40000001, { 2000.0f, -1.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65002B, -1, 0, 0, 0x1, { 1000.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65002C, -1, 0, 0, 0x1, { 1000.0f, 1000.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650002, 3, 0, 0, 0x1, { 13000.0f, 0.0f, -4000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650003, 1, 0, 0, 0x1, { 13000.0f, 0.0f, -4000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650004, 3, 0, 0, 0x1, { 13000.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650005, 1, 0, 0, 0x1, { 13000.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650006, 3, 0, 0, 0x1, { 13000.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650007, 1, 0, 0, 0x1, { 13000.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650008, 1, 0, 0, 0x1, { 40000.0f, 0.0f, 2000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650009, 1, 0, 0, 0x1, { 40000.0f, 0.0f, 2000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650040, -1, 0, 0, 0x1, { 2000.0f, 0.0f, 1000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650041, 3, 0, 0, 0x1, { 2000.0f, 0.0f, 2000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650042, -1, 0, 0, 0x1, { 2000.0f, 0.0f, 3000.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65000A, 3, 0, 0, 0x0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65000A, 3, 0, 0, 0x0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 180.0f, 0.0f }, NULL },
    { 0x65001E, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65001F, 3, 0, 0, 0x40000001, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65000B, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65000C, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65000D, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650045, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65003B, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650046, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650044, -1, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65000E, 3, 1, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65000F, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650010, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650011, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650012, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650013, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650014, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650015, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650016, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650017, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650018, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x650019, 3, 0, 0, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
    { 0x65001A, 3, 0, 1, 0x1, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, NULL },
};

const u32 lbl_1_rodata_B44[1] = { 0x650043 };

static inline void M723ShipComSet(M723SHIP *p, u8 isCom)
{
    p->isCom = isCom;
}

static inline void M723ShipDifSet(M723SHIP *p, s16 dif)
{
    p->dif = dif;
}

static inline void M723BoatComSet(M723BOAT *p, u8 isCom)
{
    p->isCom = isCom;
}

static inline void M723BoatDifSet(M723BOAT *p, s16 dif)
{
    p->dif = dif;
}

#pragma cplusplus on
extern "C" {
/* Set up the game: camera, light, shadow, models and all game objects. */
void fn_1_888(M723GAME *game)
{
    s16 light;
    Vec shadowPos;
    Vec shadowUp;
    Vec shadowTarget;
    s32 i;
    s32 j;
    s32 n;
    s32 grp;
    struct M723List_s *list;
    void *stage;
    void *house;
    M723SHIP *ship;
    M723BOAT *boat;
    void *obj30;
    void *obj34;
    void *obj38;
    void *obj3C;

    game->unk14 = -1;
    fn_1_3B70();
    Hu3DLighInit();
    light = Hu3DGLightCreate(0.0f, 1000.0f, 1000.0f, 0.0f, -1.0f, -1.0f, 0x80, 0x80, 0x80);
    Hu3DGLightInfinitytSet(light);
    shadowPos.x = 0.0f;
    shadowPos.y = 25000.0f;
    shadowPos.z = 3000.0f;
    shadowUp.x = 0.0f;
    shadowUp.y = 1.0f;
    shadowUp.z = 0.0f;
    shadowTarget.x = 0.1f;
    shadowTarget.y = 0.0f;
    shadowTarget.z = 800.0f;
    Hu3DShadowCreate(8.5f, 100.0f, 25000.0f);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    fn_1_18DC(game);
    fn_1_1BAC(game);
    list = (struct M723List_s *)fn_1_3A84(0x100);
    if (list) {
        list = fn_1_6700(list);
    }
    lbl_1_bss_0.list = list;
    {
        /* MATCH HACK */
        s16 mdls[10] = { (s16)game->base.obj->mdlId[26], (s16)game->base.obj->mdlId[20], (s16)game->base.obj->mdlId[22], (s16)game->base.obj->mdlId[24], (s16)game->base.obj->mdlId[27], (s16)game->base.obj->mdlId[21], (s16)game->base.obj->mdlId[23], (s16)game->base.obj->mdlId[25], (s16)game->base.obj->mdlId[49], (s16)game->base.obj->mdlId[50] };

        stage = fn_1_3A84(0x280);
        if (stage) {
            stage = fn_1_ECC0(stage, mdls);
        }
        lbl_1_bss_0.unk20 = stage;
    }
    {
        /* MATCH HACK */
        s16 mdls[3][3] = { { (s16)game->base.obj->mdlId[6], (s16)game->base.obj->mdlId[9], (s16)game->base.obj->mdlId[12] },
            { (s16)game->base.obj->mdlId[7], (s16)game->base.obj->mdlId[10], (s16)game->base.obj->mdlId[13] },
            { (s16)game->base.obj->mdlId[8], (s16)game->base.obj->mdlId[11], (s16)game->base.obj->mdlId[14] } };
        char *names[3] = { "mg723-null-hou01", "mg723-null-hou2", "mg723-null-hou3" };
        s16 mdl = game->base.obj->mdlId[15];
        Vec pos;

        pos.x = pos.y = pos.z = 0.0f;
        for (i = 0; i < 3; i++) {
            Hu3DModelObjPosGet(mdl, names[i], &pos);
            house = fn_1_3A84(0x88);
            if (house) {
                house = fn_1_DA54(house, i, mdls[i], pos);
            }
            lbl_1_bss_0.unk24[i] = house;
        }
    }
    for (n = 0, j = 0; j < 4; j++) {
        grp = GwPlayerConf[j].grp;
        if (grp == 0) {
            ship = (M723SHIP *)fn_1_3A84(0xAC);
            if (ship) {
                ship = (M723SHIP *)fn_1_9420(ship, j, grp);
            }
            lbl_1_bss_0.unk10 = ship;
            if (GwPlayerConf[j].iscom) {
                M723ShipComSet((M723SHIP *)lbl_1_bss_0.unk10, 1);
                M723ShipDifSet((M723SHIP *)lbl_1_bss_0.unk10, GwPlayerConf[j].dif);
            }
        } else {
            boat = (M723BOAT *)fn_1_3A84(0xE4);
            if (boat) {
                boat = (M723BOAT *)fn_1_B224(boat, j, n);
            }
            lbl_1_bss_0.unk14[n] = boat;
            if (GwPlayerConf[j].iscom) {
                M723BoatComSet((M723BOAT *)lbl_1_bss_0.unk14[n], 1);
                M723BoatDifSet((M723BOAT *)lbl_1_bss_0.unk14[n], GwPlayerConf[j].dif);
            }
            n++;
        }
    }
    obj30 = fn_1_3A84(0x2C);
    if (obj30) {
        obj30 = fn_1_145F8((struct M723Obj30_s *)obj30);
    }
    lbl_1_bss_0.unk30 = obj30;
    {
        /* MATCH HACK */
        s16 mdls[2] = { (s16)game->base.obj->mdlId[0], (s16)game->base.obj->mdlId[1] };

        obj34 = fn_1_3A84(0x90);
        if (obj34) {
            obj34 = fn_1_12AB0((struct M723Obj34_s *)obj34, mdls);
        }
        lbl_1_bss_0.unk34 = obj34;
    }
    {
        /* MATCH HACK */
        s16 mdls[24] = { (s16)game->base.obj->mdlId[30], (s16)game->base.obj->mdlId[31], (s16)game->base.obj->mdlId[32], (s16)game->base.obj->mdlId[33], (s16)game->base.obj->mdlId[34], (s16)game->base.obj->mdlId[35], (s16)game->base.obj->mdlId[36], (s16)game->base.obj->mdlId[37], (s16)game->base.obj->mdlId[45], (s16)game->base.obj->mdlId[46], (s16)game->base.obj->mdlId[47], (s16)game->base.obj->mdlId[52], (s16)game->base.obj->mdlId[53], (s16)game->base.obj->mdlId[54], (s16)game->base.obj->mdlId[55], (s16)game->base.obj->mdlId[56], (s16)game->base.obj->mdlId[57], (s16)game->base.obj->mdlId[58], (s16)game->base.obj->mdlId[59], (s16)game->base.obj->mdlId[60], (s16)game->base.obj->mdlId[61], (s16)game->base.obj->mdlId[62], (s16)game->base.obj->mdlId[63], (s16)game->base.obj->mdlId[64] };

        obj38 = fn_1_3A84(0x434);
        if (obj38) {
            obj38 = fn_1_13754((struct M723Obj38_s *)obj38, mdls);
        }
        lbl_1_bss_0.unk38 = obj38;
    }
    obj3C = fn_1_3A84(0x160);
    if (obj3C) {
        obj3C = fn_1_7B58(obj3C);
    }
    lbl_1_bss_0.unk3C = obj3C;
    fn_1_4190(0x650047);
    game->active = 1;
}
}
#pragma cplusplus reset

static inline s32 M723PlayerChrGet(M723PLAYER *p)
{
    return p->chr;
}

static inline s32 M723PlayerNoGet(M723PLAYER *p)
{
    return p->no;
}

static inline s32 M723StageUnk50Get(M723STAGE *stage)
{
    return stage->unk50;
}

/* Game object update: drives the MgSeq modes, then runs actors and collisions. */
void fn_1_12A0(M723GAME *self)
{
    s32 i;
    Vec eye;
    Vec target;
    s32 frame;
    s32 frame2;

    switch (MgSeqModeGet()) {
        case 2:
            switch (self->unk20) {
                case 0:
                    MgSeqModeChangeOff();
                    self->unk20++;
                    break;
                case 1:
                    if (self->unk1C == 1) {
                        self->unk20++;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case 3:
            if (self->unk14 == -1 && MgSeqFrameNoGet() == 17) {
                self->unk14 = HuAudBGMPlay(0x3A);
                self->unk20 = self->startStep = 0;
            }
            break;
        case 5:
            if (lbl_1_bss_0.timer && MgTimerDoneCheck(lbl_1_bss_0.timer)) {
                MgSeqModeNext();
            }
            if (M723StageUnk50Get(lbl_1_bss_0.unk20) == 0) {
                self->unk1D = 1;
                MgSeqModeNext();
            }
            break;
        case 6:
            if (self->unk14 != -1 && (GMesStatGet(MgSeqTimerGMesIDGet()) & 0x10)) {
                HuAudSStreamFadeOut(self->unk14, 1000);
                self->unk14 = -1;
            }
            frame = MgSeqFrameNoGet();
            if (frame == 0) {
                s16 win[4] = { -1, -1, -1, -1 };

                if (!self->unk1D) {
                    s32 no;

                    win[0] = M723PlayerChrGet(lbl_1_bss_0.unk10);
                    no = M723PlayerNoGet(lbl_1_bss_0.unk10);
                    if (!_CheckFlag(0x10010)) {
                        GwPlayer[no].mgCoinBonus = 10;
                    }
                } else {
                    for (i = 0; i < 3; i++) {
                        M723PLAYER *boat = lbl_1_bss_0.unk14[i];
                        s32 no;

                        win[i + 1] = M723PlayerChrGet(boat);
                        no = M723PlayerNoGet(boat);
                        if (!_CheckFlag(0x10010)) {
                            GwPlayer[no].mgCoinBonus = 10;
                        }
                    }
                }
                self->unk20 = 1;
                MgSeqWinSet(win[0], win[1], win[2], win[3]);
                if (lbl_1_bss_0.timer && !lbl_1_bss_0.timer->stopF) {
                    lbl_1_bss_0.timer->stopF = 1;
                    lbl_1_bss_0.timer->mode = 1;
                }
            }
            break;
        case 7:
            frame2 = MgSeqFrameNoGet();
            switch (self->unk20) {
                case 1:
                    self->unk20++;
                    break;
                case 2:
                    if (!GMesStatGet(MgSeqTimerGMesIDGet())) {
                        WipeCreate(2, 0, 60);
                        self->startStep = 0;
                        self->unk20++;
                    }
                    break;
                case 3:
                    if (!WipeCheckEnd()) {
                        if (self->unk1D == 1) {
                            eye.x = 1859.0f;
                            eye.y = 752.0f;
                            eye.z = -19.0f;
                            target.x = 200.0f;
                            target.y = 225.0f;
                            target.z = 765.0f;
                            fn_1_5150(eye, target, 0);
                        } else {
                            Hu3DModelAttrSet(self->base.obj->mdlId[2], 1);
                            Hu3DModelAttrSet(self->base.obj->mdlId[3], 1);
                            Hu3DModelAttrSet(self->base.obj->mdlId[43], 1);
                            Hu3DModelAttrSet(self->base.obj->mdlId[44], 1);
                            eye.x = -2121.0f;
                            eye.y = 1351.0f;
                            eye.z = 369.0f;
                            target.x = -1548.0f;
                            target.y = 1361.0f;
                            target.z = 413.0f;
                            fn_1_5150(eye, target, 0);
                        }
                        self->unk1E = 1;
                        self->startStep = 0;
                        self->unk20++;
                    }
                    break;
                case 4:
                    if (++self->startStep > 1) {
                        WipeCreate(1, 5, 60);
                        self->unk20++;
                    }
                    break;
                case 5:
                    if (!WipeCheckEnd()) {
                        self->startStep = 0;
                        self->unk20++;
                    }
                    break;
                case 6:
                    if (++self->startStep > 60) {
                        self->unk20++;
                        MgSeqModeNext();
                    }
                    break;
            }
            break;
        case 9:
            if (MgSeqFrameNoGet() == 0) {
                HuAudFXStop(self->seNo);
            }
            break;
    }
    MgActorExec();
    fn_1_6EE8(lbl_1_bss_0.list);
    fn_1_1C20(self);
}

/* Load and set up the 65 stage models. */
void fn_1_18DC(M723GAME *game)
{
    s32 i;
    s32 j;

    for (i = 0; i < 65; i++) {
        game->base.obj->mdlId[i] = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_rodata_18[i].dataNum, 0x10000000, 2));
        if (lbl_1_rodata_18[i].layer != -1) {
            Hu3DModelLayerSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].layer);
        }
        if (lbl_1_rodata_18[i].shadowMap) {
            if (!lbl_1_rodata_18[i].shadowObjs) {
                Hu3DModelShadowMapSet(game->base.obj->mdlId[i]);
            } else {
                for (j = 0; lbl_1_rodata_18[i].shadowObjs[j]; j++) {
                    Hu3DModelShadowMapObjSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].shadowObjs[j]);
                }
            }
        }
        if (lbl_1_rodata_18[i].shadow) {
            Hu3DModelShadowSet(game->base.obj->mdlId[i]);
        }
        if (lbl_1_rodata_18[i].attr) {
            Hu3DModelAttrSet(game->base.obj->mdlId[i], lbl_1_rodata_18[i].attr);
        }
        if (i == 0) {
            omSetTra(game->base.obj, lbl_1_rodata_18[i].pos.x, lbl_1_rodata_18[i].pos.y, lbl_1_rodata_18[i].pos.z);
            omSetRot(game->base.obj, lbl_1_rodata_18[i].rot.x, lbl_1_rodata_18[i].rot.y, lbl_1_rodata_18[i].rot.z);
        } else {
            Hu3DModelPosSetV(game->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_18[i].pos);
            Hu3DModelRotSetV(game->base.obj->mdlId[i], (Vec *)&lbl_1_rodata_18[i].rot);
        }
    }
}

/* Load the sprite animation. */
void fn_1_1BAC(M723GAME *game)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        game->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_B44[i], 0x10000000, 2));
    }
}

/* Per-frame sequence work: start camera motion and sound at the start, toggle models at the end. */
void fn_1_1C20(M723GAME *game)
{
    s32 frame;

    if (game->active) {
        switch (MgSeqModeGet()) {
            case 2:
                frame = MgSeqFrameNoGet();
                switch (game->startStep) {
                    case 0:
                        fn_1_42A0(0, 0);
                        game->seNo = HuAudFXPlay(0x5A6);
                        game->startStep++;
                        break;
                    case 1:
                        if (!fn_1_44B8(0)) {
                            fn_1_43F0(0);
                            game->unk1C = 1;
                            Hu3DModelAttrSet(game->base.obj->mdlId[3], 1);
                            Hu3DModelAttrSet(game->base.obj->mdlId[43], 1);
                            Hu3DModelAttrSet(game->base.obj->mdlId[44], 1);
                            game->startStep++;
                        }
                        break;
                }
                break;
            case 7:
                switch (game->endStep) {
                    case 0:
                        if (game->unk1E) {
                            Hu3DModelAttrReset(game->base.obj->mdlId[3], 1);
                            Hu3DModelAttrReset(game->base.obj->mdlId[43], 1);
                            Hu3DModelAttrReset(game->base.obj->mdlId[44], 1);
                            game->endStep++;
                        }
                        break;
                }
                break;
        }
    }
}

M723VFUNC lbl_1_data_D0[3] = { NULL, NULL, (M723VFUNC)fn_1_12A0 };

M723VFUNC lbl_1_data_DC[3] = { NULL, NULL, NULL };

M723VFUNC lbl_1_data_E8[4] = { NULL, NULL, NULL, NULL };

/* .bss: the last one declared comes first. */
M723GLB lbl_1_bss_0;
