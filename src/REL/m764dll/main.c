#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/process.h"
#include "game/wipe.h"

/* m764: 4 player minigame on a stage with a scene model and a camera. Work structs are guesses
 * from field use. The game work lives in lbl_1_bss_0 and is 0x104C bytes. */

extern void *memset(void *dst, int val, u32 n);

struct M764Game_s;

/* COM brain of a player, 0x18 bytes. */
typedef struct M764Com_s {
    /* 0x00 */ struct M764Input_s *input;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s16 level; /* 0 = hardest .. 3 = easiest, from the CPU difficulty */
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s32 cnt; /* frames left of the current steering decision */
    /* 0x10 */ f32 sx; /* smoothed stick, -1..1 */
    /* 0x14 */ f32 sy;
} M764COM; /* size 0x18 */

/* Input of a player, 0x34 bytes. */
typedef struct M764Input_s {
    /* 0x00 */ struct M764Player_s *player;
    /* 0x04 */ M764COM com;
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 btn;
    /* 0x24 */ s32 btnDown;
    /* 0x28 */ s8 stkX;
    /* 0x29 */ s8 stkY;
    /* 0x2A */ u16 btnRep;
    /* 0x2C */ s8 subStkX;
    /* 0x2D */ s8 subStkY;
    /* 0x2E */ u8 trigL;
    /* 0x2F */ u8 trigR;
    /* 0x30 */ u8 dStk;
    /* 0x31 */ u8 dStkDown;
    /* 0x32 */ u8 unk32[2];
} M764INPUT; /* size 0x34 */

/* Entry of a decoration list (stage->mdl2[i]), 0x18 bytes. */
typedef struct M764StageMdl_s {
    /* 0x00 */ struct M764Stage_s *stage;
    /* 0x04 */ s16 mdl;
    /* 0x06 */ s16 idx;
    /* 0x08 */ s32 tick; /* counted up every frame by fn_1_BE18 */
    /* 0x0C */ Vec pos;
} M764STAGEMDL; /* size 0x18 */

/* Player work (game->player[i]), 0xB8 bytes. */
typedef struct M764Player_s {
    /* 0x00 */ struct M764Game_s *game;
    /* 0x04 */ s16 type; /* 0 idle/walk, 10 and 20 hit reactions */
    /* 0x06 */ s16 state;
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s32 cnt;
    /* 0x10 */ s16 pos; /* slot index used for the start x position */
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 charNo;
    /* 0x18 */ s16 mdl;
    /* 0x1A */ u8 unk1A[0x12];
    /* 0x2C */ OMOBJ *obj;
    /* 0x30 */ s16 order; /* shuffled slot order */
    /* 0x32 */ u8 unk32[2];
    /* 0x34 */ Vec pos0;
    /* 0x40 */ Vec pos1;
    /* 0x4C */ f32 rotY;
    /* 0x50 */ f32 velY;
    /* 0x54 */ s16 unk54;
    /* 0x56 */ s16 unk56;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ f32 walkPhase;
    /* 0x60 */ struct M764Player_s *near; /* nearest living other player */
    /* 0x64 */ f32 nearDist;
    /* 0x68 */ struct M764Player_s *partner; /* player overlapping this frame */
    /* 0x6C */ s32 hit; /* set once knocked out */
    /* 0x70 */ s32 active;
    /* 0x74 */ s32 unk74;
    /* 0x78 */ u8 unk78[0xC]; /* input (0x84) overlays to the end */
    /* 0x84 */ M764INPUT input;
} M764PLAYER; /* size 0xB8 */

/* Region table for fn_1_714C: bounds in the 2D playfield, and a cell offset pair. */
typedef struct M764Region_s {
    /* 0x00 */ f32 x0;
    /* 0x04 */ f32 y0;
    /* 0x08 */ f32 z0;
    /* 0x0C */ f32 x1;
    /* 0x10 */ f32 y1;
    /* 0x14 */ f32 z1;
    /* 0x18 */ s16 cellX;
    /* 0x1A */ s16 cellY;
} M764REGION; /* size 0x1C */

/* Sub object of a stage entry, 0xC4 bytes. */
typedef struct M764StageSub_s {
    /* 0x00 */ void *owner;
    /* 0x04 */ s32 frame;
    /* 0x08 */ s32 on; /* frames left of the emit burst */
    /* 0x0C */ s32 active;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s16 mdl; /* particle model */
    /* 0x1E */ u8 unk1E[2];
    /* 0x20 */ Vec pos;
    /* 0x2C */ f32 sway;
    /* 0x30 */ s16 slot[24]; /* particle slot in use flags */
    /* 0x60 */ f32 phase[24]; /* sway of each slot */
    /* 0xC0 */ s32 se; /* sound handle, -1 when none */
} M764STAGESUB; /* size 0xC4 */

/* Stage entry (stage->obj[i]), 0x164 bytes. Behaviour is chosen by type (fn_1_8388): each type is a
 * state machine that moves a model in from below and back out. */
typedef struct M764StageObj_s {
    /* 0x00 */ struct M764Stage_s *stage;
    /* 0x04 */ s16 type;
    /* 0x06 */ s16 state;
    /* 0x08 */ s32 tick; /* frame counter for the scale pulse */
    /* 0x0C */ s32 cnt;
    /* 0x10 */ s16 idx;
    /* 0x12 */ s16 mdl12;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec prevPos;
    /* 0x2C */ Vec goal;
    /* 0x38 */ s16 near;
    /* 0x3A */ u8 unk3A[2];
    /* 0x3C */ Vec mdlPos;
    /* 0x48 */ f32 rateA;
    /* 0x4C */ f32 speed; /* smoothed move speed */
    /* 0x50 */ f32 rateB;
    /* 0x54 */ s16 mdl54;
    /* 0x56 */ u8 unk56[2];
    /* 0x58 */ s32 on;
    /* 0x5C */ s32 prevOn;
    /* 0x60 */ M764STAGESUB sub;
    /* 0x124 */ s16 hold;
    /* 0x126 */ u8 unk126[2];
    /* 0x128 */ Vec pos128;
    /* 0x134 */ struct M764Player_s *target; /* player the marker follows (type 2) */
    /* 0x138 */ s16 mdl138;
    /* 0x13A */ u8 unk13A[2];
    /* 0x13C */ Vec pos13C;
    /* 0x148 */ Vec pos148;
    /* 0x154 */ s32 flag154;
    /* 0x158 */ f32 baseY; /* tilt angle in type 2 */
    /* 0x15C */ f32 radius;
    /* 0x160 */ s16 period;
    /* 0x162 */ u8 unk162[2];
} M764STAGEOBJ; /* size 0x164 */

/* Stage work (game->stage), 0xC70 bytes. */
typedef struct M764Stage_s {
    /* 0x00 */ struct M764Game_s *game;
    /* 0x04 */ s16 phase; /* 0 init, 1 wait start, 2 scroll up, 3 free play, 4 done */
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s32 phaseTime;
    /* 0x0C */ s16 step; /* attack script step, 0..8 */
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s32 cnt; /* frames in the current step */
    /* 0x14 */ s32 busy; /* any entry still running its cycle */
    /* 0x18 */ f32 camY; /* added to the camera offsets */
    /* 0x1C */ s16 mdl[6]; /* mdl[5] is hidden by the intro */
    /* 0x28 */ ANIMDATA *anim; /* particle sprite */
    /* 0x2C */ s32 emitTime; /* length of the emit burst */
    /* 0x30 */ s16 light;
    /* 0x32 */ u8 unk32[2];
    /* 0x34 */ f32 glow; /* 0..1, how many particles are alive */
    /* 0x38 */ M764STAGEOBJ obj[3];
    /* 0x464 */ M764STAGEMDL mdl2[11];
    /* 0x56C */ s16 parMdl; /* particle model */
    /* 0x56E */ s16 parOn[128];
    /* 0x66E */ u8 unk66E[2];
    /* 0x670 */ Vec parPos[128];
} M764STAGE; /* size 0xC70 */

/* Scene work (game->scene), 0x1C bytes. */
typedef struct M764Scene_s {
    /* 0x00 */ struct M764Game_s *game;
    /* 0x04 */ s16 mdl4;
    /* 0x06 */ s16 mdl6;
    /* 0x08 */ s16 mdl8; /* moves with the offset vector */
    /* 0x0A */ s16 mot[7];
    /* 0x18 */ s16 mdl18; /* also moves with the offset vector */
    /* 0x1A */ u8 unk1A[2];
} M764SCENE;

/* Camera work (game->cam), 0xA4 bytes. */
typedef struct M764Cam_s {
    /* 0x00 */ struct M764Game_s *game;
    /* 0x04 */ s32 cameraBit;
    /* 0x08 */ s16 mode; /* 0 follows posBase, 1 constant-speed chase */
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec target;
    /* 0x24 */ Vec posBase;
    /* 0x30 */ Vec targetBase;
    /* 0x3C */ Vec posSm; /* smoothed pos */
    /* 0x48 */ Vec targetSm; /* smoothed target */
    /* 0x54 */ Vec shakePos;
    /* 0x60 */ Vec shakeTarget;
    /* 0x6C */ Vec up;
    /* 0x78 */ f32 follow; /* follow factor */
    /* 0x7C */ f32 unk7C;
    /* 0x80 */ f32 unk80;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ s32 unk88;
    /* 0x8C */ u16 shakeType; /* 0 x, 1 y, 2 z, 3 all */
    /* 0x8E */ u8 unk8E[2];
    /* 0x90 */ s32 shakeTime;
    /* 0x94 */ Vec shakeAmp; /* x amplitude, y decay, z phase step */
    /* 0xA0 */ f32 shakePhase;
} M764CAM; /* size 0xA4 */

/* Game work (lbl_1_bss_0), 0x104C bytes. */
typedef struct M764Game_s {
    /* 0x00 */ OMOBJMAN *objman;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ s16 mode; /* last MgSeq mode handler that ran */
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s32 time;
    /* 0x10 */ s16 step;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 cnt;
    /* 0x18 */ s32 se[3]; /* [0] GMes id, [1] BGM handle, [2] se handle */
    /* 0x24 */ s16 light;
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ M764PLAYER player[4];
    /* 0x308 */ M764STAGE stage;
    /* 0xF78 */ M764SCENE scene;
    /* 0xF94 */ M764CAM cam;
    /* 0x1038 */ Vec ofs;
    /* 0x1044 */ s32 hold;
    /* 0x1048 */ s32 frame;
} M764GAME; /* size 0x104C */

void fn_1_9B4(M764GAME *game, OMOBJMAN *objman);
s32 fn_1_E50(M764GAME *game, s32 arg);
void fn_1_DAC(M764GAME *game);
void fn_1_1AA0(M764STAGE *stage, M764GAME *game);
void fn_1_1E08(M764STAGE *stage);
void fn_1_4238(M764SCENE *scene, M764GAME *game);
void fn_1_4600(M764SCENE *scene);
void fn_1_47D4(M764CAM *cam, M764GAME *game);
void fn_1_B33C(M764STAGESUB *sub, M764STAGEOBJ *obj);
void fn_1_BC64(M764STAGEMDL *p, s32 idx, M764STAGE *stage);
void fn_1_7F2C(M764STAGEOBJ *obj, s16 idx, M764STAGE *stage);
void fn_1_38A8(HU3D_MODEL *model, Mtx *mtx);
void fn_1_4928(M764CAM *cam, s32 bit);
void fn_1_1540(Vec *out, Vec *v, Vec *dir);
void fn_1_15BC(Vec *pos, Vec *limit);
void fn_1_49F8(M764CAM *cam);
void fn_1_5C8C(M764PLAYER *player, s32 no, M764GAME *game);
void fn_1_5F5C(M764PLAYER *player);
void fn_1_4A28(M764CAM *cam);
void fn_1_4D68(M764CAM *cam);
void fn_1_B4E4(M764STAGESUB *sub);
s32 fn_1_327C(M764STAGE *stage, Vec *pos, Vec *out);
s32 fn_1_8388(M764STAGEOBJ *obj);
s32 fn_1_8E70(M764STAGEOBJ *obj);
s32 fn_1_A398(M764STAGEOBJ *obj);
s32 fn_1_A7E4(M764STAGEOBJ *obj);
s32 fn_1_ACE0(M764STAGEOBJ *obj);
void fn_1_B0DC(M764STAGEOBJ *obj);
void fn_1_7340(M764COM *com);
s32 fn_1_5FD4(M764PLAYER *player);
void fn_1_6828(M764PLAYER *player);
s32 fn_1_6AA8(M764PLAYER *player);
s32 fn_1_6CAC(M764PLAYER *player);
s32 fn_1_1EBC(M764STAGE *stage);

void fn_1_8328(M764STAGEOBJ *obj);
void fn_1_BDD8(M764STAGEMDL *p);
s32 fn_1_C27C(M764GAME *game);
void fn_1_C710(M764GAME *game);
s32 fn_1_C810(M764GAME *game);
s32 fn_1_C8AC(M764GAME *game);
s32 fn_1_CB14(M764GAME *game);
void fn_1_BE28(M764GAME *game);
void fn_1_CD5C(M764GAME *game);
void fn_1_4F40(M764CAM *cam);
void fn_1_B48C(M764STAGESUB *sub);
void fn_1_6F20(M764INPUT *input);
void fn_1_BE18(M764STAGEMDL *p);

void fn_1_100(s16 mode, s16 frame);
void fn_1_198(s16 mode, s16 frame);
void fn_1_1F8(s16 mode, s16 frame);
void fn_1_264(s16 mode, s16 frame);
void fn_1_2E8(s16 mode, s16 frame);
void fn_1_378(s16 mode, s16 frame);
void fn_1_3D4(s16 mode, s16 frame);
void fn_1_49C(s16 mode, s16 frame);
void fn_1_4F0(s16 mode, s16 frame);
void fn_1_594(s16 mode, s16 frame);

/* bss (declared in reverse). bss_18 (128 Vecs) and bss_618 (128 s16 timers) are filled by fn_1_1EBC (positions of particles that hit the floor). */
Vec lbl_1_bss_74C;
Vec lbl_1_bss_740;
s32 lbl_1_bss_73C;
s16 lbl_1_bss_738;
Vec lbl_1_bss_728;
Vec lbl_1_bss_71C;
s32 lbl_1_bss_718;
s16 lbl_1_bss_618[128];
Vec lbl_1_bss_18[128];
s32 lbl_1_bss_10[2];
s16 lbl_1_bss_8[4];
OMOBJMAN *lbl_1_bss_4;
M764GAME *lbl_1_bss_0;

/* Data */
s32 lbl_1_data_0 = 1;
MGSEQPARAM lbl_1_data_4 = { 0, 0, fn_1_100, fn_1_1F8, fn_1_264, fn_1_378, fn_1_3D4, fn_1_49C, fn_1_4F0, fn_1_594, fn_1_198 };
Vec lbl_1_data_30 = { 0.0f, 20000.0f, 100.0f };
Vec lbl_1_data_3C = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_48 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_54 = { 0.0f, 1000.0f, 1000.0f };
Vec lbl_1_data_60 = { -1.0f, -1.0f, -1.0f };
GXColor lbl_1_data_6C = { 0xCC, 0xCC, 0xCC, 0xFF };
Vec lbl_1_data_70 = { 0.0f, 0.0f, 300.0f };
Vec lbl_1_data_7C = { 0.0f, 0.1f, -1.0f };
GXColor lbl_1_data_88 = { 0xFF, 0x30, 0x20, 0xFF };
/* Motion data ids of the scene model (last entry is unused padding). */
u32 lbl_1_data_B0[8] = { 0x8E000B, 0x8E000C, 0x8E000D, 0x8E000E, 0x8E000F, 0x8E0010, 0x8E0011, 0 };
/* Motion data ids of a player. */
u32 lbl_1_data_118[8] = { 0xB00000, 0xB00001, 0xB00002, 0xB00027, 0xB0001B, 0xB00006, 0xAA0031, 0xB00013 };
Vec lbl_1_data_D0 = { 0.0f, 200.0f, 2000.0f };
Vec lbl_1_data_DC = { 0.0f, 100.0f, 0.0f };
f32 lbl_1_data_E8 = 40.0f;
char lbl_1_data_EC[6] = "PX:%f";
char lbl_1_data_F2[6] = "PY:%f";
char lbl_1_data_F8[6] = "PZ:%f";
char lbl_1_data_FE[6] = "IX:%f";
char lbl_1_data_104[6] = "IY:%f";
char lbl_1_data_10A[6] = "IZ:%f";
char lbl_1_data_110[8] = "FOVY:%f";
Vec lbl_1_data_2A8 = { 0.0f, 117.5f, 350.0f };
M764PLAYER *lbl_1_data_368[4];
Vec lbl_1_data_2E0[11] = {
    { -480.0f, 1012.5f, 0.0f }, { -240.0f, 1012.5f, 0.0f }, { 0.0f, 1012.5f, 0.0f }, { 0.0f, 1687.5f, 0.0f },
    { 240.0f, 1687.5f, 0.0f }, { 480.0f, 1687.5f, 0.0f }, { -385.714294f, 2314.28564f, 0.0f },
    { 385.714294f, 2314.28564f, 0.0f }, { 0.0f, 2700.0f, 0.0f }, { -385.714294f, 3085.71435f, 0.0f },
    { 385.714294f, 3085.71435f, 0.0f },
};
char lbl_1_data_2B4[12] = "rgbkoopa";
M764REGION lbl_1_data_138[13] = {
    { -675.0f, -675.0f, 0.0f, 675.0f, 652.5f, 0.0f, 0, 1 },
    { -675.0f, 555.0f, 0.0f, 675.0f, 892.5f, 0.0f, 2, 0 },
    { 120.0f, 555.0f, 0.0f, 675.0f, 1207.5f, 0.0f, 0, 1 },
    { -675.0f, 1132.5f, 0.0f, 675.0f, 1567.5f, 0.0f, -1, 0 },
    { -675.0f, 1132.5f, 0.0f, -120.0f, 1834.2856f, 0.0f, 0, 1 },
    { -675.0f, 1807.5f, 0.0f, -60.0f, 2194.2856f, 0.0f, 2, 0 },
    { -240.0f, 1807.5f, 0.0f, 240.0f, 2340.0f, 0.0f, 0, 1 },
    { -675.0f, 2314.2856f, 0.0f, 0.0f, 2700.0f, 0.0f, -2, 1 },
    { 0.0f, 2314.2856f, 0.0f, 675.0f, 2700.0f, 0.0f, 2, 1 },
    { -675.0f, 2700.0f, 0.0f, 0.0f, 2965.7144f, 0.0f, 3, 1 },
    { 0.0f, 2700.0f, 0.0f, 675.0f, 2965.7144f, 0.0f, -3, 1 },
    { -240.0f, 2820.0f, 0.0f, 240.0f, 3495.0f, 0.0f, 0, 2 },
    { -675.0f, 3255.0f, 0.0f, 675.0f, 4050.0f, 0.0f, 0, 1 },
};

void ObjectSetup(void)
{
    lbl_1_bss_4 = omInitObjMan(0x200, 0x2000);
    omGameSysInit(lbl_1_bss_4);
    MgSeqCreate(&lbl_1_data_4);
    MgSeqModeHookAdd(MGSEQ_MODE_START_END, fn_1_2E8);
}

/* Audio wrappers. */
#pragma dont_inline on
s32 fn_1_5DC(s32 se)
{
    return HuAudFXPlay(se);
}

void fn_1_604(s32 se)
{
    HuAudFXStop(se);
}

void fn_1_62C(s32 se, s32 speed)
{
    HuAudFXFadeOut(se, speed);
}

void fn_1_65C(s32 se, s16 pan)
{
    HuAudFXPanning(se, pan);
}

void fn_1_68C(s32 se, s16 vol)
{
    HuAudFXVolSet(se, vol);
}

void fn_1_6BC(Vec *pos, Vec *heading, f32 dist, f32 speed, f32 start, f32 front, f32 back)
{
    HuAudFXListnerSetEX(pos, heading, dist, speed, start, front, back);
}

s32 fn_1_714(s16 stream)
{
    return HuAudSStreamPlay(stream);
}

void fn_1_73C(s32 stream, s32 time)
{
    HuAudSStreamFadeOut(stream, time);
}

void fn_1_76C(void)
{
    HuAudAllStop();
}

s32 fn_1_78C(s16 bgm)
{
    return HuAudBGMPlay(bgm);
}

s32 fn_1_7B4(s16 jingle)
{
    return HuAudJinglePlay(jingle);
}

s32 fn_1_7DC(s16 stream, s16 chan)
{
    return HuAudSStreamChanPlay(stream, chan);
}
#pragma dont_inline reset

void fn_1_100(s16 mode, s16 frame)
{
    M764GAME *game;

    game = lbl_1_bss_0 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M764GAME), HU_MEMNUM_OVL);
    memset(lbl_1_bss_0, 0, sizeof(M764GAME));
    fn_1_9B4(game, lbl_1_bss_4);
    game->mode = 0;
    game->step = 0;
    game->time = game->cnt = 0;
    fn_1_BE28(game);
    MgSeqModeNext();
}

void fn_1_198(s16 mode, s16 frame)
{
    M764GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    fn_1_DAC(game);
    HuMemDirectFree(lbl_1_bss_0);
    lbl_1_bss_0 = NULL;
    MgSeqModeNext();
}

void fn_1_1F8(s16 mode, s16 frame)
{
    M764GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    if (fn_1_C27C(game) != 0) {
        lbl_1_bss_8[0] = 0;
        MgSeqModeNext();
    }
    game->mode = 1;
    fn_1_E50(game, 0);
}

void fn_1_264(s16 mode, s16 frame)
{
    M764GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOn();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] < 0) {
        game->se[1] = fn_1_78C(0x43);
    }
    lbl_1_bss_8[0]++;
    game->mode = 2;
    fn_1_E50(game, 0);
}

void fn_1_2E8(s16 mode, s16 frame)
{
    s32 i;
    M764GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 3;
    for (i = 0; i < 4; i++) {
        M764PLAYER *player = &game->player[i];
        player->unk74 = 1;
    }
    fn_1_E50(game, 0);
    lbl_1_data_0 = 1;
}

void fn_1_378(s16 mode, s16 frame)
{
    M764GAME *game = lbl_1_bss_0;

    game->hold = 1;
    game->mode = 4;
    MgSeqModeChangeOff();
    if (fn_1_E50(game, 1) != 0) {
        MgSeqModeNext();
    }
}

void fn_1_3D4(s16 mode, s16 frame)
{
    M764GAME *game = lbl_1_bss_0;
    M764STAGE *stage = &game->stage;
    M764SCENE *scene = &game->scene;
    s32 i;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    if (lbl_1_data_0 != 0) {
        for (i = 0; i < 4; i++) {
            M764PLAYER *player = &game->player[i];
            player->unk74 = 0;
            player->input.com.iscom = 0;
        }
        lbl_1_data_0 = 0;
    }
    game->hold = 0;
    game->mode = 5;
    fn_1_E50(game, 0);
}

void fn_1_49C(s16 mode, s16 frame)
{
    M764GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    fn_1_C710(game);
    game->mode = 6;
    fn_1_E50(game, 0);
}

void fn_1_4F0(s16 mode, s16 frame)
{
    M764GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOff();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] >= 0 && (GMesStatGet(gmesId) & 0x10)) {
        fn_1_73C(game->se[1], 1000);
        game->se[1] = -1;
    }
    if (fn_1_C810(game) != 0) {
        MgSeqModeNext();
    }
    game->mode = 7;
    fn_1_E50(game, 0);
}

void fn_1_594(s16 mode, s16 frame)
{
    M764GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 8;
    fn_1_E50(game, 0);
}

#pragma dont_inline on
/* Plays/pans a sound by an on-screen position (x in 0..576, y in 0..480). */
void fn_1_80C(s32 se, Vec *pos, s32 doVol, s32 doPan)
{
    f32 pan;
    f32 vol;
    f32 y;

    if (doPan != 0) {
        pan = 2.0f * (pos->x / 576.0f - 0.5f);
        pan = 64.0f + 16.0f * pan;
        HuAudFXPanning(se, (s16)pan);
    }
    if (doVol != 0) {
        y = pos->y / 480.0f;
        y = (y > 1.0f) ? 1.0f : ((y < 0.0f) ? 0.0f : y);
        vol = 104.0f + 23.0f * y;
        HuAudFXVolSet(se, (s16)vol);
    }
}
#pragma dont_inline reset

void fn_1_9B4(M764GAME *game, OMOBJMAN *objman)
{
    s32 i, j;
    s16 tmp;
    s16 a, b;
    Vec dirN;

    memset(game, 0, sizeof(M764GAME));
    game->objman = objman;
    game->time = 3600;
    {
        Vec ofs = { 0.0f, 0.0f, 0.0f };
        Vec *po = &ofs;

        game->ofs = *po;
    }
    game->se[0] = -1;
    game->se[1] = -1;
    game->se[2] = -1;
    fn_1_47D4(&game->cam, game);
    {
        Vec dir = { 0.0f, 0.0f, 0.0f };

        dir.x = -lbl_1_data_54.x;
        dir.y = -lbl_1_data_54.y;
        dir.z = -lbl_1_data_54.z;
        {
            Vec *pd = &dir;

            dirN = *pd;
        }
        PSVECNormalize(&dirN, &lbl_1_data_60);
    }
    game->light = Hu3DGLightCreateV(&lbl_1_data_54, &lbl_1_data_60, &lbl_1_data_6C);
    Hu3DGLightStaticSet(game->light, 1);
    Hu3DGLightInfinitytSet(game->light);
    Hu3DAmbColorSet(0.5f, 0.5f, 0.5f);
    fn_1_1AA0(&game->stage, game);
    fn_1_4238(&game->scene, game);
    for (i = 0; i < 4; i++) {
        fn_1_5C8C(&game->player[i], i, game);
    }
    {
        s16 order[4] = { 0, 1, 2, 3 };

        for (i = 0; i < 16; i++) {
            a = frand() & 3;
            b = frand() & 3;
            tmp = order[a];
            order[a] = order[b];
            order[b] = tmp;
        }
        for (i = 0; i < 4; i++) {
            game->player[i].order = order[i];
        }
    }
    for (i = 0; i < 4; i++) {
        for (j = i + 1; j < 4; j++) {
            if (game->player[i].order > game->player[j].order && game->player[i].input.com.level < game->player[j].input.com.level) {
                tmp = game->player[i].order;
                game->player[i].order = game->player[j].order;
                game->player[j].order = tmp;
            }
        }
    }
    Hu3DBGColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    Hu3DNoSyncSet(1);
    Hu3DShadowCreate(40.0f, 20.0f, 50000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowSizeSet(200);
    Hu3DShadowPosSet(&lbl_1_data_30, &lbl_1_data_48, &lbl_1_data_3C);
    lbl_1_bss_10[0] = frand() % 180 + 60;
}

#pragma dont_inline on
void fn_1_BE18(M764STAGEMDL *p)
{
    p->tick++;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1148(M764GAME *game, s32 on)
{
    M764STAGE *stage = &game->stage;
    M764SCENE *scene = &game->scene;

    if (on != 0) {
        Hu3DModelAttrSet(scene->mdl18, 1);
        Hu3DModelAttrSet(scene->mdl8, 1);
        Hu3DModelShadowReset(scene->mdl8);
    } else {
        Hu3DModelAttrReset(scene->mdl18, 1);
        Hu3DModelAttrReset(scene->mdl8, 1);
    }
}

/* Starts a timed camera move by an offset. */
void fn_1_4F14(M764CAM *cam, s32 time, f32 x, f32 y, f32 z)
{
    cam->shakeType = 1;
    cam->shakeTime = time;
    cam->shakeAmp.x = x;
    cam->shakeAmp.y = y;
    cam->shakeAmp.z = z;
    cam->shakePhase = 90.0f;
}

/* Camera shake step: sine on one axis (or all), decays and ends by zeroing the shake vectors. */
void fn_1_4D68(M764CAM *cam)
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
            cam->shakeAmp.x = cam->shakeAmp.y = cam->shakeAmp.z = cam->shakePhase = cam->shakeTime = 0;
        }
    }
}

/* Per frame camera update: shake, then follow the goal (mode 0 exponential, mode 1 constant speed). */
void fn_1_4A28(M764CAM *cam)
{
    M764GAME *game = cam->game;
    M764STAGE *stage = &game->stage;
    Vec vDelta;
    Vec vOut;
    Vec vOut2;
    Vec vTarget;
    Vec vPos;
    f32 dist;

    fn_1_4D68(cam);
    switch (cam->mode) {
    case 0:
        cam->pos.y = lbl_1_data_D0.y + stage->camY;
        cam->target.y = lbl_1_data_DC.y + stage->camY;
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

#pragma dont_inline reset

void fn_1_BE28(M764GAME *game)
{
    M764SCENE *scene = &game->scene;
    M764STAGE *stage = &game->stage;
    M764CAM *cam = &game->cam;
    Vec pos;
    Vec shPos;
    Vec shTarget;
    Vec shUp;
    s32 i;

    pos = (Vec){ 0.0f, 4050.0f, 0.0f };
    Hu3DModelPosSetV(scene->mdl18, &pos);
    Hu3DModelAttrReset(scene->mdl18, 1);
    lbl_1_bss_728 = pos;
    Hu3DMotionSet(scene->mdl8, scene->mot[5]);
    pos.y += 1340.0f;
    pos.z += -1520.0f;
    Hu3DModelPosSetV(scene->mdl8, &pos);
    lbl_1_bss_71C = pos;
    Hu3DModelRotSet(scene->mdl8, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(scene->mdl8, 1);
    cam->pos = cam->posBase = cam->posSm = (Vec){ 0.0f, 5590.0f, -590.0f };
    cam->target = cam->targetBase = cam->targetSm = (Vec){ 0.0f, 5560.0f, -1520.0f };
    cam->follow = 40.0f;
    cam->mode = 1;
    Hu3DCameraPerspectiveSet(cam->cameraBit, 40.0f, 20.0f, 50000.0f, 1.2f);
    fn_1_1148(game, 0);
    Hu3DModelAttrSet(stage->mdl[5], 1);
    for (i = 0; i < 4; i++) {
        M764PLAYER *player = &game->player[i];

        player->pos0 = player->pos1 = (Vec){ 200.0f * player->pos - 300.0f, -400.0f, 60.0f };
    }
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DModelShadowMapSet(scene->mdl18);
    Hu3DModelShadowSet(scene->mdl8);
    shPos = (Vec){ 0.0f, 10000.0f, -100.0f };
    shTarget = (Vec){ 0.0f, 0.0f, 0.0f };
    shUp = (Vec){ 0.0f, 1.0f, 0.0f };
    Hu3DShadowPosSet(&shPos, &shUp, &shTarget);
    game->step = 0;
    game->cnt = 0;
    lbl_1_bss_718 = -1;
}

/* Intro camera fly-in. Returns 1 when it is done. */
s32 fn_1_C27C(M764GAME *game)
{
    M764SCENE *scene = &game->scene;
    M764STAGE *stage = &game->stage;
    M764CAM *cam = &game->cam;
    M764PLAYER *p;
    Vec pos;
    s32 i;
    f32 t;

    switch (game->step) {
    case 0:
        if (lbl_1_bss_718 < 0) {
            lbl_1_bss_718 = fn_1_5DC(0x6CE);
        }
        if (game->cnt == 40) {
            Hu3DMotionShiftSet(scene->mdl8, scene->mot[6], 0.0f, 4.0f, 0);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (game->cnt == 20) {
            fn_1_5DC(0x34F);
        } else if (game->cnt >= 30) {
            cam->mode = 1;
            cam->follow = 30.0f;
            cam->pos = (Vec){ 0.0f, 5680.0f, 2200.0f };
            cam->target = (Vec){ 0.0f, 5560.0f, -1520.0f };
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (game->cnt >= 30) {
            cam->mode = 1;
            cam->follow = 90.0f;
            cam->pos = (Vec){ 0.0f, 200.0f, 2000.0f };
            cam->target = (Vec){ 0.0f, 100.0f, 0.0f };
            if (game->se[2] < 0) {
                game->se[2] = fn_1_5DC(0x6D2);
            }
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        if (game->cnt == 15 && lbl_1_bss_718 >= 0) {
            fn_1_604(lbl_1_bss_718);
            lbl_1_bss_718 = -1;
        }
        if (game->cnt >= 80) {
            for (i = 0; i < 4; i++) {
                p = &game->player[i];
                Hu3DMotionSpeedSet(p->mdl, 1.0f);
            }
            fn_1_1148(game, 1);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
        t = game->cnt / 60.0f;
        for (i = 0; i < 4; i++) {
            p = &game->player[i];
            p->pos0.y = -400.0f * (1.0f - t);
        }
        if (game->cnt >= 60) {
            for (i = 0; i < 4; i++) {
                p = &game->player[i];
                Hu3DMotionSpeedSet(p->mdl, 0.0f);
            }
            game->step++;
            game->cnt = 0;
        }
        break;
    case 5:
        Hu3DModelAttrReset(stage->mdl[5], 1);
        cam->follow = 0.4f;
        cam->mode = 0;
        game->step = 0;
        game->cnt = 0;
        return 1;
    }
    PSVECAdd(&lbl_1_bss_728, &game->ofs, &pos);
    Hu3DModelPosSetV(scene->mdl18, &pos);
    PSVECAdd(&lbl_1_bss_71C, &game->ofs, &pos);
    Hu3DModelPosSetV(scene->mdl8, &pos);
    game->cnt++;
    return 0;
}

void fn_1_C710(M764GAME *game)
{
    M764SCENE *scene = &game->scene;
    M764STAGE *stage = &game->stage;
    M764CAM *cam = &game->cam;
    s32 i;

    lbl_1_data_368[0] = lbl_1_data_368[1] = lbl_1_data_368[2] = lbl_1_data_368[3] = NULL;
    lbl_1_bss_738 = 0;
    for (i = 0; i < 4; i++) {
        M764PLAYER *player = &game->player[i];
        if (player->active != 0) {
            lbl_1_data_368[lbl_1_bss_738] = player;
            lbl_1_bss_738++;
        }
    }
    game->step = 0;
    game->cnt = 0;
    lbl_1_bss_73C = -1;
}

s32 fn_1_C810(M764GAME *game)
{
    M764SCENE *scene = &game->scene;
    Vec pos;

    PSVECAdd(&lbl_1_bss_74C, &game->ofs, &pos);
    Hu3DModelPosSetV(scene->mdl18, &pos);
    PSVECAdd(&lbl_1_bss_740, &game->ofs, &pos);
    Hu3DModelPosSetV(scene->mdl8, &pos);
    if (lbl_1_bss_738 != 0) {
        return fn_1_C8AC(game);
    }
    return fn_1_CB14(game);
}

#pragma dont_inline on
void fn_1_4600(M764SCENE *scene)
{
    s32 i;

    Hu3DModelKill(scene->mdl6);
    for (i = 0; i < 7; i++) {
        Hu3DMotionKill(scene->mot[i]);
    }
    Hu3DModelKill(scene->mdl8);
    Hu3DModelKill(scene->mdl18);
    Hu3DModelKill(scene->mdl4);
    memset(scene, 0, sizeof(M764SCENE));
}

void fn_1_49F8(M764CAM *cam)
{
    memset(cam, 0, sizeof(M764CAM));
}

void fn_1_1E08(M764STAGE *stage)
{
    s32 i;

    Hu3DGLightKill(stage->light);
    for (i = 0; i < 11; i++) {
        fn_1_BDD8(&stage->mdl2[i]);
    }
    for (i = 0; i < 3; i++) {
        fn_1_8328(&stage->obj[i]);
    }
    for (i = 0; i < 6; i++) {
        Hu3DModelKill(stage->mdl[i]);
    }
    memset(stage, 0, sizeof(M764STAGE));
}

void fn_1_5F5C(M764PLAYER *player)
{
    M764GAME *game = player->game;

    fn_1_6F20(&player->input);
    if (player->obj != 0) {
        CharModelKill(player->charNo);
        omDelObjEx(game->objman, player->obj);
        player->obj = NULL;
    }
    memset(player, 0, sizeof(M764PLAYER));
}

#pragma dont_inline reset

void fn_1_DAC(M764GAME *game)
{
    s32 i;

    Hu3DGLightKill(game->light);
    for (i = 0; i < 4; i++) {
        fn_1_5F5C(&game->player[i]);
    }
    fn_1_4600(&game->scene);
    fn_1_1E08(&game->stage);
    fn_1_49F8(&game->cam);
    if (game->se[0] >= 0) {
        GMesKill(game->se[0]);
    }
    GMesClose();
    memset(game, 0, sizeof(M764GAME));
    fn_1_76C();
}


#pragma dont_inline on
void fn_1_6EB0(M764INPUT *input, s32 no, M764PLAYER *player);
void fn_1_7218(M764COM *com, M764INPUT *input);

void fn_1_7310(M764COM *com)
{
    memset(com, 0, sizeof(M764COM));
}

void fn_1_6F20(M764INPUT *input)
{
    fn_1_7310(&input->com);
    memset(input, 0, sizeof(M764INPUT));
}

void fn_1_6EB0(M764INPUT *input, s32 no, M764PLAYER *player)
{
    memset(input, 0, sizeof(M764INPUT));
    input->player = player;
    input->pad = GwPlayerConf[no].padNo;
    fn_1_7218(&input->com, input);
}

void fn_1_7218(M764COM *com, M764INPUT *input)
{
    M764INPUT *in = input;
    M764PLAYER *player = in->player;

    memset(com, 0, sizeof(M764COM));
    com->input = input;
    com->iscom = GwPlayerConf[player->pos].iscom;
    com->level = (GwPlayerConf[player->pos].dif == 3) ? 0 : (GwPlayerConf[player->pos].dif == 2) ? 1 : (GwPlayerConf[player->pos].dif == 1) ? 2 : 3;
}

/* Returns the index of the region that contains pos (last match, or first when first is set). */
inline s32 M764RegionAt(Vec *pos, s32 first)
{
    s32 found = -1;
    s32 i;

    for (i = 0; i < 13; i++) {
        if (pos->x >= lbl_1_data_138[i].x0 && pos->x < lbl_1_data_138[i].x1 && pos->y >= lbl_1_data_138[i].y0
            && pos->y < lbl_1_data_138[i].y1) {
            found = i;
            if (first != 0) {
                break;
            }
        }
    }
    return found;
}

/* Out-of-line copy of M764RegionAt. */
s32 fn_1_714C(Vec *pos, s32 first)
{
    s32 found = -1;
    s32 i;

    for (i = 0; i < 13; i++) {
        if (pos->x >= lbl_1_data_138[i].x0 && pos->x < lbl_1_data_138[i].x1 && pos->y >= lbl_1_data_138[i].y0
            && pos->y < lbl_1_data_138[i].y1) {
            found = i;
            if (first != 0) {
                break;
            }
        }
    }
    return found;
}

void fn_1_BDD8(M764STAGEMDL *p)
{
    Hu3DModelKill(p->mdl);
    memset(p, 0, sizeof(M764STAGEMDL));
}

void fn_1_8328(M764STAGEOBJ *obj)
{
    Hu3DModelKill(obj->mdl138);
    Hu3DModelHookReset(obj->mdl54);
    Hu3DModelKill(obj->mdl54);
    fn_1_B48C(&obj->sub);
    Hu3DModelKill(obj->mdl12);
    memset(obj, 0, sizeof(M764STAGEOBJ));
}

void fn_1_B48C(M764STAGESUB *sub)
{
    M764PLAYER *owner = sub->owner;
    M764GAME *game = owner->game;
    OMOBJMAN *objman = game->objman;

    memset(sub, 0, sizeof(M764STAGESUB));
}

/* Particle hooks: flush the particle data to memory. */
void fn_1_1A60(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;

    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_B2FC(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particle->data;

    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}
#pragma dont_inline reset

#pragma dont_inline on
/* Stage entry type 0: rises and hovers with a sine bob. */
s32 fn_1_8E70(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    f32 t;

    switch (obj->state) {
    case 0:
        obj->baseY = obj->pos.y;
        obj->period = frand() % 120 + 120;
        obj->near = 1;
        obj->rateA = 0.02f;
        obj->rateB = 0.005f;
        obj->state++;
        obj->cnt = 0;
    case 1:
        t = (f32)(obj->cnt % obj->period) / (f32)obj->period;
        obj->goal.y = obj->baseY + 100.0 * sin(M_PI * (360.0f * t) / 180.0);
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->goal.x;
            v.y = 200.0f + obj->goal.y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    }
    obj->cnt++;
    return 0;
}
#pragma dont_inline reset

/* Stage entry type 1: sinks into the ground over 180 frames, then reports done. */
s32 fn_1_9094(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    f32 t;

    switch (obj->state) {
    case 0:
        if (obj->pos.y > -2000.0f + stage->camY) {
            obj->goal.y = obj->pos.y = -2000.0f + stage->camY;
        }
        obj->near = 0;
        obj->rateA = 20.0f;
        obj->rateB = 0.01f;
        obj->on = 0;
        sub->on = 0;
        obj->state++;
        obj->cnt = 0;
    case 1:
        t = (f32)obj->cnt / 180.0f;
        obj->goal.y = (-2000.0f + stage->camY) - -2000.0f * t;
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->goal.x;
            v.y = 500.0f + obj->goal.y;
            p = &v;
            obj->mdlPos = *p;
        }
        if (obj->pos.y > stage->camY - 1100.0f) {
            obj->flag154 = 1;
        }
        if (obj->pos.y > stage->camY - 1000.0f) {
            obj->on = 1;
        }
        if (obj->cnt >= 180) {
            obj->on = 0;
            obj->state = 0;
            obj->cnt = 0;
            return 1;
        }
        break;
    }
    obj->cnt++;
    return 0;
}

/* Stage entry type 2: rises to a spot, waits for the other entries, then orbits the stage center in a
 * tilted circle (angle ofs.baseY, radius `radius`), re-rolling the tilt every lap. */
s32 fn_1_92E4(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    Vec dist;
    Mtx rot;
    f32 mag;
    f32 t;

    switch (obj->state) {
    case 0:
        obj->near = 0;
        obj->rateA = 10.0f;
        obj->rateB = 0.05f;
        obj->on = 0;
        sub->on = 0;
        {
            Vec v = { 0.0f, 0.0f, -900.0f };
            Vec *p;

            v.x = 800.0f * obj->idx - 800.0f;
            v.y = -250.0f + stage->camY;
            p = &v;
            obj->goal = *p;
        }
        PSVECSubtract(&obj->goal, &obj->pos, &dist);
        mag = PSVECMag(&dist);
        if (mag < 200.0f) {
            obj->near = 1;
            obj->rateA = 0.02f;
            obj->rateB = 0.02f;
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    case 1:
        if (stage->obj[0].state >= 1 && stage->obj[1].state >= 1 && stage->obj[2].state >= 1) {
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    case 2:
        obj->baseY = 180.0f * ((f32)(frand() % 0xFFFF) / 65535.0f) - 90.0f;
        obj->baseY = (obj->baseY > 90.0f) ? 90.0f : (obj->baseY < -90.0f) ? -90.0f : obj->baseY;
        obj->radius = 2000.0f + 500.0f * obj->idx;
        obj->cnt = obj->idx * 130;
        obj->state++;
        /* fall through */
    case 3:
        t = 1.0f - (f32)(obj->cnt % 390) / 390.0f;
        dist.x = 0.0f;
        dist.y = obj->radius * sin(M_PI * (360.0f * t) / 180.0);
        dist.z = obj->radius * cos(M_PI * (360.0f * t) / 180.0);
        PSMTXRotRad(rot, 'Z', 0.017453292f * obj->baseY);
        PSMTXMultVec(rot, &dist, &dist);
        obj->goal.x = 0.5f * dist.x;
        obj->goal.y = -250.0f + (0.5f * dist.y + stage->camY);
        obj->goal.z = dist.z - 1000.0f;
        obj->on = 0;
        if (t < 0.2f && t > 0.0f) {
            obj->flag154 = 1;
        }
        if (t < 0.15f && t > 0.0f) {
            obj->on = 1;
        }
        if (obj->cnt > 390) {
            obj->baseY += 60.0f * ((f32)(frand() % 0xFFFF) / 65535.0f) - 30.0f;
            obj->baseY = (obj->baseY > 180.0f) ? obj->baseY - 360.0f : (obj->baseY <= -180.0f) ? obj->baseY + 360.0f : obj->baseY;
            obj->baseY = (obj->baseY > 90.0f) ? 90.0f : (obj->baseY < -90.0f) ? -90.0f : obj->baseY;
            obj->state = 3;
            obj->cnt = 0;
        }
        break;
    }
    {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Vec *p;

        v.y = stage->camY;
        p = &v;
        obj->mdlPos = *p;
    }
    if (obj->target && obj->target->hit == 0) {
        obj->mdlPos = obj->target->pos0;
    }
    obj->cnt++;
    return 0;
}


/* Stage entry type 3: like type 2 but a smaller, faster orbit (270 frame lap) with a different
 * approach speed. */
s32 fn_1_9B38(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    Vec dist;
    Mtx rot;
    f32 mag;
    f32 t;

    switch (obj->state) {
    case 0:
        obj->near = 0;
        obj->rateA = 4.0f;
        obj->rateB = 0.05f;
        obj->on = 0;
        sub->on = 0;
        {
            Vec v = { 0.0f, 0.0f, -1800.0f };
            Vec *p;

            v.x = 800.0f * obj->idx - 800.0f;
            v.y = -250.0f + stage->camY;
            p = &v;
            obj->goal = *p;
        }
        PSVECSubtract(&obj->goal, &obj->pos, &dist);
        mag = PSVECMag(&dist);
        if (mag < 100.0f) {
            obj->near = 1;
            obj->rateA = 0.05f;
            obj->rateB = 0.015f;
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec w = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            w.x = 0.5f * obj->pos.x;
            w.y = obj->pos.y;
            p = &w;
            obj->mdlPos = *p;
        }
        break;
    case 1:
        if (stage->obj[0].state >= 1 && stage->obj[1].state >= 1 && stage->obj[2].state >= 1) {
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec w = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            w.x = 0.5f * obj->pos.x;
            w.y = obj->pos.y;
            p = &w;
            obj->mdlPos = *p;
        }
        break;
    case 2:
        obj->baseY = 180.0f * ((f32)(frand() % 0xFFFF) / 65535.0f) - 90.0f;
        obj->baseY = (obj->baseY > 90.0f) ? 90.0f : (obj->baseY < -90.0f) ? -90.0f : obj->baseY;
        obj->radius = 1500.0f + 500.0f * obj->idx;
        obj->cnt = obj->idx * 90;
        obj->state++;
        /* fall through */
    case 3:
        t = 1.0f - (f32)(obj->cnt % 270) / 270.0f;
        dist.x = 0.0f;
        dist.y = obj->radius * sin(M_PI * (360.0f * t) / 180.0);
        dist.z = obj->radius * cos(M_PI * (360.0f * t) / 180.0);
        PSMTXRotRad(rot, 'Z', 0.017453292f * obj->baseY);
        PSMTXMultVec(rot, &dist, &dist);
        obj->goal.x = 0.5f * dist.x;
        obj->goal.y = -250.0f + (0.5f * dist.y + stage->camY);
        obj->goal.z = dist.z - 1000.0f;
        obj->on = 0;
        if (t < 0.2f && t > 0.0f) {
            obj->flag154 = 1;
        }
        if (t < 0.15f && t > 0.0f) {
            obj->on = 1;
        }
        if (obj->cnt > 270) {
            obj->baseY += 60.0f * ((f32)(frand() % 0xFFFF) / 65535.0f) - 30.0f;
            obj->baseY = (obj->baseY > 180.0f) ? obj->baseY - 360.0f : (obj->baseY <= -180.0f) ? obj->baseY + 360.0f : obj->baseY;
            obj->baseY = (obj->baseY > 90.0f) ? 90.0f : (obj->baseY < -90.0f) ? -90.0f : obj->baseY;
            obj->state = 3;
            obj->cnt = 0;
        }
        break;
    }
    if (obj->state > 1) {
        Vec w = { 0.0f, 0.0f, 0.0f };
        Vec *p;

        w.y = stage->camY;
        p = &w;
        obj->mdlPos = *p;
        if (obj->target && obj->target->hit == 0) {
            obj->mdlPos = obj->target->pos0;
        }
    }
    obj->cnt++;
    return 0;
}


/* Stage entry type 4: flies in, waits for the other two entries, flies out. */
s32 fn_1_A398(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    Vec dist;
    f32 mag;
    f32 t;

    switch (obj->state) {
    case 0:
        obj->on = 0;
        sub->on = 0;
        if (obj->hold == 0) {
            obj->near = 0;
            obj->rateA = 20.0f;
            obj->rateB = 0.005f;
            obj->goal.x = 500.0f * obj->idx - 500.0f;
            obj->goal.y = 800.0f + stage->camY;
            obj->goal.z = -900.0f;
            PSVECSubtract(&obj->goal, &obj->pos, &dist);
            mag = PSVECMag(&dist);
            if (mag < 200.0f) {
                obj->near = 1;
                obj->rateA = 0.05f;
                obj->rateB = 0.03f;
                obj->state++;
                obj->cnt = 0;
            }
            {
                Vec v = { 0.0f, 0.0f, 0.0f };
                Vec *p;

                v.x = 0.5f * obj->pos.x;
                v.y = obj->pos.y;
                p = &v;
                obj->mdlPos = *p;
            }
        }
        break;
    case 1:
        if (stage->obj[0].state >= 1 && stage->obj[1].state >= 1 && stage->obj[2].state >= 1) {
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    case 2:
        t = (f32)obj->cnt / 240.0f;
        obj->goal.y = (800.0f + stage->camY) - 2000.0f * t;
        if (obj->cnt >= 20) {
            obj->flag154 = 1;
        }
        if (obj->cnt == 30) {
            obj->on = 1;
        }
        if (obj->cnt >= 240) {
            obj->on = 0;
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y - 500.0f;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    case 3:
        obj->on = 0;
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        return 1;
    }
    obj->cnt++;
    return 0;
}

/* Stage entry type 5: like type 4, but idx 1 moves above the camera and the others below. */
s32 fn_1_A7E4(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    Vec dist;
    f32 mag;
    f32 t;

    switch (obj->state) {
    case 0:
        obj->on = 0;
        sub->on = 0;
        if (obj->hold == 0) {
            obj->near = 0;
            obj->rateA = 20.0f;
            obj->rateB = 0.005f;
            obj->goal.x = 500.0f * obj->idx - 500.0f;
            {
                f32 y;

                if (obj->idx == 1) {
                    y = 800.0f + stage->camY;
                } else {
                    y = stage->camY - 800.0f;
                }
                obj->goal.y = y;
            }
            obj->goal.z = -900.0f;
            PSVECSubtract(&obj->goal, &obj->pos, &dist);
            mag = PSVECMag(&dist);
            if (mag < 200.0f) {
                obj->near = 1;
                obj->rateA = 0.05f;
                obj->rateB = 0.03f;
                obj->state++;
                obj->cnt = 0;
            }
            {
                Vec v = { 0.0f, 0.0f, 0.0f };
                Vec *p;

                v.x = 0.5f * obj->pos.x;
                v.y = obj->pos.y;
                p = &v;
                obj->mdlPos = *p;
            }
        }
        break;
    case 1:
        if (stage->obj[0].state >= 1 && stage->obj[1].state >= 1 && stage->obj[2].state >= 1) {
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    case 2:
        t = (f32)obj->cnt / 240.0f;
        {
            f32 y;

            if (obj->idx == 1) {
                y = (800.0f + stage->camY) - 2000.0f * t;
            } else {
                y = (stage->camY - 800.0f) + 2000.0f * t;
            }
            obj->goal.y = y;
        }
        if (obj->cnt >= 10) {
            obj->flag154 = 1;
        }
        if (obj->cnt == 20) {
            obj->on = 1;
        }
        if (obj->cnt >= 240) {
            obj->on = 0;
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            f32 y;

            v.x = 0.5f * obj->pos.x;
            if (obj->idx == 1) {
                y = obj->pos.y - 500.0f;
            } else {
                y = 500.0f + obj->pos.y;
            }
            v.y = y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    case 3:
        obj->on = 0;
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        return 1;
    }
    obj->cnt++;
    return 0;
}

/* Stage entry type 6: drops straight down by 1500 and holds. */
s32 fn_1_ACE0(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    Vec dist;
    f32 mag;
    f32 t;

    switch (obj->state) {
    case 0:
        obj->on = 0;
        sub->on = 0;
        if (obj->hold == 0) {
            obj->near = 0;
            obj->rateA = 20.0f;
            obj->rateB = 0.02f;
            obj->goal.x = 500.0f * obj->idx - 500.0f;
            obj->goal.y = stage->camY;
            obj->goal.z = -900.0f;
            PSVECSubtract(&obj->goal, &obj->pos, &dist);
            mag = PSVECMag(&dist);
            if (mag < 200.0f) {
                obj->near = 1;
                obj->rateA = 0.05f;
                obj->rateB = 0.03f;
                obj->state++;
                obj->cnt = 0;
            }
            {
                Vec v = { 0.0f, 0.0f, 0.0f };
                Vec *p;

                v.x = 0.5f * obj->pos.x;
                v.y = obj->pos.y;
                p = &v;
                obj->mdlPos = *p;
            }
        }
        break;
    case 1:
        if (stage->obj[0].state >= 1 && stage->obj[1].state >= 1 && stage->obj[2].state >= 1) {
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    case 2:
        t = (f32)obj->cnt / 120.0f;
        obj->goal.y = stage->camY - 1500.0f * t;
        obj->on = 0;
        if (obj->cnt >= 120) {
            obj->state++;
            obj->cnt = 0;
        }
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    case 3:
        obj->goal.y = stage->camY - 1500.0f;
        {
            Vec v = { 0.0f, 0.0f, 0.0f };
            Vec *p;

            v.x = 0.5f * obj->pos.x;
            v.y = obj->pos.y;
            p = &v;
            obj->mdlPos = *p;
        }
        break;
    }
    obj->cnt++;
    return 0;
}

#pragma dont_inline on
/* Closest point on segment a-b to point p. */
void fn_1_16B4(Vec *pArg, Vec *a, Vec *b, Vec *out)
{
    Vec *p = pArg;
    Vec ab;
    Vec ap;
    Vec pb;
    Vec proj;
    Vec abN;
    Vec apN;
    Vec pbN;
    f32 abLen;
    f32 apLen;
    f32 pbLen;
    f32 dot;
    f32 dotB;
    f32 dotA;

    PSVECSubtract(b, a, &ab);
    PSVECSubtract(p, a, &ap);
    PSVECSubtract(b, p, &pb);
    abLen = PSVECMag(&ab);
    apLen = PSVECMag(&ap);
    pbLen = PSVECMag(&pb);
    PSVECNormalize(&ab, &abN);
    PSVECNormalize(&ap, &apN);
    PSVECNormalize(&pb, &pbN);
    dotB = PSVECDotProduct(&pbN, &abN);
    dotA = PSVECDotProduct(&apN, &abN);
    if (dotB > 0.0f && dotA > 0.0f) {
        dot = PSVECDotProduct(&ap, &abN);
        PSVECScale(&abN, &proj, dot);
        PSVECAdd(&proj, a, &proj);
        *out = proj;
    } else if (apLen < pbLen) {
        *out = *a;
    } else {
        *out = *b;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Clips segment p0-p1 against the plane n . x + d >= 0. Bits 0/1 of flags mark which end moved. */
s32 fn_1_189C(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags)
{
    Vec tmp;
    f32 t;
    f32 dist0;
    f32 dist1;
    s32 in0;
    s32 in1;

    dist0 = -PSVECDotProduct(p0, n);
    dist1 = -PSVECDotProduct(p1, n);
    in0 = (d + dist0) >= 0.0f;
    in1 = (d + dist1) >= 0.0f;
    if (in0 && in1) {
        return 1;
    }
    if (!in0 && !in1) {
        return 0;
    }
    if (!in0) {
        PSVECSubtract(p0, p1, &tmp);
        t = (d + dist1) / (-dist0 + dist1);
        PSVECScale(&tmp, &tmp, t);
        PSVECAdd(p1, &tmp, p0);
        *flags |= 1;
    }
    if (!in1) {
        PSVECSubtract(p1, p0, &tmp);
        t = (d + dist0) / (-dist1 + dist0);
        PSVECScale(&tmp, &tmp, t);
        PSVECAdd(p0, &tmp, p1);
        *flags |= 2;
    }
    return 1;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Quaternion rotating direction a onto direction b. */
void fn_1_11D0(Quaternion *out, Vec *a, Vec *b)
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
#pragma dont_inline reset

#pragma dont_inline on
/* Claims the first free particle slot and puts it at pos. */
void fn_1_3054(M764STAGE *stage, Vec *pos)
{
    HU3D_MODELID mdl = stage->parMdl;
    HU3D_PARTICLE *particle = Hu3DData[mdl].hookData;
    HU3D_PARTICLE_DATA *data = particle->data;
    s32 i;

    for (i = 0; i < particle->maxCnt; i++) {
        if (stage->parOn[i] == 0) {
            stage->parOn[i] = 1;
            stage->parPos[i] = *pos;
            break;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Per frame update of a stage entry: moves the emitter to the model and runs a burst of sway. */
void fn_1_B0DC(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    Vec v = lbl_1_data_2A8;

    PSMTXMultVec(Hu3DData[obj->mdl12].mtx, &v, &v);
    PSVECAdd(&v, &obj->pos, &v);
    obj->sub.pos = v;
    obj->hold = 0;
    sub->unk14 = 1;
    if (game->mode == 4 && sub->on == 0 && obj->on != 0 && obj->prevOn == 0) {
        sub->on = stage->emitTime;
    }
    if (sub->on != 0) {
        if (sub->unk10 == 0 && sub->active == 0) {
            sub->active = 1;
            sub->pos = obj->pos;
            sub->frame = 0;
            sub->sway = 0.0f;
        }
        sub->sway = 4.0f * ((f32)(frand() % 0xFFFF) / 65535.0f) - 2.0f;
        if (--sub->on <= 0) {
            sub->active = 0;
        }
    } else {
        sub->active = 0;
        sub->on = 0;
    }
    fn_1_B4E4(sub);
    obj->prevOn = obj->on;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Positions the two backdrop models: the near one slides with the camera target height. */
void fn_1_4684(M764SCENE *scene)
{
    M764GAME *game = scene->game;
    M764CAM *cam = &game->cam;
    M764STAGE *stage = &game->stage;
    f32 t;
    f32 c;
    f32 c2;

    t = cam->targetBase.y / 4050.0f;
    if (t > 1.0f) {
        c = 1.0f;
    } else {
        if (t < 0.0f) {
            c2 = 0.0f;
        } else {
            c2 = t;
        }
        c = c2;
    }
    t = 1.0f - c;
    Hu3DModelPosSet(scene->mdl4, 0.0f, 2000.0f * t, -8500.0f);
    Hu3DModelPosSet(scene->mdl6, 0.0f, 4050.0f + game->ofs.y, 0.0f);
}
#pragma dont_inline reset

#pragma dont_inline on
/* Hit test of a point against the particles (returns 1) and the decorations (returns 2) in MAIN. */
s16 fn_1_3104(M764STAGE *stage, Vec *pos)
{
    M764GAME *game = stage->game;
    HU3D_MODELID mdl;
    HU3D_PARTICLE *particle;
    M764STAGEMDL *m;
    HU3D_PARTICLE_DATA *data;
    Vec d;
    f32 mag;
    s32 i;

    if (game->mode != 4) {
        return 0;
    }
    mdl = stage->parMdl;
    particle = Hu3DData[mdl].hookData;
    data = particle->data;
    for (i = 0; i < particle->maxCnt; i++) {
        if (stage->parOn[i] != 0) {
            PSVECSubtract(pos, &stage->parPos[i], &d);
            d.z = 0.0f;
            mag = PSVECMag(&d);
            if (mag < 60.0f) {
                return 1;
            }
        }
    }
    for (i = 0; i < 11; i++) {
        m = &stage->mdl2[i];
        PSVECSubtract(pos, &stage->mdl2[i].pos, &d);
        d.z = 0.0f;
        mag = PSVECMag(&d);
        if (mag < 120.0f) {
            return 2;
        }
    }
    return 0;
}
#pragma dont_inline reset

/* Reads the pad of a human player (stick dead zone 10) or runs the COM brain. */
#pragma dont_inline on
void fn_1_6F60(M764INPUT *input)
{
    if (input->com.iscom != 0) {
        fn_1_7340(&input->com);
        return;
    }
    input->btn = HuPadBtn[input->pad];
    input->btnDown = HuPadBtnDown[input->pad];
    input->btnRep = HuPadBtnRep[input->pad];
    input->stkX = HuPadStkX[input->pad];
    input->stkX = (((input->stkX >= 0) ? input->stkX : -input->stkX) < 10) ? 0 : input->stkX;
    input->stkY = HuPadStkY[input->pad];
    input->stkY = (((input->stkY >= 0) ? input->stkY : -input->stkY) < 10) ? 0 : input->stkY;
    input->subStkX = HuPadSubStkX[input->pad];
    input->subStkY = HuPadSubStkY[input->pad];
    input->trigL = HuPadTrigL[input->pad];
    input->trigR = HuPadTrigR[input->pad];
    input->dStk = HuPadDStk[input->pad];
    input->dStkDown = HuPadDStkDown[input->pad];
}
#pragma dont_inline reset

/* COM brain: picks a stick direction from the region table, the other player and the avoidance vector. */
void fn_1_7340(M764COM *com)
{
    M764INPUT *input = com->input;
    M764PLAYER *player = input->player;
    M764PLAYER *other;
    M764GAME *game = player->game;
    M764STAGE *stage = &game->stage;
    f32 camY;
    f32 x, y;
    Vec dir;
    Vec pos;
    Vec goal;
    Vec avoid;
    f32 w;
    s32 rg;
    s32 cellX, cellY;

    x = y = 0.0f;
    input->btnDown = 0;
    goal = (Vec){ 0.0f, 0.0f, 0.0f };
    dir = goal;
    camY = stage->camY;
    if (player->pos0.y < camY - 75.0f * player->order && com->cnt == 0) {
        com->cnt = (com->level == 0) ? 40 : ((com->level == 1) ? 30 : ((com->level == 3) ? 10 : 20));
        com->cnt += frand() % 20;
    }
    other = player->partner;
    if (other != 0) {
        if (M764RegionAt(&player->pos0, 1) > M764RegionAt(&other->pos0, 1)
            || (M764RegionAt(&player->pos0, 1) == M764RegionAt(&other->pos0, 1) && player->pos0.y >= other->pos0.y)) {
            other->input.com.cnt = 0;
            com->cnt = frand() % 20 + 40;
        }
    }
    pos = player->pos0;
    pos.y += 75.0f;
    if (com->cnt != 0) {
        rg = M764RegionAt(&player->pos0, 1);
        if (rg >= 0) {
            cellX = lbl_1_data_138[rg].cellX;
            cellY = lbl_1_data_138[rg].cellY;
            dir.x += cellX;
            dir.y += cellY;
            if (rg == 6) {
                dir.x += (player->pos & 1) ? -0.5f : 0.5f;
            }
        } else {
            dir.x += (player->pos0.x < 0.0f) ? 1.0f : -1.0f;
        }
        rg = M764RegionAt(&player->pos0, 0);
        if (rg >= 0) {
            cellX = lbl_1_data_138[rg].cellX;
            cellY = lbl_1_data_138[rg].cellY;
            dir.x += cellX;
            dir.y += cellY;
        } else {
            dir.x += (player->pos0.x < 0.0f) ? 1.0f : -1.0f;
        }
        if (dir.x || dir.y) {
            PSVECNormalize(&dir, &dir);
            PSVECAdd(&goal, &dir, &goal);
        }
        com->cnt--;
    }
    if (fn_1_327C(stage, &pos, &avoid) != 0) {
        w = (com->level == 0) ? 1.0f : ((com->level == 1) ? 0.75f : ((com->level == 3) ? 0.45f : 0.55f));
        goal.x = goal.x * (1.0f - w) + avoid.x * w;
        goal.y = goal.y * (1.0f - w) + avoid.y * w;
        goal.z = goal.z * (1.0f - w) + avoid.z * w;
    }
    x = goal.x;
    y = goal.y;
    com->sx += 0.2f * (x - com->sx);
    com->sy += 0.2f * (y - com->sy);
    com->sx = (com->sx > 1.0f) ? 1.0f : ((com->sx < -1.0f) ? -1.0f : com->sx);
    com->sy = (com->sy > 1.0f) ? 1.0f : ((com->sy < -1.0f) ? -1.0f : com->sy);
    input->stkX = 56.0f * com->sx;
    input->stkY = 56.0f * com->sy;
}

/* Per frame update of one player: voice pan, nearest player, input, state, push apart and clamp to the stage. */
s32 fn_1_5FD4(M764PLAYER *player)
{
    extern void Hu3D3Dto2D(); // MATCH HACK
    M764GAME *game = player->game;
    M764STAGE *stage = &game->stage;
    M764CAM *cam = &game->cam;
    Vec d;
    Vec out;
    Vec pos;
    Vec *pp;
    M764PLAYER *near;
    M764PLAYER *p;
    f32 dist, best, pan;
    f32 vp;
    f32 blend;
    f32 dz, px, py;
    u32 attr;
    s32 i;

    pos = player->pos0;
    pp = &pos;
    Hu3D3Dto2D(pp, cam->cameraBit, &out);
    pan = 2.0f * (out.x / 576.0f - 0.5f);
    pan = (pan > 1.0f) ? 1.0f : ((pan < -1.0f) ? -1.0f : pan);
    vp = 64.0f + 16.0f * pan;
    CharModelVoicePanSet(player->charNo, vp);
    near = NULL;
    best = 1000000000.0f;
    for (i = 0; i < 4; i++) {
        p = &game->player[i];
        if (p != player && p->hit == 0 && player->hit == 0) {
            PSVECSubtract(&p->pos0, &player->pos0, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            dist = (dist < 0.0f) ? 0.0f : dist;
            if (dist < best) {
                best = dist;
                near = p;
            }
        }
    }
    player->near = near;
    player->nearDist = (near) ? best : 0.0f;
    if (player->unk74 != 0) {
        fn_1_6F60(&player->input);
    } else {
        player->input.btn = player->input.btnDown = player->input.stkX = player->input.stkY = 0;
    }
    switch (player->type) {
    case 0:
        fn_1_6828(player);
        break;
    case 10:
        fn_1_6AA8(player);
        break;
    case 20:
        fn_1_6CAC(player);
        break;
    case 40:
        Hu3DMotionSpeedSet(player->mdl, 2.0f);
        player->pos0.y += 8.0f;
        break;
    case 50:
        break;
    }
    player->pos1 = player->pos0;
    if (player->unk54 != player->unk56) {
        if (Hu3DMotionShiftIDGet(player->mdl) < 0) {
            blend = 4.0f;
            player->unk54 = player->unk56;
            Hu3DModelAttrReset(player->mdl, 0x40000001);
            if (player->unk58 != 0) {
                attr = 0x40000001;
            } else {
                attr = 0;
            }
            Hu3DMotionShiftSet(player->mdl, player->obj->mtnId[player->unk54], 0.0f, blend, attr);
        }
    }
    player->partner = NULL;
    for (i = 0; i < 4; i++) {
        p = &game->player[i];
        if (p != player && p->hit == 0 && player->hit == 0) {
            px = player->pos0.x - p->pos0.x;
            py = player->pos0.y - p->pos0.y;
            dz = player->pos0.z - p->pos0.z;
            if (((px >= 0.0f) ? px : -px) < 80.0f && ((py >= 0.0f) ? py : -py) < 150.0f
                && ((dz >= 0.0f) ? dz : -dz) < 80.0f) {
                player->partner = p;
                p->partner = player;
                px = 0.5f * (80.0f - ((px >= 0.0f) ? px : -px));
                py = 0.5f * (150.0f - ((py >= 0.0f) ? py : -py));
                if (((px >= 0.0f) ? px : -px) < ((py >= 0.0f) ? py : -py)) {
                    if (player->pos0.x < p->pos0.x) {
                        player->pos0.x -= px;
                        p->pos0.x += px;
                    } else {
                        player->pos0.x += px;
                        p->pos0.x -= px;
                    }
                } else {
                    if (player->pos0.y < p->pos0.y) {
                        player->pos0.y -= py;
                        p->pos0.y += py;
                    } else {
                        player->pos0.y += py;
                        p->pos0.y -= py;
                    }
                }
            }
        }
    }
    if (player->hit == 0 && player->active == 0) {
        if (player->pos0.y < -520.0f + stage->camY) {
            player->pos0.y = -520.0f + stage->camY;
        } else if (player->pos0.y > 480.0f + stage->camY) {
            player->pos0.y = 480.0f + stage->camY;
        }
        player->pos0.x = (player->pos0.x > 470.0f) ? 470.0f : ((player->pos0.x < -470.0f) ? -470.0f : player->pos0.x);
    }
    omSetTra(player->obj, player->pos0.x + game->ofs.x, player->pos0.y + game->ofs.y, player->pos0.z + game->ofs.z);
    omSetRot(player->obj, 0.0f, player->rotY, 0.0f);
    player->unk8++;
    return 0;
}

/* Player type 0: walks by the stick, animates by distance, and gets hit by particles/decorations. */
void fn_1_6828(M764PLAYER *player)
{
    M764GAME *game = player->game;
    M764STAGE *stage = &game->stage;
    M764INPUT *input = &player->input;
    s32 type;
    Vec move;
    Vec test;
    f32 len;
    f32 t;
    f32 phase;
    f32 phaseMod;
    f32 phaseCopy;

    move.x = 8.0f * (input->stkX / 56.0f);
    move.y = 8.0f * (input->stkY / 56.0f);
    move.z = 0.0f;
    PSVECAdd(&player->pos0, &move, &player->pos0);
    Hu3DMotionSpeedSet(player->mdl, 0.0f);
    PSVECSubtract(&player->pos0, &player->pos1, &move);
    move.z = 0.0f;
    len = PSVECMag(&move);
    if (len) {
        player->walkPhase += len;
        phase = player->walkPhase;
        phaseMod = fmod(phase, 200.0);
        phaseCopy = phaseMod;
        t = phaseCopy / 200.0f;
        Hu3DMotionTimeSet(player->mdl, t * Hu3DMotionMaxTimeGet(player->mdl));
    }
    test = player->pos0;
    test.y += 75.0f;
    if (player->hit == 0) {
        s16 hitType;
        if ((hitType = fn_1_3104(stage, &test)) != 0) {
            if (hitType == 1) {
                type = 10;
            } else {
                type = 20;
            }
            player->type = type;
            player->unk8 = 0;
            player->state = 0;
            player->cnt = 0;
        }
    }
}

/* Player type 10: hit by a particle, bounces up and away, then is out. */
s32 fn_1_6AA8(M764PLAYER *player)
{
    extern s32 CharFXPlay(); // MATCH HACK

    switch (player->state) {
    case 0:
        omVibrate(player->pos, 30, 20, 0);
        CharFXPlay(player->charNo, 0x1FE);
        player->unk56 = 7;
        player->unk58 = 1;
        player->velY = sqrtf(1200.0f);
        player->hit = 1;
        player->state++;
        player->cnt = 0;
    case 1:
        player->velY -= 1.5f;
        player->pos0.y += player->velY;
        player->pos0.z += 5.0f;
        if (player->cnt >= 120) {
            Hu3DModelShadowReset(player->mdl);
            player->unk56 = 0;
            player->unk58 = 1;
            return 1;
        }
        break;
    }
    player->cnt++;
    return 0;
}

/* Player type 20: hit by a decoration, same bounce with another animation. */
s32 fn_1_6CAC(M764PLAYER *player)
{
    extern s32 CharFXPlay(); // MATCH HACK

    switch (player->state) {
    case 0:
        omVibrate(player->pos, 30, 20, 0);
        CharFXPlay(player->charNo, 0x1FE);
        player->unk56 = 4;
        player->unk58 = 1;
        player->velY = sqrtf(1200.0f);
        player->hit = 1;
        player->state++;
        player->cnt = 0;
    case 1:
        player->velY -= 1.5f;
        player->pos0.y += player->velY;
        player->pos0.z += 5.0f;
        if (player->cnt >= 120) {
            Hu3DModelShadowReset(player->mdl);
            player->unk56 = 0;
            player->unk58 = 1;
            return 1;
        }
        break;
    }
    player->cnt++;
    return 0;
}


/* Per frame update of the whole game. Returns 1 once all four players are out (hit or flagged). */
s32 fn_1_E50(M764GAME *game, s32 arg)
{
    M764STAGE *stage = &game->stage;
    s32 done = 0;
    s32 i;
    f32 t;

    fn_1_4A28(&game->cam);
    fn_1_1EBC(&game->stage);
    fn_1_4684(&game->scene);
    for (i = 0; i < 4; i++) {
        fn_1_5FD4(&game->player[i]);
    }
    if (game->mode == 4) {
        Vec pos = lbl_1_data_54;

        pos.y = game->stage.camY + lbl_1_data_54.y;
        Hu3DGLightPosSetV(game->light, &pos, &lbl_1_data_60);
    }
    if ((game->player[0].hit != 0 || game->player[0].active != 0)
        && (game->player[1].hit != 0 || game->player[1].active != 0)
        && (game->player[2].hit != 0 || game->player[2].active != 0)
        && (game->player[3].hit != 0 || game->player[3].active != 0)) {
        if (game->se[2] >= 0) {
            fn_1_604(game->se[2]);
            game->se[2] = -1;
        }
        done = 1;
    }
    if (game->mode == 4) {
        if (lbl_1_bss_10[0] > 0) {
            lbl_1_bss_10[0]--;
        } else {
            switch (frand() % 3) {
            case 0:
                fn_1_5DC(0x6D3);
                break;
            case 1:
                fn_1_5DC(0x6D4);
                break;
            case 2:
                fn_1_5DC(0x6D5);
                break;
            }
            lbl_1_bss_10[0] = frand() % 120 + 180;
        }
    }
    t = (f32)(game->frame % 240) / 240.0f;
    if (game->mode < 8) {
        game->ofs.y = 10.0 * sin(M_PI * (360.0f * t) / 180.0);
    }
    game->frame++;
    return done;
}

/* Resets every stage entry to behaviour type `t`. */
#define M764_SET_ENTRIES(stage, t)                    \
    for (i = 0; i < 3; i++) {                         \
        (stage)->obj[i].type = (t);                   \
        (stage)->obj[i].tick = 0;                     \
        (stage)->obj[i].state = 0;                    \
        (stage)->obj[i].cnt = 0;                      \
        (stage)->obj[i].speed = 0.0f;                 \
    }

/* Per frame update of the stage: scrolls it up, runs the attack script of the three entries, moves
 * the particles and drives the light. Returns 1 once the scroll is over (phase 4). */
s32 fn_1_1EBC(M764STAGE *stage)
{
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    s32 ended = 0;
    s32 len = 3600;
    s32 i, j;
    s16 count;
    f32 t, w, y;
    f32 top = 4050.0f;
    f32 rate = top / len;
    HU3D_MODELID mdl;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;

    switch (stage->phase) {
    case 0:
        stage->camY = 0.0f;
        stage->phase = 1;
        stage->phaseTime = 0;
        stage->step = 0;
        stage->cnt = 0;
    case 1:
        if (game->mode == 4) {
            stage->phase = 2;
            stage->phaseTime = 0;
        }
        break;
    case 2:
        stage->camY += rate;
        if (stage->camY >= 4050.0f) {
            stage->camY = 4050.0f;
            stage->phase = 3;
            stage->phaseTime = 0;
        }
        break;
    case 3:
        for (i = 0; i < 4; i++) {
            M764PLAYER *player = &game->player[i];
            if (player->hit == 0) {
                player->active = 1;
                player->type = 40;
                player->unk8 = 0;
            }
        }
        stage->phase = 4;
        stage->phaseTime = 0;
        break;
    case 4:
        ended = 1;
        break;
    }
    switch (stage->step) {
    case 0:
        if (game->mode == 4) {
            M764_SET_ENTRIES(stage, 1);
            stage->emitTime = 90;
            stage->step++;
            stage->cnt = 0;
        }
        break;
    case 1:
        if (stage->cnt >= 30) {
            t = (stage->cnt - 30) / 90.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            t = (t < 0.1f) ? t / 0.1f : 1.0f - (t - 0.1f) / 0.9f;
            cam->shakePos.y += 0.02f * (500.0f * t - cam->shakePos.y);
            cam->shakeTarget.y += 0.02f * (-250.0f * t - cam->shakeTarget.y);
        }
        if (stage->busy != 0) {
            M764_SET_ENTRIES(stage, 0);
            stage->step++;
            stage->cnt = 0;
        }
        break;
    case 2:
        cam->shakePos.y += 0.02f * -cam->shakePos.y;
        cam->shakeTarget.y += 0.02f * -cam->shakeTarget.y;
        if (stage->cnt >= 120) {
            M764_SET_ENTRIES(stage, 2);
            stage->emitTime = 60;
            stage->step++;
            stage->cnt = 0;
        }
        break;
    case 3:
        if (stage->cnt >= 700) {
            M764_SET_ENTRIES(stage, 4);
            stage->emitTime = 150;
            stage->step++;
            stage->cnt = 0;
        }
        break;
    case 4:
        if (stage->cnt >= 360) {
            M764_SET_ENTRIES(stage, 2);
            stage->emitTime = 90;
            stage->step++;
            stage->cnt = 0;
        }
        break;
    case 5:
        if (stage->cnt >= 650) {
            M764_SET_ENTRIES(stage, 5);
            stage->emitTime = 150;
            stage->step++;
            stage->cnt = 0;
        }
        break;
    case 6:
        if (stage->cnt >= 340) {
            M764_SET_ENTRIES(stage, 3);
            stage->emitTime = 100;
            stage->step++;
            stage->cnt = 0;
        }
        break;
    case 7:
        if (stage->cnt >= 1050) {
            M764_SET_ENTRIES(stage, 6);
            stage->step++;
            stage->cnt = 0;
        }
        break;
    case 8:
        break;
    }
    stage->busy = 0;
    for (i = 0; i < 3; i++) {
        stage->busy |= fn_1_8388(&stage->obj[i]);
    }
    for (i = 0; i < 11; i++) {
        fn_1_BE18(&stage->mdl2[i]);
    }
    count = 0;
    {
        Vec lpos;
        Vec sum;
        GXColor col;

        sum = (Vec){ 0.0f, 0.0f, 0.0f };
        mdl = stage->parMdl;
        particle = Hu3DData[mdl].hookData;
        data = particle->data;
        for (i = 0; i < particle->maxCnt; data++, i++) {
            if (stage->parOn[i] != 0) {
                t = stage->parOn[i] / 40.0f;
                data->cameraBit = cam->cameraBit;
                data->scale = 150.0f + 10.0f * ((frand() % 65535) / 65535.0f);
                data->pos.x = stage->parPos[i].x + game->ofs.x;
                data->pos.y = stage->parPos[i].y + game->ofs.y;
                data->pos.z = stage->parPos[i].z + game->ofs.z;
                PSVECAdd(&sum, &data->pos, &sum);
                w = (t > 0.8f) ? 1.0f : t / 0.8f;
                data->color.r = 96.0f + 32.0f * (1.0f - w);
                data->color.g = 16.0f + 48.0f * (1.0f - w);
                data->color.b = 16.0f + 48.0f * (1.0f - w);
                w = 2.0 * sin(M_PI * (180.0f * w) / 180.0);
                w = (w > 1.0f) ? 1.0f : ((w < 0.0f) ? 0.0f : w);
                data->color.a = 255.0f * w;
                if ((i & 1) && stage->parOn[i] == 5) {
                    for (j = 0; j < 128; j++) {
                        if (lbl_1_bss_618[j] == 0) {
                            lbl_1_bss_18[j] = stage->parPos[i];
                            lbl_1_bss_18[j].z = -5.0f;
                            lbl_1_bss_618[j] = 60;
                            break;
                        }
                    }
                }
                if (game->mode != 4) {
                    stage->parOn[i] += 4;
                }
                if (stage->parOn[i]++ > 40) {
                    stage->parOn[i] = 0;
                    data->scale = 0.0f;
                }
                count++;
            } else {
                data->scale = 0.0f;
            }
        }
        t = count / 64.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        stage->glow += 0.1f * (t - stage->glow);
        if (count != 0) {
            PSVECScale(&sum, &lpos, 1.0f / count);
            PSVECAdd(&lpos, &lbl_1_data_70, &lpos);
            Hu3DGLightPosSetV(stage->light, &lpos, &lbl_1_data_7C);
        }
        col.r = lbl_1_data_88.r * stage->glow;
        col.g = lbl_1_data_88.g * stage->glow;
        col.b = lbl_1_data_88.b * stage->glow;
        col.a = lbl_1_data_88.a * stage->glow;
        Hu3DGLightColorSet(stage->light, col.r, col.g, col.b, col.a);
        t = (stage->glow < 0.5f) ? 1.0f : 1.0f - 0.9f * ((stage->glow - 0.5f) / 0.5f);
        Hu3DAmbColorSet(0.5f * t, 0.5f * t, 0.5f * t);
        y = -1350.0f;
        for (i = 0; i < 6; i++) {
            lpos = (Vec){ game->ofs.x, game->ofs.y + y, game->ofs.z };
            Hu3DModelPosSetV(stage->mdl[i], &lpos);
            y += 1350.0f;
        }
    }
    stage->cnt++;
    stage->phaseTime++;
    return ended;
}

#pragma dont_inline on
void fn_1_4928(M764CAM *cam, s32 bit)
{
    Hu3DCameraCreate(bit);
    Hu3DCameraPerspectiveSet(bit, 30.0f, 20.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(bit, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(bit, 0, 0, 640, 480);
}
#pragma dont_inline reset

void fn_1_47D4(M764CAM *cam, M764GAME *game)
{
    memset(cam, 0, sizeof(M764CAM));
    cam->game = game;
    cam->cameraBit = 1;
    fn_1_4928(cam, cam->cameraBit);
    cam->up = (Vec){ 0.0f, 1.0f, 0.0f };
    cam->posBase = lbl_1_data_D0;
    cam->pos = cam->posBase;
    cam->targetBase = lbl_1_data_DC;
    cam->target = cam->targetBase;
    cam->follow = 0.4f;
    cam->mode = 0;
    cam->unk7C = 0.0f;
    cam->unk80 = 0.0f;
    cam->unk84 = 0;
    cam->unk88 = 0;
}

void fn_1_1540(Vec *out, Vec *v, Vec *dir)
{
    Vec dirN;
    Vec proj;
    f32 dot;

    PSVECNormalize(dir, &dirN);
    dot = PSVECDotProduct(&dirN, v);
    PSVECScale(&dirN, &proj, dot);
    *out = proj;
}

void fn_1_15BC(Vec *pos, Vec *limit)
{
    Vec delta;
    Vec proj;
    Vec dirN;
    f32 dot;
    f32 projLen;
    f32 limitLen;

    PSVECNormalize(limit, &dirN);
    dot = PSVECDotProduct(&dirN, pos);
    PSVECScale(&dirN, &proj, dot);
    delta = proj;
    projLen = PSVECMag(&delta);
    limitLen = PSVECMag(limit);
    if (projLen > limitLen) {
        PSVECScale(&delta, &delta, limitLen / projLen);
    }
    PSVECSubtract(limit, &delta, &delta);
    PSVECAdd(pos, &delta, pos);
}

/* Sets up the emitter of a stage entry: a particle model whose 24 particles start at the origin. */
#pragma dont_inline on
void fn_1_B33C(M764STAGESUB *sub, M764STAGEOBJ *obj)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    HU3D_MODELID mdl;
    s32 i;
    M764STAGE *stage;
    M764CAM *cam;
    M764STAGEOBJ *owner;
    M764GAME *game;

    owner = obj;
    stage = owner->stage;
    game = stage->game;
    cam = &game->cam;

    memset(sub, 0, sizeof(M764STAGESUB));
    sub->owner = obj;
    sub->active = 0;
    sub->unk10 = 0;
    sub->unk14 = 0;
    sub->unk18 = 0;
    sub->mdl = mdl = Hu3DParticleCreate(stage->anim, 24);
    Hu3DModelLayerSet(mdl, 2);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DParticleHookSet(mdl, fn_1_B2FC);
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
#pragma dont_inline reset

/* Sets up decoration entry idx: the first one creates the model, the rest link to it. */
#pragma dont_inline on
void fn_1_BC64(M764STAGEMDL *p, s32 idx, M764STAGE *stage)
{
    HU3D_MODELID mdl;

    memset(p, 0, sizeof(M764STAGEMDL));
    p->stage = stage;
    p->idx = idx;
    if (idx == 0) {
        p->mdl = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8E0008, 0x10000000, 2));
    } else {
        p->mdl = mdl = Hu3DModelLink(stage->mdl2[0].mdl);
    }
    p->pos = lbl_1_data_2E0[idx];
    Hu3DModelPosSetV(mdl, &p->pos);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelScaleSet(mdl, 1.5f, 1.5f, 1.5f);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.75f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
}
#pragma dont_inline reset

/* Sets up stage entry idx (0..2): a rising model with its emitter, a decoration model and a hidden marker. */
#pragma dont_inline on
void fn_1_7F2C(M764STAGEOBJ *obj, s16 idx, M764STAGE *stage)
{
    HU3D_MODELID mdl;
    Vec *p;
    s32 data;
    s32 alt;

    memset(obj, 0, sizeof(M764STAGEOBJ));
    obj->stage = stage;
    obj->idx = idx;
    obj->rateA = 0.1f;
    obj->rateB = 1.0f;
    obj->near = 1;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8E0003, 0x10000000, 2));
    obj->mdl12 = mdl;
    {
        Vec tmp = { 0.0f, -2000.0f, -900.0f };

        tmp.x = 800.0f * idx - 800.0f;
        p = &tmp;
        obj->pos = *p;
    }
    obj->goal = obj->pos;
    Hu3DModelPosSetV(mdl, &obj->pos);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 4.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    obj->on = 0;
    fn_1_B33C(&obj->sub, obj);
    if (idx == 0) {
        data = 0x8E0005;
    } else {
        if (idx == 1) {
            alt = 0x8E0006;
        } else {
            alt = 0x8E0007;
        }
        data = alt;
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(data, 0x10000000, 2));
    obj->mdl54 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelHookSet(obj->mdl12, lbl_1_data_2B4, mdl);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8E0009, 0x10000000, 2));
    obj->mdl138 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 0.3f, 0.3f, 0.3f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x400000);
    obj->pos13C = (Vec){ 0.0f, 0.0f, 0.0f };
}
#pragma dont_inline reset

/* Builds the stage: six stacked backdrop models, 3 entries, the particle model and decoration, a point light. */
void fn_1_1AA0(M764STAGE *stage, M764GAME *game)
{
    HU3D_PARTICLE *particle;
    HU3D_MODELID mdl;
    M764CAM *cam = &game->cam;
    HU3D_PARTICLE_DATA *data;
    HU3D_MODELID pmdl;
    f32 y;
    s32 i;

    memset(stage, 0, sizeof(M764STAGE));
    stage->game = game;
    y = -1350.0f;
    for (i = 0; i < 6; i++) {
        if (i == 0) {
            stage->mdl[i] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8E0001, 0x10000000, 2));
        } else {
            stage->mdl[i] = mdl = Hu3DModelLink(stage->mdl[0]);
        }
        Hu3DModelPosSet(mdl, 0.0f, y, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrReset(mdl, 0x40000002);
        y += 1350.0f;
    }
    stage->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x8E0012, 0x10000000, 2));
    for (i = 0; i < 3; i++) {
        fn_1_7F2C(&stage->obj[i], i, stage);
    }
    CharEffectLayerSet(2);
    stage->parMdl = pmdl = Hu3DParticleCreate(stage->anim, 128);
    Hu3DModelLayerSet(pmdl, 2);
    Hu3DModelCameraSet(pmdl, (u16)cam->cameraBit);
    Hu3DParticleHookSet(pmdl, fn_1_1A60);
    Hu3DParticleBlendModeSet(pmdl, 1);
    Hu3DParticleAnimModeSet(pmdl, 0);
    particle = Hu3DData[pmdl].hookData;
    particle->emitCnt = 0;
    particle->work = NULL;
    particle->count = 1;
    data = particle->data;
    for (i = 0; i < particle->maxCnt; i++) {
        stage->parOn[i] = 0;
        data->cameraBit = cam->cameraBit;
        data->scale = 0.0f;
        data++;
    }
    for (i = 0; i < 11; i++) {
        fn_1_BC64(&stage->mdl2[i], i, stage);
    }
    stage->light = Hu3DGLightCreateV(&lbl_1_data_70, &lbl_1_data_7C, &lbl_1_data_88);
    Hu3DGLightStaticSet(stage->light, 1);
    Hu3DGLightPointSet(stage->light, 2000.0f, 0.5f, GX_DA_STEEP);
    Hu3DGLightColorSet(stage->light, 0, 0, 0, 0);
    Hu3DModelLayerSet(Hu3DHookFuncCreate(fn_1_38A8), 0);
    memset(lbl_1_bss_618, 0, sizeof(lbl_1_bss_618));
}

/* Hook model draw: one quad per live floor mark (bss_618 is a frame countdown, bss_18 the
 * position). Each color channel fades by its own piecewise ramp over the remaining life. */
void fn_1_38A8(HU3D_MODEL *model, Mtx *mtx)
{
    M764GAME *game = lbl_1_bss_0;
    Vec pos;
    f32 t;
    f32 hw;
    f32 hh;
    f32 fa;
    f32 fb;
    f32 fc;
    u8 r;
    u8 g;
    u8 b;
    u8 a;
    s32 cnt;
    s32 i;

    GXLoadPosMtxImm(*mtx, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGB, GX_RGBA8, 0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetNumTevStages(1);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_REG, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetTevOp(GX_TEVSTAGE0, GX_MODULATE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_DSTALPHA, GX_LO_NOOP);
    GXSetAlphaCompare(GX_GEQUAL, 1, GX_AOP_AND, GX_GEQUAL, 1);
    GXSetZCompLoc(GX_FALSE);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetZMode(GX_TRUE, GX_GREATER, GX_FALSE);
    HuSprTexLoad(game->stage.anim, 0, 0, GX_CLAMP, GX_CLAMP, GX_LINEAR);
    hw = 150.0f;
    hh = 150.0f;
    cnt = 0;
    for (i = 0; i < 128; i++) {
        if (lbl_1_bss_618[i] != 0) {
            cnt++;
        }
    }
    GXBegin(GX_QUADS, GX_VTXFMT0, cnt * 4);
    for (i = 0; i < 128; i++) {
        r = g = b = a = 0;
        if (lbl_1_bss_618[i] == 0) {
            continue;
        }
        pos = lbl_1_bss_18[i];
        PSVECAdd(&pos, &game->ofs, &pos);
        t = lbl_1_bss_618[i] / 60.0f;
        fa = (t > 0.8f) ? 1.0f - (t - 0.8f) / 0.2f : ((t < 0.1f) ? t / 0.1f : 1.0f);
        fb = (t > 0.8f) ? 1.0f - (t - 0.8f) / 0.2f
                        : ((t < 0.1f) ? 0.0f : ((t < 0.3f) ? (t - 0.3f) / 0.2f : 1.0f));
        fc = (t > 0.8f) ? 1.0f - (t - 0.8f) / 0.2f
                        : ((t < 0.3f) ? 0.0f : ((t < 0.5f) ? (t - 0.3f) / 0.2f : 1.0f));
        a = 96.0f * fa;
        r = 255.0f * fb;
        g = 96.0f * fc;
        b = 96.0f * fc;
        GXPosition3f32(576.0f * ((pos.x - 0.5f * hw) / 640.0f), pos.y + 0.5f * hh, pos.z);
        GXColor4u8(r, g, b, a);
        GXTexCoord2f32(0.0f, 0.0f);
        GXPosition3f32(576.0f * ((pos.x + 0.5f * hw) / 640.0f), pos.y + 0.5f * hh, pos.z);
        GXColor4u8(r, g, b, a);
        GXTexCoord2f32(1.0f, 0.0f);
        GXPosition3f32(576.0f * ((pos.x + 0.5f * hw) / 640.0f), pos.y - 0.5f * hh, pos.z);
        GXColor4u8(r, g, b, a);
        GXTexCoord2f32(1.0f, 0.1f);
        GXPosition3f32(576.0f * ((pos.x - 0.5f * hw) / 640.0f), pos.y - 0.5f * hh, pos.z);
        GXColor4u8(r, g, b, a);
        GXTexCoord2f32(0.0f, 0.1f);
        lbl_1_bss_618[i]--;
    }
}

/* Builds the scene models: backdrop pair, the animated model with 7 motions, and the top model. */
void fn_1_4238(M764SCENE *scene, M764GAME *game)
{
    M764GAME *gameP = game;
    HU3D_MODELID mdl;
    s32 i;

    memset(scene, 0, sizeof(M764SCENE));
    scene->game = game;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8E0000, 0x10000000, 2));
    scene->mdl4 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, -8500.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)gameP->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.2f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8E0002, 0x10000000, 2));
    scene->mdl18 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)gameP->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8E0004, 0x10000000, 2));
    scene->mdl8 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelCameraSet(mdl, (u16)gameP->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 2);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 1);
    for (i = 0; i < 7; i++) {
        scene->mot[i] = Hu3DJointMotion(mdl, HuDataSelHeapReadNum(lbl_1_data_B0[i], 0x10000000, 2));
    }
    Hu3DMotionSet(mdl, scene->mot[0]);
    Hu3DModelAttrSet(mdl, 0x40000001);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8E000A, 0x10000000, 2));
    scene->mdl6 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 4050.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)gameP->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
}

/* Sets up player no: its object, model, 8 motions, and the start position by slot. */
void fn_1_5C8C(M764PLAYER *player, s32 no, M764GAME *game)
{
    M764GAME *gameP = game;
    M764CAM *cam = &game->cam;
    OMOBJ *obj = NULL;
    s32 i;
    s16 mdl;

    memset(player, 0, sizeof(M764PLAYER));
    player->game = game;
    player->pos = no;
    player->charNo = GwPlayerConf[player->pos].charNo;
    obj = omAddObjEx(gameP->objman, 0x64, 1, 8, -1, NULL);
    player->obj = obj;
    player->hit = 0;
    player->unk74 = 0;
    player->mdl = mdl = CharModelCreate(player->charNo, 2);
    obj->mdlId[0] = mdl;
    CharModelStepSet(player->charNo, 0);
    CharEffectLayerSet(2);
    Hu3DModelAttrSet(player->mdl, 1);
    Hu3DModelAttrSet(player->mdl, 0x40000001);
    Hu3DModelLayerSet(player->mdl, 1);
    Hu3DModelCameraSet(player->mdl, (u16)cam->cameraBit);
    for (i = 0; i < 8; i++) {
        obj->mtnId[i] = CharMotionCreate(player->charNo, lbl_1_data_118[i]);
        CharMotionSet(player->charNo, obj->mtnId[i]);
    }
    Hu3DMotionSet(player->mdl, obj->mtnId[0]);
    Hu3DMotionShiftSet(player->mdl, player->obj->mtnId[3], 0.0f, 4.0f, 0x40000001);
    player->unk56 = player->unk54 = 3;
    player->unk58 = 1;
    player->pos1 = (Vec){ 200.0f * no - 300.0f, 0.0f, 60.0f };
    player->pos0 = player->pos1;
    player->rotY = 180.0f;
    omSetTra(obj, player->pos0.x, player->pos0.y, player->pos0.z);
    omSetRot(obj, 0.0f, player->rotY, 0.0f);
    Hu3DModelAttrReset(player->mdl, 1);
    fn_1_6EB0(&player->input, no, player);
}

/* Winner phase when some players were flagged: wipe, scene setup, then the flagged players cheer. */
s32 fn_1_C8AC(M764GAME *game)
{
    M764SCENE *scene = &game->scene;
    M764STAGE *stage = &game->stage;
    M764CAM *cam = &game->cam;
    s32 i;

    switch (game->step) {
    case 0:
        if (game->cnt >= 60) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        WipeColorSet(0, 0, 0);
        WipeCreate(2, 0, 60);
        game->step++;
        game->cnt = 0;
        break;
    case 2:
        if (WipeCheckEnd() == 0) {
            fn_1_CD5C(game);
            WipeCreate(1, 0, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        if (WipeCheckEnd() == 0) {
            if (lbl_1_bss_73C < 0) {
                lbl_1_bss_73C = fn_1_5DC(0x6CE);
            }
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
        for (i = 0; i < lbl_1_bss_738; i++) {
            lbl_1_data_368[i]->unk56 = 5;
            lbl_1_data_368[i]->unk58 = 0;
        }
        Hu3DMotionShiftSet(scene->mdl8, scene->mot[4], 0.0f, 4.0f, 0);
        fn_1_7B4(0x68);
        game->step++;
        game->cnt = 0;
        break;
    case 5:
        if (game->cnt >= 240) {
            if (lbl_1_bss_73C >= 0) {
                fn_1_604(lbl_1_bss_73C);
                lbl_1_bss_73C = -1;
            }
            return 1;
        }
        break;
    }
    game->cnt++;
    return 0;
}

/* Winner phase when nobody was flagged: wipe, scene setup, jingle, wipe out and jump to CLOSE. */
s32 fn_1_CB14(M764GAME *game)
{
    M764SCENE *scene = &game->scene;
    M764STAGE *stage = &game->stage;
    M764CAM *cam = &game->cam;

    switch (game->step) {
    case 0:
        if (game->cnt >= 60) {
            WipeColorSet(0, 0, 0);
            WipeCreate(2, 0, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (WipeCheckEnd() == 0) {
            fn_1_CD5C(game);
            WipeCreate(1, 0, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (WipeCheckEnd() == 0) {
            if (lbl_1_bss_73C < 0) {
                lbl_1_bss_73C = fn_1_5DC(0x6CE);
            }
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        Hu3DMotionShiftSet(scene->mdl8, scene->mot[3], 0.0f, 4.0f, 0);
        fn_1_7B4(0x69);
        game->step++;
        game->cnt = 0;
        break;
    case 4:
        if (game->cnt == 3) {
            fn_1_5DC(0x34D);
        } else if (game->cnt >= 175) {
            WipeCreate(2, 0x89, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 5:
        if (WipeCheckEnd() == 0) {
            MgSeqModeSet(MGSEQ_MODE_CLOSE);
            if (lbl_1_bss_73C >= 0) {
                fn_1_604(lbl_1_bss_73C);
                lbl_1_bss_73C = -1;
            }
            return 1;
        }
        break;
    }
    game->cnt++;
    return 0;
}

/* Winner scene setup: moves the scene models to the podium, shows only the flagged players (or hides all
 * of them), places the shadow light and the camera, and hands out the flat 10 coin bonus. */
void fn_1_CD5C(M764GAME *game)
{
    M764SCENE *scene = &game->scene;
    M764STAGE *stage = &game->stage;
    M764CAM *cam = &game->cam;
    M764PLAYER *p;
    Vec pos;
    Vec shPos1;
    Vec shTgt1;
    Vec shUp1;
    Vec shPos2;
    Vec shTgt2;
    Vec shUp2;
    s32 i;
    s32 j;

    stage->phase = 0;
    stage->phaseTime = 0;
    pos = (Vec){ 0.0f, 4050.0f, 0.0f };
    lbl_1_bss_74C = pos;
    pos.y += 1340.0f;
    pos.z += -1220.0f;
    Hu3DModelPosSetV(scene->mdl8, &pos);
    lbl_1_bss_740 = pos;
    Hu3DModelRotSet(scene->mdl8, 0.0f, 0.0f, 0.0f);
    Hu3DMotionSet(scene->mdl8, scene->mot[0]);
    for (i = 0; i < 3; i++) {
        Hu3DModelAttrSet(stage->obj[i].mdl12, 1);
        Hu3DModelAttrSet(stage->obj[i].mdl54, 1);
        Hu3DModelAttrSet(stage->obj[i].mdl138, 1);
    }
    fn_1_1148(game, 0);
    Hu3DModelAttrSet(stage->mdl[5], 1);
    if (lbl_1_bss_738 != 0) {
        for (i = 0, j = 0; i < 4; i++) {
            p = &game->player[i];
            if (p->active != 0) {
                Hu3DModelScaleSet(p->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DModelAttrReset(p->mdl, 1);
                p->type = 50;
                p->unk56 = 0;
                p->unk58 = 1;
                Hu3DMotionSpeedSet(p->mdl, 1.0f);
                Hu3DModelShadowSet(p->mdl);
                p->pos0.z = -300.0f;
                p->pos0.y = 5035.0f;
                p->rotY = 0.0f;
                switch (lbl_1_bss_738) {
                case 1:
                    p->pos0.x = 0.0f;
                    break;
                case 2:
                    p->pos0.x = 100.0f - 200.0f * j;
                    break;
                case 3:
                    p->pos0.x = 200.0f - 200.0f * j;
                    break;
                case 4:
                    p->pos0.x = 300.0f - 200.0f * j;
                    break;
                }
                j++;
            } else {
                Hu3DModelAttrSet(p->mdl, 1);
            }
        }
        Hu3DModelShadowMapSet(scene->mdl18);
        Hu3DModelShadowReset(scene->mdl8);
        shPos1 = (Vec){ 0.0f, 8000.0f, -200.0f };
        shTgt1 = (Vec){ 0.0f, 0.0f, -300.0f };
        shUp1 = (Vec){ 0.0f, 1.0f, 0.0f };
        Hu3DShadowPosSet(&shPos1, &shUp1, &shTgt1);
        Hu3DShadowTPLvlSet(0.5f);
    } else {
        for (i = 0; i < 4; i++) {
            p = &game->player[i];
            Hu3DModelAttrSet(p->mdl, 1);
        }
        Hu3DModelShadowMapSet(scene->mdl18);
        Hu3DModelShadowSet(scene->mdl8);
        shPos2 = (Vec){ 0.0f, 10000.0f, -100.0f };
        shTgt2 = (Vec){ 0.0f, 0.0f, 0.0f };
        shUp2 = (Vec){ 0.0f, 1.0f, 0.0f };
        Hu3DShadowPosSet(&shPos2, &shUp2, &shTgt2);
        Hu3DShadowTPLvlSet(0.5f);
    }
    if (lbl_1_bss_738 != 0) {
        cam->pos = cam->posBase = cam->posSm = (Vec){ 0.0f, 5380.0f, 1220.0f };
        cam->target = cam->targetBase = cam->targetSm = (Vec){ 0.0f, 5240.0f, -1520.0f };
    } else {
        cam->pos = cam->posBase = cam->posSm = (Vec){ 0.0f, 5540.0f, -90.0f };
        cam->target = cam->targetBase = cam->targetSm = (Vec){ 0.0f, 5510.0f, -1520.0f };
    }
    cam->shakeTarget = cam->shakePos = (Vec){ 0.0f, 0.0f, 0.0f };
    Hu3DCameraPerspectiveSet(cam->cameraBit, 30.0f, 20.0f, 50000.0f, 1.2f);
    cam->mode = 1;
    cam->follow = 30.0f;
    cam->shakeTime = 0;
    for (i = 0; i < 4; i++) {
        p = &game->player[i];
        if (p->active != 0) {
            s32 no = p->pos;

            if (_CheckFlag(0x10010) == 0) {
                GwPlayer[no].mgCoinBonus = 10;
            }
        } else {
            s32 no = p->pos;

            if (_CheckFlag(0x10010) == 0) {
                GwPlayer[no].mgCoinBonus = 0;
            }
        }
    }
}

#define M764ABS(x) (((x) >= 0) ? (x) : -(x))
#define M764DBG_PRINT_BLOCK(px, py) \
    print8((px), (py), 1.5f, lbl_1_data_EC, cam->pos.x); \
    print8((px), (py) + 12, 1.5f, lbl_1_data_F2, cam->pos.y); \
    print8((px), (py) + 24, 1.5f, lbl_1_data_F8, cam->pos.z); \
    print8((px), (py) + 36, 1.5f, lbl_1_data_FE, cam->target.x); \
    print8((px), (py) + 48, 1.5f, lbl_1_data_104, cam->target.y); \
    print8((px), (py) + 60, 1.5f, lbl_1_data_10A, cam->target.z); \
    print8((px), (py) + 72, 1.5f, lbl_1_data_110, lbl_1_data_E8)

/* Debug free camera (not called): the pad drives camera pos/target (C stick), zoom and orbit (R + C stick),
 * and the FOV (buttons 0x800/0x400 while orbiting), then prints the values with a drop shadow. */
void fn_1_4F40(M764CAM *cam)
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
        dx = (M764ABS(dx) < 0.1f) ? 0.0f : dx;
        dy = (M764ABS(dy) < 0.1f) ? 0.0f : dy;
        PSMTXRotRad(rotY, 'Y', 0.05f * dx);
        PSMTXRotRad(rotX, 'X', 0.05f * dy);
        PSMTXMultVec(rotY, &diff, &diff);
        PSMTXMultVec(rotX, &diff, &diff);
        PSVECAdd(&diff, &base, &base);
        cam->pos = base;
        cam->posBase = cam->pos;
        cam->targetBase = cam->target;
        if (HuPadBtn[0] & 0x800) {
            lbl_1_data_E8 = (0.2f + lbl_1_data_E8 > 90.0f) ? 90.0f
                : ((0.2f + lbl_1_data_E8 < 0.0f) ? 0.0f : 0.2f + lbl_1_data_E8);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_E8, 20.0f, 50000.0f, 1.2f);
        } else if (HuPadBtn[0] & 0x400) {
            lbl_1_data_E8 = (lbl_1_data_E8 - 0.2f > 90.0f) ? 90.0f
                : ((lbl_1_data_E8 - 0.2f < 0.0f) ? 0.0f : lbl_1_data_E8 - 0.2f);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_E8, 20.0f, 50000.0f, 1.2f);
        }
    }
    fontcolor = 0;
    M764DBG_PRINT_BLOCK(0x1BB, 0x150);
    fontcolor = 0;
    M764DBG_PRINT_BLOCK(0x1B5, 0x150);
    fontcolor = 0;
    M764DBG_PRINT_BLOCK(0x1B8, 0x152);
    fontcolor = 0;
    M764DBG_PRINT_BLOCK(0x1B8, 0x14E);
    fontcolor = 7;
    M764DBG_PRINT_BLOCK(0x1B8, 0x150);
}

/* Per frame update of an emitter: drives the particle slots (each lives 20 frames, flying out along
 * a circle in the xz plane, size and colour by age) and pans the hum sound by the emitter position. */
void fn_1_B4E4(M764STAGESUB *sub)
{
    extern void Hu3D3Dto2D(); // MATCH HACK
    M764STAGEOBJ *obj = sub->owner;
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    Vec v;
    Vec scr;
    Vec scrCopy;
    s32 i;
    s16 count;
    s32 started;
    s32 alpha;
    f32 t;
    f32 ax;
    s16 mdl;
    Vec *pScr;

    if (sub->unk14 != 0 && sub->unk18 == 0) {
        sub->unk18 = 1;
    } else if (sub->unk14 == 0 && sub->unk18 != 0) {
        particle = Hu3DData[sub->mdl].hookData;
        data = particle->data;
        for (i = 0; i < particle->maxCnt; data++, i++) {
            data->scale = 0.0f;
        }
        sub->unk18 = 0;
    }
    if (sub->unk18 == 0) {
        return;
    }
    if (sub->unk10 == 0) {
        if (sub->active != 0) {
            sub->unk10 = 1;
            if (sub->se < 0) {
                sub->se = fn_1_5DC(0x6D0);
            }
        } else {
            if (sub->se >= 0) {
                fn_1_604(sub->se);
                sub->se = -1;
            }
            return;
        }
    }
    if (sub->unk10 != 0 && sub->se >= 0) {
        Hu3D3Dto2D(&sub->pos, cam->cameraBit, &scr);
        scrCopy = scr;
        pScr = &scrCopy;
        fn_1_80C(sub->se, pScr, 0, 1);
    }
    mdl = sub->mdl;
    particle = Hu3DData[mdl].hookData;
    data = particle->data;
    started = 0;
    count = 0;
    for (i = 0; i < particle->maxCnt; data++, i++) {
        if (sub->slot[i] != 0) {
            t = (f32)sub->slot[i] / 20.0f;
            v.x = sin(M_PI * sub->phase[i] / 180.0) * (1100.0f * t + 5.0f * ((f32)(frand() % 0xFFFF) / 65535.0f));
            v.y = 0.0f;
            v.z = cos(M_PI * sub->phase[i] / 180.0) * (1100.0f * t + 5.0f * ((f32)(frand() % 0xFFFF) / 65535.0f));
            PSMTXMultVec(Hu3DData[obj->mdl12].mtx, &v, &v);
            PSVECAdd(&v, &sub->pos, &v);
            data->cameraBit = cam->cameraBit;
            data->scale = 100.0f + 100.0f * (t * t) + 20.0f * ((f32)(frand() % 0xFFFF) / 65535.0f);
            data->color.r = 48.0f + 16.0f * (1.0f - t);
            data->color.g = 8.0f + 8.0f * (1.0f - t);
            data->color.b = 8.0f + 8.0f * (1.0f - t);
            if (t < 0.8f) {
                alpha = 255;
            } else {
                alpha = (u8)(255.0f * (1.0f - (t - 0.8f) / 0.2f));
            }
            data->color.a = alpha;
            if (v.z > 0.0f) {
                data->color.a = 0;
            }
            if (data->pos.z < 0.0f && v.z >= 0.0f) {
                if (v.x >= 0.0f) {
                    ax = v.x;
                } else {
                    ax = -v.x;
                }
                if (ax < 580.0f) {
                    fn_1_3054(stage, &v);
                }
            }
            data->pos.x = v.x;
            data->pos.y = v.y;
            data->pos.z = v.z;
            obj->hold++;
            if (sub->slot[i]++ > 20) {
                sub->phase[i] = 0.0f;
                sub->slot[i] = 0;
                data->scale = 0.0f;
            }
            count++;
        } else {
            if (sub->active != 0 && started == 0) {
                sub->phase[i] = sub->sway;
                sub->slot[i] = 1;
                started = 1;
            }
            data->scale = 0.0f;
        }
    }
    if (count == 0 && sub->active == 0 && sub->unk10 != 0) {
        sub->unk10 = 0;
    }
    sub->frame++;
}

/* COM steering: sums repulsion vectors away from particles, stage entries (and the lines they
 * sweep) and decorations near pos into out (normalized). Returns 1 if anything pushes. */
s32 fn_1_327C(M764STAGE *stage, Vec *pos, Vec *out)
{
    M764GAME *game = stage->game;
    HU3D_MODELID mdl;
    HU3D_PARTICLE *particle;
    s32 hit = 0;
    Vec d;
    Vec lineB;
    Vec closest;
    Vec acc;
    Vec lineA;
    Vec zero = { 0.0f, 0.0f, 0.0f };
    M764STAGEMDL *dec;
    M764STAGEOBJ *obj;
    HU3D_PARTICLE_DATA *data;
    f32 len;
    f32 t;
    f32 c;
    f32 c2;
    f32 c3;
    f32 c4;
    f32 c5;
    f32 c6;
    s32 near;
    s32 i;
    Vec *pz;

    pz = &zero;
    acc = *pz;
    near = 0;
    mdl = stage->parMdl;
    particle = Hu3DData[mdl].hookData;
    data = particle->data;
    for (i = 0; i < particle->maxCnt; i++) {
        if (stage->parOn[i] != 0) {
            PSVECSubtract(pos, &stage->parPos[i], &d);
            d.z = 0.0f;
            len = PSVECMag(&d);
            if (len < 300.0f) {
                near = 1;
                if (len < 160.0f) {
                    t = (len - 60.0f) / 100.0f;
                    if (t > 1.0f) {
                        c = 1.0f;
                    } else {
                        if (t < 0.0f) {
                            c2 = 0.0f;
                        } else {
                            c2 = t;
                        }
                        c = c2;
                    }
                    t = 1.0f - c;
                    if (len) {
                        PSVECNormalize(&d, &d);
                    }
                    PSVECScale(&d, &d, t);
                    PSVECAdd(&acc, &d, &acc);
                    hit = 1;
                }
            }
        }
    }
    for (i = 0; i < 3; i++) {
        PSVECSubtract(pos, &stage->obj[i].pos13C, &d);
        d.z = 0.0f;
        len = PSVECMag(&d);
        if (len < 300.0f) {
            near = 1;
            break;
        }
    }
    if (near != 0) {
        for (i = 0; i < 3; i++) {
            obj = &stage->obj[i];
            PSVECSubtract(&obj->pos13C, &obj->pos148, &d);
            len = PSVECMag(&d);
            if (len && (obj->on != 0 || obj->sub.on != 0)) {
                PSVECNormalize(&d, &d);
                PSVECScale(&d, &d, 10000.0f);
                PSVECAdd(&obj->pos13C, &d, &lineB);
                PSVECSubtract(&obj->pos13C, &d, &lineA);
                fn_1_16B4(pos, &lineA, &lineB, &closest);
                PSVECSubtract(pos, &closest, &d);
                d.z = 0.0f;
                len = PSVECMag(&d);
                if (len < 160.0f) {
                    t = (len - 60.0f) / 100.0f;
                    if (t > 1.0f) {
                        c3 = 1.0f;
                    } else {
                        if (t < 0.0f) {
                            c4 = 0.0f;
                        } else {
                            c4 = t;
                        }
                        c3 = c4;
                    }
                    t = 1.0f - c3;
                    if (len) {
                        PSVECNormalize(&d, &d);
                    }
                    PSVECScale(&d, &d, t);
                    PSVECAdd(&acc, &d, &acc);
                    hit = 1;
                }
            }
        }
    }
    for (i = 0; i < 11; i++) {
        dec = &stage->mdl2[i];
        PSVECSubtract(pos, &stage->mdl2[i].pos, &d);
        d.z = 0.0f;
        len = PSVECMag(&d);
        if (len < 244.0f) {
            t = (len - 144.0f) / 100.0f;
            if (t > 1.0f) {
                c5 = 1.0f;
            } else {
                if (t < 0.0f) {
                    c6 = 0.0f;
                } else {
                    c6 = t;
                }
                c5 = c6;
            }
            t = 1.0f - c5;
            if (len) {
                PSVECNormalize(&d, &d);
            }
            PSVECScale(&d, &d, 2.0f * t);
            PSVECAdd(&acc, &d, &acc);
            hit = 1;
        }
    }
    if (PSVECMag(&acc)) {
        PSVECNormalize(&acc, &acc);
    }
    *out = acc;
    return hit;
}

/* Per frame update of a stage entry: runs the state machine of its type, pushes it away from the
 * other entries, limits and smooths its speed, turns the model toward the goal (two quaternion
 * slerps), steers the marker model along a clipped line and pulses the scale. Returns 1 when the
 * type's cycle is over. */
s32 fn_1_8388(M764STAGEOBJ *obj)
{
    M764STAGE *stage = obj->stage;
    M764GAME *game = stage->game;
    M764CAM *cam = &game->cam;
    M764STAGESUB *sub = &obj->sub;
    f32 (*m)[4];
    M764PLAYER *pl;
    M764STAGEOBJ *other;
    Mtx rot;
    Vec d;
    Vec plPos;
    Quaternion qRot;
    Quaternion qCur;
    Quaternion qOut;
    Vec fwd;
    Vec up;
    Vec pt;
    u16 flags;
    Vec *p;
    Vec *p2;
    Vec *src;
    f32 len;
    f32 t;
    f32 best;
    f32 c;
    f32 c2;
    f32 turn;
    f32 c3;
    f32 c4;
    f32 scale;
    s32 res;
    s32 i;

    obj->flag154 = 0;
    res = 0;
    switch (obj->type) {
    case 0:
        res = fn_1_8E70(obj);
        break;
    case 1:
        res = fn_1_9094(obj);
        break;
    case 2:
        res = fn_1_92E4(obj);
        break;
    case 3:
        res = fn_1_9B38(obj);
        break;
    case 4:
        res = fn_1_A398(obj);
        break;
    case 5:
        res = fn_1_A7E4(obj);
        break;
    case 6:
        res = fn_1_ACE0(obj);
        break;
    }
    for (i = 0; i < 3; i++) {
        other = &stage->obj[i];
        if (other == obj) {
            continue;
        }
        PSVECSubtract(&obj->pos, &other->pos, &d);
        len = PSVECMag(&d);
        if (len < 400.0f) {
            PSVECNormalize(&d, &d);
            PSVECScale(&d, &d, 400.0f - len);
            PSVECAdd(&obj->goal, &d, &obj->goal);
            PSVECScale(&d, &d, 0.1f);
            PSVECAdd(&obj->pos, &d, &obj->pos);
        } else if (len < 1000.0f) {
            t = (len - 400.0f) / 600.0f;
            if (t > 1.0f) {
                c = 1.0f;
            } else {
                if (t < 0.0f) {
                    c2 = 0.0f;
                } else {
                    c2 = t;
                }
                c = c2;
            }
            t = 1.0f - c;
        }
    }
    if (obj->goal.z > -900.0f) {
        obj->goal.z = -900.0f;
    }
    if (obj->pos.z > -700.0f) {
        obj->pos.z = -700.0f;
    }
    if (obj->near == 0) {
        PSVECSubtract(&obj->goal, &obj->pos, &d);
        len = PSVECMag(&d);
        if (len > obj->rateA) {
            PSVECScale(&d, &d, obj->rateA / len);
        }
    } else {
        PSVECSubtract(&obj->goal, &obj->pos, &d);
        PSVECScale(&d, &d, obj->rateA);
        len = PSVECMag(&d);
        if (len > 50.0f) {
            PSVECScale(&d, &d, 50.0f / len);
        }
    }
    len = PSVECMag(&d);
    if (len) {
        obj->speed = obj->speed + 0.1f * (len - obj->speed);
        PSVECNormalize(&d, &d);
        PSVECScale(&d, &d, obj->speed);
    }
    PSVECAdd(&obj->pos, &d, &obj->pos);
    m = Hu3DData[obj->mdl12].mtx;
    fwd.x = m[0][2];
    fwd.y = m[1][2];
    fwd.z = m[2][2];
    PSVECNormalize(&fwd, &fwd);
    up.x = m[0][1];
    up.y = m[1][1];
    up.z = m[2][1];
    PSVECNormalize(&up, &up);
    {
    GXColor col = { 0xFF, 0xFF, 0xFF, 0xFF };
    Vec negZ = { 0.0f, 0.0f, -1.0f };
    Vec lineStart;
    Vec lineEnd;
    lineStart = obj->pos;
    obj->pos148 = obj->pos13C;
    PSMTXMultVec(Hu3DData[obj->mdl12].mtx, &lbl_1_data_2A8, &d);
    PSVECAdd(&lineStart, &d, &lineStart);
    obj->pos128 = lineStart;
    PSVECScale(&fwd, &d, 10000.0f);
    PSVECAdd(&lineStart, &d, &lineEnd);
    flags = 0;
    {
    Vec far10 = { 0.0f, 0.0f, 10.0f };
    p = &far10;
    pt = *p;
    }
    if (fn_1_189C(&negZ, 0.0f, &lineStart, &lineEnd, &flags) != 0 && flags != 0) {
        if (flags == 1) {
            src = &lineStart;
        } else {
            src = &lineEnd;
        }
        pt = *src;
        PSVECSubtract(&pt, &obj->pos13C, &d);
        PSVECScale(&d, &d, 0.2f);
        len = PSVECMag(&d);
        if (len > 30.0f) {
            PSVECScale(&d, &d, 30.0f / len);
        }
        PSVECAdd(&obj->pos13C, &d, &obj->pos13C);
        Hu3DModelPosSetV(obj->mdl138, &obj->pos13C);
    }
    }
    if (obj->on != 0 || sub->on != 0) {
        obj->flag154 = 1;
    }
    if (obj->flag154 != 0) {
        Hu3DMotionSpeedSet(obj->mdl138, 4.0f);
        Hu3DModelAttrReset(obj->mdl138, 0x40000004);
    } else {
        Hu3DMotionSpeedSet(obj->mdl138, 4.0f);
        Hu3DModelAttrSet(obj->mdl138, 0x40000004);
    }
    if (obj->on == 0 && obj->sub.on == 0) {
        obj->target = NULL;
        best = 99999.99f;
        for (i = 0; i < 4; i++) {
            pl = &game->player[i];
            if (pl->hit == 0) {
                plPos = pl->pos0;
                PSVECSubtract(&pt, &plPos, &d);
                len = PSVECMag(&d);
                if (len < best - 100.0f) {
                    obj->target = pl;
                    best = len;
                }
            }
        }
    }
    PSVECSubtract(&obj->mdlPos, &obj->pos, &d);
    PSVECNormalize(&d, &d);
    fn_1_11D0(&qRot, &fwd, &d);
    C_QUATMtx(&qCur, m);
    PSQUATMultiply(&qRot, &qCur, &qOut);
    C_QUATSlerp(&qCur, &qOut, &qOut, obj->rateB);
    PSMTXQuat(rot, &qOut);
    PSMTXCopy(rot, m);
    {
    Vec up0 = { 0.0f, 1.0f, 0.0f };
    p2 = &up0;
    d = *p2;
    }
    fn_1_11D0(&qRot, &up, &d);
    C_QUATMtx(&qCur, m);
    PSQUATMultiply(&qRot, &qCur, &qOut);
    if (obj->near == 0) {
        turn = 2.0f;
    } else {
        turn = 0.08f;
    }
    C_QUATSlerp(&qCur, &qOut, &qOut, obj->rateB * turn);
    PSMTXQuat(rot, &qOut);
    PSMTXCopy(rot, m);
    Hu3DModelPosSetV(obj->mdl12, &obj->pos);
    PSVECSubtract(&obj->pos, &obj->prevPos, &d);
    len = PSVECMag(&d);
    if (len / 50.0f > 1.0f) {
        c3 = 1.0f;
    } else {
        if (len / 50.0f < 0.0f) {
            c4 = 0.0f;
        } else {
            c4 = len / 50.0f;
        }
        c3 = c4;
    }
    t = c3;
    Hu3DMotionSpeedSet(obj->mdl12, 2.0f + 10.0f * t);
    fn_1_B0DC(obj);
    scale = 0.98f + 0.02f * (1.0 + sin(M_PI * (360.0f * ((f32)(obj->tick % 90) / 90.0f)) / 180.0));
    Hu3DModelScaleSet(obj->mdl54, 1.0f, scale, 1.0f);
    obj->prevPos = obj->pos;
    obj->tick++;
    return res;
}
