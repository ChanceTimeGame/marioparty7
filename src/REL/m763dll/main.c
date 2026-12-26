#include "game/m763dll.h"
#include "game/frand.h"
#include "game/sprite.h"
#include "game/flag.h"
#include "game/wipe.h"
#include "game/printfunc.h"
#include "game/pad.h"
#include "game/gamemes.h"
#include "game/memory.h"
#include "string.h"

#define M763ABS(x) (((x) >= 0) ? (x) : -(x))
#define M763CLAMP(x, lo, hi) (((x) > (hi)) ? (hi) : (((x) < (lo)) ? (lo) : (x)))
#define M763ANGLE(a) (((a) > 180.0f) ? ((a) - 360.0f) : (((a) <= -180.0f) ? (360.0f + (a)) : (a)))

/* Prototypes for every function in the module, address order. Types are provisional (s32 for
 * ints, pointers not yet typed) unless noted. */
void ObjectSetup(void);
void fn_1_E8(s16 mode, s16 frame);
void fn_1_180(s16 mode, s16 frame);
void fn_1_1E0(s16 mode, s16 frame);
void fn_1_24C(s16 mode, s16 frame);
void fn_1_2D0(s16 mode, s16 frame);
void fn_1_390(s16 mode, s16 frame);
void fn_1_3EC(s16 mode, s16 frame);
void fn_1_4AC(s16 mode, s16 frame);
void fn_1_500(s16 mode, s16 frame);
void fn_1_5A4(s16 mode, s16 frame);
s32 fn_1_5EC(s32 seNo);
void fn_1_614(s32 seNo);
void fn_1_63C(s32 seNo, s32 speed);
void fn_1_66C(s32 seNo, s16 pan);
s32 fn_1_69C(s32 seNo, s16 vol);
void fn_1_6CC(Vec *pos, Vec *heading, f32 sndDist, f32 sndSpeed, f32 startDis, f32 frontSurDis, f32 backSurDis);
s32 fn_1_724(s16 streamId);
void fn_1_74C(s32 streamNo, s32 speed);
void fn_1_77C(void);
s32 fn_1_79C(s16 streamId);
s32 fn_1_7C4(s16 streamId);
s32 fn_1_7EC(s16 streamId, s16 chanNo);
void fn_1_81C(s32 se, Vec *pos, s32 useVol, s32 usePan);
void fn_1_9C4(M763Work *game, HUPROCESS *process);
void fn_1_DA8(M763Work *game);
s32 fn_1_E58(M763Work *game, s32 finish);
void fn_1_11CC(M763Work *game, s16 mdl, f32 range);
void fn_1_1270(M763Work *game);
void fn_1_15D4(M763Work *game, s32 show);
void fn_1_1888(Quaternion *out, Vec *a, Vec *b);
void fn_1_1BF8(M763Stage *stage, M763Work *game);
void fn_1_2250(M763Stage *stage);
s32 fn_1_2314(M763Stage *stage);
void fn_1_2B74(M763Player *player, s32 no, M763Work *game);
void fn_1_2F14(M763Player *player);
s32 fn_1_2F5C(M763Player *player);
s32 fn_1_3AB0(M763Player *player);
s32 fn_1_3D24(M763Player *player);
s32 fn_1_4510(M763Player *player);
s32 fn_1_4644(M763Player *player);
void fn_1_48E0(M763Player *player, s32 spawn, s16 mot);
void fn_1_49FC(M763Player *player, f32 angle, s32 flag);
void fn_1_4A6C(MGACTOR *actor, int param);
void fn_1_4B34(M763Com *com, M763Player *player);
void fn_1_4C24(M763Com *com);
void fn_1_4C54(M763Com *com);
s32 fn_1_5540(M763Com *com, f32 limitX);
M763Player *fn_1_62A4(M763Player *self, Vec *pos);
s32 fn_1_63AC(M763Com *com, s16 mdlFrom, s16 mdlTo, f32 targetX);
s32 fn_1_6E00(M763Com *com);
s32 fn_1_8378(M763Com *com, f32 limitX);
s32 fn_1_8D74(M763Com *com, f32 limitX);
void fn_1_97A8(M763Cam *cam, M763Work *game);
void fn_1_98FC(M763Cam *cam, s32 bit);
void fn_1_99CC(M763Cam *cam);
void fn_1_99FC(M763Cam *cam);
void fn_1_9D3C(M763Cam *cam);
void fn_1_9EC8(M763Cam *cam, s32 time, f32 x, f32 y, f32 z);
void fn_1_9EF4(M763Cam *cam);
void fn_1_AC40(M763Scene *scene, M763Work *game);
void fn_1_B458(M763Scene *scene);
void fn_1_B53C(M763Scene *scene);
void fn_1_B630(M763Obj *obj, M763Stage *stage);
void fn_1_BA5C(M763Obj *obj);
void fn_1_BB0C(M763Obj *obj);
void fn_1_CB50(M763Obj *obj, s16 value);
void fn_1_CBCC(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_CC0C(M763Sub *sub, M763Obj *obj);
void fn_1_CD64(M763Sub *sub);
void fn_1_CDBC(M763Sub *sub);
void fn_1_D5B8(M763Sub *sub, M763Player *player);
void fn_1_D8E4(M763Req *req, M763Obj *obj);
void fn_1_DB28(M763Req *req);
void fn_1_DB90(M763Req *req);
void fn_1_E040(M763Req *req, M763Player *player);
M763Req *fn_1_E250(Vec *pos);
void fn_1_E3AC(M763Deco *deco, M763Stage *stage);
void fn_1_E5C0(M763Deco *deco);
void fn_1_E608(M763Deco *deco);
M763Deco *fn_1_E9CC(Vec *pos);
void fn_1_EAB8(M763Prop *prop, s16 idx, M763Stage *stage);
void fn_1_ED68(M763Prop *prop);
void fn_1_EDDC(M763Prop *prop);
void fn_1_F284(M763Prop *prop, M763Player *player);
M763Prop *fn_1_F3FC(Vec *pos, Vec *out);
void fn_1_F6A4(M763Work *game);
s32 fn_1_FB8C(M763Work *game);
void fn_1_10734(M763Work *game);
s32 fn_1_10830(M763Work *game);
s32 fn_1_10880(M763Work *game);
s32 fn_1_10A94(M763Work *game);
void fn_1_10CA8(M763Work *game);
void fn_1_11548(void);
void fn_1_11598(void);
void fn_1_1162C(s16 cameraBit, Vec *pos, s32 type);
s16 fn_1_11CC4(s16 cameraBit, f32 posX, f32 posY, f32 posZ, f32 scale, M763EffParam *param);
void fn_1_11F6C(void);
void fn_1_121D8(void);
void fn_1_12400(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_128C0(void);

/* .bss (lbl_1_bss_N). Sizes from the symbol table; 0x64 total. */
M763Work *lbl_1_bss_0;
HUPROCESS *lbl_1_bss_4;
s16 lbl_1_bss_8[4];
MGPLAYER *lbl_1_bss_10[4];
f32 lbl_1_bss_20;
s32 lbl_1_bss_24[5];
s16 lbl_1_bss_38[4];
s16 lbl_1_bss_40[16];
M763EffParam *lbl_1_bss_60;

MGSEQPARAM lbl_1_data_4 = { 0, 0, fn_1_E8, fn_1_1E0, fn_1_24C, fn_1_390, fn_1_3EC, fn_1_4AC, fn_1_500, fn_1_5A4, fn_1_180 };
s32 lbl_1_data_0 = 1;
Vec lbl_1_data_30 = { -1500.0f, 10000.0f, 200.0f };
Vec lbl_1_data_3C = { -1500.0f, 100.0f, 0.0f };
Vec lbl_1_data_48 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_54 = { 1000, 2000, 1000 };
Vec lbl_1_data_60 = { -1.0f, -1.0f, -1.0f };
GXColor lbl_1_data_6C = { 0xE5, 0xE5, 0xE5, 0xFF };
s16 lbl_1_data_70[16] = { 0, 0, 0, 0, 0, 1, 1, 1, 0, 2, 0, 0, 0, 0, 0, 0 };
s16 lbl_1_data_90[4] = { -1, -1, -1, 0 };
f32 lbl_1_data_98[13] = { -1500, 0, 1500, 3000, 4500, 7500, 12000, 13500, 15000, 16500, 18000, 19500, 21000 };
f32 lbl_1_data_CC[3] = { 5575, 6000, 6425 };
f32 lbl_1_data_D8[2] = { 8250, 0 };
s32 lbl_1_data_E0[12] = { 0x00B00000, 0x00B00001, 0x00B00002, 0x00B0000A, 0x00B00015, 0x00B00016, 0x00B00018, 0x00B0001B, 0x00B00006, 0x00AA0031, 0x00AA0035, 0x00B00013 };
s32 lbl_1_data_110[16] = { 0x008D001A, 0x008D001B, 0x008D001C, 0x008D001D, 0x008D001E, 0x008D001F, 0x008D0020, 0x008D0021, 0x008D0022, 0x008D0023, 0x008D0024, 0x008D0025, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
u8 lbl_1_data_150[5][18] = {
    { 1, 0, 2, 2, 2, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2 },
    { 1, 0, 3, 0, 0, 0, 1, 0, 0, 0, 0, 2, 1, 0, 0, 0, 0, 2 },
    { 2, 2, 3, 0, 0, 0, 1, 0, 5, 0, 2, 2, 2, 8, 9, 0, 2, 2 },
    { 2, 2, 1, 0, 0, 0, 2, 2, 7, 0, 3, 0, 0, 2, 5, 0, 2, 2 },
    { 3, 0, 2, 5, 0, 2, 3, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 2 },
};
Vec lbl_1_data_4B8 = { 100, 7290, 12560 };
Vec lbl_1_data_4C4 = { 0, 0, 0 };
f32 lbl_1_data_4D0 = 5;
char lbl_1_data_4D4[] = "PX:%f";
char lbl_1_data_4DA[] = "PY:%f";
char lbl_1_data_4E0[] = "PZ:%f";
char lbl_1_data_4E6[] = "IX:%f";
char lbl_1_data_4EC[] = "IY:%f";
char lbl_1_data_4F2[] = "IZ:%f";
char lbl_1_data_4F8[] = "FOVY:%f";
u32 lbl_1_data_500[8] = { 0x008D0028, 0x008D0029, 0x008D002A, 0x008D002B, 0x008D002C, 0x008D002D, 0x008D002E, 0x00000000 };
Vec lbl_1_data_520 = { 0, 1000, 0 };
Vec lbl_1_data_52C = { 0.0f, -1.0f, 0.02f };
GXColor lbl_1_data_538 = { 0x80, 0x00, 0x00, 0xFF };
Vec lbl_1_data_53C[3] = { { 245.0f, 60.0f, -315.0f }, { 245.0f, 60.0f, 0.0f }, { 245.0f, 60.0f, 315.0f } };
Vec lbl_1_data_560[6] = { { 2475, 0, 0 }, { 2825, 0, -300 }, { 2825, 0, 300 }, { 3175, 0, 0 }, { 3525, 0, -300 }, { 3525, 0, 300 } };
s32 lbl_1_data_5A8[3] = { 0x008D0031, 0x008D0032, 0x008D0033 };
u32 jumptable_1_data_5B4[32]; /* relocated jump table: entries are fn+offset, filled in once the module links */
M763Player *lbl_1_data_638[4] = { NULL, NULL, NULL, NULL };
M763EffParam lbl_1_data_648 = { 0, { 0xE0, 0xE0, 0xE0, 0x7F }, { 0, 0, 0, 0x7F }, { 0.0f, 2.0f, 1.0f }, { 0.95f, 0.99f, 0.95f }, 0.0f, 0, 1.0f, -4.0f, 0.0f };

void ObjectSetup(void) {
    lbl_1_bss_4 = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_4);
    MgSeqModeHookAdd(4, fn_1_2D0);
}

void fn_1_E8(s16 mode, s16 frame)
{
    M763Work *game;

    game = lbl_1_bss_0 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M763Work), HU_MEMNUM_OVL);
    memset(lbl_1_bss_0, 0, sizeof(M763Work));
    fn_1_9C4(game, lbl_1_bss_4);
    game->stage = 0;
    game->step = 0;
    game->unk0C = game->cnt = 0;
    fn_1_F6A4(game);
    MgSeqModeNext();
}

void fn_1_180(s16 mode, s16 frame)
{
    M763Work *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    fn_1_DA8(game);
    HuMemDirectFree(lbl_1_bss_0);
    lbl_1_bss_0 = NULL;
    MgSeqModeNext();
}

void fn_1_1E0(s16 mode, s16 frame)
{
    M763Work *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    if (fn_1_FB8C(game) != 0) {
        lbl_1_bss_8[0] = 0;
        MgSeqModeNext();
    }
    game->stage = 1;
    fn_1_E58(game, 0);
}

void fn_1_24C(s16 mode, s16 frame)
{
    M763Work *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOn();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->bgm < 0) {
        game->bgm = fn_1_79C(0x43);
    }
    lbl_1_bss_8[0]++;
    game->stage = 2;
    fn_1_E58(game, 0);
}

void fn_1_2D0(s16 mode, s16 frame)
{
    s32 i;
    M763Work *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->stage = 3;
    for (i = 0; i < 4; i++) {
        M763Player *player = &game->player[i];
        fn_1_48E0(player, 1, -1);
        player->unk6C = 1;
        player->com.unk0A = 10;
        player->com.unk10 = 0;
        player->com.unk0C = 0;
        player->com.unk14 = 0;
    }
    fn_1_E58(game, 0);
    lbl_1_data_0 = 1;
}

void fn_1_390(s16 mode, s16 frame)
{
    M763Work *game = lbl_1_bss_0;

    game->hold = 1;
    game->stage = 4;
    MgSeqModeChangeOff();
    if (fn_1_E58(game, 1) != 0) {
        MgSeqModeNext();
    }
}

void fn_1_3EC(s16 mode, s16 frame)
{
    s32 i;
    M763Work *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    if (lbl_1_data_0 != 0) {
        for (i = 0; i < 4; i++) {
            M763Player *player = &game->player[i];
            player->unk6C = 0;
            player->com.iscom = 0;
            MgPlayerVibrateKill(player->mg);
        }
        lbl_1_data_0 = 0;
    }
    game->hold = 0;
    game->stage = 5;
    fn_1_E58(game, 0);
}

void fn_1_4AC(s16 mode, s16 frame)
{
    M763Work *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    fn_1_10734(game);
    game->stage = 6;
    fn_1_E58(game, 0);
}

void fn_1_500(s16 mode, s16 frame)
{
    M763Work *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOff();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->bgm >= 0 && (GMesStatGet(gmesId) & 0x10)) {
        fn_1_74C(game->bgm, 1000);
        game->bgm = -1;
    }
    if (fn_1_10830(game) != 0) {
        MgSeqModeNext();
    }
    game->stage = 7;
    fn_1_E58(game, 0);
}

void fn_1_5A4(s16 mode, s16 frame)
{
    M763Work *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->stage = 8;
    fn_1_E58(game, 0);
}

/* Audio wrappers. */
#pragma dont_inline on
s32 fn_1_5EC(s32 seNo) {
    return HuAudFXPlay(seNo);
}

void fn_1_614(s32 seNo) {
    HuAudFXStop(seNo);
}

void fn_1_63C(s32 seNo, s32 speed) {
    HuAudFXFadeOut(seNo, speed);
}

void fn_1_66C(s32 seNo, s16 pan) {
    HuAudFXPanning(seNo, pan);
}

s32 fn_1_69C(s32 seNo, s16 vol) {
    return HuAudFXVolSet(seNo, vol);
}

void fn_1_6CC(Vec *pos, Vec *heading, f32 sndDist, f32 sndSpeed, f32 startDis, f32 frontSurDis, f32 backSurDis) {
    HuAudFXListnerSetEX(pos, heading, sndDist, sndSpeed, startDis, frontSurDis, backSurDis);
}

s32 fn_1_724(s16 streamId) {
    return HuAudSStreamPlay(streamId);
}

void fn_1_74C(s32 streamNo, s32 speed) {
    HuAudSStreamFadeOut(streamNo, speed);
}

void fn_1_77C(void) {
    HuAudAllStop();
}

s32 fn_1_79C(s16 streamId) {
    return HuAudBGMPlay(streamId);
}

s32 fn_1_7C4(s16 streamId) {
    return HuAudJinglePlay(streamId);
}

s32 fn_1_7EC(s16 streamId, s16 chanNo) {
    return HuAudSStreamChanPlay(streamId, chanNo);
}
#pragma dont_inline reset

/* Sets the stereo pan (from pos->x) and/or the volume (from pos->y) of sound effect se. */
#pragma dont_inline on
void fn_1_81C(s32 se, Vec *pos, s32 useVol, s32 usePan)
{
    f32 pan;
    f32 vol;
    f32 t;

    if (usePan) {
        pan = 2.0f * (pos->x / 576.0f - 0.5f);
        pan = 64.0f + 16.0f * pan;
        HuAudFXPanning(se, (s16)pan);
    }
    if (useVol) {
        t = pos->y / 480.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        vol = 104.0f + 23.0f * t;
        HuAudFXVolSet(se, (s16)vol);
    }
}
#pragma dont_inline reset

void fn_1_9C4(M763Work *game, HUPROCESS *process)
{
    s32 i;
    Vec dir;
    HUSPRID spr;

    memset(game, 0, sizeof(M763Work));
    game->process = process;
    game->unk0C = 3600;
    game->gmes = -1;
    game->bgm = -1;
    game->se = -1;
    fn_1_97A8(&game->cam, game);
    fn_1_1BF8(&game->stageInfo, game);
    fn_1_AC40(&game->scene, game);
    game->colNum = 0;
    for (i = 0; i < 16; i++) {
        game->colMdl[game->colNum++] = game->stageInfo.mdlB[i];
    }
    for (i = 0; i < 6; i++) {
        game->colMdl[game->colNum++] = game->stageInfo.prop[i].mdlB;
    }
    for (i = 0; i < 5; i++) {
        game->colMdl[game->colNum++] = game->stageInfo.deco[i].mdlB;
    }
    ColMapKill();
    MgActorColMapInit(game->colMdl, game->colNum, 0x21);
    for (i = 0; i < 4; i++) {
        fn_1_2B74(&game->player[i], i, game);
    }
    Hu3DShadowCreate(5.0f, 20.0f, 50000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowSizeSet(200);
    Hu3DShadowPosSet(&lbl_1_data_30, &lbl_1_data_48, &lbl_1_data_3C);
    dir = (Vec){ -lbl_1_data_54.x, -lbl_1_data_54.y, -lbl_1_data_54.z };
    PSVECNormalize(&dir, &lbl_1_data_60);
    game->light = Hu3DGLightCreateV(&lbl_1_data_54, &lbl_1_data_60, &lbl_1_data_6C);
    Hu3DGLightStaticSet(game->light, 1);
    Hu3DGLightInfinitytSet(game->light);
    Hu3DAmbColorSet(0.4f, 0.4f, 0.4f);
    game->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x8D0035, 0x10000000, HEAP_DATA));
    game->sprGrp = HuSprGrpCreate(1);
    spr = HuSprCreate(game->anim, 50, 0);
    HuSprGrpMemberSet(game->sprGrp, 0, spr);
    HuSprPosSet(game->sprGrp, 0, 288.0f, 240.0f);
    HuSprAttrReset(game->sprGrp, 0, 4);
    HuSprAttrSet(game->sprGrp, 0, 0x80);
    HuSprScaleSet(game->sprGrp, 0, 2.25f, 1.875f);
    HuSprTPLvlSet(game->sprGrp, 0, 0.0f);
    HuSprGrpDrawNoSet(game->sprGrp, 0);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_121D8();
    fn_1_11548();
    WipeCreate(1, 5, 60);
    Hu3DNoSyncSet(1);
}

void fn_1_DA8(M763Work *game)
{
    s32 i;

    fn_1_11598();
    HuSprGrpKill(game->sprGrp);
    Hu3DGLightKill(game->light);
    fn_1_B458(&game->scene);
    for (i = 0; i < 4; i++) {
        fn_1_2F14(&game->player[i]);
    }
    fn_1_2250(&game->stageInfo);
    fn_1_99CC(&game->cam);
    if (game->gmes >= 0) {
        GMesKill(game->gmes);
    }
    GMesClose();
    memset(game, 0, sizeof(M763Work));
    fn_1_77C();
}

/* Per-frame update shared by every mode. Returns 1 once every player has fallen or reached the goal. */
s32 fn_1_E58(M763Work *game, s32 finish)
{
    M763Stage *stage = &game->stageInfo;
    M763Obj *obj = &stage->obj;
    s32 ret = 0;
    s32 i;
    Vec lightPos;
    Vec shPos;
    Vec shTgt;
    f32 t;

    fn_1_99FC(&game->cam);
    fn_1_2314(&game->stageInfo);
    fn_1_B53C(&game->scene);
    for (i = 0; i < 4; i++) {
        fn_1_2F5C(&game->player[i]);
    }
    if (MgSeqModeGet() == 2 || MgSeqModeGet() == 3 || MgSeqModeGet() == 4 || MgSeqModeGet() == 5 || MgSeqModeGet() == 6
        || MgSeqModeGet() == 7 || MgSeqModeGet() == 8) {
        MgActorExec();
    }
    if (game->stage == 4) {
        shPos = (Vec){ 0.0f, 20000.0f, 100.0f };
        shTgt = (Vec){ 0.0f, 100.0f, 0.0f };
        shPos.x += game->stageInfo.camX;
        shTgt.x += game->stageInfo.camX;
        Hu3DShadowPosSet(&shPos, &lbl_1_data_48, &shTgt);
    }
    lightPos = lbl_1_data_54;
    lightPos.x = game->stageInfo.camX + lbl_1_data_54.x;
    Hu3DGLightPosSetV(game->light, &lightPos, &lbl_1_data_60);
    t = 1.0f - 0.5f * obj->dark;
    Hu3DGLightColorSet(game->light, lbl_1_data_6C.r * t, lbl_1_data_6C.g * t, lbl_1_data_6C.b * t, 0xFF);
    Hu3DAmbColorSet(0.4f, 0.4f * t, 0.4f * t);
    fn_1_1270(game);
    if ((game->player[0].hit != 0 || game->player[0].goal != 0) && (game->player[1].hit != 0 || game->player[1].goal != 0)
        && (game->player[2].hit != 0 || game->player[2].goal != 0) && (game->player[3].hit != 0 || game->player[3].goal != 0)) {
        ret = 1;
    }
    game->frame++;
    return ret;
}

void fn_1_11CC(M763Work *game, s16 mdl, f32 range)
{
    M763Stage *stage = &game->stageInfo;
    Vec pos;

    Hu3DModelPosGet(mdl, &pos);
    if (pos.x >= stage->camX - range && pos.x < stage->camX + range) {
        Hu3DModelAttrReset(mdl, 1);
    } else {
        Hu3DModelAttrSet(mdl, 1);
    }
}

/* Shows only the stage and scene models near the camera x. */
void fn_1_1270(M763Work *game)
{
    M763Stage *stage = &game->stageInfo;
    M763Scene *scene = &game->scene;
    s32 i;

    for (i = 0; i < 16; i++) {
        fn_1_11CC(game, stage->mdlA[i], 4500.0f);
    }
    for (i = 0; i < 6; i++) {
        fn_1_11CC(game, stage->prop[i].mdlA, 1500.0f);
    }
    for (i = 0; i < 16; i++) {
        fn_1_11CC(game, scene->mdlA[i], 1500.0f);
    }
    for (i = 0; i < 8; i++) {
        fn_1_11CC(game, scene->mdlB[i], 4000.0f);
    }
    fn_1_11CC(game, scene->mdlD[0], 1500.0f);
    fn_1_11CC(game, scene->mdlD[1], 1500.0f);
}

/* Switches between the race view (show != 0) and the result view: hides one model set and shows the other. */
void fn_1_15D4(M763Work *game, s32 show)
{
    M763Stage *stage = &game->stageInfo;
    M763Scene *scene = &game->scene;
    s32 i;

    if (show) {
        Hu3DModelAttrSet(scene->mdlC[0], 1);
        Hu3DModelAttrSet(scene->mdlC[1], 1);
        Hu3DModelAttrSet(scene->mdlC[2], 1);
        Hu3DModelAttrSet(scene->mdl, 1);
        for (i = 0; i < 16; i++) {
            Hu3DModelAttrReset(stage->mdlA[i], 1);
        }
        for (i = 0; i < 6; i++) {
            Hu3DModelAttrReset(stage->prop[i].mdlA, 1);
        }
        for (i = 0; i < 16; i++) {
            Hu3DModelAttrReset(scene->mdlA[i], 1);
        }
        for (i = 0; i < 8; i++) {
            Hu3DModelAttrReset(scene->mdlB[i], 1);
        }
        Hu3DModelAttrReset(scene->mdlD[0], 1);
        Hu3DModelAttrReset(scene->mdlD[1], 1);
    } else {
        for (i = 0; i < 16; i++) {
            Hu3DModelAttrSet(stage->mdlA[i], 1);
        }
        for (i = 0; i < 6; i++) {
            Hu3DModelAttrSet(stage->prop[i].mdlA, 1);
        }
        for (i = 0; i < 16; i++) {
            Hu3DModelAttrSet(scene->mdlA[i], 1);
        }
        for (i = 0; i < 8; i++) {
            Hu3DModelAttrSet(scene->mdlB[i], 1);
        }
        for (i = 0; i < 5; i++) {
            Hu3DModelAttrSet(stage->deco[i].mdlA, 1);
        }
        Hu3DModelAttrSet(scene->mdlD[0], 1);
        Hu3DModelAttrSet(scene->mdlD[1], 1);
        Hu3DModelAttrReset(scene->mdlC[0], 1);
        Hu3DModelAttrReset(scene->mdlC[1], 1);
        Hu3DModelAttrReset(scene->mdlC[2], 1);
        Hu3DModelAttrReset(scene->mdl, 1);
        Hu3DModelAttrReset(stage->mdlA[0], 1);
        Hu3DModelAttrReset(stage->mdlA[1], 1);
        Hu3DModelAttrReset(stage->mdlA[2], 1);
        Hu3DModelAttrReset(scene->mdlA[0], 1);
        Hu3DModelAttrReset(scene->mdlA[1], 1);
        Hu3DModelAttrReset(scene->mdlA[2], 1);
        Hu3DModelAttrReset(scene->mdlB[0], 1);
        Hu3DModelAttrReset(scene->mdlB[1], 1);
    }
}

void fn_1_1888(Quaternion *out, Vec *a, Vec *b)
{
    Quaternion q;
    Vec cross;
    f32 dot;
    f32 s;
    f32 ret;
    volatile f32 yv;
    f64 guess;

    PSVECCrossProduct(a, b, &cross);
    dot = PSVECDotProduct(a, b);
    if (((dot >= 0.0f) ? dot : -dot) < 0.9999999f) {
        if (2.0f * (1.0f + dot) > 0.0f) {
            guess = __frsqrte((f64)(2.0f * (1.0f + dot)));
            guess = 0.5 * guess * (3.0 - guess * guess * (2.0f * (1.0f + dot)));
            guess = 0.5 * guess * (3.0 - guess * guess * (2.0f * (1.0f + dot)));
            guess = 0.5 * guess * (3.0 - guess * guess * (2.0f * (1.0f + dot)));
            yv = (f32)((2.0f * (1.0f + dot)) * guess);
            ret = yv;
        } else {
            ret = 2.0f * (1.0f + dot);
        }
        s = ret;
        q.x = cross.x / s;
        q.y = cross.y / s;
        q.z = cross.z / s;
        q.w = s / 2.0f;
    } else if (dot < 0.0f) {
        q.x = 0.0f;
        q.y = 1.0f;
        q.z = 0.0f;
        q.w = 0.0f;
    } else {
        q.x = 0.0f;
        q.y = 0.0f;
        q.z = 0.0f;
        q.w = 1.0f;
    }
    *out = q;
}

/* Stage setup: 16 track tiles (type per tile in lbl_1_data_70, x from a per-type table), the props,
 * the decorations and the object. The first tile of each type is loaded, later ones are links. */
void fn_1_1BF8(M763Stage *stage, M763Work *game)
{
    M763Cam *cam = &game->cam;
    s32 i;
    s16 mdlA;
    s16 mdlB;
    f32 x;
    s16 n0;
    s16 n1;
    s16 n2;
    HSF_MATERIAL *mat;
    s32 j;
    s32 num;

    memset(stage, 0, sizeof(M763Stage));
    stage->game = game;
    stage->unk14 = 0;
    lbl_1_data_90[0] = lbl_1_data_90[1] = lbl_1_data_90[2] = -1;
    stage->unk618[0] = stage->unk618[1] = stage->unk618[2] = -1;
    n0 = n1 = n2 = 0;
    for (i = 0; i < 16; i++) {
        x = 0.0f;
        switch (lbl_1_data_70[i]) {
        case 0:
            if (lbl_1_data_90[0] >= 0) {
                stage->mdlA[i] = mdlA = Hu3DModelLink(lbl_1_data_90[0]);
            } else {
                stage->mdlA[i] = mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0004, 0x10000000, HEAP_DATA));
            }
            if (lbl_1_data_90[0] < 0) {
                lbl_1_data_90[0] = mdlA;
            }
            stage->mdlB[i] = mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0005, 0x10000000, HEAP_DATA));
            x = lbl_1_data_98[n0++];
            break;
        case 1:
            stage->mdlA[i] = mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0006, 0x10000000, HEAP_DATA));
            if (lbl_1_data_90[1] < 0) {
                lbl_1_data_90[1] = mdlA;
            }
            stage->mdlB[i] = mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0007, 0x10000000, HEAP_DATA));
            x = lbl_1_data_CC[n1++];
            break;
        case 2:
            stage->mdlA[i] = mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0008, 0x10000000, HEAP_DATA));
            if (lbl_1_data_90[2] < 0) {
                lbl_1_data_90[2] = mdlA;
            }
            stage->mdlB[i] = mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0009, 0x10000000, HEAP_DATA));
            x = lbl_1_data_D8[n2++];
            break;
        default:
            mdlA = -1;
            break;
        }
        if (mdlA < 0) {
            continue;
        }
        Hu3DModelPosSet(mdlA, x, 0.0f, 0.0f);
        Hu3DModelRotSet(mdlA, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdlA, cam->cameraBit);
        Hu3DModelLayerSet(mdlA, 0);
        Hu3DModelAttrReset(mdlA, 1);
        Hu3DModelShadowMapSet(mdlA);
        Hu3DMotionSpeedSet(mdlA, 1.0f);
        Hu3DModelAttrSet(mdlA, 0x40000001);
        Hu3DModelAttrReset(mdlA, 0x40000002);
        Hu3DModelPosSet(mdlB, x, 0.0f, 0.0f);
        Hu3DModelRotSet(mdlB, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdlB, cam->cameraBit);
        Hu3DModelLayerSet(mdlB, 0);
        Hu3DModelAttrSet(mdlB, 0x40000001);
        Hu3DMotionSpeedSet(mdlB, 1.0f);
        Hu3DModelAttrSet(mdlB, 0x40000001);
        Hu3DModelAttrReset(mdlB, 0x40000002);
        if (lbl_1_data_70[i] == 1) {
            Hu3DMotionSpeedSet(mdlA, (n1 == 1) ? 0.55f : (n1 == 2) ? 0.25f : 0.45f);
            Hu3DMotionSpeedSet(mdlB, (n1 == 1) ? 0.55f : (n1 == 2) ? 0.25f : 0.45f);
        }
        Hu3DModelAttrReset(mdlB, 1);
        mat = Hu3DData[mdlB].hsf->material;
        num = Hu3DData[mdlB].hsf->materialNum;
        for (j = 0; j < num; mat++, j++) {
            mat->color[0] = mat->color[1] = mat->color[2] = 0;
            mat->invAlpha = 1.0f;
        }
    }
    for (i = 0; i < 6; i++) {
        fn_1_EAB8(&stage->prop[i], i, stage);
    }
    for (i = 0; i < 5; i++) {
        fn_1_E3AC(&stage->deco[i], stage);
    }
    fn_1_B630(&stage->obj, stage);
    CharEffectLayerSet(4);
}

void fn_1_2250(M763Stage *stage)
{
    s32 i;

    fn_1_BA5C(&stage->obj);
    for (i = 0; i < 5; i++) {
        fn_1_E5C0(&stage->deco[i]);
    }
    for (i = 0; i < 6; i++) {
        fn_1_ED68(&stage->prop[i]);
    }
    for (i = 0; i < 16; i++) {
        Hu3DModelKill(stage->mdlB[i]);
        Hu3DModelKill(stage->mdlA[i]);
    }
    memset(stage, 0, sizeof(M763Stage));
}

s32 fn_1_2314(M763Stage *stage)
{
    M763Work *game = stage->game;
    M763Cam *cam = &game->cam;
    M763Obj *obj = &stage->obj;
    s32 i;
    s32 time = 3600;
    s32 ret;
    f32 goalX = 16500.0f;
    f32 speed = goalX / time;
    Vec pos;
    Vec scr;

    switch (stage->phase) {
    case 0:
        stage->camX = 0.0f;
        stage->decoX = 11500.0f + 150.0f * ((f32)(frand() % 0xFFFF) / 65535.0f);
        stage->phase = 1;
        stage->phaseTime = 0;
    case 1:
        if (game->stage == 4) {
            stage->phase = 2;
            stage->phaseTime = 0;
        }
        break;
    case 2:
        stage->camX += speed;
        if (stage->camX >= 16500.0f) {
            stage->camX = 16500.0f;
        }
        break;
    case 3:
        break;
    }
    if (stage->camX >= 1475.0f && stage->camX < 4525.0f) {
        for (i = 0; i < 6; i++) {
            fn_1_EDDC(&stage->prop[i]);
        }
    }
    if (game->stage < 4) {
        obj->unk1C = obj->unk18;
        stage->unk0C = 0;
    } else if (stage->camX < 2600.0f) {
        obj->unk18 = 0.7f;
        obj->unk20 = 0.01f;
        stage->unk0C = 1;
    } else if (stage->camX < 4300.0f) {
        obj->unk18 = 0.0f;
        stage->unk0C = 2;
    } else if (stage->camX < 5000.0f) {
        if (obj->unk18 <= 0.0f) {
            fn_1_9EC8(cam, 120, 5.0f, 0.99f, 90.0f);
        }
        obj->unk18 = 0.8f;
        obj->unk20 = 0.03f;
        stage->unk0C = 3;
    } else if (stage->camX < 7200.0f) {
        obj->unk18 = 0.0f;
        stage->unk0C = 4;
    } else if (stage->camX < 11500.0f) {
        if (obj->unk18 <= 0.0f) {
            fn_1_9EC8(cam, 120, 5.0f, 0.99f, 90.0f);
        }
        obj->unk18 = 0.57f;
        obj->unk20 = 0.02f;
        stage->unk0C = 5;
    } else if (stage->camX < 13500.0f) {
        obj->unk18 = 0.0f;
        obj->unk20 = 0.01f;
        stage->unk0C = 6;
    } else if (stage->camX < 15500.0f) {
        if (obj->unk18 <= 0.0f) {
            fn_1_9EC8(cam, 120, 5.0f, 0.99f, 90.0f);
        }
        obj->unk18 = 0.7f;
        obj->unk20 = 0.03f;
        obj->unk3C = 1;
        stage->unk0C = 7;
    } else {
        if (obj->unk18 <= 1.0f) {
            fn_1_9EC8(cam, 30, 5.0f, 0.99f, 90.0f);
        }
        obj->unk18 = 1.2f;
        obj->unk20 = 0.005f;
        obj->unk3C = 1;
        stage->unk0C = 8;
    }
    fn_1_BB0C(&stage->obj);
    if (stage->camX >= 10500.0f && stage->camX < 14000.0) {
        if (stage->camX >= stage->decoX && stage->unk14 < 5) {
            for (i = 0; i < 5; i++) {
                if (stage->deco[i].active == 0) {
                    stage->deco[i].active = 1;
                    break;
                }
            }
            stage->unk14++;
            stage->decoX = 11500.0f + 300.0f * stage->unk14 + 150.0f * ((f32)(frand() % 0xFFFF) / 65535.0f);
        }
        for (i = 0; i < 5; i++) {
            fn_1_E608(&stage->deco[i]);
        }
    }
    for (i = 0; i < 3; i++) {
        {
            Vec posInit = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            posInit.x = lbl_1_data_CC[i];
            p = &posInit;
            pos = *p;
        }
        Hu3D3Dto2D(&pos, cam->cameraBit, &scr);
        if (stage->unk618[i] < 0 && game->stage == 4 && scr.x < 640.0f && scr.x > -64.0f) {
            stage->unk618[i] = fn_1_5EC(0x6CA);
        }
        if (stage->unk618[i] >= 0) {
            Vec scrCopy = scr;
            Vec *pScr = &scrCopy;

            fn_1_81C(stage->unk618[i], pScr, 0, 1);
            if (game->stage != 4 || !(scr.x < 640.0f) || !(scr.x > -64.0f)) {
                fn_1_614(stage->unk618[i]);
                stage->unk618[i] = -1;
            }
        }
    }
    stage->phaseTime++;
    ret = 0;
    return ret;
}

void fn_1_2B74(M763Player *player, s32 no, M763Work *game)
{
    M763Work *gameCopy = game;
    M763Cam *cam = &game->cam;
    MGPLAYERPARAM param;
    s32 i;
    s16 mdl;

    memset(player, 0, sizeof(M763Player));
    player->game = game;
    player->no = no;
    player->charNo = GwPlayerConf[player->no].charNo;
    player->hit = 0;
    player->unk6C = 0;
    player->spawned = 0;
    fn_1_4B34(&player->com, player);
    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = no;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = NULL;
    param.correctHook = fn_1_4A6C;
    param.correctHookParam = (int)player;
    player->mg = lbl_1_bss_10[no] = MgPlayerCreate(no, &param, 2, cam->cameraBit, -0x1D, NULL);
    player->mdl = player->mg->actor->mdlId;
    player->pos = &Hu3DData[player->mdl].pos;
    player->rot = &Hu3DData[player->mdl].rot;
    player->actorPos = &player->mg->actor->pos;
    player->actorRot = &player->mg->actor->rotY;
    player->state = 0;
    player->mg->actor->velY = 0.0f;
    player->pos->x = 0.0f;
    player->pos->y = 0.0f;
    player->pos->z = player->actorPos->z = 360.0f - 200.0f * no;
    player->rot->y = *player->actorRot = -90.0f;
    MgActorPosSetRaw(player->mg->actor, player->pos);
    for (i = 0; i < 12; i++) {
        player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_E0[i]);
    }
    Hu3DModelShadowReset(player->mdl);
    MgPlayerVibrateCreate(player->mg);
    player->mdlSub = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_110[player->charNo], 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, gameCopy->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 0x40000002);
    Hu3DModelAttrSet(mdl, 1);
    fn_1_48E0(player, 0, 0);
}

void fn_1_2F14(M763Player *player)
{
    Hu3DModelKill(player->mdlSub);
    fn_1_4C24(&player->com);
    memset(player, 0, sizeof(M763Player));
}

s32 fn_1_2F5C(M763Player *player)
{
    extern void Hu3D3Dto2D(); // MATCH HACK
    M763Work *game = player->game;
    M763Stage *stage = &game->stageInfo;
    M763Cam *cam = &game->cam;
    M763Obj *obj = &stage->obj;
    M763Com *com = &player->com;
    M763Player *other;
    M763Player *nearest;
    s32 i;
    s32 attr;
    f32 dist;
    f32 pan;
    f32 t;
    f32 diff;
    f32 x;
    f32 best;
    Vec d;
    Vec scr;

    Hu3D3Dto2D(player->pos, cam->cameraBit, &scr);
    pan = 2.0f * (scr.x / 576.0f - 0.5f);
    pan = M763CLAMP(pan, -1.0f, 1.0f);
    {
        f32 vol = 64.0f + 16.0f * pan;

        CharModelVoicePanSet(player->charNo, vol);
    }
    nearest = NULL;
    best = 1e9f;
    for (i = 0; i < 4; i++) {
        other = &game->player[i];
        if (other != player && other->hit == 0 && player->hit == 0) {
            PSVECSubtract(other->pos, player->pos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            dist = (dist < 0.0f) ? 0.0f : dist;
            if (dist < best) {
                best = dist;
                nearest = other;
            }
        }
    }
    player->near = nearest;
    player->nearDist = nearest ? best : 0.0f;
    if (com->iscom != 0 && player->hit == 0) {
        fn_1_4C54(com);
        MgPlayerPadSet(player->mg, com->stkX, com->stkY, com->btnDown, com->btn);
    }
    switch (player->state) {
    case 0:
        if (player->actorPos->y < -120.0f) {
            player->unk08 = 0;
            player->state = 10;
            player->unk0C = 0;
            player->mode = 0;
        } else if (player->actorPos->x >= 16500.0f) {
            if (player->actorPos->y <= 50.0f && player->hit == 0 && player->mg->mode == 0) {
                fn_1_48E0(player, 0, 2);
                Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DModelAttrReset(player->mdl, 1);
                player->pos->y = player->actorPos->y = 0.0f;
                player->goal = 1;
                player->unk08 = 0;
                player->state = 60;
                player->unk0C = 0;
                player->mode = 0;
            }
        }
        break;
    case 10:
        if (fn_1_4510(player)) {
            player->state = 50;
            player->unk08 = 0;
        }
        break;
    case 20:
        if (fn_1_4644(player)) {
            player->state = 50;
            player->unk08 = 0;
        }
        break;
    case 30:
        if (fn_1_3AB0(player)) {
            player->state = 50;
            player->unk08 = 0;
        }
        break;
    case 40:
        if (fn_1_3D24(player)) {
            player->state = 0;
            player->unk08 = 0;
        }
        break;
    case 50:
        MgPlayerVibrateKill(player->mg);
        player->state++;
        player->unk08 = 0;
        break;
    case 51:
        break;
    case 60:
        if (player->pos->x < 17500.0f) {
            player->pos->x += 10.0f;
            diff = M763ANGLE(90.0f - player->rot->y);
            if (M763ABS(diff) > 5.0f) {
                player->rot->y += (diff < 0.0f) ? -5.0f : 5.0f;
            } else {
                player->rot->y = 90.0f;
            }
        }
        break;
    case 70:
        break;
    }
    if (player->unk6C == 0 || player->hit != 0) {
        MgPlayerPadSet(player->mg, 0, 0, 0, 0);
    }
    if (player->spawned == 0 && player->motNo != player->motNoNext && Hu3DMotionShiftIDGet(player->mdl) < 0) {
        f32 shift = 4.0f;

        player->motNo = player->motNoNext;
        Hu3DModelAttrReset(player->mdl, 0x40000001);
        if (player->unk48 != 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(player->mdl, player->mot[player->motNo], 0.0f, shift, attr);
    }
    if (M763ABS(player->actorPos->z) > 400.0f) {
        player->actorPos->z = 400.0f * ((player->actorPos->z < 0.0f) ? -1.0f : 1.0f);
    }
    if (player->actorPos->y < -9999.99f) {
        player->actorPos->z = 0.0f;
        player->actorPos->y = 1000.0f;
        player->mg->actor->velY = 0.0f;
        player->com.unk0C = player->com.unk14 = 0;
    }
    if (player->goal == 0) {
        if (player->actorPos->x < -660.0f + stage->camX) {
            player->actorPos->x = -660.0f + stage->camX;
        } else if (player->actorPos->x > 660.0f + stage->camX) {
            player->actorPos->x = 660.0f + stage->camX;
        }
        if (player->pos->x < -660.0f + stage->camX) {
            player->pos->x = -660.0f + stage->camX;
        } else if (player->pos->x > 660.0f + stage->camX) {
            player->pos->x = 660.0f + stage->camX;
        }
        t = (obj->pos.x < 15840.0f) ? 0.0f : (obj->pos.x - 15840.0f) / 300.0f;
        t = M763CLAMP(t, 0.0f, 1.0f);
        x = obj->pos.x + 200.0f * t;
        if (player->actorPos->x < 340.0f + x) {
            player->actorPos->x = 340.0f + x;
        }
        if (player->pos->x < 340.0f + x) {
            player->pos->x = 340.0f + x;
        }
    }
    player->unk08++;
    return 0;
}

s32 fn_1_3AB0(M763Player *player)
{
    switch (player->mode) {
    case 0:
        omVibrate(player->no, 30, 20, 0);
        fn_1_48E0(player, 0, 11);
        Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrReset(player->mdl, 1);
        player->velY = sqrtf(1200.0f);
        player->hit = 1;
        player->mode++;
        player->unk0C = 0;
    case 1:
        player->velY -= 1.5f;
        player->pos->y += player->velY;
        player->pos->z += (player->pos->z < 0.0f) ? -20.0f : 20.0f;
        if (player->unk0C >= 120) {
            Hu3DModelShadowReset(player->mdl);
            player->motNoNext = 0;
            player->unk48 = 1;
            return 1;
        }
        break;
    }
    player->unk0C++;
    return 0;
}

s32 fn_1_3D24(M763Player *player)
{
    extern s32 CharFXPlay(); // MATCH HACK
    f32 t;
    f32 sx;
    f32 sy;
    Vec pos;

    switch (player->mode) {
    case 0:
        omVibrate(player->no, 30, 20, 0);
        CharFXPlay(player->charNo, 0x204);
        Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
        fn_1_48E0(player, 0, 0);
        fn_1_5EC(0x6CC);
        player->mode++;
        player->unk0C = 0;
    case 1:
        t = player->unk0C / 15.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        sx = 1.0f + 0.5f * t;
        sy = 0.05f + 0.95f * (1.0f - t);
        Hu3DModelScaleSet(player->mdl, sx, sy, sx);
        if (player->unk0C >= 15) {
            Hu3DMotionClusterSpeedSet(player->mdlSub, 0, 2.0f);
            Hu3DMotionClusterTimeSet(player->mdlSub, 0, 0.0f);
            Hu3DModelClusterAttrSet(player->mdlSub, 0, 0xC0000001);
            Hu3DModelClusterAttrReset(player->mdlSub, 0, 0xC0000002);
            Hu3DModelAttrReset(player->mdlSub, 1);
            Hu3DModelScaleSet(player->mdlSub, 0.0f, 1.0f, 0.0f);
            Hu3DModelScaleSet(player->mdl, 1.05f, 0.05f, 1.05f);
            Hu3DModelPosSet(player->mdlSub, player->pos->x, 10.0f + player->pos->y, player->pos->z);
            Hu3DModelRotSet(player->mdlSub, 0.0f, *player->actorRot, 0.0f);
            player->hit = 1;
            player->mode++;
            player->unk0C = 0;
        }
        break;
    case 2:
        t = player->unk0C / 4.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        Hu3DModelScaleSet(player->mdlSub, t, 1.0f, t);
        t = player->unk0C / 8.0f;
        t = 1.0f - ((t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t));
        Hu3DModelScaleSet(player->mdl, 1.05f * t, 0.05f, 1.05f * t);
        if (player->unk0C >= 15) {
            Hu3DModelAttrSet(player->mdl, 1);
            Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
            player->velY = sqrtf(150.0f);
            player->mode++;
            player->unk0C = 0;
        }
        break;
    case 3:
        player->velY -= 0.3f;
        player->pos->y += player->velY;
        player->pos->z += (player->pos->z < 0.0f) ? -10.0f : 10.0f;
        t = (f32)(player->unk0C % 90) / 90.0f;
        t = sin(M_PI * (360.0f * t) / 180.0);
        pos.x = player->pos->x + 150.0f * t;
        pos.y = player->pos->y;
        pos.z = player->pos->z;
        Hu3DModelPosSetV(player->mdlSub, &pos);
        if (player->unk0C >= 600) {
            Hu3DModelShadowReset(player->mdl);
            player->motNoNext = 0;
            player->unk48 = 1;
            return 1;
        }
        break;
    }
    player->unk0C++;
    return 0;
}

s32 fn_1_4510(M763Player *player)
{
    switch (player->mode) {
    case 0:
        omVibrate(player->no, 30, 20, 0);
        fn_1_48E0(player, 0, 7);
        Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrReset(player->mdl, 1);
        player->velY = -6.0f;
        Hu3DModelShadowReset(player->mdl);
        player->hit = 1;
        player->mode++;
        player->unk0C = 0;
    case 1:
        player->velY -= 1.5f;
        player->pos->y += player->velY;
        if (player->unk0C >= 120) {
            player->motNoNext = 0;
            player->unk48 = 1;
            return 1;
        }
        break;
    }
    player->unk0C++;
    return 0;
}

s32 fn_1_4644(M763Player *player)
{
    extern s32 CharFXPlay(); // MATCH HACK

    switch (player->mode) {
    case 0:
        omVibrate(player->no, 30, 20, 0);
        CharFXPlay(player->charNo, 0x1FE);
        fn_1_48E0(player, 0, 0);
        Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrReset(player->mdl, 1);
        player->velY = sqrtf(900.0f);
        player->hit = 1;
        player->mode++;
        player->unk0C = 0;
    case 1:
        player->velY -= 1.5f;
        player->pos->y += player->velY;
        player->pos->z += (player->pos->z < 0.0f) ? -20.0f : 20.0f;
        player->rot->y += 30.0f;
        if (player->unk0C >= 120) {
            Hu3DModelShadowReset(player->mdl);
            player->motNoNext = 0;
            player->unk48 = 1;
            return 1;
        }
        break;
    }
    player->unk0C++;
    return 0;
}

#pragma dont_inline on
void fn_1_48E0(M763Player *player, s32 spawn, s16 mot)
{
    s32 attr;

    if (spawn != 0) {
        MgPlayerPadSet(player->mg, 0, 0, 0, 0);
        MgPlayerSpawn(player->mg, player->pos);
        MgPlayerModeSet(player->mg, 0);
    } else {
        MgPlayerDespawn(player->mg);
        if (mot >= 0) {
            player->motNoNext = mot;
            player->motNo = mot;
        } else {
            player->motNo = player->motNoNext = 0;
        }
        player->unk48 = 1;
        Hu3DModelAttrReset(player->mdl, 0x40000001);
        if (player->unk48 != 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(player->mdl, player->mot[player->motNo], 0.0f, 4.0f, attr);
    }
    player->spawned = spawn;
}
#pragma dont_inline reset

void fn_1_49FC(M763Player *player, f32 angle, s32 flag)
{
    if (flag != 0) {
        MgPlayerStunSet(player->mg, 2, angle, -1);
    } else {
        MgPlayerStunSet(player->mg, 1, angle, -1);
    }
}

void fn_1_4A6C(MGACTOR *actor, int param)
{
    M763Player *player = (M763Player *)actor->correctHookParam;
    M763Work *game = player->game;
    M763Stage *stage = &game->stageInfo;
    s16 mesh = (s16)actor->colMesh;
    M763Deco *deco;
    s32 i;

    if (game->stage == 4) {
        for (i = 0; i < 5; i++) {
            deco = &stage->deco[i];
            if (deco->active != 0 && game->colMdl[mesh] == deco->mdlB && player->state == 0) {
                player->unk08 = 0;
                player->state = 20;
                player->unk0C = 0;
                player->mode = 0;
                break;
            }
        }
    }
}

void fn_1_4B34(M763Com *com, M763Player *player)
{
    memset(com, 0, sizeof(M763Com));
    com->player = player;
    com->iscom = GwPlayerConf[player->no].iscom;
    com->level = (GwPlayerConf[player->no].dif == 3) ? 0 : (GwPlayerConf[player->no].dif == 2) ? 1 : (GwPlayerConf[player->no].dif == 1) ? 2 : 3;
}

void fn_1_4C24(M763Com *com)
{
    memset(com, 0, sizeof(M763Com));
}

/* COM brain: clears the pad output, then runs the action of the current route step (com->unk0A). */
void fn_1_4C54(M763Com *com)
{
    M763Player *player = com->player;
    M763Work *game = player->game;
    M763Stage *stage = &game->stageInfo;

    com->btnDown = 0;
    com->stkX = 0;
    com->stkY = 0;
    com->btn = 0;
    com->unk18 = player->actorPos->x - stage->camX;
    com->unk18 = (com->unk18 < 0.0f) ? M763CLAMP(com->unk18 / 660.0f, -1.0f, 0.0f) : M763CLAMP(com->unk18 / 660.0f, 0.0f, 1.0f);
    switch (com->unk0A) {
    case 0:
        com->stkX = 0;
        com->stkY = 0;
        break;
    case 10:
        com->unk24 = (com->level == 0) ? 0.9f : (com->level == 1) ? 0.8f : (com->level == 3) ? 0.3f : 0.4f;
        if (player->actorPos->x >= 2325.0f && player->actorPos->x < 3675.0f) {
            com->unk24 = (com->level == 0) ? 0.9f : (com->level == 1) ? 0.9f : (com->level == 3) ? 0.6f : 0.7f;
        }
        if (fn_1_5540(com, 5250.0f)) {
            com->unk10 = 0;
            com->unk0A = 20;
            com->unk0C = com->unk14 = 0;
        }
        break;
    case 20:
        com->unk24 = (com->level == 0) ? 0.6f : (com->level == 1) ? 0.6f : (com->level == 3) ? 0.1f : 0.2f;
        if (fn_1_63AC(com, -1, stage->mdlA[5], 5775.0f)) {
            com->unk10 = 0;
            com->unk0A++;
            com->unk0C = com->unk14 = 0;
        }
        break;
    case 21:
        if (fn_1_63AC(com, stage->mdlA[5], stage->mdlA[6], 6200.0f)) {
            com->unk10 = 0;
            com->unk0A++;
            com->unk0C = com->unk14 = 0;
        }
        break;
    case 22:
        if (fn_1_63AC(com, stage->mdlA[6], stage->mdlA[7], 6625.0f)) {
            com->unk10 = 0;
            com->unk0A++;
            com->unk0C = com->unk14 = 0;
        }
        break;
    case 23:
        if (fn_1_63AC(com, stage->mdlA[7], -1, 6900.0f)) {
            com->unk10 = 0;
            com->unk0A = 30;
            com->unk0C = com->unk14 = 0;
        }
        break;
    case 30:
        com->unk24 = (com->level == 0) ? 0.9f : (com->level == 1) ? 0.9f : (com->level == 3) ? 0.4f : 0.5f;
        if (fn_1_5540(com, 8200.0f)) {
            com->unk10 = 0;
            com->unk0A = 40;
            com->unk0C = com->unk14 = 0;
        }
        break;
    case 40:
        com->unk24 = (com->level == 0) ? 1.0f : (com->level == 1) ? 0.9f : (com->level == 3) ? 0.4f : 0.6f;
        if (fn_1_6E00(com)) {
            com->unk10 = 0;
            com->unk0A = 50;
        }
        break;
    case 50:
        com->unk24 = (com->level == 0) ? 0.6f : (com->level == 1) ? 0.6f : (com->level == 3) ? 0.1f : 0.2f;
        if (player->actorPos->x < 12000.0f) {
            com->unk24 = 1.0f;
        }
        if (fn_1_8378(com, 13500.0f)) {
            com->unk10 = 0;
            com->unk0A = 60;
        }
        break;
    case 60:
        com->unk24 = (com->level == 0) ? 0.7f : (com->level == 1) ? 0.7f : (com->level == 3) ? 0.3f : 0.4f;
        if (fn_1_8D74(com, 16700.0f)) {
            com->unk10 = 0;
            com->unk0A = 10;
            com->unk0C = com->unk14 = 0;
        }
        break;
    }
    com->unk1C = com->unk18;
    com->unk10++;
}

/* COM action: run to a random point ahead (at most limitX), sidestepping the nearest player and props. */
s32 fn_1_5540(M763Com *com, f32 limitX)
{
    M763Player *player = com->player;
    M763Player *near = player->near;
    M763Work *game = player->game;
    M763Stage *stage = &game->stageInfo;
    f32 dirX;
    f32 dirZ;
    f32 dist;
    Vec d;

    dirX = dirZ = 0.0f;
    switch (com->unk0C) {
    case 0:
        com->unk20 = com->unk24;
        com->unk34 = 20.0f * ((com->level == 0) ? 0.4f : (com->level == 1) ? 0.8f : (com->level == 3) ? 1.5f : 1.0f);
        com->unk34 = (com->unk34 == 0) ? 0 : frand() % com->unk34;
        com->unk0C++;
        com->unk14 = 0;
    case 1:
        if (com->unk10 >= com->unk34) {
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 2:
        if (com->unk18 < com->unk20) {
            com->target.x = stage->camX + 660.0f * (com->unk24 + (1.0f - com->unk24) * ((f32)(frand() % 0xFFFF) / 65535.0f));
            if (com->target.x > limitX) {
                com->target.x = limitX;
            }
            com->target.y = 0.0f;
            if ((f32)(frand() % 0xFFFF) / 65535.0f < 0.5f) {
                com->target.z = player->actorPos->z;
            } else {
                com->target.z = player->actorPos->z + 200.0f * (2.0f * ((f32)(frand() % 0xFFFF) / 65535.0f) - 1.0f);
            }
            if (com->level == 1 || com->level == 0) {
                if (com->target.x >= 2325.0f && com->target.x < 3675.0f && fn_1_F3FC(&com->target, &d)) {
                    com->target.x += d.x;
                    com->target.z += d.z;
                    com->unk38 = dirX;
                    com->unk3C = dirZ;
                }
            }
            if (near) {
                if (player->nearDist < 150.0f && player->actorPos->x < near->actorPos->x) {
                    com->target.x = 100.0f + near->actorPos->x;
                    com->target.z += (near->actorPos->z < player->actorPos->z) ? 100.0f : -100.0f;
                } else if (player->nearDist < 250.0f) {
                    if (M763ABS(player->actorPos->z - player->near->actorPos->z) < 150.0f) {
                        com->target.z = player->actorPos->z + ((player->actorPos->z < player->near->actorPos->z) ? -50.0f : 50.0f);
                    }
                }
            }
            com->target.z = (com->target.z > 400.0f) ? 400.0f : ((com->target.z < -400.0f) ? -400.0f : com->target.z);
            com->unk0C = 10;
            com->unk14 = 0;
        }
        break;
    case 10:
        if (player->near && player->nearDist < 200.0f) {
            if (M763ABS(player->actorPos->z - player->near->actorPos->z) < 120.0f) {
                com->target.z = player->actorPos->z + ((player->actorPos->z < player->near->actorPos->z) ? -30.0f : 30.0f);
                com->target.z = (com->target.z > 400.0f) ? 400.0f : ((com->target.z < -400.0f) ? -400.0f : com->target.z);
            }
        }
        if (com->target.x >= 2325.0f && com->target.x < 3675.0f && fn_1_F3FC(&com->target, &d)) {
            com->target.x += d.x;
            com->target.z += d.z;
            com->target.z = (com->target.z > 400.0f) ? 400.0f : ((com->target.z < -400.0f) ? -400.0f : com->target.z);
        }
        PSVECSubtract(&com->target, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M763ABS(dist) > 0.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        if (dist < 50.0f || com->target.x < -660.0f + stage->camX || (com->unk1C >= -0.9f && com->unk18 < -0.9f)) {
            com->unk38 = dirX = 0.0f;
            com->unk3C = dirZ = 0.0f;
            com->unk0C = 0;
            com->unk14 = 0;
        }
        break;
    case 20:
        if (player->mg->mode != 1) {
            com->btnDown |= 0x100;
            com->btn |= 0x100;
        } else {
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 21:
        com->btn |= 0x100;
        PSVECSubtract(&com->target, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M763ABS(dist) > 0.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        com->unk38 = dirX;
        com->unk3C = dirZ;
        if (dist < 50.0f || player->mg->mode != 1) {
            com->unk38 = dirX = 0.0f;
            com->unk3C = dirZ = 0.0f;
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 22:
        if (player->mg->mode != 1) {
            com->unk38 = dirX = 0.0f;
            com->unk3C = dirZ = 0.0f;
            com->unk0C = 0;
            com->unk14 = 0;
        }
        break;
    }
    com->unk38 = com->unk38 + 0.1f * (dirX - com->unk38);
    com->unk3C = com->unk3C + 0.1f * (dirZ - com->unk3C);
    com->unk38 = (com->unk38 > 1.0f) ? 1.0f : ((com->unk38 < -1.0f) ? -1.0f : com->unk38);
    com->unk3C = (com->unk3C > 1.0f) ? 1.0f : ((com->unk3C < -1.0f) ? -1.0f : com->unk3C);
    com->stkX = (s8)(56.0f * com->unk38);
    com->stkY = (s8)(56.0f * -com->unk3C);
    com->unk14++;
    if (player->actorPos->x >= limitX - 55.0f) {
        com->btnDown = 0;
        com->stkX = 0;
        com->stkY = 0;
        com->btn = 0;
        com->unk38 = 0.0f;
        com->unk3C = 0.0f;
        com->unk0C = 0;
        com->unk14 = 0;
        if (player->mg->mode != 1) {
            return 1;
        }
    }
    return 0;
}

/* Closest other player within 80 units of pos (xz only), or NULL. */
M763Player *fn_1_62A4(M763Player *self, Vec *pos)
{
    M763Work *game = lbl_1_bss_0;
    M763Player *best = NULL;
    f32 bestDist = 9999.99f;
    Vec d;
    f32 dist;
    s32 i;

    for (i = 0; i < 4; i++) {
        if (self != &game->player[i]) {
            PSVECSubtract(pos, game->player[i].actorPos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (dist < 80.0f && dist < bestDist) {
                best = &game->player[i];
                bestDist = dist;
            }
        }
    }
    return best;
}

/* COM action: wait for the two moving obstacles (model motion progress) to open a gap, then run to targetX. */
s32 fn_1_63AC(M763Com *com, s16 mdlFrom, s16 mdlTo, f32 targetX)
{
    M763Player *player = com->player;
    M763Player *near = player->near;
    M763Work *game = player->game;
    M763Stage *stage = &game->stageInfo;
    f32 t1;
    f32 t2;
    f32 dist;
    f32 dirX;
    f32 dirZ;
    Vec d;

    t1 = t2 = 0.0f;
    if (mdlFrom >= 0) {
        t1 = Hu3DMotionTimeGet(mdlFrom) / Hu3DMotionMaxTimeGet(mdlFrom);
    }
    if (mdlTo >= 0) {
        t2 = Hu3DMotionTimeGet(mdlTo) / Hu3DMotionMaxTimeGet(mdlTo);
    }
    dirX = dirZ = 0.0f;
    switch (com->unk0C) {
    case 0:
        com->unk20 = com->unk24;
        com->unk0C++;
        com->unk14 = 0;
    case 1:
        if (!(com->unk18 >= com->unk20)) {
            if (mdlFrom < 0 && mdlTo >= 0) {
                if (t2 > 0.8f && t2 < 0.9f) {
                    com->unk0C = 10;
                    com->unk14 = 0;
                }
            } else if (mdlFrom >= 0 && mdlTo >= 0) {
                if (M763ABS(0.5f - t1) < 0.2f) {
                    if (M763ABS(0.8f - t2) < 0.2f) {
                        com->unk0C = 10;
                        com->unk14 = 0;
                    }
                }
            } else if (mdlFrom >= 0 && mdlTo < 0) {
                if (t1 > 0.2f && t1 < 0.7f) {
                    com->unk0C = 10;
                    com->unk14 = 0;
                }
            } else {
                return 1;
            }
        }
        break;
    case 10:
        com->unk34 = 20.0f * ((com->level == 0) ? 0.1f : (com->level == 1) ? 0.1f : (com->level == 3) ? 0.5f : 0.2f);
        com->unk34 = (com->unk34 == 0) ? 0 : frand() % com->unk34;
        com->unk0C++;
        com->unk14 = 0;
    case 11:
        if (com->unk14 >= com->unk34) {
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 12:
        if (player->mg->mode != 1) {
            com->btnDown |= 0x100;
            com->btn |= 0x100;
        } else {
            com->btn |= 0x100;
            com->target.x = targetX;
            com->target.z = player->actorPos->z;
            com->target.z = (com->target.z > 400.0f) ? 400.0f : ((com->target.z < -400.0f) ? -400.0f : com->target.z);
            if (com->level == 1 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.015f) {
                com->target.x -= 100.0f;
            } else if (com->level == 2 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.04f) {
                com->target.x -= 100.0f;
            } else if (com->level == 3 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.08f) {
                com->target.x -= 100.0f;
            }
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 13:
        com->btn |= 0x100;
        PSVECSubtract(&com->target, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M763ABS(dist) > 0.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        com->unk38 = dirX;
        com->unk3C = dirZ;
        if (dist < 50.0f || player->mg->mode != 1) {
            com->unk38 = dirX = 0.0f;
            com->unk3C = dirZ = 0.0f;
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 14:
        if (player->mg->mode != 1) {
            com->btnDown = 0;
            com->stkX = 0;
            com->stkY = 0;
            com->btn = 0;
            com->unk38 = 0.0f;
            com->unk3C = 0.0f;
            com->unk0C = 0;
            com->unk14 = 0;
            return 1;
        }
        break;
    }
    com->unk38 = com->unk38 + 0.1f * (dirX - com->unk38);
    com->unk3C = com->unk3C + 0.1f * (dirZ - com->unk3C);
    com->unk38 = (com->unk38 > 1.0f) ? 1.0f : ((com->unk38 < -1.0f) ? -1.0f : com->unk38);
    com->unk3C = (com->unk3C > 1.0f) ? 1.0f : ((com->unk3C < -1.0f) ? -1.0f : com->unk3C);
    com->stkX = (s8)(56.0f * com->unk38);
    com->stkY = (s8)(56.0f * -com->unk3C);
    com->unk14++;
    if (player->actorPos->x >= targetX) {
        com->btnDown = 0;
        com->stkX = 0;
        com->stkY = 0;
        com->btn = 0;
        com->unk38 = 0.0f;
        com->unk3C = 0.0f;
        com->unk0C = 0;
        com->unk14 = 0;
        if (player->mg->mode != 1) {
            return 1;
        }
    }
    return 0;
}

/* COM action: walk the grid of the pad field (lbl_1_data_150 holds the move per cell), then jump. */
s32 fn_1_6E00(M763Com *com)
{
    M763Player *player = com->player;
    M763Player *near = player->near;
    M763Work *game = player->game;
    M763Stage *stage = &game->stageInfo;
    M763Player *other;
    s16 gx;
    s16 gz;
    s32 i;
    s32 ok;
    f32 dist;
    f32 dirX;
    f32 dirZ;
    f32 range;
    Vec d;
    Vec target;

    player->gridX = gx = (player->actorPos->x - 8062.5f) / 187.5f;
    player->gridZ = gz = (400.0f + player->actorPos->z) / 160.0f;
    dirX = dirZ = 0.0f;
    switch (com->unk0C) {
    case 0:
        com->unk0C = 10;
        com->unk14 = 0;
    case 10:
        com->unk20 = com->unk24;
        com->unk0C++;
        com->unk14 = 0;
    case 11:
        if (!(com->unk18 >= com->unk20)) {
            if (gx >= 17) {
                com->unk38 = com->unk3C = 0.0f;
                com->unk0C = 30;
                com->unk14 = 0;
                break;
            }
            com->target.x = player->actorPos->x;
            com->target.z = player->actorPos->z;
            switch (lbl_1_data_150[gz][gx]) {
            case 1:
                target.x = player->actorPos->x;
                target.y = 0.0f;
                target.z = 160.0f * (gz + 1) - 320.0f;
                com->unk0C++;
                com->unk14 = 0;
                break;
            case 2:
                target.x = 8156.25f + 187.5f * (gx + 1);
                target.y = 0.0f;
                target.z = player->actorPos->z;
                com->unk0C++;
                com->unk14 = 0;
                break;
            case 3:
                target.x = player->actorPos->x;
                target.y = 0.0f;
                target.z = 160.0f * (gz - 1) - 320.0f;
                com->unk0C++;
                com->unk14 = 0;
                break;
            case 4:
                target.x = 8156.25f + 187.5f * (gx - 1);
                target.y = 0.0f;
                target.z = player->actorPos->z;
                com->unk0C++;
                com->unk14 = 0;
                break;
            case 5:
                target.x = 8156.25f + 187.5f * (gx + 2);
                target.y = 0.0f;
                target.z = player->actorPos->z;
                com->unk0C = 20;
                com->unk14 = 0;
                break;
            case 6:
                target.x = 8156.25f + 187.5f * (gx + 1);
                target.y = 0.0f;
                target.z = player->actorPos->z;
                if (fn_1_62A4(player, &target)) {
                    target.x = player->actorPos->x;
                    target.y = 0.0f;
                    target.z = 160.0f * (gz - 1) - 320.0f;
                    com->unk0C++;
                    com->unk14 = 0;
                } else {
                    target.x = 8156.25f + 187.5f * (gx + 1);
                    target.y = 0.0f;
                    target.z = player->actorPos->z;
                    com->unk0C++;
                    com->unk14 = 0;
                }
                break;
            case 7:
                target.x = 8156.25f + 187.5f * (gx - 1);
                target.y = 0.0f;
                target.z = player->actorPos->z;
                if (fn_1_62A4(player, &target)) {
                    target.x = player->actorPos->x;
                    target.y = 0.0f;
                    target.z = 160.0f * (gz - 1) - 320.0f;
                    com->unk0C++;
                    com->unk14 = 0;
                } else {
                    target.x = 8156.25f + 187.5f * (gx + 2);
                    target.y = 0.0f;
                    target.z = player->actorPos->z;
                    com->unk0C = 20;
                    com->unk14 = 0;
                }
                break;
            case 8:
                target.x = 8156.25f + 187.5f * (gx + 1);
                target.y = 0.0f;
                target.z = player->actorPos->z;
                if (fn_1_62A4(player, &target)) {
                    target.x = player->actorPos->x;
                    target.y = 0.0f;
                    target.z = 160.0f * (gz + 1) - 320.0f;
                    com->unk0C++;
                    com->unk14 = 0;
                } else {
                    target.x = 8156.25f + 187.5f * (gx + 1);
                    target.y = 0.0f;
                    target.z = player->actorPos->z;
                    com->unk0C++;
                    com->unk14 = 0;
                }
                break;
            case 9:
                target.x = 8156.25f + 187.5f * (gx - 1);
                target.y = 0.0f;
                target.z = player->actorPos->z;
                if (fn_1_62A4(player, &target)) {
                    target.x = player->actorPos->x;
                    target.y = 0.0f;
                    target.z = 160.0f * (gz + 1) - 320.0f;
                    com->unk0C++;
                    com->unk14 = 0;
                } else {
                    target.x = 8156.25f + 187.5f * (gx + 2);
                    target.y = 0.0f;
                    target.z = player->actorPos->z;
                    com->unk0C = 20;
                    com->unk14 = 0;
                }
                break;
            }
            if (fn_1_62A4(player, &target)) {
                com->unk0C = 10;
                com->unk14 = 0;
            } else {
                if (com->unk0C == 20) {
                    target.x += 50.0f;
                }
                com->target = target;
            }
        }
        break;
    case 12:
        PSVECSubtract(&com->target, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M763ABS(dist) > 0.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        range = 20.0f;
        if (near && player->nearDist < 90.0f && (player->com.unk0A != 40 || player->com.unk0C < 20)) {
            range = 100.0f;
        }
        if (dist < range) {
            com->unk0C = 10;
            com->unk14 = 0;
        }
        break;
    case 20:
        ok = 1;
        if (com->unk18 > 0.0f) {
            if (com->unk18 > 0.75f) {
                ok = 0;
            }
            if (player->mg->stunTime > 0.0f) {
                ok = 0;
            }
            for (i = 0; i < 4; i++) {
                other = &game->player[i];
                PSVECSubtract(other->actorPos, player->actorPos, &d);
                d.y = 0.0f;
                dist = PSVECMag(&d);
                if (other->com.unk0A == 40 && other->com.unk0C >= 20 && player->actorPos->x < other->actorPos->x
                    && player->gridZ == other->gridZ && other->hit == 0 && other != player) {
                    ok = 0;
                }
            }
        }
        if (ok) {
            com->unk0C++;
            com->unk14 = 0;
        } else {
            com->unk0C = 10;
            com->unk14 = 0;
        }
        break;
    case 21:
        if (player->mg->mode != 1) {
            com->btnDown |= 0x100;
            com->btn |= 0x100;
        } else {
            com->btn |= 0x100;
            com->unk0C++;
            com->unk14 = 0;
        }
        PSVECSubtract(&com->target, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M763ABS(dist) > 0.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        com->unk38 = dirX;
        com->unk3C = dirZ;
        break;
    case 22:
        com->btn |= 0x100;
        PSVECSubtract(&com->target, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M763ABS(dist) > 0.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        com->unk38 = dirX;
        com->unk3C = dirZ;
        if (40.0f + com->target.x < player->actorPos->x && player->mg->mode == 1) {
            com->target.x += 187.5f;
        } else if (dist < 20.0f || player->mg->mode != 1) {
            dirX = com->unk38 = 0.0f;
            dirZ = com->unk3C = 0.0f;
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 23:
        if (player->mg->mode != 1) {
            dirX = com->unk38 = 0.0f;
            dirZ = com->unk3C = 0.0f;
            com->unk0C = 10;
            com->unk14 = 0;
        }
        break;
    case 30:
        if (player->mg->mode != 1) {
            com->btnDown = 0;
            com->stkX = 0;
            com->stkY = 0;
            com->btn = 0;
            com->unk38 = 0.0f;
            com->unk3C = 0.0f;
            com->unk0C = 0;
            com->unk14 = 0;
            return 1;
        }
        break;
    case 40:
        break;
    }
    com->unk38 = com->unk38 + 0.4f * (dirX - com->unk38);
    com->unk3C = com->unk3C + 0.4f * (dirZ - com->unk3C);
    com->unk38 = (com->unk38 > 1.0f) ? 1.0f : ((com->unk38 < -1.0f) ? -1.0f : com->unk38);
    com->unk3C = (com->unk3C > 1.0f) ? 1.0f : ((com->unk3C < -1.0f) ? -1.0f : com->unk3C);
    com->stkX = (s8)(56.0f * com->unk38);
    com->stkY = (s8)(56.0f * -com->unk3C);
    com->unk14++;
    return 0;
}

/* COM action: run ahead like fn_1_5540, but back off while a hazard (fn_1_E9CC) is near. */
s32 fn_1_8378(M763Com *com, f32 limitX)
{
    M763Player *player = com->player;
    M763Player *near = player->near;
    M763Work *game = player->game;
    M763Stage *stage = &game->stageInfo;
    f32 dirX;
    f32 dirZ;
    f32 dist;
    Vec d;

    dirX = dirZ = 0.0f;
    switch (com->unk0C) {
    case 0:
        com->unk20 = com->unk24;
        com->unk34 = frand() % 10;
        com->unk0C++;
        com->unk14 = 0;
    case 1:
        if (com->unk10 >= com->unk34) {
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 2:
        if (com->unk18 < com->unk20) {
            com->target.x = stage->camX + 660.0f * (com->unk24 + (1.0f - com->unk24) * ((f32)(frand() % 0xFFFF) / 65535.0f));
            if (com->target.x > limitX) {
                com->target.x = limitX;
            }
            com->target.y = 0.0f;
            com->target.z = player->actorPos->z;
            com->unk0C = 10;
            com->unk14 = 0;
        }
        if (fn_1_E9CC(player->actorPos)) {
            com->unk0C = 20;
            com->unk14 = 0;
        }
        break;
    case 10:
        if (player->near && player->nearDist < 200.0f) {
            if (M763ABS(player->actorPos->z - player->near->actorPos->z) < 120.0f) {
                com->target.z = player->actorPos->z + ((player->actorPos->z < player->near->actorPos->z) ? -30.0f : 30.0f);
                com->target.z = (com->target.z > 400.0f) ? 400.0f : ((com->target.z < -400.0f) ? -400.0f : com->target.z);
            }
        }
        PSVECSubtract(&com->target, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M763ABS(dist) > 0.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        if (dist < 50.0f || com->target.x < -660.0f + stage->camX || (com->unk1C >= -0.9f && com->unk18 < -0.9f)) {
            com->unk38 = dirX = 0.0f;
            com->unk3C = dirZ = 0.0f;
            com->unk0C = 0;
            com->unk14 = 0;
        }
        if (fn_1_E9CC(player->actorPos)) {
            com->unk0C = 20;
            com->unk14 = 0;
        }
        break;
    case 20:
        com->unk38 = dirX = 0.5f;
        com->unk3C = dirZ = 0.0f;
        if (player->mg->mode != 1) {
            com->btnDown |= 0x100;
            com->btn |= 0x100;
        } else {
            com->btn |= 0x100;
            com->unk0C++;
            com->unk14 = 0;
            if (com->level == 1 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.015f) {
                com->unk38 = dirX = 0.0f;
                com->unk3C = dirZ = 0.0f;
                com->unk0C = 0;
                com->unk14 = 0;
            } else if (com->level == 2 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.04f) {
                com->unk38 = dirX = 0.0f;
                com->unk3C = dirZ = 0.0f;
                com->unk0C = 0;
                com->unk14 = 0;
            } else if (com->level == 3 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.08f) {
                com->unk38 = dirX = 0.0f;
                com->unk3C = dirZ = 0.0f;
                com->unk0C = 0;
                com->unk14 = 0;
            }
        }
        break;
    case 21:
        com->unk38 = dirX = 0.5f;
        com->unk3C = dirZ = 0.0f;
        com->btn |= 0x100;
        if (player->mg->mode != 1) {
            com->unk38 = dirX = 0.0f;
            com->unk3C = dirZ = 0.0f;
            com->unk0C = 0;
            com->unk14 = 0;
        }
        break;
    }
    com->unk38 = com->unk38 + 0.1f * (dirX - com->unk38);
    com->unk3C = com->unk3C + 0.1f * (dirZ - com->unk3C);
    com->unk38 = (com->unk38 > 1.0f) ? 1.0f : ((com->unk38 < -1.0f) ? -1.0f : com->unk38);
    com->unk3C = (com->unk3C > 1.0f) ? 1.0f : ((com->unk3C < -1.0f) ? -1.0f : com->unk3C);
    com->stkX = (s8)(56.0f * com->unk38);
    com->stkY = (s8)(56.0f * -com->unk3C);
    com->unk14++;
    if (player->actorPos->x >= limitX - 55.0f) {
        com->btnDown = 0;
        com->stkX = 0;
        com->stkY = 0;
        com->btn = 0;
        com->unk38 = 0.0f;
        com->unk3C = 0.0f;
        com->unk0C = 0;
        com->unk14 = 0;
        if (player->mg->mode != 1) {
            return 1;
        }
    }
    return 0;
}

/* COM action: run ahead like fn_1_5540, but back off while a hazard (fn_1_E250) is near. */
s32 fn_1_8D74(M763Com *com, f32 limitX)
{
    M763Player *player = com->player;
    M763Player *near = player->near;
    M763Work *game = player->game;
    M763Stage *stage = &game->stageInfo;
    f32 dirX;
    f32 dirZ;
    f32 dist;
    Vec d;

    dirX = dirZ = 0.0f;
    switch (com->unk0C) {
    case 0:
        com->unk20 = com->unk24;
        com->unk34 = frand() % 10;
        com->unk0C++;
        com->unk14 = 0;
    case 1:
        if (com->unk10 >= com->unk34) {
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 2:
        if (com->unk10 >= com->unk34) {
            com->unk0C++;
            com->unk14 = 0;
        }
        break;
    case 3:
        if (com->unk18 < com->unk20) {
            com->target.x = stage->camX + 660.0f * (com->unk24 + (1.0f - com->unk24) * ((f32)(frand() % 0xFFFF) / 65535.0f));
            if (com->target.x > limitX) {
                com->target.x = limitX;
            }
            com->target.y = 0.0f;
            com->target.z = player->actorPos->z;
            com->unk0C = 10;
            com->unk14 = 0;
        }
        if (fn_1_E250(player->actorPos)) {
            com->unk0C = 20;
            com->unk14 = 0;
        }
        break;
    case 10:
        if (player->near && player->nearDist < 200.0f) {
            if (M763ABS(player->actorPos->z - player->near->actorPos->z) < 120.0f) {
                com->target.z = player->actorPos->z + ((player->actorPos->z < player->near->actorPos->z) ? -30.0f : 30.0f);
                com->target.z = (com->target.z > 400.0f) ? 400.0f : ((com->target.z < -400.0f) ? -400.0f : com->target.z);
            }
        }
        PSVECSubtract(&com->target, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M763ABS(dist) > 0.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        if (dist < 50.0f || com->target.x < -660.0f + stage->camX || (com->unk1C >= -0.9f && com->unk18 < -0.9f)) {
            com->unk38 = dirX = 0.0f;
            com->unk3C = dirZ = 0.0f;
            com->unk0C = 0;
            com->unk14 = 0;
        }
        if (fn_1_E250(player->actorPos)) {
            com->unk0C = 20;
            com->unk14 = 0;
        }
        break;
    case 20:
        com->unk38 = dirX = -0.1f;
        com->unk3C = dirZ = 0.0f;
        if (player->mg->mode != 1) {
            com->btnDown |= 0x100;
            com->btn |= 0x100;
        } else {
            com->btn |= 0x100;
            com->unk0C++;
            com->unk14 = 0;
            if (com->level == 1 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.015f) {
                com->unk38 = dirX = 0.0f;
                com->unk3C = dirZ = 0.0f;
                com->unk0C = 0;
                com->unk14 = 0;
            } else if (com->level == 2 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.04f) {
                com->unk38 = dirX = 0.0f;
                com->unk3C = dirZ = 0.0f;
                com->unk0C = 0;
                com->unk14 = 0;
            } else if (com->level == 3 && (f32)(frand() % 0xFFFF) / 65535.0f < 0.08f) {
                com->unk38 = dirX = 0.0f;
                com->unk3C = dirZ = 0.0f;
                com->unk0C = 0;
                com->unk14 = 0;
            }
        }
        break;
    case 21:
        com->unk38 = dirX = -0.1f;
        com->unk3C = dirZ = 0.0f;
        com->btn |= 0x100;
        if (player->mg->mode != 1 || !fn_1_E250(player->actorPos)) {
            com->unk38 = dirX = 0.0f;
            com->unk3C = dirZ = 0.0f;
            com->unk0C = 0;
            com->unk14 = 0;
        }
        break;
    }
    com->unk38 = com->unk38 + 0.2f * (dirX - com->unk38);
    com->unk3C = com->unk3C + 0.2f * (dirZ - com->unk3C);
    com->unk38 = (com->unk38 > 1.0f) ? 1.0f : ((com->unk38 < -1.0f) ? -1.0f : com->unk38);
    com->unk3C = (com->unk3C > 1.0f) ? 1.0f : ((com->unk3C < -1.0f) ? -1.0f : com->unk3C);
    com->stkX = (s8)(56.0f * com->unk38);
    com->stkY = (s8)(56.0f * -com->unk3C);
    com->unk14++;
    if (player->actorPos->x >= limitX - 55.0f) {
        com->btnDown = 0;
        com->stkX = 0;
        com->stkY = 0;
        com->btn = 0;
        com->unk38 = 0.0f;
        com->unk3C = 0.0f;
        com->unk0C = 0;
        com->unk14 = 0;
        if (player->mg->mode != 1) {
            return 1;
        }
    }
    return 0;
}

void fn_1_97A8(M763Cam *cam, M763Work *game)
{
    memset(cam, 0, sizeof(M763Cam));
    cam->game = game;
    cam->cameraBit = 1;
    fn_1_98FC(cam, cam->cameraBit);
    {
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec *p = &up;

        cam->up = *p;
    }
    cam->posBase = lbl_1_data_4B8;
    cam->pos = cam->posBase;
    cam->targetBase = lbl_1_data_4C4;
    cam->target = cam->targetBase;
    cam->follow = 0.4f;
    cam->mode = 0;
    cam->unk7C = 0.0f;
    cam->unk80 = 0.0f;
    cam->unk84 = 0;
    cam->unk88 = 0;
}

void fn_1_98FC(M763Cam *cam, s32 bit)
{
    Hu3DCameraCreate(bit);
    Hu3DCameraPerspectiveSet(bit, 30.0f, 20.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(bit, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(bit, 0, 0, 640, 480);
}

void fn_1_99CC(M763Cam *cam)
{
    memset(cam, 0, sizeof(M763Cam));
}

void fn_1_99FC(M763Cam *cam)
{
    M763Work *game = cam->game;
    M763Stage *stage = &game->stageInfo;
    Vec vDelta;
    Vec vOut;
    Vec vOut2;
    Vec vTarget;
    Vec vPos;
    f32 dist;

    fn_1_9D3C(cam);
    switch (cam->mode) {
    case 0:
        cam->pos.x = lbl_1_data_4B8.x + stage->camX;
        cam->target.x = lbl_1_data_4C4.x + stage->camX;
        PSVECSubtract(&cam->pos, &cam->posBase, &vOut);
        PSVECSubtract(&cam->target, &cam->targetBase, &vOut2);
        PSVECScale(&vOut, &vOut, cam->follow);
        PSVECScale(&vOut2, &vOut2, cam->follow);
        PSVECAdd(&cam->posBase, &vOut, &cam->posBase);
        PSVECAdd(&cam->targetBase, &vOut2, &cam->targetBase);
        PSVECAdd(&cam->posBase, &cam->shakePos, &vTarget);
        PSVECAdd(&cam->targetBase, &cam->shakeTarget, &vPos);
        Hu3DCameraPosSetV(cam->cameraBit, &vTarget, &cam->up, &vPos);
        break;
    case 1:
        PSVECSubtract(&cam->pos, &cam->posBase, &vDelta);
        dist = PSVECMag(&vDelta);
        if (dist > 1.0f && cam->unk88 == 0) {
            cam->unk80 = dist / cam->follow;
        }
        if (dist <= cam->unk80) {
            cam->posBase = cam->pos;
            cam->unk88 = 0;
        } else {
            PSVECNormalize(&vDelta, &vDelta);
            PSVECScale(&vDelta, &vDelta, cam->unk80);
            PSVECAdd(&cam->posBase, &vDelta, &cam->posBase);
            cam->unk88 = 1;
        }
        PSVECSubtract(&cam->target, &cam->targetBase, &vDelta);
        dist = PSVECMag(&vDelta);
        if (dist > 1.0f && cam->unk84 == 0) {
            cam->unk7C = dist / cam->follow;
        }
        if (dist <= cam->unk7C) {
            cam->targetBase = cam->target;
            cam->unk84 = 0;
        } else {
            PSVECNormalize(&vDelta, &vDelta);
            PSVECScale(&vDelta, &vDelta, cam->unk7C);
            PSVECAdd(&cam->targetBase, &vDelta, &cam->targetBase);
            cam->unk84 = 1;
        }
        PSVECSubtract(&cam->posBase, &cam->posSm, &vOut);
        PSVECSubtract(&cam->targetBase, &cam->targetSm, &vOut2);
        PSVECScale(&vOut, &vOut, 0.2f);
        PSVECScale(&vOut2, &vOut2, 0.2f);
        PSVECAdd(&cam->posSm, &vOut, &cam->posSm);
        PSVECAdd(&cam->targetSm, &vOut2, &cam->targetSm);
        PSVECAdd(&cam->posSm, &cam->shakePos, &vTarget);
        PSVECAdd(&cam->targetSm, &cam->shakeTarget, &vPos);
        Hu3DCameraPosSetV(cam->cameraBit, &vTarget, &cam->up, &vPos);
        break;
    }
}

#pragma dont_inline on
void fn_1_9D3C(M763Cam *cam)
{
    f32 sh;

    if (cam->shakeTime != 0) {
        sh = cam->shakeAmp.x * sin(M_PI * cam->shakePhase / 180.0);
        cam->shakePhase += cam->shakeAmp.z;
        cam->shakeAmp.x *= cam->shakeAmp.y;
        if (cam->shakeType == 0 || cam->shakeType == 3) {
            cam->shakePos.x = sh;
            cam->shakeTarget.x = sh;
        } else if (cam->shakeType == 1 || cam->shakeType == 3) {
            cam->shakePos.y = sh;
            cam->shakeTarget.y = sh;
        } else if (cam->shakeType == 2 || cam->shakeType == 3) {
            cam->shakePos.z = sh;
            cam->shakeTarget.z = sh;
        }
        if (--cam->shakeTime <= 0) {
            Vec zero = { 0.0f, 0.0f, 0.0f };
            Vec *p = &zero;

            cam->shakeTarget = *p;
            cam->shakePos = cam->shakeTarget;
            cam->shakeAmp.x = cam->shakeAmp.y = cam->shakeAmp.z = cam->shakePhase = 0;
        }
    }
}
#pragma dont_inline reset

/* Starts a camera shake: sets the shake type to 1, the duration, the per-axis amplitude, and a 90 degree phase. */
#pragma dont_inline on
void fn_1_9EC8(M763Cam *cam, s32 time, f32 x, f32 y, f32 z)
{
    cam->shakeType = 1;
    cam->shakeTime = time;
    cam->shakeAmp.x = x;
    cam->shakeAmp.y = y;
    cam->shakeAmp.z = z;
    cam->shakePhase = 90.0f;
}
#pragma dont_inline reset

#define M763DBG_PRINT_BLOCK(px, py) \
    print8((px), (py), 1.5f, lbl_1_data_4D4, cam->pos.x); \
    print8((px), (py) + 12, 1.5f, lbl_1_data_4DA, cam->pos.y); \
    print8((px), (py) + 24, 1.5f, lbl_1_data_4E0, cam->pos.z); \
    print8((px), (py) + 36, 1.5f, lbl_1_data_4E6, cam->target.x); \
    print8((px), (py) + 48, 1.5f, lbl_1_data_4EC, cam->target.y); \
    print8((px), (py) + 60, 1.5f, lbl_1_data_4F2, cam->target.z); \
    print8((px), (py) + 72, 1.5f, lbl_1_data_4F8, lbl_1_data_4D0)
/* Debug free camera (not called): the pad drives camera pos/target (C stick), zoom and orbit (R + C stick),
 * and the FOV (buttons 0x800/0x400 while orbiting), then prints the values with a drop shadow. */
void fn_1_9EF4(M763Cam *cam)
{
    Vec diff;
    Vec base = cam->targetBase;
    Mtx rotY;
    Mtx rotX;
    f32 dist;
    f32 dx;
    f32 dy;
    f32 scale;

    PSVECSubtract(&cam->posBase, &cam->targetBase, &diff);
    dist = PSVECMag(&diff);
    if ((HuPadBtn[0] & 0x4000) && !(HuPadBtn[0] & 0x2000)) {
        dx = HuPadSubStkX[0] / 44.0f;
        dy = HuPadSubStkY[0] / 44.0f;
        dx *= 50.0f;
        dy *= 50.0f;
        cam->pos.x += dx;
        cam->pos.y += dy;
        cam->target.x += dx;
        cam->target.y += dy;
        cam->posBase = cam->pos;
        cam->targetBase = cam->target;
    } else if (!(HuPadBtn[0] & 0x4000) && (HuPadBtn[0] & 0x2000)) {
        dy = -(HuPadSubStkY[0] / 44.0f);
        scale = 1.0f + 0.02f * dy;
        PSVECScale(&diff, &diff, scale);
        PSVECAdd(&diff, &base, &base);
        cam->pos = base;
        cam->posBase = cam->pos;
        cam->targetBase = cam->target;
    } else if ((HuPadBtn[0] & 0x4000) && (HuPadBtn[0] & 0x2000)) {
        dx = HuPadSubStkX[0] / 44.0f;
        dy = -(HuPadSubStkY[0] / 44.0f);
        dx = (M763ABS(dx) < 0.1f) ? 0.0f : dx;
        dy = (M763ABS(dy) < 0.1f) ? 0.0f : dy;
        PSMTXRotRad(rotY, 'Y', 0.05f * dx);
        PSMTXRotRad(rotX, 'X', 0.05f * dy);
        PSMTXMultVec(rotY, &diff, &diff);
        PSMTXMultVec(rotX, &diff, &diff);
        PSVECAdd(&diff, &base, &base);
        cam->pos = base;
        cam->posBase = cam->pos;
        cam->targetBase = cam->target;
        if (HuPadBtn[0] & 0x800) {
            lbl_1_data_4D0 = (0.2f + lbl_1_data_4D0 > 90.0f) ? 90.0f
                : ((0.2f + lbl_1_data_4D0 < 0.0f) ? 0.0f : 0.2f + lbl_1_data_4D0);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_4D0, 20.0f, 50000.0f, 1.2f);
        } else if (HuPadBtn[0] & 0x400) {
            lbl_1_data_4D0 = (lbl_1_data_4D0 - 0.2f > 90.0f) ? 90.0f
                : ((lbl_1_data_4D0 - 0.2f < 0.0f) ? 0.0f : lbl_1_data_4D0 - 0.2f);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_4D0, 20.0f, 50000.0f, 1.2f);
        }
    }
    fontcolor = 0;
    M763DBG_PRINT_BLOCK(0x1BB, 0x150);
    fontcolor = 0;
    M763DBG_PRINT_BLOCK(0x1B5, 0x150);
    fontcolor = 0;
    M763DBG_PRINT_BLOCK(0x1B8, 0x152);
    fontcolor = 0;
    M763DBG_PRINT_BLOCK(0x1B8, 0x14E);
    fontcolor = 7;
    M763DBG_PRINT_BLOCK(0x1B8, 0x150);
}

void fn_1_AC40(M763Scene *scene, M763Work *game)
{
    M763Work *work = game;
    s16 mdl;
    s32 i;

    memset(scene, 0, sizeof(M763Scene));
    scene->game = game;
    scene->mdlBg = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0003, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, work->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    scene->rotY = 0.0f;
    scene->bgY = 0.0f;
    for (i = 0; i < 16; i++) {
        if (i == 0) {
            scene->mdlA[i] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0013, 0x10000000, HEAP_DATA));
        } else {
            scene->mdlA[i] = mdl = Hu3DModelLink(scene->mdlA[0]);
        }
        Hu3DModelPosSet(mdl, 255.0f + 1275.0f * (i - 1), 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, work->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrReset(mdl, 1);
    }
    for (i = 0; i < 8; i++) {
        if (i == 0) {
            scene->mdlB[i] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0014, 0x10000000, HEAP_DATA));
        } else {
            scene->mdlB[i] = mdl = Hu3DModelLink(scene->mdlB[0]);
        }
        Hu3DModelPosSet(mdl, 3600.0f * (i - 1), 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, work->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrReset(mdl, 1);
    }
    scene->mdlD[0] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0018, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 16500.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, work->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    scene->mdlD[1] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0019, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 16500.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, work->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    scene->mdlC[0] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0015, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, work->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    scene->mdlC[1] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0016, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, work->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    scene->mdlC[2] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0017, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, work->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    scene->mdl = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0000, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelCameraSet(mdl, work->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 4);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 1);
    for (i = 0; i < 7; i++) {
        scene->mot[i] = Hu3DJointMotion(mdl, HuDataSelHeapReadNum(lbl_1_data_500[i], 0x10000000, HEAP_DATA));
    }
    Hu3DMotionSet(mdl, scene->mot[0]);
    Hu3DModelAttrSet(mdl, 0x40000001);
}

void fn_1_B458(M763Scene *scene)
{
    s32 i;

    for (i = 0; i < 7; i++) {
        Hu3DMotionKill(scene->mot[i]);
    }
    Hu3DModelKill(scene->mdl);
    Hu3DModelKill(scene->mdlC[2]);
    Hu3DModelKill(scene->mdlC[1]);
    Hu3DModelKill(scene->mdlC[0]);
    Hu3DModelKill(scene->mdlD[1]);
    Hu3DModelKill(scene->mdlD[0]);
    for (i = 0; i < 8; i++) {
        Hu3DModelKill(scene->mdlB[i]);
    }
    for (i = 0; i < 16; i++) {
        Hu3DModelKill(scene->mdlA[i]);
    }
    Hu3DModelKill(scene->mdlBg);
    memset(scene, 0, sizeof(M763Scene));
}

void fn_1_B53C(M763Scene *scene)
{
    M763Work *game = scene->game;
    M763Stage *stage = &game->stageInfo;

    Hu3DModelPosSet(scene->mdlBg, stage->camX, scene->bgY, 0.0f);
    Hu3DModelRotSet(scene->mdlBg, 0.0f, scene->rotY, 0.0f);
    scene->rotY = 360.0f * (fmodf(stage->camX, 240000.0f) / 240000.0f);
}

void fn_1_B630(M763Obj *obj, M763Stage *stage)
{
    s16 mdl;
    s32 i;

    memset(obj, 0, sizeof(M763Obj));
    obj->stage = stage;
    obj->mdl0C = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D000C, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    obj->unk1C = obj->unk18 = 0.0f;
    obj->unk20 = 0.01f;
    obj->unk38 = 0;
    obj->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x8D0034, 0x10000000, HEAP_DATA));
    for (i = 0; i < 3; i++) {
        fn_1_CC0C(&obj->sub[i], obj);
    }
    for (i = 0; i < 9; i++) {
        fn_1_D8E4(&obj->req[i], obj);
    }
    obj->light = Hu3DGLightCreateV(&lbl_1_data_520, &lbl_1_data_52C, &lbl_1_data_538);
    Hu3DGLightStaticSet(obj->light, 1);
    Hu3DGLightSpotSet(obj->light, 45.0f, GX_SP_COS);
    Hu3DGLightColorSet(obj->light, 0, 0, 0, 0);
    obj->dark = 0.0f;
    obj->mdl10 = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D000E, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    obj->mdl12 = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D000F, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    obj->mdl14 = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0010, 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    obj->unk414 = 0;
    obj->unk418 = -1;
}

void fn_1_BA5C(M763Obj *obj)
{
    s32 i;

    Hu3DModelKill(obj->mdl14);
    Hu3DModelKill(obj->mdl12);
    Hu3DModelKill(obj->mdl10);
    Hu3DGLightKill(obj->light);
    for (i = 0; i < 9; i++) {
        fn_1_DB28(&obj->req[i]);
    }
    for (i = 0; i < 3; i++) {
        fn_1_CD64(&obj->sub[i]);
    }
    Hu3DModelKill(obj->mdl0C);
    memset(obj, 0, sizeof(M763Obj));
}

void fn_1_BB0C(M763Obj *obj)
{
    M763Stage *stage = obj->stage;
    M763Work *game = stage->game;
    M763Cam *cam = &game->cam;
    M763Sub *sub;
    M763Req *req;
    s32 i;
    f32 t;
    f32 scale;
    f32 x;
    Vec lightPos;
    GXColor color;

    obj->unk1C = obj->unk1C + obj->unk20 * (obj->unk18 - obj->unk1C);
    obj->unk1C = (obj->unk1C > 1.0f) ? 1.0f : ((obj->unk1C < 0.0f) ? 0.0f : obj->unk1C);
    x = -300.0f + stage->camX + -1200.0f * (1.0f - obj->unk1C);
    obj->unk34 = obj->unk34 + 0.2f * (obj->unk30 - obj->unk34);
    obj->unk30 *= 0.99f;
    obj->pos.x = x + obj->unk34;
    obj->pos.y = 0.0f;
    obj->pos.z = 0.0f;
    if (obj->pos.x >= 16140.0f) {
        obj->pos.x = 16140.0f;
        if (obj->unk414 == 0) {
            fn_1_5EC(0x6C8);
            fn_1_9EC8(cam, 10, 20.0f, 0.95f, 90.0f);
            obj->unk30 = -80.0f;
        }
        obj->unk414 = 1;
    }
    Hu3DModelPosSetV(obj->mdl0C, &obj->pos);
    t = fmodf(15300.0f + obj->pos.x, 1530.0f) / 1530.0f;
    Hu3DMotionTimeSet(obj->mdl0C, t * Hu3DMotionMaxTimeGet(obj->mdl0C));
    if (obj->unk418 < 0) {
        if (game->stage == 4 && stage->phase >= 2) {
            obj->unk418 = fn_1_5EC(0x6C6);
        }
    } else if (game->stage != 4 || obj->unk414 != 0) {
        fn_1_614(obj->unk418);
        obj->unk418 = -1;
    }
    obj->sub[0].pos = lbl_1_data_53C[0];
    obj->sub[0].pos.x += obj->pos.x;
    obj->sub[1].pos = lbl_1_data_53C[1];
    obj->sub[1].pos.x += obj->pos.x;
    obj->sub[2].pos = lbl_1_data_53C[2];
    obj->sub[2].pos.x += obj->pos.x;
    obj->hold = 0;
    for (i = 0; i < 3; i++) {
        sub = &obj->sub[i];
        sub->enable = 1;
        if (obj->unk3C == 0 && game->stage == 4 && sub->unk08 == 0 && sub->unk0C == 0 && obj->unk18 >= obj->unk1C
            && obj->unk1C > obj->unk18 - 0.1f) {
            if ((f32)(frand() % 0xFFFF) / 65535.0f > 0.4f || stage->unk0C == 3) {
                sub->unk0C = 60.0f * (1.0f + 2.0f * ((f32)(frand() % 0xFFFF) / 65535.0f));
            } else {
                sub->unk08 = 60.0f * (0.5f + 0.5f * ((f32)(frand() % 0xFFFF) / 65535.0f));
            }
        }
        if (obj->pos.x >= 15700.0f) {
            sub->unk0C = 0;
            sub->unk08 = 60;
        }
        if (obj->unk18 <= 0.0f) {
            sub->unk08 = 60;
        }
        if (sub->unk08 != 0) {
            sub->active = 0;
            sub->unk0C = 0;
            sub->unk08--;
        } else if (sub->unk0C != 0) {
            sub->unk08 = 0;
            if (sub->running == 0 && sub->active == 0) {
                sub->active = 1;
                sub->pos = obj->pos;
                sub->frame = 0;
                sub->sway = 90.0f;
            }
            sub->sway = 90.0 + 20.0 * sin(M_PI * (360.0f * ((f32)(sub->frame % 90) / 90.0f)) / 180.0);
            if (--sub->unk0C <= 0) {
                sub->active = 0;
            }
        }
        fn_1_CDBC(sub);
    }
    if (obj->wait <= 0) {
        if (obj->unk3C != 0 && game->stage == 4 && obj->unk18 >= obj->unk1C && obj->unk1C > obj->unk18 - 0.1f
            && obj->pos.x < 15700.0f) {
            if ((f32)(frand() % 0xFFFF) / 65535.0f < 0.3f) {
                fn_1_CB50(obj, 0);
                fn_1_CB50(obj, 1);
                fn_1_CB50(obj, 2);
            } else {
                switch (frand() % 3) {
                case 0:
                    fn_1_CB50(obj, 0);
                    fn_1_CB50(obj, 1);
                    break;
                case 1:
                    fn_1_CB50(obj, 1);
                    fn_1_CB50(obj, 2);
                    break;
                case 2:
                    fn_1_CB50(obj, 0);
                    fn_1_CB50(obj, 2);
                    break;
                }
            }
        }
        obj->wait = 50.0f + 20.0f * ((f32)(frand() % 0xFFFF) / 65535.0f);
    }
    obj->wait--;
    obj->reqNum = 0;
    for (i = 0; i < 9; i++) {
        req = &obj->req[i];
        if (req->busy != 0) {
            obj->reqNum++;
        }
        fn_1_DB90(req);
    }
    lightPos = obj->pos;
    lightPos.x += 245.0f;
    lightPos.y = lbl_1_data_520.y;
    Hu3DGLightPosSetV(obj->light, &lightPos, &lbl_1_data_52C);
    t = obj->hold / 60.0f;
    if (obj->unk3C != 0) {
        t += obj->reqNum / 9.0f;
    }
    t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
    obj->dark = obj->dark + 0.05f * (t - obj->dark);
    obj->dark = (obj->dark > 1.0f) ? 1.0f : ((obj->dark < 0.0f) ? 0.0f : obj->dark);
    color.r = lbl_1_data_538.r * obj->dark;
    color.g = lbl_1_data_538.g * obj->dark;
    color.b = lbl_1_data_538.b * obj->dark;
    color.a = lbl_1_data_538.a * obj->dark;
    Hu3DGLightColorSet(obj->light, color.r, color.g, color.b, color.a);
    Hu3DModelPosSet(obj->mdl10, obj->pos.x, 183.0f + obj->pos.y, obj->pos.z);
    Hu3DModelPosSet(obj->mdl12, obj->pos.x, 183.0f + obj->pos.y, obj->pos.z);
    Hu3DModelPosSet(obj->mdl14, obj->pos.x, 183.0f + obj->pos.y, obj->pos.z);
    scale = 0.98f + 0.02f * (1.0 + sin(M_PI * (360.0f * ((f32)(obj->time % 90) / 90.0f)) / 180.0));
    Hu3DModelScaleSet(obj->mdl10, 1.0f, scale, 1.0f);
    scale = 0.98f + 0.02f * (1.0 + sin(M_PI * (360.0f * ((f32)(obj->time % 80) / 80.0f)) / 180.0));
    Hu3DModelScaleSet(obj->mdl12, 1.0f, scale, 1.0f);
    scale = 0.98f + 0.02f * (1.0 + sin(M_PI * (360.0f * ((f32)(obj->time % 85) / 85.0f)) / 180.0));
    Hu3DModelScaleSet(obj->mdl14, 1.0f, scale, 1.0f);
    obj->time++;
}

/* Claims the first free request entry (busy 0) and stores value in it. */
void fn_1_CB50(M763Obj *obj, s16 value)
{
    M763Stage *stage = obj->stage;
    M763Work *game = stage->game;
    s32 i;
    M763Req *req;

    for (i = 0; i < 9; i++) {
        req = &obj->req[i];
        if (req->busy == 0) {
            req->lane = value;
            req->busy = 1;
            req->state = 0;
            req->frame = 0;
            break;
        }
    }
}

void fn_1_CBCC(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particleP->data;

    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_CC0C(M763Sub *sub, M763Obj *obj)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    HU3D_MODELID mdl;
    s32 i;
    M763Stage *stage;
    M763Obj *owner;
    M763Cam *cam;
    M763Work *game;

    owner = obj;
    stage = owner->stage;
    game = stage->game;
    cam = &game->cam;

    memset(sub, 0, sizeof(M763Sub));
    sub->owner = obj;
    sub->active = 0;
    sub->running = 0;
    sub->enable = 0;
    sub->visible = 0;
    sub->se = -1;
    sub->mdl = mdl = Hu3DParticleCreate(owner->anim, 20);
    Hu3DModelLayerSet(mdl, 4);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DParticleHookSet(mdl, fn_1_CBCC);
    Hu3DParticleBlendModeSet(mdl, 1);
    Hu3DParticleAnimModeSet(mdl, 0);
    particle = Hu3DData[mdl].hookData;
    particle->emitCnt = 0;
    particle->work = NULL;
    particle->count = 1;
    data = particle->data;
    for (i = 0; i < particle->maxCnt; i++) {
        sub->slot[i] = 0;
        data->cameraBit = cam->cameraBit;
        data->scale = 0.0f;
        data++;
    }
}

void fn_1_CD64(M763Sub *sub)
{
    M763Obj *owner = sub->owner;
    M763Stage *stage = owner->stage;
    M763Work *game = stage->game;

    memset(sub, 0, sizeof(M763Sub));
}

void fn_1_CDBC(M763Sub *sub)
{
    M763Obj *obj = sub->owner;
    M763Stage *stage = obj->stage;
    M763Work *game = stage->game;
    M763Cam *cam = &game->cam;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    Vec v;
    s32 i;
    s16 count;
    s32 started;
    s32 alpha;
    f32 t;
    s16 mdl;

    if (sub->enable != 0 && sub->visible == 0) {
        sub->visible = 1;
    } else if (sub->enable == 0 && sub->visible != 0) {
        particle = Hu3DData[sub->mdl].hookData;
        data = particle->data;
        for (i = 0; i < particle->maxCnt; data++, i++) {
            data->scale = 0.0f;
        }
        sub->visible = 0;
    }
    if (sub->visible == 0) {
        return;
    }
    if (sub->running == 0) {
        if (sub->active != 0) {
            sub->running = 1;
            if (sub->se < 0) {
                sub->se = fn_1_5EC(0x6C5);
            }
        } else {
            if (sub->se >= 0) {
                fn_1_614(sub->se);
                sub->se = -1;
            }
            return;
        }
    }
    mdl = sub->mdl;
    particle = Hu3DData[mdl].hookData;
    data = particle->data;
    started = 0;
    count = 0;
    for (i = 0; i < particle->maxCnt; data++, i++) {
        if (sub->slot[i] != 0) {
            t = (f32)sub->slot[i] / 40.0f;
            v.x = sub->pos.x + sin(M_PI * sub->phase[i] / 180.0) * (300.0f * t + 5.0f * ((f32)(frand() % 0xFFFF) / 65535.0f));
            v.y = sub->pos.y + 30.0f * ((1.0f - t) * ((1.0f - t) * (1.0f - t)));
            v.z = sub->pos.z + cos(M_PI * sub->phase[i] / 180.0) * (300.0f * t + 5.0f * ((f32)(frand() % 0xFFFF) / 65535.0f));
            v.z += 15.0f * (i % 3 - 1);
            data->cameraBit = cam->cameraBit;
            data->scale = 80.0f + 200.0f * (t * t) + 10.0f * ((f32)(frand() % 0xFFFF) / 65535.0f);
            data->scale *= 1.0f + 0.1f * (i % 5 - 2);
            data->color.r = 128.0f + 96.0f * (1.0f - t);
            data->color.g = 32.0f + 96.0f * (1.0f - t) * (1.0f - t);
            data->color.b = 32.0f + 96.0f * (1.0f - t) * (1.0f - t);
            if (t < 0.9f) {
                alpha = 255;
            } else {
                alpha = (u8)(255.0f * (1.0f - (t - 0.9f) / 0.1f));
            }
            data->color.a = alpha;
            data->pos.x = v.x;
            data->pos.y = v.y;
            data->pos.z = v.z;
            obj->hold++;
            if (sub->slot[i]++ > 40) {
                sub->phase[i] = 0.0f;
                sub->slot[i] = 0;
                data->scale = 0.0f;
            }
            count++;
        } else {
            if (sub->active != 0 && started == 0 && sub->frame % 3 == 0) {
                sub->phase[i] = sub->sway;
                sub->slot[i] = 1;
                started = 1;
            }
            data->scale = 0.0f;
        }
    }
    if (count != 0) {
        for (i = 0; i < 4; i++) {
            M763Player *player = &game->player[i];

            if (player->state == 0) {
                fn_1_D5B8(sub, player);
            }
        }
    }
    if (count == 0 && sub->active == 0 && sub->running != 0) {
        sub->running = 0;
    }
    sub->frame++;
}

/* Tests a free slot against the list of Hu3DData[self->idx] and claims it on the first hit. */
void fn_1_D5B8(M763Sub *sub, M763Player *player)
{
    M763Obj *owner = sub->owner;
    M763Stage *stage = owner->stage;
    M763Work *game = stage->game;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 i;
    f32 t;
    f32 dx;
    f32 dy;
    f32 dz;
    s16 mdl;

    if (game->stage == 4) {
        mdl = sub->mdl;
        particle = Hu3DData[mdl].hookData;
        data = particle->data;
        for (i = 0; i < particle->maxCnt; data++, i++) {
            if (sub->slot[i] != 0) {
                t = sub->slot[i] / 40.0f;
                t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
                dx = M763ABS(data->pos.x - player->pos->x);
                dy = M763ABS(data->pos.y - player->pos->y);
                dz = M763ABS(data->pos.z - player->pos->z);
                if (dx < 50.0f + 50.0f * t && dy < 150.0f && dz < 200.0f) {
                    player->unk08 = 0;
                    player->state = 30;
                    player->unk0C = 0;
                    player->mode = 0;
                    return;
                }
            }
        }
    }
}

void fn_1_D8E4(M763Req *req, M763Obj *obj)
{
    s16 mdl;
    M763Obj *owner;
    M763Stage *stage;
    M763Cam *cam;
    M763Work *game;

    owner = obj;
    stage = owner->stage;
    game = stage->game;
    cam = &game->cam;

    memset(req, 0, sizeof(M763Req));
    req->owner = obj;
    if (req == &obj->req[0]) {
        req->mdlA = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0026, 0x10000000, HEAP_DATA));
    } else {
        req->mdlA = mdl = Hu3DModelLink(obj->req[0].mdlA);
    }
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 0x40000002);
    Hu3DModelAttrSet(mdl, 1);
    if (req == &obj->req[0]) {
        req->mdlB = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0027, 0x10000000, HEAP_DATA));
    } else {
        req->mdlB = mdl = Hu3DModelLink(obj->req[0].mdlB);
    }
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 0x40000002);
    Hu3DModelAttrSet(mdl, 1);
}

void fn_1_DB28(M763Req *req)
{
    M763Obj *owner = req->owner;
    M763Stage *stage = owner->stage;
    M763Work *game = stage->game;

    Hu3DModelKill(req->mdlB);
    Hu3DModelKill(req->mdlA);
    memset(req, 0, sizeof(M763Req));
}

void fn_1_DB90(M763Req *req)
{
    M763Obj *owner = req->owner;
    M763Stage *stage = owner->stage;
    M763Work *game = stage->game;
    M763Cam *cam = &game->cam;
    M763Player *player;
    s32 i;
    f32 grow;
    f32 minY;

    if (req->busy == 0) {
        Hu3DModelAttrSet(req->mdlA, 1);
        req->state = 0;
        req->frame = 0;
        return;
    }
    switch (req->state) {
    case 0:
        Hu3DModelScaleSet(req->mdlA, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(req->mdlB, 0.0f, 0.0f, 0.0f);
        Hu3DMotionSpeedSet(req->mdlA, 0.5f);
        req->state++;
        req->frame = 0;
    case 1:
        req->pos.x = 50.0f + (owner->pos.x + lbl_1_data_53C[req->lane].x);
        req->pos.y = 40.0f + lbl_1_data_53C[req->lane].y;
        req->pos.z = lbl_1_data_53C[req->lane].z;
        grow = (f32)req->frame / 15.0f;
        Hu3DModelScaleSet(req->mdlA, 0.8f * grow, 0.8f * grow, 0.8f * grow);
        Hu3DModelAttrReset(req->mdlA, 1);
        Hu3DModelScaleSet(req->mdlB, 0.6f * grow, 0.6f * grow, 0.6f * grow);
        Hu3DModelAttrReset(req->mdlB, 1);
        if (req->frame >= 15) {
            Hu3DModelScaleSet(req->mdlA, 0.8f, 0.8f, 0.8f);
            Hu3DModelScaleSet(req->mdlB, 0.6f, 0.6f, 0.6f);
            req->state++;
            req->frame = 0;
            fn_1_5EC(0x6C7);
            fn_1_9EC8(cam, 10, 10.0f, 0.95f, 90.0f);
            fn_1_1162C(cam->cameraBit, &req->pos, 1);
            owner->unk30 = -80.0f;
        }
        break;
    case 2:
        req->pos.x += 16.0f;
        minY = lbl_1_data_53C[req->lane].y - 20.0f;
        if (req->pos.y > minY) {
            req->pos.y -= 0.5f;
        } else {
            req->pos.y = minY;
        }
        if (req->frame >= 300 || req->pos.x > 1000.0f + stage->camX) {
            req->state++;
            req->frame = 0;
        }
        break;
    case 3:
        Hu3DModelAttrSet(req->mdlA, 1);
        Hu3DModelAttrSet(req->mdlB, 1);
        req->state = 0;
        req->frame = 0;
        req->busy = 0;
        break;
    }
    for (i = 0; i < 4; i++) {
        player = &game->player[i];
        if (player->state == 0) {
            fn_1_E040(req, player);
        }
    }
    Hu3DModelPosSetV(req->mdlA, &req->pos);
    Hu3DModelRotSetV(req->mdlA, &req->rot);
    Hu3DModelPosSet(req->mdlB, req->pos.x, 1.0f, req->pos.z);
    Hu3DModelRotSetV(req->mdlB, &req->rot);
    req->frame++;
}

void fn_1_E040(M763Req *req, M763Player *player)
{
    M763Obj *owner = req->owner;
    M763Stage *stage = owner->stage;
    M763Work *game = stage->game;
    f32 dx;
    f32 dy;
    f32 dz;

    if (game->stage == 4) {
        dx = M763ABS(req->pos.x - player->pos->x);
        dy = M763ABS(40.0f - player->pos->y);
        dz = M763ABS(req->pos.z - player->pos->z);
        if (dx < 33.3f && dy < 50.0f && dz < 200.0f) {
            player->unk08 = 0;
            player->state = 30;
            player->unk0C = 0;
            player->mode = 0;
            return;
        }
    }
}

/* First claimed request at or behind pos in x, within 400 units in x and 210 in z, or NULL. */
M763Req *fn_1_E250(Vec *pos)
{
    M763Work *game = lbl_1_bss_0;
    M763Stage *stage = &game->stageInfo;
    M763Obj *obj = &stage->obj;
    s32 i;
    M763Req *req;

    for (i = 0; i < 9; i++) {
        req = &obj->req[i];
        if (req->busy != 0 && pos->x >= req->pos.x
            && ((req->pos.x - pos->x >= 0.0f) ? req->pos.x - pos->x : -(req->pos.x - pos->x)) < 400.0f
            && ((req->pos.z - pos->z >= 0.0f) ? req->pos.z - pos->z : -(req->pos.z - pos->z)) < 210.0f) {
            return req;
        }
    }
    return NULL;
}

void fn_1_E3AC(M763Deco *deco, M763Stage *stage)
{
    s16 mdlA;
    s16 mdlB;

    memset(deco, 0, sizeof(M763Deco));
    deco->stage = stage;
    if (deco == &stage->deco[0]) {
        deco->mdlA = mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0011, 0x10000000, HEAP_DATA));
    } else {
        deco->mdlA = mdlA = Hu3DModelLink(stage->deco[0].mdlA);
    }
    Hu3DModelPosSet(mdlA, 15000.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdlA, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdlA, 1);
    Hu3DModelLayerSet(mdlA, 0);
    Hu3DMotionSpeedSet(mdlA, 0.0f);
    Hu3DModelAttrSet(mdlA, 0x40000001);
    Hu3DModelAttrSet(mdlA, 1);
    if (deco == &stage->deco[0]) {
        deco->mdlB = mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D0012, 0x10000000, HEAP_DATA));
    } else {
        deco->mdlB = mdlB = Hu3DModelLink(stage->deco[0].mdlB);
    }
    Hu3DModelRotSet(mdlB, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdlB, 1);
    Hu3DModelLayerSet(mdlB, 0);
    Hu3DModelAttrSet(mdlB, 0x40000001);
    Hu3DMotionSpeedSet(mdlB, 0.0f);
    Hu3DModelAttrSet(mdlB, 0x40000001);
    Hu3DModelAttrSet(mdlB, 0x40000002);
    Hu3DModelAttrSet(mdlB, 1);
    deco->se = -1;
}

void fn_1_E5C0(M763Deco *deco)
{
    Hu3DModelKill(deco->mdlB);
    Hu3DModelKill(deco->mdlA);
    memset(deco, 0, sizeof(M763Deco));
}

/* Decoration scrolling past the camera toward -x, with its own loop SE while on screen. */
void fn_1_E608(M763Deco *deco)
{
    extern void Hu3D3Dto2D(); // MATCH HACK
    M763Stage *stage = deco->stage;
    M763Work *game = stage->game;
    M763Cam *cam = &game->cam;
    s32 i;
    M763Deco *other;
    Vec scr;

    if (deco->active == 0) {
        Hu3DModelAttrSet(deco->mdlA, 1);
        deco->state = 0;
        deco->time = 0;
        return;
    }
    switch (deco->state) {
    case 0:
        {
            Vec posInit = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            posInit.x = 1500.0f + stage->camX;
            p = &posInit;
            deco->pos = *p;
        }
        Hu3DModelAttrReset(deco->mdlA, 1);
        Hu3DMotionSpeedSet(deco->mdlA, 1.0f);
        deco->state = 10;
        deco->time = 0;
        deco->speed = 10.0f + 8.0f * ((f32)(frand() % 0xFFFF) / 65535.0f);
        break;
    case 10:
        deco->pos.x -= deco->speed;
        for (i = 0; i < 5; i++) {
            other = &stage->deco[i];
            if (other->active != 0 && deco != other && deco->pos.x > other->pos.x && deco->pos.x < 600.0f + other->pos.x) {
                deco->pos.x = 600.0f + other->pos.x;
            }
        }
        if (deco->pos.x < stage->camX - 1500.0f) {
            deco->state = 20;
            deco->time = 0;
        }
        break;
    case 20:
        Hu3DModelAttrSet(deco->mdlA, 1);
        Hu3DMotionSpeedSet(deco->mdlA, 0.0f);
        deco->active = 0;
        deco->state = 0;
        deco->time = 0;
        break;
    }
    if (deco->state == 10) {
        Hu3D3Dto2D(&deco->pos, cam->cameraBit, &scr);
        if (deco->se < 0 && game->stage == 4 && scr.x < 640.0f && scr.x > -64.0f) {
            deco->se = fn_1_5EC(0x6CB);
        }
        if (deco->se >= 0) {
            Vec scrCopy = scr;
            Vec *pScr = &scrCopy;

            fn_1_81C(deco->se, pScr, 0, 1);
            if (!(game->stage == 4 && scr.x < 640.0f && scr.x > -64.0f)) {
                fn_1_614(deco->se);
                deco->se = -1;
            }
        }
    } else if (deco->se >= 0) {
        fn_1_614(deco->se);
        deco->se = -1;
    }
    Hu3DModelPosSetV(deco->mdlA, &deco->pos);
    Hu3DModelPosSetV(deco->mdlB, &deco->pos);
    deco->time++;
}

/* First active decoration ahead of pos in x and within 300 units, or NULL. */
M763Deco *fn_1_E9CC(Vec *pos)
{
    M763Work *game = lbl_1_bss_0;
    M763Stage *stage = &game->stageInfo;
    s32 i;
    M763Deco *deco;

    for (i = 0; i < 5; i++) {
        deco = &stage->deco[i];
        if (deco->active != 0 && pos->x < deco->pos.x) {
            if (((deco->pos.x - pos->x >= 0.0f) ? deco->pos.x - pos->x : -(deco->pos.x - pos->x)) < 300.0f) {
                return deco;
            }
        }
    }
    return NULL;
}

void fn_1_EAB8(M763Prop *prop, s16 idx, M763Stage *stage)
{
    s32 i;
    s16 mdlA;
    s16 mdlB;

    memset(prop, 0, sizeof(M763Prop));
    prop->stage = stage;
    prop->idx = idx;
    prop->mdlA = mdlA = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D000A, 0x10000000, HEAP_DATA));
    Hu3DModelRotSet(mdlA, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdlA, 1);
    Hu3DModelLayerSet(mdlA, 0);
    Hu3DModelAttrSet(mdlA, 0x40000001);
    Hu3DModelAttrReset(mdlA, 1);
    Hu3DModelScaleSet(mdlA, 1.5f, 1.5f, 1.5f);
    Hu3DModelShadowReset(mdlA);
    for (i = 0; i < 3; i++) {
        prop->mot[i] = Hu3DJointMotion(mdlA, HuDataSelHeapReadNum(lbl_1_data_5A8[i], 0x10000000, HEAP_DATA));
    }
    Hu3DMotionSet(mdlA, prop->mot[1]);
    Hu3DModelAttrSet(mdlA, 0x40000001);
    prop->mdlB = mdlB = Hu3DModelCreate(HuDataSelHeapReadNum(0x8D000B, 0x10000000, HEAP_DATA));
    Hu3DModelRotSet(mdlB, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdlB, 1);
    Hu3DModelLayerSet(mdlB, 0);
    Hu3DModelAttrSet(mdlB, 0x40000001);
    Hu3DMotionSpeedSet(mdlB, 1.0f);
    Hu3DModelScaleSet(mdlB, 1.5f, 1.5f, 1.5f);
    Hu3DModelAttrSet(mdlB, 0x40000001);
    Hu3DModelAttrReset(mdlB, 0x40000002);
    Hu3DModelAttrSet(mdlB, 1);
    prop->pos.x = lbl_1_data_560[idx].x;
    prop->pos.y = 450.0f;
    prop->pos.z = lbl_1_data_560[idx].z;
    Hu3DModelPosSetV(mdlA, &prop->pos);
    Hu3DModelPosSetV(mdlB, &prop->pos);
}

void fn_1_ED68(M763Prop *prop)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        Hu3DMotionKill(prop->mot[i]);
    }
    Hu3DModelKill(prop->mdlB);
    Hu3DModelKill(prop->mdlA);
    memset(prop, 0, sizeof(M763Prop));
}

/* Prop that waits, drops onto the track (shake, particles, SE), then rises again. */
void fn_1_EDDC(M763Prop *prop)
{
    extern void Hu3D3Dto2D(); // MATCH HACK
    M763Stage *stage = prop->stage;
    M763Work *game = stage->game;
    M763Cam *cam = &game->cam;
    f32 t;
    Vec p;
    Vec scr;
    Vec scrCopy;
    s32 se;
    Vec *pScr;
    s32 i;
    M763Player *player;

    switch (prop->state) {
    case 0:
        prop->state = 10;
        prop->time = 0;
        if (prop->idx == 1 || prop->idx == 5) {
            prop->time = 60;
        } else if (prop->idx == 2 || prop->idx == 4) {
            prop->time = 30;
        } else {
            prop->pos.y = 0.0f;
            prop->state = 30;
        }
    case 10:
        prop->wait = 30.0f * ((f32)(frand() % 0xFFFF) / 65535.0f);
        prop->state++;
        prop->time = 0;
        break;
    case 11:
        if (prop->time >= prop->wait) {
            prop->state++;
            prop->time = 0;
        }
        break;
    case 12:
        if (prop->time == 1) {
            Hu3DMotionSpeedSet(prop->mdlA, 1.0f);
            Hu3DMotionShiftSet(prop->mdlA, prop->mot[2], 0.0f, 4.0f, 0);
        }
        if (prop->time >= 60) {
            Hu3DMotionSpeedSet(prop->mdlA, 0.0f);
            prop->state = 20;
            prop->time = 0;
        }
        break;
    case 20:
        t = prop->time / 30.0f;
        t *= t;
        prop->pos.y = 450.0f - 450.0f * t;
        if (prop->time >= 30) {
            if (game->stage == 4) {
                p = prop->pos;
                p.y = 40.0f;
                fn_1_1162C(cam->cameraBit, &p, 0);
                fn_1_9EC8(cam, 10, 10.0f, 0.95f, 90.0f);
                Hu3D3Dto2D(&prop->pos, cam->cameraBit, &scr);
                se = fn_1_5EC(0x331);
                scrCopy = scr;
                pScr = &scrCopy;
                fn_1_81C(se, pScr, 0, 1);
            }
            Hu3DMotionSpeedSet(prop->mdlA, 1.0f);
            Hu3DMotionShiftSet(prop->mdlA, prop->mot[0], 0.0f, 4.0f, 0x40000001);
            prop->state = 30;
            prop->time = 0;
        }
        break;
    case 30:
        if (prop->time > 30) {
            Hu3DMotionShiftSet(prop->mdlA, prop->mot[1], 0.0f, 4.0f, 0x40000001);
            prop->state++;
            prop->time = 0;
        }
        break;
    case 31:
        t = prop->time / 60.0f;
        prop->pos.y = 450.0f * t;
        if (prop->time >= 60) {
            prop->state = 10;
            prop->time = 0;
        }
        break;
    }
    Hu3DModelPosSetV(prop->mdlA, &prop->pos);
    Hu3DModelPosSetV(prop->mdlB, &prop->pos);
    for (i = 0; i < 4; i++) {
        player = &game->player[i];
        if (player->state == 0) {
            fn_1_F284(prop, player);
        }
    }
    prop->time++;
}

/* Squash test: a dropping prop (state 20, y <= 150) above the player and within 115 x 110 of it puts the player into state 40. */
void fn_1_F284(M763Prop *prop, M763Player *player)
{
    f32 dx;
    f32 dz;

    if (prop->state == 20 && !(prop->pos.y > 150.0f) && !(player->pos->y > prop->pos.y)) {
        dx = M763ABS(prop->pos.x - player->pos->x);
        dz = M763ABS(prop->pos.z - player->pos->z);
        if (dx < 115.0f && dz < 110.0f) {
            player->unk08 = 0;
            player->state = 40;
            player->unk0C = 0;
            player->mode = 0;
            return;
        }
    }
}

/* Prop whose pad (115 x 110 around its position) contains pos, or NULL. out gets the push-out
 * offset from pos to the pad edge (x always toward +x, z toward the nearer side). */
M763Prop *fn_1_F3FC(Vec *pos, Vec *out)
{
    M763Work *game = lbl_1_bss_0;
    M763Stage *stage = &game->stageInfo;
    s32 i;
    M763Prop *prop;
    f32 dx;
    f32 dz;

    for (i = 0; i < 6; i++) {
        prop = &stage->prop[i];
        dx = M763ABS(prop->pos.x - pos->x);
        dz = M763ABS(prop->pos.z - pos->z);
        if (dx < 115.0f && dz < 110.0f) {
            out->x = M763ABS(80.0f + (115.0f + prop->pos.x) - pos->x);
            out->y = 0.0f;
            out->z = (prop->pos.z < pos->z) ? 80.0f + (110.0f + prop->pos.z) - pos->z : prop->pos.z - 110.0f - 80.0f - pos->z;
            return prop;
        }
    }
    return NULL;
}

/* Intro setup (MgSeq init): shows the off-track scene at x = -2000 (scene->mdlC, scene->mdl), sets the
 * intro camera, hides the players at y = 1500 for fn_1_FB8C to drop in, and starts the ambient SE. */
void fn_1_F6A4(M763Work *game)
{
    M763Scene *scene = &game->scene;
    M763Stage *stage = &game->stageInfo;
    M763Cam *cam = &game->cam;
    M763Obj *obj = &stage->obj;
    M763Player *p;
    Vec shPos;
    Vec shTgt;
    Vec shUp;
    s32 i;

    Hu3DModelPosSet(scene->mdlC[0], -2000.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(scene->mdlC[0], 1);
    Hu3DModelPosSet(scene->mdlC[1], -3000.0f, 500.0f, 0.0f);
    Hu3DModelScaleSet(scene->mdlC[1], 0.75f, 0.75f, 0.75f);
    Hu3DModelAttrReset(scene->mdlC[1], 1);
    Hu3DModelPosSet(scene->mdlC[2], -2000.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(scene->mdlC[2], 1);
    Hu3DMotionSet(scene->mdl, scene->mot[5]);
    Hu3DModelPosSet(scene->mdl, -2000.0f, 355.0f, 0.0f);
    Hu3DModelRotSet(scene->mdl, 0.0f, 90.0f, 0.0f);
    Hu3DModelAttrReset(scene->mdl, 1);
    scene->bgY = 5500.0f;
    cam->pos = cam->posBase = cam->posSm = (Vec){ -945.0f, 823.0f, 0.0f };
    cam->target = cam->targetBase = cam->targetSm = (Vec){ -2000.0f, 823.0f, 0.0f };
    cam->pos = (Vec){ -745.0f, 542.0f, 0.0f };
    cam->target = (Vec){ -2000.0f, 423.0f, 0.0f };
    cam->follow = 40.0f;
    cam->mode = 1;
    Hu3DCameraPerspectiveSet(cam->cameraBit, 30.0f, 20.0f, 50000.0f, 1.2f);
    obj->unk18 = obj->unk1C = 0.7f;
    fn_1_15D4(game, 0);
    for (i = 0; i < 4; i++) {
        p = &game->player[i];
        fn_1_48E0(p, 0, 0);
        p->pos->x = p->actorPos->x = 200.0f;
        p->pos->y = 1500.0f;
        p->velY = 0.0f;
        p->rot->y = *p->actorRot = -90.0f;
        Hu3DModelAttrSet(p->mdl, 1);
    }
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DModelShadowMapSet(scene->mdlC[0]);
    Hu3DModelShadowSet(scene->mdl);
    shPos = (Vec){ -1500.0f, 10000.0f, 200.0f };
    shTgt = (Vec){ -1500.0f, 100.0f, 0.0f };
    shUp = (Vec){ 0.0f, 1.0f, 0.0f };
    Hu3DShadowPosSet(&shPos, &shUp, &shTgt);
    if (game->se < 0) {
        game->se = fn_1_5EC(0x6CD);
    }
}

/* Intro: players drop in on the off-track scene, then the view switches to the track. Returns 1 when done. */
s32 fn_1_FB8C(M763Work *game)
{
    M763Scene *scene = &game->scene;
    M763Stage *stage = &game->stageInfo;
    M763Cam *cam = &game->cam;
    M763Obj *obj = &stage->obj;
    M763Player *player;
    s32 i;
    f32 t;
    Vec shPos;
    Vec shTgt;
    Vec shUp;

    switch (game->step) {
    case 0:
        if (game->cnt == 40) {
            lbl_1_bss_20 = 0.0f;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (game->cnt == 1) {
            Hu3DMotionShiftSet(scene->mdl, scene->mot[6], 0.0f, 4.0f, 0);
        } else if (game->cnt == 20) {
            fn_1_5EC(0x34F);
        } else if (game->cnt >= 30) {
            cam->mode = 1;
            cam->follow = 50.0f;
            {
                Vec posInit = { 5860.0f, 1300.0f, 0.0f };
                Vec *p = &posInit;
                cam->pos = *p;
            }
            {
                Vec targetInit = { -570.0f, 150.0f, 0.0f };
                Vec *p = &targetInit;
                cam->target = *p;
            }
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (game->cnt >= 40) {
            Hu3DMotionShiftSet(scene->mdl, scene->mot[5], 0.0f, 20.0f, 0x40000001);
            cam->unk88 = 0;
            cam->unk84 = 0;
            {
                Vec posInit = { 100.0f, 7290.0f, 12560.0f };
                Vec *p = &posInit;
                cam->pos = *p;
            }
            {
                Vec targetInit = { 0.0f, 0.0f, 0.0f };
                Vec *p = &targetInit;
                cam->target = *p;
            }
            cam->follow = 80.0f;
            lbl_1_bss_24[0] = lbl_1_bss_24[1] = lbl_1_bss_24[2] = lbl_1_bss_24[3] = 0;
            for (i = 0; i < 4; i++) {
                player = &game->player[i];
                Hu3DModelShadowSet(player->mdl);
            }
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        t = game->cnt / 60.0f;
        t = (t > 1.0f) ? 1.0 : ((t < 0.0) ? 0.0 : t);
        scene->bgY = 5500.0f - 5750.0f * t;
        if (game->cnt == 20) {
            Hu3DModelShadowMapReset(scene->mdlC[0]);
            Hu3DModelShadowReset(scene->mdl);
            {
                Vec posInit = { 0.0f, 20000.0f, 100.0f };
                Vec *p = &posInit;
                shPos = *p;
            }
            {
                Vec tgtInit = { 0.0f, 0.0f, 0.0f };
                Vec *p = &tgtInit;
                shTgt = *p;
            }
            {
                Vec upInit = { 0.0f, 1.0f, 0.0f };
                Vec *p = &upInit;
                shUp = *p;
            }
            Hu3DShadowPosSet(&shPos, &shUp, &shTgt);
            Hu3DShadowTPLvlSet(0.0f);
        } else if (game->cnt >= 30) {
            t = (game->cnt - 30) / 30.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            HuSprTPLvlSet(game->sprGrp, 0, 0.4f * t);
        }
        for (i = 0; i < 4; i++) {
            player = &game->player[i];
            if (game->cnt == 60) {
                Hu3DModelAttrReset(player->mdl, 1);
                fn_1_48E0(player, 0, 7);
            } else if (game->cnt > 60) {
                player->velY -= 0.75f;
                player->pos->y += player->velY;
                if (player->no == 0) {
                    t = (player->pos->y > 800.0f) ? 1.0f : player->pos->y / 800.0f;
                    t = 1.0f - M763CLAMP(t, 0.0f, 1.0f);
                    Hu3DShadowTPLvlSet(0.5f * t);
                }
                if (lbl_1_bss_24[i] == 0) {
                    if (player->pos->y <= 0.0f) {
                        Hu3DShadowTPLvlSet(0.5f);
                        player->pos->y = 0.0f;
                        player->motNoNext = 3;
                        player->unk48 = 0;
                        lbl_1_bss_24[i] = 1;
                        omVibrate(player->no, 30, 7, 3);
                        fn_1_9EC8(cam, 10, 10.0f, 0.95f, 90.0f);
                    }
                }
            }
        }
        if (lbl_1_bss_24[0] != 0 && lbl_1_bss_24[1] != 0 && lbl_1_bss_24[2] != 0 && lbl_1_bss_24[3] != 0) {
            lbl_1_bss_24[0] = lbl_1_bss_24[1] = lbl_1_bss_24[2] = lbl_1_bss_24[3] = 0;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
        for (i = 0; i < 4; i++) {
            player = &game->player[i];
            if (game->cnt == 15) {
                player->motNoNext = 4;
                player->unk48 = 1;
            } else if (game->cnt == 90) {
                player->motNoNext = 5;
                player->unk48 = 0;
            } else if (game->cnt == 120) {
                player->motNoNext = 0;
                player->unk48 = 1;
            } else if (game->cnt == 140) {
                player->motNoNext = 6;
                player->unk48 = 0;
            } else if (game->cnt >= 185 && game->cnt < 215) {
                player->motNoNext = 2;
                player->unk48 = 0;
                t = (game->cnt - 185) / 30.0f;
                player->rot->y = *player->actorRot = -90.0f + 180.0f * t;
            } else if (game->cnt >= 215) {
                player->motNoNext = 0;
                player->unk48 = 1;
            }
        }
        if (game->cnt == 120) {
            obj->sub[0].unk0C = obj->sub[1].unk0C = obj->sub[2].unk0C = 60;
        } else if (game->cnt >= 215) {
            for (i = 0; i < 6; i++) {
                Hu3DModelShadowSet(stage->prop[i].mdlA);
            }
            fn_1_15D4(game, 1);
            cam->mode = 0;
            cam->follow = 0.4f;
            return 1;
        }
        break;
    }
    if (game->step >= 2) {
        lbl_1_bss_20 = (0.01f + lbl_1_bss_20 > 1.0f) ? 1.0f : ((0.01f + lbl_1_bss_20 < 0.0f) ? 0.0f : 0.01f + lbl_1_bss_20);
        t = 1.0f - lbl_1_bss_20;
        t *= t;
        Hu3DCameraPerspectiveSet(cam->cameraBit, 5.0f + 25.0f * t, 20.0f, 50000.0f, 1.2f);
    }
    game->cnt++;
    return 0;
}

void fn_1_10734(M763Work *game)
{
    M763Scene *scene = &game->scene;
    M763Stage *stage = &game->stageInfo;
    M763Cam *cam = &game->cam;
    M763Obj *obj = &stage->obj;
    s32 i;

    lbl_1_data_638[0] = lbl_1_data_638[1] = lbl_1_data_638[2] = lbl_1_data_638[3] = 0;
    lbl_1_bss_38[0] = 0;
    for (i = 0; i < 4; i++) {
        M763Player *player = &game->player[i];

        if (player->goal != 0) {
            lbl_1_data_638[lbl_1_bss_38[0]] = player;
            lbl_1_bss_38[0]++;
        }
    }
    game->step = 0;
    game->cnt = 0;
}

s32 fn_1_10830(M763Work *game)
{
    if (lbl_1_bss_38[0] != 0) {
        return fn_1_10880(game);
    } else {
        return fn_1_10A94(game);
    }
}

s32 fn_1_10880(M763Work *game)
{
    M763Scene *scene = &game->scene;
    M763Stage *stage = &game->stageInfo;
    M763Cam *cam = &game->cam;
    M763Obj *obj = &stage->obj;
    s32 i;

    switch (game->step) {
    case 0:
        if (game->cnt > 60) {
            WipeColorSet(0, 0, 0);
            WipeCreate(2, 0, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (WipeCheckEnd() == 0) {
            fn_1_10CA8(game);
            WipeCreate(1, 0, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (WipeCheckEnd() == 0) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        for (i = 0; i < lbl_1_bss_38[0]; i++) {
            lbl_1_data_638[i]->motNoNext = 8;
            lbl_1_data_638[i]->unk48 = 0;
        }
        Hu3DMotionShiftSet(scene->mdl, scene->mot[4], 0.0f, 4.0f, 0);
        fn_1_7C4(0x68);
        game->step++;
        game->cnt = 0;
        break;
    case 4:
        if (game->cnt >= 240) {
            if (game->se >= 0) {
                fn_1_614(game->se);
                game->se = -1;
            }
            return 1;
        }
        break;
    }
    game->cnt++;
    return 0;
}

s32 fn_1_10A94(M763Work *game)
{
    M763Scene *scene = &game->scene;
    M763Stage *stage = &game->stageInfo;
    M763Cam *cam = &game->cam;
    M763Obj *obj = &stage->obj;

    switch (game->step) {
    case 0:
        if (game->cnt > 60) {
            WipeColorSet(0, 0, 0);
            WipeCreate(2, 0, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (WipeCheckEnd() == 0) {
            fn_1_10CA8(game);
            WipeCreate(1, 0, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (WipeCheckEnd() == 0) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        Hu3DMotionShiftSet(scene->mdl, scene->mot[3], 0.0f, 4.0f, 0);
        fn_1_7C4(0x69);
        game->step++;
        game->cnt = 0;
        break;
    case 4:
        if (game->cnt == 3) {
            fn_1_5EC(0x34D);
        } else if (game->cnt >= 175) {
            WipeCreate(2, 0x89, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 5:
        if (WipeCheckEnd() == 0) {
            if (game->se >= 0) {
                fn_1_614(game->se);
                game->se = -1;
            }
            MgSeqModeSet(MGSEQ_MODE_CLOSE);
            return 1;
        }
        break;
    }
    game->cnt++;
    return 0;
}

void fn_1_10CA8(M763Work *game)
{
    M763Scene *scene = &game->scene;
    M763Stage *stage = &game->stageInfo;
    M763Cam *cam = &game->cam;
    M763Obj *obj = &stage->obj;
    M763Player *p;
    Vec shPos1;
    Vec shTgt1;
    Vec shUp1;
    Vec shPos2;
    Vec shTgt2;
    Vec shUp2;
    s32 i;
    s32 j;

    Hu3DModelPosSet(scene->mdl, -1700.0f, 355.0f, 0.0f);
    Hu3DModelRotSet(scene->mdl, 0.0f, 90.0f, 0.0f);
    Hu3DMotionSet(scene->mdl, scene->mot[0]);
    stage->phase = 0;
    stage->phaseTime = 0;
    stage->camX = 0.0f;
    Hu3DShadowTPLvlSet(0.5f);
    obj->unk18 = obj->unk1C = 1.0f;
    Hu3DModelAttrSet(obj->mdl0C, 1);
    Hu3DModelAttrSet(obj->mdl10, 1);
    Hu3DModelAttrSet(obj->mdl12, 1);
    Hu3DModelAttrSet(obj->mdl14, 1);
    fn_1_15D4(game, 0);
    if (lbl_1_bss_38[0] != 0) {
        for (i = 0, j = 0; i < 4; i++) {
            p = &game->player[i];
            fn_1_48E0(p, 0, 0);
            p->state = 70;
            p->unk08 = 0;
            if (p->goal != 0) {
                Hu3DModelScaleSet(p->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DModelAttrReset(p->mdl, 1);
                p->pos->x = p->actorPos->x = -500.0f;
                p->pos->y = 0.0f;
                p->actorPos->y = 40.0f;
                p->rot->y = *p->actorRot = 90.0f;
                switch (lbl_1_bss_38[0]) {
                case 1:
                    p->pos->z = 0.0f;
                    break;
                case 2:
                    p->pos->z = p->actorPos->z = 100.0f - 200.0f * j;
                    break;
                case 3:
                    p->pos->z = p->actorPos->z = 200.0f - 200.0f * j;
                    break;
                case 4:
                    p->pos->z = p->actorPos->z = 300.0f - 200.0f * j;
                    break;
                }
                j++;
            } else {
                Hu3DModelAttrSet(p->mdl, 1);
            }
        }
        Hu3DModelShadowMapReset(scene->mdlC[0]);
        Hu3DModelShadowReset(scene->mdl);
        shPos1 = (Vec){ 0.0f, 20000.0f, 100.0f };
        shTgt1 = (Vec){ 0.0f, 0.0f, 0.0f };
        shUp1 = (Vec){ 0.0f, 1.0f, 0.0f };
        Hu3DShadowPosSet(&shPos1, &shUp1, &shTgt1);
        Hu3DShadowTPLvlSet(0.5f);
    } else {
        for (i = 0; i < 4; i++) {
            p = &game->player[i];
            fn_1_48E0(p, 0, 0);
            p->state = 70;
            p->unk08 = 0;
            Hu3DModelAttrSet(p->mdl, 1);
        }
        Hu3DModelShadowMapSet(scene->mdlC[0]);
        Hu3DModelShadowSet(scene->mdl);
        shPos2 = (Vec){ -1500.0f, 20000.0f, 100.0f };
        shTgt2 = (Vec){ -1500.0f, 350.0f, 0.0f };
        shUp2 = (Vec){ 0.0f, 1.0f, 0.0f };
        Hu3DShadowPosSet(&shPos2, &shUp2, &shTgt2);
        Hu3DShadowTPLvlSet(0.5f);
    }
    if (lbl_1_bss_38[0] != 0) {
        cam->pos = cam->posBase = cam->posSm = (Vec){ 690.0f, 315.0f, 0.0f };
        cam->target = cam->targetBase = cam->targetSm = (Vec){ -2050.0f, 162.0f, 0.0f };
    } else {
        cam->pos = cam->posBase = cam->posSm = (Vec){ -385.0f, 554.0f, 0.0f };
        cam->target = cam->targetBase = cam->targetSm = (Vec){ -2015.0f, 488.0f, 0.0f };
    }
    Hu3DCameraPerspectiveSet(cam->cameraBit, 30.0f, 20.0f, 50000.0f, 1.2f);
    cam->mode = 1;
    cam->follow = 30.0f;
    cam->shakeTime = 0;
    scene->bgY = 5500.0f;
    HuSprTPLvlSet(game->sprGrp, 0, 0.0f);
    for (i = 0; i < 4; i++) {
        p = &game->player[i];
        if (p->goal != 0) {
            s32 no = p->no;

            if (_CheckFlag(0x10010) == 0) {
                GwPlayer[no].mgCoinBonus = 10;
            }
        } else {
            s32 no = p->no;

            if (_CheckFlag(0x10010) == 0) {
                GwPlayer[no].mgCoinBonus = 0;
            }
        }
    }
}

void fn_1_11548(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_40[i] = -1;
    }
    lbl_1_bss_60 = NULL;
}

void fn_1_11598(void)
{
    s32 i;

    if (lbl_1_bss_60) {
        HuMemDirectFree(lbl_1_bss_60);
        lbl_1_bss_60 = NULL;
    }
    for (i = 0; i < 16; i++) {
        lbl_1_bss_40[i] = -1;
    }
    lbl_1_bss_60 = NULL;
}

void fn_1_1162C(s16 cameraBit, Vec *pos, s32 type)
{
    f32 speed;
    s16 i;

    if (type == 0) {
        speed = 4.5f;
        for (i = 0; i < 6; i++) {
            lbl_1_data_648.vel.x = speed * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            lbl_1_data_648.vel.y = 2.0f;
            lbl_1_data_648.vel.z = speed * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            fn_1_11CC4(cameraBit, pos->x, pos->y, pos->z, 100.0f, &lbl_1_data_648);
        }
        for (i = 0; i < 6; i++) {
            lbl_1_data_648.vel.x = speed * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            lbl_1_data_648.vel.y = 2.0f;
            lbl_1_data_648.vel.z = speed * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            fn_1_11CC4(cameraBit, pos->x, pos->y, pos->z, 90.0f, &lbl_1_data_648);
        }
    } else {
        speed = 2.5f;
        for (i = 0; i < 6; i++) {
            lbl_1_data_648.vel.x = 2.0f;
            lbl_1_data_648.vel.y = speed * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            lbl_1_data_648.vel.z = speed * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            fn_1_11CC4(cameraBit, pos->x, pos->y, pos->z, 60.0f, &lbl_1_data_648);
        }
        for (i = 0; i < 6; i++) {
            lbl_1_data_648.vel.x = 2.0f;
            lbl_1_data_648.vel.y = speed * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            lbl_1_data_648.vel.z = speed * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            fn_1_11CC4(cameraBit, pos->x, pos->y, pos->z, 50.0f, &lbl_1_data_648);
        }
    }
}

/* Spawns one particle into the first free slot of the emitter of each active camera in cameraBit.
 * Returns the slot id of the last emitter filled, or -1 when a camera has no emitter yet. */
s16 fn_1_11CC4(s16 cameraBit, f32 posX, f32 posY, f32 posZ, f32 scale, M763EffParam *param)
{
    s16 cameraNo, bit;
    s16 id;

    fn_1_11F6C();
    id = -1;
    for (cameraNo = 0, bit = (1 << 0); cameraNo < 16; cameraNo++, bit <<= 1) {
        HU3D_PARTICLE_DATA *particleDataP;
        HU3D_PARTICLE *particleP;
        s16 nextId;
        HU3D_MODEL *modelP;
        M763EffParam *effParam;
        s16 modelId;

        if (!(bit & cameraBit)) {
            continue;
        }
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        modelId = lbl_1_bss_40[cameraNo];
        if (modelId == -1) {
            return -1;
        }
        modelP = &Hu3DData[modelId];
        particleP = modelP->hookData;
        effParam = particleP->work;
        for (particleDataP = &particleP->data[particleP->emitCnt], nextId = particleP->emitCnt; nextId < particleP->maxCnt;
             nextId++, particleDataP++) {
            if (!particleDataP->scale) {
                break;
            }
        }
        if (nextId >= particleP->maxCnt) {
            for (particleDataP = &particleP->data[0], nextId = 0; nextId < particleP->maxCnt; nextId++, particleDataP++) {
                if (!particleDataP->scale) {
                    break;
                }
            }
        }
        if (nextId != particleP->maxCnt) {
            effParam[nextId] = *param;
            particleDataP->cameraBit = cameraBit;
            particleDataP->pos.x = posX;
            particleDataP->pos.y = posY;
            particleDataP->pos.z = posZ;
            particleDataP->vel = param->vel;
            particleDataP->color = param->colorBegin;
            particleDataP->scaleBase = scale;
            particleDataP->scale = scale;
            particleDataP->time = 0;
            particleDataP->parManId = -1;
            particleP->emitCnt = nextId;
            id = nextId;
        }
    }
    return id;
}

/* Effect setup: for each active camera, creates (or reuses the animation of) a 150-slot particle emitter
 * hooked to fn_1_12400, and zeroes its particle scales. Shares the one parameter table in lbl_1_bss_60. */
void fn_1_11F6C(void)
{
    ANIMDATA *anim = NULL;
    s16 cameraNo;
    HU3D_PARTICLE *particleP;

    for (cameraNo = 0; cameraNo < 16; cameraNo++) {
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        if (lbl_1_bss_40[cameraNo] != -1) {
            particleP = Hu3DData[lbl_1_bss_40[cameraNo]].hookData;
            if (particleP->anim) {
                anim = particleP->anim;
            }
        } else {
            if (!anim) {
                void *data = HuDataSelHeapReadNum(0x8D0036, 0x10000000, HEAP_DATA);
                anim = HuSprAnimRead(data);
            }
            lbl_1_bss_40[cameraNo] = Hu3DParticleCreate(anim, 150);
            Hu3DModelLayerSet(lbl_1_bss_40[cameraNo], 1);
            Hu3DParticleHookSet(lbl_1_bss_40[cameraNo], fn_1_12400);
            Hu3DModelCameraSet(lbl_1_bss_40[cameraNo], (1 << cameraNo));
            if (!lbl_1_bss_60) {
                lbl_1_bss_60 = HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M763EffParam), HU_MEMNUM_OVL);
            }
            Hu3DParticleBlendModeSet(lbl_1_bss_40[cameraNo], 0);
            {
                HU3D_PARTICLE_DATA *particleDataP;
                s16 j;

                particleP = Hu3DData[lbl_1_bss_40[cameraNo]].hookData;
                particleP->emitCnt = 0;
                particleP->work = lbl_1_bss_60;
                particleP->count = 1;
                for (particleDataP = particleP->data, j = 0; j < particleP->maxCnt; j++, particleDataP++) {
                    particleDataP->scale = 0;
                }
            }
        }
    }
}

void fn_1_121D8(void)
{
    ANIMDATA *anim = NULL;
    s16 cameraNo;

    for (cameraNo = 0; cameraNo < 16; cameraNo++) {
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        if (lbl_1_bss_40[cameraNo] != -1) {
            continue;
        }
        if (!anim) {
            void *data = HuDataSelHeapReadNum(0x8D0036, 0x10000000, HEAP_DATA);
            anim = HuSprAnimRead(data);
        }
        lbl_1_bss_40[cameraNo] = Hu3DParticleCreate(anim, 150);
        Hu3DModelLayerSet(lbl_1_bss_40[cameraNo], 1);
        Hu3DParticleHookSet(lbl_1_bss_40[cameraNo], fn_1_12400);
        Hu3DModelCameraSet(lbl_1_bss_40[cameraNo], (1 << cameraNo));
        if (!lbl_1_bss_60) {
            lbl_1_bss_60 = HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M763EffParam), HU_MEMNUM_OVL);
        }
        Hu3DParticleBlendModeSet(lbl_1_bss_40[cameraNo], 0);
        {
            HU3D_PARTICLE *particleP = Hu3DData[lbl_1_bss_40[cameraNo]].hookData;
            HU3D_PARTICLE_DATA *particleDataP;
            s16 j;

            particleP->emitCnt = 0;
            particleP->work = lbl_1_bss_60;
            particleP->count = 1;
            for (particleDataP = particleP->data, j = 0; j < particleP->maxCnt; j++, particleDataP++) {
                particleDataP->scale = 0;
            }
        }
    }
}

/* Particle update hook: integrates velocity and position, fades color and alpha, and animates scale for
 * each live particle, then flushes the particle data to memory. Same shape as the m768dll effect hook. */
void fn_1_12400(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    M763EffParam *param = particleP->work;
    HU3D_PARTICLE_DATA *particleDataP;
    s16 color;
    s16 i;

    if (particleP->count == 0) {
        for (particleDataP = &particleP->data[0], i = 0; i < particleP->maxCnt; i++, particleDataP++) {
            particleDataP->scale = 0;
        }
    }
    for (particleDataP = &particleP->data[0], i = 0; i < particleP->maxCnt; i++, particleDataP++) {
        if (!particleDataP->scale) {
            continue;
        }
        particleDataP->vel.x *= param[i].velDecay.x;
        particleDataP->vel.y *= param[i].velDecay.y;
        particleDataP->vel.z *= param[i].velDecay.z;
        PSVECAdd(&particleDataP->vel, &particleDataP->pos, &particleDataP->pos);
        particleDataP->vel.y += param[i].gravity;
        color = particleDataP->color.r + (param[i].colorWeight * (param[i].colorEnd.r - param[i].colorBegin.r));
        if (color < 0) {
            color = 0;
        } else if (color > 255) {
            color = 255;
        }
        particleDataP->color.r = color;
        color = particleDataP->color.g + (param[i].colorWeight * (param[i].colorEnd.g - param[i].colorBegin.g));
        if (color < 0) {
            color = 0;
        } else if (color > 255) {
            color = 255;
        }
        particleDataP->color.g = color;
        color = particleDataP->color.b + (param[i].colorWeight * (param[i].colorEnd.b - param[i].colorBegin.b));
        if (color < 0) {
            color = 0;
        } else if (color > 255) {
            color = 255;
        }
        particleDataP->color.b = color;
        color = particleDataP->color.a + param[i].alphaBase;
        if (color < 1) {
            particleDataP->scale = 0;
        }
        particleDataP->color.a = color;
        if (particleDataP->scale) {
            if (param[i].attr & 1) {
                particleDataP->scale = particleDataP->scaleBase * (((particleDataP->time + i) & 1) ? 1.0 : 0.5);
            } else {
                particleDataP->scale = particleDataP->scaleBase;
            }
            particleDataP->scaleBase += param[i].scaleVel;
            if (particleDataP->scaleBase <= 0.01f) {
                particleDataP->scale = 0;
            }
        }
        particleDataP->time++;
    }
    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}
