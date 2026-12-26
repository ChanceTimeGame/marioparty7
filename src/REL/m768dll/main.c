/* MATCH HACK */
#define CharFXPlay CharFXPlay_s16Args
#define Hu3D3Dto2D Hu3D3Dto2D_s16Cam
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
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"
#undef CharFXPlay
#undef Hu3D3Dto2D
int Hu3D3Dto2D(); // MATCH HACK
s32 CharFXPlay(s32 charNo, s32 seId);

/* m768: solo minigame (one player work), 30 second timer. Work structs are guesses from field
 * use. The game work lives in lbl_1_bss_0 and is 0x2E8 bytes. */

extern void *memset(void *dst, int val, u32 n);

#define M768ABS(x) (((x) >= 0) ? (x) : -(x))

struct M768Game_s;

/* Particle parameters, 0x38 bytes (same layout as the charman effect parameters). */
typedef struct M768EffParam_s {
    /* 0x00 */ u32 attr; /* bit 0 = flicker */
    /* 0x04 */ GXColor colorBegin;
    /* 0x08 */ GXColor colorEnd;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Vec velDecay;
    /* 0x24 */ f32 gravity;
    /* 0x28 */ u32 zero;
    /* 0x2C */ f32 scaleVel;
    /* 0x30 */ f32 alphaBase;
    /* 0x34 */ f32 colorWeight;
} M768EFFPARAM; /* size 0x38 */

/* Input work (player->sub), 0x3C bytes. Human pad or COM brain. */
typedef struct M768Input_s {
    /* 0x00 */ struct M768Player_s *player;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s16 level; /* COM level: 0 = hardest .. 3 = easiest */
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s32 pad;
    /* 0x10 */ s16 state; /* COM state: 0 wait, 0x14 act, 0x28 done */
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 counter;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ s16 comWait; /* COM reaction delay, random by level */
    /* 0x1E */ s16 idx; /* item the COM is working on */
    /* 0x20 */ s16 target; /* COM target slot 0..3 */
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ f32 stickFX;
    /* 0x28 */ f32 stickFY;
    /* 0x2C */ s32 stickX;
    /* 0x30 */ s32 stickY;
    /* 0x34 */ s32 btn;
    /* 0x38 */ s32 btnDown;
} M768INPUT; /* size 0x3C */
typedef M768INPUT M768PLAYERSUB;

/* Item/obstacle work (game->item), 0x64 bytes. */
typedef struct M768Item_s {
    /* 0x00 */ struct M768Game_s *game;
    /* 0x04 */ s16 mode;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s32 unk8;
    /* 0x0C */ s16 state[3];
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 timer[3];
    /* 0x20 */ s32 pos[3];
    /* 0x2C */ s16 mdl2C;
    /* 0x2E */ s16 mdlA[3];
    /* 0x34 */ s16 mdlB[3];
    /* 0x3A */ s16 mdlC[3]; /* motion models */
    /* 0x40 */ s16 mdl40;
    /* 0x42 */ s16 mdl42;
    /* 0x44 */ s16 mdl44;
    /* 0x46 */ s16 mdlD[3];
    /* 0x4C */ f32 spd[3]; /* reel speed, 0..1 */
    /* 0x58 */ s32 se[3];
} M768ITEM; /* size 0x64 */

/* Player work (game->player[0]), 0xC8 bytes. */
typedef struct M768Player_s {
    /* 0x00 */ struct M768Game_s *game;
    /* 0x04 */ u16 state; /* 0 play, 0x50, 0x64 hit, 0x78..0x85 finish choreography, 0x8C idle, 0xA0 done */
    /* 0x06 */ s16 cnt; /* frame counter of the current state */
    /* 0x08 */ u16 step; /* sequence step (0 start, 1 idle, 0x14 stop press, 0x15 wait result, 0x28 walk, 0x29 face prize, 0x3C done) */
    /* 0x0A */ s16 timer;
    /* 0x0C */ s32 active;
    /* 0x10 */ s16 no;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 charNo;
    /* 0x18 */ s32 grp;
    /* 0x1C */ OMOBJ *obj;
    /* 0x20 */ s16 mdl;
    /* 0x22 */ s16 mot[17]; /* model motion ids */
    /* 0x44 */ f32 height;
    /* 0x48 */ M768PLAYERSUB sub;
    /* 0x84 */ f32 unk84;
    /* 0x88 */ f32 unk88;
    /* 0x8C */ s16 unk8C;
    /* 0x8E */ s16 unk8E;
    /* 0x90 */ s32 unk90;
    /* 0x94 */ Vec pos;
    /* 0xA0 */ Vec rot;
    /* 0xAC */ f32 unkAC; /* stick magnitude, 0..10 */
    /* 0xB0 */ f32 unkB0;
    /* 0xB4 */ s32 flagB4;
    /* 0xB8 */ s32 flagB8; /* selects the end check (fn_1_B954 or fn_1_C140) */
    /* 0xBC */ s32 flagBC;
    /* 0xC0 */ s32 flagC0; /* coin popup has been caught/hooked */
    /* 0xC4 */ s16 mdlC4;
    /* 0xC6 */ s16 idx; /* reel the player is working on */
} M768PLAYER; /* size 0xC8 */

/* Decoration sub work (scene->sub), 0x28 bytes. */
typedef struct M768SceneSub_s {
    /* 0x00 */ struct M768Scene_s *scene;
    /* 0x04 */ u16 state;
    /* 0x06 */ s16 timer;
    /* 0x08 */ u8 unk8[2];
    /* 0x0A */ s16 mdl;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec rot;
    /* 0x24 */ u8 unk24[4];
} M768SCENESUB; /* size 0x28 */

/* Scene work (game->scene), 0x40 bytes. */
typedef struct M768Scene_s {
    /* 0x00 */ struct M768Game_s *game;
    /* 0x04 */ s16 state;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s32 timer;
    /* 0x0C */ s16 mdlA;
    /* 0x0E */ s16 mdlB;
    /* 0x10 */ u8 unk10[4];
    /* 0x14 */ s16 mdlC[2];
    /* 0x18 */ M768SCENESUB sub;
} M768SCENE; /* size 0x40 */

/* Stage work (game->stage), 0x88 bytes. */
typedef struct M768Stage_s {
    /* 0x00 */ struct M768Game_s *game;
    /* 0x04 */ s32 dist; /* 0..1800, driven by the frame counter */
    /* 0x08 */ f32 speed;
    /* 0x0C */ s16 mdlA[12];
    /* 0x24 */ s16 mdlB[18];
    /* 0x48 */ s16 mdl48;
    /* 0x4A */ s16 mdl4A;
    /* 0x4C */ s16 mdlC[2];
    /* 0x50 */ f32 ofs50;
    /* 0x54 */ s16 mdl54;
    /* 0x56 */ s16 mot[10];
    /* 0x6A */ u8 unk6A[2];
    /* 0x6C */ Vec pos6C;
    /* 0x78 */ f32 fall;
    /* 0x7C */ s16 mdlD[2];
    /* 0x80 */ f32 scrollZ;
    /* 0x84 */ s32 unk84;
} M768STAGE; /* size 0x88 */

/* Camera work (game->cam), 0xA4 bytes. */
typedef struct M768Cam_s {
    /* 0x00 */ struct M768Game_s *game;
    /* 0x04 */ s32 cameraBit;
    /* 0x08 */ s16 unk8;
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
} M768CAM; /* size 0xA4 */

/* Game work (lbl_1_bss_0), 0x2E8 bytes. */
typedef struct M768Game_s {
    /* 0x00 */ OMOBJMAN *objman;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ s16 mode; /* last MgSeq mode handler that ran */
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s32 time;
    /* 0x10 */ s16 step;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 cnt;
    /* 0x18 */ s32 se[3]; /* [0] GMes id, [1] BGM handle, [2] unused */
    /* 0x24 */ s16 light;
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ M768PLAYER player[1];
    /* 0xF0 */ M768SCENE scene;
    /* 0x130 */ M768STAGE stage;
    /* 0x1B8 */ M768CAM cam;
    /* 0x25C */ M768ITEM item;
    /* 0x2C0 */ s32 hold;
    /* 0x2C4 */ s32 frame;
    /* 0x2C8 */ s32 frameMain;
    /* 0x2CC */ u8 unk2CC[0x14];
    /* 0x2E0 */ s32 unk2E0;
    /* 0x2E4 */ u8 unk2E4[4];
} M768GAME; /* size 0x2E8 */

void fn_1_8EC8(M768ITEM *item, M768GAME *game);
void fn_1_8D44(M768INPUT *input);
void fn_1_CA2C(s16 cameraBit, Vec *pos, s16 type);
extern M768EFFPARAM lbl_1_data_2B0;
void fn_1_3BE4(M768CAM *cam, s32 time, f32 x, f32 y, f32 z);
extern u32 lbl_1_data_70[10];
void fn_1_13B4(Vec *p, Vec *a, Vec *b, Vec *out);
s32 fn_1_159C(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags);
void fn_1_BE4(s16 model, s16 axis, Vec *dir, f32 t);
Quaternion fn_1_CFC(Vec *a, Vec *b);
Quaternion fn_1_FB0(Vec *a, Vec *b, f32 dot);
s32 fn_1_82DC(M768PLAYER *player, Vec *dir, f32 t);
void fn_1_8080(Vec *world, s16 cameraMask, Vec *out);
void fn_1_85B8(M768INPUT *input, M768PLAYER *player);
extern u32 lbl_1_data_E0[16];
extern u32 lbl_1_data_120[16];
extern Vec lbl_1_data_190[3];
extern char lbl_1_data_160[3][16];
void fn_1_87A4(M768INPUT *input);
void fn_1_8E48(s16 model, f32 alpha);
void fn_1_AA88(M768ITEM *item, s16 idx);
void fn_1_9610(M768ITEM *item);
void fn_1_79C(M768GAME *game, OMOBJMAN *objman);
void fn_1_9EC(M768GAME *game);
s32 fn_1_A9C(M768GAME *game, s32 arg);
void fn_1_AB3C(M768GAME *game);
s32 fn_1_ADDC(M768GAME *game);
void fn_1_B8A8(M768GAME *game);
s32 fn_1_B900(M768GAME *game);
s32 fn_1_B954(M768GAME *game);
s32 fn_1_C140(M768GAME *game);
void fn_1_C83C(M768GAME *game);
void fn_1_C948(void);
void fn_1_C998(void);
void fn_1_D5EC(void);
s16 fn_1_D0D8(s16 cameraBit, f32 posX, f32 posY, f32 posZ, f32 scale, M768EFFPARAM *param);
void fn_1_D380(void);
void fn_1_D814(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_187C(M768SCENE *scene, M768GAME *game);
void fn_1_1BC0(M768SCENE *scene);
s32 fn_1_1C3C(M768SCENE *scene);
void fn_1_1CAC(M768SCENESUB *sub, M768SCENE *scene);
void fn_1_1240(Vec *out, Vec *v, Vec *dir);
void fn_1_12BC(Vec *pos, Vec *limit);
f32 fn_1_1760(f32 a, f32 b, f32 t);
void fn_1_1DA8(M768SCENESUB *sub);
void fn_1_1DE8(M768SCENESUB *sub);
void fn_1_25F8(M768STAGE *stage, M768GAME *game);
void fn_1_2DD8(M768STAGE *stage);
void fn_1_2EE4(M768STAGE *stage);
void fn_1_3488(M768CAM *cam, M768GAME *game);
void fn_1_35DC(M768CAM *cam, s32 bit);
void fn_1_36AC(M768CAM *cam);
void fn_1_36DC(M768CAM *cam);
void fn_1_3A38(M768CAM *cam);
void fn_1_4A50(M768PLAYER *player, s16 no, M768GAME *game);
void fn_1_4E30(M768PLAYER *player);
s32 fn_1_4EA8(M768PLAYER *player);
void fn_1_72C8(M768PLAYER *player);
s32 fn_1_7958(M768PLAYER *player);
void fn_1_3C10(M768CAM *cam);
void fn_1_8774(M768PLAYERSUB *sub);
void fn_1_96C4(M768ITEM *item);
void fn_1_9FA0(M768ITEM *item, s16 idx);

s32 fn_1_59C(s32 se);
void fn_1_5C4(s32 se);
void fn_1_5EC(s32 se, s32 speed);
void fn_1_61C(s32 se, s16 pan);
void fn_1_64C(Vec *pos, Vec *heading, f32 dist, f32 speed, f32 start, f32 front, f32 back);
s32 fn_1_6A4(s16 stream);
void fn_1_6CC(s32 stream, s32 time);
void fn_1_6FC(void);
s32 fn_1_71C(s16 bgm);
s32 fn_1_744(s16 jingle);
s32 fn_1_76C(s16 stream, s16 chan);

void fn_1_100(s16 mode, s16 frame);
void fn_1_198(s16 mode, s16 frame);
void fn_1_1F8(s16 mode, s16 frame);
void fn_1_264(s16 mode, s16 frame);
void fn_1_2E8(s16 mode, s16 frame);
void fn_1_378(s16 mode, s16 frame);
void fn_1_3D4(s16 mode, s16 frame);
void fn_1_45C(s16 mode, s16 frame);
void fn_1_4B0(s16 mode, s16 frame);
void fn_1_554(s16 mode, s16 frame);

/* bss (declared in reverse). */
u32 lbl_1_bss_30;
s16 lbl_1_bss_10[16];
s16 lbl_1_bss_8[4];
OMOBJMAN *lbl_1_bss_4;
M768GAME *lbl_1_bss_0;

/* Data. Unreferenced data in the original (not declared): 0x160 "reel_hook0x" names. */
s32 lbl_1_data_0 = 1;
MGSEQPARAM lbl_1_data_4 = { 30, 0, fn_1_100, fn_1_1F8, fn_1_264, fn_1_378, fn_1_3D4, fn_1_45C, fn_1_4B0, fn_1_554, fn_1_198 };
Vec lbl_1_data_30 = { 0.0f, -250.0f, 1000.0f };
Vec lbl_1_data_3C = { 0.0f, 0.0f, 0.0f };
GXColor lbl_1_data_48 = { 0xE5, 0x7F, 0x7F, 0xFF };
Vec lbl_1_data_4C = { 0.0f, 2000.0f, 100.0f };
Vec lbl_1_data_58 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_64 = { 0.0f, 1.0f, 0.0f };
u32 lbl_1_data_70[10] = { 0x920020, 0x920021, 0x920022, 0x920023, 0x920024, 0x920025, 0x920026, 0x920027, 0x920028, 0x920029 };
Vec lbl_1_data_98 = { 0.0f, 480.0f, 1350.0f };
Vec lbl_1_data_A4 = { 0.0f, 480.0f, -100.0f };
f32 lbl_1_data_B0 = 55.0f;
char lbl_1_data_B4[6] = "PX:%f";
char lbl_1_data_BA[6] = "PY:%f";
char lbl_1_data_C0[6] = "PZ:%f";
char lbl_1_data_C6[6] = "IX:%f";
char lbl_1_data_CC[6] = "IY:%f";
char lbl_1_data_D2[6] = "IZ:%f";
char lbl_1_data_D8[8] = "FOVY:%f";
u32 lbl_1_data_E0[16] = { 0xB00000, 0xB00001, 0xB00002, 0xB00015, 0xB00016, 0xB00018, 0xB0001B, 0xB00006, 0xAA0031, 0xAA0059, 0xAA002A,
    0xAA0063, 0xAA0064, 0xAA0065, 0xB00029, 0xAA0066 };
u32 lbl_1_data_120[16] = { 0x920013, 0x920014, 0x920015, 0x920016, 0x920017, 0x920018, 0x920019, 0x92001A, 0x92001B, 0x92001C,
    0x92001D, 0x92001E, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
char lbl_1_data_160[3][16] = { "reel_hook02", "reel_hook00", "reel_hook01" };
Vec lbl_1_data_190[3] = { { -250.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 250.0f, 0.0f, 0.0f } };
s16 lbl_1_data_1B4[6] = { 30, 20, 10, 0, 0, 0 };
Vec lbl_1_data_1C0 = { 0.0f, 2000.0f, -25987.5f };
Vec lbl_1_data_1CC = { 0.0f, 0.0f, -26087.5f };
Vec lbl_1_data_1D8 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_1E4 = { 0.0f, 2000.0f, 100.0f };
Vec lbl_1_data_1F0 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_1FC = { 0.0f, 1.0f, 0.0f };
/* Particle parameter template for the burst (fn_1_CA2C). */
M768EFFPARAM lbl_1_data_2B0 = { 0, { 0xE0, 0xE0, 0xE0, 0x7F }, { 0, 0, 0, 0x7F }, { 0.0f, 2.0f, 1.0f }, { 0.95f, 0.99f, 0.95f }, 0.0f, 0, 1.0f, -4.0f, 0.0f };

void ObjectSetup(void)
{
    lbl_1_bss_4 = omInitObjMan(0x200, 0x2000);
    omGameSysInit(lbl_1_bss_4);
    MgSeqCreate(&lbl_1_data_4);
    MgSeqModeHookAdd(MGSEQ_MODE_START_END, fn_1_2E8);
}

void fn_1_100(s16 mode, s16 frame)
{
    M768GAME *game;

    game = lbl_1_bss_0 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M768GAME), HU_MEMNUM_OVL);
    memset(lbl_1_bss_0, 0, sizeof(M768GAME));
    fn_1_79C(game, lbl_1_bss_4);
    game->mode = 0;
    game->step = 0;
    game->time = game->cnt = 0;
    fn_1_AB3C(game);
    MgSeqModeNext();
}

void fn_1_198(s16 mode, s16 frame)
{
    M768GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    fn_1_9EC(game);
    HuMemDirectFree(lbl_1_bss_0);
    lbl_1_bss_0 = NULL;
    MgSeqModeNext();
}

void fn_1_1F8(s16 mode, s16 frame)
{
    M768GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    if (fn_1_ADDC(game) != 0) {
        lbl_1_bss_8[0] = 0;
        MgSeqModeNext();
    }
    game->mode = 1;
    fn_1_A9C(game, 0);
}

void fn_1_264(s16 mode, s16 frame)
{
    M768GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOn();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] < 0) {
        game->se[1] = fn_1_71C(0x42);
    }
    lbl_1_bss_8[0]++;
    game->mode = 2;
    fn_1_A9C(game, 0);
}

void fn_1_2E8(s16 mode, s16 frame)
{
    s32 i;
    M768GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 3;
    for (i = 0; i < 1; i++) {
        M768PLAYER *player = &game->player[i];
        player->state = 0;
    }
    fn_1_A9C(game, 0);
    lbl_1_data_0 = 1;
}

void fn_1_378(s16 mode, s16 frame)
{
    M768GAME *game = lbl_1_bss_0;

    game->hold = 1;
    game->mode = 4;
    MgSeqModeChangeOff();
    if (fn_1_A9C(game, 1) != 0) {
        MgSeqModeNext();
    }
}

void fn_1_3D4(s16 mode, s16 frame)
{
    M768GAME *game = lbl_1_bss_0;
    M768SCENE *scene = &game->scene;
    M768STAGE *stage = &game->stage;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    if (lbl_1_data_0 != 0) {
        lbl_1_data_0 = 0;
    }
    game->hold = 0;
    game->mode = 5;
    fn_1_A9C(game, 0);
}

void fn_1_45C(s16 mode, s16 frame)
{
    M768GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    fn_1_B8A8(game);
    game->mode = 6;
    fn_1_A9C(game, 0);
}

void fn_1_4B0(s16 mode, s16 frame)
{
    M768GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOff();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] >= 0 && (GMesStatGet(gmesId) & 0x10)) {
        fn_1_6CC(game->se[1], 1000);
        game->se[1] = -1;
    }
    if (fn_1_B900(game) != 0) {
        MgSeqModeNext();
    }
    game->mode = 7;
    fn_1_A9C(game, 0);
}

void fn_1_554(s16 mode, s16 frame)
{
    M768GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 8;
    fn_1_A9C(game, 0);
}

/* Audio wrappers. */
#pragma dont_inline on
s32 fn_1_59C(s32 se)
{
    return HuAudFXPlay(se);
}

void fn_1_5C4(s32 se)
{
    HuAudFXStop(se);
}

void fn_1_5EC(s32 se, s32 speed)
{
    HuAudFXFadeOut(se, speed);
}

void fn_1_61C(s32 se, s16 pan)
{
    HuAudFXPanning(se, pan);
}

void fn_1_64C(Vec *pos, Vec *heading, f32 dist, f32 speed, f32 start, f32 front, f32 back)
{
    HuAudFXListnerSetEX(pos, heading, dist, speed, start, front, back);
}

s32 fn_1_6A4(s16 stream)
{
    return HuAudSStreamPlay(stream);
}

void fn_1_6CC(s32 stream, s32 time)
{
    HuAudSStreamFadeOut(stream, time);
}

void fn_1_6FC(void)
{
    HuAudAllStop();
}

s32 fn_1_71C(s16 bgm)
{
    return HuAudBGMPlay(bgm);
}

s32 fn_1_744(s16 jingle)
{
    return HuAudJinglePlay(jingle);
}

s32 fn_1_76C(s16 stream, s16 chan)
{
    return HuAudSStreamChanPlay(stream, chan);
}
#pragma dont_inline reset

void fn_1_79C(M768GAME *game, OMOBJMAN *objman)
{
    s32 i;
    M768SCENE *scene = &game->scene;

    memset(game, 0, sizeof(M768GAME));
    game->objman = objman;
    game->time = 1800;
    game->se[0] = -1;
    game->se[1] = -1;
    game->se[2] = -1;
    fn_1_3488(&game->cam, game);
    {
        Vec dirN;
        Vec dir = { 0.0f, 0.0f, 0.0f };
        Vec *dp;

        dir.x = -lbl_1_data_30.x;
        dir.y = -lbl_1_data_30.y;
        dir.z = -lbl_1_data_30.z;
        dp = &dir;
        dirN = *dp;
        PSVECNormalize(&dirN, &lbl_1_data_3C);
    }
    game->light = Hu3DGLightCreateV(&lbl_1_data_30, &lbl_1_data_3C, &lbl_1_data_48);
    Hu3DGLightStaticSet(game->light, 1);
    Hu3DGLightInfinitytSet(game->light);
    Hu3DAmbColorSet(1.0f, 0.9f, 0.9f);
    fn_1_25F8(&game->stage, game);
    fn_1_187C(&game->scene, game);
    for (i = 0; i < 1; i++) {
        fn_1_4A50(&game->player[i], i, game);
    }
    fn_1_8EC8(&game->item, game);
    Hu3DBGColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    Hu3DNoSyncSet(1);
    Hu3DShadowCreate(55.0f, 20.0f, 50000.0f);
    Hu3DShadowTPLvlSet(0.6f);
    Hu3DShadowSizeSet(200);
    Hu3DShadowPosSet(&lbl_1_data_4C, &lbl_1_data_64, &lbl_1_data_58);
    fn_1_C948();
    fn_1_D5EC();
    CharEffectLayerSet(2);
}

void fn_1_9EC(M768GAME *game)
{
    s32 i;

    fn_1_C998();
    Hu3DGLightKill(game->light);
    for (i = 0; i < 1; i++) {
        fn_1_4E30(&game->player[i]);
    }
    fn_1_9610(&game->item);
    fn_1_2DD8(&game->stage);
    fn_1_1BC0(&game->scene);
    fn_1_36AC(&game->cam);
    if (game->se[0] >= 0) {
        GMesKill(game->se[0]);
    }
    GMesClose();
    memset(game, 0, sizeof(M768GAME));
    fn_1_6FC();
}

s32 fn_1_A9C(M768GAME *game, s32 arg)
{
    M768SCENE *scene = &game->scene;
    M768CAM *cam = &game->cam;
    s32 ret = 0;
    s32 i;

    fn_1_36DC(&game->cam);
    fn_1_1C3C(&game->scene);
    fn_1_2EE4(&game->stage);
    for (i = 0; i < 1; i++) {
        fn_1_4EA8(&game->player[i]);
    }
    fn_1_96C4(&game->item);
    if (game->mode == 4) {
        Vec pos = lbl_1_data_30;

        pos.x = cam->targetBase.x + lbl_1_data_30.x;
        pos.z = cam->targetBase.z + lbl_1_data_30.z;
        Hu3DGLightPosSetV(game->light, &pos, &lbl_1_data_3C);
    }
    if (game->player[0].flagB4 != 0 || game->player[0].flagB8 != 0) {
        ret = 1;
    }
    game->frame++;
    if (game->mode == 4) {
        game->frameMain++;
    }
    return ret;
}

#pragma dont_inline on
/* Rotates the model matrix so that its local axis (0 = x, 1 = y, 2 = z) turns toward dir by factor t. */
void fn_1_BE4(s16 model, s16 axis, Vec *dir, f32 t)
{
    Mtx res;
    Quaternion qDelta;
    Quaternion qCur;
    Quaternion qRes;
    Vec cur;
    Mtx *m = (Mtx *)&Hu3DData[model].mtx;

    if (axis == 0) {
        cur.x = (*m)[0][0];
        cur.y = (*m)[1][0];
        cur.z = (*m)[2][0];
    } else if (axis == 1) {
        cur.x = (*m)[0][1];
        cur.y = (*m)[1][1];
        cur.z = (*m)[2][1];
    } else {
        cur.x = (*m)[0][2];
        cur.y = (*m)[1][2];
        cur.z = (*m)[2][2];
    }
    qDelta = fn_1_CFC(&cur, dir);
    C_QUATMtx(&qCur, *m);
    PSQUATMultiply(&qDelta, &qCur, &qRes);
    C_QUATSlerp(&qCur, &qRes, &qRes, t);
    PSMTXQuat(res, &qRes);
    PSMTXCopy(res, *m);
}
#pragma dont_inline reset

/* Shortest-arc rotation from direction a to direction b, handling the antiparallel case. */
Quaternion fn_1_CFC(Vec *a, Vec *b)
{
    Mtx m;
    Quaternion q;
    Quaternion qId;
    Vec t;
    f32 dot;
    f32 absDot;

    dot = PSVECDotProduct(a, b);
    if (dot >= 0.0f) {
        absDot = dot;
    } else {
        absDot = -dot;
    }
    if (absDot < 0.9999999f) {
        return fn_1_FB0(a, b, dot);
    }
    if (dot < 0.0f) {
        Vec axisA = { 0.0f, 1.0f, 0.0f };
        Vec axisB = { 0.0f, 0.0f, 1.0f };
        f32 absDot2;

        dot = PSVECDotProduct(&axisA, a);
        if (dot >= 0.0f) {
            absDot2 = dot;
        } else {
            absDot2 = -dot;
        }
        if (absDot2 < 0.9999999f) {
            q = fn_1_FB0(&axisA, a, dot);
            PSMTXQuat(m, &q);
            PSMTXMultVec(m, &axisB, &t);
        } else {
            dot = PSVECDotProduct(&axisB, a);
            q = fn_1_FB0(&axisB, a, dot);
            PSMTXQuat(m, &q);
            PSMTXMultVec(m, &axisA, &t);
        }
        dot = PSVECDotProduct(&t, a);
        q = fn_1_FB0(a, &t, dot);
        PSMTXIdentity(m);
        C_QUATMtx(&qId, m);
        C_QUATSlerp(&qId, &q, &q, 0.001f);
        PSMTXQuat(m, &q);
        PSMTXMultVec(m, a, &t);
        dot = PSVECDotProduct(&t, b);
        return fn_1_FB0(&t, b, dot);
    }
    PSMTXIdentity(m);
    C_QUATMtx(&q, m);
    return q;
}

/* Quaternion rotating unit vector a onto unit vector b (dot = a . b). */
Quaternion fn_1_FB0(Vec *a, Vec *b, f32 dot)
{
    Quaternion q;
    Vec cross;
    f32 s;

    PSVECCrossProduct(a, b, &cross);
    dot = PSVECDotProduct(a, b);
    s = sqrtf(2.0f * (1.0f + dot));
    q.x = cross.x / s;
    q.y = cross.y / s;
    q.z = cross.z / s;
    q.w = s / 2.0f;
    return q;
}

void fn_1_1240(Vec *out, Vec *v, Vec *dir)
{
    Vec dirN;
    Vec proj;
    f32 dot;

    PSVECNormalize(dir, &dirN);
    dot = PSVECDotProduct(&dirN, v);
    PSVECScale(&dirN, &proj, dot);
    *out = proj;
}

void fn_1_12BC(Vec *pos, Vec *limit)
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

/* Closest point on segment a-b to point p. */
void fn_1_13B4(Vec *pArg, Vec *a, Vec *b, Vec *out)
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

/* Clips segment p0-p1 against the plane n . x + d >= 0. Bits 0/1 of flags mark which end moved. */
s32 fn_1_159C(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags)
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

/* Interpolates an angle in degrees along the shortest arc. */
#pragma dont_inline on
f32 fn_1_1760(f32 a, f32 b, f32 t)
{
    f32 diff;
    f32 diff2;
    f32 res;

    diff = fmod(b - a, 360.0);
    diff2 = diff;
    if (diff2 < 0.0f) {
        diff2 += 360.0f;
    }
    if (diff2 > 180.0f) {
        diff2 -= 360.0f;
    }
    res = fmod(a + t * diff2, 360.0);
    diff2 = res;
    if (diff2 < 0.0f) {
        diff2 += 360.0f;
    }
    return diff2;
}
#pragma dont_inline reset

void fn_1_187C(M768SCENE *scene, M768GAME *gameArg)
{
    M768GAME *game = gameArg;
    M768STAGE *stage = &game->stage;
    M768CAM *cam = &game->cam;
    HU3D_MODELID mdl;
    s32 i;

    memset(scene, 0, sizeof(M768SCENE));
    scene->game = gameArg;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920000, 0x10000000, 2));
    scene->mdlA = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920001, 0x10000000, 2));
    scene->mdlB = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelShadowMapSet(mdl);
    for (i = 0; i < 2; i++) {
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x920002, 0x10000000, 2)) : Hu3DModelLink(scene->mdlC[0]);
        scene->mdlC[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, 0x40000001);
    }
    Hu3DMotionTimeSet(scene->mdlC[0], 0.0f);
    Hu3DMotionTimeSet(scene->mdlC[1], 0.0f);
    Hu3DModelRotSet(scene->mdlC[1], 0.0f, 180.0f, 0.0f);
    fn_1_1CAC(&scene->sub, scene);
}

void fn_1_1BC0(M768SCENE *scene)
{
    s32 i;

    fn_1_1DA8(&scene->sub);
    for (i = 0; i < 2; i++) {
        Hu3DModelKill(scene->mdlC[i]);
    }
    Hu3DModelKill(scene->mdlB);
    Hu3DModelKill(scene->mdlA);
    memset(scene, 0, sizeof(M768SCENE));
}

s32 fn_1_1C3C(M768SCENE *scene)
{
    M768GAME *game = scene->game;
    M768CAM *cam = &game->cam;
    M768STAGE *stage = &game->stage;
    M768PLAYER *player = &game->player[0];
    s32 ret = 0;

    fn_1_1DE8(&scene->sub);
    scene->timer++;
    return ret;
}

void fn_1_1CAC(M768SCENESUB *sub, M768SCENE *sceneArg)
{
    M768SCENE *scene = sceneArg;
    M768GAME *game = scene->game;
    M768CAM *cam = &game->cam;
    HU3D_MODELID mdl;

    memset(sub, 0, sizeof(M768SCENESUB));
    sub->scene = sceneArg;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x92000A, 0x10000000, 2));
    sub->mdl = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DModelShadowSet(mdl);
}

void fn_1_1DA8(M768SCENESUB *sub)
{
    Hu3DModelKill(sub->mdl);
    memset(sub, 0, sizeof(M768SCENESUB));
}

/* Prize popup (coin) animation: state 0x14..0x17 is the pop in, 0x28 idle, 0x64 spin. */
void fn_1_1DE8(M768SCENESUB *sub)
{
    M768SCENE *scene = sub->scene;
    M768GAME *game = scene->game;
    M768PLAYER *player = &game->player[0];
    M768CAM *cam = &game->cam;
    f32 t;
    f32 s;

    switch (sub->state) {
    case 0:
        Hu3DModelAttrSet(sub->mdl, 1);
        break;
    case 0x14:
        Hu3DModelScaleSet(sub->mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrReset(sub->mdl, 1);
        fn_1_59C(0x712);
        {
            Vec v = { 0.0f, 920.0f, -650.0f };
            Vec *p = &v;

            sub->pos = *p;
        }
        sub->state++;
        sub->timer = 0;
    case 0x15:
        sub->rot.y += 30.0f;
        t = sub->timer / 15.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        Hu3DModelScaleSet(sub->mdl, 0.5f * t, 0.5f * t, 0.5f * t);
        sub->pos.y = 920.0 + 360.0 * sin(M_PI * (90.0f * t) / 180.0);
        if (sub->timer >= 15) {
            sub->state++;
            sub->timer = 0;
        }
        if (game->frame % 6 == 0) {
            CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
        }
        break;
    case 0x16:
        sub->rot.y += 30.0f;
        if (sub->timer >= 30) {
            sub->state++;
            sub->timer = 0;
        }
        if (game->frame % 6 == 0) {
            CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
        }
        break;
    case 0x17:
        sub->rot.y += 30.0f;
        t = sub->timer / 30.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        sub->pos.y = 70.0 + 1210.0 * sin(M_PI * (90.0f + 90.0f * t) / 180.0);
        if (sub->pos.z < 150.0f) {
            sub->pos.z += 50.0f;
        } else {
            sub->pos.z = 150.0f;
        }
        if (sub->timer >= 20) {
            t = (sub->timer - 20) / 10.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            s = 0.25f + 0.25f * (1.0f - t);
            Hu3DModelScaleSet(sub->mdl, s, s, s);
        }
        if (sub->timer >= 30) {
            sub->pos.y = 70.0f;
            sub->rot.y = 0.0f;
            sub->state = 0x28;
            sub->timer = 0;
        }
        if (game->frame % 6 == 0) {
            CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
        }
        break;
    case 0x28:
        if (game->frame % 24 == 0) {
            CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
        }
        break;
    case 0x64:
        if (game->frame % 12 == 0) {
            CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
        }
        break;
    }
    if (player->flagBC == 0 && game->mode == 4) {
        sub->pos.x = (sub->pos.x > 600.0f) ? 600.0f : ((sub->pos.x < -600.0f) ? -600.0f : sub->pos.x);
        sub->pos.z = (sub->pos.z > 600.0f) ? 600.0f : ((sub->pos.z < -600.0f) ? -600.0f : sub->pos.z);
    }
    Hu3DModelPosSetV(sub->mdl, &sub->pos);
    Hu3DModelRotSetV(sub->mdl, &sub->rot);
    sub->timer++;
}

void fn_1_25F8(M768STAGE *stage, M768GAME *gameArg)
{
    M768GAME *game = gameArg;
    HU3D_MODELID mdl;
    s32 i;

    memset(stage, 0, sizeof(M768STAGE));
    stage->game = gameArg;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920005, 0x10000000, 2));
    stage->mdl48 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920006, 0x10000000, 2));
    stage->mdl4A = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DMotionTimeSet(stage->mdl4A, Hu3DMotionMaxTimeGet(stage->mdl4A));
    for (i = 0; i < 2; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920007, 0x10000000, 2));
        stage->mdlC[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, 0x40000001);
        Hu3DModelShadowMapSet(mdl);
    }
    Hu3DMotionTimeSet(stage->mdlC[0], 0.0f);
    Hu3DMotionTimeSet(stage->mdlC[1], Hu3DMotionMaxTimeGet(stage->mdlC[1]));
    Hu3DModelRotSet(stage->mdlC[1], 0.0f, 180.0f, 0.0f);
    for (i = 0; i < 2; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920008, 0x10000000, 2));
        stage->mdlD[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, 0x40000001);
        Hu3DMotionTimeSet(stage->mdlD[i], 0.0f);
    }
    Hu3DModelRotSet(stage->mdlD[1], 0.0f, 180.0f, 0.0f);
    for (i = 0; i < 12; i++) {
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x920003, 0x10000000, 2)) : Hu3DModelLink(stage->mdlA[0]);
        stage->mdlA[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 2677.5f * i);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
    }
    for (i = 0; i < 18; i++) {
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x920004, 0x10000000, 2)) : Hu3DModelLink(stage->mdlB[0]);
        stage->mdlB[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 1785.0f * (i - 1));
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x92001F, 0x10000000, 2));
    stage->mdl54 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 2);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 1);
    for (i = 0; i < 10; i++) {
        stage->mot[i] = Hu3DJointMotion(mdl, HuDataSelHeapReadNum(lbl_1_data_70[i], 0x10000000, 2));
    }
    Hu3DMotionSet(mdl, stage->mot[0]);
    Hu3DModelAttrSet(mdl, 0x40000001);
    stage->unk84 = -1;
}

void fn_1_2DD8(M768STAGE *stage)
{
    s32 i;

    for (i = 0; i < 18; i++) {
        Hu3DModelKill(stage->mdlB[i]);
    }
    for (i = 0; i < 12; i++) {
        Hu3DModelKill(stage->mdlA[i]);
    }
    for (i = 0; i < 2; i++) {
        Hu3DModelKill(stage->mdlD[i]);
    }
    for (i = 0; i < 2; i++) {
        Hu3DModelKill(stage->mdlC[i]);
    }
    Hu3DModelKill(stage->mdl48);
    Hu3DModelKill(stage->mdl4A);
    for (i = 0; i < 10; i++) {
        Hu3DMotionKill(stage->mot[i]);
    }
    Hu3DModelKill(stage->mdl54);
    memset(stage, 0, sizeof(M768STAGE));
}

void fn_1_2EE4(M768STAGE *stage)
{
    M768GAME *game = stage->game;
    M768PLAYER *player = &game->player[0];
    M768CAM *cam = &game->cam;
    M768SCENE *scene = &game->scene;
    s32 prev;
    s32 i;
    f32 t;
    f32 f;

    if (stage->unk84 < 0 && game->mode == 4 && player->flagB8 == 0 && player->flagB4 == 0) {
        stage->unk84 = fn_1_59C(0x70F);
        fn_1_3BE4(cam, 30, 20.0f, 0.95f, 95.0f);
    }
    prev = stage->dist;
    if (player->flagB8 != 0) {
        stage->speed = (0.1f + stage->speed > 8.0f) ? 8.0f : ((0.1f + stage->speed < 1.0f) ? 1.0f : 0.1f + stage->speed);
        stage->dist += (s32)stage->speed;
        if (prev < 1800 && stage->dist >= 1800) {
            fn_1_3BE4(cam, 30, 20.0f, 0.95f, 95.0f);
            if (stage->unk84 >= 0) {
                fn_1_5C4(stage->unk84);
                stage->unk84 = -1;
            }
            fn_1_59C(0x710);
        }
    } else if (player->flagB4 == 0) {
        stage->dist = game->frameMain;
        if (prev < 1800 && stage->dist >= 1800) {
            fn_1_3BE4(cam, 10, 10.0f, 0.95f, 90.0f);
            if (stage->unk84 >= 0) {
                fn_1_5C4(stage->unk84);
                stage->unk84 = -1;
            }
            fn_1_59C(0x710);
        }
    }
    stage->dist = (stage->dist > 1800) ? 1800 : ((stage->dist < 0) ? 0 : stage->dist);
    t = stage->dist / 1800.0f;
    t = 1.0f - ((t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t));
    stage->scrollZ = 578.0f - 25740.0f * t;
    Hu3DModelPosSet(stage->mdl48, 0.0f, 0.0f, stage->scrollZ);
    Hu3DModelPosSet(stage->mdl4A, 0.0f, 0.0f, stage->scrollZ);
    Hu3DModelPosSet(stage->mdlC[0], 0.0f, 0.0f, stage->scrollZ);
    Hu3DModelPosSet(stage->mdlC[1], 0.0f, 0.0f, 24567.5f + stage->ofs50 + stage->scrollZ);
    for (i = 0; i < 12; i++) {
        Hu3DModelPosSet(stage->mdlA[i], 0.0f, 0.0f, 2677.5f * i + stage->scrollZ);
    }
    for (i = 0; i < 18; i++) {
        Hu3DModelPosSet(stage->mdlB[i], 0.0f, 0.0f, 1785.0f * (i - 1) + stage->scrollZ);
    }
    t = ((stage->dist + 2) % 150) / 150.0f;
    Hu3DMotionTimeSet(scene->mdlA, t * Hu3DMotionMaxTimeGet(scene->mdlA));
    Hu3DModelPosSetV(stage->mdl54, &stage->pos6C);
}

void fn_1_3488(M768CAM *cam, M768GAME *game)
{
    memset(cam, 0, sizeof(M768CAM));
    cam->game = game;
    cam->cameraBit = 1;
    fn_1_35DC(cam, cam->cameraBit);
    {
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec *p = &up;

        cam->up = *p;
    }
    cam->posBase = lbl_1_data_98;
    cam->pos = cam->posBase;
    cam->targetBase = lbl_1_data_A4;
    cam->target = cam->targetBase;
    cam->follow = 0.4f;
    cam->unk8 = 0;
    cam->unk7C = 0.0f;
    cam->unk80 = 0.0f;
    cam->unk84 = 0;
    cam->unk88 = 0;
}

void fn_1_35DC(M768CAM *cam, s32 bit)
{
    Hu3DCameraCreate(bit);
    Hu3DCameraPerspectiveSet(bit, 55.0f, 20.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(bit, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(bit, 0, 0, 640, 480);
}

void fn_1_36AC(M768CAM *cam)
{
    memset(cam, 0, sizeof(M768CAM));
}

void fn_1_36DC(M768CAM *cam)
{
    M768GAME *game = cam->game;
    M768SCENE *scene = &game->scene;
    Vec vDelta;
    Vec vOut;
    Vec vOut2;
    Vec vTarget;
    Vec vPos;
    f32 dist;

    fn_1_3A38(cam);
    switch (cam->unk8) {
    case 0:
        cam->pos = lbl_1_data_98;
        cam->target = lbl_1_data_A4;
        cam->follow = 0.2f;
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

void fn_1_3A38(M768CAM *cam)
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

#pragma dont_inline on
void fn_1_3BE4(M768CAM *cam, s32 time, f32 x, f32 y, f32 z)
{
    cam->shakeType = 1;
    cam->shakeTime = time;
    cam->shakeAmp.x = x;
    cam->shakeAmp.y = y;
    cam->shakeAmp.z = z;
    cam->shakePhase = 90.0f;
}
#pragma dont_inline reset

#define M768DBG_PRINT_BLOCK(px, py) \
    print8((px), (py), 1.5f, lbl_1_data_B4, p0.x); \
    print8((px), (py) + 12, 1.5f, lbl_1_data_BA, p0.y); \
    print8((px), (py) + 24, 1.5f, lbl_1_data_C0, p0.z); \
    print8((px), (py) + 36, 1.5f, lbl_1_data_C6, t0.x); \
    print8((px), (py) + 48, 1.5f, lbl_1_data_CC, t0.y); \
    print8((px), (py) + 60, 1.5f, lbl_1_data_D2, t0.z); \
    print8((px), (py) + 72, 1.5f, lbl_1_data_D8, lbl_1_data_B0)

/* Debug free camera: pad drives the camera pos/target and FOV, then prints the values. */
void fn_1_3C10(M768CAM *cam)
{
    M768GAME *game = cam->game;
    Mtx rotY;
    Mtx rotX;
    Vec diff;
    Vec base = cam->targetBase;
    Vec p0;
    Vec t0;
    f32 dist;
    f32 dx;
    f32 dy;
    f32 dz;
    f32 scale;

    PSVECSubtract(&cam->posBase, &cam->targetBase, &diff);
    dist = PSVECMag(&diff);
    if ((HuPadBtn[0] & 0x4000) && !(HuPadBtn[0] & 0x2000)) {
        dx = HuPadSubStkX[0] / 44.0f;
        dy = HuPadSubStkY[0] / 44.0f;
        dz = HuPadStkY[0] / 56.0f;
        dx *= 50.0f;
        dy *= 50.0f;
        dz *= -50.0f;
        cam->pos.x += dx;
        cam->pos.y += dy;
        cam->pos.z += dz;
        cam->target.x += dx;
        cam->target.y += dy;
        cam->target.z += dz;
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
        dx = (M768ABS(dx) < 0.1f) ? 0.0f : dx;
        dy = (M768ABS(dy) < 0.1f) ? 0.0f : dy;
        PSMTXRotRad(rotY, 'Y', 0.05f * dx);
        PSMTXRotRad(rotX, 'X', 0.05f * dy);
        PSMTXMultVec(rotY, &diff, &diff);
        PSMTXMultVec(rotX, &diff, &diff);
        PSVECAdd(&diff, &base, &base);
        cam->pos = base;
        cam->posBase = cam->pos;
        cam->targetBase = cam->target;
        if (HuPadBtn[0] & 0x800) {
            lbl_1_data_B0 = (0.2f + lbl_1_data_B0 > 90.0f) ? 90.0f
                : ((0.2f + lbl_1_data_B0 < 0.0f) ? 0.0f : 0.2f + lbl_1_data_B0);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_B0, 20.0f, 50000.0f, 1.2f);
        } else if (HuPadBtn[0] & 0x400) {
            lbl_1_data_B0 = (lbl_1_data_B0 - 0.2f > 90.0f) ? 90.0f
                : ((lbl_1_data_B0 - 0.2f < 0.0f) ? 0.0f : lbl_1_data_B0 - 0.2f);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_B0, 20.0f, 50000.0f, 1.2f);
        }
    }
    p0 = cam->posBase;
    t0 = cam->targetBase;
    base = game->player[0].pos;
    PSVECAdd(&p0, &base, &p0);
    PSVECAdd(&t0, &base, &t0);
    fontcolor = 0;
    M768DBG_PRINT_BLOCK(0x1BB, 0x150);
    fontcolor = 0;
    M768DBG_PRINT_BLOCK(0x1B5, 0x150);
    fontcolor = 0;
    M768DBG_PRINT_BLOCK(0x1B8, 0x152);
    fontcolor = 0;
    M768DBG_PRINT_BLOCK(0x1B8, 0x14E);
    fontcolor = 7;
    M768DBG_PRINT_BLOCK(0x1B8, 0x150);
}

void fn_1_4A50(M768PLAYER *player, s16 no, M768GAME *gameArg)
{
    M768GAME *game = gameArg;
    M768CAM *cam = &game->cam;
    OMOBJ *obj = NULL;
    HU3D_MODELID mdl;
    u16 i;

    memset(player, 0, sizeof(M768PLAYER));
    player->game = gameArg;
    player->no = no;
    player->grp = GwPlayerConf[player->no].grp;
    player->charNo = GwPlayerConf[player->no].charNo;
    obj = omAddObjEx(game->objman, 100, 1, 16, -1, NULL);
    player->obj = obj;
    player->height = CharModelHeightGet(player->charNo);
    player->active = 1;
    mdl = CharModelCreate(player->charNo, 2);
    player->mdl = mdl;
    obj->mdlId[0] = mdl;
    Hu3DModelShadowSet(mdl);
    CharModelStepSet(player->charNo, 0);
    CharEffectLayerSet(2);
    for (i = 0; i < 16; i++) {
        obj->mtnId[i] = CharMotionCreate(player->charNo, lbl_1_data_E0[i]);
        CharMotionSet(player->charNo, obj->mtnId[i]);
    }
    Hu3DModelAttrSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DMotionSet(mdl, obj->mtnId[0]);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DMotionShiftSet(mdl, player->obj->mtnId[0], 0.0f, 4.0f, 0);
    player->unk8E = player->unk8C = 0;
    player->unk90 = 1;
    {
        Vec pos = { 0.0f, 0.0f, -150.0f };
        Vec *p;

        pos.x = lbl_1_data_190[0].x;
        p = &pos;
        player->pos = *p;
    }
    {
        Vec rot = { 0.0f, 180.0f, 0.0f };
        Vec *p = &rot;

        player->rot = *p;
    }
    omSetTra(obj, player->pos.x, player->pos.y, player->pos.z);
    omSetRot(obj, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_120[player->charNo], 0x10000000, 2));
    player->mdlC4 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 0x40000002);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 2);
    Hu3DModelShadowSet(player->mdl);
    fn_1_85B8(&player->sub, player);
}

void fn_1_4E30(M768PLAYER *player)
{
    M768GAME *game = player->game;

    fn_1_8774(&player->sub);
    if (player->obj != 0) {
        CharModelKill(player->charNo);
        omDelObjEx(game->objman, player->obj);
        player->obj = NULL;
    }
    memset(player, 0, sizeof(M768PLAYER));
}

/* Per-frame player update: voice pan and volume, input, the finish choreography (states 0x50..0xA0), motion changes
 * and the coin popup that follows the player. */
s32 fn_1_4EA8(M768PLAYER *player)
{
    M768GAME *game = player->game;
    M768CAM *cam = &game->cam;
    M768SCENE *scene = &game->scene;
    M768STAGE *stage = &game->stage;
    M768INPUT *input = &player->sub;
    M768SCENESUB *sub = &scene->sub;
    Mtx mtx;
    Vec g;
    Vec dir;
    Vec screen;
    f32 len;
    f32 t;
    f32 s;
    s32 ret;
    s32 doRot;
    s32 skipHook;
    f32 pan;
    f32 vol;
    f32 shift;

    {
        Vec v = player->pos;
        Vec *p = &v;

        Hu3D3Dto2D(p, cam->cameraBit, &screen);
    }
    t = 2.0f * (screen.x / 576.0f - 0.5f);
    t = (t > 1.0f) ? 1.0f : ((t < -1.0f) ? -1.0f : t);
    pan = 64.0f + 16.0f * t;
    CharModelVoicePanSet(player->charNo, pan);
    t = screen.y / 480.0f;
    t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
    vol = 104.0f + 23.0f * t;
    CharModelVoiceVolSet(player->charNo, vol);
    ret = 0;
    if (player->flagB4 == 0 && player->flagB8 == 0) {
        fn_1_87A4(&player->sub);
    }
    doRot = 1;
    skipHook = 0;
    switch (player->state) {
        case 0:
            fn_1_72C8(player);
            break;
        case 0x50:
            Hu3DModelAttrSet(player->mdl, 1);
            break;
        case 0x64:
            if (fn_1_7958(player) != 0) {
                player->state = 0xA0;
                player->cnt = 0;
            }
            break;
        case 0x78:
            if (sub->state >= 0x28) {
                PSVECSubtract(&sub->pos, &player->pos, &dir);
                dir.y = 0.0f;
                len = PSVECMag(&dir);
                if (len) {
                    PSVECNormalize(&dir, &dir);
                } else {
                    dir.z = 1.0f;
                }
                if (fn_1_82DC(player, &dir, 0.9f) != 0 && len <= 120.0f) {
                    player->unk8E = 0;
                    player->unk90 = 1;
                    player->state++;
                    player->cnt = 0;
                } else if (len > 120.0f) {
                    player->unk8E = 2;
                    player->unk90 = 1;
                    PSVECScale(&dir, &dir, 20.0f);
                    PSVECAdd(&player->pos, &dir, &player->pos);
                }
            }
            break;
        case 0x79:
            player->unk8E = 10;
            player->unk90 = 0;
            if (player->cnt == 25) {
                player->flagBC = 1;
            } else if (player->cnt >= 30) {
                player->unk8E = 11;
                player->unk90 = 1;
                player->state++;
                player->cnt = 0;
            }
            break;
        case 0x7A:
            if (player->cnt >= 30) {
                player->state++;
                player->cnt = 0;
            }
            break;
        case 0x7B:
            {
                Vec goal = { 0.0f, 0.0f, -550.0f };
                Vec *p = &goal;

                g = *p;
            }
            PSVECSubtract(&g, &player->pos, &dir);
            dir.y = 0.0f;
            len = PSVECMag(&dir);
            if (len < 20.0f) {
                player->state++;
                player->cnt = 0;
            } else {
                PSVECNormalize(&dir, &dir);
                fn_1_82DC(player, &dir, 0.94f);
                player->unk8E = 13;
                player->unk90 = 1;
                PSVECScale(&dir, &dir, 12.0f);
                PSVECAdd(&player->pos, &dir, &player->pos);
            }
            break;
        case 0x7C:
            {
                Vec face = { 0.0f, 0.0f, -1.0f };
                Vec *p = &face;

                dir = *p;
            }
            if (fn_1_82DC(player, &dir, 0.9f) != 0) {
                player->unk8E = 11;
                player->unk90 = 1;
                player->state++;
                player->cnt = 0;
            } else {
                player->unk8E = 12;
                player->unk90 = 1;
            }
            break;
        case 0x7D:
            if (game->unk2E0 != 0) {
                player->state++;
                player->cnt = 0;
            }
            break;
        case 0x7E:
            {
                Vec goal = { 0.0f, 0.0f, -1250.0f };
                Vec *p = &goal;

                g = *p;
            }
            PSVECSubtract(&g, &player->pos, &dir);
            dir.y = 0.0f;
            len = PSVECMag(&dir);
            if (len < 20.0f) {
                player->unk8E = 14;
                player->unk90 = 0;
                player->state++;
                player->cnt = 0;
            } else {
                PSVECNormalize(&dir, &dir);
                fn_1_82DC(player, &dir, 0.94f);
                player->unk8E = 13;
                player->unk90 = 1;
                PSVECScale(&dir, &dir, 12.0f);
                PSVECAdd(&player->pos, &dir, &player->pos);
            }
            break;
        case 0x7F:
            if (player->cnt == 14) {
                player->unk8E = 0;
                player->unk90 = 1;
                player->flagBC = player->flagC0 = 0;
                sub->state = 0x64;
                fn_1_59C(0x709);
                player->state++;
                player->cnt = 0;
            }
            break;
        case 0x80:
            t = player->cnt / 45.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            sub->rot.z = 630.0f * t;
            {
                Vec goal = { 0.0f, 460.0f, -1600.0f };
                Vec *p = &goal;

                g = *p;
            }
            PSVECSubtract(&g, &sub->pos, &dir);
            len = PSVECMag(&dir);
            if (player->cnt > 60) {
                sub->pos = g;
                player->state++;
                player->cnt = 0;
            } else {
                PSVECNormalize(&dir, &dir);
                PSVECScale(&dir, &dir, 10.0f);
                PSVECAdd(&sub->pos, &dir, &sub->pos);
                if (player->cnt > 30) {
                    Vec up = { 0.0f, 0.0f, 1.0f };
                    Vec *p = &up;

                    dir = *p;
                    fn_1_BE4(sub->mdl, 1, &dir, 0.1f);
                }
                s = 0.25f + 0.75f * t;
                Hu3DModelScaleSet(sub->mdl, s, s, s);
            }
            break;
        case 0x81:
            t = player->cnt / 30.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            sub->pos.z = -1600.0f + -300.0f * t;
            {
                Vec face = { 0.0f, 0.0f, 1.0f };
                Vec *p = &face;

                dir = *p;
            }
            fn_1_82DC(player, &dir, 0.9f);
            if (player->cnt > 60) {
                player->unk8E = 7;
                player->unk90 = 0;
                player->state++;
                player->cnt = 0;
            }
            break;
        case 0x82:
            sub->rot.z = (sub->rot.z - 10.0f > 90.0f) ? 90.0f
                : ((sub->rot.z - 10.0f < -90.0f) ? -90.0f : sub->rot.z - 10.0f);
            if (player->cnt > 45) {
                fn_1_59C(0x70A);
                player->state++;
                player->cnt = 0;
            }
            break;
        case 0x83:
            t = player->cnt / 30.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            s = 1.0f - t;
            Hu3DModelScaleSet(sub->mdl, s, s, s);
            if (player->cnt > 45) {
                sub->state = 0;
                Hu3DModelAttrSet(stage->mdl4A, 0x40000004);
                Hu3DMotionSpeedSet(stage->mdl4A, 1.0f);
                fn_1_59C(0x70B);
                player->state++;
                player->cnt = 0;
            }
            break;
        case 0x84:
            if (player->cnt == 22) {
                fn_1_59C(0x707);
            } else if (player->cnt > 90) {
                if (player->charNo == 0) {
                    player->unk8C = player->unk8E = 1;
                    Hu3DModelAttrReset(player->mdl, 0x40000001);
                    Hu3DMotionSet(player->mdl, player->mot[player->unk8C]);
                    CharMotionSet(player->charNo, player->obj->mtnId[player->unk8C]);
                }
                player->state++;
                player->cnt = 0;
            }
            break;
        case 0x85:
            {
                Vec face = { 0.0f, 0.0f, -1.0f };
                Vec *p = &face;

                dir = *p;
            }
            fn_1_82DC(player, &dir, 0.9f);
            {
                Vec goal = { 0.0f, 0.0f, -4000.0f };
                Vec *p = &goal;

                g = *p;
            }
            PSVECSubtract(&g, &player->pos, &dir);
            dir.y = 0.0f;
            len = PSVECMag(&dir);
            if (len < 20.0f) {
                player->unk8E = 0;
                player->unk90 = 1;
                player->state = 0xA0;
                player->cnt = 0;
            } else {
                PSVECNormalize(&dir, &dir);
                player->unk8E = 2;
                player->unk90 = 1;
                PSVECScale(&dir, &dir, 12.0f);
                PSVECAdd(&player->pos, &dir, &player->pos);
            }
            break;
        case 0x8C:
            break;
        case 0xA0:
            break;
    }
    if (player->unk8C != player->unk8E) {
        if (Hu3DMotionShiftIDGet(player->mdl) < 0) {
            s32 attr;

            shift = 4.0f;

            player->unk8C = player->unk8E;
            Hu3DModelAttrReset(player->mdl, 0x40000001);
            if (player->unk90 != 0) {
                attr = 0x40000001;
            } else {
                attr = 0;
            }
            Hu3DMotionShiftSet(player->mdl, player->obj->mtnId[player->unk8C], 0.0f, shift, attr);
        }
    }
    if (player->flagBC != 0 && sub->state != 0 && sub->state != 0x78) {
        if (skipHook == 0) {
            Hu3DModelObjMtxGet(player->mdl, CharModelItemHookGet(player->charNo, 2, 0), mtx);
            g.x = mtx[0][3];
            g.y = mtx[1][3];
            g.z = mtx[2][3];
            PSVECSubtract(&g, &sub->pos, &dir);
            len = PSVECMag(&dir);
            if (player->flagC0 == 0 && len > 20.0f) {
                PSVECScale(&dir, &dir, 0.2f);
            } else if (player->flagC0 == 0) {
                player->flagC0 = 1;
                {
                    Vec down = { 0.0f, -1.0f, 0.0f };
                    Vec *p = &down;

                    dir = *p;
                }
                fn_1_BE4(sub->mdl, 1, &dir, 1.0f);
            }
            PSVECAdd(&sub->pos, &dir, &sub->pos);
            if (sub->pos.y <= 70.0f) {
                sub->pos.y = 70.0f;
            }
        }
        if (doRot != 0) {
            if (player->flagC0 != 0) {
                sub->rot.y = (180.0f + player->rot.y > 180.0f) ? 180.0f + player->rot.y - 360.0f
                    : ((180.0f + player->rot.y <= -180.0f) ? 360.0f + (180.0f + player->rot.y) : 180.0f + player->rot.y);
            } else {
                dir = (Vec){ 0.0f, -1.0f, 0.0f };
                t = (player->state >= 0x28 && player->state < 0x32) ? 0.4f : 0.1f;
                fn_1_BE4(sub->mdl, 1, &dir, t);
                sub->rot.y = fn_1_1760((180.0f + player->rot.y > 180.0f) ? 180.0f + player->rot.y - 360.0f
                    : ((180.0f + player->rot.y <= -180.0f) ? 360.0f + (180.0f + player->rot.y) : 180.0f + player->rot.y),
                    sub->rot.y, 0.9f);
            }
        }
    }
    player->pos.x = (player->pos.x > 400.0f) ? 400.0f : ((player->pos.x < -400.0f) ? -400.0f : player->pos.x);
    if (game->mode == 4) {
        player->pos.z = (player->pos.z > -150.0f) ? -150.0f : ((player->pos.z < -200.0f) ? -200.0f : player->pos.z);
    }
    omSetTra(player->obj, player->pos.x, player->pos.y, player->pos.z);
    omSetRot(player->obj, player->rot.x, player->rot.y, player->rot.z);
    player->cnt++;
    return ret;
}

#pragma dont_inline reset
#define M768HEADING(input) (180.0 * (atan2((input)->stickX, -(input)->stickY) / M_PI))

/* Older stick-driven player update (unreferenced): walks the player with the stick and snaps to the
 * reel in front, same step sequence as fn_1_72C8. */
void fn_1_63D4(M768PLAYER *player)
{
    M768GAME *game = player->game;
    M768INPUT *input = &player->sub;
    M768ITEM *item = &game->item;
    f32 mag2 = (f32)input->stickX * (f32)input->stickX + (f32)input->stickY * (f32)input->stickY;
    f32 ang;
    f32 sc;
    f32 dx;
    f32 sp;
    f32 dz;
    s16 sel;
    s32 i;
    s32 m0;
    s32 m1;
    s32 m2;
    s32 m3;
    Vec v;

    player->unkAC = 10.0f * (sqrtf(mag2) / 56.0f);
    ang = 0.0f;
    if (game->mode != 4) {
        player->unkAC = 0.0f;
        if (player->flagBC != 0) {
            m0 = 0xB;
        } else {
            m0 = 0;
        }
        player->unk8E = m0;
        player->unk90 = 1;
        return;
    }
    sel = -1;
    for (i = 0; i < 3; i++) {
        dx = player->pos.x - lbl_1_data_190[i].x;
        dz = player->pos.z - lbl_1_data_190[i].z;
        if (M768ABS(dx) < 100.0f && dz < 0.0f && dz > -180.0f) {
            sel = i;
        }
    }
    if (sel >= 0) {
        player->idx = sel;
    }
    switch (player->step) {
        case 0:
            if (player->flagBC != 0) {
                m1 = 0xB;
            } else {
                m1 = 0;
            }
            player->unk8E = m1;
            player->unk90 = 1;
            if (player->unkAC >= 0.001f) {
                if (player->unkAC > 6.0f) {
                    if (player->flagBC != 0) {
                        m2 = 0xD;
                    } else {
                        m2 = 2;
                    }
                    player->unk8E = m2;
                    player->unk90 = 1;
                } else {
                    if (player->flagBC != 0) {
                        m3 = 0xC;
                    } else {
                        m3 = 1;
                    }
                    player->unk8E = m3;
                    player->unk90 = 1;
                }
                ang = (M768HEADING(input) > 180.0f) ? (M768HEADING(input) - 360.0f)
                    : ((M768HEADING(input) <= -180.0f) ? (360.0f + M768HEADING(input)) : M768HEADING(input));
                player->unk88 = ang;
            } else if (sel >= 0) {
                if (item->state[player->idx] < 0x64 || item->state[player->idx] >= 0x78) {
                    player->step = 0x14;
                    player->timer = 0;
                }
            }
            if (sel >= 0 && item->state[player->idx] >= 0x28 && item->state[player->idx] < 0x3C && (input->btnDown & 0x100)
                && game->mode == 4) {
                player->step = 0x28;
                player->timer = 0;
            }
            player->unk84 = fn_1_1760(player->unk88, player->unk84, 0.4f);
            sp = 1.0f;
            v.x = sp * (player->unkAC * sin(M_PI * player->unk84 / 180.0));
            v.z = sp * (player->unkAC * cos(M_PI * player->unk84 / 180.0));
            player->pos.x += v.x;
            player->pos.z += v.z;
            player->rot.y = player->unk84;
            break;
        case 0x14:
            if (player->unkAC >= 0.001f || (item->state[player->idx] >= 0x64 && item->state[player->idx] < 0x78)) {
                player->unk88 = player->unk84 = player->rot.y;
                player->step = 0;
                player->timer = 0;
            } else {
                {
                    Vec f = { 0.0f, 0.0f, 1.0f };
                    Vec *pf = &f;

                    v = *pf;
                }
                if (fn_1_82DC(player, &v, 0.5f)) {
                    player->step++;
                    player->timer = 0;
                }
            }
            break;
        case 0x15:
            player->unk8E = player->unk8C = 9;
            player->unk90 = 0;
            Hu3DModelAttrReset(player->mdl, 0x40000001);
            Hu3DMotionShiftSet(player->mdl, player->obj->mtnId[player->unk8C], 0.0f, 15.0f, 0);
            Hu3DMotionTimeSet(player->mdl, 0.0f);
            Hu3DMotionSpeedSet(player->mdl, 0.0f);
            player->step++;
            player->timer = 0;
        case 0x16:
            if (player->unkAC >= 0.001f || (item->state[player->idx] >= 0x64 && item->state[player->idx] < 0x78)) {
                Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DMotionSpeedSet(player->mdl, 1.0f);
                player->unk88 = player->unk84 = player->rot.y;
                player->step = 0;
                player->timer = 0;
            } else {
                sp = sin(M_PI * (360.0f * ((player->timer % 120) / 120.0f)) / 180.0);
                sc = 0.97f + 0.03f * (0.5f * (1.0f + sp));
                Hu3DModelScaleSet(player->mdl, 1.0f, sc, 1.0f);
                if (sel >= 0) {
                    if (item->state[player->idx] >= 0x28 && item->state[player->idx] < 0x3C && (input->btnDown & 0x100)
                        && game->mode == 4) {
                        Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                        Hu3DMotionSpeedSet(player->mdl, 1.0f);
                        player->step = 0x28;
                        player->timer = 0;
                    }
                } else {
                    player->unk88 = player->unk84 = player->rot.y;
                    player->step = 0;
                    player->timer = 0;
                }
            }
            break;
        case 0x28:
            {
                Vec f = { 0.0f, 0.0f, 1.0f };
                Vec *pf = &f;

                v = *pf;
            }
            if (fn_1_82DC(player, &v, 0.5f)) {
                player->unk8E = 9;
                player->unk8C = 0;
                player->unk90 = 0;
                player->step++;
                player->timer = 0;
            }
            break;
        case 0x29:
            if (player->timer >= 15) {
                player->unk8E = 0;
                player->unk90 = 0;
                player->step++;
                player->timer = 0;
            } else if (player->timer == 7) {
                fn_1_AA88(&game->item, player->idx);
            }
            break;
        case 0x2A:
            if (player->unkAC >= 0.001f) {
                Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DMotionSpeedSet(player->mdl, 1.0f);
                player->unk88 = player->unk84 = player->rot.y;
                player->step = 0;
                player->timer = 0;
            } else if (item->state[player->idx] >= 0x50 && item->state[player->idx] < 0x64) {
                player->step = 0x14;
                player->timer = 0;
            } else if (item->state[player->idx] >= 0x64 && item->state[player->idx] < 0x78) {
                if (item->state[0] >= 0x64 && item->state[0] < 0x78 && item->state[1] >= 0x64 && item->state[1] < 0x78
                    && item->state[2] >= 0x64 && item->state[2] < 0x78) {
                    player->step = 0x3C;
                    player->timer = 0;
                } else {
                    player->step = 0x14;
                    player->timer = 0;
                }
            }
            break;
        case 0x3C:
            break;
    }
    player->timer++;
}
#pragma dont_inline on

/* Player update during the minigame: idle wobble, reel stop reaction, and walk to the prize. */
void fn_1_72C8(M768PLAYER *player)
{
    M768GAME *game = player->game;
    M768ITEM *item = &game->item;
    M768INPUT *input = &player->sub;
    Vec diff;
    Vec g;
    f32 sn;
    f32 sc;
    f32 len;
    s32 mot;

    if (game->mode != 4) {
        if (player->flagBC != 0) {
            mot = 0xB;
        } else {
            mot = 0;
        }
        player->unk8E = mot;
        player->unk90 = 1;
        return;
    }
    switch (player->step) {
        case 0:
            {
                Vec goal = { 0.0f, 0.0f, -150.0f };
                Vec *p;

                goal.x = lbl_1_data_190[player->idx].x;
                p = &goal;
                player->pos = *p;
            }
            {
                Vec r = { 0.0f, 0.0f, 0.0f };
                Vec *p = &r;

                player->rot = *p;
            }
            player->unk8E = player->unk8C = 9;
            player->unk90 = 0;
            Hu3DModelAttrReset(player->mdl, 0x40000001);
            Hu3DMotionShiftSet(player->mdl, player->obj->mtnId[player->unk8C], 0.0f, 15.0f, 0);
            Hu3DMotionTimeSet(player->mdl, 0.0f);
            Hu3DMotionSpeedSet(player->mdl, 0.0f);
            player->step++;
            player->timer = 0;
        case 1:
            sn = sin(M_PI * (360.0f * ((player->timer % 120) / 120.0f)) / 180.0);
            sc = 0.97f + 0.03f * (0.5f * (1.0f + sn));
            Hu3DModelScaleSet(player->mdl, 1.0f, sc, 1.0f);
            if (item->state[player->idx] >= 0x28 && item->state[player->idx] < 0x3C && (input->btnDown & 0x100) && game->mode == 4) {
                player->unk8E = 9;
                player->unk8C = 0;
                player->unk90 = 0;
                Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DMotionSpeedSet(player->mdl, 1.0f);
                player->step = 0x14;
                player->timer = 0;
            }
            break;
        case 0x14:
            if (player->timer >= 15) {
                player->unk8E = 0;
                player->unk90 = 0;
                player->step++;
                player->timer = 0;
            } else if (player->timer == 7) {
                fn_1_AA88(&game->item, player->idx);
                omVibrate(player->no, 30, 4, 4);
            }
            break;
        case 0x15:
            if (item->state[player->idx] >= 0x50 && item->state[player->idx] < 0x64) {
                player->step = 0;
                player->timer = 0;
            } else if (item->state[player->idx] >= 0x64 && item->state[player->idx] < 0x78) {
                player->idx++;
                if (player->idx >= 3) {
                    player->step = 0x3C;
                    player->timer = 0;
                } else {
                    player->step = 0x28;
                    player->timer = 0;
                }
            }
            break;
        case 0x28:
            {
                Vec goal = { 0.0f, 0.0f, -150.0f };
                Vec *p;

                goal.x = lbl_1_data_190[player->idx].x;
                p = &goal;
                g = *p;
            }
            PSVECSubtract(&g, &player->pos, &diff);
            diff.y = 0.0f;
            len = PSVECMag(&diff);
            if (len < 15.0f) {
                player->pos = g;
                player->step++;
                player->timer = 0;
            } else {
                fn_1_82DC(player, &diff, 0.5f);
                PSVECNormalize(&diff, &diff);
                PSVECScale(&diff, &diff, 10.0f);
                PSVECAdd(&player->pos, &diff, &player->pos);
                player->unk8E = 2;
                player->unk90 = 1;
            }
            break;
        case 0x29:
            {
                Vec f = { 0.0f, 0.0f, 1.0f };
                Vec *pf = &f;

                diff = *pf;
            }
            if (fn_1_82DC(player, &diff, 0.5f)) {
                player->step = 0;
                player->timer = 0;
            }
            break;
        case 0x3C:
            break;
    }
    player->timer++;
}

#pragma dont_inline reset

/* Player squash and bounce sequence after a hit; sets flagB4 once the flattened model is shown. */
s32 fn_1_7958(M768PLAYER *player)
{
    f32 t;
    f32 sx;
    f32 sy;

    switch (player->step) {
        case 0:
            omVibrate(player->no, 30, 20, 0);
            CharFXPlay(player->charNo, 0x204);
            player->unk8E = 0;
            player->unk90 = 1;
            Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
            player->step++;
            player->timer = 0;
        case 1:
            t = (f32)player->timer / 15.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            sx = 1.0f + 0.5f * t;
            sy = 0.05f + 0.95f * (1.0f - t);
            Hu3DModelScaleSet(player->mdl, sx, sy, sx);
            if (player->timer >= 15) {
                Hu3DMotionClusterSpeedSet(player->mdlC4, 0, 2.0f);
                Hu3DMotionClusterTimeSet(player->mdlC4, 0, 0.0f);
                Hu3DModelClusterAttrReset(player->mdlC4, 0, 0xC0000001);
                Hu3DModelClusterAttrSet(player->mdlC4, 0, 0xC0000002);
                Hu3DModelAttrReset(player->mdlC4, 1);
                Hu3DModelScaleSet(player->mdlC4, 0.0f, 1.0f, 0.0f);
                Hu3DModelScaleSet(player->mdl, 1.05f, 0.05f, 1.05f);
                Hu3DModelPosSet(player->mdlC4, player->pos.x, 10.0f + player->pos.y, player->pos.z);
                Hu3DModelRotSet(player->mdlC4, 0.0f, player->rot.y, 0.0f);
                player->flagB4 = 1;
                player->step++;
                player->timer = 0;
            }
            break;
        case 2:
            t = (f32)player->timer / 4.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            Hu3DModelScaleSet(player->mdlC4, t, 1.0f, t);
            t = (f32)player->timer / 8.0f;
            t = 1.0f - ((t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t));
            Hu3DModelScaleSet(player->mdl, 1.05f * t, 0.05f, 1.05f * t);
            if (player->pos.x < -520.0f) {
                player->pos.x += 10.0f;
            }
            if (player->pos.x > 520.0f) {
                player->pos.x -= 10.0f;
            }
            if (player->pos.z < -520.0f) {
                player->pos.z += 10.0f;
            }
            if (player->pos.z > 520.0f) {
                player->pos.z -= 10.0f;
            }
            Hu3DModelPosSet(player->mdlC4, player->pos.x, 10.0f + player->pos.y, player->pos.z);
            if (player->timer >= 15) {
                Hu3DModelAttrSet(player->mdl, 1);
                Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                player->unkB0 = sqrtf(150.0f);
                player->step++;
                player->timer = 0;
            }
            break;
        case 3:
            break;
    }
    player->timer++;
    return 0;
}

/* World position to screen position (x/y in 640x480 pixels, z = view depth). */
void fn_1_8080(Vec *world, s16 cameraMask, Vec *out)
{
    Vec viewPosition;
    HU3D_CAMERA *camera;
    f32 halfViewWidth;
    f32 halfViewHeight;
    s16 cameraIndex;
    Mtx viewMatrix;

    for (cameraIndex = 0; cameraIndex < 16; cameraIndex++) {
        if (cameraMask & (1 << cameraIndex)) {
            break;
        }
    }
    camera = &Hu3DCamera[cameraIndex];
    C_MTXLookAt(viewMatrix, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(viewMatrix, world, &viewPosition);
    halfViewWidth = 1.2f * (viewPosition.z * (sin(M_PI * (camera->fov / 2) / 180.0) / cos(M_PI * (camera->fov / 2) / 180.0)));
    halfViewHeight = viewPosition.z * (sin(M_PI * (camera->fov / 2) / 180.0) / cos(M_PI * (camera->fov / 2) / 180.0));
    out->x = 288.0f + viewPosition.x * (288.0f / -halfViewWidth);
    out->y = 240.0f + viewPosition.y * (240.0f / halfViewHeight);
    out->z = -viewPosition.z;
}

/* Turns the player toward the direction (dir->x, dir->z). Returns 1 once it faces it. */
#pragma dont_inline on
s32 fn_1_82DC(M768PLAYER *player, Vec *dir, f32 t)
{
    s32 done = 0;
    Vec facing;
    Vec d;
    f32 dot;
    f32 ang;
    f32 angDeg;
    f32 heading;

    facing.x = sin(M_PI * player->rot.y / 180.0);
    facing.y = 0.0f;
    facing.z = cos(M_PI * player->rot.y / 180.0);
    d.x = dir->x;
    d.y = 0.0f;
    d.z = dir->z;
    if (d.x || d.z) {
        PSVECNormalize(&d, &d);
    } else {
        d.z = 1.0f;
    }
    dot = PSVECDotProduct(&facing, &d);
    ang = acos(dot);
    angDeg = 180.0 * (ang / M_PI);
    heading = 180.0 * (atan2(d.x, d.z) / M_PI);
    heading = (heading > 180.0f) ? (heading - 360.0f) : ((heading <= -180.0f) ? (360.0f + heading) : heading);
    if (((angDeg >= 0.0f) ? angDeg : -angDeg) > 3.0f) {
        player->unk8E = 1;
        player->unk90 = 1;
        player->rot.y = fn_1_1760(heading, player->rot.y, t);
    } else {
        player->unk8E = 0;
        player->unk90 = 1;
        done = 1;
    }
    return done;
}
#pragma dont_inline reset

void fn_1_85B8(M768INPUT *input, M768PLAYER *playerArg)
{
    M768PLAYER *player = playerArg;

    memset(input, 0, sizeof(M768INPUT));
    input->player = playerArg;
    input->iscom = GwPlayerConf[player->no].iscom;
    input->level = (GwPlayerConf[player->no].dif == 3) ? 0 : ((GwPlayerConf[player->no].dif == 2) ? 1 : ((GwPlayerConf[player->no].dif == 1) ? 2 : 3));
    input->pad = GwPlayerConf[player->no].padNo;
    input->idx = 0;
    input->comWait = (input->level == 3) ? (frand() % 60 + 90) : ((input->level == 2) ? (frand() % 30 + 60) : ((input->level == 1) ? (frand() % 15 + 15) : 0));
}

void fn_1_8774(M768PLAYERSUB *sub)
{
    memset(sub, 0, sizeof(M768PLAYERSUB));
}

void fn_1_87A4(M768INPUT *input)
{
    M768PLAYER *player = input->player;
    M768GAME *game = player->game;
    M768SCENE *scene = &game->scene;
    M768ITEM *item = &game->item;
    M768SCENESUB *sub = &scene->sub;
    s16 slot;
    f32 tx, ty;
    f32 k;

    if (input->iscom == 0) {
        fn_1_8D44(input);
        return;
    }
    input->stickX = 0;
    input->stickY = 0;
    input->btnDown = 0;
    input->btn = 0;
    tx = ty = 0.0f;
    if (game->mode == 4) {
        switch (input->state) {
        case 0:
            if (input->counter >= input->comWait) {
                input->comWait = 0;
                input->target = (input->idx == 0) ? 0 : ((input->idx == 1) ? 3 : 2);
                if (input->level == 3) {
                    input->target = frand() & 3;
                } else if (input->level == 2) {
                    if (frand() % 10000 > 2000) {
                        input->target = frand() & 3;
                    }
                } else if (input->level == 1) {
                    if (frand() % 10000 > 6000) {
                        input->target = frand() & 3;
                    }
                } else {
                    if (frand() % 10000 > 8000) {
                        input->target = frand() & 3;
                    }
                }
                input->state = 0x14;
                input->counter = 0;
            }
            break;
        case 0x14:
            slot = (item->pos[input->idx] / (lbl_1_data_1B4[input->idx] * 100 / 4)) % 4;
            if (slot == input->target) {
                input->btnDown |= 0x100;
            }
            if ((item->state[input->idx] >= 0x64 && item->state[input->idx] < 0x78)
                || (item->state[input->idx] >= 0x50 && item->state[input->idx] < 0x64)) {
                if (item->state[input->idx] >= 0x64 && item->state[input->idx] < 0x78) {
                    input->idx++;
                }
                if (input->idx >= 3) {
                    input->state = 0x28;
                    input->counter = 0;
                } else {
                    input->comWait = (input->level == 3) ? (frand() % 60 + 90) : ((input->level == 2) ? (frand() % 30 + 60) : ((input->level == 1) ? (frand() % 15 + 15) : 0));
                    input->state = 0;
                    input->counter = 0;
                }
            }
            break;
        case 0x28:
            break;
        }
        k = 0.2f;
        input->stickFX = input->stickFX + k * (tx - input->stickFX);
        input->stickFY = input->stickFY + k * (ty - input->stickFY);
        input->stickFX = (input->stickFX > 1.0f) ? 1.0f : ((input->stickFX < -1.0f) ? -1.0f : input->stickFX);
        input->stickFY = (input->stickFY > 1.0f) ? 1.0f : ((input->stickFY < -1.0f) ? -1.0f : input->stickFY);
        input->stickX = (s8)(56.0f * input->stickFX);
        input->stickY = (s8)(56.0f * -input->stickFY);
        input->counter++;
    }
}

void fn_1_8D44(M768INPUT *input)
{
    input->btn = HuPadBtn[input->pad];
    input->btnDown = HuPadBtnDown[input->pad];
    input->stickX = HuPadStkX[input->pad];
    input->stickX = (M768ABS(input->stickX) < 10) ? 0 : input->stickX;
    input->stickY = HuPadStkY[input->pad];
    input->stickY = (M768ABS(input->stickY) < 10) ? 0 : input->stickY;
}

void fn_1_8E48(s16 model, f32 alpha)
{
    HSF_MATERIAL *material = Hu3DData[model].hsf->material;
    s32 num = Hu3DData[model].hsf->materialNum;
    s32 i;

    for (i = 0; i < num; i++) {
        material->invAlpha = alpha;
        material++;
    }
}

void fn_1_8EC8(M768ITEM *item, M768GAME *gameArg)
{
    M768GAME *game = gameArg;
    HU3D_MODELID mdl;
    s32 i;

    memset(item, 0, sizeof(M768ITEM));
    item->game = gameArg;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x92000B, 0x10000000, 2));
    item->mdl2C = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920011, 0x10000000, 2));
    item->mdl40 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x92000E, 0x10000000, 2));
    item->mdl44 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920010, 0x10000000, 2));
    item->mdl42 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DMotionTimeSet(mdl, 0.0f);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    for (i = 0; i < 3; i++) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x92000C, 0x10000000, 2));
        item->mdlA[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x92000D, 0x10000000, 2));
        item->mdlB[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x92000F, 0x10000000, 2));
        item->mdlC[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrReset(mdl, 0x40000001);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x920012, 0x10000000, 2));
        item->mdlD[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, (i == 1) ? 180.0f : ((i == 0) ? -15.0f : 15.0f), 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelLayerSet(mdl, 1);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, 0x40000001);
        Hu3DModelAttrSet(mdl, 1);
        item->se[i] = -1;
    }
}

void fn_1_9610(M768ITEM *item)
{
    s32 i;

    for (i = 0; i < 3; i++) {
        Hu3DModelKill(item->mdlD[i]);
        Hu3DModelKill(item->mdlA[i]);
        Hu3DModelKill(item->mdlB[i]);
        Hu3DModelKill(item->mdlC[i]);
    }
    Hu3DModelKill(item->mdl42);
    Hu3DModelKill(item->mdl44);
    Hu3DModelKill(item->mdl40);
    Hu3DModelKill(item->mdl2C);
    memset(item, 0, sizeof(M768ITEM));
}

/* Slot machine work: 3 reels (mdlC) with hook models, driven by item->mode. */
void fn_1_96C4(M768ITEM *item)
{
    M768GAME *game = item->game;
    M768PLAYER *player = &game->player[0];
    M768CAM *cam = &game->cam;
    M768SCENE *scene = &game->scene;
    Mtx *dst;
    Mtx m;
    s32 i;
    f32 t;

    switch (item->mode) {
    case 0:
        Hu3DModelAttrSet(item->mdl2C, 1);
        Hu3DModelAttrSet(item->mdl40, 1);
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrSet(item->mdlA[i], 1);
            Hu3DModelAttrSet(item->mdlB[i], 1);
            Hu3DModelAttrSet(item->mdlC[i], 1);
        }
        item->mode++;
        item->unk8 = 0;
        break;
    case 1:
        break;
    case 0x14:
        Hu3DModelAttrReset(item->mdl2C, 1);
        Hu3DModelAttrReset(item->mdl40, 1);
        for (i = 0; i < 3; i++) {
            Hu3DModelAttrReset(item->mdlA[i], 1);
            Hu3DModelPosSet(item->mdlC[i], lbl_1_data_190[i].x, 3000.0f, lbl_1_data_190[i].z);
            Hu3DModelPosSet(item->mdlD[i], lbl_1_data_190[i].x, 0.0f, lbl_1_data_190[i].z);
            Hu3DModelAttrReset(item->mdlC[i], 1);
        }
        Hu3DMotionSpeedSet(item->mdl2C, 0.6f);
        Hu3DModelAttrReset(item->mdl44, 1);
        Hu3DMotionSpeedSet(item->mdl44, 0.6f);
        item->mode++;
        item->unk8 = 0;
        break;
    case 0x15:
        if (item->unk8 == 0x30) {
            omVibrate(player->no, 30, 7, 3);
            fn_1_3BE4(cam, 30, 20.0f, 0.95f, 95.0f);
        } else if (item->unk8 == 0x78) {
            Hu3DMotionSpeedSet(item->mdl40, 1.0f);
        }
        if (item->unk8 >= 0xB4) {
            Hu3DModelAttrSet(item->mdl44, 1);
            item->mode++;
            item->unk8 = 0;
        }
        break;
    case 0x16:
        t = item->unk8 / 30.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        for (i = 0; i < 3; i++) {
            Hu3DModelPosSet(item->mdlC[i], lbl_1_data_190[i].x, 3000.0f * (1.0f - t), lbl_1_data_190[i].z);
        }
        if (item->unk8 == 0x1C) {
            for (i = 0; i < 3; i++) {
                Hu3DModelAttrReset(item->mdlD[i], 1);
                Hu3DMotionSpeedSet(item->mdlD[i], 1.0f);
            }
        }
        if (item->unk8 >= 0x3C) {
            Hu3DModelAttrReset(item->mdl42, 1);
            item->mode++;
            item->unk8 = 0;
        }
        break;
    case 0x17:
        if (item->unk8 >= 0x1E) {
            for (i = 0; i < 3; i++) {
                Hu3DModelAttrSet(item->mdlD[i], 1);
            }
            item->mode = 0x28;
            item->unk8 = 0;
        }
        break;
    case 0x28:
        for (i = 0; i < 3; i++) {
            item->state[i] = 0x14;
        }
        item->mode++;
        item->unk8 = 0;
        break;
    case 0x29:
        break;
    case 0x3C:
        Hu3DModelAttrReset(item->mdl40, 0x40000001);
        Hu3DModelAttrSet(item->mdl42, 1);
        for (i = 0; i < 3; i++) {
            fn_1_CA2C(cam->cameraBit, &lbl_1_data_190[i], 1);
        }
        item->mode++;
        item->unk8 = 0;
        break;
    case 0x3D:
        t = item->unk8 / 30.0f;
        for (i = 0; i < 3; i++) {
            Hu3DModelRotSet(item->mdlC[i], 0.0f,
                (1080.0f * t > 180.0f) ? (1080.0f * t - 360.0f) : ((1080.0f * t <= -180.0f) ? (360.0f + 1080.0f * t) : (1080.0f * t)), 0.0f);
            Hu3DModelScaleSet(item->mdlC[i], 1.0f - t, 1.0f + t, 1.0f - t);
            if (item->se[i] >= 0) {
                fn_1_5C4(item->se[i]);
                item->se[i] = -1;
            }
        }
        if (item->unk8 >= 0x1E) {
            Hu3DModelAttrSet(item->mdl2C, 0x40000004);
            Hu3DMotionSpeedSet(item->mdl2C, 1.2f);
            item->mode++;
            item->unk8 = 0;
        }
        break;
    case 0x3E:
        if (item->unk8 >= 0x64) {
            Hu3DModelAttrSet(item->mdl2C, 1);
            Hu3DModelAttrSet(item->mdl40, 1);
            for (i = 0; i < 3; i++) {
                Hu3DModelAttrSet(item->mdlA[i], 1);
                Hu3DModelAttrSet(item->mdlC[i], 1);
            }
            item->mode++;
            item->unk8 = 0;
        }
        break;
    case 0x3F:
        item->mode = 0;
        item->unk8 = 0;
        break;
    }
    for (i = 0; i < 3; i++) {
        fn_1_9FA0(item, i);
    }
    for (i = 0; i < 3; i++) {
        Hu3DModelObjMtxGet(item->mdl2C, lbl_1_data_160[i], m);
        dst = &Hu3DData[item->mdlA[i]].mtx;
        PSMTXCopy(m, *dst);
        dst = &Hu3DData[item->mdlB[i]].mtx;
        PSMTXCopy(m, *dst);
    }
    item->unk8++;
}

/* One reel of the slot item. state: 0 idle, 0x14 spin up, 0x28 full speed, 0x3C slow down (stop button),
 * 0x50 miss (retry), 0x64.. hit effect. Hitting slot 3 on all three reels sets player->flagB8. */
void fn_1_9FA0(M768ITEM *item, s16 idx)
{
    M768GAME *game = item->game;
    M768PLAYER *player = &game->player[0];
    M768CAM *cam = &game->cam;
    M768SCENE *scene = &game->scene;
    s32 prevPos;
    s32 pos;
    s32 j;
    s32 num;
    f32 t;
    HSF_MATERIAL *material;
    s16 mdl;
    s16 slot;
    s32 j2;
    s32 num2;
    HSF_MATERIAL *material2;
    s16 mdl2;

    switch (item->state[idx]) {
    case 0:
        item->spd[idx] = 0.0f;
        item->timer[idx] = 0;
        break;
    case 0x14:
        if (item->se[idx] < 0) {
            item->se[idx] = fn_1_59C((idx == 0) ? 0x717 : ((idx == 1) ? 0x716 : 0x718));
        }
        item->spd[idx] += (0.02f + 0.1f * item->spd[idx]);
        item->spd[idx] = (item->spd[idx] > 1.0f) ? 1.0f : ((item->spd[idx] < 0.0f) ? 0.0f : item->spd[idx]);
        if (item->spd[idx] >= 1.0f) {
            item->state[idx] = 0x28;
            item->timer[idx] = 0;
        }
        break;
    case 0x28:
        item->spd[idx] = 1.0f;
        break;
    case 0x3C:
        if (item->se[idx] >= 0) {
            fn_1_5C4(item->se[idx]);
            item->se[idx] = -1;
        }
        item->spd[idx] -= 0.05f * item->spd[idx];
        item->spd[idx] = (item->spd[idx] > 1.0f) ? 1.0f : ((item->spd[idx] < 0.2f) ? 0.2f : item->spd[idx]);
        prevPos = item->pos[idx] % (lbl_1_data_1B4[idx] * 100 / 4);
        pos = item->pos[idx] + (s32)(100.0f * item->spd[idx]);
        pos = pos % (lbl_1_data_1B4[idx] * 100 / 4);
        if (item->spd[idx] <= 0.2f && pos < prevPos) {
            item->spd[idx] = 0.0f;
            slot = (item->pos[idx] / (lbl_1_data_1B4[idx] * 100 / 4)) % 4;
            if (slot == 3) {
                item->state[idx] = 0x64;
                item->timer[idx] = 0;
                fn_1_59C((idx == 0) ? 0x71D : ((idx == 1) ? 0x71C : 0x71E));
                if (idx >= 2) {
                    player->flagB8 = 1;
                }
            } else {
                fn_1_59C((idx == 0) ? 0x71A : ((idx == 1) ? 0x719 : 0x71B));
                item->state[idx] = 0x50;
                item->timer[idx] = 0;
            }
        }
        break;
    case 0x50:
        if (item->timer[idx] >= 0x1E) {
            if (game->mode == 4) {
                item->state[idx] = 0x14;
                item->timer[idx] = 0;
            } else {
                item->state[idx] = 0;
                item->timer[idx] = 0;
            }
        }
        break;
    case 0x64:
        Hu3DModelAttrReset(item->mdlB[idx], 1);
        Hu3DMotionSpeedSet(item->mdlB[idx], 0.1f);
        mdl = item->mdlB[idx];
        material = Hu3DData[mdl].hsf->material;
        num = Hu3DData[mdl].hsf->materialNum;
        for (j = 0; j < num; j++) {
            material->invAlpha = 1.0f;
            material++;
        }
        item->state[idx]++;
        item->timer[idx] = 0;
    case 0x65:
        Hu3DMotionSpeedSet(item->mdl40, 10.0f);
        t = item->timer[idx] / 30.0f;
        t = 1.0f - ((t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t));
        t = 0.5f + 0.5f * t;
        mdl2 = item->mdlB[idx];
        material2 = Hu3DData[mdl2].hsf->material;
        num2 = Hu3DData[mdl2].hsf->materialNum;
        for (j2 = 0; j2 < num2; j2++) {
            material2->invAlpha = t;
            material2++;
        }
        if (item->timer[idx] >= 30) {
            item->state[idx]++;
            item->timer[idx] = 0;
        }
        break;
    case 0x66:
        Hu3DMotionSpeedSet(item->mdl40, 10.0f);
        if (item->timer[idx] >= 0x5A) {
            Hu3DMotionSpeedSet(item->mdl40, 1.0f);
            item->state[idx]++;
            item->timer[idx] = 0;
        }
        break;
    case 0x67:
        break;
    }
    item->pos[idx] += (s32)(100.0f * item->spd[idx]);
    t = (item->pos[idx] % (lbl_1_data_1B4[idx] * 100)) / (f32)(lbl_1_data_1B4[idx] * 100);
    Hu3DMotionTimeSet(item->mdlA[idx], t * Hu3DMotionMaxTimeGet(item->mdlA[idx]));
    item->timer[idx]++;
}

void fn_1_AA88(M768ITEM *item, s16 idx)
{
    Hu3DMotionTimeSet(item->mdlC[idx], 0.0f);
    Hu3DMotionSpeedSet(item->mdlC[idx], 1.0f);
    if (item->state[idx] == 0x28) {
        item->state[idx] = 0x3C;
        item->timer[idx] = 0;
    }
}

void fn_1_AB3C(M768GAME *game)
{
    M768STAGE *stage = &game->stage;
    M768SCENE *scene = &game->scene;
    M768CAM *cam = &game->cam;
    M768PLAYER *player = &game->player[0];

    Hu3DMotionSet(stage->mdl54, stage->mot[0]);
    Hu3DModelRotSet(stage->mdl54, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(stage->mdl54, 1);
    {
        Vec v = { 0.0f, 0.0f, -26807.5f };
        Vec *p = &v;

        stage->pos6C = *p;
    }
    Hu3DMotionTimeSet(stage->mdlC[0], Hu3DMotionMaxTimeGet(stage->mdlC[0]));
    Hu3DMotionTimeSet(stage->mdl4A, 0.0f);
    Hu3DMotionTimeSet(scene->mdlC[0], Hu3DMotionMaxTimeGet(scene->mdlC[0]));
    Hu3DMotionTimeSet(stage->mdlC[1], Hu3DMotionMaxTimeGet(stage->mdlC[1]));
    {
        Vec v = { 0.0f, 205.0f, -26087.5f };
        Vec *p = &v;

        cam->pos = cam->posBase = cam->posSm = *p;
    }
    {
        Vec v = { 0.0f, 200.0f, -27237.5f };
        Vec *p = &v;

        cam->target = cam->targetBase = cam->targetSm = *p;
    }
    cam->follow = 40.0f;
    cam->unk8 = 1;
    {
        Vec v = { 0.0f, 0.0f, 1000.0f };
        Vec *p = &v;

        player->pos = *p;
    }
    player->rot.y = 180.0f;
    player->state = 0x8C;
    Hu3DModelAttrSet(player->mdl, 1);
    Hu3DShadowPosSet(&lbl_1_data_1C0, &lbl_1_data_1D8, &lbl_1_data_1CC);
    Hu3DModelShadowSet(stage->mdl54);
    game->step = 0;
    game->cnt = 0;
    if (game->se[2] < 0) {
        game->se[2] = fn_1_59C(0x713);
    }
}

/* Intro cutscene (steps 0..20). Returns 1 once the player may start. */
s32 fn_1_ADDC(M768GAME *game)
{
    M768STAGE *stage = &game->stage;
    M768SCENE *scene = &game->scene;
    M768CAM *cam = &game->cam;
    M768PLAYER *player = &game->player[0];
    M768SCENESUB *sub = &scene->sub;
    Vec diff;
    Vec g;
    f32 len;

    switch (game->step) {
    case 0:
        if (game->cnt > 0x3C) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[4], 0.0f, 4.0f, 0);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (game->cnt == 10) {
            fn_1_59C(0x34F);
        } else if (game->cnt == 0x2F) {
            Hu3DMotionSpeedSet(stage->mdl4A, 1.0f);
            fn_1_59C(0x706);
        } else if (game->cnt == 0x43) {
            fn_1_3BE4(cam, 30, 20.0f, 0.95f, 95.0f);
        } else if (game->cnt == 0x5A) {
            fn_1_59C(0x708);
        }
        if (game->cnt == 0x8C) {
            Hu3DModelAttrSet(stage->mdl54, 0x40000004);
            {
                Vec v = { 0.0f, 205.0f, -24087.5f };
                Vec *p = &v;

                cam->pos = *p;
            }
            {
                Vec v = { 0.0f, 200.0f, -27237.5f };
                Vec *p = &v;

                cam->target = *p;
            }
            cam->follow = 360.0f;
            cam->unk8 = 1;
        }
        if (game->cnt == 0xBB) {
            Hu3DModelAttrReset(stage->mdl54, 0x40000004);
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[3], 0.0f, 4.0f, 0);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (game->cnt == 10) {
            fn_1_59C(0x34D);
        } else if (game->cnt > 0x32) {
            WipeColorSet(0, 0, 0);
            WipeCreate(2, 0, 60);
            game->step = 10;
            game->cnt = 0;
        }
        break;
    case 10:
        if (WipeCheckEnd() == 0) {
            WipeCreate(1, 5, 60);
            {
                Vec v = { 0.0f, 1120.0f, 1366.0f };
                Vec *p = &v;

                cam->pos = cam->posBase = cam->posSm = *p;
            }
            {
                Vec v = { 0.0f, 387.0f, 495.0f };
                Vec *p = &v;

                cam->target = cam->targetBase = cam->targetSm = *p;
            }
            Hu3DModelAttrSet(stage->mdl54, 1);
            Hu3DMotionTimeSet(stage->mdlC[0], 0.0f);
            Hu3DShadowPosSet(&lbl_1_data_1E4, &lbl_1_data_1FC, &lbl_1_data_1F0);
            Hu3DModelShadowReset(stage->mdl54);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 11:
        if (WipeCheckEnd() == 0) {
            WipeColorSet(0, 0, 0);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 12:
        if (game->cnt > 0x14) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 13:
        {
            Vec v = { 0.0f, 1120.0f, 1366.0f };
            Vec *p = &v;

            cam->pos = *p;
        }
        {
            Vec v = { 0.0f, 387.0f, 495.0f };
            Vec *p = &v;

            cam->target = *p;
        }
        cam->follow = 30.0f;
        cam->unk8 = 1;
        {
            Vec v = { 0.0f, 0.0f, 1000.0f };
            Vec *p = &v;

            player->pos = *p;
        }
        player->rot.y = 180.0f;
        Hu3DModelAttrReset(player->mdl, 1);
        game->step++;
        game->cnt = 0;
        break;
    case 14:
        if (game->cnt > 0x2D) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 15:
        Hu3DModelAttrSet(stage->mdlC[1], 0x40000004);
        Hu3DMotionSpeedSet(stage->mdlC[1], 0.5f);
        fn_1_59C(0x70C);
        game->step++;
        game->cnt = 0;
        break;
    case 16:
        if (game->cnt < 0x1E) {
            stage->ofs50 += 10.0f;
            if (game->cnt == 0xF) {
                Hu3DModelAttrSet(scene->mdlC[0], 0x40000004);
                Hu3DMotionSpeedSet(scene->mdlC[0], 1.0f);
            }
        } else if (game->cnt > 0x28) {
            {
                Vec v = { 0.0f, 300.0f, 1315.0f };
                Vec *p = &v;

                cam->pos = *p;
            }
            {
                Vec v = { 0.0f, 450.0f, 178.0f };
                Vec *p = &v;

                cam->target = *p;
            }
            cam->follow = 30.0f;
            cam->unk8 = 1;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 17:
        if (game->cnt == 10) {
            fn_1_59C(0x721);
        }
        if (game->cnt > 0x3C) {
            game->item.mode = 0x14;
            game->item.unk8 = 0;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 18:
        if (game->cnt == 10) {
            fn_1_59C(0x714);
        } else if (game->cnt == 0xF0) {
            player->unk8E = 5;
            player->unk90 = 0;
        } else if (game->cnt > 0x10E) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 19:
        {
            Vec goal = { 0.0f, 0.0f, -150.0f };
            Vec *p;

            goal.x = lbl_1_data_190[0].x;
            p = &goal;
            g = *p;
        }
        PSVECSubtract(&g, &player->pos, &diff);
        diff.y = 0.0f;
        len = PSVECMag(&diff);
        if (len < 15.0f) {
            player->pos = g;
            {
                Vec f = { 0.0f, 0.0f, 1.0f };
                Vec *pf = &f;

                diff = *pf;
            }
            if (fn_1_82DC(player, &diff, 0.5f)) {
                game->step++;
                game->cnt = 0;
            }
        } else {
            fn_1_82DC(player, &diff, 0.5f);
            PSVECNormalize(&diff, &diff);
            PSVECScale(&diff, &diff, 10.0f);
            PSVECAdd(&player->pos, &diff, &player->pos);
            player->unk8E = 2;
            player->unk90 = 1;
        }
        if (game->cnt == 0x14) {
            {
                Vec v = { 0.0f, 480.0f, 1350.0f };
                Vec *p = &v;

                cam->pos = *p;
            }
            {
                Vec v = { 0.0f, 480.0f, -100.0f };
                Vec *p = &v;

                cam->target = *p;
            }
            cam->follow = 30.0f;
            cam->unk8 = 1;
        }
        break;
    case 20:
        if (game->cnt > 0x14) {
            player->unk8E = 0;
            player->unk90 = 1;
            player->unk84 = player->unk88 = player->rot.y;
            Hu3DModelAttrReset(scene->mdlC[0], 0x40000004);
            Hu3DModelAttrReset(stage->mdlC[1], 0x40000004);
            Hu3DMotionSpeedSet(scene->mdlC[0], 0.0f);
            Hu3DMotionSpeedSet(stage->mdlC[1], 0.0f);
            game->step = 0;
            game->cnt = 0;
            return 1;
        }
        break;
    }
    if (game->step >= 14 && game->step <= 17) {
        if (player->pos.z > -150.0f) {
            player->unk8E = 2;
            player->unk90 = 1;
            player->pos.z -= 10.0f;
        } else {
            player->unk8E = 0;
            player->unk90 = 1;
            player->pos.z = -150.0f;
        }
    }
    game->cnt++;
    return 0;
}

void fn_1_B8A8(M768GAME *game)
{
    M768STAGE *stage = &game->stage;
    M768SCENE *scene = &game->scene;
    M768CAM *cam = &game->cam;

    fn_1_C83C(game);
    game->step = 0;
    game->cnt = 0;
}

s32 fn_1_B900(M768GAME *game)
{
    M768PLAYER *player = &game->player[0];

    if (player->flagB8 != 0) {
        return fn_1_B954(game);
    }
    return fn_1_C140(game);
}

/* Success ending cutscene (player flagB8 != 0). Returns 1 when it is over. */
s32 fn_1_B954(M768GAME *game)
{
    M768STAGE *stage = &game->stage;
    M768SCENE *scene = &game->scene;
    M768ITEM *item = &game->item;
    M768SCENESUB *sub = &scene->sub;
    M768CAM *cam = &game->cam;
    M768PLAYER *player = &game->player[0];
    f32 t;

    switch (game->step) {
    case 0:
        if (stage->dist >= 0x708) {
            {
                Vec v = { 0.0f, 1170.0f, 635.0f };
                Vec *p = &v;

                cam->pos = *p;
            }
            {
                Vec v = { 0.0f, 965.0f, -250.0f };
                Vec *p = &v;

                cam->target = *p;
            }
            cam->follow = 30.0f;
            cam->unk8 = 1;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (game->cnt == 0x1E) {
            Hu3DMotionSpeedSet(item->mdl42, 1.0f);
            fn_1_59C(0x71F);
        } else if (game->cnt >= 0x32) {
            sub->state = 0x14;
            sub->timer = 0;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (game->cnt >= 0x32) {
            Hu3DModelAttrSet(item->mdl42, 0x40000004);
            fn_1_59C(0x720);
            {
                Vec v = { 0.0f, 300.0f, 1315.0f };
                Vec *p = &v;

                cam->pos = *p;
            }
            {
                Vec v = { 0.0f, 450.0f, 178.0f };
                Vec *p = &v;

                cam->target = *p;
            }
            cam->follow = 30.0f;
            cam->unk8 = 1;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        if (game->cnt == 0x1E) {
            item->mode = 0x3C;
            item->unk8 = 0;
        } else if (game->cnt == 0x3C) {
            fn_1_59C(0x715);
        } else if (game->cnt >= 0x78) {
            player->cnt = 0;
            player->state = 0x78;
            player->timer = 0;
            player->step = 0;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
        if (item->mode >= 0 && item->mode < 0x14) {
            Hu3DMotionSpeedSet(scene->mdlC[1], 1.0f);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 5:
        if (game->cnt >= 0x14) {
            Hu3DMotionSpeedSet(stage->mdlC[0], 1.0f);
            fn_1_59C(0x70D);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 6:
        if (game->cnt == 0x1E) {
            fn_1_59C(0x70E);
        } else if (game->cnt == 0x28) {
            {
                Vec v = { 0.0f, 400.0f, 600.0f };
                Vec *p = &v;

                cam->pos = *p;
            }
            {
                Vec v = { 0.0f, 0.0f, -785.0f };
                Vec *p = &v;

                cam->target = *p;
            }
            cam->follow = 60.0f;
            cam->unk8 = 1;
            game->unk2E0 = 1;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 7:
        if (game->cnt > 10) {
            Vec v = { 0.0f, 2000.0f, 0.0f };
            Vec *p = &v;

            stage->pos6C = *p;
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[8], 0.0f, 4.0f, 0);
            Hu3DModelAttrReset(stage->mdl54, 1);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 8:
        stage->fall -= 0.75f;
        if (stage->pos6C.y >= 500.0f && stage->pos6C.y + stage->fall < 500.0f) {
            Hu3DModelShadowSet(stage->mdl54);
            Hu3DShadowTPLvlSet(0.1f);
        }
        if (stage->pos6C.y < 500.0f) {
            t = (stage->pos6C.y - 200.0f) / 300.0f;
            t = 1.0f - ((t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t));
            Hu3DShadowTPLvlSet(0.1f + 0.5f * t);
        }
        stage->pos6C.y += stage->fall;
        if (stage->pos6C.y <= 5.0f) {
            stage->pos6C.y = 5.0f;
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[9], 0.0f, 4.0f, 0);
            fn_1_3BE4(cam, 30, 20.0f, 0.95f, 95.0f);
            fn_1_CA2C(cam->cameraBit, &stage->pos6C, 0);
            fn_1_59C(0x34C);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 9:
        if (game->cnt > 30) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[0], 0.0f, 4.0f, 0x40000001);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 10:
        if (player->unk8E == 7) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[6], 0.0f, 4.0f, 0);
            fn_1_744(0x68);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 11:
        if (game->cnt >= 0xF0) {
            s32 no;

            if (game->se[2] >= 0) {
                fn_1_5C4(game->se[2]);
                game->se[2] = -1;
            }
            no = player->no;
            if (!_CheckFlag(0x10010)) {
                GwPlayer[no].mgCoinBonus = 10;
            }
            return 1;
        }
        break;
    }
    game->cnt++;
    return 0;
}

/* Failure ending cutscene (player flagB8 == 0). Returns 1 when it is over. */
s32 fn_1_C140(M768GAME *game)
{
    M768STAGE *stage = &game->stage;
    M768SCENE *scene = &game->scene;
    M768CAM *cam = &game->cam;
    M768PLAYER *player = &game->player[0];
    M768ITEM *item = &game->item;
    f32 t;

    switch (game->step) {
    case 0:
        item->mode = 0x3C;
        item->unk8 = 0;
        game->step++;
        game->cnt = 0;
    case 1:
        if (game->cnt >= 0x1E) {
            if (game->cnt == 0x1E) {
                fn_1_59C(0x715);
            }
            if (item->mode >= 0 && item->mode < 0x14) {
                Vec dir;

                PSVECSubtract(&cam->posBase, &cam->targetBase, &dir);
                PSVECNormalize(&dir, &dir);
                cam->target = player->pos;
                cam->target.y = 100.0f;
                PSVECScale(&dir, &dir, 800.0f);
                dir.y = 250.0f;
                PSVECAdd(&cam->target, &dir, &cam->pos);
                cam->follow = 120.0f;
                cam->unk8 = 1;
                game->step++;
                game->cnt = 0;
            }
        }
        break;
    case 2:
        if (game->cnt > 10) {
            Vec v = { 0.0f, 2000.0f, 0.0f };
            Vec *p;

            v.x = player->pos.x;
            v.z = player->pos.z;
            p = &v;
            stage->pos6C = *p;
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[8], 0.0f, 4.0f, 0);
            Hu3DModelAttrReset(stage->mdl54, 1);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        stage->fall -= 0.75f;
        if (stage->pos6C.y >= 150.0f && stage->pos6C.y + stage->fall < 150.0f) {
            player->state = 0x64;
            player->cnt = 0;
            player->step = 0;
            player->timer = 0;
        }
        if (stage->pos6C.y >= 500.0f && stage->pos6C.y + stage->fall < 500.0f) {
            Hu3DModelShadowSet(stage->mdl54);
            Hu3DShadowTPLvlSet(0.1f);
        }
        if (stage->pos6C.y < 500.0f) {
            t = (stage->pos6C.y - 200.0f) / 300.0f;
            t = 1.0f - ((t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t));
            Hu3DShadowTPLvlSet(0.1f + 0.5f * t);
        }
        stage->pos6C.y += stage->fall;
        if (stage->pos6C.y <= 15.0f) {
            stage->pos6C.y = 15.0f;
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[9], 0.0f, 4.0f, 0);
            fn_1_3BE4(cam, 30, 20.0f, 0.95f, 95.0f);
            fn_1_CA2C(cam->cameraBit, &stage->pos6C, 0);
            fn_1_59C(0x34C);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
        if (game->cnt > 30) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[0], 0.0f, 4.0f, 0x40000001);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 5:
        if (game->cnt > 60) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[5], 0.0f, 4.0f, 0);
            fn_1_744(0x69);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 6:
        if (game->cnt == 3) {
            fn_1_59C(0x34D);
        } else if (game->cnt >= 0xAF) {
            WipeCreate(2, 0x89, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 7:
        if (WipeCheckEnd() == 0) {
            s32 no;

            if (game->se[2] >= 0) {
                fn_1_5C4(game->se[2]);
                game->se[2] = -1;
            }
            no = player->no;
            if (!_CheckFlag(0x10010)) {
                GwPlayer[no].mgCoinBonus = 0;
            }
            MgSeqModeSet(MGSEQ_MODE_CLOSE);
            return 1;
        }
        break;
    }
    stage->pos6C.x = (stage->pos6C.x > 500.0f) ? 500.0f : ((stage->pos6C.x < -500.0f) ? -500.0f : stage->pos6C.x);
    stage->pos6C.z = (stage->pos6C.z > 500.0f) ? 500.0f : ((stage->pos6C.z < -500.0f) ? -500.0f : stage->pos6C.z);
    game->cnt++;
    return 0;
}

void fn_1_C83C(M768GAME *game)
{
    M768STAGE *stage = &game->stage;
    M768SCENE *scene = &game->scene;
    M768CAM *cam = &game->cam;
    M768PLAYER *player = &game->player[0];

    scene->state = 0;
    scene->timer = 0;
    player->state = 0x8C;
    player->cnt = 0;
    if (player->flagB8 == 0) {
        {
            Vec v = { 0.0f, 300.0f, 1315.0f };
            Vec *p = &v;

            cam->pos = *p;
        }
        {
            Vec v = { 0.0f, 450.0f, 178.0f };
            Vec *p = &v;

            cam->target = *p;
        }
        cam->follow = 30.0f;
        cam->unk8 = 1;
    }
    Hu3DModelAttrReset(player->mdl, 1);
}

void fn_1_C948(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_10[i] = -1;
    }
    lbl_1_bss_30 = 0;
}

void fn_1_C998(void)
{
    s32 i;

    if (lbl_1_bss_30 != 0) {
        HuMemDirectFree((void *)lbl_1_bss_30);
        lbl_1_bss_30 = 0;
    }
    for (i = 0; i < 16; i++) {
        lbl_1_bss_10[i] = -1;
    }
    lbl_1_bss_30 = 0;
}

/* Spawns two rings of 6 particles around pos. type 0 is the big burst, type 1 the small one. */
void fn_1_CA2C(s16 cameraBit, Vec *pos, s16 type)
{
    f32 speed;
    s16 i;

    if (type == 0) {
        speed = 4.5f;
        for (i = 0; i < 6; i++) {
            lbl_1_data_2B0.vel.x = speed * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            lbl_1_data_2B0.vel.y = 2.0f;
            lbl_1_data_2B0.vel.z = speed * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            fn_1_D0D8(cameraBit, pos->x, pos->y, pos->z, 100.0f, &lbl_1_data_2B0);
        }
        for (i = 0; i < 6; i++) {
            lbl_1_data_2B0.vel.x = speed * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            lbl_1_data_2B0.vel.y = 2.0f;
            lbl_1_data_2B0.vel.z = speed * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            fn_1_D0D8(cameraBit, pos->x, pos->y, pos->z, 90.0f, &lbl_1_data_2B0);
        }
    } else if (type == 1) {
        speed = 1.0f;
        for (i = 0; i < 6; i++) {
            lbl_1_data_2B0.vel.x = speed * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            lbl_1_data_2B0.vel.y = 2.0f;
            lbl_1_data_2B0.vel.z = speed * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            fn_1_D0D8(cameraBit, pos->x, pos->y, pos->z, 80.0f, &lbl_1_data_2B0);
        }
        for (i = 0; i < 6; i++) {
            lbl_1_data_2B0.vel.x = speed * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            lbl_1_data_2B0.vel.y = 2.5f;
            lbl_1_data_2B0.vel.z = speed * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            fn_1_D0D8(cameraBit, pos->x, pos->y, pos->z, 70.0f, &lbl_1_data_2B0);
        }
    }
}

s16 fn_1_D0D8(s16 cameraBit, f32 posX, f32 posY, f32 posZ, f32 scale, M768EFFPARAM *param)
{
    s16 cameraNo, bit;
    s16 id;

    fn_1_D380();
    id = -1;
    for (cameraNo = 0, bit = (1 << 0); cameraNo < 16; cameraNo++, bit <<= 1) {
        HU3D_PARTICLE_DATA *particleDataP;
        HU3D_PARTICLE *particleP;
        s16 nextId;
        HU3D_MODEL *modelP;
        M768EFFPARAM *effParam;
        s16 modelId;

        if (!(bit & cameraBit)) {
            continue;
        }
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        modelId = lbl_1_bss_10[cameraNo];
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

void fn_1_D380(void)
{
    ANIMDATA *anim = NULL;
    s16 cameraNo;
    HU3D_PARTICLE *particleP;

    for (cameraNo = 0; cameraNo < 16; cameraNo++) {
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        if (lbl_1_bss_10[cameraNo] != -1) {
            particleP = Hu3DData[lbl_1_bss_10[cameraNo]].hookData;
            if (particleP->anim) {
                anim = particleP->anim;
            }
        } else {
            if (!anim) {
                void *data = HuDataSelHeapReadNum(0x92002A, 0x10000000, 2);
                anim = HuSprAnimRead(data);
            }
            lbl_1_bss_10[cameraNo] = Hu3DParticleCreate(anim, 150);
            Hu3DModelLayerSet(lbl_1_bss_10[cameraNo], 1);
            Hu3DParticleHookSet(lbl_1_bss_10[cameraNo], fn_1_D814);
            Hu3DModelCameraSet(lbl_1_bss_10[cameraNo], (1 << cameraNo));
            if (!lbl_1_bss_30) {
                lbl_1_bss_30 = (u32)HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M768EFFPARAM), HU_MEMNUM_OVL);
            }
            Hu3DParticleBlendModeSet(lbl_1_bss_10[cameraNo], 0);
            {
                HU3D_PARTICLE_DATA *particleDataP;
                s16 j;

                particleP = Hu3DData[lbl_1_bss_10[cameraNo]].hookData;
                particleP->emitCnt = 0;
                particleP->work = (void *)lbl_1_bss_30;
                particleP->count = 1;
                for (particleDataP = particleP->data, j = 0; j < particleP->maxCnt; j++, particleDataP++) {
                    particleDataP->scale = 0;
                }
            }
        }
    }
}

void fn_1_D5EC(void)
{
    ANIMDATA *anim = NULL;
    s16 cameraNo;

    for (cameraNo = 0; cameraNo < 16; cameraNo++) {
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        if (lbl_1_bss_10[cameraNo] != -1) {
            continue;
        }
        if (!anim) {
            void *data = HuDataSelHeapReadNum(0x92002A, 0x10000000, 2);
            anim = HuSprAnimRead(data);
        }
        lbl_1_bss_10[cameraNo] = Hu3DParticleCreate(anim, 150);
        Hu3DModelLayerSet(lbl_1_bss_10[cameraNo], 1);
        Hu3DParticleHookSet(lbl_1_bss_10[cameraNo], fn_1_D814);
        Hu3DModelCameraSet(lbl_1_bss_10[cameraNo], (1 << cameraNo));
        if (!lbl_1_bss_30) {
            lbl_1_bss_30 = (u32)HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M768EFFPARAM), HU_MEMNUM_OVL);
        }
        Hu3DParticleBlendModeSet(lbl_1_bss_10[cameraNo], 0);
        {
            HU3D_PARTICLE *particleP = Hu3DData[lbl_1_bss_10[cameraNo]].hookData;
            HU3D_PARTICLE_DATA *particleDataP;
            s16 j;

            particleP->emitCnt = 0;
            particleP->work = (void *)lbl_1_bss_30;
            particleP->count = 1;
            for (particleDataP = particleP->data, j = 0; j < particleP->maxCnt; j++, particleDataP++) {
                particleDataP->scale = 0;
            }
        }
    }
}

void fn_1_D814(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    M768EFFPARAM *param = particleP->work;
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
        VECAdd(&particleDataP->vel, &particleDataP->pos, &particleDataP->pos);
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
