#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/data.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/hsfex.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/process.h"
#include "game/wipe.h"

/* m791: 2v2 / 4v4 team brawl on a flat 2D stage. Each slot has a fighter ("player") and a
 * controller object ("ctrl") that holds the attack/block bits the fighter reads. Work structs
 * are guesses from field use. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

/* Fighter work (bss_8[i]->data). */
typedef struct M791Player_s {
    /* 0x00 */ s8 phase;
    /* 0x01 */ s8 state; /* 0 = idle, 1..4 = walking direction */
    /* 0x02 */ s16 flags;
    /* 0x04 */ s16 grp;
    /* 0x06 */ s16 padNo;
    /* 0x08 */ s16 charNo;
    /* 0x0A */ s16 stickSel; /* 0 = main stick, 1 = sub stick */
    /* 0x0C */ s16 iscom;
    /* 0x0E */ s16 dif;
    /* 0x10 */ s16 mdl;
    /* 0x12 */ s16 mdlShadow;
    /* 0x14 */ s16 mdlFx;
    /* 0x16 */ s16 light;
    /* 0x18 */ s16 mot[7];
    /* 0x26 */ s16 unk26;
    /* 0x28 */ f32 angle;
    /* 0x2C */ f32 timer;
    /* 0x30 */ f32 aiTimer;
    /* 0x34 */ s32 no;
    /* 0x38 */ s32 partner;
    /* 0x3C */ Vec stick;
    /* 0x48 */ Vec pos;
    /* 0x54 */ Vec rot;
    /* 0x60 */ void (*func)(struct M791Player_s *player);
} M791PLAYER; /* size 0x64 */

/* Controller work (bss_28[i]->data), bits are set by the AI or the target model's actions. */
typedef struct M791Ctrl_s {
    /* 0x00 */ s8 no;
    /* 0x01 */ s8 state;
    /* 0x02 */ s8 cnt[3]; /* step counters of the three target models */
    /* 0x05 */ u8 unk5[3];
    /* 0x08 */ s32 flags;
    /* 0x0C */ s16 mdl[5];
    /* 0x16 */ s16 mot[3][8];
    /* 0x46 */ s16 unk46;
    /* 0x48 */ f32 unk48;
    /* 0x4C */ f32 unk4C;
    /* 0x50 */ Vec pos;
    /* 0x5C */ s32 unk5C[3];
    /* 0x68 */ void (*func)(struct M791Ctrl_s *ctrl);
} M791CTRL; /* size 0x6C */

/* Reaction object work (bss_48[i]->data): four feedback models shown for a second. */
typedef struct M791Aux_s {
    /* 0x00 */ s8 state;
    /* 0x02 */ s16 mdl[4];
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ f32 timer;
    /* 0x10 */ Vec pos;
    /* 0x1C */ u8 unk1C[0xC];
    /* 0x28 */ void (*func)(struct M791Aux_s *aux);
} M791AUX; /* size 0x2C */

/* Game manager work (bss_70->data). */
typedef struct M791Game_s {
    /* 0x00 */ s8 phase;
    /* 0x01 */ s8 state; /* which control is asked: 0..2 single, 3 combo, 4 rest */
    /* 0x02 */ s8 winTeam; /* grp + 1 of the winning team, -1 for a draw */
    /* 0x04 */ s16 bgm;
    /* 0x08 */ s32 round;
    /* 0x0C */ s32 level;
    /* 0x10 */ s32 special;
    /* 0x14 */ s32 flags; /* 1 = draw, 2 = free-for-all (flag 0x30005) */
    /* 0x18 */ f32 elapsed;
    /* 0x1C */ f32 limit;
} M791GAME; /* size 0x20 */

/* Camera work (bss_68->data). */
typedef struct M791Cam_s {
    /* 0x00 */ s16 idx;
    /* 0x04 */ f32 fov;
    /* 0x08 */ f32 timer;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec up;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec posStep;
    /* 0x3C */ Vec targetStep;
    /* 0x48 */ void (*func)(struct M791Cam_s *cam);
} M791CAM; /* size 0x4C */

typedef struct M791CamPos_s {
    Vec pos;
    Vec target;
} M791CAMPOS;

void SeqInit(s16 mode, s16 frame);
void SeqFadeIn(s16 mode, s16 frame);
void SeqStart(s16 mode, s16 frame);
void SeqMain(s16 mode, s16 frame);
void SeqFinish(s16 mode, s16 frame);
void SeqPreWin(s16 mode, s16 frame);
void SeqWinner(s16 mode, s16 frame);
void SeqFadeOut(s16 mode, s16 frame);
void SeqClose(s16 mode, s16 frame);
void ObjectsCreate(void);
void PlayerCreate(s32 no);
void PlayerPairInit(OMOBJ *obj);
void PlayerIdle(M791PLAYER *player);
void PlayerAttack(M791PLAYER *player);
void PlayerObjFunc(OMOBJ *obj);
void PlayerAiLevel0(M791PLAYER *player, M791CTRL *ctrl);
void PlayerAiLevel1(M791PLAYER *player, M791CTRL *ctrl);
void PlayerAiLevel2(M791PLAYER *player, M791CTRL *ctrl);
void PlayerAiLevel3(M791PLAYER *player, M791CTRL *ctrl);
void PlayerAttackCancel(M791PLAYER *player);
void PlayerStickRandom(M791PLAYER *player);
void PlayerStickFromCtrl(M791PLAYER *player, M791CTRL *ctrl);
void fn_1_46D8(M791CTRL *ctrl);
void fn_1_47AC(M791CTRL *ctrl);
void fn_1_4890(M791CTRL *ctrl);
void fn_1_4A34(M791CTRL *ctrl);
void fn_1_4C14(M791CTRL *ctrl);
void fn_1_4D8C(M791CTRL *ctrl);
void fn_1_4F98(M791CTRL *ctrl);
void fn_1_5138(M791CTRL *ctrl);
void fn_1_52B0(M791CTRL *ctrl);
void fn_1_5384(M791CTRL *ctrl);
void fn_1_5468(M791CTRL *ctrl);
void fn_1_560C(M791CTRL *ctrl);
void fn_1_57EC(M791CTRL *ctrl);
void fn_1_5964(M791CTRL *ctrl);
void fn_1_5B70(M791CTRL *ctrl);
void fn_1_5D10(M791CTRL *ctrl);
void fn_1_5E88(M791CTRL *ctrl);
void fn_1_5F5C(M791CTRL *ctrl);
void fn_1_6040(M791CTRL *ctrl);
void fn_1_61E4(M791CTRL *ctrl);
void fn_1_63C4(M791CTRL *ctrl);
void fn_1_653C(M791CTRL *ctrl);
void fn_1_6748(M791CTRL *ctrl);
void fn_1_68E8(M791CTRL *ctrl);
void CtrlSyncCheck(M791CTRL *ctrl);
void CtrlLinkBits(M791CTRL *ctrl);
void PlayerKnockout(M791PLAYER *player);
void AuxShow(M791AUX *aux);
void CtrlCreate(s32 no);
void CtrlObjFunc(OMOBJ *obj);
void CtrlUpdate(M791CTRL *ctrl);
void AuxCreate(s32 no);
void MapCreate(void);
void CameraCreate(void);
void GameCreate(void);
void SePan(s32 seId, Vec *pos, s16 camera);
void PlayerKnockoutWait(M791PLAYER *player);
void AuxObjFunc(OMOBJ *obj);
void CameraIntro(M791CAM *cam);
void CameraToShot(M791CAM *cam);
void CameraObjFunc(OMOBJ *obj);
void GameDemo(OMOBJ *obj);
void GameWinner(OMOBJ *obj);

MGSEQPARAM lbl_1_data_0
    = { 0, 0, SeqInit, SeqFadeIn, SeqStart, SeqMain, SeqFinish, SeqPreWin, SeqWinner, SeqFadeOut, SeqClose };

/* Per-character motion list: 7 motion ids per character, indexed by charNo. */
s32 lbl_1_data_68[12][7] = {
    { 0x00B00000, 0x00B0001F, 0x00B00005, 0x00B0000C, 0x00AA0054, 0x00AA006B, 0x00B00015 },
    { 0x004F0000, 0x004F001F, 0x004F0005, 0x004F000C, 0x00490054, 0x0049006B, 0x004F0015 },
    { 0x00E10000, 0x00E1001F, 0x00E10005, 0x00E1000C, 0x00DB0054, 0x00DB006B, 0x00E10015 },
    { 0x010D0000, 0x010D0006, 0x010D0005, 0x010D000C, 0x01070054, 0x0107006B, 0x010D0015 },
    { 0x01050000, 0x0105001F, 0x01050005, 0x0105000C, 0x00FF0054, 0x00FF006B, 0x01050015 },
    { 0x00240000, 0x0024001F, 0x00240005, 0x0024000C, 0x001E0054, 0x001E006B, 0x00240015 },
    { 0x00FE0000, 0x00FE001F, 0x00FE0005, 0x00FE000C, 0x00F80054, 0x00F8006B, 0x00FE0015 },
    { 0x00480000, 0x0048001F, 0x00480005, 0x0048000C, 0x00420054, 0x0042006B, 0x00480015 },
    { 0x00EE0000, 0x00EE001F, 0x00EE0005, 0x00EE000C, 0x00E80054, 0x00E8006B, 0x00EE0015 },
    { 0x00410000, 0x0041001F, 0x00410005, 0x0041000C, 0x003B0054, 0x003B006B, 0x00410015 },
    { 0x001D0000, 0x001D001F, 0x001D0005, 0x001D000C, 0x00170054, 0x0017006B, 0x001D0015 },
    { 0x003A0000, 0x003A001F, 0x003A0005, 0x003A000C, 0x00340054, 0x0034006B, 0x003A0015 },
};

void (*lbl_1_data_1B8[4])(M791PLAYER *player, M791CTRL *ctrl) = { PlayerAiLevel0, PlayerAiLevel1, PlayerAiLevel2, PlayerAiLevel3 };

/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_70;
OMOBJ *lbl_1_bss_6C;
OMOBJ *lbl_1_bss_68;
OMOBJ *lbl_1_bss_48[8];
OMOBJ *lbl_1_bss_28[8];
OMOBJ *lbl_1_bss_8[8];
s32 lbl_1_bss_4;
OMOBJMAN *lbl_1_bss_0;

void ObjectSetup(void)
{
    lbl_1_bss_0 = omInitObjMan(200, 0x2000);
    omGameSysInit(lbl_1_bss_0);
    ObjectsCreate();
    MgSeqCreate(&lbl_1_data_0);
}

void SeqInit(s16 mode, s16 frame)
{
    OSReport("---------------M790_MINIGAMEDLLSTART--------------------\n");
    MgSeqModeNext();
}

void SeqFadeIn(s16 mode, s16 frame)
{
    if (frame == 0) {
        MgSeqModeChangeOff();
    }
}

void SeqStart(s16 mode, s16 frame)
{
    M791GAME *game = lbl_1_bss_70->data;

    if (frame == 0.0f) {
        game->bgm = HuAudBGMPlay(0x40);
    }
}

void SeqMain(s16 mode, s16 frame)
{
}

void SeqFinish(s16 mode, s16 frame)
{
    M791GAME *game = lbl_1_bss_70->data;

    if (frame == 0) {
        HuAudSStreamFadeOut(game->bgm, 1000);
        game->bgm = 0;
    }
}

void SeqPreWin(s16 mode, s16 frame)
{
}

void SeqWinner(s16 mode, s16 frame)
{
}

void SeqFadeOut(s16 mode, s16 frame)
{
}

void SeqClose(s16 mode, s16 frame)
{
}

void ObjectsCreate(void)
{
    s32 i = 0;

    for (i = 0; i < 8; i++) {
        PlayerCreate(i);
    }
    for (i = 0; i < 8; i++) {
        CtrlCreate(i);
    }
    for (i = 0; i < 8; i++) {
        AuxCreate(i);
    }
    MapCreate();
    CameraCreate();
    GameCreate();
}

/* Creates the fighter object for slot "no". */
void PlayerCreate(s32 no)
{
    OMOBJ *obj;
    M791PLAYER *player;
    s32 i;

    i = 0;
    OSReport("PLAYERINIT\n");
    obj = omAddObjEx(lbl_1_bss_0, 0x101, 0, 0, 1, PlayerPairInit);
    lbl_1_bss_8[no] = obj;
    player = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M791PLAYER), HU_MEMNUM_OVL);
    obj->data = player;
    memset(player, 0, sizeof(M791PLAYER));
    player->no = no;
    player->charNo = GwPlayerConf[player->no].charNo;
    player->padNo = GwPlayerConf[player->no].padNo;
    player->grp = GwPlayerConf[player->no].grp;
    player->iscom = GwPlayerConf[player->no].iscom;
    player->dif = GwPlayerConf[player->no].dif;
    player->mdl = CharModelCreate(player->charNo, 4);
    player->mdlShadow = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90007, HU_MEMNUM_OVL, HEAP_DATA));
    player->mdlFx = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90002, HU_MEMNUM_OVL, HEAP_DATA));
    player->flags = 0;
    player->flags |= 0x10;
    player->func = PlayerIdle;
    for (i = 0; i < 7; i++) {
        player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_68[player->charNo][i]);
    }
    CharMotionSet(player->charNo, player->mot[0]);
    Hu3DModelAttrSet(player->mdl, 0x40000001);
    CharMotionVoiceOnSet(player->charNo, lbl_1_data_68[player->charNo][2], 0);
    CharMotionUpdateSet(player->charNo, lbl_1_data_68[player->charNo][2], 0);
    player->light = Hu3DLLightCreate(player->mdl, 2000.0f, 1000.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0xC0, 0xC0, 0xC0);
    Hu3DLLightInfinitytSet(player->mdl, player->light);
    Hu3DLLightStaticSet(player->mdl, player->light, 1);
    Hu3DModelAmbSet(player->mdl, 0.1f, 0.1f, 0.1f);
    Hu3DModelAmbSet(player->mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(player->mdlShadow, 1);
    Hu3DModelScaleSet(player->mdlShadow, 2.5f, 2.5f, 2.5f);
    Hu3DModelAttrSet(player->mdlShadow, 0x40000001);
    Hu3DModelAttrSet(player->mdlShadow, 1);
    Hu3DModelAttrSet(player->mdlShadow, 0x4000);
    Hu3DModelCameraSet(player->mdlShadow, 1);
    Hu3DModelLayerSet(player->mdlFx, 4);
    Hu3DModelScaleSet(player->mdlFx, 1.0f, 1.0f, 1.0f);
    Hu3DModelAttrSet(player->mdlFx, 0x40000002);
    Hu3DModelAttrSet(player->mdlFx, 1);
    Hu3DModelAttrSet(player->mdlFx, 0x4000);
    Hu3DModelCameraSet(player->mdlFx, 1);
    Hu3DModelLayerSet(player->mdl, 2);
    Hu3DModelPosSet(player->mdl, player->pos.x, player->pos.y, player->pos.z);
    Hu3DModelRotSet(player->mdl, player->rot.x, player->rot.y, player->rot.z);
    Hu3DModelAttrSet(player->mdl, 0x4000);
    Hu3DModelCameraSet(player->mdl, 1);
    CharEffectLayerSet(4);
}

/* Pairs the fighters of each team, then places them on the stage. */
void PlayerPairInit(OMOBJ *obj)
{
    s32 i;
    M791PLAYER *other;
    M791PLAYER *player;

    i = 0;
    player = obj->data;
    for (i = 0; i < 8; i++) {
        other = lbl_1_bss_8[i]->data;
        if (player != other && player->grp == other->grp) {
            player->partner = other->no;
            other->partner = player->no;
            if (player->no < other->no) {
                player->stickSel = 0;
                other->stickSel = 1;
            }
            else {
                player->stickSel = 1;
                other->stickSel = 0;
            }
        }
    }
    other = lbl_1_bss_8[player->partner]->data;
    if (player->no < other->no) {
        player->pos.x = (player->grp % 2 != 0) ? 185.0f : -510.0f;
        other->pos.x = (other->grp % 2 != 0) ? 510.0f : -185.0f;
        player->pos.y = (player->grp / 2 != 0) ? 50.0f : 480.0f;
        other->pos.y = (other->grp / 2 != 0) ? 50.0f : 480.0f;
        player->pos.z = other->pos.z = 0.0f;
    }
    Hu3DModelPosSet(player->mdl, player->pos.x, player->pos.y, player->pos.z);
    Hu3DModelPosSet(player->mdlShadow, player->pos.x, 100.0f + player->pos.y, player->pos.z);
    Hu3DModelPosSet(player->mdlFx, player->pos.x, 100.0f + player->pos.y, player->pos.z);
    Hu3DModelRotSet(player->mdl, player->rot.x, player->rot.y, player->rot.z);
    Hu3DModelPosSet(other->mdl, other->pos.x, other->pos.y, other->pos.z);
    Hu3DModelPosSet(other->mdlShadow, other->pos.x, 100.0f + other->pos.y, other->pos.z);
    Hu3DModelPosSet(other->mdlFx, other->pos.x, 100.0f + other->pos.y, other->pos.z);
    Hu3DModelRotSet(other->mdl, other->rot.x, other->rot.y, other->rot.z);
    obj->objFunc = PlayerObjFunc;
}

/* Reads the stick for a fighter: AI via the difficulty callback, otherwise the pad. Then picks the
 * walk motion from the stick angle. */
void PlayerIdle(M791PLAYER *player)
{
    M791CTRL *ctrl;
    Vec dir;
    Vec norm;
    f32 lenX;
    f32 lenZ;
    f32 ang;

    if (MgSeqModeGet() != 5) {
        return;
    }
    if (player->iscom != 0) {
        ctrl = lbl_1_bss_28[player->no]->data;
        lbl_1_data_1B8[player->dif](player, ctrl);
    }
    else if (player->stickSel == 0) {
        player->stick.x = HuPadStkXf[player->padNo];
        player->stick.y = 0.0f;
        player->stick.z = -HuPadStkYf[player->padNo];
    }
    else {
        player->stick.x = HuPadSubStkX[player->padNo];
        player->stick.y = 0.0f;
        player->stick.z = -HuPadSubStkY[player->padNo];
    }
    lenX = sqrt(player->stick.x * player->stick.x);
    lenZ = sqrt(player->stick.z * player->stick.z);
    if (lenX > 0.0f || lenZ > 0.0f) {
        dir.x = player->stick.x;
        dir.y = 0.0f;
        dir.z = player->stick.z;
        PSVECNormalize(&dir, &norm);
        if (norm.z > 1.0f) {
            norm.z = 1.0f;
        }
        if (norm.z < -1.0f) {
            norm.z = -1.0f;
        }
        ang = acosf(norm.z);
        if (norm.x < 0.0f) {
            ang = -ang;
        }
        player->angle = 57.29578f * ang;
    }
    if ((player->flags & 0x10) || (player->flags & 0x100)) {
        player->stick.x = 0.0f;
        player->stick.y = 0.0f;
        player->stick.z = 0.0f;
        player->angle = 0.0f;
    }
    if (player->flags & 8) {
        player->stick.x = 0.0f;
        player->stick.y = 0.0f;
        player->stick.z = 1.0f;
        player->angle = 0.0f;
    }
    if (player->stick.x <= 0.6f && player->stick.x >= -0.6f && player->stick.z <= 0.6f && player->stick.z >= -0.6f) {
        if (Hu3DMotionShiftIDGet(player->mdl) != player->mot[0] && Hu3DMotionIDGet(player->mdl) != player->mot[0]) {
            player->rot.y = 0.0f;
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
            Hu3DMotionShiftSpeedSet(player->mdl, 1.0f);
        }
        return;
    }
    else if (player->angle >= -45.0f && player->angle <= 45.0f) {
        if (Hu3DMotionShiftIDGet(player->mdl) != player->mot[4] && Hu3DMotionIDGet(player->mdl) != player->mot[4]) {
            player->rot.y = 0.0f;
            CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, 0);
            Hu3DMotionShiftSpeedSet(player->mdl, 2.0f);
            player->func = PlayerAttack;
            player->flags |= 0x100;
            player->state = 1;
        }
    }
    else if (player->angle <= -135.0f || player->angle >= 135.0f) {
        if (Hu3DMotionShiftIDGet(player->mdl) != player->mot[3] && Hu3DMotionIDGet(player->mdl) != player->mot[3]) {
            player->rot.y = 0.0f;
            CharMotionShiftSet(player->charNo, player->mot[3], 0.0f, 4.0f, 0);
            Hu3DMotionShiftSpeedSet(player->mdl, 1.0f);
            player->func = PlayerAttack;
            player->flags |= 0x100;
            player->state = 2;
        }
    }
    else if (player->angle > 46.0f && player->angle < 135.0f) {
        if (Hu3DMotionShiftIDGet(player->mdl) != player->mot[2] && Hu3DMotionIDGet(player->mdl) != player->mot[2]) {
            player->rot.y = 90.0f;
            CharMotionShiftSet(player->charNo, player->mot[2], 0.0f, 4.0f, 0);
            Hu3DMotionShiftSpeedSet(player->mdl, 2.0f);
            player->func = PlayerAttack;
            player->flags |= 0x100;
            player->state = 3;
        }
    }
    else if (player->angle < -46.0f && player->angle > -135.0f) {
        if (Hu3DMotionShiftIDGet(player->mdl) != player->mot[2] && Hu3DMotionIDGet(player->mdl) != player->mot[2]) {
            player->rot.y = -90.0f;
            CharMotionShiftSet(player->charNo, player->mot[2], 0.0f, 4.0f, 0);
            Hu3DMotionShiftSpeedSet(player->mdl, 2.0f);
            player->func = PlayerAttack;
            player->flags |= 0x100;
            player->state = 4;
        }
    }
}

void fn_1_1858(M791PLAYER *player, M791CTRL *ctrl);
void fn_1_18B0(M791PLAYER *player, M791CTRL *ctrl);
void fn_1_1908(M791PLAYER *player, M791CTRL *ctrl);
void fn_1_1960(M791PLAYER *player, M791CTRL *ctrl);

/* Walk state: after 6 frames the action lands, then it ends at 15. */
void PlayerAttack(M791PLAYER *player)
{
    M791CTRL *ctrl;
    s32 se;

    ctrl = lbl_1_bss_28[player->no]->data;
    player->timer += 1.0f;
    if (player->timer == 6.0f) {
        player->flags |= 0x10;
        if (player->state == 4) {
            player->flags |= 1;
            fn_1_1858(player, ctrl);
            Hu3DModelAttrReset(player->mdlFx, 0x40000002);
            Hu3DModelAttrReset(player->mdlFx, 1);
            se = HuAudFXPlay(0x7E9);
            SePan(se, &player->pos, 1);
            Hu3DModelPosSet(player->mdlFx, player->pos.x - 100.0f, 50.0f + player->pos.y, player->pos.z);
        }
        if (player->state == 3) {
            player->flags |= 2;
            fn_1_18B0(player, ctrl);
            Hu3DModelAttrReset(player->mdlFx, 0x40000002);
            Hu3DModelAttrReset(player->mdlFx, 1);
            se = HuAudFXPlay(0x7E9);
            SePan(se, &player->pos, 1);
            Hu3DModelPosSet(player->mdlFx, 100.0f + player->pos.x, 50.0f + player->pos.y, player->pos.z);
        }
        if (player->state == 2) {
            player->flags |= 4;
            fn_1_1908(player, ctrl);
            Hu3DModelAttrReset(player->mdlFx, 0x40000002);
            Hu3DModelAttrReset(player->mdlFx, 1);
            se = HuAudFXPlay(0x7E9);
            SePan(se, &player->pos, 1);
            Hu3DModelPosSet(player->mdlFx, player->pos.x, 210.0f + player->pos.y, player->pos.z);
        }
        if (player->state == 1) {
            player->flags |= 8;
            fn_1_1960(player, ctrl);
        }
    }
    if (player->timer >= 15.0f) {
        player->rot.y = 0.0f;
        player->timer = 0.0f;
        player->func = PlayerIdle;
        Hu3DModelAttrSet(player->mdlFx, 0x40000002);
        Hu3DModelAttrSet(player->mdlFx, 1);
        Hu3DMotionTimeSet(player->mdlFx, 0.0f);
        Hu3DMotionSpeedSet(player->mdlFx, 1.0f);
        if (!(player->flags & 8)) {
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
            Hu3DMotionShiftSpeedSet(player->mdl, 1.0f);
            player->flags &= ~0xF;
        }
    }
}

void fn_1_1858(M791PLAYER *player, M791CTRL *ctrl)
{
    if (ctrl->flags & 0x1) {
        ctrl->flags |= 0x2;
    }
    if (ctrl->flags & 0x100) {
        ctrl->flags |= 0x10;
    }
    if (ctrl->flags & 0x20) {
        ctrl->flags |= 0x40;
    }
}

void fn_1_18B0(M791PLAYER *player, M791CTRL *ctrl)
{
    if (ctrl->flags & 0x200) {
        ctrl->flags |= 0x400;
    }
    if (ctrl->flags & 0x20000) {
        ctrl->flags |= 0x2000;
    }
    if (ctrl->flags & 0x4000) {
        ctrl->flags |= 0x8000;
    }
}

void fn_1_1908(M791PLAYER *player, M791CTRL *ctrl)
{
    if (ctrl->flags & 0x40000) {
        ctrl->flags |= 0x80000;
    }
    if (ctrl->flags & 0x4000000) {
        ctrl->flags |= 0x400000;
    }
    if (ctrl->flags & 0x800000) {
        ctrl->flags |= 0x1000000;
    }
}

void fn_1_1960(M791PLAYER *player, M791CTRL *ctrl)
{
    if (!(ctrl->flags & 0x20) || !(ctrl->flags & 0x4000) || !(ctrl->flags & 0x800000)) {
        ctrl->flags |= 0x8000000;
    }
}

void PlayerObjFunc(OMOBJ *obj)
{
    M791PLAYER *player = obj->data;
    void (*func)(M791PLAYER *);

    if (player && player->func) {
        PlayerAttackCancel(player);
        func = player->func;
        func(player);
    }
    Hu3DModelPosSet(player->mdl, player->pos.x, player->pos.y, player->pos.z);
    Hu3DModelRotSet(player->mdl, player->rot.x, player->rot.y, player->rot.z);
}

/* Cancels the walk state when the stick no longer points in the walk direction. */
void PlayerAttackCancel(M791PLAYER *player)
{
    Vec dir;
    Vec norm;
    Vec stick;
    f32 lenX;
    f32 lenZ;
    f32 ang;

    if (player->flags & 0x100) {
        if (player->iscom != 0) {
            player->flags &= ~0x100;
        }
        else if (player->stickSel == 0) {
            stick.x = HuPadStkXf[player->padNo];
            stick.y = 0.0f;
            stick.z = -HuPadStkYf[player->padNo];
        }
        else {
            stick.x = HuPadSubStkX[player->padNo];
            stick.y = 0.0f;
            stick.z = -HuPadSubStkY[player->padNo];
        }
        if (stick.x <= 0.2f && stick.x >= -0.2f && stick.z <= 0.2f && stick.z >= -0.2f) {
            player->flags &= ~0x100;
        }
        lenX = sqrt(stick.x * stick.x);
        lenZ = sqrt(stick.z * stick.z);
        if (lenX > 0.0f || lenZ > 0.0f) {
            dir.x = stick.x;
            dir.y = 0.0f;
            dir.z = stick.z;
            PSVECNormalize(&dir, &norm);
            if (norm.z > 1.0f) {
                norm.z = 1.0f;
            }
            if (norm.z < -1.0f) {
                norm.z = -1.0f;
            }
            ang = acosf(norm.z);
            if (norm.x < 0.0f) {
                ang = -ang;
            }
            ang = 57.29578f * ang;
        }
        switch (player->state) {
            case 1:
                if (!(ang >= -45.0f && ang <= 45.0f)) {
                    player->flags &= ~0x100;
                }
                break;
            case 2:
                if (!(ang <= -135.0f || ang >= 135.0f)) {
                    player->flags &= ~0x100;
                }
                break;
            case 3:
                if (!(ang > 46.0f && ang < 135.0f)) {
                    player->flags &= ~0x100;
                }
                break;
            case 4:
                if (!(ang < -46.0f && ang > -135.0f)) {
                    player->flags &= ~0x100;
                }
                break;
        }
    }
}

/* Sets the stick direction from the controller bits. */
void PlayerStickFromCtrl(M791PLAYER *player, M791CTRL *ctrl)
{
    if (ctrl->flags & 0x1) {
        player->stick.x = -1.0f;
        player->stick.z = 0.0f;
    }
    if (ctrl->flags & 0x200) {
        player->stick.x = 1.0f;
        player->stick.z = 0.0f;
    }
    if (ctrl->flags & 0x40000) {
        player->stick.x = 0.0f;
        player->stick.z = -1.0f;
    }
    if (ctrl->flags & 0x804020) {
        player->stick.x = 0.0f;
        player->stick.z = 1.0f;
    }
}

/* Picks a random stick direction. */
void PlayerStickRandom(M791PLAYER *player)
{
    switch (frandmod(5)) {
        case 0:
            player->stick.x = -1.0f;
            player->stick.z = 0.0f;
            break;
        case 1:
            player->stick.x = 1.0f;
            player->stick.z = 0.0f;
            break;
        case 2:
            player->stick.x = 0.0f;
            player->stick.z = -1.0f;
            break;
        case 3:
            player->stick.x = 0.0f;
            player->stick.z = 1.0f;
            break;
    }
}

/* CPU difficulty 0: reacts to the target a little at a time. */
void PlayerAiLevel0(M791PLAYER *player, M791CTRL *ctrl)
{
    M791GAME *game = lbl_1_bss_70->data;

    player->stick.x = 0.0f;
    player->stick.y = 0.0f;
    player->stick.z = 0.0f;
    if (player->aiTimer >= 20.0f) {
        if (game->round < 4) {
            if (frandmod(40) >= 38 || game->limit < 10.0f + game->elapsed) {
                PlayerStickFromCtrl(player, ctrl);
                player->aiTimer = 0.0f;
            }
        }
        else if (game->round > 8) {
            if (frandmod(40) >= 38) {
                PlayerStickRandom(player);
                player->aiTimer = 0.0f;
            }
        }
        else {
            if ((s32)(player->aiTimer - 15.0f) % 5 == 0 && frandmod(400) > 350) {
                PlayerStickFromCtrl(player, ctrl);
                player->aiTimer = 0.0f;
            }
            else if ((s32)(player->aiTimer - 15.0f) % 30 == 0) {
                PlayerStickRandom(player);
                player->aiTimer = 0.0f;
            }
        }
    }
    if (!(player->flags & 0x10)) {
        player->aiTimer += 1.0f;
    }
}

/* CPU difficulty 1. */
void PlayerAiLevel1(M791PLAYER *player, M791CTRL *ctrl)
{
    M791GAME *game = lbl_1_bss_70->data;

    player->stick.x = 0.0f;
    player->stick.y = 0.0f;
    player->stick.z = 0.0f;
    if (player->aiTimer >= 15.0f) {
        if (game->round < 15) {
            if (frandmod(40) >= 38 || game->limit < 10.0f + game->elapsed) {
                PlayerStickFromCtrl(player, ctrl);
                player->aiTimer = 0.0f;
            }
            else if (game->state == 3) {
                if (game->limit < 70.0f + game->elapsed) {
                    PlayerStickFromCtrl(player, ctrl);
                    player->aiTimer = 0.0f;
                }
            }
        }
        else if (game->round > 25) {
            if (frandmod(40) >= 38) {
                PlayerStickRandom(player);
                player->aiTimer = 0.0f;
            }
        }
        else {
            if ((s32)(player->aiTimer - 15.0f) % 5 == 0 && frandmod(400) > 200) {
                PlayerStickFromCtrl(player, ctrl);
                player->aiTimer = 0.0f;
            }
            else if ((s32)(player->aiTimer - 15.0f) % 30 == 0) {
                PlayerStickRandom(player);
                player->aiTimer = 0.0f;
            }
        }
    }
    if (!(player->flags & 0x10)) {
        player->aiTimer += 1.0f;
    }
}

/* CPU difficulty 2. */
void PlayerAiLevel2(M791PLAYER *player, M791CTRL *ctrl)
{
    M791GAME *game = lbl_1_bss_70->data;

    player->stick.x = 0.0f;
    player->stick.y = 0.0f;
    player->stick.z = 0.0f;
    if (player->aiTimer >= 15.0f) {
        if (game->round < 25) {
            if (frandmod(40) >= 38 || game->limit < 10.0f + game->elapsed) {
                PlayerStickFromCtrl(player, ctrl);
                player->aiTimer = 0.0f;
            }
            else if (game->state == 3) {
                if (game->limit < 70.0f + game->elapsed) {
                    PlayerStickFromCtrl(player, ctrl);
                    player->aiTimer = 0.0f;
                }
            }
        }
        else if (game->round > 35) {
            if (frandmod(40) >= 10) {
                PlayerStickRandom(player);
                player->aiTimer = 0.0f;
            }
        }
        else {
            if ((s32)(player->aiTimer - 15.0f) % 5 == 0 && frandmod(400) > 100) {
                PlayerStickFromCtrl(player, ctrl);
                player->aiTimer = 0.0f;
            }
            else if ((s32)(player->aiTimer - 15.0f) % 30 == 0) {
                PlayerStickRandom(player);
                player->aiTimer = 0.0f;
            }
        }
    }
    if (!(player->flags & 0x10)) {
        player->aiTimer += 1.0f;
    }
}

/* CPU difficulty 3. */
void PlayerAiLevel3(M791PLAYER *player, M791CTRL *ctrl)
{
    M791GAME *game = lbl_1_bss_70->data;

    player->stick.x = 0.0f;
    player->stick.y = 0.0f;
    player->stick.z = 0.0f;
    if (player->aiTimer >= 15.0f) {
        if (game->round < 35) {
            if (frandmod(40) >= 38 || game->limit < 10.0f + game->elapsed) {
                PlayerStickFromCtrl(player, ctrl);
                player->aiTimer = 0.0f;
            }
            else if (game->state == 3) {
                if (game->limit < 70.0f + game->elapsed) {
                    PlayerStickFromCtrl(player, ctrl);
                    player->aiTimer = 0.0f;
                }
            }
        }
        else if (game->round > 42) {
            if (frandmod(40) >= 10) {
                PlayerStickRandom(player);
                player->aiTimer = 0.0f;
            }
        }
        else {
            if ((s32)(player->aiTimer - 15.0f) % 5 == 0 && frandmod(400) > 100) {
                PlayerStickFromCtrl(player, ctrl);
                player->aiTimer = 0.0f;
            }
            else if ((s32)(player->aiTimer - 15.0f) % 30 == 0) {
                PlayerStickRandom(player);
                player->aiTimer = 0.0f;
            }
        }
    }
    if (!(player->flags & 0x10)) {
        player->aiTimer += 1.0f;
    }
}

s32 lbl_1_data_1D8[8] = { 0xA90009, 0xA9000A, 0xA9000B, 0xA9000C, 0xA9000D, 0xA9000E, 0xA9000F, 0xA90010 };
s32 lbl_1_data_1F8[8] = { 0xA90012, 0xA90013, 0xA90014, 0xA90015, 0xA90016, 0xA90017, 0xA90018, 0xA90019 };
s32 lbl_1_data_218[8] = { 0xA9001B, 0xA9001C, 0xA9001D, 0xA9001E, 0xA9001F, 0xA90020, 0xA90021, 0xA90022 };

/* Creates the controller object (and the three target models) for slot "no". */
void CtrlCreate(s32 no)
{
    OMOBJ *obj;
    M791CTRL *ctrl;
    s32 i;

    i = 0;
    OSReport("BUTTONINIT\n");
    obj = omAddObjEx(lbl_1_bss_0, 0x102, 0, 0, 2, CtrlObjFunc);
    lbl_1_bss_28[no] = obj;
    ctrl = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M791CTRL), HU_MEMNUM_OVL);
    obj->data = ctrl;
    memset(ctrl, 0, sizeof(M791CTRL));
    ctrl->no = no;
    ctrl->func = CtrlUpdate;
    ctrl->mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90008, HU_MEMNUM_OVL, HEAP_DATA));
    ctrl->mdl[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90011, HU_MEMNUM_OVL, HEAP_DATA));
    ctrl->mdl[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA9001A, HU_MEMNUM_OVL, HEAP_DATA));
    ctrl->mdl[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90001, HU_MEMNUM_OVL, HEAP_DATA));
    switch (no % 4) {
        case 0:
            ctrl->mdl[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90023, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelAttrSet(ctrl->mdl[4], 0x40000002);
            break;
        case 1:
            ctrl->mdl[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90024, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelAttrSet(ctrl->mdl[4], 0x40000002);
            break;
        case 2:
            ctrl->mdl[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90025, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelAttrSet(ctrl->mdl[4], 0x40000002);
            break;
        case 3:
            ctrl->mdl[4] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90026, HU_MEMNUM_OVL, HEAP_DATA));
            Hu3DModelAttrSet(ctrl->mdl[4], 0x40000002);
            break;
    }
    for (i = 0; i < 8; i++) {
        ctrl->mot[0][i] = Hu3DJointMotion(ctrl->mdl[0], HuDataSelHeapReadNum(lbl_1_data_1D8[i], HU_MEMNUM_OVL, HEAP_DATA));
        ctrl->mot[1][i] = Hu3DJointMotion(ctrl->mdl[1], HuDataSelHeapReadNum(lbl_1_data_1F8[i], HU_MEMNUM_OVL, HEAP_DATA));
        ctrl->mot[2][i] = Hu3DJointMotion(ctrl->mdl[2], HuDataSelHeapReadNum(lbl_1_data_218[i], HU_MEMNUM_OVL, HEAP_DATA));
    }
    Hu3DMotionSet(ctrl->mdl[0], ctrl->mot[0][7]);
    ctrl->flags |= 0x100;
    Hu3DMotionSet(ctrl->mdl[1], ctrl->mot[1][7]);
    ctrl->flags |= 0x20000;
    Hu3DMotionSet(ctrl->mdl[2], ctrl->mot[2][7]);
    ctrl->flags |= 0x4000000;
    Hu3DModelLayerSet(ctrl->mdl[0], 1);
    Hu3DModelLayerSet(ctrl->mdl[1], 1);
    Hu3DModelLayerSet(ctrl->mdl[2], 1);
    Hu3DModelLayerSet(ctrl->mdl[3], 1);
    Hu3DModelAttrSet(ctrl->mdl[0], 0x4000);
    Hu3DModelAttrSet(ctrl->mdl[1], 0x4000);
    Hu3DModelAttrSet(ctrl->mdl[2], 0x4000);
    Hu3DModelAttrSet(ctrl->mdl[3], 0x4000);
    Hu3DModelCameraSet(ctrl->mdl[0], 1);
    Hu3DModelCameraSet(ctrl->mdl[1], 1);
    Hu3DModelCameraSet(ctrl->mdl[2], 1);
    Hu3DModelCameraSet(ctrl->mdl[3], 1);
    if (no < 4) {
        ctrl->pos.x = (no % 2 != 0) ? 185.0f : -510.0f;
        ctrl->pos.y = (no / 2 != 0) ? 0.0f : 430.0f;
        ctrl->pos.z = 0.0f;
    }
    else {
        ctrl->pos.x = ((no - 4) % 2 != 0) ? 510.0f : -185.0f;
        ctrl->pos.y = ((no - 4) / 2 != 0) ? 0.0f : 430.0f;
        ctrl->pos.z = 0.0f;
    }
    ctrl->unk48 = 1.0f;
    ctrl->unk4C = 1.0f;
    ctrl->state = 0;
    Hu3DModelPosSet(ctrl->mdl[0], ctrl->pos.x, ctrl->pos.y, ctrl->pos.z);
    Hu3DModelPosSet(ctrl->mdl[1], ctrl->pos.x, ctrl->pos.y, ctrl->pos.z);
    Hu3DModelPosSet(ctrl->mdl[2], ctrl->pos.x, ctrl->pos.y, ctrl->pos.z);
    Hu3DModelPosSet(ctrl->mdl[4], ctrl->pos.x, ctrl->pos.y, ctrl->pos.z);
    Hu3DModelPosSet(ctrl->mdl[3], ctrl->pos.x, ctrl->pos.y, ctrl->pos.z);
}

void CtrlObjFunc(OMOBJ *obj)
{
    M791CTRL *ctrl = obj->data;
    void (*func)(M791CTRL *);

    if (ctrl && ctrl->func) {
        func = ctrl->func;
        func(ctrl);
    }
}

/* Dispatches the model action steps for the three target models. Each model owns 9 bits of
 * ctrl->flags (X = bit 0..8, Y = bit 9..17, Z = bit 18..26): bit 0 start, 1..6 action steps,
 * 7 reset, 8 idle. */
void CtrlUpdate(M791CTRL *ctrl)
{
    M791PLAYER *player;

    player = lbl_1_bss_8[ctrl->no]->data;
    if (ctrl->flags & 0x2010080) {
        fn_1_5E88(ctrl);
        fn_1_52B0(ctrl);
        fn_1_46D8(ctrl);
    }
    if ((ctrl->flags & 0x1) && (ctrl->flags & 0x100)) {
        fn_1_5F5C(ctrl);
    }
    if ((ctrl->flags & 0x200) && (ctrl->flags & 0x20000)) {
        fn_1_5384(ctrl);
    }
    if ((ctrl->flags & 0x40000) && (ctrl->flags & 0x4000000)) {
        fn_1_47AC(ctrl);
    }
    if (ctrl->flags & 0x2) {
        fn_1_6040(ctrl);
    }
    if (ctrl->flags & 0x400) {
        fn_1_5468(ctrl);
    }
    if (ctrl->flags & 0x80000) {
        fn_1_4890(ctrl);
    }
    if (ctrl->flags & 0x4) {
        fn_1_61E4(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x800) {
        fn_1_560C(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x100000) {
        fn_1_4A34(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x8) {
        fn_1_63C4(ctrl);
    }
    if (ctrl->flags & 0x1000) {
        fn_1_57EC(ctrl);
    }
    if (ctrl->flags & 0x200000) {
        fn_1_4C14(ctrl);
    }
    if (ctrl->flags & 0x10) {
        fn_1_653C(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x2000) {
        fn_1_5964(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x400000) {
        fn_1_4D8C(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x40) {
        fn_1_68E8(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x8000) {
        fn_1_5D10(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x1000000) {
        fn_1_5138(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x8000000) {
        CtrlLinkBits(ctrl);
        player->flags |= 0x40;
    }
    if (ctrl->flags & 0x804020) {
        CtrlSyncCheck(ctrl);
    }
}

/* Waits for all three models to finish their sync motion, then hands over to the target object. */
void CtrlSyncCheck(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;
    s32 se;

    if ((ctrl->flags & 0x40) || (ctrl->flags & 0x8000) || (ctrl->flags & 0x1000000)) {
        ctrl->flags &= ~0x804020;
        ctrl->flags &= ~0x4020100;
    }
    if ((ctrl->flags & 0x4) || (ctrl->flags & 0x800) || (ctrl->flags & 0x100000)) {
        ctrl->flags &= ~0x804020;
        ctrl->flags &= ~0x4020100;
    }
    if ((ctrl->flags & 0x804020) && (ctrl->flags & 0x4020100)) {
        if ((ctrl->flags & 0x20) && (ctrl->flags & 0x100)) {
            fn_1_6748(ctrl);
        }
        if ((ctrl->flags & 0x4000) && (ctrl->flags & 0x20000)) {
            fn_1_5B70(ctrl);
        }
        if ((ctrl->flags & 0x800000) && (ctrl->flags & 0x4000000)) {
            fn_1_4F98(ctrl);
        }
        return;
    }
    else if (Hu3DMotionEndCheck(ctrl->mdl[2]) && Hu3DMotionIDGet(ctrl->mdl[2]) == ctrl->mot[2][5]
        && Hu3DMotionEndCheck(ctrl->mdl[0]) && Hu3DMotionIDGet(ctrl->mdl[0]) == ctrl->mot[0][5]
        && Hu3DMotionEndCheck(ctrl->mdl[1]) && Hu3DMotionIDGet(ctrl->mdl[1]) == ctrl->mot[1][5]) {
        aux = lbl_1_bss_48[ctrl->no]->data;
        aux->state = 3;
        aux->func = AuxShow;
        se = HuAudFXPlay(0x7EA);
        SePan(se, &ctrl->pos, 1);
        player = lbl_1_bss_8[ctrl->no]->data;
        if (!(player->flags & 8)) {
            player->rot.y = 0.0f;
            player->flags |= 0x20;
            player->flags |= 0x40;
            player->func = PlayerKnockout;
            ctrl->func = NULL;
        }
        ctrl->cnt[2] = ctrl->cnt[0] = ctrl->cnt[1] = 0;
        ctrl->flags &= ~0x804020;
    }
}

/* Target model Z (third model, flag bits 18..26): the eight step functions below follow the same
 * pattern as the Y (bits 9..17) and X (bits 0..8) groups. Order per group: reset, start, step 1..3,
 * sync step (waits for the other two models), final step. Y and X reset ctrl->cnt[2] in step 3 (as compiled). */
void fn_1_46D8(M791CTRL *ctrl)
{
    if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][7] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][7]) {
        Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][7], 0.0f, 0.0f, 0x40000001);
    }
    Hu3DMotionShiftSpeedSet(ctrl->mdl[2], ctrl->unk48);
    ctrl->flags &= ~0x800000;
    ctrl->flags &= ~0x2000000;
    ctrl->flags &= ~0x200000;
    ctrl->flags &= ~0x40000;
    ctrl->flags |= 0x4000000;
    ctrl->cnt[2] = 0;
}

void fn_1_47AC(M791CTRL *ctrl)
{
    if ((ctrl->flags & 0x400000) || (ctrl->flags & 0x100000)) {
        ctrl->flags &= ~0x4000000;
        ctrl->flags &= ~0x40000;
    }
    else if (!(ctrl->flags & 0x80000)) {
        if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][0] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][0]) {
            Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][0], 0.0f, 0.0f, 0);
        }
        Hu3DMotionShiftSpeedSet(ctrl->mdl[2], ctrl->unk48);
        ctrl->flags &= ~0x4000000;
    }
}

void fn_1_4890(M791CTRL *ctrl)
{
    if ((ctrl->flags & 0x400000) || (ctrl->flags & 0x100000)) {
        ctrl->flags |= 0x4000000;
        ctrl->flags &= ~0x40000;
        ctrl->flags &= ~0x80000;
        ctrl->cnt[2] = 0;
    }
    else {
        switch (ctrl->cnt[2]) {
            case 0:
                if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][1] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][1]) {
                    Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][1], 0.0f, 0.0f, 0);
                }
                Hu3DMotionShiftSpeedSet(ctrl->mdl[2], ctrl->unk48);
                ctrl->flags &= ~0x40000;
                ctrl->flags |= 0x4000000;
                ctrl->cnt[2]++;
                break;
            case 1:
                if (Hu3DMotionEndCheck(ctrl->mdl[2])) {
                    if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][7] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][7]) {
                        Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][7], 0.0f, 0.0f, 0x40000001);
                    }
                    ctrl->flags &= ~0x80000;
                    ctrl->cnt[2] = 0;
                }
                break;
        }
    }
}

void fn_1_4A34(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;
    s32 se;

    switch (ctrl->cnt[2]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][2] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][2]) {
                Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][2], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[2], ctrl->unk48);
            if (ctrl->flags & 0x200) {
                ctrl->flags |= 0x1000;
            }
            if (ctrl->flags & 0x1) {
                ctrl->flags |= 0x8;
            }
            ctrl->flags &= ~0x40000;
            ctrl->cnt[2]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[2])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 2;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                se = HuAudFXPlay(0x7EA);
                SePan(se, &ctrl->pos, 1);
                ctrl->func = NULL;
                ctrl->flags &= ~0x100000;
                ctrl->cnt[2] = 0;
            }
            break;
    }
}

void fn_1_4C14(M791CTRL *ctrl)
{
    switch (ctrl->cnt[2]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][3] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][3]) {
                Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][3], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[2], ctrl->unk48);
            ctrl->flags &= ~0x40000;
            ctrl->flags |= 0x4000000;
            ctrl->cnt[2]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[2])) {
                if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][7] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][7]) {
                    Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][7], 0.0f, 0.0f, 0x40000001);
                }
                ctrl->flags &= ~0x200000;
                ctrl->cnt[2] = 0;
            }
            break;
    }
    if (ctrl->flags & 0x800000) {
        ctrl->flags &= ~0x200000;
        ctrl->cnt[2] = 0;
    }
}

void fn_1_4D8C(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;
    s32 se;

    switch (ctrl->cnt[2]) {
        case 0:
            if ((ctrl->flags & 0x800) || (ctrl->flags & 0x4)) {
                ctrl->flags &= ~0x400000;
                ctrl->cnt[2] = 0;
                break;
            }
            if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][4] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][4]) {
                Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][4], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[2], ctrl->unk48);
            if (ctrl->flags & 0x200) {
                ctrl->flags |= 0x1000;
            }
            if (ctrl->flags & 0x1) {
                ctrl->flags |= 0x8;
            }
            ctrl->cnt[2]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[2])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 2;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                se = HuAudFXPlay(0x7EA);
                SePan(se, &ctrl->pos, 1);
                ctrl->func = NULL;
                ctrl->flags &= ~0x400000;
                ctrl->cnt[2] = 0;
            }
            break;
    }
}

void fn_1_4F98(M791CTRL *ctrl)
{
    f32 timeA;
    f32 timeB;

    if (!(ctrl->flags & 0x80000)) {
        if (Hu3DMotionIDGet(ctrl->mdl[0]) == ctrl->mot[0][5]) {
            timeA = Hu3DMotionTimeGet(ctrl->mdl[0]);
        }
        else if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) == ctrl->mot[0][5]) {
            timeA = Hu3DMotionShiftTimeGet(ctrl->mdl[0]);
        }
        else {
            timeA = 0.0f;
        }
        if (Hu3DMotionIDGet(ctrl->mdl[1]) == ctrl->mot[1][5]) {
            timeB = Hu3DMotionTimeGet(ctrl->mdl[1]);
        }
        else if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) == ctrl->mot[1][5]) {
            timeB = Hu3DMotionShiftTimeGet(ctrl->mdl[1]);
        }
        else {
            timeB = 0.0f;
        }
        timeA = (timeA <= timeB) ? timeA : timeB;
        if (timeA >= 1.0f) {
            timeA += ctrl->unk4C;
        }
        Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][5], timeA, 0.0f, 0);
        Hu3DMotionShiftSpeedSet(ctrl->mdl[2], ctrl->unk4C);
        ctrl->flags &= ~0x4000000;
        ctrl->flags &= ~0x40000;
    }
}

void fn_1_5138(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;

    switch (ctrl->cnt[2]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) != ctrl->mot[2][6] && Hu3DMotionIDGet(ctrl->mdl[2]) != ctrl->mot[2][6]) {
                Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][6], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[2], ctrl->unk48);
            ctrl->cnt[2]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[2])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 2;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                ctrl->func = NULL;
                ctrl->flags &= ~0x1000000;
                ctrl->cnt[2] = 0;
            }
            break;
    }
}

/* Target model Y (second model, flag bits 9..17). */
void fn_1_52B0(M791CTRL *ctrl)
{
    if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][7] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][7]) {
        Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][7], 0.0f, 0.0f, 0x40000001);
    }
    Hu3DMotionShiftSpeedSet(ctrl->mdl[1], ctrl->unk48);
    ctrl->flags &= ~0x4000;
    ctrl->flags &= ~0x10000;
    ctrl->flags &= ~0x1000;
    ctrl->flags &= ~0x200;
    ctrl->flags |= 0x20000;
    ctrl->cnt[1] = 0;
}

void fn_1_5384(M791CTRL *ctrl)
{
    if ((ctrl->flags & 0x2000) || (ctrl->flags & 0x800)) {
        ctrl->flags &= ~0x20000;
        ctrl->flags &= ~0x200;
    }
    else if (!(ctrl->flags & 0x400)) {
        if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][0] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][0]) {
            Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][0], 0.0f, 0.0f, 0);
        }
        Hu3DMotionShiftSpeedSet(ctrl->mdl[1], ctrl->unk48);
        ctrl->flags &= ~0x20000;
    }
}

void fn_1_5468(M791CTRL *ctrl)
{
    if ((ctrl->flags & 0x2000) || (ctrl->flags & 0x800)) {
        ctrl->flags |= 0x20000;
        ctrl->flags &= ~0x200;
        ctrl->flags &= ~0x400;
        ctrl->cnt[1] = 0;
    }
    else {
        switch (ctrl->cnt[1]) {
            case 0:
                if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][1] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][1]) {
                    Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][1], 0.0f, 0.0f, 0);
                }
                Hu3DMotionShiftSpeedSet(ctrl->mdl[1], ctrl->unk48);
                ctrl->flags &= ~0x200;
                ctrl->flags |= 0x20000;
                ctrl->cnt[1]++;
                break;
            case 1:
                if (Hu3DMotionEndCheck(ctrl->mdl[1])) {
                    if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][7] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][7]) {
                        Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][7], 0.0f, 0.0f, 0x40000001);
                    }
                    ctrl->flags &= ~0x400;
                    ctrl->cnt[1] = 0;
                }
                break;
        }
    }
}

void fn_1_560C(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;
    s32 se;

    switch (ctrl->cnt[1]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][2] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][2]) {
                Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][2], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[1], ctrl->unk48);
            if (ctrl->flags & 0x1) {
                ctrl->flags |= 0x8;
            }
            if (ctrl->flags & 0x40000) {
                ctrl->flags |= 0x200000;
            }
            ctrl->flags &= ~0x200;
            ctrl->cnt[1]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[1])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 1;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                se = HuAudFXPlay(0x7EA);
                SePan(se, &ctrl->pos, 1);
                ctrl->func = NULL;
                ctrl->flags &= ~0x800;
                ctrl->cnt[1] = 0;
            }
            break;
    }
}

void fn_1_57EC(M791CTRL *ctrl)
{
    switch (ctrl->cnt[1]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][3] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][3]) {
                Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][3], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[1], ctrl->unk48);
            ctrl->flags &= ~0x200;
            ctrl->flags |= 0x20000;
            ctrl->cnt[1]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[1])) {
                if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][7] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][7]) {
                    Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][7], 0.0f, 0.0f, 0x40000001);
                }
                ctrl->flags &= ~0x1000;
                ctrl->cnt[1] = 0;
            }
            break;
    }
    if (ctrl->flags & 0x4000) {
        ctrl->flags &= ~0x1000;
        ctrl->cnt[2] = 0;
    }
}

void fn_1_5964(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;
    s32 se;

    switch (ctrl->cnt[1]) {
        case 0:
            if ((ctrl->flags & 0x100000) || (ctrl->flags & 0x4)) {
                ctrl->flags &= ~0x2000;
                ctrl->cnt[1] = 0;
                break;
            }
            if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][4] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][4]) {
                Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][4], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[1], ctrl->unk48);
            if (ctrl->flags & 0x1) {
                ctrl->flags |= 0x8;
            }
            if (ctrl->flags & 0x40000) {
                ctrl->flags |= 0x200000;
            }
            ctrl->cnt[1]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[1])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 1;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                se = HuAudFXPlay(0x7EA);
                SePan(se, &ctrl->pos, 1);
                ctrl->func = NULL;
                ctrl->flags &= ~0x2000;
                ctrl->cnt[1] = 0;
            }
            break;
    }
}

void fn_1_5B70(M791CTRL *ctrl)
{
    f32 timeA;
    f32 timeB;

    if (!(ctrl->flags & 0x400)) {
        if (Hu3DMotionIDGet(ctrl->mdl[0]) == ctrl->mot[0][5]) {
            timeA = Hu3DMotionTimeGet(ctrl->mdl[0]);
        }
        else if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) == ctrl->mot[0][5]) {
            timeA = Hu3DMotionShiftTimeGet(ctrl->mdl[0]);
        }
        else {
            timeA = 0.0f;
        }
        if (Hu3DMotionIDGet(ctrl->mdl[2]) == ctrl->mot[2][5]) {
            timeB = Hu3DMotionTimeGet(ctrl->mdl[2]);
        }
        else if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) == ctrl->mot[2][5]) {
            timeB = Hu3DMotionShiftTimeGet(ctrl->mdl[2]);
        }
        else {
            timeB = 0.0f;
        }
        timeA = (timeA <= timeB) ? timeA : timeB;
        if (timeA >= 1.0f) {
            timeA += ctrl->unk4C;
        }
        Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][5], timeA, 0.0f, 0);
        Hu3DMotionShiftSpeedSet(ctrl->mdl[1], ctrl->unk4C);
        ctrl->flags &= ~0x20000;
        ctrl->flags &= ~0x200;
    }
}

void fn_1_5D10(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;

    switch (ctrl->cnt[1]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) != ctrl->mot[1][6] && Hu3DMotionIDGet(ctrl->mdl[1]) != ctrl->mot[1][6]) {
                Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][6], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[1], ctrl->unk48);
            ctrl->cnt[1]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[1])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 1;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                ctrl->func = NULL;
                ctrl->flags &= ~0x8000;
                ctrl->cnt[1] = 0;
            }
            break;
    }
}

/* Target model X (first model, flag bits 0..8). */
void fn_1_5E88(M791CTRL *ctrl)
{
    if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][7] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][7]) {
        Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][7], 0.0f, 0.0f, 0x40000001);
    }
    Hu3DMotionShiftSpeedSet(ctrl->mdl[0], ctrl->unk48);
    ctrl->flags &= ~0x20;
    ctrl->flags &= ~0x80;
    ctrl->flags &= ~0x8;
    ctrl->flags &= ~0x1;
    ctrl->flags |= 0x100;
    ctrl->cnt[0] = 0;
}

void fn_1_5F5C(M791CTRL *ctrl)
{
    if ((ctrl->flags & 0x10) || (ctrl->flags & 0x4)) {
        ctrl->flags &= ~0x100;
        ctrl->flags &= ~0x1;
    }
    else if (!(ctrl->flags & 0x2)) {
        if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][0] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][0]) {
            Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][0], 0.0f, 0.0f, 0);
        }
        Hu3DMotionShiftSpeedSet(ctrl->mdl[0], ctrl->unk48);
        ctrl->flags &= ~0x100;
    }
}

void fn_1_6040(M791CTRL *ctrl)
{
    if ((ctrl->flags & 0x10) || (ctrl->flags & 0x4)) {
        ctrl->flags |= 0x100;
        ctrl->flags &= ~0x1;
        ctrl->flags &= ~0x2;
        ctrl->cnt[0] = 0;
    }
    else {
        switch (ctrl->cnt[0]) {
            case 0:
                if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][1] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][1]) {
                    Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][1], 0.0f, 0.0f, 0);
                }
                Hu3DMotionShiftSpeedSet(ctrl->mdl[0], ctrl->unk48);
                ctrl->flags &= ~0x1;
                ctrl->flags |= 0x100;
                ctrl->cnt[0]++;
                break;
            case 1:
                if (Hu3DMotionEndCheck(ctrl->mdl[0])) {
                    if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][7] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][7]) {
                        Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][7], 0.0f, 0.0f, 0x40000001);
                    }
                    ctrl->flags &= ~0x2;
                    ctrl->cnt[0] = 0;
                }
                break;
        }
    }
}

void fn_1_61E4(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;
    s32 se;

    switch (ctrl->cnt[0]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][2] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][2]) {
                Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][2], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[0], ctrl->unk48);
            if (ctrl->flags & 0x200) {
                ctrl->flags |= 0x1000;
            }
            if (ctrl->flags & 0x40000) {
                ctrl->flags |= 0x200000;
            }
            ctrl->flags &= ~0x1;
            ctrl->cnt[0]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[0])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 0;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                se = HuAudFXPlay(0x7EA);
                SePan(se, &ctrl->pos, 1);
                ctrl->func = NULL;
                ctrl->flags &= ~0x4;
                ctrl->cnt[0] = 0;
            }
            break;
    }
}

void fn_1_63C4(M791CTRL *ctrl)
{
    switch (ctrl->cnt[0]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][3] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][3]) {
                Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][3], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[0], ctrl->unk48);
            ctrl->flags &= ~0x1;
            ctrl->flags |= 0x100;
            ctrl->cnt[0]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[0])) {
                if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][7] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][7]) {
                    Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][7], 0.0f, 0.0f, 0x40000001);
                }
                ctrl->flags &= ~0x8;
                ctrl->cnt[0] = 0;
            }
            break;
    }
    if (ctrl->flags & 0x20) {
        ctrl->flags &= ~0x8;
        ctrl->cnt[2] = 0;
    }
}

void fn_1_653C(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;
    s32 se;

    switch (ctrl->cnt[0]) {
        case 0:
            if ((ctrl->flags & 0x100000) || (ctrl->flags & 0x800)) {
                ctrl->flags &= ~0x10;
                ctrl->cnt[0] = 0;
                break;
            }
            if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][4] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][4]) {
                Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][4], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[0], ctrl->unk48);
            if (ctrl->flags & 0x200) {
                ctrl->flags |= 0x1000;
            }
            if (ctrl->flags & 0x40000) {
                ctrl->flags |= 0x200000;
            }
            ctrl->cnt[0]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[0])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 0;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                se = HuAudFXPlay(0x7EA);
                SePan(se, &ctrl->pos, 1);
                ctrl->func = NULL;
                ctrl->flags &= ~0x10;
                ctrl->cnt[0] = 0;
            }
            break;
    }
}

void fn_1_6748(M791CTRL *ctrl)
{
    f32 timeA;
    f32 timeB;

    if (!(ctrl->flags & 0x2)) {
        if (Hu3DMotionIDGet(ctrl->mdl[2]) == ctrl->mot[2][5]) {
            timeA = Hu3DMotionTimeGet(ctrl->mdl[2]);
        }
        else if (Hu3DMotionShiftIDGet(ctrl->mdl[2]) == ctrl->mot[2][5]) {
            timeA = Hu3DMotionShiftTimeGet(ctrl->mdl[2]);
        }
        else {
            timeA = 0.0f;
        }
        if (Hu3DMotionIDGet(ctrl->mdl[1]) == ctrl->mot[1][5]) {
            timeB = Hu3DMotionTimeGet(ctrl->mdl[1]);
        }
        else if (Hu3DMotionShiftIDGet(ctrl->mdl[1]) == ctrl->mot[1][5]) {
            timeB = Hu3DMotionShiftTimeGet(ctrl->mdl[1]);
        }
        else {
            timeB = 0.0f;
        }
        timeA = (timeA <= timeB) ? timeA : timeB;
        if (timeA >= 1.0f) {
            timeA += ctrl->unk4C;
        }
        Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][5], timeA, 0.0f, 0);
        Hu3DMotionShiftSpeedSet(ctrl->mdl[0], ctrl->unk4C);
        ctrl->flags &= ~0x100;
        ctrl->flags &= ~0x1;
    }
}

void fn_1_68E8(M791CTRL *ctrl)
{
    M791AUX *aux;
    M791PLAYER *player;

    switch (ctrl->cnt[0]) {
        case 0:
            if (Hu3DMotionShiftIDGet(ctrl->mdl[0]) != ctrl->mot[0][6] && Hu3DMotionIDGet(ctrl->mdl[0]) != ctrl->mot[0][6]) {
                Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][6], 0.0f, 0.0f, 0);
            }
            Hu3DMotionShiftSpeedSet(ctrl->mdl[0], ctrl->unk48);
            ctrl->cnt[0]++;
            break;
        case 1:
            if (Hu3DMotionEndCheck(ctrl->mdl[0])) {
                aux = lbl_1_bss_48[ctrl->no]->data;
                aux->state = 0;
                aux->func = AuxShow;
                player = lbl_1_bss_8[ctrl->no]->data;
                player->rot.y = 0.0f;
                player->flags |= 0x20;
                player->func = PlayerKnockout;
                ctrl->func = NULL;
                ctrl->flags &= ~0x40;
                ctrl->cnt[0] = 0;
            }
            break;
    }
}

void CtrlLinkBits(M791CTRL *ctrl)
{
    if (ctrl->flags & 0x1) {
        ctrl->flags |= 0x4;
    }
    if (ctrl->flags & 0x200) {
        ctrl->flags |= 0x800;
    }
    if (ctrl->flags & 0x40000) {
        ctrl->flags |= 0x100000;
    }
}

/* Starts the knocked-out state of a fighter. */
void PlayerKnockout(M791PLAYER *player)
{
    M791CTRL *ctrl;

    ctrl = lbl_1_bss_28[player->no]->data;
    CharMotionShiftSet(player->charNo, player->mot[5], 0.0f, 4.0f, 0x40000001);
    Hu3DModelAttrReset(player->mdlShadow, 1);
    Hu3DLLightColorSet(player->mdl, player->light, 0, 0, 0, 0xFF);
    Hu3DModelAmbSet(player->mdl, 0.5f, 0.5f, 0.5f);
    player->flags &= ~0xF;
    player->flags |= 0x10;
    player->phase = 0;
    player->timer = 0.0f;
    player->func = PlayerKnockoutWait;
    ctrl->state = 1;
}

/* Knocked-out state: waits, then recovers. */
void PlayerKnockoutWait(M791PLAYER *player)
{
    M791CTRL *ctrl;
    s32 se;

    ctrl = lbl_1_bss_28[player->no]->data;
    switch (player->phase) {
        case 0:
            if (player->timer > 60.0f) {
                Hu3DModelAmbSet(player->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DLLightColorSet(player->mdl, player->light, 0xC0, 0xC0, 0xC0, 0xFF);
                Hu3DModelAttrSet(player->mdlShadow, 1);
                CharMotionShiftSet(player->charNo, player->mot[6], 0.0f, 4.0f, 0x40000001);
                player->phase++;
            }
            break;
        case 1:
            if (player->timer > 120.0f) {
                Hu3DModelAttrReset(ctrl->mdl[4], 0x40000002);
                se = HuAudFXPlay(0x7EB);
                SePan(se, &ctrl->pos, 1);
                player->phase++;
            }
            break;
        case 2:
            ctrl->state = 0;
            player->func = NULL;
            player->phase = 0;
            player->timer = 0.0f;
            break;
    }
    player->timer += 1.0f;
}

/* Creates the reaction object (four feedback models) for slot "no". */
void AuxCreate(s32 no)
{
    OMOBJ *obj;
    M791AUX *aux;

    OSReport("EFFECTINIT\n");
    obj = omAddObjEx(lbl_1_bss_0, 0x104, 0, 0, 4, AuxObjFunc);
    lbl_1_bss_48[no] = obj;
    aux = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M791AUX), HU_MEMNUM_OVL);
    obj->data = aux;
    memset(aux, 0, sizeof(M791AUX));
    aux->mdl[0] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90004, HU_MEMNUM_OVL, HEAP_DATA));
    aux->mdl[1] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90003, HU_MEMNUM_OVL, HEAP_DATA));
    aux->mdl[2] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90005, HU_MEMNUM_OVL, HEAP_DATA));
    aux->mdl[3] = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90006, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(aux->mdl[0], 1);
    Hu3DModelAttrSet(aux->mdl[1], 1);
    Hu3DModelAttrSet(aux->mdl[2], 1);
    Hu3DModelAttrSet(aux->mdl[3], 1);
    Hu3DModelAttrSet(aux->mdl[0], 0x40000001);
    Hu3DModelAttrSet(aux->mdl[1], 0x40000001);
    Hu3DModelAttrSet(aux->mdl[2], 0x40000001);
    Hu3DModelAttrSet(aux->mdl[3], 0x40000001);
    if (no < 4) {
        aux->pos.x = (no % 2 != 0) ? 185.0f : -510.0f;
        aux->pos.y = (no / 2 != 0) ? 0.0f : 430.0f;
        aux->pos.z = 0.0f;
    }
    else {
        aux->pos.x = ((no - 4) % 2 != 0) ? 510.0f : -185.0f;
        aux->pos.y = ((no - 4) / 2 != 0) ? 0.0f : 430.0f;
        aux->pos.z = 0.0f;
    }
    Hu3DModelPosSet(aux->mdl[1], aux->pos.x, aux->pos.y, aux->pos.z);
    Hu3DModelPosSet(aux->mdl[0], aux->pos.x, aux->pos.y, aux->pos.z);
    Hu3DModelPosSet(aux->mdl[2], aux->pos.x, aux->pos.y, aux->pos.z);
    Hu3DModelPosSet(aux->mdl[3], aux->pos.x, aux->pos.y, aux->pos.z);
}

void AuxObjFunc(OMOBJ *obj)
{
    M791AUX *aux = obj->data;
    void (*func)(M791AUX *);

    if (aux->func) {
        func = aux->func;
        func(aux);
    }
}

void AuxHide(M791AUX *aux);

/* Shows the feedback model for the current state. */
void AuxShow(M791AUX *aux)
{
    aux->timer = 0.0f;
    switch (aux->state) {
        case 0:
            Hu3DModelAttrReset(aux->mdl[1], 1);
            aux->func = AuxHide;
            break;
        case 1:
            Hu3DModelAttrReset(aux->mdl[0], 1);
            aux->func = AuxHide;
            break;
        case 2:
            Hu3DModelAttrReset(aux->mdl[2], 1);
            aux->func = AuxHide;
            break;
        case 3:
            Hu3DModelAttrReset(aux->mdl[3], 1);
            aux->func = AuxHide;
            break;
    }
}

/* Hides the feedback model after a second. */
void AuxHide(M791AUX *aux)
{
    if (aux->timer > 60.0f) {
        switch (aux->state) {
            case 0:
                Hu3DModelAttrSet(aux->mdl[1], 1);
                aux->func = NULL;
                aux->timer = 0.0f;
                break;
            case 1:
                Hu3DModelAttrSet(aux->mdl[0], 1);
                aux->func = NULL;
                aux->timer = 0.0f;
                break;
            case 2:
                Hu3DModelAttrSet(aux->mdl[2], 1);
                aux->func = NULL;
                aux->timer = 0.0f;
                break;
            case 3:
                Hu3DModelAttrSet(aux->mdl[3], 1);
                aux->func = NULL;
                aux->timer = 0.0f;
                break;
        }
        return;
    }
    else {
        aux->timer += 1.0f;
    }
}

void MapObjFunc(OMOBJ *obj);

/* Creates the stage model. */
void MapCreate(void)
{
    OMOBJ *obj;
    s16 *work;
    s16 mdl;

    OSReport("MAPINIT\n");
    obj = omAddObjEx(lbl_1_bss_0, 0x103, 0, 0, 3, MapObjFunc);
    work = HuMemDirectMallocNum(HEAP_SYSTEM, 2, HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, 2);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA90000, HU_MEMNUM_OVL, HEAP_DATA));
}

void MapObjFunc(OMOBJ *obj)
{
}

/* Camera shots: pos/target pairs. Shot 0 is the start, 1..4 the winner views, 5 the end of the intro. */
M791CAMPOS lbl_1_data_268[6] = {
    { { -346.82f, 670.835f, 20350.0f }, { -346.82f, 670.835f, -19457.0f } },
    { { -346.82f, 670.835f, 24350.0f }, { -346.82f, 670.835f, -19457.0f } },
    { { 346.82f, 670.835f, 24350.0f }, { 346.82f, 670.835f, -19457.0f } },
    { { -346.82f, 240.835f, 24350.0f }, { -346.82f, 240.835f, -19457.0f } },
    { { 346.82f, 240.835f, 24350.0f }, { 346.82f, 240.835f, -19457.0f } },
    { { 0.0f, 470.0f, 36179.6f }, { 0.0f, 470.0f, 7.52f } },
};

/* Creates the camera and its controller object. */
void CameraCreate(void)
{
    OMOBJ *obj;
    M791CAM *cam;

    OSReport("CAMERAINIT\n");
    obj = omAddObjEx(lbl_1_bss_0, 0x105, 0, 0, 3, CameraObjFunc);
    lbl_1_bss_68 = obj;
    cam = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M791CAM), HU_MEMNUM_OVL);
    obj->data = cam;
    memset(cam, 0, sizeof(M791CAM));
    cam->fov = 2.0f;
    cam->pos.x = lbl_1_data_268[0].pos.x;
    cam->pos.y = lbl_1_data_268[0].pos.y;
    cam->pos.z = lbl_1_data_268[0].pos.z;
    cam->up.x = 0.0f;
    cam->up.y = 1.0f;
    cam->up.z = 0.0f;
    cam->target.x = lbl_1_data_268[0].target.x;
    cam->target.y = lbl_1_data_268[0].target.y;
    cam->target.z = lbl_1_data_268[0].target.z;
    cam->func = CameraIntro;
    Hu3DCameraCreate(1);
    Hu3DCameraPerspectiveSet(1, cam->fov, 200.0f, 40000.0f, 1.2f);
    Hu3DCameraPosSetV(1, &cam->pos, &cam->up, &cam->target);
    Hu3DCameraScissorSet(1, 0, 0, 640, 480);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.1f, 1.0f);
}

/* Intro camera: waits for the wipe, pans to the final view, then ends the init phase. */
void CameraIntro(M791CAM *cam)
{
    if (WipeCheckEnd() == 0) {
        if (!cam->timer) {
            cam->posStep.x = (lbl_1_data_268[5].pos.x - cam->pos.x) / 60.0f;
            cam->posStep.y = (lbl_1_data_268[5].pos.y - cam->pos.y) / 60.0f;
            cam->posStep.z = (lbl_1_data_268[5].pos.z - cam->pos.z) / 60.0f;
            cam->targetStep.x = (lbl_1_data_268[5].target.x - cam->target.x) / 60.0f;
            cam->targetStep.y = (lbl_1_data_268[5].target.y - cam->target.y) / 60.0f;
            cam->targetStep.z = (lbl_1_data_268[5].target.z - cam->target.z) / 60.0f;
        }
        if (cam->timer > 300.0f && cam->timer <= 360.0f) {
            cam->pos.x += cam->posStep.x;
            cam->pos.y += cam->posStep.y;
            cam->pos.z += cam->posStep.z;
            cam->target.x += cam->targetStep.x;
            cam->target.y += cam->targetStep.y;
            cam->target.z += cam->targetStep.z;
        }
        else if (cam->timer > 360.0f) {
            cam->func = NULL;
            cam->timer = 0.0f;
            MgSeqModeNext();
            return;
        }
        cam->timer += 1.0f;
    }
}

/* Camera move to the shot "cam->idx" over 60 frames. */
void CameraToShot(M791CAM *cam)
{
    if (!cam->timer) {
        cam->posStep.x = (lbl_1_data_268[cam->idx].pos.x - cam->pos.x) / 60.0f;
        cam->posStep.y = (lbl_1_data_268[cam->idx].pos.y - cam->pos.y) / 60.0f;
        cam->posStep.z = (lbl_1_data_268[cam->idx].pos.z - cam->pos.z) / 60.0f;
        cam->targetStep.x = (lbl_1_data_268[cam->idx].target.x - cam->target.x) / 60.0f;
        cam->targetStep.y = (lbl_1_data_268[cam->idx].target.y - cam->target.y) / 60.0f;
        cam->targetStep.z = (lbl_1_data_268[cam->idx].target.z - cam->target.z) / 60.0f;
    }
    if (cam->timer > 0.0f && cam->timer <= 60.0f) {
        cam->pos.x += cam->posStep.x;
        cam->pos.y += cam->posStep.y;
        cam->pos.z += cam->posStep.z;
        cam->target.x += cam->targetStep.x;
        cam->target.y += cam->targetStep.y;
        cam->target.z += cam->targetStep.z;
    }
    else if (cam->timer > 60.0f) {
        cam->func = NULL;
        cam->timer = 0.0f;
        return;
    }
    cam->timer += 1.0f;
}

void CameraObjFunc(OMOBJ *obj)
{
    M791CAM *cam = obj->data;
    void (*func)(M791CAM *);

    if (cam && cam->func) {
        func = cam->func;
        func(cam);
    }
    Hu3DCameraPosSetV(1, &cam->pos, &cam->up, &cam->target);
}

/* Debug camera: moves the camera with the first pad. Not referenced. */
void CameraDebug(OMOBJ *obj)
{
    M791CAM *cam = obj->data;

    if (HuPadBtn[0] & 0x8) {
        cam->pos.y += 10.0f;
        cam->target.y += 10.0f;
    }
    if (HuPadBtn[0] & 0x4) {
        cam->pos.y -= 10.0f;
        cam->target.y -= 10.0f;
    }
    if (HuPadBtn[0] & 0x2) {
        cam->pos.x += 10.0f;
        cam->target.x += 10.0f;
    }
    if (HuPadBtn[0] & 0x1) {
        cam->pos.x -= 10.0f;
        cam->target.x -= 10.0f;
    }
    if (HuPadBtn[0] & 0x400) {
        cam->pos.z += 100.0f;
        cam->target.z += 100.0f;
    }
    if (HuPadBtn[0] & 0x800) {
        cam->pos.z -= 100.0f;
        cam->target.z -= 100.0f;
    }
    Hu3DCameraPosSetV(1, &cam->pos, &cam->up, &cam->target);
}

void GameWaitMain(OMOBJ *obj);

/* Creates the game manager object. */
void GameCreate(void)
{
    OMOBJ *obj;
    M791GAME *game;

    OSReport("GAMEINIT\n");
    obj = omAddObjEx(lbl_1_bss_0, 0x100, 0, 0, 0, GameDemo);
    lbl_1_bss_70 = obj;
    game = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M791GAME), HU_MEMNUM_OVL);
    obj->data = game;
    memset(game, 0, sizeof(M791GAME));
    game->state = -1;
    game->limit = 60.0f;
    if (_CheckFlag(0x30005)) {
        game->flags |= 0x2;
    }
}

/* Intro demo: team 0 shows each of the controls, one per timer step. */
void GameDemo(OMOBJ *obj)
{
    s32 i = 0;
    M791GAME *game;
    M791PLAYER *player;
    M791CTRL *ctrl;

    game = obj->data;
    if (WipeCheckEnd() == 0) {
        for (i = 0; i < 8; i++) {
            player = lbl_1_bss_8[i]->data;
            ctrl = lbl_1_bss_28[player->no]->data;
            if (player->grp == 0) {
                switch (player->phase) {
                    case 0:
                        if (game->elapsed > 30.0f) {
                            ctrl->flags |= 0x1;
                            HuAudFXPlay(0x7E7);
                            player->phase++;
                        }
                        break;
                    case 1:
                        if (game->elapsed > 50.0f) {
                            player->rot.y = -90.0f;
                            CharMotionShiftSet(player->charNo, player->mot[2], 0.0f, 4.0f, 0);
                            Hu3DMotionShiftSpeedSet(player->mdl, 2.0f);
                            player->func = PlayerAttack;
                            player->state = 4;
                            player->phase++;
                        }
                        break;
                    case 2:
                        if (game->elapsed > 100.0f) {
                            ctrl->flags |= 0x40000;
                            HuAudFXPlay(0x7E7);
                            player->phase++;
                        }
                        break;
                    case 3:
                        if (game->elapsed > 120.0f) {
                            player->rot.y = 0.0f;
                            CharMotionShiftSet(player->charNo, player->mot[3], 0.0f, 4.0f, 0);
                            Hu3DMotionShiftSpeedSet(player->mdl, 1.0f);
                            player->func = PlayerAttack;
                            player->state = 2;
                            player->phase++;
                        }
                        break;
                    case 4:
                        if (game->elapsed > 150.0f) {
                            ctrl->flags |= 0x804020;
                            HuAudFXPlay(0x7E8);
                            player->phase++;
                        }
                        break;
                    case 5:
                        if (game->elapsed > 180.0f) {
                            player->rot.y = 0.0f;
                            CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, 0);
                            Hu3DMotionShiftSpeedSet(player->mdl, 2.0f);
                            player->func = PlayerAttack;
                            player->state = 1;
                            player->phase++;
                        }
                        break;
                    case 6:
                        if (game->elapsed > 300.0f) {
                            player->flags &= ~0xF;
                            player->phase = 0;
                            ctrl->flags |= 0x2010080;
                            player->rot.y = 0.0f;
                            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                            Hu3DMotionShiftSpeedSet(player->mdl, 1.0f);
                            obj->objFunc = GameWaitMain;
                        }
                        break;
                    case 7:
                        break;
                }
            }
        }
        game->elapsed += 1.0f;
    }
}

void GameMain(OMOBJ *obj);

void GameWaitMain(OMOBJ *obj)
{
    M791GAME *game = obj->data;

    if (MgSeqModeGet() == 5) {
        game->elapsed = 0.0f;
        obj->objFunc = GameMain;
    }
}

s32 GameCheckEnd(OMOBJ *obj);
void GameNextRound(M791GAME *game);

/* Main loop: each round the CPU/players answer the shown control before the timer runs out. */
void GameMain(OMOBJ *obj)
{
    s32 i = 0;
    M791GAME *game;
    M791PLAYER *player;
    M791CTRL *ctrl;

    game = obj->data;
    switch (game->phase) {
        case 0:
            if (GameCheckEnd(obj) != 0) {
                return;
            }
            for (i = 0; i < 8; i++) {
                player = lbl_1_bss_8[i]->data;
                if (!(player->flags & 0x40)) {
                    player->flags &= ~0x10;
                }
                if (player->flags & 0x8) {
                    player->flags &= ~0x8;
                }
            }
            GameNextRound(game);
            game->phase++;
            break;
        case 1:
            if (game->elapsed > game->limit) {
                for (i = 0; i < 8; i++) {
                    ctrl = lbl_1_bss_28[i]->data;
                    player = lbl_1_bss_8[i]->data;
                    if (ctrl->flags & 0x1) {
                        ctrl->flags |= 0x4;
                    }
                    if (ctrl->flags & 0x200) {
                        ctrl->flags |= 0x800;
                    }
                    if (ctrl->flags & 0x40000) {
                        ctrl->flags |= 0x100000;
                    }
                }
                game->phase = 0;
                game->elapsed = 0.0f;
            }
            break;
    }
    game->elapsed += 1.0f;
}

/* Coin bonus for a winning fighter (not in the flagged mode). */
static inline void M791GiveBonus(s32 no)
{
    if (!_CheckFlag(0x10010)) {
        GwPlayer[no].mgCoinBonus = 10;
    }
}

/* Checks how many fighters are out. Ends the round with a winning team (or a draw) and
 * returns 1 when the game is decided. */
s32 GameCheckEnd(OMOBJ *obj)
{
    s32 i = 0;
    s32 outCount = 0;
    s32 remain[8];
    s32 unused = 0;
    s32 alive = 0;
    M791GAME *game;
    M791PLAYER *p0;
    M791PLAYER *p1;

    game = obj->data;
    for (i = 0; i < 8; i++) {
        p0 = lbl_1_bss_8[i]->data;
        if (p0->flags & 0x40) {
            outCount++;
        }
        else {
            remain[alive++] = p0->no;
        }
    }
    switch (outCount) {
        case 6:
            p0 = lbl_1_bss_8[remain[0]]->data;
            p1 = lbl_1_bss_8[remain[1]]->data;
            if (!(game->flags & 0x2) && p0->partner == p1->no) {
                p0->flags |= 0x80;
                p1->flags |= 0x80;
                game->winTeam = p0->grp + 1;
                MgSeq8PWinSet(p0->charNo, p1->charNo, -1, -1, -1, -1, -1, -1);
                M791GiveBonus(p0->no);
                M791GiveBonus(p1->no);
                MgSeqModeNext();
                obj->objFunc = GameWinner;
                return 1;
            }
            break;
        case 7:
            p0 = lbl_1_bss_8[remain[0]]->data;
            p1 = lbl_1_bss_8[p0->partner]->data;
            p0->flags |= 0x80;
            p1->flags |= 0x80;
            game->winTeam = p0->grp + 1;
            if (game->flags & 0x2) {
                MgSeq8PWinSet(p0->charNo, -1, -1, -1, -1, -1, -1, -1);
                M791GiveBonus(p0->no);
                MgSeqModeNext();
                obj->objFunc = GameWinner;
                return 1;
            }
            if (p0->no > p1->no) {
                p1 = lbl_1_bss_8[remain[0]]->data;
                p0 = lbl_1_bss_8[p1->partner]->data;
            }
            MgSeq8PWinSet(p0->charNo, p1->charNo, -1, -1, -1, -1, -1, -1);
            M791GiveBonus(p0->no);
            M791GiveBonus(p1->no);
            MgSeqModeNext();
            obj->objFunc = GameWinner;
            return 1;
        case 8:
            game->flags |= 0x1;
            game->winTeam = -1;
            MgSeqDrawSet();
            MgSeqModeNext();
            obj->objFunc = GameWinner;
            return 1;
    }
    return 0;
}

/* Pre-win presentation: waits for the reactions to end, moves the camera to the winning team and
 * plays the victory motions, then advances the sequencer. */
void GameWinner(OMOBJ *obj)
{
    s32 i = 0;
    M791GAME *game;
    M791CAM *cam;
    M791PLAYER *player;
    M791PLAYER *partner;
    M791CTRL *ctrl;
    s32 se;

    game = obj->data;
    cam = lbl_1_bss_68->data;
    if (MgSeqModeGet() == 7) {
        if (game->flags & 0x1) {
            obj->objFunc = NULL;
            MgSeqModeNext();
            return;
        }
        switch (game->phase) {
            case 0:
                MgSeqModeChangeOff();
                game->phase++;
                break;
            case 1:
                for (i = 0; i < 8; i++) {
                    player = lbl_1_bss_8[i]->data;
                    ctrl = lbl_1_bss_28[player->no]->data;
                    if (ctrl->state != 0) {
                        return;
                    }
                }
                cam->idx = game->winTeam;
                cam->func = CameraToShot;
                game->phase++;
                break;
            case 2:
                for (i = 0; i < 8; i++) {
                    player = lbl_1_bss_8[i]->data;
                    if (player->flags & 0x80) {
                        break;
                    }
                }
                partner = lbl_1_bss_8[player->partner]->data;
                for (i = 0; i < 2; i++) {
                    if (i == 0) {
                        ctrl = lbl_1_bss_28[player->no]->data;
                    }
                    else {
                        ctrl = lbl_1_bss_28[partner->no]->data;
                    }
                    if (Hu3DMotionIDGet(ctrl->mdl[2]) == ctrl->mot[2][5]) {
                        Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][6], 0.0f, 0.0f, 0);
                    }
                    else {
                        Hu3DMotionShiftSet(ctrl->mdl[2], ctrl->mot[2][4], 0.0f, 0.0f, 0);
                    }
                    if (Hu3DMotionIDGet(ctrl->mdl[0]) == ctrl->mot[0][5]) {
                        Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][6], 0.0f, 0.0f, 0);
                    }
                    else {
                        Hu3DMotionShiftSet(ctrl->mdl[0], ctrl->mot[0][4], 0.0f, 0.0f, 0);
                    }
                    if (Hu3DMotionIDGet(ctrl->mdl[1]) == ctrl->mot[1][5]) {
                        Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][6], 0.0f, 0.0f, 0);
                    }
                    else {
                        Hu3DMotionShiftSet(ctrl->mdl[1], ctrl->mot[1][4], 0.0f, 0.0f, 0);
                    }
                }
                if (!(game->flags & 0x2)) {
                    if (player->flags & 0x40) {
                        ctrl = lbl_1_bss_28[player->no]->data;
                        Hu3DModelAttrSet(ctrl->mdl[4], 0x40000004);
                        Hu3DModelAttrReset(ctrl->mdl[4], 0x40000002);
                        Hu3DMotionSpeedSet(ctrl->mdl[4], 1.0f);
                        se = HuAudFXPlay(0x7EC);
                        SePan(se, &ctrl->pos, 1);
                    }
                    if (partner->flags & 0x40) {
                        ctrl = lbl_1_bss_28[partner->no]->data;
                        Hu3DModelAttrSet(ctrl->mdl[4], 0x40000004);
                        Hu3DModelAttrReset(ctrl->mdl[4], 0x40000002);
                        Hu3DMotionSpeedSet(ctrl->mdl[4], 1.0f);
                        se = HuAudFXPlay(0x7EC);
                        SePan(se, &ctrl->pos, 1);
                    }
                }
                if (Hu3DMotionIDGet(player->mdl) != player->mot[0]) {
                    CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                }
                if (Hu3DMotionIDGet(partner->mdl) != partner->mot[0]) {
                    CharMotionShiftSet(partner->charNo, partner->mot[0], 0.0f, 4.0f, 0x40000001);
                }
                player->rot.y = 0.0f;
                partner->rot.y = 0.0f;
                game->phase++;
                break;
            case 3:
                if (game->elapsed > 90.0f) {
                    for (i = 0; i < 8; i++) {
                        player = lbl_1_bss_8[i]->data;
                        if (player->flags & 0x80) {
                            break;
                        }
                    }
                    partner = lbl_1_bss_8[player->partner]->data;
                    if (game->flags & 0x2) {
                        if (!(player->flags & 0x40)) {
                            CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, 0);
                        }
                        if (!(partner->flags & 0x40)) {
                            CharMotionShiftSet(partner->charNo, partner->mot[1], 0.0f, 4.0f, 0);
                        }
                    }
                    else {
                        CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, 0);
                        CharMotionShiftSet(partner->charNo, partner->mot[1], 0.0f, 4.0f, 0);
                    }
                    game->phase++;
                }
                for (i = 0; i < 8; i++) {
                    player = lbl_1_bss_8[i]->data;
                    if (player->flags & 0x80) {
                        break;
                    }
                }
                partner = lbl_1_bss_8[player->partner]->data;
                for (i = 0; i < 2; i++) {
                    if (i == 0) {
                        ctrl = lbl_1_bss_28[player->no]->data;
                    }
                    else {
                        ctrl = lbl_1_bss_28[partner->no]->data;
                    }
                    if (Hu3DMotionTimeGet(ctrl->mdl[2]) >= 10.0f) {
                        Hu3DModelAttrSet(ctrl->mdl[2], 0x40000002);
                    }
                    if (Hu3DMotionTimeGet(ctrl->mdl[0]) >= 10.0f) {
                        Hu3DModelAttrSet(ctrl->mdl[0], 0x40000002);
                    }
                    if (Hu3DMotionTimeGet(ctrl->mdl[1]) >= 10.0f) {
                        Hu3DModelAttrSet(ctrl->mdl[1], 0x40000002);
                    }
                }
                game->elapsed += 1.0f;
                break;
            case 4:
                MgSeqModeNext();
                obj->objFunc = NULL;
            	return;
        }
    }
}

/* Picks the next control the players have to answer and arms every controller for it. */
void GameNextRound(M791GAME *game)
{
	u32 frand();
    s32 i = 0;
    s32 dir = 1;

    M791CTRL *ctrl;
    M791PLAYER *player;

    while (dir != 0) {
        if (game->state == 3) {
            dir = 4;
            game->state = dir;
            dir = 0;
        }
        else {
			frand(0);
            dir = frandmod(4);
            if (dir == 3 && game->special == game->round / 10) {
                dir = 1;
            }
            else if (dir == 3 && game->state == 4) {
                dir = 1;
            }
            else if (game->round % 10 == 9 && game->round > 10 && game->special < game->round / 10) {
                game->state = 3;
                dir = 0;
            }
            else {
                game->state = dir;
                dir = 0;
            }
        }
    }
    switch (game->state) {
        case 0:
            for (i = 0; i < 8; i++) {
                ctrl = lbl_1_bss_28[i]->data;
                player = lbl_1_bss_8[ctrl->no]->data;
                ctrl->flags |= 0x1;
                ctrl->unk48 = 1.0f + 0.06666667f * (f32)(game->round / 3);
                if ((player->flags & 0x40) || (ctrl->flags & 0x100804)) {
                    ctrl->flags &= ~0x1;
                }
            }
            game->limit = 60.0f - 2.0f * (f32)(game->round / 3);
            game->round++;
            HuAudFXPlay(0x7E7);
            break;
        case 1:
            for (i = 0; i < 8; i++) {
                ctrl = lbl_1_bss_28[i]->data;
                player = lbl_1_bss_8[ctrl->no]->data;
                ctrl->flags |= 0x40000;
                ctrl->unk48 = 1.0f + 0.06666667f * (f32)(game->round / 3);
                if ((player->flags & 0x40) || (ctrl->flags & 0x100804)) {
                    ctrl->flags &= ~0x40000;
                }
            }
            game->limit = 60.0f - 2.0f * (f32)(game->round / 3);
            game->round++;
            HuAudFXPlay(0x7E7);
            break;
        case 2:
            for (i = 0; i < 8; i++) {
                ctrl = lbl_1_bss_28[i]->data;
                player = lbl_1_bss_8[ctrl->no]->data;
                ctrl->flags |= 0x200;
                ctrl->unk48 = 1.0f + 0.06666667f * (f32)(game->round / 3);
                if ((player->flags & 0x40) || (ctrl->flags & 0x100804)) {
                    ctrl->flags &= ~0x200;
                }
            }
            game->limit = 60.0f - 2.0f * (f32)(game->round / 3);
            game->round++;
            HuAudFXPlay(0x7E7);
            break;
        case 3:
            for (i = 0; i < 8; i++) {
                ctrl = lbl_1_bss_28[i]->data;
                player = lbl_1_bss_8[ctrl->no]->data;
                ctrl->flags |= 0x804020;
                ctrl->flags |= 0x4020100;
                ctrl->unk4C = 1.0f + 0.06666667f * (f32)game->level;
                if ((player->flags & 0x40) || (ctrl->flags & 0x100804)) {
                    ctrl->flags &= ~0x804020;
                }
            }
            game->special = game->round / 10;
            game->limit = 60.0f + (60.0f - 2.0f * (f32)game->level);
            game->level++;
            if (game->level > 4) {
                game->level = 4;
            }
            HuAudFXPlay(0x7E8);
            break;
        case 4:
            for (i = 0; i < 8; i++) {
                ctrl = lbl_1_bss_28[i]->data;
                player = lbl_1_bss_8[ctrl->no]->data;
                ctrl->flags |= 0x2010080;
                if ((player->flags & 0x40) || (ctrl->flags & 0x100804)) {
                    ctrl->flags &= ~0x2010080;
                }
            }
            game->limit = 10.0f;
            break;
    }
    game->elapsed = 0.0f;
}

/* Pans a sound effect from the screen position of a world position. */
void SePan(s32 seId, Vec *pos, s16 camera)
{
    s32 panMin = 0x30;
    s32 panMax = 0x50;
    f32 unused = 640.0f / (f32)(panMax - panMin);
    Vec screen;
    s32 pan;

    Hu3D3Dto2D(pos, camera, &screen);
    /* As compiled, the bounds tests are all inverted (x <= 0 && x >= 640 ...), so this never pans. */
    if (!(screen.x <= 0.0f) || !(screen.x >= 640.0f)) {
        return;
    }
    if (!(screen.y <= 0.0f) || !(screen.y >= 480.0f)) {
        return;
    }
    pan = panMin + (s32)(screen.x / (f32)panMax);
    HuAudFXPanning(seId, pan);
}

/* Creates a directional light for the model. Not referenced. */
void LightInit(s16 model)
{
    Vec pos = { -2000.0f, 10000.0f, -400.0f };
    Vec dir = { -0.4f, -0.8f, -0.8f };
    GXColor color = { 0xC0, 0xC0, 0xC0, 0x00 };
    s16 light;

    OSReport("---------------LIGHTINIT--------------------\n");
    light = Hu3DLLightCreateV(model, &pos, &dir, &color);
    Hu3DLLightInfinitytSet(model, light);
    Hu3DLLightStaticSet(model, light, 1);
}
