#define M767DLL_IMPL
#define HU3D_3DTO2D_UNDECLARED /* fn_1_5968 passes cameraBit unextended: the original called Hu3D3Dto2D with no prototype */
#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/frand.h"
#include "game/gamework.h"
#include "game/flag.h"
#include "game/hu3d.h"
#include "game/memory.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/wipe.h"
#include "game/window.h"

/* m767: solo minigame (one player work), 30 second timer. Sibling of m768 (same engine glue).
 * Work structs are guesses from field use. The game work lives in lbl_1_bss_0 and is 0x3C0 bytes. */

extern void *memset(void *dst, int val, u32 n);

struct M767Game_s;

/* Particle parameters, 0x38 bytes (same layout as the charman effect parameters). */
typedef struct M767EffParam_s {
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
} M767EFFPARAM; /* size 0x38 */


#define M767WRAP(x) (((x) > 180.0f) ? ((x) - 360.0f) : (((x) <= -180.0f) ? (360.0f + (x)) : (x)))
#define M767CLAMP(x, lo, hi) (((x) > (hi)) ? (hi) : (((x) < (lo)) ? (lo) : (x)))
#define M767ABS(x) (((x) >= 0) ? (x) : -(x))

/* Camera work (game->cam), 0xA4 bytes. */
typedef struct M767Cam_s {
    /* 0x00 */ struct M767Game_s *game;
    /* 0x04 */ s32 cameraBit;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec target;
    /* 0x24 */ Vec posBase;
    /* 0x30 */ Vec targetBase;
    /* 0x3C */ Vec posSm;
    /* 0x48 */ Vec targetSm;
    /* 0x54 */ Vec shakePos;
    /* 0x60 */ Vec shakeTarget;
    /* 0x6C */ Vec up;
    /* 0x78 */ f32 follow;
    /* 0x7C */ f32 unk7C;
    /* 0x80 */ f32 unk80;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ s32 unk88;
    /* 0x8C */ u16 shakeType;
    /* 0x8E */ u8 unk8E[2];
    /* 0x90 */ s32 shakeTime;
    /* 0x94 */ Vec shakeAmp;
    /* 0xA0 */ f32 shakePhase;
} M767CAM; /* size 0xA4 */

/* Input work (player->sub), 0x4C bytes. Human pad or COM brain. */
typedef struct M767Input_s {
    /* 0x00 */ struct M767Player_s *player;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s16 level; /* COM level: 0 = hardest .. 3 = easiest */
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s32 pad;
    /* 0x10 */ s16 state;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 timer;
    /* 0x18 */ u8 unk18[6];
    /* 0x1E */ s16 target; /* chosen item index */
    /* 0x20 */ s32 used[5]; /* items already tried */
    /* 0x34 */ f32 fx; /* smoothed stick */
    /* 0x38 */ f32 fy;
    /* 0x3C */ s32 stickX;
    /* 0x40 */ s32 stickY;
    /* 0x44 */ s32 btn;
    /* 0x48 */ s32 btnDown;
} M767INPUT; /* size 0x4C */

/* Player work (game->player[0]), 0xEC bytes. */
typedef struct M767Player_s {
    /* 0x00 */ struct M767Game_s *game;
    /* 0x04 */ u16 state;
    /* 0x06 */ u16 unk6;
    /* 0x08 */ s16 unk8;
    /* 0x0A */ s16 unkA;
    /* 0x0C */ s32 active;
    /* 0x10 */ s16 no;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 charNo;
    /* 0x18 */ s32 grp;
    /* 0x1C */ OMOBJ *obj;
    /* 0x20 */ s16 mdl;
    /* 0x22 */ s16 motion[17];
    /* 0x44 */ f32 height;
    /* 0x48 */ M767INPUT sub;
    /* 0x94 */ f32 unk94;
    /* 0x98 */ f32 unk98;
    /* 0x9C */ s16 unk9C;
    /* 0x9E */ s16 unk9E;
    /* 0xA0 */ s32 unkA0;
    /* 0xA4 */ Vec pos;
    /* 0xB0 */ Vec posPrev;
    /* 0xBC */ Vec rot;
    /* 0xC8 */ f32 speed;
    /* 0xCC */ f32 unkCC;
    /* 0xD0 */ s32 flagD0;
    /* 0xD4 */ s32 flagD4; /* selects the end check (fn_1_CFD8 or fn_1_D5E4) */
    /* 0xD8 */ s32 unkD8; /* set when the player holds the goal object */
    /* 0xDC */ s32 unkDC; /* set once the held object is attached */
    /* 0xE0 */ s16 mdlE0;
    /* 0xE2 */ u8 unkE2[2];
    /* 0xE4 */ struct M767Item_s *target; /* nearest item */
    /* 0xE8 */ s32 flagE8; /* set when an item pushed the player */
} M767PLAYER; /* size 0xEC */

/* Item work (scene->item[i]), 0x34 bytes. */
typedef struct M767Item_s {
    /* 0x00 */ struct M767Scene_s *scene;
    /* 0x04 */ u16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 id;
    /* 0x0A */ s16 mdlA;
    /* 0x0C */ u8 unkC[2];
    /* 0x0E */ s16 mdlB;
    /* 0x10 */ s16 mdlC;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ f32 unk2C;
    /* 0x30 */ s16 order;
    /* 0x32 */ u8 unk32[2];
} M767ITEM; /* size 0x34 */

/* Decoration sub work (scene->sub), 0x30 bytes. */
typedef struct M767SceneSub_s {
    /* 0x00 */ struct M767Scene_s *scene;
    /* 0x04 */ u16 state;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s16 unk8; /* mistakes/progress counter; 5 ends the game with flagD4 */
    /* 0x0A */ s16 mdlA;
    /* 0x0C */ s16 mdlB;
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s32 unk10;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ f32 unk2C;
} M767SCENESUB; /* size 0x30 */

/* Scene work (game->scene), 0x150 bytes. */
typedef struct M767Scene_s {
    /* 0x00 */ struct M767Game_s *game;
    /* 0x04 */ s16 state;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s32 timer;
    /* 0x0C */ s16 mdlA;
    /* 0x0E */ s16 mdlB;
    /* 0x10 */ u8 unk10[8];
    /* 0x18 */ s16 mdlC[2];
    /* 0x1C */ M767SCENESUB sub;
    /* 0x4C */ M767ITEM item[5];
} M767SCENE; /* size 0x150 */

/* Stage work (game->stage), 0x88 bytes. */
typedef struct M767Stage_s {
    /* 0x00 */ struct M767Game_s *game;
    /* 0x04 */ s32 dist; /* run distance, 1800 = goal */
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
    /* 0x78 */ f32 unk78;
    /* 0x7C */ s16 mdlD[2];
    /* 0x80 */ f32 scrollZ;
    /* 0x84 */ s32 unk84;
} M767STAGE; /* size 0x88 */

/* Game work (lbl_1_bss_0), 0x3C0 bytes. */
typedef struct M767Game_s {
    /* 0x00 */ OMOBJMAN *objman;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ s16 mode;
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s32 time;
    /* 0x10 */ s16 step;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 cnt;
    /* 0x18 */ s32 se[3];
    /* 0x24 */ s16 light;
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ M767PLAYER player[1];
    /* 0x114 */ M767SCENE scene;
    /* 0x264 */ M767STAGE stage;
    /* 0x2EC */ M767CAM cam;
    /* 0x390 */ Vec unk390;
    /* 0x39C */ s32 hold;
    /* 0x3A0 */ s32 frame;
    /* 0x3A4 */ s32 frameMain;
    /* 0x3A8 */ u8 unk3A8[0x14];
    /* 0x3BC */ s32 unk3BC;
    /* 0x3C0 */ u8 end[0];
} M767GAME; /* size 0x3C0 */

s32 fn_1_740(s16 bgm);
s32 fn_1_C724(M767GAME *game);
void fn_1_E8(s16 mode, s16 frame);
void fn_1_184(s16 mode, s16 frame);
void fn_1_1E4(s16 mode, s16 frame);
void fn_1_258(s16 mode, s16 frame);
void fn_1_2DC(s16 mode, s16 frame);
void fn_1_36C(s16 mode, s16 frame);
void fn_1_3C8(s16 mode, s16 frame);
void fn_1_450(s16 mode, s16 frame);
void fn_1_4A4(s16 mode, s16 frame);
void fn_1_548(s16 mode, s16 frame);
s32 fn_1_590(s32 se);
void fn_1_6F0(s32 stream, s32 time);
void fn_1_720(void);
void fn_1_968(M767GAME *game, OMOBJMAN *objman);
void fn_1_BF0(M767GAME *game);
s32 fn_1_C98(M767GAME *game, s32 arg);
void fn_1_ADD8(void);
void fn_1_AE28(void);
void fn_1_C484(M767GAME *game);
void fn_1_CF2C(M767GAME *game);
s32 fn_1_CF84(M767GAME *game);
void fn_1_3F58(M767CAM *cam, M767GAME *game);
void fn_1_417C(M767CAM *cam);
void fn_1_41AC(M767CAM *cam);
void fn_1_40AC(M767CAM *cam, s32 bit);
void fn_1_4508(M767CAM *cam);
void fn_1_46E0(M767CAM *cam);
void fn_1_58F0(M767PLAYER *player);
s32 fn_1_5968(M767PLAYER *player);
void fn_1_8CC0(M767INPUT *input);
void fn_1_7878(M767PLAYER *player);
s32 fn_1_7F18(M767PLAYER *player);
void fn_1_5520(M767PLAYER *player, s16 no, M767GAME *game);
void fn_1_8B78(M767INPUT *input, M767PLAYER *player);
void fn_1_8C90(M767INPUT *input);
void fn_1_9CD4(M767INPUT *input);
void fn_1_9DD8(s16 model, f32 alpha);
void fn_1_8640(Vec *world, s16 cameraMask, Vec *out);
void fn_1_46B4(M767CAM *cam, s32 time, f32 x, f32 y, f32 z);
void fn_1_30C8(M767STAGE *stage, M767GAME *game);
void fn_1_38A8(M767STAGE *stage);
void fn_1_39B4(M767STAGE *stage);
void fn_1_1B18(M767SCENE *scene, M767GAME *game);
void fn_1_1F4C(M767SCENE *scene);
s32 fn_1_1FEC(M767SCENE *scene);
void fn_1_2088(M767SCENESUB *sub, M767SCENE *scene);
void fn_1_22A8(M767SCENESUB *sub);
void fn_1_22F0(M767SCENESUB *sub);
void fn_1_9E68(M767ITEM *item, M767SCENE *scene, s16 id);
void fn_1_A1FC(M767ITEM *item);
void fn_1_A24C(M767ITEM *item);
void fn_1_1784(s16 model, s16 axis, Vec *dir, f32 t);
void fn_1_1148(Vec *out, Vec *v, Vec *dir);
void fn_1_11C4(Vec *pos, Vec *limit);
void fn_1_BD9C(void);
s32 fn_1_9638(M767INPUT *input, M767ITEM *item, f32 *outX, f32 *outZ);
void fn_1_AA70(M767ITEM *item);
s32 fn_1_889C(M767PLAYER *player, Vec *dir, f32 t);
void fn_1_7C0(s32 se, Vec *pos, s32 useVol, s32 usePan);
void fn_1_DD8(Quaternion *out, Vec *a, Vec *b);
void fn_1_12BC(Vec *pArg, Vec *a, Vec *b, Vec *out);
s32 fn_1_14A4(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags);
f32 fn_1_1668(f32 a, f32 b, f32 t);
void fn_1_AEBC(s16 cameraBit, Vec *pos, s16 type);
void fn_1_5B8(s32 se);
s32 fn_1_768(s16 jingle);
void fn_1_DD30(M767GAME *game);
s32 fn_1_CFD8(M767GAME *game);
s32 fn_1_D5E4(M767GAME *game);
s16 fn_1_B888(s16 cameraBit, f32 posX, f32 posY, f32 posZ, f32 scale, M767EFFPARAM *param);
void fn_1_BB30(void);
void fn_1_BFC4(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);


/* bss (declared in reverse). */
u32 lbl_1_bss_40;
s16 lbl_1_bss_20[16];
f32 lbl_1_bss_10[4];
s16 lbl_1_bss_8[4];
HUPROCESS *lbl_1_bss_4;
M767GAME *lbl_1_bss_0;

/* Data */
s32 lbl_1_data_0 = 1;
MGSEQPARAM lbl_1_data_4 = { 30, 0, fn_1_E8, fn_1_1E4, fn_1_258, fn_1_36C, fn_1_3C8, fn_1_450, fn_1_4A4, fn_1_548, fn_1_184 };
Vec lbl_1_data_30 = { 0.0f, -250.0f, 1000.0f };
Vec lbl_1_data_3C = { 0.0f, 0.0f, 0.0f };
GXColor lbl_1_data_48 = { 0xE5, 0x7F, 0x7F, 0xFF };
Vec lbl_1_data_4C = { 0.0f, 2000.0f, 100.0f };
Vec lbl_1_data_58 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_64 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_230 = { 0.0f, 1120.0f, 1366.0f };
Vec lbl_1_data_23C = { 0.0f, 387.0f, 495.0f };
f32 lbl_1_data_248 = 55.0f;
char lbl_1_data_24C[6] = "PX:%f";
char lbl_1_data_252[6] = "PY:%f";
char lbl_1_data_258[6] = "PZ:%f";
char lbl_1_data_25E[6] = "IX:%f";
char lbl_1_data_264[6] = "IY:%f";
char lbl_1_data_26A[6] = "IZ:%f";
char lbl_1_data_270[8] = "FOVY:%f";
u32 lbl_1_data_168[10] = { 0x91001B, 0x91001C, 0x91001D, 0x91001E, 0x91001F, 0x910020, 0x910021, 0x910022, 0x910023, 0x910024 };
u32 lbl_1_data_278[16] = { 0xB00000, 0xB00001, 0xB00002, 0xB00015, 0xB00016, 0xB00018, 0xB0001B, 0xB00006, 0xAA0031, 0xB00013, 0xAA002A,
    0xAA0063, 0xAA0064, 0xAA0065, 0xB00029, 0xAA0066 };
u32 lbl_1_data_2B8[16] = { 0x91000E, 0x91000F, 0x910010, 0x910011, 0x910012, 0x910013, 0x910014, 0x910015, 0x910016, 0x910017, 0x910018,
    0x910019, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
f32 lbl_1_data_4A4[3] = { -400.0f, 0.0f, 400.0f };
f32 lbl_1_data_4B0[2] = { -20.0f, 480.0f };
Vec lbl_1_data_4B8[5] = { { -400.0f, 0.0f, -200.0f }, { 0.0f, 0.0f, -200.0f }, { 400.0f, 0.0f, -200.0f }, { -200.0f, 0.0f, 300.0f },
    { 200.0f, 0.0f, 300.0f } };

/* Particle parameter template for the burst (fn_1_AEBC). */
M767EFFPARAM lbl_1_data_5C0 = { 0, { 0xE0, 0xE0, 0xE0, 0x7F }, { 0, 0, 0, 0x7F }, { 0.0f, 2.0f, 1.0f }, { 0.95f, 0.99f, 0.95f }, 0.0f, 0, 1.0f, -4.0f, 0.0f };

Vec lbl_1_data_5F8 = { 0.0f, 2000.0f, -25987.5f };
Vec lbl_1_data_604 = { 0.0f, 0.0f, -26087.5f };
Vec lbl_1_data_610 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_61C = { 0.0f, 2000.0f, 100.0f };
Vec lbl_1_data_628 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_634 = { 0.0f, 1.0f, 0.0f };

/*@HEAD_END*/
void ObjectSetup(void)
{
    lbl_1_bss_4 = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_4);
    MgSeqModeHookAdd(MGSEQ_MODE_START_END, fn_1_2DC);
}

void fn_1_E8(s16 mode, s16 frame)
{
    M767GAME *game;

    MgSeqModeChangeOff();
    game = lbl_1_bss_0 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M767GAME), HU_MEMNUM_OVL);
    memset(lbl_1_bss_0, 0, sizeof(M767GAME));
    fn_1_968(game, lbl_1_bss_4);
    game->mode = 0;
    game->step = 0;
    game->time = game->cnt = 0;
    fn_1_C484(game);
    MgSeqModeNext();
}

void fn_1_184(s16 mode, s16 frame)
{
    M767GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    fn_1_BF0(game);
    HuMemDirectFree(lbl_1_bss_0);
    lbl_1_bss_0 = NULL;
    MgSeqModeNext();
}

void fn_1_1E4(s16 mode, s16 frame)
{
    M767GAME *game = lbl_1_bss_0;
    M767SCENE *scene = &game->scene;

    MgSeqModeChangeOff();
    if (fn_1_C724(game) != 0) {
        lbl_1_bss_8[0] = 0;
        MgSeqModeNext();
    }
    game->mode = 1;
    fn_1_C98(game, 0);
}

void fn_1_258(s16 mode, s16 frame)
{
    M767GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOn();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] < 0) {
        game->se[1] = fn_1_740(0x42);
    }
    lbl_1_bss_8[0]++;
    game->mode = 2;
    fn_1_C98(game, 0);
}

void fn_1_2DC(s16 mode, s16 frame)
{
    s32 i;
    M767GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 3;
    for (i = 0; i < 1; i++) {
        M767PLAYER *player = &game->player[i];
        player->state = 0;
    }
    fn_1_C98(game, 0);
    lbl_1_data_0 = 1;
}

void fn_1_36C(s16 mode, s16 frame)
{
    M767GAME *game = lbl_1_bss_0;

    game->hold = 1;
    game->mode = 4;
    MgSeqModeChangeOff();
    if (fn_1_C98(game, 1) != 0) {
        MgSeqModeNext();
    }
}

void fn_1_3C8(s16 mode, s16 frame)
{
    M767GAME *game = lbl_1_bss_0;
    M767SCENE *scene = &game->scene;
    M767STAGE *stage = &game->stage;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    if (lbl_1_data_0 != 0) {
        lbl_1_data_0 = 0;
    }
    game->hold = 0;
    game->mode = 5;
    fn_1_C98(game, 0);
}

void fn_1_450(s16 mode, s16 frame)
{
    M767GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    fn_1_CF2C(game);
    game->mode = 6;
    fn_1_C98(game, 0);
}

void fn_1_4A4(s16 mode, s16 frame)
{
    M767GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOff();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] >= 0 && (GMesStatGet(gmesId) & 0x10)) {
        fn_1_6F0(game->se[1], 1000);
        game->se[1] = -1;
    }
    if (fn_1_CF84(game) != 0) {
        MgSeqModeNext();
    }
    game->mode = 7;
    fn_1_C98(game, 0);
}

void fn_1_548(s16 mode, s16 frame)
{
    M767GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 8;
    fn_1_C98(game, 0);
}

/* Audio wrappers. */
#pragma dont_inline on
s32 fn_1_590(s32 se)
{
    return HuAudFXPlay(se);
}

void fn_1_5B8(s32 se)
{
    HuAudFXStop(se);
}

void fn_1_5E0(s32 se, s32 speed)
{
    HuAudFXFadeOut(se, speed);
}

void fn_1_610(s32 se, s16 pan)
{
    HuAudFXPanning(se, pan);
}

void fn_1_640(s32 se, s16 vol)
{
    HuAudFXVolSet(se, vol);
}

void fn_1_670(Vec *pos, Vec *heading, f32 dist, f32 speed, f32 start, f32 front, f32 back)
{
    HuAudFXListnerSetEX(pos, heading, dist, speed, start, front, back);
}

s32 fn_1_6C8(s16 stream)
{
    return HuAudSStreamPlay(stream);
}

void fn_1_6F0(s32 stream, s32 time)
{
    HuAudSStreamFadeOut(stream, time);
}

void fn_1_720(void)
{
    HuAudAllStop();
}

s32 fn_1_740(s16 bgm)
{
    return HuAudBGMPlay(bgm);
}

s32 fn_1_768(s16 jingle)
{
    return HuAudJinglePlay(jingle);
}

s32 fn_1_790(s16 stream, s16 chan)
{
    return HuAudSStreamChanPlay(stream, chan);
}
#pragma dont_inline reset

void fn_1_968(M767GAME *game, OMOBJMAN *objman)
{
    Vec dirN;
    s32 i;
    M767SCENE *scene = &game->scene;

    memset(game, 0, sizeof(M767GAME));
    game->objman = objman;
    game->time = 1800;
    {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Vec *p = &v;

        game->unk390 = *p;
    }
    game->se[0] = -1;
    game->se[1] = -1;
    game->se[2] = -1;
    fn_1_3F58(&game->cam, game);
    {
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
    fn_1_30C8(&game->stage, game);
    fn_1_1B18(&game->scene, game);
    for (i = 0; i < 1; i++) {
        fn_1_5520(&game->player[i], i, game);
    }
    Hu3DBGColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    Hu3DNoSyncSet(1);
    Hu3DShadowCreate(55.0f, 20.0f, 50000.0f);
    Hu3DShadowTPLvlSet(0.6f);
    Hu3DShadowSizeSet(200);
    Hu3DShadowPosSet(&lbl_1_data_4C, &lbl_1_data_64, &lbl_1_data_58);
    fn_1_ADD8();
    fn_1_BD9C();
    CharEffectLayerSet(2);
}

void fn_1_BF0(M767GAME *game)
{
    s32 i;

    fn_1_AE28();
    Hu3DGLightKill(game->light);
    for (i = 0; i < 1; i++) {
        fn_1_58F0(&game->player[i]);
    }
    fn_1_38A8(&game->stage);
    fn_1_1F4C(&game->scene);
    fn_1_417C(&game->cam);
    if (game->se[0] >= 0) {
        GMesKill(game->se[0]);
    }
    GMesClose();
    memset(game, 0, sizeof(M767GAME));
    fn_1_720();
}

s32 fn_1_C98(M767GAME *game, s32 arg)
{
    M767SCENE *scene = &game->scene;
    M767CAM *cam = &game->cam;
    s32 ret = 0;
    s32 i;

    fn_1_41AC(&game->cam);
    for (i = 0; i < 1; i++) {
        fn_1_5968(&game->player[i]);
    }
    fn_1_1FEC(&game->scene);
    fn_1_39B4(&game->stage);
    if (game->mode == 4) {
        Vec pos = lbl_1_data_30;

        pos.x = cam->targetBase.x + lbl_1_data_30.x;
        pos.z = cam->targetBase.z + lbl_1_data_30.z;
        Hu3DGLightPosSetV(game->light, &pos, &lbl_1_data_3C);
    }
    if (game->player[0].flagD0 != 0 || game->player[0].flagD4 != 0) {
        ret = 1;
    }
    game->frame++;
    if (game->mode == 4) {
        game->frameMain++;
    }
    return ret;
}

void fn_1_1148(Vec *out, Vec *v, Vec *dir)
{
    Vec dirN;
    Vec proj;
    f32 dot;

    PSVECNormalize(dir, &dirN);
    dot = PSVECDotProduct(&dirN, v);
    PSVECScale(&dirN, &proj, dot);
    *out = proj;
}

void fn_1_11C4(Vec *pos, Vec *limit)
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

void fn_1_38A8(M767STAGE *stage)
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
    memset(stage, 0, sizeof(M767STAGE));
}

void fn_1_3F58(M767CAM *cam, M767GAME *game)
{
    memset(cam, 0, sizeof(M767CAM));
    cam->game = game;
    cam->cameraBit = 1;
    fn_1_40AC(cam, cam->cameraBit);
    {
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec *p = &up;

        cam->up = *p;
    }
    cam->posBase = lbl_1_data_230;
    cam->pos = cam->posBase;
    cam->targetBase = lbl_1_data_23C;
    cam->target = cam->targetBase;
    cam->follow = 0.4f;
    cam->unk8 = 0;
    cam->unk7C = 0.0f;
    cam->unk80 = 0.0f;
    cam->unk84 = 0;
    cam->unk88 = 0;
}

void fn_1_40AC(M767CAM *cam, s32 bit)
{
    Hu3DCameraCreate(bit);
    Hu3DCameraPerspectiveSet(bit, 55.0f, 20.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(bit, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(bit, 0, 0, 640, 480);
}

void fn_1_417C(M767CAM *cam)
{
    memset(cam, 0, sizeof(M767CAM));
}

void fn_1_58F0(M767PLAYER *player)
{
    M767GAME *game = player->game;

    fn_1_8C90(&player->sub);
    if (player->obj != 0) {
        CharModelKill(player->charNo);
        omDelObjEx(game->objman, player->obj);
        player->obj = NULL;
    }
    memset(player, 0, sizeof(M767PLAYER));
}

void fn_1_8C90(M767INPUT *sub)
{
    memset(sub, 0, sizeof(M767INPUT));
}

#pragma dont_inline on
void fn_1_9CD4(M767INPUT *input)
{
    input->btn = HuPadBtn[input->pad];
    input->btnDown = HuPadBtnDown[input->pad];
    input->stickX = HuPadStkX[input->pad];
    input->stickX = (M767ABS(input->stickX) < 10) ? 0 : input->stickX;
    input->stickY = HuPadStkY[input->pad];
    input->stickY = (M767ABS(input->stickY) < 10) ? 0 : input->stickY;
}
#pragma dont_inline reset

void fn_1_9DD8(s16 model, f32 alpha)
{
    HSF_MATERIAL *material = Hu3DData[model].hsf->material;
    s32 num = Hu3DData[model].hsf->materialNum;
    s32 i;

    for (i = 0; i < num; i++) {
        material->color[0] = material->color[1] = material->color[2] = 255;
        material->invAlpha = alpha;
        material++;
    }
}

void fn_1_ADD8(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_20[i] = -1;
    }
    lbl_1_bss_40 = 0;
}

void fn_1_AE28(void)
{
    s32 i;

    if (lbl_1_bss_40 != 0) {
        HuMemDirectFree((void *)lbl_1_bss_40);
        lbl_1_bss_40 = 0;
    }
    for (i = 0; i < 16; i++) {
        lbl_1_bss_20[i] = -1;
    }
    lbl_1_bss_40 = 0;
}

void fn_1_1B18(M767SCENE *scene, M767GAME *gameArg)
{
    M767GAME *game = gameArg;
    M767STAGE *stage = &game->stage;
    M767CAM *cam = &game->cam;
    HU3D_MODELID mdl;
    s16 order[5];
    s32 i;
    s32 j;

    memset(scene, 0, sizeof(M767SCENE));
    scene->game = gameArg;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x910000, 0x10000000, 2));
    scene->mdlA = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x910001, 0x10000000, 2));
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
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x910002, 0x10000000, 2)) : Hu3DModelLink(scene->mdlC[0]);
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
    fn_1_2088(&scene->sub, scene);
    scene->sub.unk8 = 0;
    for (i = 0; i < 5; i++) {
        order[i] = i;
    }
    for (i = 0; i < 2; i++) {
        for (j = 0; j < 5; j++) {
            s16 k = frand() % 5;
            s16 tmp = order[j];

            order[j] = order[k];
            order[k] = tmp;
        }
    }
    for (i = 0; i < 5; i++) {
        fn_1_9E68(&scene->item[i], scene, i);
        scene->item[i].order = order[i];
    }
}

void fn_1_1F4C(M767SCENE *scene)
{
    s32 i;

    for (i = 0; i < 5; i++) {
        fn_1_A1FC(&scene->item[i]);
    }
    fn_1_22A8(&scene->sub);
    for (i = 0; i < 2; i++) {
        Hu3DModelKill(scene->mdlC[i]);
    }
    Hu3DModelKill(scene->mdlB);
    Hu3DModelKill(scene->mdlA);
    memset(scene, 0, sizeof(M767SCENE));
}

s32 fn_1_1FEC(M767SCENE *scene)
{
    M767GAME *game = scene->game;
    M767CAM *cam = &game->cam;
    M767STAGE *stage = &game->stage;
    M767PLAYER *player = &game->player[0];
    s32 ret = 0;
    s32 i;

    fn_1_22F0(&scene->sub);
    for (i = 0; i < 5; i++) {
        fn_1_A24C(&scene->item[i]);
    }
    scene->timer++;
    return ret;
}

static inline void fn_1_2088_PosInit(M767SCENESUB *sub)
{
    Vec v = { 0.0f, 0.0f, 250.0f };
    Vec *p = &v;

    sub->pos = *p;
}

static inline void fn_1_2088_RotInit(M767SCENESUB *sub)
{
    Vec v = { 0.0f, 0.0f, 0.0f };
    Vec *p = &v;

    sub->rot = *p;
}

void fn_1_2088(M767SCENESUB *sub, M767SCENE *sceneArg)
{
    M767SCENE *scene = sceneArg;
    M767GAME *game = scene->game;
    M767CAM *cam = &game->cam;
    HU3D_MODELID mdl;

    memset(sub, 0, sizeof(M767SCENESUB));
    sub->scene = sceneArg;
    fn_1_2088_PosInit(sub);
    fn_1_2088_RotInit(sub);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x91000A, 0x10000000, 2));
    sub->mdlA = mdl;
    Hu3DModelPosSetV(mdl, &sub->pos);
    Hu3DModelRotSetV(mdl, &sub->rot);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelScaleSet(mdl, 0.5f, 0.5f, 0.5f);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 1);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x910009, 0x10000000, 2));
    sub->mdlB = mdl;
    Hu3DModelPosSetV(mdl, &sub->pos);
    Hu3DModelRotSetV(mdl, &sub->rot);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelScaleSet(mdl, 0.5f, 0.5f, 0.5f);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 1);
    {
        Vec v = { 0.0f, 0.0f, 1.0f };

        fn_1_1784(sub->mdlB, 1, &v, -1.0f);
    }
}

void fn_1_22A8(M767SCENESUB *sub)
{
    Hu3DModelKill(sub->mdlB);
    Hu3DModelKill(sub->mdlA);
    memset(sub, 0, sizeof(M767SCENESUB));
}

void fn_1_9E68(M767ITEM *item, M767SCENE *sceneArg, s16 id)
{
    M767SCENE *scene = sceneArg;
    M767GAME *game = scene->game;
    M767CAM *cam = &game->cam;
    HU3D_MODELID mdl;
    HSF_MATERIAL *material;
    s32 num;
    s32 i;
    Vec pos;

    memset(item, 0, sizeof(M767ITEM));
    item->scene = sceneArg;
    item->id = id;
    item->pos = lbl_1_data_4B8[id];
    item->pos.y = 3000.0f;
    {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Vec *p = &v;

        item->rot = *p;
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x91000B, 0x10000000, 2));
    item->mdlA = mdl;
    Hu3DModelPosSetV(mdl, &item->pos);
    Hu3DModelRotSetV(mdl, &item->rot);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DModelScaleSet(mdl, 0.75f, 0.75f, 0.75f);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x91000C, 0x10000000, 2));
    item->mdlB = mdl;
    Hu3DModelPosSet(mdl, item->pos.x, 0.0f, item->pos.z);
    Hu3DModelRotSetV(mdl, &item->rot);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelScaleSet(mdl, 0.75f, 0.75f, 0.75f);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x91000D, 0x10000000, 2));
    item->mdlC = mdl;
    pos = item->pos;
    pos.y = 0.0f;
    Hu3DModelPosSetV(mdl, &pos);
    Hu3DModelRotSetV(mdl, &item->rot);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelScaleSet(mdl, 1.5f, 1.5f, 1.5f);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    material = Hu3DData[mdl].hsf->material;
    num = Hu3DData[mdl].hsf->materialNum;
    for (i = 0; i < num; i++) {
        material->color[0] = material->color[1] = material->color[2] = 255;
        material->invAlpha = 1.0f;
        material++;
    }
}

void fn_1_A1FC(M767ITEM *item)
{
    Hu3DModelKill(item->mdlC);
    Hu3DModelKill(item->mdlB);
    Hu3DModelKill(item->mdlA);
    memset(item, 0, sizeof(M767ITEM));
}

void fn_1_41AC(M767CAM *cam)
{
    M767GAME *game = cam->game;
    M767SCENE *scene = &game->scene;
    Vec vDelta;
    Vec vOut;
    Vec vOut2;
    Vec vTarget;
    Vec vPos;
    f32 dist;

    fn_1_4508(cam);
    switch (cam->unk8) {
    case 0:
        cam->pos = lbl_1_data_230;
        cam->target = lbl_1_data_23C;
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

void fn_1_4508(M767CAM *cam)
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
void fn_1_46B4(M767CAM *cam, s32 time, f32 x, f32 y, f32 z)
{
    cam->shakeType = 1;
    cam->shakeTime = time;
    cam->shakeAmp.x = x;
    cam->shakeAmp.y = y;
    cam->shakeAmp.z = z;
    cam->shakePhase = 90.0f;
}
#pragma dont_inline reset

void fn_1_5520(M767PLAYER *player, s16 no, M767GAME *gameArg)
{
    M767GAME *game = gameArg;
    M767CAM *cam = &game->cam;
    OMOBJ *obj = NULL;
    HU3D_MODELID mdl;
    u16 i;

    memset(player, 0, sizeof(M767PLAYER));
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
        obj->mtnId[i] = CharMotionCreate(player->charNo, lbl_1_data_278[i]);
        CharMotionSet(player->charNo, obj->mtnId[i]);
    }
    Hu3DModelAttrSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DMotionSet(mdl, obj->mtnId[0]);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DMotionShiftSet(mdl, player->obj->mtnId[0], 0.0f, 4.0f, 0);
    player->unk9E = player->unk9C = 0;
    player->unkA0 = 1;
    {
        Vec pos = { 0.0f, 0.0f, 0.0f };
        Vec *p = &pos;

        player->pos = *p;
    }
    {
        Vec rot = { 0.0f, 0.0f, 0.0f };
        Vec *p = &rot;

        player->rot = *p;
    }
    omSetTra(obj, player->pos.x, player->pos.y, player->pos.z);
    omSetRot(obj, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_2B8[player->charNo], 0x10000000, 2));
    player->mdlE0 = mdl;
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
    fn_1_8B78(&player->sub, player);
}

void fn_1_8640(Vec *world, s16 cameraMask, Vec *out)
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

void fn_1_8B78(M767INPUT *input, M767PLAYER *playerArg)
{
    M767PLAYER *player = playerArg;

    memset(input, 0, sizeof(M767INPUT));
    input->player = playerArg;
    input->iscom = GwPlayerConf[player->no].iscom;
    input->level = (GwPlayerConf[player->no].dif == 3) ? 0 : ((GwPlayerConf[player->no].dif == 2) ? 1 : ((GwPlayerConf[player->no].dif == 1) ? 2 : 3));
    input->pad = GwPlayerConf[player->no].padNo;
    input->state = 0;
}

s16 fn_1_B888(s16 cameraBit, f32 posX, f32 posY, f32 posZ, f32 scale, M767EFFPARAM *param)
{
    s16 cameraNo, bit;
    s16 id;

    fn_1_BB30();
    id = -1;
    for (cameraNo = 0, bit = (1 << 0); cameraNo < 16; cameraNo++, bit <<= 1) {
        HU3D_PARTICLE_DATA *particleDataP;
        HU3D_PARTICLE *particleP;
        s16 nextId;
        HU3D_MODEL *modelP;
        M767EFFPARAM *effParam;
        s16 modelId;

        if (!(bit & cameraBit)) {
            continue;
        }
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        modelId = lbl_1_bss_20[cameraNo];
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

void fn_1_BB30(void)
{
    ANIMDATA *anim = NULL;
    s16 cameraNo;
    HU3D_PARTICLE *particleP;

    for (cameraNo = 0; cameraNo < 16; cameraNo++) {
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        if (lbl_1_bss_20[cameraNo] != -1) {
            particleP = Hu3DData[lbl_1_bss_20[cameraNo]].hookData;
            if (particleP->anim) {
                anim = particleP->anim;
            }
        } else {
            if (!anim) {
                void *data = HuDataSelHeapReadNum(0x910025, 0x10000000, 2);
                anim = HuSprAnimRead(data);
            }
            lbl_1_bss_20[cameraNo] = Hu3DParticleCreate(anim, 150);
            Hu3DModelLayerSet(lbl_1_bss_20[cameraNo], 1);
            Hu3DParticleHookSet(lbl_1_bss_20[cameraNo], fn_1_BFC4);
            Hu3DModelCameraSet(lbl_1_bss_20[cameraNo], (1 << cameraNo));
            if (!lbl_1_bss_40) {
                lbl_1_bss_40 = (u32)HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M767EFFPARAM), HU_MEMNUM_OVL);
            }
            Hu3DParticleBlendModeSet(lbl_1_bss_20[cameraNo], 0);
            {
                HU3D_PARTICLE_DATA *particleDataP;
                s16 j;

                particleP = Hu3DData[lbl_1_bss_20[cameraNo]].hookData;
                particleP->emitCnt = 0;
                particleP->work = (void *)lbl_1_bss_40;
                particleP->count = 1;
                for (particleDataP = particleP->data, j = 0; j < particleP->maxCnt; j++, particleDataP++) {
                    particleDataP->scale = 0;
                }
            }
        }
    }
}

void fn_1_BD9C(void)
{
    ANIMDATA *anim = NULL;
    s16 cameraNo;

    for (cameraNo = 0; cameraNo < 16; cameraNo++) {
        if (-1.0f == Hu3DCamera[cameraNo].fov) {
            continue;
        }
        if (lbl_1_bss_20[cameraNo] != -1) {
            continue;
        }
        if (!anim) {
            void *data = HuDataSelHeapReadNum(0x910025, 0x10000000, 2);
            anim = HuSprAnimRead(data);
        }
        lbl_1_bss_20[cameraNo] = Hu3DParticleCreate(anim, 150);
        Hu3DModelLayerSet(lbl_1_bss_20[cameraNo], 1);
        Hu3DParticleHookSet(lbl_1_bss_20[cameraNo], fn_1_BFC4);
        Hu3DModelCameraSet(lbl_1_bss_20[cameraNo], (1 << cameraNo));
        if (!lbl_1_bss_40) {
            lbl_1_bss_40 = (u32)HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M767EFFPARAM), HU_MEMNUM_OVL);
        }
        Hu3DParticleBlendModeSet(lbl_1_bss_20[cameraNo], 0);
        {
            HU3D_PARTICLE *particleP = Hu3DData[lbl_1_bss_20[cameraNo]].hookData;
            HU3D_PARTICLE_DATA *particleDataP;
            s16 j;

            particleP->emitCnt = 0;
            particleP->work = (void *)lbl_1_bss_40;
            particleP->count = 1;
            for (particleDataP = particleP->data, j = 0; j < particleP->maxCnt; j++, particleDataP++) {
                particleDataP->scale = 0;
            }
        }
    }
}

void fn_1_BFC4(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    M767EFFPARAM *param = particleP->work;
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

void fn_1_C484(M767GAME *game)
{
    M767STAGE *stage = &game->stage;
    M767SCENE *scene = &game->scene;
    M767CAM *cam = &game->cam;
    M767PLAYER *player = &game->player[0];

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
    player->state = 0x50;
    Hu3DModelAttrSet(player->mdl, 1);
    Hu3DShadowPosSet(&lbl_1_data_5F8, &lbl_1_data_610, &lbl_1_data_604);
    Hu3DModelShadowSet(stage->mdl54);
    if (game->se[2] < 0) {
        game->se[2] = fn_1_590(0x704);
    }
    game->step = 0;
    game->cnt = 0;
}

void fn_1_CF2C(M767GAME *game)
{
    M767STAGE *stage = &game->stage;
    M767SCENE *scene = &game->scene;
    M767CAM *cam = &game->cam;

    fn_1_DD30(game);
    game->step = 0;
    game->cnt = 0;
}

s32 fn_1_CF84(M767GAME *game)
{
    M767PLAYER *player = &game->player[0];

    if (player->flagD4 != 0) {
        return fn_1_CFD8(game);
    }
    return fn_1_D5E4(game);
}

void fn_1_DD30(M767GAME *game)
{
    M767STAGE *stage = &game->stage;
    M767SCENE *scene = &game->scene;
    M767CAM *cam = &game->cam;
    M767PLAYER *player = &game->player[0];

    scene->state = 0;
    scene->timer = 0;
    {
        Vec v = { 0.0f, 1120.0f, 1366.0f };
        Vec *p = &v;

        cam->posSm = *p;
        cam->posBase = cam->posSm;
        cam->pos = cam->posBase;
    }
    {
        Vec v = { 0.0f, 387.0f, 495.0f };
        Vec *p = &v;

        cam->targetSm = *p;
        cam->targetBase = cam->targetSm;
        cam->target = cam->targetBase;
    }
    Hu3DModelAttrReset(player->mdl, 1);
}

/* Finish sequence when the player reached the goal (flagD4). Returns 1 when done. */
s32 fn_1_CFD8(M767GAME *game)
{
    M767STAGE *stage = &game->stage;
    M767SCENE *scene = &game->scene;
    M767CAM *cam = &game->cam;
    M767PLAYER *player = &game->player[0];
    s32 i;
    f32 t;

    switch (game->step) {
    case 0:
        if (game->cnt >= 90) {
            for (i = 0; i < 5; i++) {
                fn_1_AEBC(cam->cameraBit, &scene->item[i].pos, 1);
                scene->item[i].unk4 = 50;
                scene->item[i].unk6 = 0;
            }
            fn_1_590(0x703);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (stage->dist >= 1800) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        Hu3DMotionSpeedSet(scene->mdlC[1], 1.0f);
        game->step++;
        game->cnt = 0;
        /* fallthrough */
    case 3:
        if (game->cnt >= 20) {
            fn_1_590(0x6FA);
            Hu3DMotionSpeedSet(stage->mdlC[0], 1.0f);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
        if (game->cnt == 30) {
            fn_1_590(0x6FB);
        } else if (game->cnt == 40) {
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
            game->unk3BC = 1;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 5:
        if (game->cnt > 10) {
            {
                Vec v = { 0.0f, 2000.0f, 0.0f };
                Vec *p = &v;

                stage->pos6C = *p;
            }
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[8], 0.0f, 4.0f, 0);
            Hu3DModelAttrReset(stage->mdl54, 1);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 6:
        stage->unk78 -= 0.75f;
        if (stage->pos6C.y >= 500.0f && stage->pos6C.y + stage->unk78 < 500.0f) {
            Hu3DModelShadowSet(stage->mdl54);
            Hu3DShadowTPLvlSet(0.1f);
        }
        if (stage->pos6C.y < 500.0f) {
            t = (stage->pos6C.y - 200.0f) / 300.0f;
            t = 1.0f - M767CLAMP(t, 0.0f, 1.0f);
            Hu3DShadowTPLvlSet(0.1f + 0.5f * t);
        }
        stage->pos6C.y += stage->unk78;
        if (stage->pos6C.y <= 5.0f) {
            stage->pos6C.y = 5.0f;
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[9], 0.0f, 4.0f, 0);
            fn_1_46B4(cam, 30, 20.0f, 0.95f, 95.0f);
            fn_1_AEBC(cam->cameraBit, &stage->pos6C, 0);
            fn_1_590(0x34C);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 7:
        if (game->cnt > 30) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[0], 0.0f, 4.0f, 0x40000001);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 8:
        if (player->unk9E == 7) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[6], 0.0f, 4.0f, 0);
            fn_1_768(0x68);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 9:
        if (game->cnt >= 240) {
            s32 no;

            if (game->se[2] >= 0) {
                fn_1_5B8(game->se[2]);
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

/* Finish sequence when the player failed (flagD0). Returns 1 when done. */
s32 fn_1_D5E4(M767GAME *game)
{
    M767STAGE *stage = &game->stage;
    M767SCENE *scene = &game->scene;
    M767CAM *cam = &game->cam;
    M767PLAYER *player = &game->player[0];
    s32 i;
    f32 t;

    switch (game->step) {
    case 0:
        if (game->cnt >= 120) {
            Vec dir;

            for (i = 0; i < 5; i++) {
                fn_1_AEBC(cam->cameraBit, &scene->item[i].pos, 1);
                scene->item[i].unk4 = 50;
                scene->item[i].unk6 = 0;
            }
            if (scene->sub.state == 20) {
                fn_1_AEBC(cam->cameraBit, &scene->sub.pos, 1);
            } else {
                fn_1_AEBC(cam->cameraBit, &scene->sub.pos, 2);
            }
            scene->sub.state = 60;
            scene->sub.unk6 = 0;
            fn_1_590(0x703);
            PSVECSubtract(&cam->posBase, &cam->targetBase, &dir);
            PSVECNormalize(&dir, &dir);
            cam->target = player->pos;
            cam->target.y = 100.0f;
            PSVECScale(&dir, &dir, 800.0f);
            dir.y *= 0.75f;
            PSVECAdd(&cam->target, &dir, &cam->pos);
            cam->follow = 120.0f;
            cam->unk8 = 1;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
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
    case 2:
        stage->unk78 -= 0.75f;
        if (stage->pos6C.y >= 150.0f && stage->pos6C.y + stage->unk78 < 150.0f) {
            player->state = 50;
            player->unk8 = 0;
            player->unk6 = 0;
            player->unkA = 0;
        }
        if (stage->pos6C.y >= 500.0f && stage->pos6C.y + stage->unk78 < 500.0f) {
            Hu3DModelShadowSet(stage->mdl54);
            Hu3DShadowTPLvlSet(0.1f);
        }
        if (stage->pos6C.y < 500.0f) {
            t = (stage->pos6C.y - 200.0f) / 300.0f;
            t = 1.0f - M767CLAMP(t, 0.0f, 1.0f);
            Hu3DShadowTPLvlSet(0.1f + 0.5f * t);
        }
        stage->pos6C.y += stage->unk78;
        if (stage->pos6C.y <= 15.0f) {
            stage->pos6C.y = 15.0f;
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[9], 0.0f, 4.0f, 0);
            fn_1_46B4(cam, 30, 20.0f, 0.95f, 95.0f);
            fn_1_AEBC(cam->cameraBit, &stage->pos6C, 0);
            fn_1_590(0x34C);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        if (game->cnt > 30) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[0], 0.0f, 4.0f, 0x40000001);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
        if (game->cnt > 60) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[5], 0.0f, 4.0f, 0);
            fn_1_768(0x69);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 5:
        if (game->cnt == 3) {
            fn_1_590(0x34D);
        } else if (game->cnt >= 175) {
            WipeCreate(2, 0x89, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 6:
        if (!WipeCheckEnd()) {
            s32 no;

            if (game->se[2] >= 0) {
                fn_1_5B8(game->se[2]);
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

/* Intro sequence (fade-in mode). Returns 1 when done. */
s32 fn_1_C724(M767GAME *game)
{
    M767STAGE *stage = &game->stage;
    M767SCENE *scene = &game->scene;
    M767CAM *cam = &game->cam;
    M767PLAYER *player = &game->player[0];
    M767SCENESUB *sub = &scene->sub;
    s32 i;

    switch (game->step) {
    case 0:
        if (game->cnt > 60) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[4], 0.0f, 4.0f, 0);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (game->cnt == 10) {
            fn_1_590(0x34F);
        } else if (game->cnt == 47) {
            Hu3DMotionSpeedSet(stage->mdl4A, 1.0f);
            fn_1_590(0x6F3);
        } else if (game->cnt == 67) {
            fn_1_46B4(cam, 30, 20.0f, 0.95f, 95.0f);
        } else if (game->cnt == 90) {
            fn_1_590(0x6F5);
        }
        if (game->cnt == 140) {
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
        if (game->cnt == 187) {
            Hu3DModelAttrReset(stage->mdl54, 0x40000004);
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[3], 0.0f, 4.0f, 0);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (game->cnt == 10) {
            fn_1_590(0x34D);
        } else if (game->cnt > 50) {
            WipeColorSet(0, 0, 0);
            WipeCreate(2, 0, 60);
            game->step = 10;
            game->cnt = 0;
        }
        break;
    case 10:
        if (!WipeCheckEnd()) {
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
            Hu3DShadowPosSet(&lbl_1_data_61C, &lbl_1_data_634, &lbl_1_data_628);
            Hu3DModelShadowReset(stage->mdl54);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 11:
        if (!WipeCheckEnd()) {
            WipeColorSet(0, 0, 0);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 12:
        if (game->cnt > 20) {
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
        if (game->cnt > 60) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 15:
        Hu3DModelAttrSet(stage->mdlC[1], 0x40000004);
        Hu3DMotionSpeedSet(stage->mdlC[1], 0.5f);
        fn_1_590(0x6F9);
        game->step++;
        game->cnt = 0;
        break;
    case 16:
        if (game->cnt < 30) {
            stage->ofs50 += 10.0f;
            if (game->cnt == 15) {
                Hu3DModelAttrSet(scene->mdlC[0], 0x40000004);
                Hu3DMotionSpeedSet(scene->mdlC[0], 1.0f);
            }
        } else if (game->cnt > 30) {
            for (i = 0; i < 5; i++) {
                scene->item[i].unk4 = 10;
            }
            scene->sub.state = 10;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 17:
        if (game->cnt == 10) {
            fn_1_590(0x705);
        } else if (game->cnt == 55) {
            fn_1_590(0x700);
        }
        if (game->cnt > 60) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 18:
        if (game->cnt > 10) {
            player->unk9E = 5;
            player->unkA0 = 0;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 19:
        if (game->cnt > 45) {
            player->unk9E = 0;
            player->unkA0 = 1;
            player->unk94 = player->unk98 = player->rot.y;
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
    if (game->step >= 14 && game->step <= 15) {
        if (player->pos.z > 600.0f) {
            player->unk9E = 2;
            player->unkA0 = 1;
            player->pos.z -= 8.0f;
        } else {
            player->unk9E = 0;
            player->unkA0 = 1;
            player->pos.z = 600.0f;
        }
    }
    game->cnt++;
    return 0;
}

void fn_1_30C8(M767STAGE *stage, M767GAME *gameArg)
{
    M767GAME *game = gameArg;
    HU3D_MODELID mdl;
    s32 i;

    memset(stage, 0, sizeof(M767STAGE));
    stage->game = gameArg;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x910005, 0x10000000, 2));
    stage->mdl48 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x910006, 0x10000000, 2));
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
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x910007, 0x10000000, 2));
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
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x910008, 0x10000000, 2));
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
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x910003, 0x10000000, 2)) : Hu3DModelLink(stage->mdlA[0]);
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
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x910004, 0x10000000, 2)) : Hu3DModelLink(stage->mdlB[0]);
        stage->mdlB[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 1785.0f * (i - 1));
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x91001A, 0x10000000, 2));
    stage->mdl54 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 2);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 1);
    for (i = 0; i < 10; i++) {
        stage->mot[i] = Hu3DJointMotion(mdl, HuDataSelHeapReadNum(lbl_1_data_168[i], 0x10000000, 2));
    }
    Hu3DMotionSet(mdl, stage->mot[0]);
    Hu3DModelAttrSet(mdl, 0x40000001);
    stage->unk84 = -1;
}

void fn_1_39B4(M767STAGE *stage)
{
    M767GAME *game = stage->game;
    M767PLAYER *player = &game->player[0];
    M767CAM *cam = &game->cam;
    M767SCENE *scene = &game->scene;
    s32 prev;
    s32 i;
    f32 t;
    f32 f;

    if (stage->unk84 < 0 && game->mode == 4 && player->flagD4 == 0 && player->flagD0 == 0) {
        stage->unk84 = fn_1_590(0x6FC);
        fn_1_46B4(cam, 30, 20.0f, 0.95f, 95.0f);
    }
    prev = stage->dist;
    if (player->flagD4 != 0) {
        stage->speed = (0.1f + stage->speed > 8.0f) ? 8.0f : ((0.1f + stage->speed < 1.0f) ? 1.0f : 0.1f + stage->speed);
        stage->dist += (s32)stage->speed;
        if (prev < 1800 && stage->dist >= 1800) {
            fn_1_46B4(cam, 30, 20.0f, 0.95f, 95.0f);
            if (stage->unk84 >= 0) {
                fn_1_5B8(stage->unk84);
                stage->unk84 = -1;
            }
            fn_1_590(0x6FD);
        }
    } else if (player->flagD0 == 0) {
        stage->dist = game->frameMain;
        if (prev < 1800 && stage->dist >= 1800) {
            fn_1_46B4(cam, 10, 10.0f, 0.95f, 90.0f);
            if (stage->unk84 >= 0) {
                fn_1_5B8(stage->unk84);
                stage->unk84 = -1;
            }
            fn_1_590(0x6FD);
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

/* Closest point on segment a-b to point p. */
void fn_1_12BC(Vec *pArg, Vec *a, Vec *b, Vec *out)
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
s32 fn_1_14A4(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags)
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
f32 fn_1_1668(f32 a, f32 b, f32 t)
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

/* Goal object (scene->sub) state machine. 0 hidden, 10/11 drop in, 20 idle, 30 shrink when grabbed, 40 fly to the
 * item and pop (the 5th pop sets flagD4), 41/42 hop animation, 60 return to the player. */
void fn_1_22F0(M767SCENESUB *sub)
{
    M767SCENE *scene = sub->scene;
    M767GAME *game = scene->game;
    M767PLAYER *player = &game->player[0];
    M767CAM *cam = &game->cam;
    Vec dir;
    Vec scr1;
    Vec scr2;
    f32 t;
    f32 s;
    s32 se;
    s32 se2;
    void Hu3D3Dto2D(Vec *pos, s16 camera, Vec *out);

    switch (sub->state) {
    case 0:
        Hu3DModelAttrSet(sub->mdlA, 1);
        Hu3DModelAttrSet(sub->mdlB, 1);
        break;
    case 10:
        sub->pos.y = 3000.0f;
        sub->unk2C = 0.0f;
        sub->state++;
        sub->unk6 = 0;
    case 11:
        sub->unk2C -= 1.5f;
        sub->pos.y += sub->unk2C;
        if (sub->pos.y <= 10.0f) {
            Hu3DModelShadowSet(sub->mdlA);
            Hu3DModelShadowSet(sub->mdlB);
            sub->pos.y = 10.0f;
            sub->state = 0x14;
            sub->unk6 = 0;
        }
        break;
    case 20:
        lbl_1_bss_10[0] = 0.5f;
        if (player->unkD8) {
            lbl_1_bss_10[0] = 0.3f;
            sub->state = 30;
            sub->unk6 = 0;
        }
        break;
    case 30:
        t = (f32)sub->unk6 / 5.0f;
        if (sub->unk10 != 0) {
            s = 0.5f + -0.25f * t;
            Hu3DModelScaleSet(sub->mdlA, s, s, s);
        } else {
            s = 0.5f + -0.19999999f * t;
            Hu3DModelScaleSet(sub->mdlB, s, s, s);
        }
        if (sub->unk6 > 5) {
            sub->state++;
            sub->unk6 = 0;
        }
        break;
    case 40:
        t = (f32)sub->unk6 / 5.0f;
        t = M767CLAMP(t, 0.0f, 1.0f);
        s = 0.3f * (1.0f - t);
        Hu3DModelScaleSet(sub->mdlB, s, s, s);
        if (sub->unk6 > 30) {
            sub->pos = player->target->pos;
            sub->pos.y += 40.0f;
            {
                Vec v = { 0.0f, 0.0f, 0.0f };
                Vec *pz = &v;

                sub->rot = *pz;
            }
            sub->unk8++;
            {
                Vec c1;
                Vec *ps1;

                se = fn_1_590(0x701);
                Hu3D3Dto2D(&player->target->pos, cam->cameraBit, &scr1);
                c1 = scr1;
                ps1 = &c1;
                fn_1_7C0(se, ps1, 0, 1);
            }
            if (sub->unk8 == 5) {
                Vec c2;
                Vec *ps2;

                se2 = fn_1_590(0x6FF);
                Hu3D3Dto2D(&sub->pos, cam->cameraBit, &scr2);
                c2 = scr2;
                ps2 = &c2;
                fn_1_7C0(se2, ps2, 0, 1);
                sub->unk10 = 1;
                player->flagD4 = 1;
            }
            {
                Vec v = { 0.0f, 1.0f, 0.1f };
                Vec *pd = &v;

                dir = *pd;
            }
            PSVECNormalize(&dir, &dir);
            fn_1_1784(sub->mdlB, 1, &dir, 1.0f);
            fn_1_1784(sub->mdlA, 1, &dir, 1.0f);
            sub->state++;
            sub->unk6 = 0;
        }
        break;
    case 41:
        if (sub->unk10 != 0) {
            t = (f32)sub->unk6 / 40.0f;
            t = M767CLAMP(t, 0.0f, 1.0f);
            s = 0.5f * t;
            Hu3DModelScaleSet(sub->mdlA, s, s, s);
            sub->pos.y = 40.0f + 500.0f * t;
            sub->rot.y = M767WRAP(1440.0f * t);
            if (sub->unk6 == 0x50) {
                player->unkD8 = 1;
            } else if (sub->unk6 >= 0x5A) {
                player->unkD8 = 1;
                sub->state++;
                sub->unk6 = 0;
            }
        } else {
            t = (f32)sub->unk6 / 20.0f;
            t = M767CLAMP(t, 0.0f, 1.0f);
            s = 0.5f * t;
            Hu3DModelScaleSet(sub->mdlB, s, s, s);
            sub->pos.y = 40.0f + 300.0f * t;
            sub->rot.y = M767WRAP(720.0f * t);
            if (sub->unk6 == 0x14) {
                player->unkD8 = 1;
            } else if (sub->unk6 >= 0x1E) {
                sub->state++;
                sub->unk6 = 0;
            }
        }
        break;
    case 42:
        t = (f32)sub->unk6 / 10.0f;
        t = M767CLAMP(t, 0.0f, 1.0f);
        if (sub->unk10 != 0) {
            s = 0.5f + -0.25f * t;
            Hu3DModelScaleSet(sub->mdlA, s, s, s);
        } else {
            s = 0.5f + -0.19999999f * t;
            Hu3DModelScaleSet(sub->mdlB, s, s, s);
        }
        if (sub->unk6 >= 10) {
            sub->state++;
            sub->unk6 = 0;
        }
        break;
    case 60:
        t = (f32)sub->unk6 / 30.0f;
        sub->rot.y = M767WRAP(1080.0f * t);
        Hu3DModelScaleSet(sub->mdlB, lbl_1_bss_10[0] * (1.0f - t), lbl_1_bss_10[0] * (1.0f + t), lbl_1_bss_10[0] * (1.0f - t));
        if (sub->unk6 >= 30) {
            player->unkD8 = player->unkDC = 0;
            player->unk9E = 0;
            player->unkA0 = 1;
            sub->state = 0;
            sub->unk6 = 0;
        }
        break;
    case 21:
    case 31:
    case 50:
        break;
    }
    if (player->unkD8 == 0 && game->mode == 4) {
        sub->pos.x = M767CLAMP(sub->pos.x, -600.0f, 600.0f);
        sub->pos.z = M767CLAMP(sub->pos.z, -600.0f, 600.0f);
    }
    if (sub->state >= 10) {
        if (sub->unk10 != 0) {
            Hu3DModelAttrReset(sub->mdlA, 1);
            Hu3DModelAttrSet(sub->mdlB, 1);
            if (game->frame % 10 == 0) {
                CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
            }
        } else {
            Hu3DModelAttrSet(sub->mdlA, 1);
            Hu3DModelAttrReset(sub->mdlB, 1);
        }
    }
    Hu3DModelPosSetV(sub->mdlA, &sub->pos);
    Hu3DModelRotSetV(sub->mdlA, &sub->rot);
    Hu3DModelPosSetV(sub->mdlB, &sub->pos);
    Hu3DModelRotSetV(sub->mdlB, &sub->rot);
    sub->unk6++;
}

/* Item state machine. 0 hidden, 10/11 drop in with a bounce, 12/13 wobble then show, 20 idle (pushable via fn_1_AA70),
 * 30 wrong-order wobble with SE, 40/50 spin and scale pulse when the goal object is set. */
void fn_1_A24C(M767ITEM *item)
{
    M767SCENE *scene = item->scene;
    M767GAME *game = scene->game;
    M767PLAYER *player = &game->player[0];
    M767CAM *cam = &game->cam;
    Vec v;
    Vec tmp;
    Vec scr;
    f32 t;
    s32 se;
    Vec *p;
    void Hu3D3Dto2D(Vec *pos, s16 camera, Vec *out);

    switch (item->unk4) {
    case 0:
        Hu3DModelAttrSet(item->mdlA, 1);
        break;
    case 10:
        Hu3DModelAttrReset(item->mdlA, 1);
        item->pos.y = 3000.0f;
        item->unk2C = 0.0f;
        item->unk4++;
        item->unk6 = 0;
    case 11:
        if (item->pos.y > 100.0f && item->pos.y + item->unk2C <= 100.0f) {
            Hu3DModelAttrReset(item->mdlC, 1);
            Hu3DMotionSpeedSet(item->mdlC, 1.0f);
        }
        if (item->pos.y > 1000.0f && item->pos.y + item->unk2C <= 1000.0f) {
            Hu3DMotionSpeedSet(item->mdlB, 1.0f);
        }
        item->unk2C -= 1.5f;
        item->pos.y += item->unk2C;
        if (item->pos.y <= 0.0f) {
            item->pos.y = 0.0f;
            v = item->pos;
            v.y = 5.0f;
            if (item->id == 0) {
                fn_1_46B4(cam, 30, 20.0f, 0.95f, 90.0f);
                omVibrate(player->no, 30, 7, 3);
            }
            item->unk4++;
            item->unk6 = 0;
        }
        break;
    case 12:
        t = (f32)item->unk6 / 15.0f;
        item->pos.y = 5.0 * (1.0 + sin(M_PI * (3.0f * (360.0f * t)) / 180.0));
        item->pos.y = item->pos.y * (1.0f - t);
        item->rot.z = 5.0 * sin(M_PI * (3.0f * (360.0f * t)) / 180.0);
        item->rot.z = item->rot.z * (1.0f - t);
        if (item->unk6 > 15) {
            item->unk4++;
            item->unk6 = 0;
        }
        break;
    case 13:
        if (item->unk6 > 15) {
            Hu3DModelAttrSet(item->mdlC, 1);
            item->unk4 = 20;
            item->unk6 = 0;
        }
        break;
    case 30:
        if (item->unk6 == 0) {
            se = fn_1_590(0x702);
            Hu3D3Dto2D(&item->pos, cam->cameraBit, &tmp);
            scr = tmp;
            p = &scr;
            fn_1_7C0(se, p, 0, 1);
        }
        t = (f32)item->unk6 / 30.0f;
        item->pos.y = 5.0 * (1.0 + sin(M_PI * (3.0f * (360.0f * t)) / 180.0));
        item->pos.y = item->pos.y * (1.0f - t);
        item->rot.z = 5.0 * sin(M_PI * (3.0f * (360.0f * t)) / 180.0);
        item->rot.z = item->rot.z * (1.0f - t);
        if (item->unk6 > 30) {
            item->pos.y = 0.0f;
            item->rot.z = 0.0f;
            item->unk4 = 20;
            item->unk6 = 0;
        }
        break;
    case 40:
        Hu3DMotionSpeedSet(item->mdlA, 1.0f);
        omVibrate(player->no, 30, 4, 4);
        item->unk4++;
        item->unk6 = 0;
        break;
    case 50:
        t = (f32)item->unk6 / 30.0f;
        item->rot.y = M767WRAP(1080.0f * t);
        Hu3DModelScaleSet(item->mdlA, 0.75f * (1.0f - t), 0.75f * (1.0f + t), 0.75f * (1.0f - t));
        Hu3DModelScaleSet(item->mdlB, 0.75f * (1.0f - t), 1.0f, 0.75f * (1.0f - t));
        if (item->unk6 >= 30) {
            item->unk4 = 0;
            item->unk6 = 0;
        }
        break;
    case 20:
    case 41:
    case 31:
        break;
    }
    player->flagE8 = 0;
    fn_1_AA70(item);
    Hu3DModelPosSetV(item->mdlA, &item->pos);
    Hu3DModelRotSetV(item->mdlA, &item->rot);
    Hu3DModelRotSet(item->mdlB, 0.0f, item->rot.y, 0.0f);
    item->unk6++;
}

/* Plays/pans an SE from a screen position: pan from x (640 wide), volume from y (480 high). */
void fn_1_7C0(s32 se, Vec *pos, s32 useVol, s32 usePan)
{
    f32 pan;
    f32 vol;
    f32 t;

    if (usePan) {
        pan = 2.0f * (pos->x / 576.0f - 0.5f);
        pan = 64.0f + 16.0f * pan;
        HuAudFXPanning(se, pan);
    }
    if (useVol) {
        t = pos->y / 480.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        vol = 104.0f + 23.0f * t;
        HuAudFXVolSet(se, vol);
    }
}

/* Quaternion rotating direction a onto direction b. */
void fn_1_DD8(Quaternion *out, Vec *a, Vec *b)
{
    Quaternion q;
    Vec cross;
    f32 dot;
    f32 s;

    PSVECCrossProduct(a, b, &cross);
    dot = PSVECDotProduct(a, b);
    if (((dot >= 0.0f) ? dot : -dot) < 0.9999999f) {
        s = sqrtf(2.0f * (1.0f + dot));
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


/* Player state machine (per frame, MAIN). States: 0 idle (walk to the goal object / item), 10-12 pick up (turn, grab),
 * 20-22 push the item (walk behind it, shove), 30-33 wait for the object, 40 hide, 50 fail (fn_1_7F18),
 * 60-72 the win cutscene (walk to the goal, spin the goal object, carry it, shrink it, celebrate).
 * Returns 1 on the frames where the cutscene steps 60/61 advance (the caller ignores it). */
s32 fn_1_5968(M767PLAYER *player)
{
    M767GAME *game = player->game;
    M767CAM *cam = &game->cam;
    M767SCENE *scene = &game->scene;
    M767STAGE *stage = &game->stage;
    M767INPUT *input = &player->sub;
    M767SCENESUB *sub = &scene->sub;
    M767ITEM *item;
    M767ITEM *best;
    Vec tmp;
    Vec dir;
    Vec scr;
    f32 mag;
    f32 bestMag;
    f32 t;
    f32 s;
    f32 dx;
    f32 dz;
    f32 pan;
    f32 vol;
    f32 shift;
    s32 ok;
    s32 ret;
    s32 follow;
    s32 hold;
    s32 i;

    {
        Vec pos = player->pos;
        Vec *pp = &pos;

        Hu3D3Dto2D(pp, cam->cameraBit, &scr);
    }
    t = 2.0f * (scr.x / 576.0f - 0.5f);
    t = M767CLAMP(t, -1.0f, 1.0f);
    pan = 64.0f + 16.0f * t;
    CharModelVoicePanSet(player->charNo, pan);
    t = scr.y / 480.0f;
    t = M767CLAMP(t, 0.0f, 1.0f);
    vol = 104.0f + 23.0f * t;
    CharModelVoiceVolSet(player->charNo, vol);

    ret = 0;
    bestMag = 99999.99f;
    best = NULL;
    for (i = 0; i < 5; i++) {
        item = &scene->item[i];
        PSVECSubtract(&player->pos, &item->pos, &dir);
        dir.y = 0.0f;
        mag = PSVECMag(&dir);
        if (mag < bestMag) {
            best = item;
            bestMag = mag;
        }
    }
    player->target = best;
    if (!player->target) {
        return 0;
    }
    if (player->flagD0 == 0 && player->flagD4 == 0) {
        fn_1_8CC0(&player->sub);
    }
    follow = 1;
    hold = 0;
    switch (player->state) {
    case 0:
        fn_1_7878(player);
        if (game->mode == 4) {
            if (player->unkD8 == 0) {
                PSVECSubtract(&sub->pos, &player->pos, &dir);
                dir.y = 0.0f;
                mag = PSVECMag(&dir);
                if (mag < 150.0f) {
                    player->rot.y = player->unk94;
                    player->state = 10;
                    player->unk8 = 0;
                }
            } else if (input->btnDown & 0x100) {
                dx = player->pos.x - player->target->pos.x;
                dz = player->pos.z - player->target->pos.z;
                if (M767ABS(M767WRAP(180.0f - player->unk94)) < 45.0f && M767ABS(dx) < 100.0f && dz >= 0.0f
                    && dz < 250.0f && player->target->unk4 == 0x14) {
                    player->rot.y = player->unk94;
                    player->state = 20;
                    player->unk8 = 0;
                }
            }
        }
        break;
    case 10:
        if (sub->state >= 0x14) {
            PSVECSubtract(&sub->pos, &player->pos, &dir);
            dir.y = 0.0f;
            mag = PSVECMag(&dir);
            if (mag) {
                PSVECNormalize(&dir, &dir);
            } else {
                dir.z = 1.0f;
            }
            if (fn_1_889C(player, &dir, 0.9f)) {
                player->unk9E = 0;
                player->unkA0 = 1;
                player->state++;
                player->unk8 = 0;
            }
        }
        break;
    case 11:
        player->unk9E = 10;
        player->unkA0 = 0;
        if (player->unk8 == 25) {
            player->unkD8 = 1;
        } else if (player->unk8 >= 30) {
            player->unk9E = 11;
            player->unkA0 = 1;
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 12:
        if (player->unk8 >= 30) {
            player->unk94 = player->unk98 = player->rot.y;
            player->state = 0;
            player->unk8 = 0;
        }
        break;
    case 20: {
        ok = 1;

        dx = player->pos.x - (player->target->pos.x - 18.0f);
        dz = player->pos.z - player->target->pos.z;
        if (M767ABS(dx) > 8.0f) {
            ok = 0;
            player->pos.x += (dx < 0.0f) ? 4.0f : -4.0f;
        }
        if (dz > 170.0f) {
            ok = 0;
            player->pos.z -= 8.0f;
        }
        {
            Vec v = { 0.0f, 0.0f, -1.0f };
            Vec *p = &v;

            dir = *p;
        }
        if (fn_1_889C(player, &dir, 0.9f) == 0) {
            ok = 0;
        }
        player->unk9E = 12;
        player->unkA0 = 1;
        if (ok) {
            player->pos.x = player->target->pos.x - 18.0f;
            player->pos.z = 170.0f + player->target->pos.z;
            player->rot.y = 180.0f;
            player->unk9E = 15;
            player->unkA0 = 0;
            player->state++;
            player->unk8 = 0;
        }
        break;
    }
    case 21:
        follow = 0;
        if (player->unk8 == 20) {
            Hu3DModelAttrSet(player->mdl, 0x40000002);
            if (player->target->unk4 == 0x14) {
                if (sub->unk8 == player->target->order) {
                    sub->state = 0x28;
                    sub->unk6 = 0;
                    player->state = 30;
                    player->unk8 = 0;
                    break;
                } else {
                    player->target->unk4 = 30;
                    player->target->unk6 = 0;
                }
            }
        }
        if (player->unk8 == 0x28) {
            Hu3DModelAttrReset(player->mdl, 0x40000002);
        }
        if (player->unk8 < 20) {
            sub->rot.z = fn_1_1668(-90.0f, sub->rot.z, 0.5f);
        } else if (player->unk8 < 0x28) {
            sub->rot.z = fn_1_1668(90.0f, sub->rot.z, 0.5f);
        }
        if (player->unk8 < 20) {
            sub->rot.x = fn_1_1668(-90.0f, sub->rot.x, 0.7f);
        } else if (player->unk8 > 0x28) {
            sub->rot.x = fn_1_1668(0.0f, sub->rot.x, 0.7f);
            sub->rot.z = fn_1_1668(0.0f, sub->rot.z, 0.5f);
        }
        if (player->unk8 > 15 && player->unk8 < 0x28) {
            hold = 1;
        }
        if (player->unk8 > 0x32) {
            player->unk9E = 11;
            player->unkA0 = 1;
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 22:
        follow = 0;
        if (player->unk8 > 5) {
            player->unk94 = player->unk98 = player->rot.y;
            player->state = 0;
            player->unk8 = 0;
        }
        break;
    case 30:
        player->state++;
        player->unk8 = 0;
        /* fallthrough */
    case 31:
        follow = 0;
        hold = 1;
        if (player->unk8 > 5) {
            player->target->unk4 = 0x28;
            player->target->unk6 = 0;
            player->unkD8 = player->unkDC = 0;
            player->unk9E = 0;
            player->unkA0 = 1;
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 32:
        if (player->unk8 > 0x2d) {
            player->unk9E = 11;
            player->unkA0 = 1;
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 33:
        if (player->unk8 > 0x1e) {
            player->unk94 = player->unk98 = player->rot.y;
            if (player->flagD4 == 0) {
                player->state = 0;
                player->unk8 = 0;
            } else {
                player->state = 0x3c;
                player->unk8 = 0;
            }
        }
        break;
    case 40:
        Hu3DModelAttrSet(player->mdl, 1);
        break;
    case 50:
        if (fn_1_7F18(player)) {
            player->state = 0x5a;
            player->unk8 = 0;
        }
        break;
    case 60:
        if (player->unkD8 && player->unkDC) {
            ret = 1;
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 61:
        if (player->unk8 >= 0x28) {
            ret = 1;
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 62: {
        tmp = (Vec){ 0.0f, 0.0f, -550.0f };
        PSVECSubtract(&tmp, &player->pos, &dir);
        dir.y = 0.0f;
        mag = PSVECMag(&dir);
        if (mag < 20.0f) {
            player->state++;
            player->unk8 = 0;
        } else {
            PSVECNormalize(&dir, &dir);
            fn_1_889C(player, &dir, 0.94f);
            player->unk9E = 13;
            player->unkA0 = 1;
            PSVECScale(&dir, &dir, 12.0f);
            PSVECAdd(&player->pos, &dir, &player->pos);
        }
        break;
    }
    case 63: {
        dir = (Vec){ 0.0f, 0.0f, -1.0f };
        if (fn_1_889C(player, &dir, 0.9f)) {
            player->unk9E = 11;
            player->unkA0 = 1;
            player->state++;
            player->unk8 = 0;
        } else {
            player->unk9E = 12;
            player->unkA0 = 1;
        }
        break;
    }
    case 64:
        if (game->unk3BC != 0) {
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 65: {
        tmp = (Vec){ 0.0f, 0.0f, -1250.0f };
        PSVECSubtract(&tmp, &player->pos, &dir);
        dir.y = 0.0f;
        mag = PSVECMag(&dir);
        if (mag < 20.0f) {
            player->unk9E = 14;
            player->unkA0 = 0;
            player->state++;
            player->unk8 = 0;
        } else {
            PSVECNormalize(&dir, &dir);
            fn_1_889C(player, &dir, 0.94f);
            player->unk9E = 13;
            player->unkA0 = 1;
            PSVECScale(&dir, &dir, 12.0f);
            PSVECAdd(&player->pos, &dir, &player->pos);
        }
        break;
    }
    case 66:
        if (player->unk8 == 14) {
            player->unk9E = 0;
            player->unkA0 = 1;
            player->unkD8 = player->unkDC = 0;
            sub->state = 0x32;
            fn_1_590(0x6F6);
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 67:
        t = (f32)player->unk8 / 45.0f;
        t = M767CLAMP(t, 0.0f, 1.0f);
        sub->rot.z = 630.0f * t;
        tmp = (Vec){ 0.0f, 460.0f, -1600.0f };
        PSVECSubtract(&tmp, &sub->pos, &dir);
        mag = PSVECMag(&dir);
        if (player->unk8 > 60) {
            sub->pos = tmp;
            player->state++;
            player->unk8 = 0;
        } else {
            PSVECNormalize(&dir, &dir);
            PSVECScale(&dir, &dir, 10.0f);
            PSVECAdd(&sub->pos, &dir, &sub->pos);
            if (player->unk8 > 30) {
                dir = (Vec){ 0.0f, 0.0f, 1.0f };
                fn_1_1784(sub->mdlA, 1, &dir, 0.1f);
            }
            s = 0.25f + 0.75f * t;
            Hu3DModelScaleSet(sub->mdlA, s, s, s);
        }
        break;
    case 68:
        t = (f32)player->unk8 / 30.0f;
        t = M767CLAMP(t, 0.0f, 1.0f);
        sub->pos.z = -1600.0f + -300.0f * t;
        dir = (Vec){ 0.0f, 0.0f, 1.0f };
        fn_1_889C(player, &dir, 0.9f);
        if (player->unk8 > 60) {
            player->unk9E = 7;
            player->unkA0 = 0;
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 69:
        sub->rot.z = M767CLAMP(sub->rot.z - 10.0f, -90.0f, 90.0f);
        if (player->unk8 > 45) {
            fn_1_590(0x6F7);
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 70:
        t = (f32)player->unk8 / 30.0f;
        t = M767CLAMP(t, 0.0f, 1.0f);
        s = 1.0f - t;
        Hu3DModelScaleSet(sub->mdlA, s, s, s);
        if (player->unk8 > 45) {
            sub->state = 0;
            Hu3DModelAttrSet(stage->mdl4A, 0x40000004);
            Hu3DMotionSpeedSet(stage->mdl4A, 1.0f);
            fn_1_590(0x6F8);
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 71:
        if (player->unk8 == 22) {
            fn_1_590(0x6F4);
        } else if (player->unk8 > 0x5a) {
            if (player->charNo == 0) {
                player->unk9C = player->unk9E = 1;
                Hu3DModelAttrReset(player->mdl, 0x40000001);
                Hu3DMotionSet(player->mdl, player->motion[player->unk9C]);
                CharMotionSet(player->charNo, player->obj->mtnId[player->unk9C]);
            }
            player->state++;
            player->unk8 = 0;
        }
        break;
    case 72: {
        dir = (Vec){ 0.0f, 0.0f, -1.0f };
        fn_1_889C(player, &dir, 0.9f);
        tmp = (Vec){ 0.0f, 0.0f, -4000.0f };
        PSVECSubtract(&tmp, &player->pos, &dir);
        dir.y = 0.0f;
        mag = PSVECMag(&dir);
        if (mag < 20.0f) {
            player->unk9E = 0;
            player->unkA0 = 1;
            player->state = 0x5a;
            player->unk8 = 0;
        } else {
            PSVECNormalize(&dir, &dir);
            player->unk9E = 2;
            player->unkA0 = 1;
            PSVECScale(&dir, &dir, 12.0f);
            PSVECAdd(&player->pos, &dir, &player->pos);
        }
        break;
    }
    case 90:
        break;
    }
    if (player->unk9C != player->unk9E && Hu3DMotionShiftIDGet(player->mdl) < 0) {
        shift = 4.0f;
        player->unk9C = player->unk9E;
        Hu3DModelAttrReset(player->mdl, 0x40000001);
        Hu3DMotionShiftSet(player->mdl, player->obj->mtnId[player->unk9C], 0.0f, shift, (player->unkA0 != 0) ? 0x40000001 : 0);
    }
    if (player->unkD8 != 0 && sub->state != 0 && sub->state != 0x3C) {
        if (hold == 0) {
            Mtx hm;

            Hu3DModelObjMtxGet(player->mdl, CharModelItemHookGet(player->charNo, 2, 0), hm);
            tmp.x = hm[0][3];
            tmp.y = hm[1][3];
            tmp.z = hm[2][3];
            PSVECSubtract(&tmp, &sub->pos, &dir);
            mag = PSVECMag(&dir);
            if (player->unkDC == 0 && mag > 20.0f) {
                PSVECScale(&dir, &dir, 0.2f);
            } else if (player->unkDC == 0) {
                player->unkDC = 1;
                dir = (Vec){ 0.0f, -1.0f, 0.0f };
                if (sub->unk10 != 0) {
                    fn_1_1784(sub->mdlA, 1, &dir, 1.0f);
                } else {
                    fn_1_1784(sub->mdlB, 1, &dir, 1.0f);
                }
            }
            PSVECAdd(&sub->pos, &dir, &sub->pos);
            if (sub->pos.y <= 70.0f) {
                sub->pos.y = 70.0f;
            }
        } else {
            tmp.x = player->target->pos.x;
            tmp.y = 78.0f + player->target->pos.y;
            tmp.z = 100.0f + player->target->pos.z;
            PSVECSubtract(&tmp, &sub->pos, &dir);
            mag = PSVECMag(&dir);
            PSVECScale(&dir, &dir, 0.2f);
            PSVECAdd(&sub->pos, &dir, &sub->pos);
        }
        if (follow) {
            if (player->unkDC != 0) {
                sub->rot.y = M767WRAP(180.0f + player->rot.y);
            } else {
                dir = (Vec){ 0.0f, -1.0f, 0.0f };
                t = (player->state >= 0x14 && player->state < 0x1e) ? 0.4f : 0.1f;
                if (sub->unk10 != 0) {
                    fn_1_1784(sub->mdlA, 1, &dir, t);
                } else {
                    fn_1_1784(sub->mdlB, 1, &dir, t);
                }
                sub->rot.y = fn_1_1668(M767WRAP(180.0f + player->rot.y), sub->rot.y, 0.9f);
            }
        }
    }
    player->pos.x = M767CLAMP(player->pos.x, -600.0f, 600.0f);
    if (game->mode == 4) {
        player->pos.z = M767CLAMP(player->pos.z, -600.0f, 600.0f);
    }
    omSetTra(player->obj, player->pos.x, player->pos.y, player->pos.z);
    omSetRot(player->obj, player->rot.x, player->rot.y, player->rot.z);
    player->posPrev = player->pos;
    player->unk8++;
    return ret;
}

/* Turns the model so that its local axis (0 = x, 1 = y, 2 = z) points toward dir by factor t. */
void fn_1_1784(s16 model, s16 axis, Vec *dir, f32 t)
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
    fn_1_DD8(&qDelta, &cur, dir);
    C_QUATMtx(&qCur, *m);
    PSQUATMultiply(&qDelta, &qCur, &qRes);
    C_QUATSlerp(&qCur, &qRes, &qRes, t);
    PSMTXQuat(res, &qRes);
    PSMTXCopy(res, *m);
}

/* Turns the player toward the direction (dir->x, dir->z). Returns 1 once it faces it. */
s32 fn_1_889C(M767PLAYER *player, Vec *dir, f32 t)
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
        player->unk9E = 1;
        player->unkA0 = 1;
        player->rot.y = fn_1_1668(heading, player->rot.y, t);
    } else {
        player->unk9E = 0;
        player->unkA0 = 1;
        done = 1;
    }
    return done;
}

/* Pushes the player out of an active item. */
void fn_1_AA70(M767ITEM *item)
{
    M767SCENE *scene = item->scene;
    M767GAME *game = scene->game;
    M767PLAYER *player = &game->player[0];
    M767CAM *cam = &game->cam;
    f32 pushX;
    f32 pushZ;
    f32 dx;
    f32 dz;

    if (item->unk4 != 0) {
        pushZ = 99999.99f;
        pushX = pushZ;
        dx = player->pos.x - item->pos.x;
        dz = player->pos.z - item->pos.z;
        if (M767ABS(dx) < 160.0f) {
            pushX = (dx < 0.0f) ? (-160.0f - dx) : (160.0f - dx);
        }
        if (dz < 0.0f && dz > -250.0f) {
            pushZ = -250.0f - dz;
        }
        if (dz >= 0.0f && dz < 160.0f) {
            pushZ = 160.0f - dz;
        }
        if (M767ABS(pushX) < 1000.0f && M767ABS(pushZ) < 1000.0f) {
            if (M767ABS(pushX) < M767ABS(pushZ)) {
                player->pos.x += pushX;
            } else {
                player->pos.z += pushZ;
            }
            if (M767ABS(pushX) || M767ABS(pushZ)) {
                player->flagE8 = 1;
            }
        }
    }
}

/* COM steering toward an item: sets the stick direction (-1, 0, 1) per axis. Returns 1 when arrived. */
s32 fn_1_9638(M767INPUT *input, M767ITEM *item, f32 *outX, f32 *outZ)
{
    M767PLAYER *player = input->player;
    M767GAME *game = player->game;
    M767SCENE *scene = &game->scene;
    M767SCENESUB *sub = &scene->sub;
    Vec diff;
    Vec target;
    f32 tx;
    f32 tz;
    f32 dist;
    f32 bestX;
    f32 bestZ;
    f32 dx;
    f32 dz;
    s32 nearX;
    s32 nearZ;
    s32 i;

    *outX = *outZ = 0.0f;
    tx = item->pos.x;
    tz = (item->pos.z < 0.0f) ? -20.0f : 480.0f;
    {
        Vec t = { 0.0f, 0.0f, 0.0f };
        Vec *p;

        t.x = tx;
        t.z = tz;
        p = &t;
        target = *p;
    }
    PSVECSubtract(&target, &player->pos, &diff);
    diff.y = 0.0f;
    dist = PSVECMag(&diff);
    if (dist < 40.0f) {
        return 1;
    }
    bestZ = 99999.99f;
    bestX = bestZ;
    for (i = 0; i < 3; i++) {
        dx = player->pos.x - lbl_1_data_4A4[i];
        if (M767ABS(dx) < M767ABS(bestX)) {
            bestX = dx;
        }
    }
    for (i = 0; i < 2; i++) {
        dz = player->pos.z - lbl_1_data_4B0[i];
        if (M767ABS(dz) < M767ABS(bestZ)) {
            bestZ = dz;
        }
    }
    nearX = M767ABS(bestX) <= 20.0f;
    nearZ = M767ABS(bestZ) <= 20.0f;
    if (!nearX && !nearZ) {
        if (M767ABS(bestX) < M767ABS(bestZ)) {
            *outX = (bestX < 0.0f) ? 1.0f : -1.0f;
        } else {
            *outZ = (bestZ < 0.0f) ? 1.0f : -1.0f;
        }
    } else if (nearX && nearZ) {
        if (M767ABS(tz - player->pos.z) > 100.0f) {
            *outZ = (tz > player->pos.z) ? 1.0f : -1.0f;
        } else {
            *outX = (tx > player->pos.x) ? 1.0f : -1.0f;
        }
    } else if (nearX && !nearZ) {
        *outZ = (tz > player->pos.z) ? 1.0f : -1.0f;
    } else {
        if (M767ABS(tz - player->pos.z) > 100.0f) {
            *outX = (bestX < 0.0f) ? 1.0f : -1.0f;
        } else {
            *outX = (tx > player->pos.x) ? 1.0f : -1.0f;
        }
    }
    return 0;
}

#define M767DBG_PRINT_BLOCK(px, py) \
    print8((px), (py), 1.5f, lbl_1_data_24C, p0.x); \
    print8((px), (py) + 12, 1.5f, lbl_1_data_252, p0.y); \
    print8((px), (py) + 24, 1.5f, lbl_1_data_258, p0.z); \
    print8((px), (py) + 36, 1.5f, lbl_1_data_25E, t0.x); \
    print8((px), (py) + 48, 1.5f, lbl_1_data_264, t0.y); \
    print8((px), (py) + 60, 1.5f, lbl_1_data_26A, t0.z); \
    print8((px), (py) + 72, 1.5f, lbl_1_data_270, lbl_1_data_248)

/* Debug free camera: pad drives the camera pos/target and FOV, then prints the values. */
void fn_1_46E0(M767CAM *cam)
{
    M767GAME *game = cam->game;
    Vec diff;
    Vec base = cam->targetBase;
    Vec p0;
    Vec t0;
    Mtx rotY;
    Mtx rotX;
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
        dx = (M767ABS(dx) < 0.1f) ? 0.0f : dx;
        dy = (M767ABS(dy) < 0.1f) ? 0.0f : dy;
        PSMTXRotRad(rotY, 'Y', 0.05f * dx);
        PSMTXRotRad(rotX, 'X', 0.05f * dy);
        PSMTXMultVec(rotY, &diff, &diff);
        PSMTXMultVec(rotX, &diff, &diff);
        PSVECAdd(&diff, &base, &base);
        cam->pos = base;
        cam->posBase = cam->pos;
        cam->targetBase = cam->target;
        if (HuPadBtn[0] & 0x800) {
            lbl_1_data_248 = (0.2f + lbl_1_data_248 > 90.0f) ? 90.0f
                : ((0.2f + lbl_1_data_248 < 0.0f) ? 0.0f : 0.2f + lbl_1_data_248);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_248, 20.0f, 50000.0f, 1.2f);
        } else if (HuPadBtn[0] & 0x400) {
            lbl_1_data_248 = (lbl_1_data_248 - 0.2f > 90.0f) ? 90.0f
                : ((lbl_1_data_248 - 0.2f < 0.0f) ? 0.0f : lbl_1_data_248 - 0.2f);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_248, 20.0f, 50000.0f, 1.2f);
        }
    }
    p0 = cam->posBase;
    t0 = cam->targetBase;
    base = game->player[0].pos;
    PSVECAdd(&p0, &base, &p0);
    PSVECAdd(&t0, &base, &t0);
    fontcolor = 0;
    M767DBG_PRINT_BLOCK(0x1BB, 0x150);
    fontcolor = 0;
    M767DBG_PRINT_BLOCK(0x1B5, 0x150);
    fontcolor = 0;
    M767DBG_PRINT_BLOCK(0x1B8, 0x152);
    fontcolor = 0;
    M767DBG_PRINT_BLOCK(0x1B8, 0x14E);
    fontcolor = 7;
    M767DBG_PRINT_BLOCK(0x1B8, 0x150);
}

#define M767WRAPD(x) (((x) > 180.0) ? ((x) - 360.0) : (((x) <= -180.0) ? (360.0 + (x)) : (x)))

/* Human walking: the stick gives a heading and a speed, the player turns toward the heading and moves. */
void fn_1_7878(M767PLAYER *player)
{
    M767GAME *game = player->game;
    M767INPUT *input = &player->sub;
    Vec mv;
    f32 len2;
    f32 heading;
    f32 scale;

    len2 = (f32)input->stickX * (f32)input->stickX + (f32)input->stickY * (f32)input->stickY;
    player->speed = 10.0f * (sqrtf(len2) / 56.0f);
    heading = 0.0f;
    if (player->speed >= 0.001f) {
        heading = M767WRAPD(180.0 * (atan2(input->stickX, -input->stickY) / M_PI));
    }
    if (game->mode != 4) {
        player->speed = 0.0f;
    }
    player->unk9E = (player->unkD8 != 0) ? 11 : 0;
    player->unkA0 = 1;
    if (player->speed >= 0.001f) {
        if (player->speed > 6.0f) {
            player->unk9E = (player->unkD8 != 0) ? 13 : 2;
            player->unkA0 = 1;
        } else {
            player->unk9E = (player->unkD8 != 0) ? 12 : 1;
            player->unkA0 = 1;
        }
        player->unk98 = heading;
    }
    player->unk94 = fn_1_1668(player->unk98, player->unk94, 0.4f);
    scale = 1.0f;
    mv.x = scale * (player->speed * sin(M_PI * player->unk94 / 180.0));
    mv.z = scale * (player->speed * cos(M_PI * player->unk94 / 180.0));
    player->pos.x += mv.x;
    player->pos.z += mv.z;
    player->rot.y = player->unk94;
}

/* COM brain: picks the nearest active item, walks to it (fn_1_9638), presses A, and fakes a smoothed stick. */
void fn_1_8CC0(M767INPUT *input)
{
    M767PLAYER *player = input->player;
    M767GAME *game = player->game;
    M767SCENE *scene = &game->scene;
    M767SCENESUB *sub = &scene->sub;
    M767ITEM *item;
    Vec dir;
    f32 outX;
    f32 outZ;
    f32 mag;
    f32 smooth;
    f32 best;
    s32 i;
    s16 idx;
    s32 lim;

    if (!input->iscom) {
        fn_1_9CD4(input);
        return;
    }
    input->stickX = 0;
    input->stickY = 0;
    input->btnDown = 0;
    input->btn = 0;
    outX = outZ = 0.0f;
    switch (input->state) {
    case 0:
        if (sub->state == 0x14) {
            PSVECSubtract(&sub->pos, &player->pos, &dir);
            dir.y = 0.0f;
            mag = PSVECMag(&dir);
            if (M767ABS(mag) >= 30.0f) {
                PSVECNormalize(&dir, &dir);
                outX = dir.x;
                outZ = dir.z;
            }
        } else if (player->unkD8) {
            memset(input->used, 0, sizeof(input->used));
            input->state = 10;
            input->timer = 0;
        }
        break;
    case 10:
        best = 99999.99f;
        idx = -1;
        for (i = 0; i < 5; i++) {
            if (input->used[i] == 0 && scene->item[i].unk4 == 0x14) {
                item = &scene->item[i];
                PSVECSubtract(&player->pos, &item->pos, &dir);
                dir.y = 0.0f;
                if (input->level == 0) {
                    dir.x *= 0.75f;
                }
                if (input->level == 3) {
                    dir.x *= (frand() % 0xFFFF) / 65535.0f;
                    dir.z *= (frand() % 0xFFFF) / 65535.0f;
                }
                mag = PSVECMag(&dir);
                if (mag < best) {
                    idx = i;
                    best = mag;
                }
            }
        }
        if (idx >= 0) {
            input->target = idx;
            input->state++;
            input->timer = 0;
        }
        break;
    case 11:
        if (fn_1_9638(input, &scene->item[input->target], &outX, &outZ)) {
            input->state++;
            input->timer = 0;
        }
        break;
    case 12:
        if (M767ABS(M767WRAP(180.0f - player->rot.y)) > 20.0f) {
            outZ = -1.0f;
        } else {
            input->state++;
            input->timer = 0;
        }
        break;
    case 13:
        input->btnDown |= 0x100;
        if (scene->item[input->target].unk4 == 0x1E) {
            if (input->level == 3) {
                memset(input->used, 0, sizeof(input->used));
            }
            input->used[input->target] = 1;
            if (input->level == 3 || input->level == 2) {
                input->state++;
            } else {
                input->state = 10;
            }
            input->timer = 0;
        }
        if (scene->item[input->target].unk4 == 0x28 || scene->item[input->target].unk4 == 0x29) {
            memset(input->used, 0, sizeof(input->used));
            if (input->level == 3 || input->level == 2) {
                input->state++;
            } else {
                input->state = 10;
            }
            input->timer = 0;
        }
        break;
    case 14:
        if (input->level == 3) {
            lim = 30;
        } else {
            lim = 15;
        }
        if (input->timer > lim) {
            input->state = 10;
            input->timer = 0;
        }
        break;
    }
    smooth = 0.2f;
    input->fx += smooth * (outX - input->fx);
    input->fy += smooth * (outZ - input->fy);
    input->fx = M767CLAMP(input->fx, -1.0f, 1.0f);
    input->fy = M767CLAMP(input->fy, -1.0f, 1.0f);
    input->stickX = (s8)(56.0f * input->fx);
    input->stickY = (s8)(56.0f * -input->fy);
    input->timer++;
}

/* Burst of particles around a position: two rings of 6 (spaced 60 degrees, the second offset by 30), size by type 0..2. */
void fn_1_AEBC(s16 cameraBit, Vec *pos, s16 type)
{
    f32 spd;
    s16 i;

    if (type == 0) {
        spd = 4.5f;
        for (i = 0; i < 6; i++) {
            lbl_1_data_5C0.vel.x = spd * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            lbl_1_data_5C0.vel.y = 2.0f;
            lbl_1_data_5C0.vel.z = spd * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            fn_1_B888(cameraBit, pos->x, pos->y, pos->z, 100.0f, &lbl_1_data_5C0);
        }
        for (i = 0; i < 6; i++) {
            lbl_1_data_5C0.vel.x = spd * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            lbl_1_data_5C0.vel.y = 2.0f;
            lbl_1_data_5C0.vel.z = spd * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            fn_1_B888(cameraBit, pos->x, pos->y, pos->z, 90.0f, &lbl_1_data_5C0);
        }
    } else if (type == 1) {
        spd = 1.0f;
        for (i = 0; i < 6; i++) {
            lbl_1_data_5C0.vel.x = spd * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            lbl_1_data_5C0.vel.y = 2.0f;
            lbl_1_data_5C0.vel.z = spd * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            fn_1_B888(cameraBit, pos->x, pos->y, pos->z, 80.0f, &lbl_1_data_5C0);
        }
        for (i = 0; i < 6; i++) {
            lbl_1_data_5C0.vel.x = spd * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            lbl_1_data_5C0.vel.y = 2.5f;
            lbl_1_data_5C0.vel.z = spd * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            fn_1_B888(cameraBit, pos->x, pos->y, pos->z, 70.0f, &lbl_1_data_5C0);
        }
    } else {
        spd = 0.5f;
        for (i = 0; i < 6; i++) {
            lbl_1_data_5C0.vel.x = spd * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            lbl_1_data_5C0.vel.y = 2.0f;
            lbl_1_data_5C0.vel.z = spd * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            fn_1_B888(cameraBit, pos->x, pos->y, pos->z, 40.0f, &lbl_1_data_5C0);
        }
        for (i = 0; i < 6; i++) {
            lbl_1_data_5C0.vel.x = spd * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            lbl_1_data_5C0.vel.y = 2.5f;
            lbl_1_data_5C0.vel.z = spd * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            fn_1_B888(cameraBit, pos->x, pos->y, pos->z, 30.0f, &lbl_1_data_5C0);
        }
    }
}

/* Fail (hit) sequence: squash and bounce sequence after a hit; sets flagB4 once the flattened model is shown. */
s32 fn_1_7F18(M767PLAYER *player)
{
    f32 t;
    f32 sx;
    f32 sy;

    switch (player->unk6) {
        case 0:
            omVibrate(player->no, 30, 20, 0);
            CharFXPlay(player->charNo, 0x204);
            player->unk9E = 0;
            player->unkA0 = 1;
            Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
            player->unk6++;
            player->unkA = 0;
        case 1:
            t = (f32)player->unkA / 15.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            sx = 1.0f + 0.5f * t;
            sy = 0.05f + 0.95f * (1.0f - t);
            Hu3DModelScaleSet(player->mdl, sx, sy, sx);
            if (player->unkA >= 15) {
                Hu3DMotionClusterSpeedSet(player->mdlE0, 0, 2.0f);
                Hu3DMotionClusterTimeSet(player->mdlE0, 0, 0.0f);
                Hu3DModelClusterAttrReset(player->mdlE0, 0, 0xC0000001);
                Hu3DModelClusterAttrSet(player->mdlE0, 0, 0xC0000002);
                Hu3DModelAttrReset(player->mdlE0, 1);
                Hu3DModelScaleSet(player->mdlE0, 0.0f, 1.0f, 0.0f);
                Hu3DModelScaleSet(player->mdl, 1.05f, 0.05f, 1.05f);
                Hu3DModelPosSet(player->mdlE0, player->pos.x, 10.0f + player->pos.y, player->pos.z);
                Hu3DModelRotSet(player->mdlE0, 0.0f, player->rot.y, 0.0f);
                player->flagD0 = 1;
                player->unk6++;
                player->unkA = 0;
            }
            break;
        case 2:
            t = (f32)player->unkA / 4.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            Hu3DModelScaleSet(player->mdlE0, t, 1.0f, t);
            t = (f32)player->unkA / 8.0f;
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
            Hu3DModelPosSet(player->mdlE0, player->pos.x, 10.0f + player->pos.y, player->pos.z);
            if (player->unkA >= 15) {
                Hu3DModelAttrSet(player->mdl, 1);
                Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                player->unkCC = sqrtf(150.0f);
                player->unk6++;
                player->unkA = 0;
            }
            break;
        case 3:
            break;
    }
    player->unkA++;
    return 0;
}
