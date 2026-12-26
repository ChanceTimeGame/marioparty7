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
#include "game/mg/colman.h"
#include "game/printfunc.h"

/* m790: 8 player (4 pairs) minigame on four split screens. Each pair shares a controller. */

extern void *memset(void *dst, int val, u32 n);
extern void OSReport(const char *fmt, ...);

/* Per-pair split screen camera, bss_28->cams[i]. */
typedef struct M790Cam_s {
    /* 0x00 */ s32 bit;
    /* 0x04 */ s16 state;
    /* 0x08 */ f32 vpW;
    /* 0x0C */ f32 vpH;
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ f32 fov;
    /* 0x18 */ f32 timer;
    /* 0x1C */ f32 vpX;
    /* 0x20 */ f32 vpY;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec up;
    /* 0x3C */ Vec target;
    /* 0x48 */ Vec unk48;
    /* 0x54 */ Vec step;
    /* 0x60 */ u8 unk60[0xC];
    /* 0x6C */ void (*func)(s32 no);
} M790CAM; /* size 0x70 */

/* Stage models, bss_28->map. */
typedef struct M790Map_s {
    /* 0x00 */ s16 mdlStage;
    /* 0x02 */ s16 mdlBgA;
    /* 0x04 */ s16 mdlBgB;
    /* 0x06 */ s16 mdlSky[4];
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s16 mdlGround;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ u8 unk2C[4];
} M790MAP; /* size 0x30 */

/* Fighter work, bss_28->players[i]. */
typedef struct M790PlayerFx_s M790PLAYERFX;
typedef struct M790Player_s {
    /* 0x00 */ s32 phase;
    /* 0x04 */ s32 camBit;
    /* 0x08 */ s32 no;
    /* 0x0C */ s32 partner;
    /* 0x10 */ s32 spot;
    /* 0x14 */ s32 mode;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 aiFlag;
    /* 0x20 */ s16 ctrlOn;
    /* 0x22 */ s16 alive;
    /* 0x24 */ s16 mdl;
    /* 0x26 */ s16 hook;
    /* 0x28 */ s16 camNo;
    /* 0x2A */ s16 padNo;
    /* 0x2C */ s16 charNo;
    /* 0x2E */ s16 iscom;
    /* 0x30 */ s16 dif;
    /* 0x32 */ s16 slot;
    /* 0x34 */ s16 order;
    /* 0x36 */ s16 unk36;
    /* 0x38 */ s16 mot[13];
    /* 0x52 */ u8 unk52[2];
    /* 0x54 */ f32 stickX;
    /* 0x58 */ f32 stickZ;
    /* 0x5C */ f32 prevX;
    /* 0x60 */ f32 prevZ;
    /* 0x64 */ f32 vy;
    /* 0x68 */ f32 timer;
    /* 0x6C */ f32 air;
    /* 0x70 */ f32 aiTimer;
    /* 0x74 */ Vec pos;
    /* 0x80 */ Vec spawn;
    /* 0x8C */ Vec lastGround;
    /* 0x98 */ Vec rot;
    /* 0xA4 */ u32 *ground;
    /* 0xA8 */ void (*func)(struct M790Player_s *player);
    /* 0xAC */ M790PLAYERFX *unkAC;
    /* 0xB0 */ M790PLAYERFX *unkB0;
} M790PLAYER; /* size 0xB4 */

/* Per-player companion work (FxSplashCreate). */
typedef struct M790PlayerFx_s {
    /* 0x00 */ s16 flag;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ s16 mdl;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s32 camBit;
    /* 0x0C */ u8 unkC[8];
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
} M790PLAYERFX; /* size 0x30 */

/* Collision body of one player, M790COL.actors[i]. */
typedef struct M790ColActor_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 id;
    /* 0x08 */ COLBODY_PARAM param;
    /* 0x38 */ COL_ATTRPARAM attr;
    /* 0x4C */ COLBODY *body;
    /* 0x50 */ Vec *pos;
    /* 0x54 */ Vec *rot;
    /* 0x58 */ u8 unk58[4];
} M790COLACTOR; /* size 0x5C */

typedef struct M790ColMdl_s {
    /* 0x00 */ s16 mdl;
    /* 0x02 */ u8 unk2[0xC];
    /* 0x0E */ s16 no;
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ u8 unk2C[4];
} M790COLMDL; /* size 0x30 */

/* Collision work, bss_28->col. */
typedef struct M790Col_s {
    /* 0x000 */ M790COLACTOR actors[8];
    /* 0x2E0 */ M790COLMDL mdl[2];
} M790COL; /* size 0x340 */

typedef struct M790MdlDef_s {
    s32 id;
    s32 attr;
} M790MDLDEF;

/* Item carrier work, bss_28->unk54[i]. */
typedef struct M790Eff_s {
    /* 0x00 */ s32 state;
    /* 0x04 */ s16 camBit;
    /* 0x06 */ s16 mdl;
    /* 0x08 */ s16 hook;
    /* 0x0A */ s16 mot[4];
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ u8 unk2C[0xC];
    /* 0x38 */ void (*func)(struct M790Eff_s *eff, s32 no);
    /* 0x3C */ f32 timer;
    /* 0x40 */ M790MDLDEF *def;
} M790EFF; /* size 0x44 */

/* Prop work, bss_28->unk14[i] and unk24[i]. */
typedef struct M790Prop_s {
    /* 0x00 */ s32 camBit;
    /* 0x04 */ s32 flag;
    /* 0x08 */ s32 state;
    /* 0x0C */ s16 itemMdl;
    /* 0x0E */ s16 mdl;
    /* 0x10 */ s16 hook;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ f32 timer;
    /* 0x18 */ f32 vy;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec rot;
    /* 0x34 */ Vec dir;
    /* 0x40 */ Vec target;
    /* 0x4C */ Vec scale;
    /* 0x58 */ void (*func)(struct M790Prop_s *prop);
    /* 0x5C */ M790PLAYERFX *link;
    /* 0x60 */ M790PLAYERFX *link2;
} M790PROP;


/* Lakitu work, bss_28->unk44[i]: picks up a fallen fighter. */
typedef struct M790Fx_s {
    /* 0x00 */ s16 camBit;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ s16 state;
    /* 0x06 */ s16 mdl;
    /* 0x08 */ u8 unk8[2];
    /* 0x0A */ s16 motion;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec hook;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec vel;
    /* 0x3C */ Vec rot;
    /* 0x48 */ f32 timer;
    /* 0x4C */ void (*func)(struct M790Fx_s *fx, s32 no);
    /* 0x50 */ M790MDLDEF *def;
    /* 0x54 */ M790PLAYERFX *link;
} M790FX; /* size 0x58 */

/* Game manager, allocated into bss_28. */
typedef struct M790Game_s {
    /* 0x00 */ s16 bgm;
    /* 0x02 */ u8 unk2[6];
    /* 0x08 */ s32 flag;
    /* 0x0C */ f32 timer;
    /* 0x10 */ M790MAP *map;
    /* 0x14 */ M790PROP *unk14[4];
    /* 0x24 */ M790PROP *unk24[4];
    /* 0x34 */ M790PROP *unk34[4];
    /* 0x44 */ M790FX *unk44[4];
    /* 0x54 */ M790EFF *unk54[4];
    /* 0x64 */ M790PLAYER *players[8];
    /* 0x84 */ M790CAM *cams[4];
    /* 0x94 */ M790COL *col;
    /* 0x98 */ s32 unk98;
    /* 0x9C */ OMOBJMAN *objman;
} M790GAME; /* size 0xA0 */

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
void CameraIntro(s32 no);
void CameraFollow(s32 no);
void CameraObjFunc(OMOBJ *obj);
void CameraApply(s32 bit, Vec *pos, Vec *up, Vec *target);
void PlayerWalk(M790PLAYER *player);
void ShadowSet(M790PLAYER *player);
void CollisionExec(OMOBJ *obj);
void CollisionObjFunc(OMOBJ *obj);
void ShadowHook(HU3D_MODEL *model, Mtx *mtx);
void PlayerObjFunc(OMOBJ *obj);
void PlayerAi(M790PLAYER *player);
void PlayerIntro(M790PLAYER *player);
void PlayerThrow(M790PLAYER *player);
void PlayerIdle(M790PLAYER *player);
void PlayerPhysics(M790PLAYER *player);
void CameraToSpot(s32 no);
void PlayerFallFx(s32 no);
void PlayerSplash(M790PLAYER *player);
void PlayerFallFxUpdate(s32 no);
void PlayerFxUpdate(M790PLAYER *player);
void JugemFxUpdate(s32 camNo);
void PlayerZoneCheck(M790PLAYER *player);
void PlayerSpotUpdate(M790PLAYER *player);
void WinnerPick(void);
void JugemRescue(M790FX *fx, s32 no);
void JugemObjFunc(OMOBJ *obj);
void JugemSplash(M790FX *fx);
void ItemInit(void);
void ItemObjFunc(OMOBJ *obj);
void ItemCreateA(void);
void ItemCreateB(void);
void ItemCreateC(void);
void ParticleHook(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void ItemFallA(M790PROP *prop);
void ItemFallB(M790PROP *prop);
void ItemFlightB(M790PROP *prop);
void ItemFlightD(M790PROP *prop);
void PlayerHandOver(M790PLAYER *player);
s32 AiLevel0(M790PLAYER *player);
s32 AiLevel1(M790PLAYER *player);
s32 AiLevel2(M790PLAYER *player);
s32 AiLevel3(M790PLAYER *player);
void PlayerReturn(M790PLAYER *player);
void PlayerGoal(M790PLAYER *player);
void GoalFxBPlay(s32 camNo);
void ItemGoal(M790PROP *prop);
void ItemFlightA(M790PROP *prop);
void ItemFlightC(M790PROP *prop);
void GoalFxPlay(s32 camNo);
M790PLAYERFX *FxFallCreate(s32 no);
M790PLAYERFX *FxSplashCreate(s32 no);
M790PLAYERFX *FxGoalCreate(s32 no);
M790PLAYERFX *FxGoalBCreate(s32 no);
M790PLAYERFX *ParticleCreate(s32 no);
void PlayerWin(M790PLAYER *player);
void CarrierThrow(M790EFF *eff, s32 no);
void CarrierObjFunc(OMOBJ *obj);
void CameraInit(void);
void LightInit(void);
void MapInit(void);
void CollisionInit(void);
void PlayerInit(void);
void ItemInit(void);
void JugemInit(void);
void CarrierInit(void);
void ShadowInit(void);
void EffectInit(void);
void SpotPosInit(void);

Vec lbl_1_data_0 = { 0, 0, 0 };
s32 lbl_1_data_C = 1;

MGSEQPARAM lbl_1_data_10 = { 300, 0, SeqInit, SeqFadeIn, SeqStart, SeqMain, SeqFinish, SeqPreWin, SeqWinner, SeqFadeOut, SeqClose };


typedef struct M790Spot_s {
    char *name;
    Vec pos;
} M790SPOT;

s32 lbl_1_data_38[12][13] = {
    { 0x00B00000, 0x00B00001, 0x00B00002, 0x00B0001F, 0x00AA0063, 0x00AA0064, 0x00AA0065, 0x00AA0028, 0x00AA0029, 0x00AA002A, 0x00B00022, 0x00AA005C, 0x00B00003 },
    { 0x004F0000, 0x004F0001, 0x004F0002, 0x004F001F, 0x00490063, 0x00490064, 0x00490065, 0x00490028, 0x00490029, 0x0049002A, 0x004F0022, 0x0049005C, 0x004F0003 },
    { 0x00E10000, 0x00E10001, 0x00E10002, 0x00E1001F, 0x00DB0063, 0x00DB0064, 0x00DB0065, 0x00DB0028, 0x00DB0029, 0x00DB002A, 0x00E10022, 0x00DB005C, 0x00E10003 },
    { 0x010D0000, 0x010D0001, 0x010D0002, 0x010D001F, 0x01070063, 0x01070064, 0x01070065, 0x01070028, 0x01070029, 0x0107002A, 0x010D0022, 0x0107005C, 0x010D0003 },
    { 0x01050000, 0x01050001, 0x01050002, 0x0105001F, 0x00FF0063, 0x00FF0064, 0x00FF0065, 0x00FF0028, 0x00FF0029, 0x00FF002A, 0x01050022, 0x00FF005C, 0x01050003 },
    { 0x00240000, 0x00240001, 0x00240002, 0x0024001F, 0x001E0063, 0x001E0064, 0x001E0065, 0x001E0028, 0x001E0029, 0x001E002A, 0x00240022, 0x001E005C, 0x00240003 },
    { 0x00FE0000, 0x00FE0001, 0x00FE0002, 0x00FE001F, 0x00F80063, 0x00F80064, 0x00F80065, 0x00F80028, 0x00F80029, 0x00F8002A, 0x00FE0022, 0x00F8005C, 0x00FE0003 },
    { 0x00480000, 0x00480001, 0x00480002, 0x0048001F, 0x00420063, 0x00420064, 0x00420065, 0x00420028, 0x00420029, 0x0042002A, 0x00480022, 0x0042005C, 0x00480003 },
    { 0x00EE0000, 0x00EE0001, 0x00EE0002, 0x00EE001F, 0x00E80063, 0x00E80064, 0x00E80065, 0x00E80028, 0x00E80029, 0x00E8002A, 0x00EE0022, 0x00E8005C, 0x00EE0003 },
    { 0x00410000, 0x00410001, 0x00410002, 0x0041001F, 0x003B0063, 0x003B0064, 0x003B0065, 0x003B0028, 0x003B0029, 0x003B002A, 0x00410022, 0x003B005C, 0x00410003 },
    { 0x001D0000, 0x001D0001, 0x001D0002, 0x001D001F, 0x00170063, 0x00170064, 0x00170065, 0x00170028, 0x00170029, 0x0017002A, 0x001D0022, 0x0017005C, 0x001D0003 },
    { 0x003A0000, 0x003A0001, 0x003A0002, 0x003A001F, 0x00340063, 0x00340064, 0x00340065, 0x00340028, 0x00340029, 0x0034002A, 0x003A0022, 0x0034005C, 0x003A0003 },
};

M790MDLDEF lbl_1_data_2A8 = { 0xA80017, 0x40000001 };
M790MDLDEF lbl_1_data_2B0[4] = { { 0xA8001A, 0x40000001 }, { 0xA8001B, 0x40000001 }, { 0xA8001C, 0 }, { 0xA8001D, 0x40000001 } };
s32 (*lbl_1_data_2D0[4])(M790PLAYER *player) = { AiLevel0, AiLevel1, AiLevel2, AiLevel3 };

M790SPOT lbl_1_data_3A4[51] = {
    { "g1" },
    { "g2" },
    { "g3" },
    { "g4" },
    { "g5" },
    { "g6" },
    { "g7" },
    { "g8" },
    { "g9" },
    { "g10" },
    { "g11" },
    { "g12" },
    { "g13" },
    { "g14" },
    { "g15" },
    { "g16" },
    { "g17" },
    { "g18" },
    { "g19" },
    { "g20" },
    { "g21" },
    { "g22" },
    { "g23" },
    { "g24" },
    { "g25" },
    { "g26" },
    { "g27" },
    { "g28" },
    { "g29" },
    { "g30" },
    { "g31" },
    { "g32" },
    { "g33" },
    { "g34" },
    { "g35" },
    { "g36" },
    { "g37" },
    { "g38" },
    { "g39" },
    { "g40" },
    { "g41" },
    { "g42" },
    { "g43" },
    { "g44" },
    { "g45" },
    { "g46" },
    { "g47" },
    { "g48" },
    { "g49" },
    { "g50" },
    { "g51" }
};

/* Bss, declared in reverse so it is emitted in address order. */
M790GAME *lbl_1_bss_28;
s32 lbl_1_bss_24;
s32 lbl_1_bss_20;
s32 lbl_1_bss_1C;
OMOBJ *lbl_1_bss_18;
OMOBJ *lbl_1_bss_14;
OMOBJ *lbl_1_bss_10;
OMOBJ *lbl_1_bss_C;
OMOBJ *lbl_1_bss_8;
OMOBJ *lbl_1_bss_4;
OMOBJ *lbl_1_bss_0;

void ObjectSetup(void)
{
    s32 var;

    frandom(0);
    var = frandmod(3);
    switch (var) {
        case 0:
            lbl_1_data_C = 1;
            lbl_1_bss_1C = 0;
            lbl_1_bss_20 = 0;
            break;
        case 1:
            lbl_1_data_C = 0;
            lbl_1_bss_1C = 1;
            lbl_1_bss_20 = 0;
            break;
        case 2:
            lbl_1_data_C = 0;
            lbl_1_bss_1C = 0;
            lbl_1_bss_20 = 1;
            break;
    }
    lbl_1_bss_28 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790GAME), HU_MEMNUM_OVL);
    memset(lbl_1_bss_28, 0, sizeof(M790GAME));
    lbl_1_bss_28->unk98 = 0;
    lbl_1_bss_28->flag = 1;
    lbl_1_bss_28->objman = omInitObjMan(200, 0x2000);
    omGameSysInit(lbl_1_bss_28->objman);
    ColMapClear();
    MgSeqCreate(&lbl_1_data_10);
}

void SeqInit(s16 mode, s16 frame)
{
    OSReport("---------------M790_MINIGAMEDLLSTART--------------------\n");
    ObjectsCreate();
    MgSeqModeNext();
}

void SeqFadeIn(s16 mode, s16 frame)
{
    s32 i;
    M790CAM *cam;

    i = 0;
    if (frame == 0) {
        MgSeqModeChangeOff();
    }
    if (!WipeCheckEnd()) {
        if (!lbl_1_bss_28->timer) {
            HuAudFXPlay(0x7E6);
        }
        if (60.0f == lbl_1_bss_28->timer) {
            for (i = 0; i < 4; i++) {
                cam = lbl_1_bss_28->cams[i];
                cam->func = CameraIntro;
            }
        }
        if (lbl_1_bss_28->timer >= 570.0f) {
            MgSeqModeNext();
            lbl_1_bss_28->timer = 0.0f;
        }
        lbl_1_bss_28->timer += 1.0f;
    }
}

void SeqStart(s16 mode, s16 frame)
{
    if (31.0f == frame) {
        lbl_1_bss_28->bgm = HuAudBGMPlay(0x3C);
    }
}

void SeqMain(s16 mode, s16 frame)
{
    s32 i = 0;
    M790PLAYER *player;

    if (frame == 0) {
        for (i = 0; i < 8; i++) {
            player = lbl_1_bss_28->players[i];
            if (player != 0 && player->alive != 0) {
                player->func = PlayerWalk;
            }
        }
    }
}

void SeqFinish(s16 mode, s16 frame)
{
    s32 i = 0;
    M790PLAYER *player;

    if (frame == 0) {
        HuAudSStreamFadeOut(lbl_1_bss_28->bgm, 1000);
        lbl_1_bss_28->bgm = 0;
    }
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0) {
            if (player->ground != 0 && (*player->ground & 1)) {
                player->ctrlOn = 0;
            }
            if (player->func == PlayerWalk) {
                player->stickX = 0.0f;
                player->stickZ = 0.0f;
            }
        }
    }
}

void SeqPreWin(s16 mode, s16 frame)
{
    s32 i;
    M790PLAYER *player;
    s32 draw;

    i = 0;
    draw = 0;
    if (frame == 0) {
        MgSeqModeChangeOff();
    }
    if (60.0f == frame) {
        for (i = 0; i < 8; i++) {
            player = lbl_1_bss_28->players[i];
            if (player != 0 && player->func == PlayerWin) {
                draw = 0;
                break;
            }
            draw = 1;
        }
        if (draw) {
            MgSeqDrawSet();
            MgSeqModeNext();
            return;
        }
    }
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0) {
            player->ctrlOn = 0;
            if (player->func == PlayerWalk) {
                player->stickX = 0.0f;
                player->stickZ = 0.0f;
            }
        }
    }
}

void SeqWinner(s16 mode, s16 frame)
{
    s32 i;
    s32 cnt;
    M790PLAYER *player;

    i = 0;
    cnt = 0;
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0) {
            player->ctrlOn = 0;
            cnt++;
        }
    }
}

void SeqFadeOut(s16 mode, s16 frame)
{
    s32 i;
    s32 cnt;
    M790PLAYER *player;

    i = 0;
    cnt = 0;
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0) {
            player->ctrlOn = 0;
            cnt++;
        }
    }
}

void SeqClose(s16 mode, s16 frame)
{
    s32 i = 0;

    OSReport("---------------M790_MINIGAMEDLLFINISH--------------------\n");
    ColMapKill();
    Hu3DModelAllKill();
    Hu3DLightAllKill();
    if (lbl_1_bss_28->map != 0) {
        HuMemDirectFree(lbl_1_bss_28->map);
        lbl_1_bss_28->map = NULL;
    }
    if (lbl_1_bss_28->col != 0) {
        HuMemDirectFree(lbl_1_bss_28->col);
        lbl_1_bss_28->col = NULL;
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_28->unk44[i] != 0) {
            HuMemDirectFree(lbl_1_bss_28->unk44[i]);
            lbl_1_bss_28->unk44[i] = NULL;
        }
    }
    for (i = 0; i < 8; i++) {
        if (lbl_1_bss_28->players[i] != 0) {
            HuMemDirectFree(lbl_1_bss_28->players[i]);
            lbl_1_bss_28->players[i] = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_28->cams[i] != 0) {
            HuMemDirectFree(lbl_1_bss_28->cams[i]);
            lbl_1_bss_28->cams[i] = NULL;
        }
    }
    if (lbl_1_bss_28 != 0) {
        HuMemDirectFree(lbl_1_bss_28);
        lbl_1_bss_28 = NULL;
    }
    omOvlReturnEx(1, 1);
}

void ObjectsCreate(void)
{
    CameraInit();
    LightInit();
    MapInit();
    CollisionInit();
    PlayerInit();
    ItemInit();
    JugemInit();
    CarrierInit();
    ShadowInit();
    EffectInit();
}

void CameraInit(void)
{
    s32 sx = 16;
    s32 sy = 40;
    s32 i = 0;
    f32 x0;
    f32 y0;
    f32 x1;
    f32 y1;
    f32 w;
    f32 h;
    OMOBJ *obj;
    M790CAM *cam;

    x0 = 320.0f + sx;
    y0 = 240.0f + sy;
    x1 = 640.0f - x0;
    y1 = 480.0f - y0;
    w = x1 + x0;
    h = y1 + y0;
    OSReport("---------------CAMERAINIT--------------------\n");
    obj = omAddObjEx(lbl_1_bss_28->objman, 0x105, 0, 0, 4, CameraObjFunc);
    lbl_1_bss_0 = obj;
    for (i = 0; i < 4; i++) {
        cam = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790CAM), HU_MEMNUM_OVL);
        lbl_1_bss_28->cams[i] = cam;
        memset(cam, 0, sizeof(M790CAM));
        cam->bit = 1 << i;
        switch (i) {
            case 0:
                cam->vpX = 0.0f;
                cam->vpY = 0.0f;
                cam->vpW = 319.0f;
                cam->vpH = 239.0f;
                break;
            case 1:
                cam->vpX = 321.0f;
                cam->vpY = 0.0f;
                cam->vpW = 319.0f;
                cam->vpH = 239.0f;
                break;
            case 2:
                cam->vpX = 0.0f;
                cam->vpY = 241.0f;
                cam->vpW = 319.0f;
                cam->vpH = 239.0f;
                break;
            case 3:
                cam->vpX = 321.0f;
                cam->vpY = 241.0f;
                cam->vpW = 319.0f;
                cam->vpH = 239.0f;
                break;
        }
        cam->fov = 45.0f;
        cam->pos.x = 5600.0f;
        cam->pos.y = 1200.0f;
        cam->pos.z = 1500.0f;
        cam->unk48.x = 0.0f;
        cam->unk48.y = 1200.0f;
        cam->unk48.z = 1500.0f;
        cam->up.x = 0.0f;
        cam->up.y = 1.0f;
        cam->up.z = 0.0f;
        cam->target.x = 5600.0f;
        cam->target.y = 0.0f;
        cam->target.z = 0.0f;
        cam->func = NULL;
        Hu3DCameraCreate(cam->bit);
        CameraApply(cam->bit, &cam->pos, &cam->up, &cam->target);
        Hu3DCameraPerspectiveSet(cam->bit, 20.0f, 1.0f, 10000.0f, 1.2f);
        Hu3DCameraScissorSet(cam->bit, (u32)cam->vpX, (u32)cam->vpY, (u32)cam->vpW, (u32)cam->vpH);
        cam->vpX = (i % 2 == 0) ? 0.0f : x1;
        cam->vpW = (i % 2 == 0) ? x0 : x0;
        cam->vpY = (i < 2) ? 0.0f : y1;
        cam->vpH = (i < 2) ? y0 : y0;
        Hu3DCameraViewportSet(cam->bit, cam->vpX, cam->vpY, cam->vpW, cam->vpH, 0.1f, 1.0f);
    }
}

void CameraOffsetDebug(void)
{
    s32 i = 0;
    M790CAM *cam;

    for (i = 0; i < 4; i++) {
        cam = lbl_1_bss_28->cams[i];
        if (HuPadBtn[0] & PAD_BUTTON_RIGHT) {
            lbl_1_data_0.x += 10.0f;
        }
        if (HuPadBtn[0] & PAD_BUTTON_LEFT) {
            lbl_1_data_0.x -= 10.0f;
        }
        if (HuPadBtn[0] & PAD_BUTTON_UP) {
            lbl_1_data_0.y += 10.0f;
        }
        if (HuPadBtn[0] & PAD_BUTTON_DOWN) {
            lbl_1_data_0.y -= 10.0f;
        }
        if (HuPadBtn[0] & PAD_BUTTON_Y) {
            lbl_1_data_0.z += 20.0f;
        }
        if (HuPadBtn[0] & PAD_BUTTON_X) {
            lbl_1_data_0.z -= 20.0f;
        }
        fontcolor = 15;
        CameraApply(cam->bit, &cam->pos, &cam->up, &cam->target);
    }
}

void CameraObjFunc(OMOBJ *obj)
{
    s32 i;
    M790CAM *cam;
    void (*func)(s32 no);

    i = 0;
    for (i = 0; i < 4; i++) {
        cam = lbl_1_bss_28->cams[i];
        if (cam != 0 && cam->func != 0) {
            func = cam->func;
            if (func != 0) {
                func(i);
            }
        }
        CameraApply(cam->bit, &cam->pos, &cam->up, &cam->target);
    }
}

void CameraIntro(s32 no)
{
    s32 i;
    M790CAM *cam;
    M790EFF *eff;
    f32 s;

    i = 0;
    cam = lbl_1_bss_28->cams[no];
    switch (cam->state) {
        case 0:
            s = sin(M_PI * (0.75f * cam->timer) / 180.0);
            cam->pos.x = 5600.0f - 2800.0f * s;
            cam->pos.z = 1500.0f - 300.0f * s;
            cam->target.x = cam->pos.x;
            cam->target.z = -300.0f * s;
            if (cam->timer >= 120.0f) {
                cam->timer = 0.0f;
                cam->state++;
            }
            break;
        case 1:
            if (cam->timer > 90.0f) {
                cam->timer = 0.0f;
                cam->state++;
            }
            break;
        case 2:
            s = sin(M_PI * (0.75f * cam->timer) / 180.0);
            cam->pos.x = 2800.0f - 2970.0f * s;
            cam->pos.z = 1200.0f + 300.0f * s;
            cam->target.x = cam->pos.x;
            cam->target.z = -300.0f + 300.0f * s;
            if (cam->timer >= 120.0f) {
                cam->timer = 0.0f;
                cam->state = 0;
                cam->func = CameraFollow;
                for (i = 0; i < 4; i++) {
                    eff = lbl_1_bss_28->unk54[i];
                    if (eff != 0) {
                        eff->func = CarrierThrow;
                    }
                }
            }
            break;
    }
    cam->timer += 1.0f;
}

void CameraFollow(s32 no)
{
    s32 i;
    M790CAM *cam;
    M790PLAYER *player;

    cam = lbl_1_bss_28->cams[no];
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0 && no == player->camNo && player->alive != 0) {
            cam->pos.x = player->pos.x + lbl_1_data_0.x;
            cam->pos.z = 1500.0f + player->pos.z + lbl_1_data_0.z;
            cam->target.x = player->pos.x;
            cam->target.z = player->pos.z;
            if (player->ground != 0 && (*player->ground & 1)) {
                cam->pos.y = 1200.0f + player->pos.y - 10.0f + lbl_1_data_0.y;
                cam->target.y = player->pos.y - 10.0f;
            }
        }
    }
}

void CameraToSpot(s32 no)
{
    s32 i;
    M790CAM *cam;
    M790PLAYER *player;

    i = 0;
    cam = lbl_1_bss_28->cams[no];
    switch (cam->state) {
        case 0:
            if (cam->timer > 90.0f) {
                for (i = 0; i < 8; i++) {
                    player = lbl_1_bss_28->players[i];
                    if (no == player->camNo && player->alive != 0) {
                        cam->step.x = (lbl_1_data_3A4[player->spot].pos.x - cam->target.x) / 30.0f;
                        cam->step.y = (lbl_1_data_3A4[player->spot].pos.y - 100.0f - cam->target.y) / 30.0f;
                        cam->step.z = (lbl_1_data_3A4[player->spot].pos.z - cam->target.z) / 30.0f;
                        cam->timer = 0.0f;
                        cam->state++;
                    }
                }
            }
            break;
        case 1:
            cam->pos.x += cam->step.x;
            cam->pos.y += cam->step.y;
            cam->pos.z += cam->step.z;
            cam->target.x += cam->step.x;
            cam->target.y += cam->step.y;
            cam->target.z += cam->step.z;
            if (cam->timer > 29.0f) {
                cam->state++;
            }
            break;
        case 2:
            for (i = 0; i < 8; i++) {
                player = lbl_1_bss_28->players[i];
                if (no == player->camNo && player->alive != 0 && player->func == PlayerWalk) {
                    cam->func = CameraFollow;
                    cam->state = 0;
                    cam->timer = 0.0f;
                }
            }
            break;
    }
    cam->timer += 1.0f;
}

void CameraToPartner(s32 no)
{
    Vec from = { 0, 0, 0 };
    Vec to = { 0, 0, 0 };
    s32 i = 0;
    s32 found = -1;
    M790CAM *cam;
    M790PLAYER *player;
    M790PLAYER *mate;

    cam = lbl_1_bss_28->cams[no];
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (no == player->camNo && player->alive != 0) {
            found = i;
            break;
        }
    }
    if (found == -1) {
        return;
    }
    switch (cam->state) {
        case 0:
            from.x = player->pos.x;
            from.y = player->pos.y;
            from.z = player->pos.z;
            to.x = lbl_1_bss_28->players[player->partner]->pos.x;
            to.y = lbl_1_bss_28->players[player->partner]->pos.y;
            to.z = lbl_1_bss_28->players[player->partner]->pos.z;
            cam->step.x = (to.x - from.x) / 60.0f;
            cam->step.y = (to.y - from.y) / 60.0f;
            cam->step.z = (to.z - from.z) / 60.0f;
            cam->timer = 0.0f;
            cam->state++;
            break;
        case 1:
            cam->pos.x += cam->step.x;
            cam->pos.y += cam->step.y;
            cam->pos.z += cam->step.z;
            cam->target.x += cam->step.x;
            cam->target.y += cam->step.y;
            cam->target.z += cam->step.z;
            if (player->mode == 0) {
                if (cam->pos.x > lbl_1_bss_28->players[player->partner]->pos.x) {
                    cam->pos.x = lbl_1_bss_28->players[player->partner]->pos.x;
                }
            } else {
                if (cam->pos.x < lbl_1_bss_28->players[player->partner]->pos.x) {
                    cam->pos.x = lbl_1_bss_28->players[player->partner]->pos.x;
                }
            }
            if (cam->timer > 59.0f) {
                cam->state++;
            }
            break;
        case 2:
            cam->pos.x = lbl_1_bss_28->players[player->partner]->pos.x + lbl_1_data_0.x;
            cam->pos.y = 1200.0f + lbl_1_bss_28->players[player->partner]->pos.y - 10.0f + lbl_1_data_0.y;
            cam->pos.z = 1500.0f + lbl_1_bss_28->players[player->partner]->pos.z + lbl_1_data_0.z;
            cam->target.x = lbl_1_bss_28->players[player->partner]->pos.x;
            cam->target.y = lbl_1_bss_28->players[player->partner]->pos.y - 10.0f;
            cam->target.z = lbl_1_bss_28->players[player->partner]->pos.z;
            cam->timer = 0.0f;
            break;
    }
    cam->timer += 1.0f;
}

void CameraPresetA(s32 no)
{
    M790CAM *cam = lbl_1_bss_28->cams[no];

    cam->pos.x = -170.0f;
    cam->pos.y = 1200.0f;
    cam->pos.z = 1350.0f;
    cam->target.x = -170.0f;
    cam->target.y = 0.0f;
    cam->target.z = -150.0f;
    cam->up.x = 0.0f;
    cam->up.y = 1.0f;
    cam->up.z = 1.0f;
    cam->unk48.x = 0.0f;
    cam->unk48.y = 0.0f;
    cam->unk48.z = 0.0f;
    cam->func = NULL;
    cam->fov = 45.0f;
    cam->vpX = 0.0f;
    cam->vpY = 0.0f;
    cam->vpW = 640.0f;
    cam->vpH = 480.0f;
    CameraApply(cam->bit, &cam->pos, &cam->up, &cam->target);
    Hu3DCameraPerspectiveSet(cam->bit, 20.0f, 1.0f, 10000.0f, cam->vpW / cam->vpH);
    Hu3DCameraViewportSet(cam->bit, cam->vpX, cam->vpY, cam->vpW, cam->vpH, 0.1f, 1.0f);
    Hu3DCameraScissorSet(cam->bit, (u32)cam->vpX, (u32)cam->vpY, (u32)cam->vpW, (u32)cam->vpH);
}

void CameraPresetB(s32 no)
{
    M790CAM *cam = lbl_1_bss_28->cams[no];

    cam->pos.x = 0.0f;
    cam->pos.y = 0.0f;
    cam->pos.z = 0.0f;
    cam->target.x = 0.0f;
    cam->target.y = 0.0f;
    cam->target.z = 0.0f;
    cam->up.x = 0.0f;
    cam->up.y = 0.0f;
    cam->up.z = 0.0f;
    cam->unk48.x = 0.0f;
    cam->unk48.y = 0.0f;
    cam->unk48.z = 0.0f;
    cam->func = NULL;
    cam->fov = 0.0f;
    cam->vpX = 0.0f;
    cam->vpY = 0.0f;
    cam->vpW = 0.0f;
    cam->vpH = 0.0f;
    CameraApply(cam->bit, &cam->pos, &cam->up, &cam->target);
    Hu3DCameraPerspectiveSet(cam->bit, 20.0f, 1.0f, 10000.0f, cam->vpW / cam->vpH);
    Hu3DCameraViewportSet(cam->bit, cam->vpX, cam->vpY, cam->vpW, cam->vpH, 0.1f, 1.0f);
    Hu3DCameraScissorSet(cam->bit, (u32)cam->vpX, (u32)cam->vpY, (u32)cam->vpW, (u32)cam->vpH);
}

void CameraApply(s32 bit, Vec *pos, Vec *up, Vec *target)
{
    Hu3DCameraPosSet(bit, pos->x, pos->y, pos->z, up->x, up->y, up->z, target->x, target->y, target->z);
}

void LightInit(void)
{
    Vec pos = { -2000.0f, 10000.0f, -400.0f };
    Vec dir = { -0.4f, -0.8f, -0.8f };
    GXColor color = { 255, 255, 255, 0 };
    s16 light;

    OSReport("---------------LIGHTINIT--------------------\n");
    light = Hu3DGLightCreateV(&pos, &dir, &color);
    Hu3DGLightStaticSet(light, 1);
    Hu3DGLightInfinitytSet(light);
}

void MapInit(void)
{
    s32 i = 0;
    s16 sky = 0;
    M790MAP *map;

    OSReport("---------------MAPINIT--------------------\n");
    map = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790MAP), HU_MEMNUM_OVL);
    lbl_1_bss_28->map = map;
    memset(map, 0, sizeof(M790MAP));
    map->mdlBgA = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80000, HU_MEMNUM_OVL, HEAP_DATA));
    map->mdlBgB = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80001, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelAttrSet(map->mdlBgA, 0x40000001);
    Hu3DModelAttrSet(map->mdlBgB, 0x40000001);
    Hu3DModelLayerSet(map->mdlBgA, 1);
    Hu3DModelLayerSet(map->mdlBgB, 0);
    Hu3DModelCameraSet(map->mdlBgA, 0xF);
    Hu3DModelCameraSet(map->mdlBgB, 0xF);
    if (lbl_1_data_C != 0) {
        map->mdlStage = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80002, HU_MEMNUM_OVL, HEAP_DATA));
        map->mdlGround = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80007, HU_MEMNUM_OVL, HEAP_DATA));
        sky = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80003, HU_MEMNUM_OVL, HEAP_DATA));
        map->mdlSky[0] = sky;
        Hu3DModelCameraSet(map->mdlSky[0], 1);
        Hu3DModelAttrSet(map->mdlSky[0], 0x4000);
        Hu3DModelAttrSet(map->mdlSky[0], 0x40000002);
        Hu3DModelLayerSet(map->mdlSky[0], 1);
    } else if (lbl_1_bss_1C != 0) {
        map->mdlStage = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80008, HU_MEMNUM_OVL, HEAP_DATA));
        map->mdlGround = Hu3DModelCreate(HuDataSelHeapReadNum(0xA8000C, HU_MEMNUM_OVL, HEAP_DATA));
        sky = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80009, HU_MEMNUM_OVL, HEAP_DATA));
        map->mdlSky[0] = sky;
        Hu3DModelCameraSet(map->mdlSky[0], 1);
        Hu3DModelAttrSet(map->mdlSky[0], 0x4000);
        Hu3DModelAttrSet(map->mdlSky[0], 0x40000002);
        Hu3DModelLayerSet(map->mdlSky[0], 1);
    } else {
        map->mdlStage = Hu3DModelCreate(HuDataSelHeapReadNum(0xA8000D, HU_MEMNUM_OVL, HEAP_DATA));
        map->mdlGround = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80011, HU_MEMNUM_OVL, HEAP_DATA));
        sky = Hu3DModelCreate(HuDataSelHeapReadNum(0xA8000E, HU_MEMNUM_OVL, HEAP_DATA));
        map->mdlSky[0] = sky;
        Hu3DModelCameraSet(map->mdlSky[0], 1);
        Hu3DModelAttrSet(map->mdlSky[0], 0x4000);
        Hu3DModelAttrSet(map->mdlSky[0], 0x40000002);
        Hu3DModelLayerSet(map->mdlSky[0], 1);
    }
    for (i = 1; i < 4; i++) {
        map->mdlSky[i] = Hu3DModelLink(sky);
        Hu3DModelAttrSet(map->mdlSky[i], 0x4000);
        Hu3DModelAttrSet(map->mdlSky[i], 0x40000002);
        Hu3DModelLayerSet(map->mdlSky[i], 1);
        Hu3DModelCameraSet(map->mdlSky[i], 1 << i);
    }
    Hu3DModelAttrSet(map->mdlGround, 1);
    Hu3DModelAttrSet(map->mdlStage, 0x40000001);
    Hu3DModelLayerSet(map->mdlStage, 1);
    Hu3DModelCameraSet(map->mdlStage, 0xF);
    SpotPosInit();
    map->pos.x = 0.0f;
    map->pos.y = 0.0f;
    map->pos.z = 0.0f;
    map->rot.x = 0.0f;
    map->rot.y = 0.0f;
    map->rot.z = 0.0f;
    Hu3DModelPosSet(map->mdlStage, map->pos.x, map->pos.y, map->pos.z);
    Hu3DModelRotSet(map->mdlStage, map->rot.x, map->rot.y, map->rot.z);
}

void CollisionInit(void)
{
    s32 i = 0;
    OMOBJ *obj;
    M790COL *col;

    OSReport("---------------COLLISIONINIT--------------------\n");
    obj = omAddObjEx(lbl_1_bss_28->objman, 0x102, 0, 0, 5, CollisionObjFunc);
    lbl_1_bss_4 = obj;
    col = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790COL), HU_MEMNUM_OVL);
    lbl_1_bss_28->col = col;
    memset(col, 0, sizeof(M790COL));
    obj->data = col;
    if (lbl_1_data_C != 0) {
        col->mdl[0].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80004, HU_MEMNUM_OVL, HEAP_DATA));
        col->mdl[1].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80006, HU_MEMNUM_OVL, HEAP_DATA));
    } else if (lbl_1_bss_20 != 0) {
        col->mdl[0].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA8000F, HU_MEMNUM_OVL, HEAP_DATA));
        col->mdl[1].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80010, HU_MEMNUM_OVL, HEAP_DATA));
    } else {
        col->mdl[0].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA8000A, HU_MEMNUM_OVL, HEAP_DATA));
        col->mdl[1].mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA8000B, HU_MEMNUM_OVL, HEAP_DATA));
    }
    col->mdl[0].no = 1;
    col->mdl[0].rot.y = 0.0f;
    Hu3DModelAttrSet(col->mdl[0].mdl, 1);
    Hu3DModelPosSet(col->mdl[0].mdl, col->mdl[0].pos.x, col->mdl[0].pos.y, col->mdl[0].pos.z);
    Hu3DModelRotSet(col->mdl[0].mdl, col->mdl[0].rot.x, col->mdl[0].rot.y, col->mdl[0].rot.z);
    col->mdl[1].no = 2;
    col->mdl[1].rot.y = 0.0f;
    Hu3DModelAttrSet(col->mdl[1].mdl, 1);
    Hu3DModelPosSet(col->mdl[1].mdl, col->mdl[1].pos.x, col->mdl[1].pos.y, col->mdl[1].pos.z);
    Hu3DModelRotSet(col->mdl[1].mdl, col->mdl[1].rot.x, col->mdl[1].rot.y, col->mdl[1].rot.z);
}

void CollisionObjFunc(OMOBJ *obj)
{
    s32 i = 0;
    s32 nActor = 0;
    s32 nMdl = 0;
    M790COL *col = obj->data;
    M790COLMDL *mdlA = &col->mdl[0];
    M790COLMDL *mdlB = &col->mdl[1];
    COLBODY_PARAM *param;
    COLBODY *body;
    s16 ids[2];

    for (i = 0; i < 8; i++) {
        col->actors[i].id = nActor++;
        col->actors[i].pos = &lbl_1_bss_28->players[i]->pos;
        col->actors[i].rot = &lbl_1_bss_28->players[i]->rot;
    }
    ids[0] = mdlA->mdl;
    ids[1] = mdlB->mdl;
    mdlA->no = nMdl++;
    mdlB->no = nMdl++;
    ColMapInit(ids, nMdl, nActor);
    for (i = 0; i < 8; i++) {
        body = ColMapActorGetSafe(col->actors[i].id);
        param = &col->actors[i].param;
        param->height = 150.0f;
        param->radius = 10.0f;
        param->paramA = body->param.paramA;
        param->paramB = body->param.paramB;
        param->type = body->param.type;
        param->bounce = 0.2f;
        param->attr |= 1;
        param->attr |= 0x1000000;
        param->attr |= 0x200;
        param->mask = 0xF;
        param->narrowHook = body->param.narrowHook;
        param->narrowHook2 = body->param.narrowHook2;
        param->colCorrectHook = 0;
        param->user = col;
        ColMapActorParamSet(param, col->actors[i].id);
        ColMapAttrParamGet(&col->actors[i].attr, 1);
        col->actors[i].attr.speed = 1.0f;
        col->actors[i].attr.yDeviate = 0.0f;
        col->actors[i].attr.maxDot = 1.0f;
        ColMapAttrParamSet(&col->actors[i].attr, 1);
        col->actors[i].body = ColMapActorGet(i);
        lbl_1_bss_28->players[i]->ground = &col->actors[i].body->groundAttr;
    }
    ColMapMaskSet(mdlA->no, 1);
    ColMapMaskSet(mdlB->no, 2);
    obj->objFunc = CollisionExec;
}

void CollisionExec(OMOBJ *obj)
{
    s32 i = 0;
    M790COL *col = obj->data;
    M790PLAYER *player;

    fn_800821B0();
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        ColMapActorPosSet(col->actors[i].pos, col->actors[i].id);
    }
    ColMapActorExec();
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        ColMapActorPosGet(col->actors[i].pos, col->actors[i].id);
    }
}

void SpotPosInit(void)
{
    s32 i = 0;
    s32 n;

    if (lbl_1_data_C != 0) {
        n = 50;
    } else if (lbl_1_bss_1C != 0) {
        n = 51;
    } else {
        n = 51;
    }
    for (i = 0; i < n; i++) {
        Hu3DModelObjPosGet(lbl_1_bss_28->map->mdlGround, lbl_1_data_3A4[i].name, &lbl_1_data_3A4[i].pos);
        lbl_1_data_3A4[i].pos.y += 100.0f;
    }
}

void ShadowSet(M790PLAYER *player)
{
    s32 x = 0;
    Vec pos = { -500.0f, 2000.0f, 500.0f };
    Vec up = { 0.0f, 1.0f, 0.0f };
    Vec target = { -500.0f, 0.0f, -100.0f };

    Hu3DShadowMultiCreate(30.0f, 20.0f, 3000.0f, player->camBit);
    Hu3DShadowMultiTPLvlSet(0.4f, player->camBit);
    Hu3DShadowMultiPosSet(&pos, &up, &target, player->camBit);
    Hu3DModelShadowSet(player->mdl);
    Hu3DModelShadowSet(lbl_1_bss_28->players[player->partner]->mdl);
    Hu3DModelShadowSet(lbl_1_bss_28->unk54[player->camNo]->mdl);
    Hu3DModelShadowSet(lbl_1_bss_28->unk24[player->camNo]->mdl);
    Hu3DModelShadowMapSet(lbl_1_bss_28->map->mdlBgA);
}

void ShadowInit(void)
{
    M790PROP *prop;
    s32 i = 0;
    M790PLAYER *player;
    M790EFF *eff;
    OMOBJ *obj;

    OSReport("---------------SHADOWINIT--------------------\n");
    obj = omAddObjEx(lbl_1_bss_28->objman, 0x103, 0, 0, 1, NULL);
    lbl_1_bss_C = obj;
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0) {
            player->hook = Hu3DHookFuncCreate(ShadowHook);
            Hu3DModelCameraSet(player->hook, player->camBit);
            Hu3DModelLayerSet(player->hook, 2);
            Hu3DModelAttrSet(player->hook, 0x4000);
        }
    }
    for (i = 0; i < 4; i++) {
        eff = lbl_1_bss_28->unk54[i];
        if (eff != 0) {
            eff->hook = Hu3DHookFuncCreate(ShadowHook);
            Hu3DModelCameraSet(eff->hook, eff->camBit);
            Hu3DModelLayerSet(eff->hook, 2);
            Hu3DModelAttrSet(eff->hook, 0x4000);
        }
    }
    for (i = 0; i < 4; i++) {
        prop = lbl_1_bss_28->unk14[i];
        if (prop != 0) {
            prop->hook = Hu3DHookFuncCreate(ShadowHook);
            Hu3DModelCameraSet(prop->hook, prop->camBit);
            Hu3DModelLayerSet(prop->hook, 2);
            Hu3DModelAttrSet(prop->hook, 0x4000);
        }
        prop = lbl_1_bss_28->unk24[i];
        if (prop != 0) {
            prop->hook = Hu3DHookFuncCreate(ShadowHook);
            Hu3DModelCameraSet(prop->hook, prop->camBit);
            Hu3DModelLayerSet(prop->hook, 2);
            Hu3DModelAttrSet(prop->hook, 0x4000);
        }
    }
}

void ShadowHook(HU3D_MODEL *model, Mtx *mtx)
{
    s32 idx = 0;
    s32 i = 0;
    s32 draw = 0;
    s32 isPlayer = 0;
    Vec *pos = NULL;
    GXColor color = { 0, 0, 0, 255 };
    static const s8 lbl_1_rodata_140[0x40] ATTRIBUTE_ALIGN(32) = { 0, 0, 0, 0, 0, 64, 32, 0, 55, 55, 0, 32, 64, 0, 0, 55, 0, -32, 32, 0, -55, 0, 0, -64, -32, 0, -55, -55, 0, -32, -64, 0, 0, -55, 0, 32, -32, 0, 55 };
    static const u16 lbl_1_rodata_180[0x10] ATTRIBUTE_ALIGN(32) = { 0x000B };
    static const u8 lbl_1_rodata_1A0[0x20] ATTRIBUTE_ALIGN(32) = { 0xA0, 0x00, 0x0E, 0x00, 0x00, 0x01, 0x01, 0x02, 0x01, 0x03, 0x01, 0x04, 0x01, 0x05, 0x01, 0x06, 0x01, 0x07, 0x01, 0x08, 0x01, 0x09, 0x01, 0x0A, 0x01, 0x0B, 0x01, 0x0C, 0x01, 0x01, 0x01, 0x00 };
    Vec v2;
    Vec v;
    Mtx m;

    if (lbl_1_bss_28->flag == 0) {
        return;
    }
    while (model != &Hu3DData[idx]) {
        idx++;
    }
    if (pos == NULL) {
        for (i = 0; i < 8; i++) {
            if (idx == lbl_1_bss_28->players[i]->hook) {
                v.x = lbl_1_bss_28->players[i]->pos.x;
                v.y = lbl_1_bss_28->players[i]->pos.y - 7.0f;
                v.z = lbl_1_bss_28->players[i]->pos.z;
                pos = &v;
                if (lbl_1_bss_28->players[i]->ground != 0 && (*lbl_1_bss_28->players[i]->ground & 1)) {
                    draw = 1;
                }
                isPlayer = 1;
            }
        }
    }
    if (pos == NULL) {
        for (i = 0; i < 4; i++) {
            if (idx == lbl_1_bss_28->unk54[i]->hook) {
                v.x = lbl_1_bss_28->unk54[i]->pos.x;
                v.y = 1.0f + lbl_1_bss_28->unk54[i]->pos.y;
                v.z = lbl_1_bss_28->unk54[i]->pos.z;
                pos = &v;
                draw = 1;
            }
        }
    }
    if (pos == NULL) {
        for (i = 0; i < 4; i++) {
            if (idx == lbl_1_bss_28->unk14[i]->hook) {
                v2.x = v.x = lbl_1_bss_28->unk14[i]->pos.x;
                v2.y = v.y = lbl_1_bss_28->unk14[i]->pos.y;
                v2.z = v.z = lbl_1_bss_28->unk14[i]->pos.z;
                pos = &v;
                draw = 1;
                if (0.0f == v.x && 0.0f == v.y && 0.0f == v.z) {
                    draw = 0;
                    break;
                }
                v2.y -= 500.0f;
                if (ColMapPolyGet(&lbl_1_bss_28->unk14[i]->pos, &v2, 1, pos, 0, 0, 0, 0) == 0) {
                    return;
                }
                pos->y += 1.0f;
            }
        }
    }
    if (pos == NULL) {
        for (i = 0; i < 4; i++) {
            if (idx == lbl_1_bss_28->unk24[i]->hook) {
                v2.x = v.x = lbl_1_bss_28->unk24[i]->pos.x;
                v2.y = v.y = lbl_1_bss_28->unk24[i]->pos.y;
                v2.z = v.z = lbl_1_bss_28->unk24[i]->pos.z;
                pos = &v;
                draw = 1;
                if (0.0f == v.x && 0.0f == v.y && 0.0f == v.z) {
                    draw = 0;
                    break;
                }
                v2.y -= 500.0f;
                if (ColMapPolyGet(&lbl_1_bss_28->unk24[i]->pos, &v2, 1, pos, 0, 0, 0, 0) == 0) {
                    return;
                }
                pos->y += 1.0f;
            }
        }
    }
    if (isPlayer != 0) {
        PSMTXScale(m, 48.0f, 0.0f, 48.0f);
    } else {
        PSMTXScale(m, 40.0f, 0.0f, 40.0f);
    }
    PSMTXTransApply(m, m, pos->x, pos->y, pos->z);
    PSMTXConcat(*mtx, m, m);
    GXLoadPosMtxImm(m, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(4, 0, 1, 1, 0, 0, 2);
    GXSetNumTexGens(0);
    GXSetTevColor(1, color);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0xFF, 0xFF, 4);
    GXSetTevColorIn(0, 0xF, 0xF, 0xF, 0xA);
    GXSetTevColorOp(0, 0, 0, 0, 0, 0);
    GXSetTevAlphaIn(0, 7, 5, 1, 7);
    GXSetTevAlphaOp(0, 0, 0, 0, 0, 0);
    GXSetCullMode(0);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetZMode(1, 3, 0);
    GXSetZCompLoc(1);
    GXSetAlphaCompare(4, 0, 0, 3, 0xFF);
    GXSetBlendMode(1, 4, 5, 5);
    GXClearVtxDesc();
    GXSetVtxDesc(9, 2);
    GXSetVtxDesc(0xB, 2);
    GXSetVtxAttrFmt(0, 9, 1, 1, 6);
    GXSetVtxAttrFmt(0, 0xB, 1, 3, 0);
    GXSetArray(9, lbl_1_rodata_140, 3);
    GXSetArray(0xB, lbl_1_rodata_180, 2);
    if (draw != 0) {
        GXCallDisplayList(lbl_1_rodata_1A0, 0x20);
    }
}

void PlayerInit(void)
{
    M790PLAYER *player;
    s32 i = 0;
    s32 j = 0;
    M790PLAYER *mate;
    OMOBJ *obj;
    Vec v = { 0.0f, 210.0f, 0.0f };
    f32 f = 0.0f;

    OSReport("---------------PLAYERINIT--------------------\n");
    obj = omAddObjEx(lbl_1_bss_28->objman, 0x100, 0, 0, 0, PlayerObjFunc);
    lbl_1_bss_8 = obj;
    for (i = 0; i < 8; i++) {
        lbl_1_bss_28->players[i] = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PLAYER), HU_MEMNUM_OVL);
        player = lbl_1_bss_28->players[i];
        memset(player, 0, sizeof(M790PLAYER));
        player->unkAC = FxFallCreate(i);
        player->unkB0 = FxSplashCreate(i);
        player->no = i;
        player->charNo = GwPlayerConf[player->no].charNo;
        player->padNo = GwPlayerConf[player->no].padNo;
        player->camNo = GwPlayerConf[player->no].grp;
        player->camBit = 1 << player->camNo;
        player->iscom = GwPlayerConf[player->no].iscom;
        player->dif = GwPlayerConf[player->no].dif;
        if (lbl_1_bss_24 == 0) {
            player->mdl = CharModelCreate(player->charNo, 8);
        } else {
            player->mdl = CharModelCreate(player->charNo, 0x10);
        }
        player->unk36 = 0;
        player->spot = 1;
        player->ctrlOn = 0;
        player->mode = 0;
        player->pos.x = -170.0f;
        player->pos.y = 0.0f;
        player->pos.z = 0.0f;
        player->rot.x = 0.0f;
        player->rot.y = 180.0f;
        player->rot.z = 0.0f;
        player->alive = 0;
        player->slot = i;
        player->func = PlayerIntro;
        CharEffectLayerSet(2);
        Hu3DModelLayerSet(player->mdl, 2);
        Hu3DModelPosSet(player->mdl, player->pos.x, player->pos.y, player->pos.z);
        Hu3DModelRotSet(player->mdl, player->rot.x, player->rot.y, player->rot.z);
        Hu3DModelCameraSet(player->mdl, player->camBit);
        Hu3DModelAttrSet(player->mdl, 0x4000);
        player->unkB0->camBit = player->camBit;
        Hu3DModelCameraSet(player->unkB0->mdl, player->unkB0->camBit);
        for (j = 0; j < 13; j++) {
            player->mot[j] = CharMotionCreate(player->charNo, lbl_1_data_38[player->charNo][j]);
        }
        CharMotionSet(player->charNo, player->mot[0]);
        Hu3DModelAttrSet(player->mdl, 0x40000001);
    }
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        for (j = 0; j < 8; j++) {
            mate = lbl_1_bss_28->players[j];
            if (player != mate && player->camNo == mate->camNo) {
                player->partner = mate->no;
                mate->partner = player->no;
                if (player->no < mate->no) {
                    player->order = 0;
                    mate->order = 1;
                } else {
                    player->order = 1;
                    mate->order = 0;
                }
                break;
            }
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = 0; j < 8; j++) {
            player = lbl_1_bss_28->players[j];
            if (i == player->camNo) {
                if (((s32)frand() & 1) == 1) {
                    player->alive = 1;
                    player->ctrlOn = 1;
                } else {
                    lbl_1_bss_28->players[player->partner]->alive = 1;
                    lbl_1_bss_28->players[player->partner]->ctrlOn = 1;
                }
                break;
            }
        }
    }
    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0 && player->alive == 0) {
            player->pos.x = 2900.0f;
            player->pos.y = 195.0f;
            player->pos.z = 0.0f;
            player->rot.y = 0.0f;
        }
    }
}

void PlayerWalk(M790PLAYER *player)
{
    s32 x = 0;
    HU3D_MODEL *model = &Hu3DData[player->mdl];
    f32 ax;
    f32 az;
    f32 nz;
    f32 ang;
    f32 ang2;
    f32 ang3;
    Vec in;
    Vec out;

    if (player->iscom != 0 && player->ctrlOn != 0) {
        PlayerAi(player);
    } else if (player->order == 0 && player->ctrlOn != 0) {
        player->stickZ = -HuPadStkYf[player->padNo];
        player->stickX = HuPadStkXf[player->padNo];
    } else if (player->ctrlOn != 0) {
        player->stickZ = -HuPadSubStkYf[player->padNo];
        player->stickX = HuPadSubStkXf[player->padNo];
    }
    if (player->stickX > 1.0f) {
        player->stickX = 1.0f;
    }
    if (player->stickX < -1.0f) {
        player->stickX = -1.0f;
    }
    if (player->stickZ > 1.0f) {
        player->stickZ = 1.0f;
    }
    if (player->stickZ < -1.0f) {
        player->stickZ = -1.0f;
    }
    player->pos.x = player->pos.x + 10.0f * player->stickX;
    player->pos.z = player->pos.z + 10.0f * player->stickZ;
    ax = sqrt(player->stickX * player->stickX);
    az = sqrt(player->stickZ * player->stickZ);
    if (ax > 0.0f || az > 0.0f) {
        in.x = player->stickX;
        in.y = 0.0f;
        in.z = player->stickZ;
        PSVECNormalize(&in, &out);
        if (out.z > 1.0f) {
            out.z = 1.0f;
        }
        if (out.z < -1.0f) {
            out.z = -1.0f;
        }
        nz = out.z;
        ang = acos(nz);
        ang2 = ang;
        ang3 = ang2;
        if (out.x < 0.0f) {
            ang3 = -ang3;
        }
        player->rot.y = 57.29578f * ang3;
    }
    if (player->mode == 0) {
        if (ax > 0.4f || az > 0.4f) {
            if (player->mot[6] != Hu3DMotionShiftIDGet(player->mdl) && player->mot[6] != Hu3DMotionIDGet(player->mdl)) {
                CharMotionShiftSet(player->charNo, player->mot[6], 0.0f, 4.0f, 0x40000001);
            }
        } else if ((ax > 0.0f && ax < 0.4f) || (az > 0.0f && az < 0.4f)) {
            if (player->mot[5] != Hu3DMotionShiftIDGet(player->mdl) && player->mot[5] != Hu3DMotionIDGet(player->mdl)) {
                CharMotionShiftSet(player->charNo, player->mot[5], 0.0f, 4.0f, 0x40000001);
            }
        } else if (0.0f == ax && 0.0f == az) {
            if (player->mot[4] != Hu3DMotionShiftIDGet(player->mdl) && player->mot[4] != Hu3DMotionIDGet(player->mdl)) {
                CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 2.0f, 0x40000001);
            }
        }
    } else {
        if (ax > 0.4f || az > 0.4f) {
            if (player->mot[2] != Hu3DMotionShiftIDGet(player->mdl) && player->mot[2] != Hu3DMotionIDGet(player->mdl)) {
                CharMotionShiftSet(player->charNo, player->mot[2], 0.0f, 4.0f, 0x40000001);
                Hu3DMotionOverlaySet(player->mdl, player->mot[8]);
            }
        } else if ((ax > 0.0f && ax < 0.4f) || (az > 0.0f && az < 0.4f)) {
            if (player->mot[1] != Hu3DMotionShiftIDGet(player->mdl) && player->mot[1] != Hu3DMotionIDGet(player->mdl)) {
                CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, 0x40000001);
                Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
            }
        } else if (0.0f == ax && 0.0f == az) {
            if ((player->mot[2] == Hu3DMotionIDGet(player->mdl) && player->mot[9] != Hu3DMotionShiftIDGet(player->mdl))
                || (player->mot[1] == Hu3DMotionIDGet(player->mdl) && player->mot[9] != Hu3DMotionShiftIDGet(player->mdl))) {
                CharMotionShiftSet(player->charNo, player->mot[9], 30.0f, 4.0f, 0x40000002);
            } else if (player->mot[9] == Hu3DMotionIDGet(player->mdl)) {
                Hu3DMotionOverlayReset(player->mdl);
                CharMotionShiftSet(player->charNo, player->mot[0], 1.0f, 0.0f, 0x40000001);
                Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
            }
        }
    }
}

void PlayerFallReset(M790PLAYER *player)
{
    player->ctrlOn = 0;
    player->stickX = player->stickZ = 0.0f;
    player->func = PlayerThrow;
    if (player->mode == 0) {
        CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
    } else {
        Hu3DMotionOverlayReset(player->mdl);
        CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
    }
    lbl_1_bss_28->cams[player->camNo]->func = CameraToSpot;
}

void PlayerThrow(M790PLAYER *player)
{
    Vec in;
    Vec out;
    Vec hook;
    f32 nz;
    f32 ang;
    f32 ang2;
    f32 ang3;

    Hu3DModelHookReset(player->mdl);
    Hu3DModelObjPosGet(player->mdl, "c000m1-itemhook-r", &hook);
    in.x = lbl_1_data_3A4[player->spot].pos.x - hook.x;
    in.y = 0.0f;
    in.z = lbl_1_data_3A4[player->spot].pos.z - hook.z;
    PSVECNormalize(&in, &out);
    if (out.z > 1.0f) {
        out.z = 1.0f;
    }
    if (out.z < -1.0f) {
        out.z = -1.0f;
    }
    nz = out.z;
    ang = acos(nz);
    ang2 = ang;
    ang3 = ang2;
    if (out.x < 0.0f) {
        ang3 = -ang3;
    }
    if (player->mode == 0) {
        lbl_1_bss_28->unk14[player->camNo]->pos.x = hook.x;
        lbl_1_bss_28->unk14[player->camNo]->pos.y = hook.y;
        lbl_1_bss_28->unk14[player->camNo]->pos.z = hook.z;
        lbl_1_bss_28->unk14[player->camNo]->rot.x = 0.0f;
        lbl_1_bss_28->unk14[player->camNo]->rot.y = 90.0f;
        lbl_1_bss_28->unk14[player->camNo]->rot.z = 0.0f;
        lbl_1_bss_28->unk14[player->camNo]->dir.x = in.x;
        lbl_1_bss_28->unk14[player->camNo]->dir.y = in.y;
        lbl_1_bss_28->unk14[player->camNo]->dir.z = in.z;
        lbl_1_bss_28->unk14[player->camNo]->target.x = lbl_1_data_3A4[player->spot].pos.x;
        lbl_1_bss_28->unk14[player->camNo]->target.y = lbl_1_data_3A4[player->spot].pos.y;
        lbl_1_bss_28->unk14[player->camNo]->target.z = lbl_1_data_3A4[player->spot].pos.z;
        lbl_1_bss_28->unk14[player->camNo]->func = ItemFallA;
    } else {
        lbl_1_bss_28->unk24[player->camNo]->pos.x = hook.x;
        lbl_1_bss_28->unk24[player->camNo]->pos.y = hook.y;
        lbl_1_bss_28->unk24[player->camNo]->pos.z = hook.z;
        lbl_1_bss_28->unk24[player->camNo]->dir.x = in.x;
        lbl_1_bss_28->unk24[player->camNo]->dir.y = in.y;
        lbl_1_bss_28->unk24[player->camNo]->dir.z = in.z;
        lbl_1_bss_28->unk24[player->camNo]->target.x = lbl_1_data_3A4[player->spot].pos.x;
        lbl_1_bss_28->unk24[player->camNo]->target.y = lbl_1_data_3A4[player->spot].pos.y;
        lbl_1_bss_28->unk24[player->camNo]->target.z = lbl_1_data_3A4[player->spot].pos.z;
        lbl_1_bss_28->unk24[player->camNo]->func = ItemFallB;
    }
    player->func = PlayerIdle;
}

void PlayerIdle(M790PLAYER *player)
{
}

void PlayerPhysics(M790PLAYER *player)
{
    if (player->ground != 0 && (*player->ground & 1)) {
        player->lastGround.x = player->pos.x;
        player->lastGround.y = player->pos.y;
        player->lastGround.z = player->pos.z;
        if (player->alive != 0) {
            player->ctrlOn = 1;
        }
        player->vy = -1500.0f;
        player->air = 0.0f;
    } else {
        player->air += 1.0f;
    }
    player->vy = player->vy - 100.0f * (player->air / 2.0f);
    player->pos.y = player->pos.y + player->vy / 100.0f;
    if (player->lastGround.y > 80.0f + player->pos.y && player->ctrlOn != 0) {
        player->ctrlOn = 0;
        player->stickX = player->stickZ = 0.0f;
        player->func = PlayerThrow;
        if (player->mode == 0) {
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
        } else {
            Hu3DMotionOverlayReset(player->mdl);
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
        }
        lbl_1_bss_28->cams[player->camNo]->func = CameraToSpot;
    } else if (player->lastGround.y > 40.0f + player->pos.y && MgSeqModeGet() == 6 && player->func != PlayerIdle) {
        player->ctrlOn = 0;
        player->stickX = player->stickZ = 0.0f;
        player->func = PlayerThrow;
        if (player->mode == 0) {
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
        } else {
            Hu3DMotionOverlayReset(player->mdl);
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
        }
        lbl_1_bss_28->cams[player->camNo]->func = CameraToSpot;
    }
    if (player->pos.y < -100.0f) {
        PlayerFallFx(player->no);
        PlayerSplash(player);
    }
    PlayerFallFxUpdate(player->no);
    PlayerFxUpdate(player);
    JugemFxUpdate(player->camNo);
    if (player->pos.y < -350.0f) {
        player->pos.y = -350.0f;
        player->spawn = lbl_1_data_3A4[player->spot].pos;
        player->alive = 1;
        lbl_1_bss_28->unk44[player->camNo]->func = JugemRescue;
    }
    Hu3DModelPosSet(player->mdl, player->pos.x, 5.0 + player->pos.y, player->pos.z);
    Hu3DModelRotSet(player->mdl, player->rot.x, player->rot.y, player->rot.z);
}

void PlayerObjFunc(OMOBJ *obj)
{
    s32 i = 0;
    M790PLAYER *player;
    void (*func)(M790PLAYER *player);

    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0) {
            if (player->func != 0) {
                func = player->func;
                func(player);
            }
            PlayerPhysics(player);
            PlayerZoneCheck(player);
            if (player->ground != 0 && (*player->ground & 1)) {
                PlayerSpotUpdate(player);
            }
        }
    }
    WinnerPick();
}

void PlayerIntro(M790PLAYER *player)
{
    s32 i = 0;
    M790PROP *prop;
    Vec sq;
    f32 sum;
    f32 dist;

    if (player->alive != 0) {
        for (i = 0; i < 4; i++) {
            prop = lbl_1_bss_28->unk14[i];
            if (player->camNo == i) {
                break;
            }
        }
        if (i >= 4) {
            return;
        }
        switch (player->phase) {
            case 0:
                if (prop->flag != 0) {
                    CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, 0x40000001);
                    player->timer = 0.0f;
                    prop->flag = 0;
                    player->phase++;
                }
                break;
            case 1:
                if (10.0f == player->timer) {
                    Hu3DModelObjPosGet(player->mdl, "c000m1-itemhook-r", &prop->target);
                }
                if (player->timer > 10.0f) {
                    sq.x = (prop->target.x - prop->pos.x) * (prop->target.x - prop->pos.x);
                    sq.y = (prop->target.y - prop->pos.y) * (prop->target.y - prop->pos.y);
                    sq.z = (prop->target.z - prop->pos.z) * (prop->target.z - prop->pos.z);
                    sum = sq.z + (sq.x + sq.y);
                    dist = sqrt(sum);
                    if (dist < 10.0f) {
                        prop->flag = 1;
                        Hu3DModelHookSet(player->mdl, "c000m1-itemhook-r", prop->itemMdl);
                        prop->pos.x = prop->pos.y = prop->pos.z = 0.0f;
                        prop->rot.x = prop->rot.y = prop->rot.z = 0.0f;
                        if (player->camBit == 1 || player->camBit == 4) {
                            HuAudFXPlay(0x7D9);
                        } else {
                            HuAudFXPlay(0x7DA);
                        }
                    }
                }
                if (player->timer > 120.0f) {
                    player->stickX = 6.1666665f;
                    CharMotionShiftSet(player->charNo, player->mot[6], 0.0f, 4.0f, 0x40000001);
                    player->phase++;
                }
                break;
            case 2:
                player->pos.x += player->stickX;
                player->rot.y -= 18.0f;
                if (player->rot.y <= 90.0f) {
                    player->rot.y = 90.0f;
                }
                if (player->pos.x >= 210.0f) {
                    player->pos.x = 210.0f;
                    player->phase++;
                }
                break;
            case 3:
                CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, 0x40000001);
                player->func = 0;
                player->phase = 0;
                break;
        }
    } else {
        switch (player->phase) {
            case 0:
                if (!WipeCheckEnd()) {
                    player->rot.y = 0.0f;
                    player->timer = 0.0f;
                    player->phase++;
                }
                break;
            case 1:
                if (180.0f == player->timer) {
                    CharMotionShiftSet(player->charNo, player->mot[11], 0.0f, 4.0f, 0);
                    player->phase++;
                }
                break;
            case 2:
                if (player->timer > 360.0f) {
                    CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                    player->func = 0;
                    player->phase = 0;
                    player->timer = 0.0f;
                }
                break;
        }
    }
    player->timer += 1.0f;
    Hu3DModelPosSet(player->mdl, player->pos.x, player->pos.y, player->pos.z);
    Hu3DModelRotSet(player->mdl, player->rot.x, player->rot.y, player->rot.z);
}

/* Hand-over to the partner: the active fighter walks to the edge, passes the item and the partner takes the field. */
void PlayerHandOver(M790PLAYER *player)
{
    HU3D_MODEL *model = &Hu3DData[player->mdl];
    Vec in;
    Vec out;
    Vec sq;
    f32 sum;
    f32 dist;
    f32 nz;
    f32 ang;
    f32 ang2;
    f32 ang3;

    if (player->alive != 0) {
        switch (player->phase) {
            case 0:
                if (player->mode == 0) {
                    in.x = 2700.0f - player->pos.x;
                } else {
                    in.x = 2900.0f - player->pos.x;
                }
                in.y = 0.0f;
                in.z = -player->pos.z;
                PSVECNormalize(&in, &out);
                if (out.z > 1.0f) {
                    out.z = 1.0f;
                }
                if (out.z < -1.0f) {
                    out.z = -1.0f;
                }
                nz = out.z;
                ang = acos(nz);
                ang2 = ang;
                ang3 = ang2;
                if (out.x < 0.0f) {
                    ang3 = -ang3;
                }
                player->rot.y = 57.29578f * ang3;
                player->stickX = in.x / 60.0f;
                player->stickZ = in.z / 60.0f;
                if (player->mode == 0) {
                    if (player->mot[5] != Hu3DMotionShiftIDGet(player->mdl) && player->mot[5] != Hu3DMotionIDGet(player->mdl)) {
                        CharMotionShiftSet(player->charNo, player->mot[5], 0.0f, 4.0f, 0x40000001);
                    }
                } else {
                    if (player->mot[1] != Hu3DMotionShiftIDGet(player->mdl) && player->mot[1] != Hu3DMotionIDGet(player->mdl)) {
                        CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, 0x40000001);
                        Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
                    }
                }
                CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[1], 0.0f, 4.0f, 0x40000001);
                player->timer = 0.0f;
                player->phase++;
                break;
            case 1:
                player->pos.x += player->stickX;
                player->pos.z += player->stickZ;
                if (player->mode == 0) {
                    lbl_1_bss_28->players[player->partner]->rot.y -= 1.5f;
                    if (player->pos.x > 2700.0f) {
                        player->pos.x = 2700.0f;
                    }
                    if (lbl_1_bss_28->players[player->partner]->rot.y < -90.0f) {
                        lbl_1_bss_28->players[player->partner]->rot.y = -90.0f;
                    }
                } else {
                    lbl_1_bss_28->players[player->partner]->rot.y += 1.5f;
                    if (player->pos.x < 2900.0f) {
                        player->pos.x = 2900.0f;
                    }
                    if (lbl_1_bss_28->players[player->partner]->rot.y > 90.0f) {
                        lbl_1_bss_28->players[player->partner]->rot.y = 90.0f;
                    }
                }
                if (player->timer > 60.0f) {
                    if (player->mode == 0) {
                        CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[4], 0.0f, 4.0f, 0x40000001);
                        player->rot.y = 90.0f;
                    } else {
                        CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[9], 30.0f, 4.0f, 0x40000002);
                        player->rot.y = -90.0f;
                    }
                    player->timer = 0.0f;
                    player->phase++;
                }
                break;
            case 2:
                if (Hu3DMotionIDGet(lbl_1_bss_28->players[player->partner]->mdl) == lbl_1_bss_28->players[player->partner]->mot[9]) {
                    CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[0], 1.0f, 1.0f, 0x40000001);
                    Hu3DMotionOverlaySet(lbl_1_bss_28->players[player->partner]->mdl, lbl_1_bss_28->players[player->partner]->mot[7]);
                }
                if (player->timer > 10.0f) {
                    Hu3DModelHookReset(player->mdl);
                    Hu3DModelHookReset(lbl_1_bss_28->players[player->partner]->mdl);
                    if (player->mode == 0) {
                        Hu3DModelObjPosGet(player->mdl, "c000m1-itemhook-r", &lbl_1_bss_28->unk14[player->camNo]->pos);
                        CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, 0x40000001);
                        Hu3DModelObjPosGet(lbl_1_bss_28->players[player->partner]->mdl, "c000m1-itemhook-r", &lbl_1_bss_28->unk14[player->camNo]->target);
                        lbl_1_bss_28->unk14[player->camNo]->rot.x = 0.0f;
                        lbl_1_bss_28->unk14[player->camNo]->rot.y = 90.0f;
                        lbl_1_bss_28->unk14[player->camNo]->rot.z = 0.0f;
                        lbl_1_bss_28->unk14[player->camNo]->func = ItemFlightB;
                    } else {
                        Hu3DModelObjPosGet(player->mdl, "c000m1-itemhook-r", &lbl_1_bss_28->unk24[player->camNo]->pos);
                        Hu3DModelObjPosGet(lbl_1_bss_28->players[player->partner]->mdl, "c000m1-itemhook-r", &lbl_1_bss_28->unk24[player->camNo]->target);
                        Hu3DMotionOverlayReset(player->mdl);
                        CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                        Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
                        lbl_1_bss_28->unk24[player->camNo]->func = ItemFlightD;
                    }
                    if (player->camBit == 1 || player->camBit == 4) {
                        HuAudFXPlay(0x7DB);
                    } else {
                        HuAudFXPlay(0x7DC);
                    }
                    lbl_1_bss_28->cams[player->camNo]->func = CameraToPartner;
                    player->timer = 0.0f;
                    player->phase++;
                }
                break;
            case 3:
                if (player->mode == 0) {
                    sq.x = (lbl_1_bss_28->unk14[player->camNo]->target.x - lbl_1_bss_28->unk14[player->camNo]->pos.x) * (lbl_1_bss_28->unk14[player->camNo]->target.x - lbl_1_bss_28->unk14[player->camNo]->pos.x);
                    sq.y = (lbl_1_bss_28->unk14[player->camNo]->target.y - lbl_1_bss_28->unk14[player->camNo]->pos.y) * (lbl_1_bss_28->unk14[player->camNo]->target.y - lbl_1_bss_28->unk14[player->camNo]->pos.y);
                    sq.z = (lbl_1_bss_28->unk14[player->camNo]->target.z - lbl_1_bss_28->unk14[player->camNo]->pos.z) * (lbl_1_bss_28->unk14[player->camNo]->target.z - lbl_1_bss_28->unk14[player->camNo]->pos.z);
                } else {
                    sq.x = (lbl_1_bss_28->unk24[player->camNo]->target.x - lbl_1_bss_28->unk24[player->camNo]->pos.x) * (lbl_1_bss_28->unk24[player->camNo]->target.x - lbl_1_bss_28->unk24[player->camNo]->pos.x);
                    sq.y = (lbl_1_bss_28->unk24[player->camNo]->target.y - lbl_1_bss_28->unk24[player->camNo]->pos.y) * (lbl_1_bss_28->unk24[player->camNo]->target.y - lbl_1_bss_28->unk24[player->camNo]->pos.y);
                    sq.z = (lbl_1_bss_28->unk24[player->camNo]->target.z - lbl_1_bss_28->unk24[player->camNo]->pos.z) * (lbl_1_bss_28->unk24[player->camNo]->target.z - lbl_1_bss_28->unk24[player->camNo]->pos.z);
                }
                sum = sq.z + (sq.x + sq.y);
                dist = sqrt(sum);
                if (dist < 20.0f) {
                    if (player->mode == 0) {
                        lbl_1_bss_28->unk14[player->camNo]->flag = 1;
                        lbl_1_bss_28->unk14[player->camNo]->pos.x = lbl_1_bss_28->unk14[player->camNo]->pos.y = lbl_1_bss_28->unk14[player->camNo]->pos.z = 0.0f;
                        lbl_1_bss_28->unk14[player->camNo]->target.x = lbl_1_bss_28->unk14[player->camNo]->target.y = lbl_1_bss_28->unk14[player->camNo]->target.z = 0.0f;
                        lbl_1_bss_28->unk14[player->camNo]->rot.x = lbl_1_bss_28->unk14[player->camNo]->rot.y = lbl_1_bss_28->unk14[player->camNo]->rot.z = 0.0f;
                        Hu3DModelHookSet(lbl_1_bss_28->players[player->partner]->mdl, "c000m1-itemhook-r", lbl_1_bss_28->unk14[player->camNo]->itemMdl);
                    } else {
                        lbl_1_bss_28->unk24[player->camNo]->flag = 1;
                        lbl_1_bss_28->unk24[player->camNo]->pos.x = lbl_1_bss_28->unk24[player->camNo]->pos.y = lbl_1_bss_28->unk24[player->camNo]->pos.z = 0.0f;
                        lbl_1_bss_28->unk24[player->camNo]->target.x = lbl_1_bss_28->unk24[player->camNo]->target.y = lbl_1_bss_28->unk24[player->camNo]->target.z = 0.0f;
                        lbl_1_bss_28->unk24[player->camNo]->rot.x = lbl_1_bss_28->unk24[player->camNo]->rot.y = lbl_1_bss_28->unk24[player->camNo]->rot.z = 0.0f;
                        Hu3DModelHookSet(lbl_1_bss_28->players[player->partner]->mdl, "c000m1-itemhook-r", lbl_1_bss_28->unk24[player->camNo]->itemMdl);
                    }
                    if (player->camBit == 1 || player->camBit == 4) {
                        HuAudFXPlay(0x7D9);
                    } else {
                        HuAudFXPlay(0x7DA);
                    }
                    player->phase++;
                }
                break;
            case 4:
                if (player->timer > 60.0f) {
                    player->phase++;
                    player->timer = 0.0f;
                }
                break;
            case 5:
                player->timer = 0.0f;
                player->phase++;
                break;
            case 6:
                if (player->timer > 10.0f) {
                    lbl_1_bss_28->players[player->partner]->stickX = 5.0f;
                    if (player->mode == 0) {
                        CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[5], 0.0f, 4.0f, 0x40000001);
                        CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, 0x40000001);
                    } else {
                        Hu3DMotionOverlayReset(lbl_1_bss_28->players[player->partner]->mdl);
                        CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[1], 0.0f, 4.0f, 0x40000001);
                        Hu3DMotionOverlaySet(lbl_1_bss_28->players[player->partner]->mdl, lbl_1_bss_28->players[player->partner]->mot[7]);
                        Hu3DMotionOverlayReset(player->mdl);
                        CharMotionShiftSet(player->charNo, player->mot[9], 30.0f, 0.0f, 0x40000002);
                    }
                    player->timer = 0.0f;
                    player->phase++;
                }
                break;
            case 7:
                if (player->mot[1] != Hu3DMotionIDGet(player->mdl) && player->mot[1] != Hu3DMotionShiftIDGet(player->mdl)) {
                    CharMotionShiftSet(player->charNo, player->mot[1], 1.0f, 4.0f, 0x40000001);
                }
                if (player->mode == 0) {
                    lbl_1_bss_28->players[player->partner]->pos.x += lbl_1_bss_28->players[player->partner]->stickX;
                    lbl_1_bss_28->players[player->partner]->rot.y += 18.0f;
                    if (lbl_1_bss_28->players[player->partner]->pos.x > 3000.0f) {
                        lbl_1_bss_28->players[player->partner]->pos.x = 3000.0f;
                    }
                    if (lbl_1_bss_28->players[player->partner]->rot.y > 90.0f) {
                        lbl_1_bss_28->players[player->partner]->rot.y = 90.0f;
                    }
                    player->rot.y -= 3.0f;
                    if (player->rot.y < 0.0f) {
                        player->rot.y = 0.0f;
                    }
                } else {
                    lbl_1_bss_28->players[player->partner]->pos.x -= lbl_1_bss_28->players[player->partner]->stickX;
                    lbl_1_bss_28->players[player->partner]->rot.y -= 18.0f;
                    if (lbl_1_bss_28->players[player->partner]->pos.x < 2550.0f) {
                        lbl_1_bss_28->players[player->partner]->pos.x = 2550.0f;
                    }
                    if (lbl_1_bss_28->players[player->partner]->rot.y < -90.0f) {
                        lbl_1_bss_28->players[player->partner]->rot.y = -90.0f;
                    }
                    player->rot.y += 3.0f;
                    if (player->rot.y > 0.0f) {
                        player->rot.y = 0.0f;
                    }
                }
                if (player->timer > 30.0f) {
                    if (player->mode == 0) {
                        CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[4], 0.0f, 4.0f, 0x40000001);
                    } else {
                        Hu3DMotionOverlayReset(lbl_1_bss_28->players[player->partner]->mdl);
                        CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[0], 0.0f, 4.0f, 0x40000001);
                        Hu3DMotionOverlaySet(lbl_1_bss_28->players[player->partner]->mdl, lbl_1_bss_28->players[player->partner]->mot[7]);
                    }
                    CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                    player->phase++;
                }
                break;
            case 8:
                if (MgSeqModeGet() == 5) {
                    player->ctrlOn = 0;
                }
                player->alive = 0;
                player->phase = 0;
                player->timer = 0.0f;
                player->stickX = 0.0f;
                player->stickZ = 0.0f;
                if (player->mode == 0) {
                    player->unk36 = 0;
                } else {
                    player->unk36 = 2;
                }
                player->func = 0;
                lbl_1_bss_28->players[player->partner]->stickX = 0.0f;
                lbl_1_bss_28->players[player->partner]->stickZ = 0.0f;
                if (MgSeqModeGet() == 5) {
                    lbl_1_bss_28->players[player->partner]->ctrlOn = 1;
                }
                lbl_1_bss_28->players[player->partner]->alive = 1;
                if (player->mode == 0) {
                    lbl_1_bss_28->players[player->partner]->unk36 = 1;
                    if (lbl_1_data_C != 0) {
                        lbl_1_bss_28->players[player->partner]->spot = 28;
                    } else if (lbl_1_bss_1C != 0) {
                        lbl_1_bss_28->players[player->partner]->spot = 24;
                    } else if (lbl_1_bss_20 != 0) {
                        lbl_1_bss_28->players[player->partner]->spot = 25;
                    }
                } else {
                    lbl_1_bss_28->players[player->partner]->unk36 = 3;
                    if (lbl_1_data_C != 0) {
                        lbl_1_bss_28->players[player->partner]->spot = 25;
                    } else if (lbl_1_bss_1C != 0) {
                        lbl_1_bss_28->players[player->partner]->spot = 23;
                    } else if (lbl_1_bss_20 != 0) {
                        lbl_1_bss_28->players[player->partner]->spot = 24;
                    }
                }
                lbl_1_bss_28->players[player->partner]->func = PlayerWalk;
                lbl_1_bss_28->cams[player->camNo]->func = CameraFollow;
                lbl_1_bss_28->cams[player->camNo]->timer = 0.0f;
                lbl_1_bss_28->cams[player->camNo]->state = 0;
                break;
        }
    }
    player->timer += 1.0f;
}

void PlayerZoneCheck(M790PLAYER *player)
{
    if (player->func == PlayerWalk) {
        if (player->ground != 0 && (*player->ground & 1)) {
            if (player->mode != 0) {
                if (player->pos.x >= 5390.0f && player->alive != 0 && player->unk36 == 2) {
                    player->pos.x = 5390.0f;
                }
                if (player->pos.x >= 2600.0f && player->alive != 0 && player->unk36 == 3) {
                    player->pos.x = 2600.0f;
                }
                if (player->pos.x > 2600.0f && player->pos.x < 3000.0f && player->alive != 0 && player->pos.z >= -120.0f
                    && player->pos.z <= 120.0f) {
                    player->func = PlayerHandOver;
                    lbl_1_bss_28->players[player->partner]->func = 0;
                }
                if (player->pos.x <= 200.0f && player->alive != 0 && player->pos.z >= -120.0f && player->pos.z <= 120.0f) {
                    player->func = PlayerReturn;
                    lbl_1_bss_28->players[player->partner]->func = 0;
                }
            } else {
                if (player->pos.x <= 210.0f && player->alive != 0 && player->unk36 == 0) {
                    player->pos.x = 210.0f;
                }
                if (player->pos.x <= 3000.0f && player->alive != 0 && player->unk36 == 1) {
                    player->pos.x = 3000.0f;
                }
                if (player->pos.x > 2600.0f && player->pos.x < 3000.0f && player->alive != 0 && player->pos.z >= -120.0f
                    && player->pos.z <= 120.0f) {
                    player->func = PlayerHandOver;
                    lbl_1_bss_28->players[player->partner]->func = 0;
                }
                if (player->pos.x >= 5400.0f && player->pos.z >= -120.0f && player->pos.z <= 120.0f) {
                    player->func = PlayerGoal;
                    lbl_1_bss_28->players[player->partner]->func = 0;
                }
            }
        }
    }
}

void PlayerGoal(M790PLAYER *player)
{
    s32 x = 0;
    Vec in;
    Vec out;
    Vec sq;
    f32 sum;
    f32 dist;
    f32 nz;
    f32 ang;
    f32 ang2;
    f32 ang3;

    if (player->ground == 0 || (*player->ground & 1) == 0) {
        player->ctrlOn = 0;
        player->stickX = player->stickZ = 0.0f;
        player->func = PlayerThrow;
        if (player->mode == 0) {
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
        } else {
            Hu3DMotionOverlayReset(player->mdl);
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
        }
        lbl_1_bss_28->cams[player->camNo]->func = CameraToSpot;
        player->phase = 0;
        player->timer = 0.0f;
        return;
    }
    switch (player->phase) {
        case 0:
            in.x = 5500.0f - player->pos.x;
            in.y = 0.0f;
            in.z = -player->pos.z;
            PSVECNormalize(&in, &out);
            if (out.z > 1.0f) {
                out.z = 1.0f;
            }
            if (out.z < -1.0f) {
                out.z = -1.0f;
            }
            nz = out.z;
            ang = acos(nz);
            ang2 = ang;
            ang3 = ang2;
            if (out.x < 0.0f) {
                ang3 = -ang3;
            }
            player->rot.y = 57.29578f * ang3;
            player->stickX = in.x / 30.0f;
            player->stickZ = in.z / 30.0f;
            if (player->mot[5] != Hu3DMotionShiftIDGet(player->mdl) && player->mot[5] != Hu3DMotionIDGet(player->mdl)) {
                CharMotionShiftSet(player->charNo, player->mot[5], 0.0f, 4.0f, 0x40000001);
            }
            player->timer = 0.0f;
            player->phase++;
            break;
        case 1:
            player->pos.x += player->stickX;
            player->pos.z += player->stickZ;
            if (player->pos.x > 5500.0f) {
                player->pos.x = 5500.0f;
            }
            if (player->timer > 30.0f) {
                player->rot.y = 90.0f;
                CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                player->phase++;
            }
            break;
        case 2:
            lbl_1_bss_28->unk14[player->camNo]->rot.x = 0.0f;
            lbl_1_bss_28->unk14[player->camNo]->rot.y = 90.0f;
            lbl_1_bss_28->unk14[player->camNo]->rot.z = 0.0f;
            Hu3DModelObjPosGet(player->mdl, "c000m1-itemhook-r", &lbl_1_bss_28->unk14[player->camNo]->pos);
            Hu3DModelHookReset(player->mdl);
            if (player->camBit == 1 || player->camBit == 4) {
                HuAudFXPlay(0x7DB);
            } else {
                HuAudFXPlay(0x7DC);
            }
            Hu3DModelAttrReset(lbl_1_bss_28->unk14[player->camNo]->link->mdl, 1);
            lbl_1_bss_28->unk14[player->camNo]->func = ItemGoal;
            player->timer = 0.0f;
            player->phase++;
            break;
        case 3:
            if (28.0f == player->timer) {
                if (player->camBit == 1 || player->camBit == 4) {
                    HuAudFXPlay(0x7E2);
                } else {
                    HuAudFXPlay(0x7E3);
                }
            }
            if (lbl_1_bss_28->unk14[player->camNo]->flag != 0) {
                Hu3DModelAttrReset(lbl_1_bss_28->unk34[player->camNo]->itemMdl, 0x40000002);
                lbl_1_bss_28->unk14[player->camNo]->link->flag = 1;
                GoalFxPlay(player->camNo);
                CharMotionShiftSet(player->charNo, player->mot[9], 30.0f, 4.0f, 0x40000002);
                lbl_1_bss_28->unk14[player->camNo]->flag = 0;
                player->timer = 0.0f;
                player->phase++;
            }
            break;
        case 4:
            if (player->mot[9] == Hu3DMotionIDGet(player->mdl)) {
                CharMotionShiftSet(player->charNo, player->mot[0], 1.0f, 0.0f, 0x40000001);
                Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
            }
            if (10.0f == player->timer) {
                if (player->camBit == 1 || player->camBit == 4) {
                    HuAudFXPlay(0x7E4);
                } else {
                    HuAudFXPlay(0x7E5);
                }
            }
            if (player->timer > 45.0f) {
                Hu3DModelObjPosGet(player->mdl, "c000m1-itemhook-r", &lbl_1_bss_28->unk24[player->camNo]->target);
                Hu3DModelObjPosGet(lbl_1_bss_28->unk34[player->camNo]->itemMdl, "hook_j", &lbl_1_bss_28->unk24[player->camNo]->pos);
                Hu3DModelHookReset(lbl_1_bss_28->unk34[player->camNo]->itemMdl);
                lbl_1_bss_28->unk24[player->camNo]->func = ItemFlightC;
                player->phase++;
            }
            break;
        case 5:
            sq.x = (lbl_1_bss_28->unk24[player->camNo]->target.x - lbl_1_bss_28->unk24[player->camNo]->pos.x) * (lbl_1_bss_28->unk24[player->camNo]->target.x - lbl_1_bss_28->unk24[player->camNo]->pos.x);
            sq.y = (lbl_1_bss_28->unk24[player->camNo]->target.y - lbl_1_bss_28->unk24[player->camNo]->pos.y) * (lbl_1_bss_28->unk24[player->camNo]->target.y - lbl_1_bss_28->unk24[player->camNo]->pos.y);
            sq.z = (lbl_1_bss_28->unk24[player->camNo]->target.z - lbl_1_bss_28->unk24[player->camNo]->pos.z) * (lbl_1_bss_28->unk24[player->camNo]->target.z - lbl_1_bss_28->unk24[player->camNo]->pos.z);
            sum = sq.z + (sq.x + sq.y);
            dist = sqrt(sum);
            if (dist < 30.0f) {
                lbl_1_bss_28->unk24[player->camNo]->pos.x = lbl_1_bss_28->unk24[player->camNo]->pos.y = lbl_1_bss_28->unk24[player->camNo]->pos.z = 0.0f;
                lbl_1_bss_28->unk24[player->camNo]->rot.x = lbl_1_bss_28->unk24[player->camNo]->rot.y = lbl_1_bss_28->unk24[player->camNo]->rot.z = 0.0f;
                Hu3DModelHookSet(player->mdl, "c000m1-itemhook-r", lbl_1_bss_28->unk24[player->camNo]->itemMdl);
                lbl_1_bss_28->unk24[player->camNo]->flag = 1;
                if (player->camBit == 1 || player->camBit == 4) {
                    HuAudFXPlay(0x7D9);
                } else {
                    HuAudFXPlay(0x7DA);
                }
                player->timer = 0.0f;
                player->phase++;
            }
            break;
        case 6:
            if (player->timer > 10.0f) {
                Hu3DModelAttrReset(lbl_1_bss_28->map->mdlSky[player->camNo], 0x40000002);
                Hu3DMotionOverlayReset(player->mdl);
                CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, 0x40000001);
                Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
                lbl_1_bss_28->unk24[player->camNo]->flag = 0;
                player->timer = 0.0f;
                player->phase++;
            }
            break;
        case 7:
            player->rot.y -= 6.0f;
            player->pos.x -= 3.3333333f;
            if (player->rot.y < -90.0f) {
                player->rot.y = -90.0f;
            }
            if (player->timer > 30.0f) {
                player->phase++;
                Hu3DMotionOverlayReset(player->mdl);
                CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, 0x40000001);
                Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
            }
            break;
        case 8:
            if (MgSeqModeGet() != 5) {
                player->ctrlOn = 0;
            }
            player->mode = 1;
            player->unk36 = 2;
            player->phase = 0;
            player->timer = 0.0f;
            player->stickX = player->stickZ = 0.0f;
            lbl_1_bss_28->players[player->partner]->mode = 1;
            lbl_1_bss_28->players[player->partner]->unk36 = 3;
            player->func = PlayerWalk;
            break;
    }
    player->timer += 1.0f;
}

void PlayerReturn(M790PLAYER *player)
{
    if (player->mode != 0 && player->ctrlOn != 0 && player->alive != 0) {
        player->unk18 = 1;
        player->func = PlayerWalk;
    }
}

void PlayerWin(M790PLAYER *player)
{
    s32 i = 0;
    s32 win0;
    s32 win1;
    Vec in;
    Vec out;
    f32 ang3;
    f32 nz;
    f32 nz2;
    f32 ang;
    f32 ang2;
    f32 angB;
    f32 ang2B;

    if (player->ground == 0 || (*player->ground & 1) == 0) {
        player->ctrlOn = 0;
        player->stickX = player->stickZ = 0.0f;
        player->func = PlayerThrow;
        if (player->mode == 0) {
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
        } else {
            Hu3DMotionOverlayReset(player->mdl);
            CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
        }
        lbl_1_bss_28->cams[player->camNo]->func = CameraToSpot;
        return;
    }
    switch (player->phase) {
        case 0:
            MgSeqModeNext();
            in.x = 150.0f - player->pos.x;
            in.y = -player->pos.y;
            in.z = -player->pos.z;
            PSVECNormalize(&in, &out);
            if (out.z > 1.0f) {
                out.z = 1.0f;
            }
            if (out.z < -1.0f) {
                out.z = -1.0f;
            }
            nz = out.z;
            ang = acos(nz);
            ang2 = ang;
            ang3 = ang2;
            if (out.x < 0.0f) {
                ang3 = -ang3;
            }
            player->rot.y = 57.29578f * ang3;
            player->stickX = in.x / 20.0f;
            player->stickZ = in.z / 20.0f;
            Hu3DMotionOverlayReset(player->mdl);
            CharMotionShiftSet(player->charNo, player->mot[1], 0.0f, 4.0f, 0x40000001);
            Hu3DMotionOverlaySet(player->mdl, player->mot[8]);
            player->phase++;
            break;
        case 1:
            player->pos.x += player->stickX;
            player->pos.z += player->stickZ;
            if (player->pos.x < -170.0f) {
                player->pos.x = -170.0f;
            }
            if (player->timer > 20.0f) {
                player->phase++;
            }
            break;
        case 2:
            in.x = -170.0f - player->pos.x;
            in.y = -player->pos.y;
            in.z = -player->pos.z;
            PSVECNormalize(&in, &out);
            if (out.z > 1.0f) {
                out.z = 1.0f;
            }
            if (out.z < -1.0f) {
                out.z = -1.0f;
            }
            nz2 = out.z;
            angB = acos(nz2);
            ang2B = angB;
            ang3 = ang2B;
            if (out.x < 0.0f) {
                ang3 = -ang3;
            }
            player->rot.y = 57.29578f * ang3;
            player->stickX = in.x / 60.0f;
            player->stickZ = in.z / 60.0f;
            player->phase++;
            break;
        case 3:
            player->pos.x += player->stickX;
            player->pos.z += player->stickZ;
            if (player->pos.x < -170.0f) {
                player->pos.x = -170.0f;
            }
            if (player->timer > 80.0f) {
                player->phase++;
            }
            break;
        case 4:
            player->rot.y += 1.5f;
            if (player->rot.y > 0.0f) {
                Hu3DMotionOverlayReset(player->mdl);
                CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
                player->phase++;
            }
            break;
        case 5:
            WipeCreate(2, 0, 60);
            player->phase++;
            break;
        case 6:
            if (!WipeCheckEnd()) {
                player->pos.x = -290.0f;
                player->pos.y = 0.0f;
                player->pos.z = 0.0f;
                Hu3DMotionOverlayReset(player->mdl);
                CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                lbl_1_bss_28->players[player->partner]->pos.x = -50.0f;
                lbl_1_bss_28->players[player->partner]->pos.y = 0.0f;
                lbl_1_bss_28->players[player->partner]->pos.z = 0.0f;
                Hu3DMotionOverlayReset(lbl_1_bss_28->players[player->partner]->mdl);
                CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[0], 0.0f, 4.0f, 0x40000001);
                for (i = 0; i < 4; i++) {
                    if (i == player->camNo) {
                        lbl_1_bss_28->cams[i]->func = CameraPresetA;
                    } else {
                        Hu3DCameraKill(lbl_1_bss_28->cams[i]->bit);
                    }
                }
                ShadowSet(player);
                lbl_1_bss_28->flag = 0;
                Hu3DModelHookReset(player->mdl);
                Hu3DModelHookReset(lbl_1_bss_28->unk24[player->camNo]->itemMdl);
                Hu3DModelAttrSet(lbl_1_bss_28->unk24[player->camNo]->itemMdl, 1);
                Hu3DModelHookReset(lbl_1_bss_28->unk24[player->camNo]->link->mdl);
                Hu3DModelAttrReset(lbl_1_bss_28->unk24[player->camNo]->link->mdl, 1);
                Hu3DModelHookSet(lbl_1_bss_28->unk24[player->camNo]->mdl, "hook_lite", lbl_1_bss_28->unk24[player->camNo]->link->mdl);
                Hu3DModelAttrReset(lbl_1_bss_28->unk24[player->camNo]->mdl, 1);
                GoalFxBPlay(player->camNo);
                lbl_1_bss_28->unk24[player->camNo]->pos.x = -170.0f;
                lbl_1_bss_28->unk24[player->camNo]->pos.y = 0.0f;
                lbl_1_bss_28->unk24[player->camNo]->pos.z = 0.0f;
                player->phase++;
            }
            break;
        case 7:
            WipeCreate(1, 0, 60);
            lbl_1_bss_28->players[player->partner]->pos.y = 0.0f;
            player->phase++;
            break;
        case 8:
            if (!WipeCheckEnd()) {
                CharMotionShiftSet(player->charNo, player->mot[3], 0.0f, 4.0f, 0);
                CharMotionShiftSet(lbl_1_bss_28->players[player->partner]->charNo, lbl_1_bss_28->players[player->partner]->mot[3], 0.0f, 4.0f, 0);
                Hu3DMotionShiftSet(lbl_1_bss_28->unk54[player->camNo]->mdl, lbl_1_bss_28->unk54[player->camNo]->mot[3], 0.0f, 4.0f, 0x40000001);
                MgSeq8PWinSet(player->charNo, lbl_1_bss_28->players[player->partner]->charNo, -1, -1, -1, -1, -1, -1);
                win0 = player->no;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[win0].mgCoinBonus = 10;
                }
                win1 = lbl_1_bss_28->players[player->partner]->no;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[win1].mgCoinBonus = 10;
                }
                player->phase++;
            }
            break;
        case 9:
            if (player->timer > 120.0f) {
                player->phase = 0;
                player->func = 0;
                player->timer = 0.0f;
                MgSeqModeNext();
            }
            break;
    }
    player->timer += 1.0f;
}

void WinnerPick(void)
{
    s32 i = 0;
    s32 n = 0;
    s32 x = 0;
    s32 win = 0;
    f32 sx = 0.0f;
    f32 sz = 0.0f;
    s32 cand[4][2];
    M790PLAYER *player;

    i = 0;
    n = 0;
    for (; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player != 0 && player->unk18 != 0 && player->alive != 0) {
            cand[n][0] = i;
            cand[n][1] = frand() & 0xFF;
            player->phase = 0;
            player->timer = 0.0f;
            player->alive = 0;
            player->ctrlOn = 0;
            player->unk18 = 0;
            n++;
        }
    }
    if (n > 0) {
        if (n == 1) {
            lbl_1_bss_28->players[cand[0][0]]->alive = 1;
            lbl_1_bss_28->players[cand[0][0]]->func = PlayerWin;
            win = 0;
        } else if (n > 1) {
            for (i = 0; i < 4; i++) {
                if (cand[win][1] < cand[i][1]) {
                    win = i;
                }
            }
            lbl_1_bss_28->players[cand[win][0]]->alive = 1;
            lbl_1_bss_28->players[cand[win][0]]->func = PlayerWin;
        }
        for (i = 0; i < 8; i++) {
            player = lbl_1_bss_28->players[i];
            if (i != cand[win][0]) {
                sx = player->stickX;
                sz = player->stickZ;
                player->stickX = 0.0f;
                player->stickZ = 0.0f;
                if (player->ground != 0 && (*player->ground & 1)) {
                    player->alive = 0;
                }
                if (player->ground != 0 && (*player->ground & 1)) {
                    player->ctrlOn = 0;
                }
                if (player->func == PlayerWalk || player->func == PlayerReturn) {
                    player->func = 0;
                    if (player->mode == 0) {
                        CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, 0x40000001);
                    } else {
                        CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                    }
                } else if (player->func == NULL) {
                    CharMotionShiftSet(player->charNo, player->mot[0], 0.0f, 4.0f, 0x40000001);
                } else {
                    player->alive = 1;
                    player->stickX = sx;
                    player->stickZ = sz;
                }
            }
        }
    }
}

void PlayerSpotUpdate(M790PLAYER *player)
{
    s32 i = 0;
    s32 n;
    Vec v;
    f32 qx;
    f32 qy;
    f32 qz;
    f32 d1;
    f32 d2;

    if (lbl_1_data_C != 0) {
        n = 50;
    } else if (lbl_1_bss_1C != 0) {
        n = 51;
    } else {
        n = 51;
    }
    for (i = player->spot - 1; i < player->spot + 2; i++) {
        if (i < 1) {
            continue;
        }
        if (i > n - 2) {
            break;
        }
        v.x = lbl_1_data_3A4[player->spot].pos.x - player->lastGround.x;
        v.y = lbl_1_data_3A4[player->spot].pos.y - player->lastGround.y;
        v.z = lbl_1_data_3A4[player->spot].pos.z - player->lastGround.z;
        qx = v.x * v.x;
        qy = v.y * v.y;
        qz = v.z * v.z;
        d1 = sqrt(qz + (qx + qy));
        v.x = lbl_1_data_3A4[i].pos.x - player->lastGround.x;
        v.y = lbl_1_data_3A4[i].pos.y - player->lastGround.y;
        v.z = lbl_1_data_3A4[i].pos.z - player->lastGround.z;
        qx = v.x * v.x;
        qy = v.y * v.y;
        qz = v.z * v.z;
        d2 = sqrt(qz + (qx + qy));
        if (d1 > d2) {
            if (player->iscom == 0 || !(d2 > 150.0f)) {
                player->spot = i;
            }
        }
    }
}

void PlayerAi(M790PLAYER *player)
{
    s32 n;
    f32 smooth;
    s32 next2;
    s32 next;
    f32 dx;
    f32 dz;
    Vec in;
    Vec out;

    if (lbl_1_data_2D0[player->dif](player)) {
        if (lbl_1_data_C != 0) {
            n = 50;
        } else if (lbl_1_bss_1C != 0) {
            n = 51;
        } else {
            n = 51;
        }
        switch (player->dif) {
            case 0:
                smooth = 15.0f;
                break;
            case 1:
                smooth = 12.0f;
                break;
            case 2:
                smooth = 10.0f;
                break;
            case 3:
                smooth = 6.0f;
                break;
        }
        if (player->mode != 0) {
            next = player->spot - 1;
        } else {
            next = player->spot + 1;
        }
        next2 = next;
        in.x = lbl_1_data_3A4[next2].pos.x - player->pos.x;
        in.z = lbl_1_data_3A4[next2].pos.z - player->pos.z;
        PSVECNormalize(&in, &out);
        if (out.z > 1.0f) {
            out.z = 1.0f;
        }
        if (out.z < -1.0f) {
            out.z = -1.0f;
        }
        if (out.x > 1.0f) {
            out.x = 1.0f;
        }
        if (out.x < -1.0f) {
            out.z = -1.0f;
        }
        player->prevX = player->stickX;
        player->prevZ = player->stickZ;
        player->stickX = out.x;
        player->stickZ = out.z;
        dx = (player->stickX - player->prevX) / smooth;
        dz = (player->stickZ - player->prevZ) / smooth;
        player->stickX = player->prevX + dx;
        player->stickZ = player->prevZ + dz;
        if (player->mode == 0 && player->spot >= n - 2) {
            player->stickX = 0.8f;
            player->spot = n - 1;
        } else if (player->mode != 0 && player->spot == 1) {
            player->stickX = -0.8f;
        }
    }
}

s32 AiLevel0(M790PLAYER *player)
{
    if ((s32)player->aiTimer % 30 == 0) {
        if (((s32)frand() & 0x30) >= 0x20) {
            player->stickX /= 3.0f;
            player->stickZ /= 3.0f;
        }
    }
    if ((s32)player->aiTimer % 10 == 0) {
        if (((s32)frand() & 0x64) > 0x55) {
            player->aiFlag = 1;
        } else {
            player->aiFlag = 0;
        }
    }
    if ((s32)player->aiTimer % 30 == 0 && player->stickX <= 0.1f && player->stickZ <= 0.1f) {
        player->aiFlag = 1;
    }
    if (player->aiTimer >= 30.0f) {
        player->aiTimer = 0.0f;
    }
    player->aiTimer += 1.0f;
    if (player->aiFlag != 0) {
        return 1;
    }
    return 0;
}

s32 AiLevel1(M790PLAYER *player)
{
    if ((s32)player->aiTimer % 30 == 0) {
        if (((s32)frand() & 0x30) >= 0x20) {
            player->stickX /= 3.0f;
            player->stickZ /= 3.0f;
        }
    }
    if ((s32)player->aiTimer % 10 == 0) {
        player->aiFlag = frand() & 1;
    }
    if ((s32)player->aiTimer % 30 == 0 && player->stickX <= 0.1f && player->stickZ <= 0.1f) {
        player->aiFlag = 1;
    }
    if (player->aiTimer >= 30.0f) {
        player->aiTimer = 0.0f;
    }
    player->aiTimer += 1.0f;
    if (player->aiFlag != 0) {
        return 1;
    }
    return 0;
}

s32 AiLevel2(M790PLAYER *player)
{
    if ((s32)player->aiTimer % 30 == 0) {
        if (((s32)frand() & 0x30) >= 0x20) {
            player->stickX /= 3.0f;
            player->stickZ /= 3.0f;
        }
    }
    if ((s32)player->aiTimer % 5 == 0) {
        player->aiFlag = frand() & 1;
    }
    if ((s32)player->aiTimer % 30 == 0 && player->stickX <= 0.1f && player->stickZ <= 0.1f) {
        player->aiFlag = 1;
    }
    if (player->aiTimer >= 30.0f) {
        player->aiTimer = 0.0f;
    }
    player->aiTimer += 1.0f;
    if (player->aiFlag != 0) {
        return 1;
    }
    return 0;
}

s32 AiLevel3(M790PLAYER *player)
{
    if ((s32)player->aiTimer % 30 == 0) {
        if (((s32)frand() & 0x30) >= 0x30) {
            player->stickX /= 1.5f;
            player->stickZ /= 1.5f;
        }
    }
    if ((s32)player->aiTimer % 2 == 0) {
        player->aiFlag = frand() & 1;
    }
    if ((s32)player->aiTimer % 30 == 0 && player->stickX <= 0.1f && player->stickZ <= 0.1f) {
        player->aiFlag = 1;
    }
    if (player->aiTimer >= 30.0f) {
        player->aiTimer = 0.0f;
    }
    player->aiTimer += 1.0f;
    if (player->aiFlag != 0) {
        return 1;
    }
    return 0;
}

void JugemInit(void)
{
    s32 i = 0;
    M790FX *fx;
    s16 mdl;
    OMOBJ *obj;

    OSReport("---------------JUGEMINIT--------------------\n");
    obj = omAddObjEx(lbl_1_bss_28->objman, 0x101, 0, 0, 2, JugemObjFunc);
    lbl_1_bss_10 = obj;
    for (i = 0; i < 4; i++) {
        fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790FX), HU_MEMNUM_OVL);
        lbl_1_bss_28->unk44[i] = fx;
        memset(fx, 0, sizeof(M790FX));
        fx->link = FxSplashCreate(i);
        if (i == 0) {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80016, HU_MEMNUM_OVL, HEAP_DATA));
            fx->mdl = mdl;
        } else {
            fx->mdl = Hu3DModelLink(mdl);
        }
        fx->def = &lbl_1_data_2A8;
        fx->motion = Hu3DJointMotion(fx->mdl, HuDataSelHeapReadNum(fx->def->id, HU_MEMNUM_OVL, HEAP_DATA));
        Hu3DMotionSet(fx->mdl, fx->motion);
        Hu3DModelAttrSet(fx->mdl, fx->def->attr);
        fx->pos.x = 0.0f;
        fx->pos.y = 0.0f;
        fx->pos.z = 0.0f;
        fx->rot.x = 0.0f;
        fx->rot.y = 0.0f;
        fx->rot.z = 0.0f;
        fx->vel.x = 0.0f;
        fx->vel.y = 0.0f;
        fx->vel.z = 0.0f;
        fx->camBit = 1 << i;
        fx->func = 0;
        Hu3DModelAttrSet(fx->mdl, 1);
        Hu3DModelAttrSet(fx->mdl, 0x4000);
        Hu3DModelLayerSet(fx->mdl, 1);
        Hu3DModelCameraSet(fx->mdl, fx->camBit);
        Hu3DModelObjPosGet(fx->mdl, "itemhook_I", &fx->hook);
        fx->hook.y -= 150.0f;
        Hu3DModelPosSet(fx->mdl, fx->pos.x, fx->pos.y, fx->pos.z);
        Hu3DModelRotSet(fx->mdl, fx->rot.x, fx->rot.y, fx->rot.z);
    }
}

void JugemObjFunc(OMOBJ *obj)
{
    s32 i = 0;
    void (*func)(M790FX *fx, s32 no);

    for (i = 0; i < 4; i++) {
        func = lbl_1_bss_28->unk44[i]->func;
        if (func != 0) {
            func(lbl_1_bss_28->unk44[i], i);
        }
    }
}

void JugemRescue(M790FX *fx, s32 no)
{
    s32 i = 0;
    s32 found = -1;
    M790PLAYER *player;
    Vec in;
    Vec out;
    f32 nz;
    f32 ang;
    f32 ang2;
    f32 ang3;

    for (i = 0; i < 8; i++) {
        player = lbl_1_bss_28->players[i];
        if (player->camNo == no && player->alive != 0) {
            found = i;
            break;
        }
    }
    if (found == -1) {
        return;
    }
    player = lbl_1_bss_28->players[found];
    player->ctrlOn = 0;
    switch (fx->state) {
        case 0:
            fx->pos.x = player->pos.x;
            fx->pos.y = 2000.0f + fx->hook.y;
            fx->pos.z = player->pos.z;
            fx->target.x = player->spawn.x;
            fx->target.y = player->spawn.y;
            fx->target.z = player->spawn.z;
            in.x = player->spawn.x - player->pos.x;
            in.y = 0.0f;
            in.z = player->spawn.z - player->pos.z;
            PSVECNormalize(&in, &out);
            if (out.z > 1.0f) {
                out.z = 1.0f;
            }
            if (out.z < -1.0f) {
                out.z = -1.0f;
            }
            nz = out.z;
            ang = acos(nz);
            ang2 = ang;
            ang3 = ang2;
            if (out.x < 0.0f) {
                ang3 = -ang3;
            }
            fx->vel.x = in.x / 10.0f;
            fx->vel.y = 33.333332f;
            fx->vel.z = in.z / 10.0f;
            fx->rot.x = fx->rot.y = fx->rot.z = 0.0f;
            Hu3DModelAttrReset(fx->mdl, 1);
            fx->timer = 0.0f;
            fx->state++;
            break;
        case 1:
            fx->pos.y -= fx->vel.y;
            if (fx->pos.y < 0.0f) {
                fx->pos.y = 0.0f;
            }
            if (fx->timer > 60.0f) {
                fx->state++;
            }
            break;
        case 2:
            player->stickX = player->stickZ = 0.0f;
            if (player->mode == 0) {
                CharMotionShiftSet(player->charNo, player->mot[10], 0.0f, 4.0f, 0x40000001);
            } else {
                Hu3DMotionOverlayReset(player->mdl);
                CharMotionShiftSet(player->charNo, player->mot[10], 0.0f, 4.0f, 0x40000001);
            }
            Hu3DModelObjPosGet(fx->mdl, "itemhook_I", &player->pos);
            player->pos.x = fx->pos.x;
            player->pos.y = player->pos.y - 350.0f;
            player->pos.z = fx->pos.z;
            player->vy = 0.0f;
            fx->vel.y = (150.0f + (400.0f + fx->target.y)) / 40.0f;
            fx->timer = 0.0f;
            fx->state++;
            break;
        case 3:
            fx->pos.y += fx->vel.y;
            player->pos.y += fx->vel.y;
            player->vy = 0.0f;
            if (1.0f == fx->timer) {
                JugemSplash(fx);
            }
            if (fx->timer >= 40.0f) {
                fx->state++;
            }
            break;
        case 4:
            fx->pos.x += fx->vel.x;
            fx->pos.z += fx->vel.z;
            player->pos.x += fx->vel.x;
            player->pos.z += fx->vel.z;
            player->vy = 0.0f;
            if (fx->timer >= 50.0f) {
                Hu3DModelHookReset(fx->mdl);
                CharMotionShiftSet(player->charNo, player->mot[12], 0.0f, 2.0f, 0);
                player->vy -= 1500.0f;
                fx->timer = 0.0f;
                fx->state++;
            }
            break;
        case 5:
            if (player->ground != 0 && (*player->ground & 1)) {
                player->pos.x = player->spawn.x;
                player->pos.z = player->spawn.z;
                player->vy = 0.0f;
                if (player->mode == 0) {
                    CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 3.0f, 0x40000001);
                } else {
                    CharMotionShiftSet(player->charNo, player->mot[0], 1.0f, 3.0f, 0x40000001);
                    Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
                }
                fx->timer = 0.0f;
                fx->state++;
            }
            break;
        case 6:
            if (3.0f == fx->timer) {
                player->unkAC->flag = 1;
                player->unkB0->flag = 1;
                fx->link->flag = 1;
                if (player->mode == 0) {
                    lbl_1_bss_28->unk14[player->camNo]->rot.x = 0.0f;
                    lbl_1_bss_28->unk14[player->camNo]->rot.y = 0.0f;
                    lbl_1_bss_28->unk14[player->camNo]->rot.z = 0.0f;
                    CharMotionShiftSet(player->charNo, player->mot[4], 0.0f, 4.0f, 0x40000001);
                    lbl_1_bss_28->unk14[player->camNo]->pos.x = lbl_1_bss_28->unk14[player->camNo]->pos.y = lbl_1_bss_28->unk14[player->camNo]->pos.z = 0.0f;
                    Hu3DModelHookSet(player->mdl, "c000m1-itemhook-r", lbl_1_bss_28->unk14[player->camNo]->itemMdl);
                } else {
                    CharMotionShiftSet(player->charNo, player->mot[0], 1.0f, 4.0f, 0x40000001);
                    Hu3DMotionOverlaySet(player->mdl, player->mot[7]);
                    lbl_1_bss_28->unk24[player->camNo]->pos.x = lbl_1_bss_28->unk24[player->camNo]->pos.y = lbl_1_bss_28->unk24[player->camNo]->pos.z = 0.0f;
                    Hu3DModelHookSet(player->mdl, "c000m1-itemhook-r", lbl_1_bss_28->unk24[player->camNo]->itemMdl);
                }
                if (MgSeqModeGet() == 5) {
                    player->ctrlOn = 1;
                }
                player->vy -= 150.0f;
                player->func = PlayerWalk;
                fx->timer = 0.0f;
                fx->state++;
            }
            break;
        case 7:
            fx->state = 0;
            fx->timer = 0.0f;
            fx->func = 0;
            Hu3DModelAttrSet(fx->mdl, 1);
            break;
    }
    Hu3DModelPosSet(fx->mdl, fx->pos.x, fx->pos.y, fx->pos.z);
    Hu3DModelRotSet(fx->mdl, fx->rot.x, fx->rot.y, fx->rot.z);
    fx->timer += 1.0f;
    if (player != 0 && fx->state <= 7) {
        player->air = 0.0f;
    }
}

void CarrierInit(void)
{
    s32 i = 0;
    s32 j = 0;
    M790EFF *eff;
    s16 mdl;
    OMOBJ *obj;

    obj = omAddObjEx(lbl_1_bss_28->objman, 0x104, 0, 0, 3, CarrierObjFunc);
    lbl_1_bss_14 = obj;
    for (i = 0; i < 4; i++) {
        eff = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790EFF), HU_MEMNUM_OVL);
        lbl_1_bss_28->unk54[i] = eff;
        memset(eff, 0, sizeof(M790EFF));
        if (i == 0) {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80019, HU_MEMNUM_OVL, HEAP_DATA));
            eff->mdl = mdl;
        } else {
            eff->mdl = Hu3DModelLink(mdl);
        }
        for (j = 0; j < 4; j++) {
            eff->def = lbl_1_data_2B0;
            eff->mot[j] = Hu3DJointMotion(eff->mdl, HuDataSelHeapReadNum(eff->def[j].id, HU_MEMNUM_OVL, HEAP_DATA));
        }
        Hu3DMotionSet(eff->mdl, eff->mot[0]);
        Hu3DModelAttrSet(eff->mdl, eff->def[0].attr);
        Hu3DModelHookSet(eff->mdl, "itemhook_H", lbl_1_bss_28->unk14[i]->itemMdl);
        eff->camBit = 1 << i;
        eff->func = 0;
        eff->pos.x = -170.0f;
        eff->pos.y = 80.0f;
        eff->pos.z = -190.0f;
        eff->rot.x = 0.0f;
        eff->rot.y = 0.0f;
        eff->rot.z = 0.0f;
        Hu3DModelAttrSet(eff->mdl, 0x4000);
        Hu3DModelCameraSet(eff->mdl, eff->camBit);
        Hu3DModelLayerSet(eff->mdl, 1);
        Hu3DModelPosSet(eff->mdl, eff->pos.x, eff->pos.y, eff->pos.z);
        Hu3DModelRotSet(eff->mdl, eff->rot.x, eff->rot.y, eff->rot.z);
    }
}

void CarrierObjFunc(OMOBJ *obj)
{
    s32 i = 0;
    M790EFF *eff;
    void (*func)(M790EFF *eff, s32 no);

    for (i = 0; i < 4; i++) {
        eff = lbl_1_bss_28->unk54[i];
        if (eff != 0 && eff->func != 0) {
            func = eff->func;
            func(eff, i);
        }
    }
}

void CarrierThrow(M790EFF *eff, s32 no)
{
    switch (eff->state) {
        case 0:
            if (eff->timer > 30.0f) {
                Hu3DMotionShiftSet(eff->mdl, eff->mot[2], 0.0f, 4.0f, eff->def[2].attr);
                lbl_1_bss_28->unk14[no]->flag = 1;
                eff->state++;
            }
            break;
        case 1:
            if (eff->timer > 46.0f) {
                eff->timer = 0.0f;
                eff->state++;
            }
            break;
        case 2:
            Hu3DModelHookReset(eff->mdl);
            Hu3DModelObjPosGet(eff->mdl, "itemhook_H", &lbl_1_bss_28->unk14[no]->pos);
            lbl_1_bss_28->unk14[no]->func = ItemFlightA;
            if (eff->camBit == 1 || eff->camBit == 4) {
                HuAudFXPlay(0x7DB);
            } else {
                HuAudFXPlay(0x7DC);
            }
            eff->state++;
            break;
        case 3:
            if (Hu3DMotionEndCheck(eff->mdl)) {
                Hu3DMotionShiftSet(eff->mdl, eff->mot[0], 0.0f, 4.0f, eff->def[0].attr);
                eff->state++;
            }
            break;
        case 4:
            eff->func = 0;
            eff->state = 0;
            eff->timer = 0.0f;
            break;
    }
    eff->timer += 1.0f;
}

void EffectInit(void)
{
    OSReport("---------------EFFECTINIT--------------------\n");
}

M790PLAYERFX *FxSplashCreate(s32 no)
{
    M790PLAYERFX *fx;

    fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PLAYERFX), HU_MEMNUM_OVL);
    memset(fx, 0, sizeof(M790PLAYERFX));
    fx->camBit = 1 << no;
    fx->flag = 1;
    fx->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA8001F, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(fx->mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(fx->mdl, 0);
    Hu3DModelTPLvlSet(fx->mdl, 1.0f);
    Hu3DModelCameraSet(fx->mdl, fx->camBit);
    Hu3DModelAttrSet(fx->mdl, 1);
    Hu3DModelAttrSet(fx->mdl, 0x40000002);
    fx->pos.x = fx->pos.y = fx->pos.z = 0.0f;
    fx->rot.x = fx->rot.y = fx->rot.z = 0.0f;
    Hu3DModelPosSet(fx->mdl, fx->pos.x, fx->pos.y, fx->pos.z);
    Hu3DModelRotSet(fx->mdl, fx->pos.x, fx->pos.y, fx->pos.z);
    return fx;
}

void JugemSplash(M790FX *fx)
{
    M790PLAYERFX *link = fx->link;

    if (link->flag != 0) {
        link->flag = 0;
        link->pos.x = fx->pos.x;
        link->pos.y = -99.0f;
        link->pos.z = fx->pos.z;
        Hu3DModelPosSet(link->mdl, link->pos.x, link->pos.y, link->pos.z);
        Hu3DModelAttrReset(link->mdl, 0x40000002);
        Hu3DModelAttrReset(link->mdl, 1);
        Hu3DMotionTimeSet(link->mdl, 0.0f);
        Hu3DMotionSpeedSet(link->mdl, 1.0f);
        if (fx->camBit == 1 || fx->camBit == 4) {
            HuAudFXPlay(0x7DF);
        } else {
            HuAudFXPlay(0x7E0);
        }
    }
}

void PlayerSplash(M790PLAYER *player)
{
    M790PLAYERFX *link = player->unkB0;

    if (link->flag != 0) {
        link->flag = 0;
        link->pos.x = player->pos.x;
        link->pos.y = -99.0f;
        link->pos.z = player->pos.z;
        Hu3DModelPosSet(link->mdl, link->pos.x, link->pos.y, link->pos.z);
        Hu3DModelAttrReset(link->mdl, 0x40000002);
        Hu3DModelAttrReset(link->mdl, 1);
        Hu3DMotionTimeSet(link->mdl, 0.0f);
        Hu3DMotionSpeedSet(link->mdl, 1.0f);
    }
}

void JugemFxUpdate(s32 camNo)
{
    M790FX *fx = lbl_1_bss_28->unk44[camNo];
    M790PLAYERFX *link = fx->link;

    if (link != 0 && Hu3DMotionEndCheck(link->mdl)) {
        Hu3DModelAttrSet(link->mdl, 0x40000002);
        Hu3DModelAttrSet(link->mdl, 1);
        Hu3DMotionTimeSet(link->mdl, 0.0f);
        Hu3DMotionSpeedSet(link->mdl, 1.0f);
    }
}

void PlayerFxUpdate(M790PLAYER *player)
{
    M790PLAYERFX *link = player->unkB0;

    if (link != 0 && Hu3DMotionEndCheck(link->mdl)) {
        Hu3DModelAttrSet(link->mdl, 0x40000002);
        Hu3DModelAttrSet(link->mdl, 1);
        Hu3DMotionTimeSet(link->mdl, 0.0f);
        Hu3DMotionSpeedSet(link->mdl, 1.0f);
    }
}

M790PLAYERFX *FxFallCreate(s32 no)
{
    M790PLAYERFX *fx;

    fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PLAYERFX), HU_MEMNUM_OVL);
    memset(fx, 0, sizeof(M790PLAYERFX));
    fx->camBit = 1 << GwPlayerConf[no].grp;
    fx->flag = 1;
    fx->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA8001E, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(fx->mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(fx->mdl, 3);
    Hu3DModelTPLvlSet(fx->mdl, 1.0f);
    Hu3DModelCameraSet(fx->mdl, fx->camBit);
    Hu3DModelAttrSet(fx->mdl, 0x40000001);
    Hu3DModelAttrSet(fx->mdl, 1);
    Hu3DModelAttrSet(fx->mdl, 0x40000002);
    fx->pos.x = fx->pos.y = fx->pos.z = 0.0f;
    fx->rot.x = fx->rot.y = fx->pos.z = 0.0f;
    Hu3DModelPosSet(fx->mdl, fx->pos.x, fx->pos.y, fx->pos.z);
    Hu3DModelRotSet(fx->mdl, fx->rot.x, fx->rot.y, fx->rot.z);
    return fx;
}

void PlayerFallFx(s32 no)
{
    M790PLAYER *player = lbl_1_bss_28->players[no];
    M790PLAYERFX *link = player->unkAC;

    if (link->flag != 0) {
        link->flag = 0;
        link->pos.x = player->pos.x;
        link->pos.y = -99.0f;
        link->pos.z = player->pos.z;
        Hu3DModelPosSet(link->mdl, link->pos.x, link->pos.y, link->pos.z);
        Hu3DModelAttrReset(link->mdl, 0x40000002);
        Hu3DModelAttrReset(link->mdl, 1);
        Hu3DMotionTimeSet(link->mdl, 0.0f);
        Hu3DMotionSpeedSet(link->mdl, 1.0f);
        if (player->camBit == 1 || player->camBit == 4) {
            HuAudFXPlay(0x7DD);
        } else {
            HuAudFXPlay(0x7DE);
        }
    }
}

void PlayerFallFxUpdate(s32 no)
{
    M790PLAYER *player = lbl_1_bss_28->players[no];
    M790PLAYERFX *link = player->unkAC;

    if (Hu3DMotionTimeGet(link->mdl) >= 100.0f) {
        Hu3DModelAttrSet(link->mdl, 0x40000002);
        Hu3DModelAttrSet(link->mdl, 1);
        Hu3DMotionTimeSet(link->mdl, 0.0f);
        Hu3DMotionSpeedSet(link->mdl, 1.0f);
    }
}

M790PLAYERFX *FxGoalCreate(s32 no)
{
    M790PLAYERFX *fx;

    fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PLAYERFX), HU_MEMNUM_OVL);
    memset(fx, 0, sizeof(M790PLAYERFX));
    fx->camBit = 1 << no;
    fx->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80021, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(fx->mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(fx->mdl, 3);
    Hu3DModelTPLvlSet(fx->mdl, 1.0f);
    Hu3DModelCameraSet(fx->mdl, fx->camBit);
    Hu3DModelAttrSet(fx->mdl, 1);
    Hu3DModelAttrSet(fx->mdl, 0x40000001);
    fx->pos.x = fx->pos.y = fx->pos.z = 0.0f;
    fx->rot.x = fx->rot.y = fx->pos.z = 0.0f;
    Hu3DModelPosSet(fx->mdl, fx->pos.x, fx->pos.y, fx->pos.z);
    Hu3DModelRotSet(fx->mdl, fx->rot.x, fx->rot.y, fx->rot.z);
    return fx;
}

void GoalFxPlay(s32 camNo)
{
    M790PROP *prop = lbl_1_bss_28->unk24[camNo];
    M790PLAYERFX *link = prop->link;

    Hu3DModelAttrReset(link->mdl, 1);
    Hu3DMotionTimeSet(link->mdl, 0.0f);
    Hu3DMotionSpeedSet(link->mdl, 1.0f);
}

M790PLAYERFX *FxGoalBCreate(s32 no)
{
    M790PLAYERFX *fx;

    fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PLAYERFX), HU_MEMNUM_OVL);
    memset(fx, 0, sizeof(M790PLAYERFX));
    fx->camBit = 1 << no;
    fx->mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80020, HU_MEMNUM_OVL, HEAP_DATA));
    Hu3DModelScaleSet(fx->mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(fx->mdl, 3);
    Hu3DModelTPLvlSet(fx->mdl, 1.0f);
    Hu3DModelCameraSet(fx->mdl, fx->camBit);
    Hu3DModelAttrSet(fx->mdl, 1);
    Hu3DModelAttrSet(fx->mdl, 0x40000001);
    fx->pos.x = -170.0f;
    fx->pos.y = fx->pos.z = 0.0f;
    fx->rot.x = fx->rot.y = fx->pos.z = 0.0f;
    Hu3DModelPosSet(fx->mdl, fx->pos.x, fx->pos.y, fx->pos.z);
    Hu3DModelRotSet(fx->mdl, fx->rot.x, fx->rot.y, fx->rot.z);
    return fx;
}

void GoalFxBPlay(s32 camNo)
{
    M790PROP *prop = lbl_1_bss_28->unk24[camNo];
    M790PLAYERFX *link = prop->link2;

    Hu3DModelAttrReset(link->mdl, 1);
    Hu3DModelAttrSet(link->mdl, 0x40000001);
    Hu3DMotionTimeSet(link->mdl, 0.0f);
    Hu3DMotionSpeedSet(link->mdl, 1.0f);
}

M790PLAYERFX *ParticleCreate(s32 no)
{
    M790PLAYERFX *fx;

    fx = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PLAYERFX), HU_MEMNUM_OVL);
    memset(fx, 0, sizeof(M790PLAYERFX));
    fx->camBit = 1 << no;
    fx->anim = HuSprAnimRead(HuDataReadNum(0xA80022, HU_MEMNUM_OVL));
    fx->mdl = Hu3DParticleCreate(fx->anim, 60);
    Hu3DModelPosSet(fx->mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(fx->mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelLayerSet(fx->mdl, 2);
    Hu3DModelAttrSet(fx->mdl, 1);
    Hu3DModelAttrSet(fx->mdl, 0x4000);
    Hu3DParticleColSet(fx->mdl, 255, 255, 255);
    Hu3DParticleTPLvlSet(fx->mdl, 1.0f);
    Hu3DParticleScaleSet(fx->mdl, 30.0f);
    Hu3DParticleAttrSet(fx->mdl, 1);
    Hu3DModelCameraSet(fx->mdl, fx->camBit);
    Hu3DParticleBlendModeSet(fx->mdl, 1);
    Hu3DParticleHookSet(fx->mdl, ParticleHook);
    return fx;
}

void ParticleHook(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data;
    s32 i = 0;
    s32 cam = 0;
    Vec *pos;
    s32 idx = 0;
    // f32 c;

    while (model != &Hu3DData[idx]) {
        idx++;
    }
    for (cam = 0; cam < 4; cam++) {
        if (idx == lbl_1_bss_28->unk14[cam]->link->mdl) {
            pos = &lbl_1_bss_28->unk14[cam]->pos;
            break;
        }
    }
    if (pos == NULL) {
        return;
    }
    if (particle->count == 0) {
        data = particle->data;
        for (i = 0; i < particle->maxCnt;) {
            data->time = 0;
            data->parManId = 0;
            data->zRot = 30.0f + (s32)(frand() & 0x64);
            i++;
            data++;
        }
    }
    data = particle->data;
    for (i = 0; i < particle->maxCnt;) {
        switch (data->time) {
            case 0:
                data->color.r = 255;
                data->color.g = 255;
                data->color.b = 255;
                data->color.a = 255;
                data->scale = 0.0f;
                data->time++;
                break;
            case 1:
                if (frandmod(400) > 370) {
                    data->time++;
                }
                break;
            case 2:
                data->color.r = 255;
                data->color.g = 255;
                data->color.b = 255;
                data->scale = 30.0f;
                data->pos.x = pos->x;
                data->pos.y = pos->y;
                data->pos.z = pos->z;
                if (lbl_1_bss_28->unk14[cam]->timer >= 10.0f) {
                    // data->pos.x += (cos(M_PI * (4.5f * (lbl_1_bss_28->unk14[cam]->timer - 10.0f)) / 180.0) * frandmod(100) - 50.0);
                    // data->pos.x = data->pos.x + ((+c) * frandmod(100) - 50.0);
                    // data->pos.x += (c * (s32)frandmod(100) - 50.0);
                    // data->pos.x += (c * (int)frandmod(100) - 50.0);
                    // data->pos.x += ((s32)frandmod(100) * c - 50.0);
                    // data->pos.x += ((f32)c * frandmod(100) - 50.0);
                    // data->pos.x += -50.0 + (c * frandmod(100));
                    // data->pos.x = data->pos.x + ((c * (double)frandmod(100)) - 50.0);
                    
                    // c = (c * frandmod(100) - 50.0);
                    // data->pos.x += c;


                    data->pos.x += (frandmod(100) *  cos(M_PI * (4.5f * (lbl_1_bss_28->unk14[cam]->timer - 10.0f)) / 180.0) - 50.0);
                    data->pos.y = data->pos.y + (frandmod(100) *sin(M_PI * (4.5f * (lbl_1_bss_28->unk14[cam]->timer - 10.0f)) / 180.0) - 50.0);
                }
                data->time++;
                break;
            case 3:
                data->pos.y -= 2.0f;
                data->zRot += 0.2f;
                data->color.a = data->color.a - 1.0f;
                if (data->color.a <= 5.0f) {
                    data->color.a = 0;
                    data->time = 0;
                    if (lbl_1_bss_28->unk14[cam]->link->flag != 0) {
                        data->time = -1;
                    }
                }
                break;
        }
        i++;
        data++;
    }
}

void ItemInit(void)
{
    s32 x = 0;
    OMOBJ *obj;

    OSReport("---------------ItemINIT--------------------\n");
    obj = omAddObjEx(lbl_1_bss_28->objman, 0x106, 0, 0, 6, ItemObjFunc);
    lbl_1_bss_18 = obj;
    ItemCreateA();
    ItemCreateB();
    ItemCreateC();
}

void ItemObjFunc(OMOBJ *obj)
{
    s32 i = 0;
    M790PROP *prop;
    void (*func)(M790PROP *prop);

    for (i = 0; i < 4; i++) {
        prop = lbl_1_bss_28->unk14[i];
        if (prop != 0 && prop->func != 0) {
            func = prop->func;
            func(prop);
        }
        Hu3DModelPosSet(prop->itemMdl, prop->pos.x, prop->pos.y, prop->pos.z);
        Hu3DModelRotSet(prop->itemMdl, prop->rot.x, prop->rot.y, prop->rot.z);
        Hu3DModelScaleSet(prop->itemMdl, prop->scale.x, prop->scale.y, prop->scale.z);
    }
    for (i = 0; i < 4; i++) {
        prop = lbl_1_bss_28->unk24[i];
        if (prop != 0 && prop->func != 0) {
            func = prop->func;
            func(prop);
        }
        Hu3DModelPosSet(prop->link->mdl, prop->link->pos.x, prop->link->pos.y, prop->link->pos.z);
        Hu3DModelPosSet(prop->itemMdl, prop->pos.x, prop->pos.y, prop->pos.z);
        Hu3DModelPosSet(prop->mdl, prop->pos.x, prop->pos.y, prop->pos.z);
        Hu3DModelRotSet(prop->itemMdl, prop->rot.x, prop->rot.y, prop->rot.z);
        Hu3DModelScaleSet(prop->itemMdl, prop->scale.x, prop->scale.y, prop->scale.z);
    }
    for (i = 0; i < 4; i++) {
        prop = lbl_1_bss_28->unk34[i];
        if (prop != 0 && prop->func != 0) {
            func = prop->func;
            func(prop);
        }
        Hu3DModelPosSet(prop->itemMdl, prop->pos.x, prop->pos.y, prop->pos.z);
        Hu3DModelRotSet(prop->itemMdl, prop->rot.x, prop->rot.y, prop->rot.z);
        Hu3DModelScaleSet(prop->itemMdl, prop->scale.x, prop->scale.y, prop->scale.z);
    }
}

void ItemCreateA(void)
{
    s32 i = 0;
    M790PROP *prop;
    s16 mdl;

    for (i = 0; i < 4; i++) {
        prop = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PROP), HU_MEMNUM_OVL);
        lbl_1_bss_28->unk14[i] = prop;
        memset(prop, 0, sizeof(M790PROP));
        lbl_1_bss_28->unk14[i]->link = ParticleCreate(i);
        if (i == 0) {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80012, HU_MEMNUM_OVL, HEAP_DATA));
            prop->itemMdl = mdl;
        } else {
            prop->itemMdl = Hu3DModelLink(mdl);
        }
        prop->camBit = 1 << i;
        prop->func = 0;
        prop->pos.x = 0.0f;
        prop->pos.y = 0.0f;
        prop->pos.z = 0.0f;
        prop->rot.x = 0.0f;
        prop->rot.y = 180.0f;
        prop->rot.z = 90.0f;
        prop->scale.x = 1.0f;
        prop->scale.y = 1.0f;
        prop->scale.z = 1.0f;
        Hu3DModelCameraSet(prop->itemMdl, prop->camBit);
        Hu3DModelAttrSet(prop->itemMdl, 0x4000);
        Hu3DModelLayerSet(prop->itemMdl, 2);
        Hu3DModelPosSet(prop->itemMdl, prop->pos.x, prop->pos.y, prop->pos.z);
        Hu3DModelRotSet(prop->itemMdl, prop->rot.x, prop->rot.y, prop->rot.z);
    }
}

void ItemFlightA(M790PROP *prop)
{
    s32 a = 0;
    s32 b = 0;

    switch (prop->state) {
        case 0:
            prop->dir.x = (prop->target.x - prop->pos.x) / 50.0f;
            prop->dir.z = (prop->target.z - prop->pos.z) / 50.0f;
            prop->timer = 0.0f;
            prop->state++;
            break;
        case 1:
            if (prop->timer <= 50.0f) {
                prop->pos.x += prop->dir.x;
                prop->pos.z += prop->dir.z;
            }
            prop->vy = prop->vy - 0.4f;
            prop->dir.y = 10.0f + prop->vy;
            prop->pos.y += prop->dir.y;
            prop->rot.z += -1.8f;
            if (prop->rot.y < 0.0f) {
                prop->rot.y = 0.0f;
            }
            if (prop->rot.z < 0.0f) {
                prop->rot.z = 0.0f;
            }
            if (prop->timer > 90.0f || prop->flag != 0) {
                prop->pos.x = prop->pos.y = prop->pos.z = 0.0f;
                prop->timer = 0.0f;
                prop->flag = 0;
                prop->state++;
            }
            break;
        case 2:
            prop->func = 0;
            prop->state = 0;
            prop->timer = 0.0f;
            prop->vy = 0.0f;
            break;
    }
    prop->timer += 1.0f;
}

void ItemFlightB(M790PROP *prop)
{
    s32 a = 0;
    s32 b = 0;

    switch (prop->state) {
        case 0:
            prop->dir.x = (prop->target.x - prop->pos.x) / 50.0f;
            prop->dir.y = 0.0f;
            prop->vy = 0.0f;
            prop->dir.z = (prop->target.z - prop->pos.z) / 50.0f;
            prop->timer = 0.0f;
            prop->state++;
            break;
        case 1:
            if (prop->timer <= 50.0f) {
                prop->pos.x += prop->dir.x;
                prop->pos.z += prop->dir.z;
            }
            prop->vy = prop->vy - 0.35f;
            prop->dir.y = 10.0f + prop->vy;
            prop->pos.y += prop->dir.y;
            if (prop->timer > 90.0f || prop->flag != 0) {
                prop->timer = 0.0f;
                prop->flag = 0;
                prop->state++;
            }
            break;
        case 2:
            prop->func = 0;
            prop->state = 0;
            prop->timer = 0.0f;
            prop->vy = 0.0f;
            break;
    }
    prop->timer += 1.0f;
}

void ItemGoal(M790PROP *prop)
{
    switch (prop->state) {
        case 0:
            prop->dir.x = 10.0f;
            prop->dir.y = (100.0f - prop->pos.y) / 20.0f;
            prop->dir.z = -prop->pos.z / 20.0f;
            if (prop->timer > 10.0f) {
                prop->state++;
            }
            break;
        case 1:
            prop->rot.y += 18.0f;
            prop->rot.z += 9.0f;
            if (prop->rot.y >= 180.0f) {
                prop->rot.y = 180.0f;
            }
            if (prop->rot.z >= 90.0f) {
                prop->rot.z = 90.0f;
            }
            prop->pos.x += prop->dir.x;
            prop->pos.y += prop->dir.y;
            prop->pos.z += prop->dir.z;
            if (prop->pos.x > 5700.0f) {
                prop->pos.x = 5700.0f;
            }
            if (prop->timer > 20.0f) {
                prop->scale.x -= 0.1f;
                prop->scale.y -= 0.1f;
                prop->scale.z -= 0.1f;
            }
            if (prop->timer > 30.0f) {
                prop->state++;
            }
            break;
        case 2:
            Hu3DModelAttrSet(prop->itemMdl, 1);
            Hu3DModelAttrSet(prop->hook, 1);
            prop->flag = 1;
            prop->state = 0;
            prop->timer = 0.0f;
            prop->func = 0;
            prop->vy = 0.0f;
            break;
    }
    prop->timer += 1.0f;
}

void ItemFallA(M790PROP *prop)
{
    prop->vy = prop->vy - 1.1f;
    prop->dir.y = 20.0f + prop->vy;
    prop->pos.y += prop->dir.y;
    if (prop->pos.y < prop->target.y - 50.0f && prop->timer > 30.0f) {
        prop->pos.y = prop->target.y - 50.0f;
    }
    if (prop->timer <= 35.0f) {
        prop->pos.x = prop->pos.x + prop->dir.x / 35.0f;
        prop->pos.z = prop->pos.z + prop->dir.z / 35.0f;
    }
    if (prop->timer > 100.0f) {
        prop->func = 0;
        prop->timer = 0.0f;
        prop->vy = 0.0f;
    }
    prop->timer += 1.0f;
}

void ItemCreateB(void)
{
    s32 i = 0;
    M790PROP *prop;
    s16 mdl;
    s16 mdl2;

    for (i = 0; i < 4; i++) {
        prop = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PROP), HU_MEMNUM_OVL);
        lbl_1_bss_28->unk24[i] = prop;
        memset(prop, 0, sizeof(M790PROP));
        if (i == 0) {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80014, HU_MEMNUM_OVL, HEAP_DATA));
            prop->itemMdl = mdl;
            mdl2 = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80013, HU_MEMNUM_OVL, HEAP_DATA));
            prop->mdl = mdl2;
        } else {
            prop->itemMdl = Hu3DModelLink(mdl);
            prop->mdl = Hu3DModelLink(mdl2);
        }
        lbl_1_bss_28->unk24[i]->link = FxGoalCreate(i);
        Hu3DModelHookSet(prop->itemMdl, "hook_lite", lbl_1_bss_28->unk24[i]->link->mdl);
        lbl_1_bss_28->unk24[i]->link2 = FxGoalBCreate(i);
        prop->camBit = 1 << i;
        prop->func = 0;
        prop->pos.x = 0.0f;
        prop->pos.y = 0.0f;
        prop->pos.z = 0.0f;
        prop->rot.x = 0.0f;
        prop->rot.y = 0.0f;
        prop->rot.z = 0.0f;
        prop->scale.x = 1.0f;
        prop->scale.y = 1.0f;
        prop->scale.z = 1.0f;
        Hu3DModelCameraSet(prop->mdl, prop->camBit);
        Hu3DModelCameraSet(prop->itemMdl, prop->camBit);
        Hu3DModelAttrSet(prop->itemMdl, 0x4000);
        Hu3DModelAttrSet(prop->mdl, 0x4000);
        Hu3DModelAttrSet(prop->mdl, 1);
        Hu3DModelLayerSet(prop->itemMdl, 2);
        Hu3DModelLayerSet(prop->mdl, 2);
        Hu3DModelPosSet(prop->itemMdl, prop->pos.x, prop->pos.y, prop->pos.z);
        Hu3DModelRotSet(prop->itemMdl, prop->rot.x, prop->rot.y, prop->rot.z);
        Hu3DModelPosSet(prop->mdl, prop->pos.x, prop->pos.y, prop->pos.z);
        Hu3DModelRotSet(prop->mdl, prop->rot.x, prop->rot.y, prop->rot.z);
    }
}

void ItemFlightC(M790PROP *prop)
{
    switch (prop->state) {
        case 0:
            prop->dir.x = (prop->target.x - prop->pos.x) / 50.0f;
            prop->dir.z = (prop->target.z - prop->pos.z) / 50.0f;
            prop->dir.y = 0.0f;
            prop->vy = 0.0f;
            prop->state++;
            break;
        case 1:
            prop->vy = prop->vy - 0.8f;
            prop->dir.y = 20.0f + prop->vy;
            prop->pos.y += prop->dir.y;
            if (prop->timer <= 50.0f) {
                prop->pos.x += prop->dir.x;
                prop->pos.z += prop->dir.z;
            }
            if (prop->timer > 60.0f || prop->flag != 0) {
                prop->pos.x = prop->pos.y = prop->pos.z = 0.0f;
                prop->timer = 0.0f;
                prop->flag = 0;
                prop->state++;
            }
            break;
        case 2:
            if (prop->timer > 30.0f) {
                prop->timer = 0.0f;
                prop->func = 0;
                prop->state = 0;
                prop->vy = 0.0f;
            }
            break;
    }
    prop->timer += 1.0f;
}

void ItemFlightD(M790PROP *prop)
{
    s32 a = 0;
    s32 b = 0;

    switch (prop->state) {
        case 0:
            prop->dir.x = (prop->target.x - prop->pos.x) / 50.0f;
            prop->dir.y = 0.0f;
            prop->vy = 0.0f;
            prop->dir.z = (prop->target.z - prop->pos.z) / 50.0f;
            prop->timer = 0.0f;
            prop->state++;
            break;
        case 1:
            if (prop->timer <= 50.0f) {
                prop->pos.x += prop->dir.x;
                prop->pos.z += prop->dir.z;
            }
            prop->vy = prop->vy - 0.4f;
            prop->dir.y = 10.0f + prop->vy;
            prop->pos.y += prop->dir.y;
            if (prop->timer > 90.0f || prop->flag != 0) {
                prop->pos.x = prop->pos.y = prop->pos.z = 0.0f;
                prop->timer = 0.0f;
                prop->flag = 0;
                prop->state++;
            }
            break;
        case 2:
            prop->func = 0;
            prop->state = 0;
            prop->timer = 0.0f;
            prop->vy = 0.0f;
            break;
    }
    prop->timer += 1.0f;
}

void ItemFallB(M790PROP *prop)
{
    prop->vy = prop->vy - 1.1f;
    prop->dir.y = 20.0f + prop->vy;
    prop->pos.y += prop->dir.y;
    if (prop->pos.y < prop->target.y - 75.0f && prop->timer > 30.0f) {
        prop->pos.y = prop->target.y - 75.0f;
    }
    if (prop->timer <= 35.0f) {
        prop->pos.x = prop->pos.x + prop->dir.x / 35.0f;
        prop->pos.z = prop->pos.z + prop->dir.z / 35.0f;
    }
    if (prop->timer > 100.0f) {
        prop->func = 0;
        prop->timer = 0.0f;
        prop->vy = 0.0f;
    }
    prop->timer += 1.0f;
}

void ItemCreateC(void)
{
    s32 i = 0;
    M790PROP *prop;
    s16 mdl;

    for (i = 0; i < 4; i++) {
        prop = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M790PROP), HU_MEMNUM_OVL);
        lbl_1_bss_28->unk34[i] = prop;
        memset(prop, 0, sizeof(M790PROP));
        if (i == 0) {
            mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0xA80015, HU_MEMNUM_OVL, HEAP_DATA));
            prop->itemMdl = mdl;
        } else {
            prop->itemMdl = Hu3DModelLink(mdl);
        }
        prop->camBit = 1 << i;
        prop->func = 0;
        prop->pos.x = 5800.0f;
        prop->pos.y = 0.0f;
        prop->pos.z = 0.0f;
        prop->rot.x = 0.0f;
        prop->rot.y = 0.0f;
        prop->rot.z = 0.0f;
        prop->scale.x = 1.0f;
        prop->scale.y = 1.0f;
        prop->scale.z = 1.0f;
        Hu3DModelHookSet(prop->itemMdl, "hook_j", lbl_1_bss_28->unk24[i]->itemMdl);
        Hu3DModelCameraSet(prop->itemMdl, prop->camBit);
        Hu3DModelLayerSet(prop->itemMdl, 2);
        Hu3DModelAttrSet(prop->itemMdl, 0x4000);
        Hu3DModelAttrSet(prop->itemMdl, 0x40000002);
        Hu3DModelPosSet(prop->itemMdl, prop->pos.x, prop->pos.y, prop->pos.z);
        Hu3DModelRotSet(prop->itemMdl, prop->rot.x, prop->rot.y, prop->rot.z);
    }
}
