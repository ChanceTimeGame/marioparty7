#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/gamework.h"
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

/* m765: 4 player minigame, no timer (maxTime 0). Work structs are guesses from field use. The
 * game work lives in lbl_1_bss_0 and is 0x194C bytes. */

extern void *memset(void *dst, int val, u32 n);

struct M765Game_s;
struct M765Player_s;

/* Particle parameters, 0x3C bytes. */
typedef struct M765EffParam_s {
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
    /* 0x38 */ s16 slot; /* particle model slot (0 or 1) */
    /* 0x3A */ u8 unk3A[2];
} M765EFFPARAM; /* size 0x3C */

/* Small object work (stage->obj44[i]), 0x44 bytes. */
struct M765Obj90_s;
typedef struct M765Obj44_s {
    /* 0x00 */ struct M765Stage_s *stage;
    /* 0x04 */ s16 state; /* 0 start, 1 grow, 2 fly (can hit), 3 end */
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s32 timer;
    /* 0x0C */ s32 active; /* launched by an obj90 */
    /* 0x10 */ s16 idx;
    /* 0x12 */ s16 mdl;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ Vec vel;
    /* 0x38 */ struct M765Obj90_s *launcher;
    /* 0x3C */ MGACTOR *col; /* collision actor */
    /* 0x40 */ s16 idx2;
    /* 0x42 */ u8 unk42[2];
} M765OBJ44; /* size 0x44 */

/* Large object work (stage->obj90[i]), 0x90 bytes. */
typedef struct M765Obj90_s {
    /* 0x00 */ struct M765Stage_s *stage;
    /* 0x04 */ s16 state; /* 0 init, 20 wait, 30 track, 40 aim, 41 recoil */
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ s32 timer;
    /* 0x0C */ u8 unkC[4];
    /* 0x10 */ s32 shootTimer; /* frames on screen, forces a shot after 300 */
    /* 0x14 */ s16 idx;
    /* 0x16 */ s16 id; /* rail model id, -1 when unused */
    /* 0x18 */ char name[0x10];
    /* 0x28 */ s16 mdl28;
    /* 0x2A */ s16 mdl2A;
    /* 0x2C */ s16 mdl2C;
    /* 0x2E */ u8 unk2E[2];
    /* 0x30 */ f32 unk30; /* rail position 0..1 */
    /* 0x34 */ Vec pos;
    /* 0x40 */ Vec posOld;
    /* 0x4C */ f32 sway; /* rail speed */
    /* 0x50 */ s16 dir;
    /* 0x52 */ u8 unk52[2];
    /* 0x54 */ struct M765Player_s *target;
    /* 0x58 */ Vec pos58; /* muzzle */
    /* 0x64 */ s16 mdl64;
    /* 0x66 */ u8 unk66[2];
    /* 0x68 */ Vec pos68; /* aim marker */
    /* 0x74 */ Vec pos74;
    /* 0x80 */ s32 flag80;
    /* 0x84 */ f32 aimY;
    /* 0x88 */ s16 vis; /* 0..20 on screen fade */
    /* 0x8A */ u8 unk8A[2];
    /* 0x8C */ s32 se;
} M765OBJ90; /* size 0x90 */

/* Floor tile work (stage->idA[i], stage->idB[i]), 0x24 bytes. */
typedef struct M765Tile_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s16 mdl;
    /* 0x06 */ s16 slot; /* pooled model (stage->mdlA/mdlB) while on screen, else -1 */
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec rot;
    /* 0x20 */ s16 link[2];
} M765TILE; /* size 0x24 */

/* Stage work (game->stage), 0x13A8 bytes. */
typedef struct M765Stage_s {
    /* 0x000 */ struct M765Game_s *game;
    /* 0x004 */ s16 unk4;
    /* 0x006 */ u8 unk6[2];
    /* 0x008 */ s32 timer; /* frames spent in MAIN */
    /* 0x00C */ s32 frame;
    /* 0x010 */ s16 mdl10; /* animated rail model with the "camea_cube" object */
    /* 0x012 */ u8 unk12[2];
    /* 0x014 */ Vec objPos; /* position of "camea_cube" */
    /* 0x020 */ M765OBJ90 obj90[3];
    /* 0x1D0 */ M765OBJ44 obj44[9];
    /* 0x434 */ s16 mdlA[12];
    /* 0x44C */ s16 mdlB[12];
    /* 0x464 */ s16 idA[12]; /* tile ids matched against actor->colMesh */
    /* 0x47C */ s16 idB[12];
    /* 0x494 */ M765TILE tileA[50];
    /* 0xB9C */ M765TILE tileB[50];
    /* 0x12A4 */ s16 mdl12A4;
    /* 0x12A6 */ s16 mdlGround;
    /* 0x12A8 */ ANIMDATA *sparkAnim;
    /* 0x12AC */ s16 mdlSpark; /* particle model */
    /* 0x12AE */ u8 unk12AE[2];
    /* 0x12B0 */ Vec hitPos[4];
    /* 0x12E0 */ s16 sparkT[80]; /* 4 groups of 20 particle timers */
    /* 0x1380 */ s16 sparkCount;
    /* 0x1382 */ u8 unk1382[2];
    /* 0x1384 */ Vec sparkCenter;
    /* 0x1390 */ s16 hitUsed[4];
    /* 0x1398 */ s16 mdl1398[4];
    /* 0x13A0 */ f32 unk13A0;
    /* 0x13A4 */ s16 light;
    /* 0x13A6 */ u8 unk13A6[2];
} M765STAGE; /* size 0x13A8 */

/* Camera work (game->cam), 0xA4 bytes. */
typedef struct M765Cam_s {
    /* 0x00 */ struct M765Game_s *game;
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
} M765CAM; /* size 0xA4 */

/* Object work (game->scene), 0x54 bytes. Fields are model ids. */
typedef struct M765Scene_s {
    /* 0x00 */ struct M765Game_s *game;
    /* 0x04 */ s16 mdl04;
    /* 0x06 */ s16 mdl06;
    /* 0x08 */ s16 mdl08;
    /* 0x0A */ s16 mdl0A;
    /* 0x0C */ s16 mdl0C;
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s16 mdlA[2];
    /* 0x14 */ u8 unk14[2];
    /* 0x16 */ s16 mdlB[2];
    /* 0x1A */ s16 mdl1A;
    /* 0x1C */ s16 mdl1C[10];
    /* 0x30 */ s16 mdl30;
    /* 0x32 */ s16 mdl32[3];
    /* 0x38 */ s16 mdl38;
    /* 0x3A */ s16 mdl3A[2];
    /* 0x3E */ s16 mdl3E[2];
    /* 0x42 */ s16 mdl42;
    /* 0x44 */ s16 mdl44;
    /* 0x46 */ s16 mot[7];
} M765SCENE; /* size 0x54 */

/* Input work (player->input), 0x4C bytes. Human pad or COM brain. */
typedef struct M765Input_s {
    /* 0x00 */ struct M765Player_s *player;
    /* 0x04 */ s32 state; /* COM flag at init */
    /* 0x08 */ s16 level; /* COM level, 0 hardest .. 3 easiest */
    /* 0x0A */ s16 aiState; /* 0 decide, 1 move, 10 act */
    /* 0x0C */ s16 step; /* action step while aiState is 10 */
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s32 counter;
    /* 0x14 */ s32 tick; /* frames in the action machine */
    /* 0x18 */ s16 delay;
    /* 0x1A */ s16 tile; /* next floor tile id, 1000 = the final bridge */
    /* 0x1C */ f32 target; /* random per level, then screen y to act at */
    /* 0x20 */ Vec goal; /* world position to walk to */
    /* 0x2C */ s32 flag; /* jump went down */
    /* 0x30 */ s32 blocked; /* a big object is close */
    /* 0x34 */ f32 dirX; /* smoothed stick */
    /* 0x38 */ f32 dirZ;
    /* 0x3C */ s32 stickX;
    /* 0x40 */ s32 stickY;
    /* 0x44 */ s32 btn;
    /* 0x48 */ s32 btnDown;
} M765INPUT; /* size 0x4C */

/* Player work (game->player[i]), 0xE4 bytes. */
typedef struct M765Player_s {
    /* 0x00 */ struct M765Game_s *game;
    /* 0x04 */ s16 state;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ s32 timer;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ MGPLAYER *mg;
    /* 0x14 */ s16 no;
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ s32 charNo;
    /* 0x1C */ s16 mdl;
    /* 0x1E */ s16 mot[12];
    /* 0x36 */ u8 unk36[2];
    /* 0x38 */ Vec *pos; /* &Hu3DData[mdl].pos */
    /* 0x3C */ Vec *rot; /* &Hu3DData[mdl].rot */
    /* 0x40 */ f32 yaw;
    /* 0x44 */ s16 motNo;
    /* 0x46 */ s16 motNoNext;
    /* 0x48 */ s32 unk48;
    /* 0x4C */ f32 vy;
    /* 0x50 */ Vec fallVel;
    /* 0x5C */ s32 spawned;
    /* 0x60 */ f32 *actorPos;
    /* 0x64 */ f32 *actorRot;
    /* 0x68 */ struct M765Player_s *nearest; /* nearest other player still running */
    /* 0x6C */ f32 nearDist;
    /* 0x70 */ s16 floor;
    /* 0x72 */ s16 floorOld;
    /* 0x74 */ s32 fell;
    /* 0x78 */ s32 goal;
    /* 0x7C */ s32 active;
    /* 0x80 */ u8 unk80[8];
    /* 0x88 */ s32 onGround;
    /* 0x8C */ M765INPUT input;
    /* 0xD8 */ Vec screenPos;
} M765PLAYER; /* size 0xE4 */

/* Game work (lbl_1_bss_0), 0x194C bytes. */
typedef struct M765Game_s {
    /* 0x00 */ HUPROCESS *objman;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ s16 mode; /* last MgSeq mode handler that ran */
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ s32 time;
    /* 0x10 */ s16 step;
    /* 0x12 */ u8 unk12[2];
    /* 0x14 */ s32 cnt;
    /* 0x18 */ s32 se[3]; /* [1] BGM handle */
    /* 0x24 */ s16 light;
    /* 0x26 */ u8 unk26[2];
    /* 0x28 */ M765PLAYER player[4];
    /* 0x3B8 */ M765STAGE stage;
    /* 0x1760 */ M765SCENE scene;
    /* 0x17B4 */ M765CAM cam;
    /* 0x1858 */ Vec lightDir;
    /* 0x1864 */ s32 hold;
    /* 0x1868 */ s32 frame;
    /* 0x186C */ s16 colMdl[0x4E];
    /* 0x1908 */ u8 unk1908[0x40];
    /* 0x1948 */ s16 colMdlNum;
    /* 0x194A */ u8 unk194A[2];
} M765GAME; /* size 0x194C */

void fn_1_9B4(M765GAME *game, HUPROCESS *objman);
void fn_1_D4C(M765GAME *game);
s32 fn_1_DF4(M765GAME *game, s32 arg);
void fn_1_B928(M765GAME *game);
s32 fn_1_BD0C(M765GAME *game);
s32 fn_1_98FC(M765PLAYER *player, s32 spawn, s16 mot);
void fn_1_E350(M765INPUT *input, M765PLAYER *player);
void fn_1_9A88(MGACTOR *actor, int param);
void fn_1_C464(M765GAME *game);
s32 fn_1_C554(M765GAME *game);
s32 fn_1_C5AC(M765GAME *game);
s32 fn_1_C7B8(M765GAME *game);
void fn_1_C9C0(M765GAME *game);
s32 fn_1_5DC(s32 se);
s32 fn_1_7B4(s16 jingle);
void fn_1_5FA0(M765SCENE *scene, M765GAME *game);
void fn_1_1978(M765STAGE *stage, M765GAME *game);
void fn_1_7060(M765SCENE *scene);
void fn_1_28E0(M765STAGE *stage);
void fn_1_8810(M765PLAYER *player, s32 no, M765GAME *game);
void fn_1_8AD4(M765PLAYER *player);
void fn_1_D3D8(Vec *pos, s16 type, Mtx mtx);
s16 fn_1_DA94(f32 x, f32 y, f32 z, f32 scale, M765EFFPARAM *param);
void fn_1_DE90(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_5998(M765OBJ44 *obj);
void fn_1_4E3C(M765STAGE *stage);
void fn_1_79A0(M765CAM *cam, s32 time, f32 x, f32 y, f32 z);
s32 fn_1_5688(MGACTOR *actor, s16 *idp);
void fn_1_5A08(M765OBJ44 *obj);
void fn_1_9E78(M765OBJ90 *obj, s16 idx, M765STAGE *stage);
void fn_1_4A34(M765STAGE *stage);
s32 fn_1_2AA4(M765STAGE *stage);
void fn_1_B8B4(M765OBJ90 *obj, s16 id, char *name);
s32 fn_1_A308(M765OBJ90 *obj);
void fn_1_10A8(Quaternion *out, Vec *a, Vec *b);
s32 fn_1_1774(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags);
void fn_1_74E8(M765CAM *cam);
s32 fn_1_8B14(M765PLAYER *player);
void fn_1_E514(M765INPUT *input);
void fn_1_EA80(M765INPUT *input);
s32 fn_1_9504(M765PLAYER *player);
void fn_1_9C1C(Vec *world, s16 cameraMask, Vec *out);
void fn_1_80C(s32 se, Vec pos, s32 vol, s32 pan);
void fn_1_A2B0(M765OBJ90 *obj);
void fn_1_7294(M765CAM *cam, M765GAME *game);
void fn_1_73E8(M765CAM *cam, s32 bit);
void fn_1_74B8(M765CAM *cam);
void fn_1_77F4(M765CAM *cam);
void fn_1_E4E4(M765INPUT *input);
void fn_1_D2E4(void);
void fn_1_D33C(void);
void fn_1_DCD0(void);
void fn_1_DD10(s16 idx);
s32 fn_1_78C(s16 bgm);
void fn_1_73C(s32 stream, s32 time);
void fn_1_604(s32 se);
void fn_1_76C(void);

void fn_1_E8(s16 mode, s16 frame);
void fn_1_180(s16 mode, s16 frame);
void fn_1_1E0(s16 mode, s16 frame);
void fn_1_24C(s16 mode, s16 frame);
void fn_1_2D0(s16 mode, s16 frame);
void fn_1_370(s16 mode, s16 frame);
void fn_1_3CC(s16 mode, s16 frame);
void fn_1_49C(s16 mode, s16 frame);
void fn_1_4F0(s16 mode, s16 frame);
void fn_1_594(s16 mode, s16 frame);

/* bss (declared in reverse). */
s16 lbl_1_bss_1B8;
s16 lbl_1_bss_1B0[2];
u32 lbl_1_bss_1A8[2];
s16 lbl_1_bss_1A0;
s32 lbl_1_bss_190[4];
MGPLAYER *lbl_1_bss_180[4];
u8 lbl_1_bss_17C[4];
Vec lbl_1_bss_14[30];
s16 lbl_1_bss_12;
s16 lbl_1_bss_10;
s16 lbl_1_bss_8[4];
HUPROCESS *lbl_1_bss_4;
M765GAME *lbl_1_bss_0;

/* Data. */
M765TILE lbl_1_data_70[28] = {
    { 0, 0, 0, { -310.4f, 0.0f, 3684.4f }, { 0.0f, 0.0f, 0.0f }, { 1, -1 } },
    { 0, 0, 0, { -574.9f, 0.0f, 3156.7f }, { 0.0f, 0.0f, 0.0f }, { 4, -1 } },
    { 0, 0, 0, { 414.0f, 0.0f, 3637.8f }, { 0.0f, 0.0f, 0.0f }, { 3, -1 } },
    { 0, 0, 0, { 175.0f, 0.0f, 3040.7f }, { 0.0f, 0.0f, 0.0f }, { 4, 5 } },
    { 0, 0, 0, { -381.5f, 0.0f, 2616.3f }, { 0.0f, 0.0f, 0.0f }, { 5, 100 } },
    { 0, 0, 0, { 271.3f, 0.0f, 2482.5f }, { 0.0f, 0.0f, 0.0f }, { 6, -1 } },
    { 0, 0, 0, { 318.4f, 0.0f, 1878.3f }, { 0.0f, 0.0f, 0.0f }, { 7, -1 } },
    { 0, 0, 0, { 206.6f, 0.0f, 1342.6f }, { 0.0f, 0.0f, 0.0f }, { 8, -1 } },
    { 0, 0, 0, { -342.2f, 0.0f, 1078.6f }, { 0.0f, 0.0f, 0.0f }, { 102, -1 } },
    { 0, 0, 0, { -387.2f, 0.0f, 106.0f }, { 0.0f, 0.0f, 0.0f }, { 10, -1 } },
    { 0, 0, 0, { -239.1f, 0.0f, -432.0f }, { 0.0f, 0.0f, 0.0f }, { 11, -1 } },
    { 0, 0, 0, { -161.8f, 0.0f, -969.4f }, { 0.0f, 0.0f, 0.0f }, { 12, -1 } },
    { 0, 0, 0, { 231.0f, 0.0f, -1368.1f }, { 0.0f, 0.0f, 0.0f }, { 106, -1 } },
    { 0, 0, 0, { 677.405f, 0.0f, -1957.5f }, { 0.0f, 0.0f, 0.0f }, { 14, 107 } },
    { 0, 0, 0, { 482.3f, 0.0f, -2598.1f }, { 0.0f, 0.0f, 0.0f }, { 1000, -1 } },
    { 0, 0, 0, { -213.7f, 0.0f, -5005.8f }, { 0.0f, 0.0f, 0.0f }, { 16, -1 } },
    { 0, 0, 0, { 233.5f, 0.0f, -5395.1f }, { 0.0f, 0.0f, 0.0f }, { 17, -1 } },
    { 0, 0, 0, { -109.7f, 0.0f, -5858.1f }, { 0.0f, 0.0f, 0.0f }, { 110, -1 } },
    { 0, 0, 0, { -61.8f, 0.0f, -7309.5f }, { 0.0f, 0.0f, 0.0f }, { 19, -1 } },
    { 0, 0, 0, { -26.7f, 0.0f, -7930.7f }, { 0.0f, 0.0f, 0.0f }, { 20, -1 } },
    { 0, 0, 0, { 398.3f, 0.0f, -8230.4f }, { 0.0f, 0.0f, 0.0f }, { 21, -1 } },
    { 0, 0, 0, { 519.908f, 0.0f, -8860.6f }, { 0.0f, 0.0f, 0.0f }, { 22, -1 } },
    { 0, 0, 0, { 41.9f, 0.0f, -9226.4f }, { 0.0f, 0.0f, 0.0f }, { 23, 24 } },
    { 0, 0, 0, { -186.9f, 0.0f, -9730.8f }, { 0.0f, 0.0f, 0.0f }, { 115, -1 } },
    { 0, 0, 0, { 343.3f, 0.0f, -9825.6f }, { 0.0f, 0.0f, 0.0f }, { 25, -1 } },
    { 0, 0, 0, { 648.8f, 0.0f, -10259.6f }, { 0.0f, 0.0f, 0.0f }, { 26, -1 } },
    { 0, 0, 0, { 688.6f, 0.0f, -10844.9f }, { 0.0f, 0.0f, 0.0f }, { -1, -1 } },
    { 0, -1, 0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -1, -1 } },
};
M765TILE lbl_1_data_460[18] = {
    { 0, 0, 0, { -605.5f, 0.0f, 2113.7f }, { 0.0f, 0.0f, 0.0f }, { 101, -1 } },
    { 0, 0, 0, { -562.7f, 0.0f, 1604.9f }, { 0.0f, 0.0f, 0.0f }, { 8, -1 } },
    { 0, 0, 0, { -145.2f, 0.0f, 601.7f }, { 0.0f, 0.0f, 0.0f }, { 103, 9 } },
    { 0, 0, 0, { 199.1f, 0.0f, 241.5f }, { 0.0f, 0.0f, 0.0f }, { 104, -1 } },
    { 0, 0, 0, { 605.1f, 0.0f, -243.2f }, { 0.0f, 0.0f, 0.0f }, { 105, -1 } },
    { 0, 0, 0, { 693.4f, 0.0f, -798.0f }, { 0.0f, 0.0f, 0.0f }, { 106, -1 } },
    { 0, 0, 0, { 742.8f, 0.0f, -1380.0f }, { 0.0f, 0.0f, 0.0f }, { 13, -1 } },
    { 0, 0, 0, { 1081.0f, 0.0f, -2230.6f }, { 0.0f, 0.0f, 0.0f }, { 108, -1 } },
    { 0, 0, 0, { 914.1f, 0.0f, -2747.7f }, { 0.0f, 0.0f, 0.0f }, { 1000, -1 } },
    { 0, 0, 0, { 1011.3f, 0.0f, -3212.5f }, { 0.0f, 0.0f, 0.0f }, { 999, 0 } },
    { 0, 0, 0, { 448.4f, 0.0f, -6007.9f }, { 0.0f, 0.0f, 0.0f }, { 111, -1 } },
    { 0, 0, 0, { 596.0f, 0.0f, -6482.5f }, { 0.0f, 0.0f, 0.0f }, { 112, 113 } },
    { 0, 0, 0, { -4.0f, 0.0f, -6670.4f }, { 0.0f, 0.0f, 0.0f }, { 18, -1 } },
    { 0, 0, 0, { 602.4f, 0.0f, -7028.5f }, { 0.0f, 0.0f, 0.0f }, { 18, 114 } },
    { 0, 0, 0, { 571.5f, 0.0f, -7583.5f }, { 0.0f, 0.0f, 0.0f }, { 20, -1 } },
    { 0, 0, 0, { -314.5f, 0.0f, -10202.6f }, { 0.0f, 0.0f, 0.0f }, { 116, -1 } },
    { 0, 0, 0, { -182.1f, 0.0f, -10800.0f }, { 0.0f, 0.0f, 0.0f }, { -1, -1 } },
    { 0, -1, 0, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { -1, -1 } },
};
Vec lbl_1_data_92C = { 0.0f, 123.0f, 220.0f };
Vec lbl_1_data_6E8 = { 0.0f, 500.0f, 0.0f };
Vec lbl_1_data_6F4 = { 0.0f, -1.0f, 0.02f };
GXColor lbl_1_data_700 = { 0xFF, 0x00, 0x00, 0xFF };
char lbl_1_data_704[8] = "train01";
char lbl_1_data_70C[8] = "train00";
char lbl_1_data_714[11] = "camea_cube";
char lbl_1_data_71F[9] = "train02";
f32 lbl_1_data_818 = 45.0f;
char lbl_1_data_81C[6] = "PX:%f";
char lbl_1_data_822[6] = "PY:%f";
char lbl_1_data_828[6] = "PZ:%f";
char lbl_1_data_82E[6] = "IX:%f";
char lbl_1_data_834[6] = "IY:%f";
char lbl_1_data_83A[6] = "IZ:%f";
char lbl_1_data_840[8] = "FOVY:%f";
u32 lbl_1_data_728[7] = { 0x8F0021, 0x8F0022, 0x8F0023, 0x8F0024, 0x8F0025, 0x8F0026, 0x8F0027 };
char lbl_1_data_744[10][16] = { "hook_a0", "hook_a1", "hook_a2", "hook_a3", "hook_a4", "hook_a5", "hook_a6", "hook_a7", "hook_a8", "hook_a9" };
char lbl_1_data_7E4[8] = "hook_b0";
char lbl_1_data_7EC[8] = "hook_b1";
char lbl_1_data_7F4[12] = "hook_b2";
s32 lbl_1_data_0 = 1;
MGSEQPARAM lbl_1_data_4 = { 0, 0, fn_1_E8, fn_1_1E0, fn_1_24C, fn_1_370, fn_1_3CC, fn_1_49C, fn_1_4F0, fn_1_594, fn_1_180 };
Vec lbl_1_data_30 = { 0.0f, 6000.0f, 100.0f };
Vec lbl_1_data_3C = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_48 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_54 = { 0.0f, 2000.0f, 2000.0f };
Vec lbl_1_data_60 = { 0.0f, -1.0f, -1.0f };
GXColor lbl_1_data_6C = { 0xE5, 0xE5, 0xE5, 0xFF };
Vec lbl_1_data_800 = { 0.0f, 200.0f, 2000.0f };
Vec lbl_1_data_80C = { 0.0f, 100.0f, 0.0f };
/* Motion data ids per player motion slot. */
u32 lbl_1_data_848[12] = { 0xB00000, 0xB00001, 0xB00002, 0xB0000A, 0xB00015, 0xB00016, 0xB00018, 0xB0001B, 0xB00006, 0xAA0031, 0xAA0035, 0xB00013 };

void ObjectSetup(void)
{
    lbl_1_bss_4 = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_4);
    MgSeqModeHookAdd(MGSEQ_MODE_START_END, fn_1_2D0);
}

void fn_1_E8(s16 mode, s16 frame)
{
    M765GAME *game;

    game = lbl_1_bss_0 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M765GAME), HU_MEMNUM_OVL);
    memset(lbl_1_bss_0, 0, sizeof(M765GAME));
    fn_1_9B4(game, lbl_1_bss_4);
    game->mode = 0;
    game->step = 0;
    game->time = game->cnt = 0;
    fn_1_B928(game);
    MgSeqModeNext();
}

void fn_1_180(s16 mode, s16 frame)
{
    M765GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    fn_1_D4C(game);
    HuMemDirectFree(lbl_1_bss_0);
    lbl_1_bss_0 = NULL;
    MgSeqModeNext();
}

void fn_1_1E0(s16 mode, s16 frame)
{
    M765GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    if (fn_1_BD0C(game) != 0) {
        lbl_1_bss_8[0] = 0;
        MgSeqModeNext();
    }
    game->mode = 1;
    fn_1_DF4(game, 0);
}

void fn_1_24C(s16 mode, s16 frame)
{
    M765GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOn();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] < 0) {
        game->se[1] = fn_1_78C(0x43);
    }
    lbl_1_bss_8[0]++;
    game->mode = 2;
    fn_1_DF4(game, 0);
}

void fn_1_2D0(s16 mode, s16 frame)
{
    s32 i;
    M765GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 3;
    for (i = 0; i < 4; i++) {
        M765PLAYER *player = &game->player[i];

        fn_1_98FC(player, 1, -1);
        player->active = 1;
    }
    fn_1_DF4(game, 0);
    lbl_1_data_0 = 1;
}

void fn_1_370(s16 mode, s16 frame)
{
    M765GAME *game = lbl_1_bss_0;

    game->hold = 1;
    game->mode = 4;
    MgSeqModeChangeOff();
    if (fn_1_DF4(game, 1) != 0) {
        MgSeqModeNext();
    }
}

void fn_1_3CC(s16 mode, s16 frame)
{
    M765GAME *game = lbl_1_bss_0;
    M765STAGE *stage = &game->stage;
    M765SCENE *scene = &game->scene;
    s32 i;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    if (lbl_1_data_0 != 0) {
        for (i = 0; i < 4; i++) {
            M765PLAYER *player = &game->player[i];

            player->active = 0;
            player->input.state = 0;
            MgPlayerVibrateKill(player->mg);
        }
        lbl_1_data_0 = 0;
    }
    game->hold = 0;
    game->mode = 5;
    fn_1_DF4(game, 0);
}

void fn_1_49C(s16 mode, s16 frame)
{
    M765GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    fn_1_C464(game);
    game->mode = 6;
    fn_1_DF4(game, 0);
}

void fn_1_4F0(s16 mode, s16 frame)
{
    M765GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOff();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] >= 0 && (GMesStatGet(gmesId) & 0x10)) {
        fn_1_73C(game->se[1], 1000);
        game->se[1] = -1;
    }
    if (fn_1_C554(game) != 0) {
        MgSeqModeNext();
    }
    game->mode = 7;
    fn_1_DF4(game, 0);
}

void fn_1_594(s16 mode, s16 frame)
{
    M765GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 8;
    fn_1_DF4(game, 0);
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

void fn_1_9B4(M765GAME *game, HUPROCESS *objman)
{
    s32 i;
    M765STAGE *stage = &game->stage;
    Vec lightPos;

    memset(game, 0, sizeof(M765GAME));
    game->objman = objman;
    game->time = 3600;
    {
        Vec zero = { 0.0f, 0.0f, 0.0f };
        Vec *pz = &zero;

        game->lightDir = *pz;
    }
    game->se[0] = -1;
    game->se[1] = -1;
    game->se[2] = -1;
    fn_1_7294(&game->cam, game);
    {
        Vec lightDir = { 0.0f, 0.0f, 0.0f };
        Vec *q;

        lightDir.x = -lbl_1_data_54.x;
        lightDir.y = -lbl_1_data_54.y;
        lightDir.z = -lbl_1_data_54.z;
        q = &lightDir;
        lightPos = *q;
        PSVECNormalize(&lightPos, &lbl_1_data_60);
    }
    game->light = Hu3DGLightCreateV(&lbl_1_data_54, &lbl_1_data_60, &lbl_1_data_6C);
    Hu3DGLightStaticSet(game->light, 1);
    Hu3DGLightInfinitytSet(game->light);
    fn_1_5FA0(&game->scene, game);
    fn_1_1978(&game->stage, game);
    game->colMdlNum = 0;
    game->colMdl[game->colMdlNum++] = game->scene.mdl06;
    game->colMdl[game->colMdlNum++] = game->scene.mdl08;
    game->colMdl[game->colMdlNum++] = game->scene.mdlB[0];
    game->colMdl[game->colMdlNum++] = game->scene.mdlB[1];
    game->colMdl[game->colMdlNum++] = game->scene.mdl42;
    for (i = 0; i < 12; i++) {
        game->colMdl[game->colMdlNum++] = stage->mdlA[i];
    }
    for (i = 0; i < 12; i++) {
        game->colMdl[game->colMdlNum++] = stage->mdlB[i];
    }
    game->colMdl[game->colMdlNum++] = stage->mdlGround;
    ColMapKill();
    MgActorColMapInit(game->colMdl, game->colMdlNum, 0x77);
    for (i = 0; i < 4; i++) {
        fn_1_8810(&game->player[i], i, game);
    }
    Hu3DBGColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    Hu3DNoSyncSet(1);
    Hu3DShadowCreate(45.0f, 20.0f, 50000.0f);
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DShadowSizeSet(200);
    Hu3DShadowPosSet(&lbl_1_data_30, &lbl_1_data_48, &lbl_1_data_3C);
    fn_1_D2E4();
    fn_1_DCD0();
}

void fn_1_D4C(M765GAME *game)
{
    s32 i;

    fn_1_D33C();
    Hu3DGLightKill(game->light);
    for (i = 0; i < 4; i++) {
        fn_1_8AD4(&game->player[i]);
    }
    fn_1_7060(&game->scene);
    fn_1_28E0(&game->stage);
    fn_1_74B8(&game->cam);
    if (game->se[0] >= 0) {
        GMesKill(game->se[0]);
    }
    GMesClose();
    memset(game, 0, sizeof(M765GAME));
    fn_1_76C();
}

/* Camera. */
void fn_1_7294(M765CAM *cam, M765GAME *game)
{
    memset(cam, 0, sizeof(M765CAM));
    cam->game = game;
    cam->cameraBit = 1;
    fn_1_73E8(cam, cam->cameraBit);
    {
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec *p = &up;

        cam->up = *p;
    }
    cam->posBase = lbl_1_data_800;
    cam->pos = cam->posBase;
    cam->targetBase = lbl_1_data_80C;
    cam->target = cam->targetBase;
    cam->follow = 0.4f;
    cam->unk8 = 0;
    cam->unk7C = 0.0f;
    cam->unk80 = 0.0f;
    cam->unk84 = 0;
    cam->unk88 = 0;
}

void fn_1_73E8(M765CAM *cam, s32 bit)
{
    Hu3DCameraCreate(bit);
    Hu3DCameraPerspectiveSet(bit, 30.0f, 20.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(bit, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(bit, 0, 0, 640, 480);
}

void fn_1_74B8(M765CAM *cam)
{
    memset(cam, 0, sizeof(M765CAM));
}

#pragma dont_inline on
void fn_1_79A0(M765CAM *cam, s32 time, f32 x, f32 y, f32 z)
{
    cam->shakeType = 1;
    cam->shakeTime = time;
    cam->shakeAmp.x = x;
    cam->shakeAmp.y = y;
    cam->shakeAmp.z = z;
    cam->shakePhase = 90.0f;
}
#pragma dont_inline reset

void fn_1_8AD4(M765PLAYER *player)
{
    fn_1_E4E4(&player->input);
    memset(player, 0, sizeof(M765PLAYER));
}

void fn_1_E4E4(M765INPUT *input)
{
    memset(input, 0, sizeof(M765INPUT));
}

#pragma dont_inline on
void fn_1_71D8(M765SCENE *scene)
{
    M765GAME *game = scene->game;
    M765CAM *cam = &game->cam;
    M765STAGE *stage = &game->stage;

    PSMTXCopy(Hu3DData[scene->mdlA[0]].mtx, Hu3DData[scene->mdlB[0]].mtx);
    PSMTXCopy(Hu3DData[scene->mdlA[1]].mtx, Hu3DData[scene->mdlB[1]].mtx);
}
#pragma dont_inline reset

/* Players still goal at the end, in slot order. */
char lbl_1_data_920[12] = "rgbkoopa";
M765PLAYER *lbl_1_data_938[4] = { NULL, NULL, NULL, NULL };
/* Particle templates for fn_1_D3D8 (type 0 and 1). */
M765EFFPARAM lbl_1_data_948 = { 0, { 0xE0, 0xE0, 0xE0, 0x7F }, { 0, 0, 0, 0x7F }, { 0.0f, 2.0f, 1.0f }, { 0.95f, 0.99f, 0.95f }, 0.0f, 0, 1.0f, -4.0f, 0.0f, 0 };
M765EFFPARAM lbl_1_data_984 = { 0, { 0xE0, 0x40, 0x00, 0x7F }, { 0, 0, 0, 0x7F }, { 0.0f, 2.0f, 1.0f }, { 0.95f, 0.99f, 0.95f }, 0.0f, 0, 1.0f, -4.0f, 0.0f, 0 };

void fn_1_C464(M765GAME *game)
{
    M765SCENE *scene = &game->scene;
    M765STAGE *stage = &game->stage;
    M765CAM *cam = &game->cam;
    s32 i;

    lbl_1_data_938[0] = lbl_1_data_938[1] = lbl_1_data_938[2] = lbl_1_data_938[3] = 0;
    lbl_1_bss_1A0 = 0;
    for (i = 0; i < 4; i++) {
        M765PLAYER *player = &game->player[i];

        if (player->goal != 0) {
            lbl_1_data_938[lbl_1_bss_1A0] = player;
            lbl_1_bss_1A0++;
        }
    }
    game->step = 0;
    game->cnt = 0;
}

void fn_1_D2E4(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        lbl_1_bss_1B0[i] = -1;
        lbl_1_bss_1A8[i] = 0;
    }
}

void fn_1_D33C(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_1A8[i] != 0) {
            HuMemDirectFree((void *)lbl_1_bss_1A8[i]);
            lbl_1_bss_1A8[i] = 0;
        }
        lbl_1_bss_1B0[i] = -1;
    }
}

void fn_1_DCD0(void)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        fn_1_DD10(i);
    }
}

s32 fn_1_C554(M765GAME *game)
{
    M765SCENE *scene = &game->scene;

    if (lbl_1_bss_1A0 != 0) {
        return fn_1_C5AC(game);
    }
    return fn_1_C7B8(game);
}

/* End sequence with survivors: fade, victory motions, jingle, wait, fade. */
s32 fn_1_C5AC(M765GAME *game)
{
    M765SCENE *scene = &game->scene;
    M765STAGE *stage = &game->stage;
    M765CAM *cam = &game->cam;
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
            fn_1_C9C0(game);
            WipeCreate(1, 0, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        if (WipeCheckEnd() == 0) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
        for (i = 0; i < lbl_1_bss_1A0; i++) {
            lbl_1_data_938[i]->motNoNext = 8;
            lbl_1_data_938[i]->unk48 = 0;
        }
        Hu3DMotionShiftSet(scene->mdl44, scene->mot[4], 0.0f, 4.0f, 0);
        fn_1_7B4(0x68);
        game->step++;
        game->cnt = 0;
        break;
    case 5:
        if (game->cnt >= 240) {
            return 1;
        }
        break;
    }
    game->cnt++;
    return 0;
}

/* End sequence with no survivors. Ends the minigame with MgSeqModeSet(MGSEQ_MODE_CLOSE). */
s32 fn_1_C7B8(M765GAME *game)
{
    M765SCENE *scene = &game->scene;
    M765STAGE *stage = &game->stage;
    M765CAM *cam = &game->cam;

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
            fn_1_C9C0(game);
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
        Hu3DMotionShiftSet(scene->mdl44, scene->mot[3], 0.0f, 4.0f, 0);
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
            if (game->se[2] >= 0) {
                fn_1_604(game->se[2]);
                game->se[2] = -1;
            }
            MgSeqModeSet(MGSEQ_MODE_CLOSE);
            return 1;
        }
        break;
    }
    game->cnt++;
    return 0;
}


void fn_1_74E8(M765CAM *cam)
{
    M765GAME *game = cam->game;
    M765STAGE *stage = &game->stage;
    Vec vDelta;
    Vec vOut;
    Vec vOut2;
    Vec vTarget;
    Vec vPos;
    f32 dist;

    fn_1_77F4(cam);
    switch (cam->unk8) {
    case 0:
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

void fn_1_77F4(M765CAM *cam)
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


void fn_1_1418(Vec *out, Vec *v, Vec *dir)
{
    Vec dirN;
    Vec proj;
    f32 dot;

    PSVECNormalize(dir, &dirN);
    dot = PSVECDotProduct(&dirN, v);
    PSVECScale(&dirN, &proj, dot);
    *out = proj;
}

void fn_1_1494(Vec *pos, Vec *limit)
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


void fn_1_158C(Vec *pArg, Vec *a, Vec *b, Vec *out)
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

#pragma dont_inline on
s32 fn_1_1774(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags)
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

void fn_1_9C1C(Vec *world, s16 cameraMask, Vec *out)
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
#pragma dont_inline reset

void fn_1_1938(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particleP->data;

    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_DE90(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    M765EFFPARAM *param = particleP->work;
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

void fn_1_8810(M765PLAYER *player, s32 no, M765GAME *game)
{
    M765GAME *gameCopy = game;
    M765CAM *cam = &game->cam;
    MGPLAYERPARAM param;
    s32 i;

    memset(player, 0, sizeof(M765PLAYER));
    player->game = game;
    player->no = no;
    player->charNo = GwPlayerConf[player->no].charNo;
    player->fell = 0;
    player->active = 0;
    player->spawned = 0;
    fn_1_E350(&player->input, player);
    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = no;
    param.type = 0;
    param.attr = 0x100;
    param.narrowHook = NULL;
    param.correctHook = fn_1_9A88;
    param.correctHookParam = (int)player;
    player->mg = lbl_1_bss_180[no] = MgPlayerCreate(no, &param, 2, cam->cameraBit, -0x1D, NULL);
    player->mdl = player->mg->actor->mdlId;
    player->pos = &Hu3DData[player->mdl].pos;
    player->rot = &Hu3DData[player->mdl].rot;
    player->actorPos = &player->mg->actor->pos.x;
    player->actorRot = &player->mg->actor->rotY;
    player->state = 0;
    player->floor = -1;
    player->floorOld = -1;
    player->mg->actor->velY = 0.0f;
    player->pos->x = *player->actorPos = 360.0f - 200.0f * no;
    player->pos->y = 0.0f;
    player->pos->z = player->actorPos[2] = 4400.0f;
    player->rot->y = *player->actorRot = -90.0f;
    MgActorPosSetRaw(player->mg->actor, player->pos);
    for (i = 0; i < 12; i++) {
        player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_848[i]);
    }
    Hu3DModelShadowSet(player->mdl);
    MgPlayerVibrateCreate(player->mg);
}

#pragma dont_inline on
s32 fn_1_98FC(M765PLAYER *player, s32 spawn, s16 mot)
{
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
        Hu3DMotionShiftSet(player->mdl, player->mot[player->motNo], 0.0f, 4.0f,
                           player->unk48 ? 0x40000001 : 0);
    }
    player->spawned = spawn;
}
#pragma dont_inline reset

void fn_1_9A18(M765PLAYER *player, f32 angle, s32 flag)
{
    if (flag != 0) {
        MgPlayerStunSet(player->mg, 2, angle, -1);
    } else {
        MgPlayerStunSet(player->mg, 1, angle, -1);
    }
}

void fn_1_9A88(MGACTOR *actor, int param)
{
    M765PLAYER *player = (M765PLAYER *)actor->correctHookParam;
    M765GAME *game = player->game;
    M765STAGE *stage = &game->stage;
    s16 mesh = (s16)actor->colMesh;
    s32 i;

    if (game->mode == 4) {
        for (i = 0; i < 12; i++) {
            if (stage->idA[i] >= 0 && game->colMdl[mesh] == stage->mdlA[i]) {
                if (player->floor != stage->idA[i]) {
                    player->floorOld = player->floor;
                    player->floor = stage->idA[i];
                }
                break;
            }
        }
        for (i = 0; i < 12; i++) {
            if (stage->idB[i] >= 0 && game->colMdl[mesh] == stage->mdlB[i]) {
                if (player->floor != stage->idB[i] + 100) {
                    player->floorOld = player->floor;
                    player->floor = (s16)(stage->idB[i] + 100);
                }
                break;
            }
        }
        player->onGround = 0;
        if (game->colMdl[mesh] == stage->mdlGround) {
            player->onGround = 1;
        }
    }
}

void fn_1_E350(M765INPUT *input, M765PLAYER *player)
{
    M765PLAYER *p = player;

    memset(input, 0, sizeof(M765INPUT));
    input->player = player;
    input->state = GwPlayerConf[p->no].iscom;
    input->level = (GwPlayerConf[p->no].dif == 3) ? 0
                 : (GwPlayerConf[p->no].dif == 2) ? 1
                 : (GwPlayerConf[p->no].dif == 1) ? 2
                 : 3;
    input->target = 240.0f + 80.0f * ((frand() % 0xFFFF) / 65535.0f) - 40.0f;
    lbl_1_bss_1B8 = frand() & 0xFFFF;
}

#pragma dont_inline on
void fn_1_5998(M765OBJ44 *obj)
{
    M765STAGE *stage = obj->stage;
    M765GAME *game = stage->game;

    if (obj->col != 0) {
        MgPlayerColDisable(obj->col);
        obj->col = 0;
    }
    Hu3DModelKill(obj->mdl);
    memset(obj, 0, sizeof(M765OBJ44));
}
#pragma dont_inline reset

void fn_1_7060(M765SCENE *scene)
{
    s32 i;

    Hu3DModelKill(scene->mdl42);
    Hu3DModelKill(scene->mdl38);
    for (i = 0; i < 2; i++) {
        Hu3DModelKill(scene->mdl3A[i]);
    }
    for (i = 0; i < 2; i++) {
        Hu3DModelKill(scene->mdl3E[i]);
    }
    for (i = 0; i < 3; i++) {
        Hu3DModelKill(scene->mdl32[i]);
    }
    Hu3DModelKill(scene->mdl30);
    for (i = 0; i < 10; i++) {
        Hu3DModelKill(scene->mdl1C[i]);
    }
    Hu3DModelKill(scene->mdl1A);
    for (i = 0; i < 2; i++) {
        Hu3DModelKill(scene->mdlB[i]);
        Hu3DModelKill(scene->mdlA[i]);
    }
    for (i = 0; i < 7; i++) {
        Hu3DMotionKill(scene->mot[i]);
    }
    Hu3DModelKill(scene->mdl44);
    Hu3DModelKill(scene->mdl0C);
    Hu3DModelKill(scene->mdl0A);
    Hu3DModelKill(scene->mdl08);
    Hu3DModelKill(scene->mdl06);
    Hu3DModelKill(scene->mdl04);
    memset(scene, 0, sizeof(M765SCENE));
}

void fn_1_28E0(M765STAGE *stage)
{
    s32 i;
    M765TILE *tileA = stage->tileA;
    M765TILE *tileB = stage->tileB;

    Hu3DGLightKill(stage->light);
    Hu3DModelKill(stage->mdlGround);
    Hu3DModelKill(stage->mdl12A4);
    for (i = 0; i < 4; i++) {
        Hu3DModelKill(stage->mdl1398[i]);
    }
    for (i = 0; i < 9; i++) {
        fn_1_5998(&stage->obj44[i]);
    }
    for (i = 0; i < 3; i++) {
        fn_1_A2B0(&stage->obj90[i]);
    }
    Hu3DModelKill(stage->mdl10);
    for (i = 0; i < 12; i++) {
        if (stage->mdlA[i] >= 0) {
            Hu3DModelKill(stage->mdlA[i]);
        }
    }
    for (i = 0; i < 12; i++) {
        if (stage->mdlB[i] >= 0) {
            Hu3DModelKill(stage->mdlB[i]);
        }
    }
    for (i = 0; i < 50; i++) {
        if (tileA[i].mdl >= 0) {
            Hu3DModelKill(tileA[i].mdl);
        }
    }
    for (i = 0; i < 50; i++) {
        if (tileB[i].mdl >= 0) {
            Hu3DModelKill(tileB[i].mdl);
        }
    }
    memset(stage, 0, sizeof(M765STAGE));
}

#define M765_CLAMP(v, lo, hi) ((v) > (hi) ? (hi) : ((v) < (lo) ? (lo) : (v)))
#define M765_RNDF(scale) ((scale) * ((frand() % 0xFFFF) / 65535.0f))

/* Stage update: floor tile streaming and wobble, camera follow, train swaps, launchers, light. */
s32 fn_1_2AA4(M765STAGE *stage)
{
    M765GAME *game = stage->game;
    M765CAM *cam = &game->cam;
    M765SCENE *scene = &game->scene;
    M765TILE *tileA = stage->tileA;
    M765TILE *tileB = stage->tileB;
    s32 maxTime;
    s32 ret = 0;
    f32 t;
    f32 k;
    f32 wob;
    f32 y;
    s32 i;
    s32 j;
    s32 se0;
    s32 se1;
    s32 se2;
    s32 se3;
    Mtx mtx;
    Vec diff;
    Vec pos;
    Vec screen;
    Vec rot;

    maxTime = 3600;
    t = (f32)stage->timer / (f32)maxTime;
    t = M765_CLAMP(t, 0.0f, 1.0f);
    k = (t < 0.5f) ? 0.0f : 0.6f * ((t - 0.5f) / 0.5f);
    stage->unk13A0 = 0.1f + 0.9f * k;
    for (i = 0; i < 50; i++) {
        if (tileA[i].active != 0) {
            pos = tileA[i].pos;
            pos.y = 0.0f;
            Hu3D3Dto2D(&pos, cam->cameraBit, &screen);
            if (screen.y >= -96.0f && screen.y <= 576.0f) {
                Hu3DModelAttrReset(tileA[i].mdl, 1);
                if (tileA[i].slot < 0) {
                    for (j = 0; j < 12; j++) {
                        if (stage->idA[j] < 0) {
                            tileA[i].slot = stage->mdlA[j];
                            stage->idA[j] = i;
                            break;
                        }
                    }
                }
            } else {
                Hu3DModelAttrSet(tileA[i].mdl, 1);
                if (tileA[i].slot >= 0) {
                    for (j = 0; j < 12; j++) {
                        if (stage->mdlA[j] == tileA[i].slot) {
                            Hu3DModelPosSet(tileA[i].slot, tileA[i].pos.x, -2000.0f, tileA[i].pos.z);
                            tileA[i].slot = -1;
                            stage->idA[j] = -1;
                            break;
                        }
                    }
                }
            }
            if (screen.y > 480.0f * (1.0f - stage->unk13A0)) {
                y = M765_CLAMP(-2.0f + tileA[i].pos.y, -1000.0f, 0.0f);
                if (tileA[i].pos.y >= -215.0f && y < -215.0f) {
                    PSMTXIdentity(mtx);
                    pos = tileA[i].pos;
                    pos.y = -120.0f;
                    fn_1_D3D8(&pos, 1, mtx);
                    if (screen.x < 640.0f && screen.x > -64.0f && screen.y < 544.0f && screen.y > -64.0f) {
                        se0 = fn_1_5DC(0x6DB);
                        fn_1_80C(se0, screen, 1, 1);
                    }
                }
                if (tileA[i].pos.y >= lbl_1_data_70[i].pos.y && screen.x < 640.0f && screen.x > -64.0f && screen.y < 544.0f && screen.y > -64.0f) {
                    se1 = fn_1_5DC(0x6DA);
                    fn_1_80C(se1, screen, 1, 1);
                }
                tileA[i].pos.y = y;
                wob = (f32)(stage->frame % 6) / 6.0f;
                wob = 8.0 * sin(M_PI * (360.0f * wob) / 180.0);
                pos = tileA[i].pos;
                pos.x += wob;
                Hu3DModelPosSetV(tileA[i].mdl, &pos);
                rot = tileA[i].rot;
                rot.x += (i % 4 == 0) ? M765_RNDF(0.04f) : ((i % 4 == 1) ? M765_RNDF(0.04f) : ((i % 4 == 2) ? -M765_RNDF(0.04f) : -M765_RNDF(0.04f)));
                rot.z += (i % 4 == 0) ? M765_RNDF(0.04f) : ((i % 4 == 1) ? -M765_RNDF(0.04f) : ((i % 4 == 2) ? M765_RNDF(0.04f) : -M765_RNDF(0.04f)));
                tileA[i].rot = rot;
            }
            Hu3DModelRotSetV(tileA[i].mdl, &tileA[i].rot);
            if (tileA[i].slot >= 0) {
                Hu3DModelPosSetV(tileA[i].slot, &tileA[i].pos);
                Hu3DModelRotSetV(tileA[i].slot, &tileA[i].rot);
            }
        } else if (tileA[i].slot >= 0) {
            for (j = 0; j < 12; j++) {
                if (stage->mdlA[j] == tileA[i].slot) {
                    Hu3DModelPosSet(tileA[i].slot, tileA[i].pos.x, -2000.0f, tileA[i].pos.z);
                    tileA[i].slot = -1;
                    stage->idA[j] = -1;
                    break;
                }
            }
        }
    }
    for (i = 0; i < 50; i++) {
        if (tileB[i].active != 0) {
            pos = tileB[i].pos;
            pos.y = 0.0f;
            Hu3D3Dto2D(&pos, cam->cameraBit, &screen);
            if (screen.y >= -96.0f && screen.y <= 576.0f) {
                Hu3DModelAttrReset(tileB[i].mdl, 1);
                if (tileB[i].slot < 0) {
                    for (j = 0; j < 12; j++) {
                        if (stage->idB[j] < 0) {
                            tileB[i].slot = stage->mdlB[j];
                            stage->idB[j] = i;
                            break;
                        }
                    }
                }
            } else {
                Hu3DModelAttrSet(tileB[i].mdl, 1);
                if (tileB[i].slot >= 0) {
                    for (j = 0; j < 12; j++) {
                        if (stage->mdlB[j] == tileB[i].slot) {
                            Hu3DModelPosSet(tileB[i].slot, tileB[i].pos.x, -2000.0f, tileB[i].pos.z);
                            tileB[i].slot = -1;
                            stage->idB[j] = -1;
                            break;
                        }
                    }
                }
            }
            if (screen.y > 480.0f * (1.0f - stage->unk13A0)) {
                y = M765_CLAMP(-2.0f + tileB[i].pos.y, -1000.0f, 0.0f);
                if (tileB[i].pos.y >= -325.0f && y < -325.0f) {
                    PSMTXIdentity(mtx);
                    pos = tileB[i].pos;
                    pos.y = -120.0f;
                    fn_1_D3D8(&pos, 1, mtx);
                    if (screen.x < 640.0f && screen.x > -64.0f && screen.y < 544.0f && screen.y > -64.0f) {
                        se2 = fn_1_5DC(0x6DB);
                        fn_1_80C(se2, screen, 1, 1);
                    }
                }
                if (tileB[i].pos.y >= lbl_1_data_460[i].pos.y && screen.x < 640.0f && screen.x > -64.0f && screen.y < 544.0f && screen.y > -64.0f) {
                    se3 = fn_1_5DC(0x6DA);
                    fn_1_80C(se3, screen, 1, 1);
                }
                tileB[i].pos.y = y;
                wob = (f32)(stage->frame % 6) / 6.0f;
                wob = 8.0 * sin(M_PI * (360.0f * wob) / 180.0);
                pos = tileB[i].pos;
                pos.x += wob;
                Hu3DModelPosSetV(tileB[i].mdl, &pos);
                rot = tileB[i].rot;
                rot.x += (i % 4 == 0) ? M765_RNDF(0.04f) : ((i % 4 == 1) ? M765_RNDF(0.04f) : ((i % 4 == 2) ? -M765_RNDF(0.04f) : -M765_RNDF(0.04f)));
                rot.z += (i % 4 == 0) ? M765_RNDF(0.04f) : ((i % 4 == 1) ? -M765_RNDF(0.04f) : ((i % 4 == 2) ? M765_RNDF(0.04f) : -M765_RNDF(0.04f)));
                tileB[i].rot = rot;
            }
            Hu3DModelRotSetV(tileB[i].mdl, &tileB[i].rot);
            if (tileB[i].slot >= 0) {
                Hu3DModelPosSetV(tileB[i].slot, &tileB[i].pos);
                Hu3DModelRotSetV(tileB[i].slot, &tileB[i].rot);
            }
        } else if (tileB[i].slot >= 0) {
            for (j = 0; j < 12; j++) {
                if (stage->mdlB[j] == tileB[i].slot) {
                    Hu3DModelPosSet(tileB[i].slot, tileB[i].pos.x, -2000.0f, tileB[i].pos.z);
                    tileB[i].slot = -1;
                    stage->idB[j] = -1;
                    break;
                }
            }
        }
    }
    k = 0.05f + 0.8f * t;
    Hu3DMotionTimeSet(stage->mdl10, k * Hu3DMotionMaxTimeGet(stage->mdl10));
    Hu3DModelObjPosGet(stage->mdl10, lbl_1_data_714, &stage->objPos);
    for (i = 29; i > 0; i--) {
        lbl_1_bss_14[i] = lbl_1_bss_14[i - 1];
    }
    lbl_1_bss_14[0] = stage->objPos;
    if (game->mode == 4) {
        f32 mag;

        cam->unk8 = 0;
        PSVECSubtract(&lbl_1_bss_14[29], &stage->objPos, &diff);
        mag = PSVECMag(&diff);
        if (mag) {
            cam->target = stage->objPos;
            cam->target.y = 800.0f;
            cam->follow = 0.02f;
            PSVECNormalize(&diff, &diff);
            PSVECScale(&diff, &diff, 900.0f);
            PSVECAdd(&stage->objPos, &diff, &pos);
            pos.y = 2400.0f;
            if (t < 0.1f) {
                k = t / 0.1f;
                k = M765_CLAMP(k, 0.0f, 1.0f);
                pos.x = cam->target.x + k * (pos.x - cam->target.x);
            } else if (t > 0.8f) {
                k = (t - 0.8f) / 0.1f;
                k = 1.0f - M765_CLAMP(k, 0.0f, 1.0f);
                pos.x = cam->target.x + k * (pos.x - cam->target.x);
            }
            cam->pos = pos;
        }
    }
    if (game->mode == 4) {
        if (cam->posBase.z < 500.0f && stage->obj90[0].id == scene->mdl3A[0]) {
            fn_1_B8B4(&stage->obj90[0], scene->mdl38, lbl_1_data_71F);
        } else if (cam->posBase.z > 700.0f && stage->obj90[0].id == scene->mdl38) {
            fn_1_B8B4(&stage->obj90[0], scene->mdl3A[0], lbl_1_data_704);
        }
        if (cam->posBase.z < -2400.0f && stage->obj90[2].id == scene->mdl3E[0]) {
            fn_1_B8B4(&stage->obj90[2], scene->mdl3E[1], lbl_1_data_70C);
        } else if (cam->posBase.z > -2200.0f && stage->obj90[2].id == scene->mdl3E[1]) {
            fn_1_B8B4(&stage->obj90[2], scene->mdl3E[0], lbl_1_data_70C);
        }
    }
    for (i = 0; i < 3; i++) {
        fn_1_A308(&stage->obj90[i]);
    }
    for (i = 0; i < 9; i++) {
        fn_1_5A08(&stage->obj44[i]);
    }
    fn_1_4E3C(stage);
    {
        GXColor color;

        pos = stage->sparkCenter;
        pos.y = lbl_1_data_6E8.y;
        Hu3DGLightPosSetV(stage->light, &pos, &lbl_1_data_6F4);
        k = (f32)stage->sparkCount / 24.0f;
        k = M765_CLAMP(k, 0.0f, 1.0f);
        color.r = lbl_1_data_700.r * k;
        color.g = lbl_1_data_700.g * k;
        color.b = lbl_1_data_700.b * k;
        color.a = lbl_1_data_700.a * k;
        Hu3DGLightColorSet(stage->light, color.r, color.g, color.b, color.a);
    }
    k = 0.5f + 0.5f * (1.0f - k);
    Hu3DAmbColorSet(0.6f * k, 0.3f * k, 0.3f * k);
    if (game->mode == 4) {
        stage->timer++;
    }
    stage->frame++;
    return ret;
}

void fn_1_A2B0(M765OBJ90 *obj)
{
    Hu3DModelKill(obj->mdl64);
    Hu3DModelKill(obj->mdl2C);
    Hu3DModelKill(obj->mdl2A);
    Hu3DModelKill(obj->mdl28);
    memset(obj, 0, sizeof(M765OBJ90));
}

#pragma dont_inline on
void fn_1_B8B4(M765OBJ90 *obj, s16 id, char *name)
{
    obj->id = id;
    strcpy(obj->name, name);
    Hu3DModelAttrReset(obj->mdl28, 1);
    Hu3DModelAttrReset(obj->mdl2A, 1);
    obj->unk30 = 0.5f;
    obj->state = 20;
}
#pragma dont_inline reset

void fn_1_D3D8(Vec *pos, s16 type, Mtx mtx)
{
    M765EFFPARAM *base;
    M765EFFPARAM *param;
    Vec vel;
    s16 i;

    if (type == 0) {
        base = &lbl_1_data_948;
    } else {
        base = &lbl_1_data_984;
    }
    param = base;
    if (type == 0) {
        for (i = 0; i < 6; i++) {
            vel.x = 3.0 * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            vel.y = 3.0 * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            vel.z = 2.0f;
            PSMTXMultVec(mtx, &vel, &param->vel);
            param->slot = type;
            fn_1_DA94(pos->x, pos->y, pos->z, 100.0f, param);
        }
        for (i = 0; i < 6; i++) {
            vel.x = 3.0 * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            vel.y = 3.0 * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            vel.z = 2.0f;
            PSMTXMultVec(mtx, &vel, &param->vel);
            param->slot = type;
            fn_1_DA94(pos->x, pos->y, pos->z, 90.0f, param);
        }
    } else {
        for (i = 0; i < 6; i++) {
            vel.x = 4.0 * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
            vel.y = 2.0f;
            vel.z = 4.0 * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
            PSMTXMultVec(mtx, &vel, &param->vel);
            param->slot = type;
            fn_1_DA94(pos->x, pos->y, pos->z, 400.0f, param);
        }
        for (i = 0; i < 6; i++) {
            vel.x = 4.0 * (3.9f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            vel.y = 2.0f;
            vel.z = 4.0 * (3.9f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
            PSMTXMultVec(mtx, &vel, &param->vel);
            param->slot = type;
            fn_1_DA94(pos->x, pos->y, pos->z, 360.0f, param);
        }
    }
}

s16 fn_1_DA94(f32 posX, f32 posY, f32 posZ, f32 scale, M765EFFPARAM *param)
{
    u32 *workP;
    HU3D_PARTICLE_DATA *particleDataP;
    HU3D_PARTICLE *particleP;
    s16 nextId;
    s16 *modelIdP;
    s16 id;
    s16 slot;
    HU3D_MODEL *modelP;
    M765EFFPARAM *effParam;
    s16 modelId;

    slot = param->slot;
    modelIdP = &lbl_1_bss_1B0[slot];
    workP = &lbl_1_bss_1A8[slot];
    id = -1;

    if (*modelIdP == -1) {
        return;
    }
    modelId = *modelIdP;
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
        particleDataP->cameraBit = 1;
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
    return id;
}

void fn_1_DD10(s16 idx)
{
    s16 *modelIdP = &lbl_1_bss_1B0[idx];
    u32 *workP = &lbl_1_bss_1A8[idx];
    ANIMDATA *anim = NULL;
    HU3D_PARTICLE *particleP;
    HU3D_PARTICLE_DATA *particleDataP;
    void *data;
    s16 j;

    if (*modelIdP == -1) {
        if (!anim) {
            data = HuDataSelHeapReadNum(0x8F0029, 0x10000000, 2);
            anim = HuSprAnimRead(data);
        }
        *modelIdP = Hu3DParticleCreate(anim, 150);
        Hu3DModelLayerSet(*modelIdP, 1);
        Hu3DParticleHookSet(*modelIdP, fn_1_DE90);
        Hu3DModelCameraSet(*modelIdP, 1);
        if ((void *)*workP == NULL) {
            *workP = (u32)HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M765EFFPARAM), HU_MEMNUM_OVL);
        }
        if (idx == 0) {
            Hu3DParticleBlendModeSet(*modelIdP, 0);
        } else {
            Hu3DParticleBlendModeSet(*modelIdP, 1);
        }
        particleP = Hu3DData[*modelIdP].hookData;
        particleP->emitCnt = 0;
        particleP->work = (void *)*workP;
        particleP->count = 1;
        for (particleDataP = particleP->data, j = 0; j < particleP->maxCnt; j++, particleDataP++) {
            particleDataP->scale = 0;
        }
    }
}

/* Positional audio from a 640x480 screen position. */
#pragma dont_inline on
void fn_1_80C(s32 se, Vec pos, s32 vol, s32 pan)
{
    f32 v;
    f32 p;
    f32 w;

    if (pan != 0) {
        p = 2.0f * (pos.x / 576.0f - 0.5f);
        p = 64.0f + 16.0f * p;
        HuAudFXPanning(se, (s16)p);
    }
    if (vol != 0) {
        v = pos.y / 480.0f;
        v = M765_CLAMP(v, 0.0f, 1.0f);
        w = 104.0f + 23.0f * v;
        HuAudFXVolSet(se, (s16)w);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_581C(M765OBJ44 *obj, s16 idx, M765STAGE *stage)
{
    M765STAGE *stageP = stage;
    M765GAME *game = stageP->game;
    M765CAM *cam = &game->cam;
    s16 mdl;

    memset(obj, 0, sizeof(M765OBJ44));
    obj->stage = stage;
    obj->idx = idx;
    obj->idx2 = idx;
    if (obj == &stage->obj44[0]) {
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F001A, HU_MEMNUM_OVL, 2));
        obj->mdl = mdl;
    } else {
        mdl = Hu3DModelLink(stage->obj44[0].mdl);
        obj->mdl = mdl;
    }
    {
        Vec zero = { 0.0f, 0.0f, 0.0f };
        Vec *p = &zero;
        obj->pos = *p;
    }
    Hu3DModelPosSetV(mdl, &obj->pos);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 4.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 0x40000002);
    Hu3DModelAttrSet(mdl, 1);
    obj->col = NULL;
}
#pragma dont_inline reset

/* Declared int with no return value (the hook ignores it). */
s32 fn_1_5688(MGACTOR *actor, s16 *idp)
{
    M765GAME *game = lbl_1_bss_0;
    M765STAGE *stage = &game->stage;
    M765CAM *cam = &game->cam;
    s16 *idP;
    s32 idx;
    M765OBJ44 *obj;
    Vec pos;
    Vec pos2;
    s32 se;
    s32 i;

    if (idp != 0) {
        idP = idp;
        idx = *idP;
        if (idx >= 0 && idx < 9) {
            obj = &stage->obj44[idx];
            if (obj->state == 2) {
                for (i = 0; i < 4; i++) {
                    if (stage->hitUsed[i] == 0) {
                        obj->timer = 300;
                        pos = obj->pos;
                        pos.y += 75.0f;
                        stage->hitUsed[i] = 1;
                        stage->hitPos[i] = pos;
                        break;
                    }
                }
                if (game->mode == 4) {
                    Hu3D3Dto2D(&obj->pos, cam->cameraBit, &pos2);
                    se = fn_1_5DC(0x6D9);
                    fn_1_80C(se, pos2, 1, 1);
                }
                obj->timer = 300;
                if (obj->col != 0) {
                    MgPlayerColDisable(obj->col);
                    obj->col = 0;
                }
            }
        }
    }
}

s32 fn_1_DF4(M765GAME *game, s32 arg)
{
    M765STAGE *stage = &game->stage;
    M765CAM *cam = &game->cam;
    s32 done = 0;
    s32 i;
    Vec lightPos;
    Vec shadowPos;
    Vec shadowTarget;

    fn_1_74E8(&game->cam);
    fn_1_2AA4(&game->stage);
    fn_1_71D8(&game->scene);
    for (i = 0; i < 4; i++) {
        fn_1_8B14(&game->player[i]);
    }
    if (MgSeqModeGet() == 2 || MgSeqModeGet() == 3 || MgSeqModeGet() == 4 || MgSeqModeGet() == 5 || MgSeqModeGet() == 6
        || MgSeqModeGet() == 7 || MgSeqModeGet() == 8) {
        MgActorExec();
    }
    if (game->mode == 4) {
        shadowPos = lbl_1_data_30;
        shadowTarget = lbl_1_data_3C;

        shadowPos.x += cam->targetBase.x;
        shadowPos.z += cam->targetBase.z;
        shadowTarget.x += cam->targetBase.x;
        shadowTarget.z += cam->targetBase.z;
        Hu3DShadowPosSet(&shadowPos, &lbl_1_data_48, &shadowTarget);
    }
    if (game->mode == 4) {
        lightPos = lbl_1_data_54;

        lightPos.x = cam->targetBase.x + lbl_1_data_54.x;
        lightPos.z = cam->targetBase.z + lbl_1_data_54.z;
        Hu3DGLightPosSetV(game->light, &lightPos, &lbl_1_data_60);
    }
    /* The minigame is over once no player is still playing. */
    if ((game->player[0].fell != 0 || game->player[0].goal != 0)
        && (game->player[1].fell != 0 || game->player[1].goal != 0)
        && (game->player[2].fell != 0 || game->player[2].goal != 0)
        && (game->player[3].fell != 0 || game->player[3].goal != 0)) {
        if (game->player[0].goal != 0 || game->player[1].goal != 0 || game->player[2].goal != 0
            || game->player[3].goal != 0) {
            if (game->se[2] >= 0) {
                fn_1_604(game->se[2]);
                game->se[2] = -1;
            }
        }
        done = 1;
    }
    game->frame++;
    return done;
}

void fn_1_B928(M765GAME *game)
{
    M765SCENE *scene = &game->scene;
    M765STAGE *stage = &game->stage;
    M765CAM *cam = &game->cam;
    Vec modelPos;
    Vec shadowPos;
    Vec shadowTarget;
    Vec shadowUp;
    s32 i;

    modelPos = (Vec){ 140.0f, 355.0f, -12800.0f };
    Hu3DMotionSet(scene->mdl44, scene->mot[5]);
    Hu3DModelPosSetV(scene->mdl44, &modelPos);
    Hu3DModelRotSet(scene->mdl44, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(scene->mdl44, 1);
    cam->posSm = (Vec){ 140.0f, 545.0f, -12090.0f };
    cam->posBase = cam->posSm;
    cam->pos = cam->posBase;
    cam->targetSm = (Vec){ 140.0f, 355.0f, -13780.0f };
    cam->targetBase = cam->targetSm;
    cam->target = cam->targetBase;
    cam->follow = 40.0f;
    cam->unk8 = 1;
    Hu3DCameraPerspectiveSet(cam->cameraBit, 45.0f, 20.0f, 50000.0f, 1.2f);
    for (i = 0; i < 4; i++) {
        M765PLAYER *player = &game->player[i];

        fn_1_98FC(player, 0, 0);
        *player->pos = (Vec){ 300.0f * i - 450.0f, 1500.0f, 4400.0f };
        player->rot->y = player->yaw = *player->actorRot = 180.0f;
        Hu3DModelAttrSet(player->mdl, 1);
    }
    Hu3DShadowTPLvlSet(0.5f);
    Hu3DModelShadowSet(scene->mdl44);
    shadowPos = (Vec){ 0.0f, 3000.0f, -100.0f };
    shadowTarget = (Vec){ 0.0f, 0.0f, 0.0f };
    shadowUp = (Vec){ 0.0f, 1.0f, 0.0f };
    PSVECAdd(&shadowPos, &modelPos, &shadowPos);
    PSVECAdd(&shadowTarget, &modelPos, &shadowTarget);
    Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
    game->step = 0;
    game->cnt = 0;
}

/* Intro: players drop in from above onto the stage. Returns 1 when done. */
s32 fn_1_BD0C(M765GAME *game)
{
    M765SCENE *scene = &game->scene;
    M765STAGE *stage = &game->stage;
    M765CAM *cam = &game->cam;
    M765PLAYER *player;
    s32 i;

    switch (game->step) {
    case 0:
        if (game->se[2] < 0) {
            game->se[2] = fn_1_5DC(0x6DC);
        }
        if (game->cnt == 40) {
            Hu3DMotionShiftSet(scene->mdl44, scene->mot[6], 0.0f, 4.0f, 0);
            lbl_1_bss_190[0] = lbl_1_bss_190[1] = lbl_1_bss_190[2] = lbl_1_bss_190[3] = 0;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (game->cnt == 20) {
            fn_1_5DC(0x34F);
        } else if (game->cnt >= 30) {
            Vec shadowOff;
            Vec shadowPos;
            Vec shadowTarget;
            Vec shadowUp;

            cam->unk8 = 1;
            cam->follow = 90.0f;
            cam->pos = (Vec){ 0.0f, 780.0f, 5630.0f };
            cam->target = (Vec){ 0.0f, 440.0f, 5000.0f };
            shadowPos = (Vec){ 0.0f, 3000.0f, 100.0f };
            shadowTarget = (Vec){ 0.0f, 0.0f, 0.0f };
            shadowUp = (Vec){ 0.0f, 1.0f, 0.0f };
            shadowOff = (Vec){ 0.0f, 0.0f, 4400.0f };
            PSVECAdd(&shadowPos, &shadowOff, &shadowPos);
            PSVECAdd(&shadowTarget, &shadowOff, &shadowTarget);
            Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (game->cnt >= 90) {
            for (i = 0; i < 4; i++) {
                player = &game->player[i];
                if (game->cnt == 90) {
                    Hu3DModelAttrReset(player->mdl, 1);
                    fn_1_98FC(player, 0, 7);
                } else if (game->cnt > 90) {
                    f32 t;

                    player->vy -= 0.75f;
                    player->pos->y += player->vy;
                    if (player->no == 0) {
                        t = (player->pos->y > 800.0f) ? 1.0f : player->pos->y / 800.0f;
                        t = 1.0f - M765_CLAMP(t, 0.0f, 1.0f);
                        Hu3DShadowTPLvlSet(0.5f * t);
                    }
                    if (lbl_1_bss_190[i] == 0 && player->pos->y <= 0.0f) {
                        Hu3DShadowTPLvlSet(0.5f);
                        player->pos->y = 0.0f;
                        player->motNoNext = 3;
                        player->unk48 = 0;
                        lbl_1_bss_190[i] = 1;
                        omVibrate(player->no, 30, 7, 3);
                        fn_1_79A0(cam, 10, 10.0f, 0.95f, 90.0f);
                    }
                }
            }
        }
        if (lbl_1_bss_190[0] != 0 && lbl_1_bss_190[1] != 0 && lbl_1_bss_190[2] != 0 && lbl_1_bss_190[3] != 0) {
            lbl_1_bss_190[0] = lbl_1_bss_190[1] = lbl_1_bss_190[2] = lbl_1_bss_190[3] = 0;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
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
                cam->unk8 = 1;
                cam->follow = 30.0f;
                cam->pos = (Vec){ 0.0f, 2400.0f, 5735.0f };
                cam->target = (Vec){ 0.0f, 800.0f, 4785.0f };
                game->step++;
                game->cnt = 0;
            }
        }
        break;
    case 4:
        if (game->cnt >= 30) {
            Hu3DModelAttrSet(scene->mdl44, 1);
            game->step = 0;
            game->cnt = 0;
            return 1;
        }
        break;
    }
    game->cnt++;
    return 0;
}

/* Per frame player update: voice position, nearest rival, COM input, state machine. */
s32 fn_1_8B14(M765PLAYER *player)
{
    M765GAME *game = player->game;
    M765CAM *cam = &game->cam;
    M765STAGE *stage = &game->stage;
    M765INPUT *input = &player->input;
    M765PLAYER *nearest;
    M765PLAYER *other;
    Vec diff;
    Vec world;
    Vec scr;
    Vec scr2;
    f32 t;
    f32 pan;
    f32 vol;
    f32 minDist;
    f32 dist;
    f32 vz;
    f32 ang;
    f32 shift;
    s32 attr;
    s32 done;
    s32 i;
    int Hu3D3Dto2D(); /* MATCH HACK */

    Hu3D3Dto2D(player->pos, cam->cameraBit, &scr);
    t = 2.0f * (scr.x / 576.0f - 0.5f);
    t = (t > 1.0f) ? 1.0f : ((t < -1.0f) ? -1.0f : t);
    pan = 64.0f + 16.0f * t;
    CharModelVoicePanSet(player->charNo, pan);
    t = scr.y / 480.0f;
    t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
    vol = 104.0f + 23.0f * t;
    CharModelVoiceVolSet(player->charNo, vol);

    nearest = NULL;
    minDist = 1000000000.0f;
    for (i = 0; i < 4; i++) {
        other = &game->player[i];
        if (other != player && other->fell == 0 && player->fell == 0) {
            PSVECSubtract(other->pos, player->pos, &diff);
            diff.y = 0.0f;
            dist = PSVECMag(&diff);
            dist = (dist < 0.0f) ? 0.0f : dist;
            if (dist < minDist) {
                minDist = dist;
                nearest = other;
            }
        }
    }
    player->nearest = nearest;
    player->nearDist = (nearest != 0) ? minDist : 0.0f;

    if (input->state != 0 && player->fell == 0) {
        fn_1_E514(input);
        MgPlayerPadSet(player->mg, input->stickX, input->stickY, input->btnDown, input->btn);
    }

    switch (player->state) {
    case 0:
        if (player->fell == 0 && player->goal == 0 && player->actorPos[1] < -180.0f) {
            player->timer = 0;
            player->state = 10;
            player->unkC = 0;
            player->unk6 = 0;
            break;
        }
        if (player->actorPos[2] <= -11060.0f && player->actorPos[1] <= 50.0f && player->fell == 0 && player->mg->mode == 0) {
            fn_1_98FC(player, 0, 2);
            Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
            Hu3DModelAttrReset(player->mdl, 1);
            player->pos->y = player->actorPos[1] = 0.0f;
            player->goal = 1;
            player->timer = 0;
            player->state = 30;
            player->unkC = 0;
            player->unk6 = 0;
        }
        break;
    case 10:
        if (fn_1_9504(player) != 0) {
            player->state = 20;
            player->timer = 0;
        }
        break;
    case 20:
        Hu3DModelAttrSet(player->mdl, 1);
        MgPlayerVibrateKill(player->mg);
        player->state++;
        player->timer = 0;
        break;
    case 30:
        done = 1;
        if (player->pos->z > -11660.0f) {
            vz = -10.0f;
            player->motNoNext = 2;
            player->unk48 = 1;
            if (player->nearest != 0 && player->nearDist < 150.0f && player->pos->z > player->nearest->pos->z) {
                player->motNoNext = 0;
                player->unk48 = 1;
                vz = 0.0f;
            }
            player->pos->z += vz;
            done = 0;
        }
        ang = (180.0f - player->rot->y > 180.0f) ? (180.0f - player->rot->y) - 360.0f
            : ((180.0f - player->rot->y <= -180.0f) ? 360.0f + (180.0f - player->rot->y) : 180.0f - player->rot->y);
        if (((ang >= 0.0f) ? ang : -ang) > 5.0f) {
            player->rot->y += (ang < 0.0f) ? -5.0f : 5.0f;
            done = 0;
        } else {
            player->rot->y = 180.0f;
        }
        if (done != 0) {
            player->motNoNext = 0;
            player->unk48 = 1;
            player->state++;
            player->timer = 0;
        }
        break;
    case 21:
    case 31:
    case 40:
        break;
    }

    if (player->active == 0 || player->fell != 0) {
        MgPlayerPadSet(player->mg, 0, 0, 0, 0);
    }
    if (player->spawned == 0 && player->motNo != player->motNoNext && (s16)Hu3DMotionShiftIDGet(player->mdl) < 0) {
        shift = 4.0f;
        player->motNo = player->motNoNext;
        Hu3DModelAttrReset(player->mdl, 0x40000001);
        if (player->unk48 != 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(player->mdl, player->mot[player->motNo], 0.0f, shift, attr);
    }
    if (player->actorPos[1] < -500.0f) {
        player->actorPos[1] = 1000.0f;
        player->mg->actor->velY = 0.0f;
    }
    if (player->fell == 0 && game->mode == 4) {
        fn_1_9C1C((Vec *)player->actorPos, (s16)cam->cameraBit, &scr2);
        if (scr2.y < 60.0f) {
            if (player->actorPos[2] >= -10800.0f) {
                scr2.y = 60.0f;
                Hu3D2Dto3D(&scr2, cam->cameraBit, &world);
                player->actorPos[0] = world.x;
                player->actorPos[2] = world.z;
            }
        } else if (scr2.y > 420.0f) {
            scr2.y = 420.0f;
            Hu3D2Dto3D(&scr2, cam->cameraBit, &world);
            player->actorPos[0] = world.x;
            player->actorPos[2] = world.z;
        }
        player->screenPos = scr2;
    }
    player->timer++;
    return 0;
}

/* Fall off the stage sequence. Returns 1 when finished. */
s32 fn_1_9504(M765PLAYER *player)
{
    M765GAME *game = player->game;
    M765CAM *cam = &game->cam;
    M765STAGE *stage = &game->stage;
    Vec dir;
    Vec savedPos;
    f32 dist;
    s32 i;

    switch (player->unk6) {
    case 0:
        omVibrate(player->no, 30, 20, 0);
        fn_1_5DC(0x6DD);
        fn_1_98FC(player, 0, 11);
        Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrReset(player->mdl, 1);
        player->vy = sqrtf(2700.0f);
        PSVECSubtract(&cam->targetBase, player->pos, &dir);
        dir.y = 0.0f;
        if (dir.x || dir.z) {
            PSVECNormalize(&dir, &dir);
            dir.z = -((dir.z >= 0.0f) ? dir.z : -dir.z);
            PSVECScale(&dir, &dir, 40.0f);
            player->fallVel = dir;
        } else {
            player->fallVel = (Vec){ 0.0f, 0.0f, -40.0f };
        }
        player->fell = 1;
        player->unk6++;
        player->unkC = 0;
        /* fall through */
    case 1:
        player->vy += 0.75f;
        player->pos->y += player->vy;
        savedPos = *player->pos;
        PSVECAdd(player->pos, &player->fallVel, player->pos);
        for (i = 0; i < 3; i++) {
            M765OBJ90 *obj = &stage->obj90[i];

            PSVECSubtract(player->pos, &obj->pos, &dir);
            dist = PSVECMag(&dir);
            if (dist < 400.0f && dist > 0.0f) {
                player->pos->y = savedPos.y;
                break;
            }
        }
        if (player->unkC >= 120) {
            Hu3DModelShadowReset(player->mdl);
            player->motNoNext = 0;
            player->unk48 = 1;
            return 1;
        }
        break;
    }
    player->unkC++;
    return 0;
}

/* COM brain: decides when to act, then hands over to fn_1_EA80. */
void fn_1_E514(M765INPUT *input)
{
    M765PLAYER *player = input->player;
    M765GAME *game = player->game;
    M765STAGE *stage = &game->stage;
    Vec diff;
    s32 i;
    f32 limit;
    f32 target;
    f32 t1;
    f32 t2;
    f32 dist;

    input->blocked = 0;
    for (i = 0; i < 3; i++) {
        M765OBJ90 *obj = &stage->obj90[i];

        if (obj->flag80 != 0) {
            PSVECSubtract((Vec *)player->actorPos, &obj->pos68, &diff);
            diff.y = 0.0f;
            dist = PSVECMag(&diff);
            if (dist < 150.0f) {
                input->blocked = 1;
                break;
            }
        }
    }
    input->stickX = 0;
    input->stickY = 0;
    input->btnDown = 0;
    input->btn = 0;
    switch (input->aiState) {
    case 0:
        if (player->nearest && player->nearDist < 300.0f && player->actorPos[2] < player->nearest->actorPos[2]) {
            input->counter = 0;
            input->delay = 0;
            input->aiState = 10;
            break;
        }
        if (input->blocked != 0) {
            input->counter = 0;
            input->delay = 0;
            input->aiState = 10;
            break;
        }
        if (input->counter > input->delay) {
            limit = 480.0f * (1.0f - stage->unk13A0);
            if (input->level == 0) {
                target = 192.0f + 50.0f * ((frand() % 0xFFFF) / 65535.0f) - 25.0f;
            } else {
                if (input->level == 1) {
                    t1 = 264.0f + 50.0f * ((frand() % 0xFFFF) / 65535.0f) - 25.0f;
                } else {
                    if (input->level == 2) {
                        t2 = 312.0f + 50.0f * ((frand() % 0xFFFF) / 65535.0f) - 25.0f;
                    } else {
                        t2 = 360.0f + 50.0f * ((frand() % 0xFFFF) / 65535.0f) - 25.0f;
                    }
                    t1 = t2;
                }
                target = t1;
            }
            input->target = target;
            if (input->target > limit - 100.0f) {
                input->target = limit - 100.0f;
            }
            input->counter = 0;
            input->delay = 0;
            input->aiState++;
        }
        break;
    case 1:
        if (player->nearest && player->nearDist < 300.0f && player->actorPos[2] < player->nearest->actorPos[2]) {
            input->counter = 0;
            input->delay = 0;
            input->aiState = 10;
            break;
        }
        if (input->blocked != 0) {
            input->counter = 0;
            input->delay = 0;
            input->aiState = 10;
            break;
        }
        if (player->screenPos.y > input->target) {
            input->counter = 0;
            input->delay = 0;
            input->aiState = 10;
        }
        break;
    case 10:
        fn_1_EA80(input);
        break;
    }
    input->counter++;
}

#define M765_ABS(x) ((x) >= 0.0f ? (x) : -(x))
#define M765_TILE(stage, idx) ((idx) < 0 ? NULL : ((idx) >= 100 ? &(stage)->tileB[(idx) - 100] : &(stage)->tileA[(idx)]))
#define M765_AIM(tgt)                                     \
    PSVECSubtract((tgt), (Vec *)player->actorPos, &diff); \
    diff.y = 0.0f;                                        \
    mag = PSVECMag(&diff);                                \
    if (M765_ABS(mag) >= 40.0f) {                         \
        PSVECNormalize(&diff, &diff);                     \
        sx = diff.x;                                      \
        sz = diff.z;                                      \
    }
#define M765_AI_RESET(d) \
    input->delay = (d);  \
    input->aiState = 0;  \
    input->counter = 0;  \
    input->step = 0;     \
    input->tick = 0

/* COM action step machine (aiState 10): walks to the next floor tile, jumps (btn 0x100) over gaps and
 * big objects, and steers by smoothing the stick toward (sx, sz). */
void fn_1_EA80(M765INPUT *input)
{
    M765PLAYER *player = input->player;
    M765GAME *game = player->game;
    M765STAGE *stage = &game->stage;
    f32 sx;
    f32 sz;
    s32 i;
    f32 rate;
    f32 mag;
    M765TILE *tile;
    Vec diff;
    Vec tmp;
    Vec goal;
    Vec cur;
    Vec side;
    Vec up;
    Vec upSrc = { 0.0f, 1.0f, 0.0f };
    Vec *upP = &upSrc;
    f32 bottom;

    up = *upP;
    sx = sz = 0.0f;
    switch (input->step) {
    case 0:
        if (player->mg->mode == 1) {
            break;
        }
        if (player->floor < 0) {
            goal = *(player->actorPos[0] < 0.0f ? &stage->tileA[0].pos : &stage->tileA[2].pos);
            if (player->actorPos[2] > 3900.0f) {
                M765_AIM(&goal);
                if (player->actorPos[2] < 4100.0f) {
                    input->goal = goal;
                    input->step = 10;
                    input->tick = 0;
                }
            } else {
                M765_AI_RESET(frandmod(15) + 15);
            }
        } else {
            tile = M765_TILE(stage, player->floor);
            if (tile->link[1] >= 0) {
                if (lbl_1_bss_1B8 & 1) {
                    input->tile = (player->no & 1) ? tile->link[0] : tile->link[1];
                } else {
                    input->tile = (player->no & 1) ? tile->link[1] : tile->link[0];
                }
            } else {
                input->tile = tile->link[0];
            }
            if (input->tile < 0) {
                tile = M765_TILE(stage, player->floor);
                goal = tile->pos;
                goal.z -= 160.0f;
                M765_AIM(&goal);
                if (mag < 45.0f) {
                    tmp = *(Vec *)player->actorPos;
                    tmp.z -= 500.0f;
                    input->goal = tmp;
                    input->step = 10;
                    input->tick = 0;
                }
            } else {
                if (player->onGround != 0) {
                    input->step = 2;
                    input->tick = 0;
                } else {
                    input->step++;
                    input->tick = 0;
                }
                break;
            }
        }
        if (player->nearest != 0 && player->nearDist < 200.0f && player->actorPos[2] > player->nearest->actorPos[2]) {
            M765_AI_RESET(frandmod(5) + 10);
        }
        break;
    case 1:
        if (input->tile == 1000) {
            goal = (Vec){ 354.0f, 0.0f, -3266.0f };
        } else {
            tile = M765_TILE(stage, input->tile);
            goal = tile->pos;
        }
        tile = M765_TILE(stage, player->floor);
        cur = tile->pos;
        PSVECSubtract(&goal, &cur, &diff);
        diff.y = 0.0f;
        mag = 99999.99f;
        if (diff.x || diff.z) {
            PSVECNormalize(&diff, &diff);
            PSVECCrossProduct(&diff, &up, &side);
            PSVECScale(&diff, &tmp, (player->floor >= 100) ? 160.0f : 200.0f);
            PSVECAdd(&cur, &tmp, &tmp);
            PSVECScale(&side, &diff, ((player->no / 2) & 1) ? 50.0f : -50.0f);
            PSVECAdd(&tmp, &diff, &tmp);
            M765_AIM(&tmp);
        }
        if (mag < 45.0f) {
            tmp = goal;
            PSVECScale(&side, &diff, ((player->no / 2) & 1) ? 50.0f : -50.0f);
            PSVECAdd(&tmp, &diff, &tmp);
            input->goal = tmp;
            input->step = 10;
            input->tick = 0;
        }
        if (player->nearest != 0 && player->nearDist < 200.0f) {
            if (player->actorPos[2] > player->nearest->actorPos[2]) {
                sx = 0.0f;
                input->dirX = sx;
                input->dirZ = sz = 0.0f;
                M765_AI_RESET(frandmod(5) + 10);
            } else {
                input->dirX = sx;
                input->dirZ = sz;
            }
        }
        break;
    case 2:
        goal = (Vec){ -200.0f, 0.0f, -4244.0f };
        goal.x += 80.0f * ((f32)player->no - 1.5f);
        M765_AIM(&goal);
        if (player->nearest != 0 && player->nearDist < 120.0f && player->actorPos[2] > player->nearest->actorPos[2]) {
            sz = 0.0f;
            sx = sz;
        }
        if (mag < 200.0f) {
            input->step++;
            input->tick = 0;
        }
        break;
    case 3:
        goal = (Vec){ -196.0f, 0.0f, -4544.0f };
        M765_AIM(&goal);
        if (player->nearest != 0 && player->nearDist < 120.0f && player->actorPos[2] > player->nearest->actorPos[2]) {
            sz = 0.0f;
            sx = sz;
        }
        if (mag < 60.0f) {
            sz = 0.0f;
            sx = sz;
            if (player->screenPos.y > 144.0f) {
                input->goal = stage->tileA[15].pos;
                input->step = 10;
                input->tick = 0;
            }
        }
        break;
    case 10:
        if (player->mg->stunTime > 0.0f || player->screenPos.y < 105.6f) {
            M765_AI_RESET(frandmod(5) + 10);
            break;
        }
        bottom = 480.0f * (1.0f - stage->unk13A0);
        if (player->screenPos.y < bottom) {
            for (i = 0; i < 3; i++) {
                M765OBJ90 *obj = &stage->obj90[i];

                if (obj->flag80 != 0) {
                    PSVECSubtract(&input->goal, &obj->pos68, &diff);
                    diff.y = 0.0f;
                    mag = PSVECMag(&diff);
                    if (mag < 150.0f) {
                        M765_AI_RESET(frandmod(5) + 10);
                        break;
                    }
                }
            }
        }
        input->step++;
        input->tick = 0;
        break;
    case 11:
        if (player->mg->mode != 1) {
            input->btnDown |= 0x100;
            input->btn |= 0x100;
        } else {
            input->flag = 0;
            input->step++;
            input->tick = 0;
        }
        break;
    case 12:
        input->btn |= 0x100;
        if (input->flag == 0) {
            if (player->mg->actor->velY < 0.0f) {
                input->flag = 1;
            }
        } else if (player->mg->actor->velY > 0.0f) {
            sx = 0.0f;
            input->dirX = sx;
            input->dirZ = sz = 0.0f;
            input->step = 15;
            input->tick = 0;
            break;
        }
        PSVECSubtract(&input->goal, (Vec *)player->actorPos, &diff);
        diff.y = 0.0f;
        mag = PSVECMag(&diff);
        if (M765_ABS(mag) >= 10.0f) {
            PSVECNormalize(&diff, &diff);
            sx = diff.x;
            sz = diff.z;
        }
        input->dirX = sx;
        input->dirZ = sz;
        if (mag < 10.0f || player->mg->mode != 1) {
            input->step++;
            input->tick = 0;
        }
        break;
    case 13:
        if (player->mg->mode != 1) {
            input->step++;
            input->tick = 0;
        }
        break;
    case 14:
        sx = 0.0f;
        input->dirX = sx;
        input->dirZ = sz = 0.0f;
        input->delay = (input->level == 0) ? 0 : ((input->level == 1) ? 0 : ((input->level == 2) ? frandmod(10) + 10 : frandmod(20) + 20));
        input->aiState = 0;
        input->counter = 0;
        input->step = 0;
        input->tick = 0;
        break;
    case 15:
        PSVECSubtract(&input->goal, (Vec *)player->actorPos, &diff);
        diff.y = 0.0f;
        mag = PSVECMag(&diff);
        if (mag > 100.0f) {
            M765_AIM(&input->goal);
        }
        if (player->mg->mode != 1) {
            if (player->screenPos.y > input->target) {
                input->delay = frandmod(6);
            } else {
                input->delay = frandmod(10) + 10;
            }
            input->aiState = 0;
            input->counter = 0;
            input->step = 0;
            input->tick = 0;
        }
        break;
    }
    if (input->level == 0 || input->level == 1) {
        if (input->blocked != 0) {
            input->dirX = sx;
            input->dirZ = sz;
        }
        if (player->nearest != 0 && player->nearDist < 300.0f && player->actorPos[2] < player->nearest->actorPos[2]) {
            input->dirX = sx;
            input->dirZ = sz;
        }
    }
    rate = (input->level == 0) ? 0.1f : ((input->level == 1) ? 0.08f : ((input->level == 2) ? 0.07f : 0.06f));
    input->dirX = input->dirX + rate * (sx - input->dirX);
    input->dirZ = input->dirZ + rate * (sz - input->dirZ);
    input->dirX = M765_CLAMP(input->dirX, -1.0f, 1.0f);
    input->dirZ = M765_CLAMP(input->dirZ, -1.0f, 1.0f);
    input->stickX = (s8)(56.0f * input->dirX);
    input->stickY = (s8)(56.0f * -input->dirZ);
    input->tick++;
}

/* Launcher update: picks a target player, tracks them with the barrel, fires cannonballs. */
s32 fn_1_A308(M765OBJ90 *obj)
{
    M765STAGE *stage = obj->stage;
    M765GAME *game = stage->game;
    M765SCENE *scene = &game->scene;
    M765CAM *cam = &game->cam;
    s32 ret;
    s32 skipAim;
    s32 fired;
    MtxPtr hm;
    M765OBJ90 *other;
    M765PLAYER *best;
    M765PLAYER *pl;
    Vec *src;
    Mtx rot;
    Mtx m;
    Vec tmp;
    Vec pos;
    Vec fwd;
    Vec upV;
    Vec aim;
    Vec dir;
    Vec axis;
    Vec hit;
    Vec axisY;
    Vec offs;
    Vec screen;
    Quaternion q1;
    Quaternion q2;
    Quaternion q3;
    Vec scr;
    f32 mag;
    f32 t;
    f32 aimY;
    f32 bestDist;
    f32 dot;
    f32 deg;
    f32 ang;
    u16 flags;
    s32 i;
    s32 se;
    s32 j;
    int Hu3D3Dto2D(); /* MATCH HACK */

    axisY = (Vec){ 0.0f, 1.0f, 0.0f };
    ret = 0;
    skipAim = 0;
    fired = 0;
    obj->flag80 = 0;
    offs = (Vec){ 0.0f, 0.0f, 0.0f };
    switch (obj->state) {
    case 0:
        Hu3DModelAttrSet(obj->mdl28, 1);
        Hu3DModelAttrSet(obj->mdl2A, 1);
        obj->id = -1;
        break;
    case 10:
        break;
    case 20:
        if (obj->timer > 3) {
            obj->timer = obj->idx * 20;
            obj->state = 30;
            obj->dir = 1;
        }
        break;
    case 30:
        if (obj->id < 0) {
            obj->timer = 0;
            obj->state = 0;
            break;
        }
        if (obj->id != scene->mdl38) {
        if (obj->target == 0) {
            if (M765_ABS(obj->pos.z - cam->targetBase.z) < 100.0f) {
                obj->dir = 0;
            } else if (obj->pos.z < cam->targetBase.z) {
                obj->dir = 1;
            } else {
                obj->dir = -1;
            }
        } else {
            if (M765_ABS(obj->pos.z - obj->target->actorPos[2]) < 100.0f) {
                obj->dir = 0;
            } else if (obj->pos.z < obj->target->actorPos[2]) {
                obj->dir = 1;
            } else {
                obj->dir = -1;
            }
            if (obj->id == scene->mdl3A[1] || obj->id == scene->mdl3E[1]) {
                obj->dir = obj->dir * -1;
            }
        }
        } else {
            if (obj->unk30 > 0.55f) {
                obj->dir = -1;
                obj->sway -= 0.00004f;
            } else if (obj->unk30 < 0.35f) {
                obj->dir = 1;
                obj->sway += 0.00004f;
            }
        }
        if (obj->dir < 0) {
            obj->sway -= 0.00002f;
        } else if (obj->dir > 0) {
            obj->sway += 0.00002f;
        } else {
            obj->sway *= 0.91f;
        }
        obj->sway = M765_CLAMP(obj->sway, -0.002f, 0.002f);
        if (obj->target != 0 && game->mode == 4) {
            PSVECSubtract(&obj->pos68, (Vec *)obj->target->actorPos, &tmp);
            tmp.y = 0.0f;
            mag = PSVECMag(&tmp);
            if (obj->id != scene->mdl38) {
                if (obj->dir == 0 && obj->timer > 30 && mag < 120.0f && obj->vis >= 20) {
                    obj->timer = 0;
                    obj->state = 40;
                    obj->shootTimer = 0;
                }
            } else if (obj->timer > 60 && mag < 120.0f && obj->vis >= 20) {
                obj->timer = 0;
                obj->state = 40;
                obj->shootTimer = 0;
            }
            if (obj->shootTimer > 300 && obj->vis >= 20) {
                obj->timer = 0;
                obj->state = 40;
                obj->shootTimer = 0;
            }
        }
        break;
    case 40:
        obj->sway *= 0.9f;
        if (obj->id < 0) {
            obj->timer = 0;
            obj->state = 0;
            break;
        }
        if (obj->target == 0) {
            obj->timer = 0;
            obj->state = 30;
            break;
        }
        obj->flag80 = 1;
        if (obj->timer > 10) {
            skipAim = 1;
            for (i = 0; i < 9; i++) {
                if (stage->obj44[i].active == 0) {
                    stage->obj44[i].active = 1;
                    stage->obj44[i].launcher = obj;
                    fired = 1;
                    break;
                }
            }
            obj->timer = 0;
            obj->state++;
        }
        break;
    case 41:
        obj->sway *= 0.9f;
        skipAim = 1;
        obj->flag80 = 1;
        if (obj->timer > 90) {
            obj->flag80 = 0;
            obj->timer = 0;
            obj->state = 30;
        }
        break;
    }
    Hu3D3Dto2D(&obj->pos, cam->cameraBit, &screen);
    if (obj->se < 0 && screen.x < 640.0f && screen.x > -64.0f && screen.y < 544.0f && screen.y > -64.0f && obj->state == 30 && game->mode == 4) {
        obj->se = fn_1_5DC(0x6D7);
    }
    if (obj->se >= 0) {
        fn_1_80C(obj->se, screen, 1, 1);
        if (!(screen.x < 640.0f && screen.x > -64.0f && screen.y < 544.0f && screen.y > -64.0f && obj->state == 30 && game->mode == 4)) {
            fn_1_604(obj->se);
            obj->se = -1;
        }
    }
    if (fired != 0 && game->mode == 4) {
        se = fn_1_5DC(0x6D8);
        fn_1_80C(se, screen, 1, 1);
    }
    if (obj->id >= 0) {
        obj->unk30 += obj->sway;
        obj->unk30 = (obj->unk30 > 1.0f) ? 0.0f : ((obj->unk30 < 0.0f) ? 1.0f : obj->unk30);
        Hu3DMotionTimeSet(obj->id, obj->unk30 * Hu3DMotionMaxTimeGet(obj->id));
        Hu3DMotionSpeedSet(obj->id, 0.0f);
        Hu3DModelObjMtxGet(obj->id, obj->name, m);
        obj->pos.x = m[0][3];
        obj->pos.y = m[1][3];
        obj->pos.z = m[2][3];
        hm = Hu3DData[obj->mdl28].mtx;
        PSMTXCopy(m, hm);
        m[0][3] = 0.0f;
        m[1][3] = 0.0f;
        m[2][3] = 0.0f;
        hm = Hu3DData[obj->mdl2A].mtx;
        fwd.x = hm[0][2];
        fwd.y = hm[1][2];
        fwd.z = hm[2][2];
        PSVECNormalize(&fwd, &fwd);
        if (obj->state == 41 && obj->timer > 5 && obj->timer <= 35) {
            t = (f32)(obj->timer - 5) / 30.0f;
            t = sin(M_PI * (180.0f * t) / 180.0);
            t = t * t;
            PSVECScale(&fwd, &offs, 30.0f * -t);
        }
        upV.x = hm[0][1];
        upV.y = hm[1][1];
        upV.z = hm[2][1];
        PSVECNormalize(&upV, &upV);
        PSMTXMultVec(hm, &lbl_1_data_92C, &pos);
        PSVECAdd(&obj->pos, &pos, &obj->pos58);
        if (obj->target != 0 && skipAim == 0) {
            aim = fwd;
            if (aim.x || aim.z) {
                PSVECNormalize(&aim, &aim);
            }
            pos = *(Vec *)obj->target->actorPos;
            pos.y -= 40.0f;
            if (pos.y > 165.0f) {
                pos.y = 165.0f;
            }
            PSVECSubtract(&pos, &obj->pos58, &dir);
            if (dir.x || dir.z) {
                PSVECNormalize(&dir, &dir);
            }
            if ((aim.x || aim.z) && (dir.x || dir.z)) {
                fn_1_10A8(&q1, &aim, &dir);
                C_QUATMtx(&q2, hm);
                PSQUATMultiply(&q1, &q2, &q3);
                C_QUATSlerp(&q2, &q3, &q3, 0.06f);
                PSMTXQuat(rot, &q3);
                PSMTXCopy(rot, hm);
            }
            fn_1_10A8(&q1, &upV, &axisY);
            C_QUATMtx(&q2, hm);
            PSQUATMultiply(&q1, &q2, &q3);
            C_QUATSlerp(&q2, &q3, &q3, 0.0015f);
            PSMTXQuat(rot, &q3);
            PSMTXCopy(rot, hm);
            dot = PSVECDotProduct(&upV, &axisY);
            ang = acos(dot);
            deg = 180.0 * (ang / M_PI);
            if (deg > 50.0f) {
                tmp.x = upV.x;
                tmp.y = 0.0f;
                tmp.z = upV.z;
                if (tmp.x || tmp.z) {
                    PSVECNormalize(&tmp, &tmp);
                    PSVECCrossProduct(&upV, &tmp, &axis);
                    PSMTXRotAxisRad(rot, &axis, 0.87266463f);
                    PSMTXMultVec(rot, &axisY, &tmp);
                    fn_1_10A8(&q1, &upV, &tmp);
                    C_QUATMtx(&q2, hm);
                    PSQUATMultiply(&q1, &q2, &q3);
                    PSMTXQuat(rot, &q3);
                    PSMTXCopy(rot, hm);
                }
            }
        }
        Hu3D3Dto2D(&obj->pos, cam->cameraBit, &scr);
        if (game->mode != 4 || scr.x < -28.800001f || scr.x > 604.8f || scr.y < -24.0f || scr.y > 504.0f) {
            obj->vis = M765_CLAMP(obj->vis - 1, 0, 20);
        } else {
            obj->vis = M765_CLAMP(obj->vis + 1, 0, 20);
        }
        {
            GXColor color = { 0xFF, 0xFF, 0xFF, 0xFF };
            Vec nUp = { 0.0f, 1.0f, 0.0f };
            Vec p0;
            Vec p1;

            obj->pos74 = obj->pos68;
            p0 = obj->pos58;
            PSVECScale(&fwd, &tmp, 10000.0f);
            PSVECAdd(&p0, &tmp, &p1);
            flags = 0;
            hit = (Vec){ 0.0f, 0.0f, 0.0f };
            aimY = 0.0f;
            if (obj->target != 0) {
                if (obj->target->fell == 0) {
                    aimY = obj->target->actorPos[1] - 40.0f;
                }
                if (aimY > 165.0f) {
                    aimY = 165.0f;
                }
            }
            obj->aimY = obj->aimY + 0.1f * (aimY - obj->aimY);
            if (fn_1_1774(&nUp, obj->aimY, &p0, &p1, &flags) != 0 && flags != 0) {
                if (flags == 1) {
                    src = &p0;
                } else {
                    src = &p1;
                }
                hit = *src;
                if (obj->flag80 == 0) {
                    PSVECSubtract(&hit, &obj->pos68, &tmp);
                    PSVECScale(&tmp, &tmp, 0.2f);
                    mag = PSVECMag(&tmp);
                    if (mag > 30.0f) {
                        PSVECScale(&tmp, &tmp, 30.0f / mag);
                    }
                    PSVECAdd(&obj->pos68, &tmp, &obj->pos68);
                }
                Hu3DModelPosSetV(obj->mdl64, &obj->pos68);
            }
        }
        if (obj->flag80 != 0) {
            Hu3DMotionSpeedSet(obj->mdl64, 4.0f);
            Hu3DModelAttrReset(obj->mdl64, 0x40000004);
        } else {
            Hu3DMotionSpeedSet(obj->mdl64, 4.0f);
            Hu3DModelAttrSet(obj->mdl64, 0x40000004);
        }
        if (obj->vis >= 20) {
            Hu3DModelScaleSet(obj->mdl64, 0.3f, 0.3f, 0.3f);
            Hu3DModelAttrReset(obj->mdl64, 1);
            obj->shootTimer++;
        } else if (obj->vis != 0) {
            t = (f32)obj->vis / 20.0f;
            Hu3DModelScaleSet(obj->mdl64, 0.3f * t, 0.3f * t, 0.3f * t);
            Hu3DModelAttrReset(obj->mdl64, 1);
        } else {
            Hu3DModelAttrSet(obj->mdl64, 1);
        }
        if (obj->state == 30) {
            best = NULL;
            for (i = 0; i < 3; i++) {
                other = &stage->obj90[i];
                if (obj != other && other->vis >= 20 && obj->idx > other->idx) {
                    best = other->target;
                    break;
                }
            }
            obj->target = NULL;
            bestDist = 99999.99f;
            for (i = 0; i < 4; i++) {
                pl = &game->player[i];
                if (pl->fell == 0 && pl->goal == 0 && pl != best) {
                    pos = *pl->pos;
                    PSVECSubtract(&hit, &pos, &tmp);
                    mag = PSVECMag(&tmp);
                    if (mag < bestDist - 100.0f) {
                        obj->target = pl;
                        bestDist = mag;
                    }
                }
            }
        }
    }
    PSVECSubtract(&obj->pos, &obj->posOld, &tmp);
    tmp.y = 0.0f;
    mag = PSVECMag(&tmp);
    Hu3DMotionSpeedSet(obj->mdl28, 4.0f * (mag / 20.0f) * ((obj->sway < 0.0f) ? 1.0f : -1.0f));
    PSVECAdd(&obj->pos, &offs, &pos);
    Hu3DModelPosSetV(obj->mdl2A, &pos);
    obj->posOld = obj->pos;
    obj->timer++;
    return ret;
}

/* End scene setup. Pays 10 coins (GwPlayer.mgCoinBonus) to every player that reached the goal. */
void fn_1_C9C0(M765GAME *game)
{
    M765SCENE *scene = &game->scene;
    M765STAGE *stage = &game->stage;
    M765CAM *cam = &game->cam;
    M765PLAYER *player;
    s32 i;
    s32 j;
    Vec shadowOfs;
    Vec scenePos;

    stage->unk4 = 0;
    stage->frame = 0;
    scenePos = (Vec){ 140.0f, 355.0f, -12600.0f };
    Hu3DModelPosSetV(scene->mdl44, &scenePos);
    Hu3DModelRotSet(scene->mdl44, 0.0f, 0.0f, 0.0f);
    Hu3DMotionSet(scene->mdl44, scene->mot[0]);
    Hu3DModelAttrReset(scene->mdl44, 1);
    for (i = 0; i < 3; i++) {
        Hu3DModelAttrSet(stage->obj90[i].mdl28, 1);
        Hu3DModelAttrSet(stage->obj90[i].mdl2A, 1);
        Hu3DModelAttrSet(stage->obj90[i].mdl2C, 1);
        Hu3DModelAttrSet(stage->obj90[i].mdl64, 1);
    }
    if (lbl_1_bss_1A0 != 0) {
        Vec shadowPos;
        Vec shadowTarget;
        Vec shadowUp;

        for (i = 0, j = 0; i < 4; i++) {
            player = &game->player[i];
            if (player->goal != 0) {
                Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                Hu3DModelAttrReset(player->mdl, 1);
                player->state = 40;
                player->motNoNext = 0;
                player->unk48 = 1;
                Hu3DMotionSpeedSet(player->mdl, 1.0f);
                Hu3DModelShadowSet(player->mdl);
                player->pos->z = -11560.0f;
                player->pos->y = 0.0f;
                player->rot->y = player->yaw = *player->actorRot = 0.0f;
                switch (lbl_1_bss_1A0) {
                case 1:
                    player->pos->x = 140.0f;
                    break;
                case 2:
                    player->pos->x = 240.0f - 200.0f * j;
                    break;
                case 3:
                    player->pos->x = 340.0f - 200.0f * j;
                    break;
                case 4:
                    player->pos->x = 440.0f - 200.0f * j;
                    break;
                }
                j++;
            } else {
                Hu3DModelAttrSet(player->mdl, 1);
            }
        }
        Hu3DModelShadowReset(scene->mdl44);
        shadowPos = (Vec){ 0.0f, 3000.0f, 100.0f };
        shadowTarget = (Vec){ 0.0f, 0.0f, 0.0f };
        shadowUp = (Vec){ 0.0f, 1.0f, 0.0f };
        shadowOfs = (Vec){ 0.0f, 0.0f, -11060.0f };
        PSVECAdd(&shadowPos, &shadowOfs, &shadowPos);
        PSVECAdd(&shadowTarget, &shadowOfs, &shadowTarget);
        Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
        Hu3DShadowTPLvlSet(0.5f);
    } else {
        Vec shadowPos;
        Vec shadowTarget;
        Vec shadowUp;

        for (i = 0; i < 4; i++) {
            player = &game->player[i];
            Hu3DModelAttrSet(player->mdl, 1);
        }
        Hu3DModelShadowSet(scene->mdl44);
        shadowPos = (Vec){ 0.0f, 3000.0f, -100.0f };
        shadowTarget = (Vec){ 0.0f, 0.0f, 0.0f };
        shadowUp = (Vec){ 0.0f, 1.0f, 0.0f };
        PSVECAdd(&shadowPos, &scenePos, &shadowPos);
        PSVECAdd(&shadowTarget, &scenePos, &shadowTarget);
        Hu3DShadowPosSet(&shadowPos, &shadowUp, &shadowTarget);
        Hu3DShadowTPLvlSet(0.5f);
    }
    if (lbl_1_bss_1A0 != 0) {
        cam->pos = cam->posBase = cam->posSm = (Vec){ 140.0f, 385.0f, -10280.0f };
        cam->target = cam->targetBase = cam->targetSm = (Vec){ 140.0f, 85.0f, -13280.0f };
    } else {
        cam->pos = cam->posBase = cam->posSm = (Vec){ 140.0f, 545.0f, -11690.0f };
        cam->target = cam->targetBase = cam->targetSm = (Vec){ 140.0f, 355.0f, -13380.0f };
    }
    cam->shakeTarget = cam->shakePos = (Vec){ 0.0f, 0.0f, 0.0f };
    Hu3DCameraPerspectiveSet(cam->cameraBit, 30.0f, 20.0f, 50000.0f, 1.2f);
    cam->unk8 = 1;
    cam->follow = 30.0f;
    cam->shakeTime = 0;
    for (i = 0; i < 4; i++) {
        player = &game->player[i];
        if (player->goal != 0) {
            s32 no = player->no;

            if (_CheckFlag(0x10010) == 0) {
                GwPlayer[no].mgCoinBonus = 10;
            }
        } else {
            s32 no = player->no;

            if (_CheckFlag(0x10010) == 0) {
                GwPlayer[no].mgCoinBonus = 0;
            }
        }
    }
}

/* Quaternion rotating unit vector a onto unit vector b. */
void fn_1_10A8(Quaternion *out, Vec *a, Vec *b)
{
    Quaternion q;
    Vec cross;
    f32 dot;
    f32 s;

    PSVECCrossProduct(a, b, &cross);
    dot = PSVECDotProduct(a, b);
    if ((dot >= 0.0f ? dot : -dot) < 0.9999999f) {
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

/* Debug stage editor, not called: X/Y add or remove a floor tile at player 0. */
void fn_1_4A34(M765STAGE *stage)
{
    M765GAME *game = stage->game;
    M765PLAYER *player = &game->player[0];
    M765TILE *tileA = stage->tileA;
    M765TILE *tileB = stage->tileB;
    Vec diff;
    s32 idx;
    s32 kind;
    f32 dist;
    f32 best;
    s32 i;

    if ((HuPadBtnDown[0] & 0x400) || (HuPadBtnDown[0] & 0x800)) {
        kind = idx = -1;
        best = 9999.99f;
        for (i = 0; i < 50; i++) {
            if (tileA[i].active != 0) {
                PSVECSubtract(&tileA[i].pos, (Vec *)player->actorPos, &diff);
                diff.y = 0.0f;
                dist = PSVECMag(&diff);
                if (dist < best) {
                    kind = 0;
                    idx = i;
                    best = dist;
                }
            }
        }
        for (i = 0; i < 50; i++) {
            if (tileB[i].active != 0) {
                PSVECSubtract(&tileB[i].pos, (Vec *)player->actorPos, &diff);
                diff.y = 0.0f;
                dist = PSVECMag(&diff);
                if (dist < best) {
                    kind = 1;
                    idx = i;
                    best = dist;
                }
            }
        }
        if (best < 200.0f) {
            if (kind == 0) {
                tileA[idx].active = 0;
                Hu3DModelAttrSet(tileA[idx].mdl, 1);
                lbl_1_bss_12--;
            } else {
                tileB[idx].active = 0;
                Hu3DModelAttrSet(tileB[idx].mdl, 1);
                lbl_1_bss_10--;
            }
        } else if (HuPadBtnDown[0] & 0x400) {
            for (i = 0; i < 50; i++) {
                if (tileA[i].active == 0) {
                    tileA[i].pos = *(Vec *)player->actorPos;
                    tileA[i].pos.y = 0.0f;
                    Hu3DModelPosSetV(tileA[i].mdl, &tileA[i].pos);
                    Hu3DModelAttrReset(tileA[i].mdl, 1);
                    tileA[i].active = 1;
                    lbl_1_bss_12++;
                    break;
                }
            }
        } else {
            for (i = 0; i < 50; i++) {
                if (tileB[i].active == 0) {
                    tileB[i].pos = *(Vec *)player->actorPos;
                    tileB[i].pos.y = 0.0f;
                    Hu3DModelPosSetV(tileB[i].mdl, &tileB[i].pos);
                    Hu3DModelAttrReset(tileB[i].mdl, 1);
                    tileB[i].active = 1;
                    lbl_1_bss_10++;
                    break;
                }
            }
        }
    }
    if (player->actorPos[1] < -150.0f) {
        player->actorPos[1] = 800.0f;
        player->mg->actor->velY = 0.0f;
        MgPlayerModeSet(player->mg, 0);
    }
}

void fn_1_9E78(M765OBJ90 *obj, s16 idx, M765STAGE *stage)
{
    M765STAGE *stageP = stage;
    M765GAME *game = stageP->game;
    M765CAM *cam = &game->cam;
    s16 mdl;
    s32 data;

    memset(obj, 0, sizeof(M765OBJ90));
    obj->stage = stage;
    obj->idx = idx;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0011, HU_MEMNUM_OVL, 2));
    obj->mdl28 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0012, HU_MEMNUM_OVL, 2));
    obj->mdl2A = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    obj->id = -1;
    if (idx == 0) {
        data = 0x8F001D;
    } else {
        s32 t;
        if (idx == 1) {
            t = 0x8F001E;
        } else {
            t = 0x8F001F;
        }
        data = t;
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(data, HU_MEMNUM_OVL, 2));
    obj->mdl2C = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelHookSet(obj->mdl2A, lbl_1_data_920, mdl);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F001C, HU_MEMNUM_OVL, 2));
    obj->mdl64 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, -90.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 0.3f, 0.3f, 0.3f);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x400000);
    {
        Vec tmp = { 0.0f, 0.0f, 0.0f };
        Vec *p = &tmp;

        obj->pos68 = *p;
    }
    obj->se = -1;
}

/* Cannonball: grows at the launcher, flies forward, knocks players off. */
void fn_1_5A08(M765OBJ44 *obj)
{
    M765STAGE *stage = obj->stage;
    M765GAME *game = stage->game;
    M765CAM *cam = &game->cam;
    MGACTOR_PARAM param;
    Mtx *launcherMtx;
    Mtx mtx;
    Vec diff;
    Vec axisZ;
    Vec axisY;
    Vec axisX;
    Vec prev;
    Vec cur;
    f32 t;
    f32 dist;
    s32 i;

    if (obj->active == 0 || obj->launcher == 0) {
        Hu3DModelAttrSet(obj->mdl, 1);
        obj->active = 0;
        obj->launcher = 0;
        obj->state = 0;
        obj->timer = 0;
        return;
    }
    switch (obj->state) {
    case 0:
        Hu3DModelScaleSet(obj->mdl, 0.0f, 0.0f, 0.0f);
        Hu3DMotionSpeedSet(obj->mdl, 0.5f);
        if (obj->col == 0) {
            param.height = 80.0f;
            param.radius = 40.0f;
            param.param = 0;
            param.type = 0;
            param.attr = 12;
            param.narrowHook = NULL;
            param.correctHookParam = (int)&obj->idx2;
            param.correctHook = (MGACTOR_CORRECT_HOOK)fn_1_5688;
            obj->col = MgActorCreate(&param, obj->mdl);
            MgActorPosSet(obj->col, &obj->pos);
            MgActorGravitySet(obj->col, 0.0f);
        }
        obj->state++;
        obj->timer = 0;
        /* fall through */
    case 1:
        obj->pos = obj->launcher->pos58;
        t = obj->timer / 15.0f;
        Hu3DModelScaleSet(obj->mdl, 0.7f * t, 0.7f * t, 0.7f * t);
        Hu3DModelAttrReset(obj->mdl, 1);
        launcherMtx = &Hu3DData[obj->launcher->mdl2A].mtx;
        axisZ.x = (*launcherMtx)[0][2];
        axisZ.y = (*launcherMtx)[1][2];
        axisZ.z = (*launcherMtx)[2][2];
        PSVECNormalize(&axisZ, &axisZ);
        axisY.x = (*launcherMtx)[0][1];
        axisY.y = (*launcherMtx)[1][1];
        axisY.z = (*launcherMtx)[2][1];
        PSVECNormalize(&axisY, &axisY);
        axisX.x = (*launcherMtx)[0][0];
        axisX.y = (*launcherMtx)[1][0];
        axisX.z = (*launcherMtx)[2][0];
        PSVECNormalize(&axisX, &axisX);
        mtx[0][0] = axisZ.x;
        mtx[1][0] = axisZ.y;
        mtx[2][0] = axisZ.z;
        mtx[0][1] = axisY.x;
        mtx[1][1] = axisY.y;
        mtx[2][1] = axisY.z;
        mtx[0][2] = axisX.x;
        mtx[1][2] = axisX.y;
        mtx[2][2] = axisX.z;
        PSMTXCopy(mtx, Hu3DData[obj->mdl].mtx);
        if (obj->timer >= 15) {
            Hu3DModelScaleSet(obj->mdl, 0.7f, 0.7f, 0.7f);
            fn_1_D3D8(&obj->launcher->pos58, 0, Hu3DData[obj->launcher->mdl2A].mtx);
            PSVECScale(&axisZ, &obj->vel, 15.0f);
            obj->state++;
            obj->timer = 0;
        }
        break;
    case 2:
        for (i = 0; i < 4; i++) {
            M765PLAYER *player = &game->player[i];

            if (player->fell == 0 && player->goal == 0) {
                PSVECSubtract(&obj->pos, (Vec *)player->actorPos, &diff);
                dist = PSVECMag(&diff);
                if (dist < 40.0f) {
                    player->timer = 0;
                    player->state = 10;
                    player->unkC = 0;
                    player->unk6 = 0;
                }
            }
        }
        prev = obj->pos;
        PSVECAdd(&obj->pos, &obj->vel, &obj->pos);
        cur = obj->pos;
        PSVECNormalize(&obj->vel, &diff);
        PSVECScale(&diff, &diff, 40.0f);
        PSVECAdd(&cur, &diff, &cur);
        PSVECSubtract(&prev, &diff, &prev);
        PSVECScale(&obj->vel, &obj->vel, 1.005f);
        if (obj->timer >= 300) {
            obj->state++;
            obj->timer = 0;
        }
        break;
    case 3:
        if (obj->col != 0) {
            MgPlayerColDisable(obj->col);
            obj->col = 0;
        }
        Hu3DModelAttrSet(obj->mdl, 1);
        obj->state = 0;
        obj->timer = 0;
        obj->active = 0;
        break;
    }
    if (obj->col != 0) {
        MgActorPosSetRaw(obj->col, &obj->pos);
    }
    Hu3DModelRotSetV(obj->mdl, &obj->rot);
    obj->timer++;
}

/* Hit effects: shows the hit marker, knocks nearby players off, drives the spark particles. */
void fn_1_4E3C(M765STAGE *stage)
{
    M765GAME *game = stage->game;
    M765CAM *cam = &game->cam;
    HU3D_PARTICLE *particleP;
    HU3D_PARTICLE_DATA *data;
    Vec pos;
    Vec diff;
    f32 t;
    f32 t2;
    f32 t3;
    f32 dist;
    s32 i;
    s32 j;
    s32 group;
    s16 model;

    stage->sparkCount = 0;
    stage->sparkCenter = (Vec){ 0.0f, 0.0f, 0.0f };
    for (i = 0; i < 4; i++) {
        if (stage->hitUsed[i] == 0) {
            continue;
        }
        if (stage->hitUsed[i] == 1) {
            pos = stage->hitPos[i];
            Hu3DModelPosSetV(stage->mdl1398[i], &pos);
            Hu3DMotionTimeSet(stage->mdl1398[i], 0.0f);
            Hu3DModelAttrReset(stage->mdl1398[i], 1);
            fn_1_79A0(cam, 10, 10.0f, 0.95f, 90.0f);
        }
        if (stage->hitUsed[i] < 20) {
            for (j = 0; j < 20; j++) {
                if (stage->sparkT[i * 20 + j] == 0) {
                    stage->sparkT[i * 20 + j] = 1;
                    break;
                }
            }
            for (j = 0; j < 4; j++) {
                M765PLAYER *player = &game->player[j];

                if (player->fell == 0 && player->goal == 0) {
                    PSVECSubtract(&stage->hitPos[i], (Vec *)player->actorPos, &diff);
                    dist = PSVECMag(&diff);
                    if (dist < 80.0f) {
                        player->timer = 0;
                        player->state = 10;
                        player->unkC = 0;
                        player->unk6 = 0;
                    }
                }
            }
        }
        if (stage->hitUsed[i]++ > 30) {
            Hu3DModelAttrSet(stage->mdl1398[i], 1);
            stage->hitUsed[i] = 0;
        }
    }
    model = stage->mdlSpark;
    particleP = Hu3DData[model].hookData;
    data = particleP->data;
    for (i = 0; i < particleP->maxCnt; data++, i++) {
        if (stage->sparkT[i] != 0) {
            group = i / 20;
            t = stage->sparkT[i] / 10.0f;
            t2 = stage->hitUsed[group] / 30.0f;
            if (stage->hitUsed[group] == 0) {
                t2 = 1.0f;
            }
            pos.x = stage->hitPos[group].x + 10.0f * ((frand() % 0xFFFF) / 65535.0f) - 5.0f;
            pos.y = 200.0f * t2 + (stage->hitPos[group].y + 250.0f * t);
            pos.z = stage->hitPos[group].z + 10.0f * ((frand() % 0xFFFF) / 65535.0f) - 5.0f;
            data->pos.x = pos.x;
            data->pos.y = pos.y;
            data->pos.z = pos.z;
            data->cameraBit = (s16)cam->cameraBit;
            data->scale = 100.0f + 250.0f * (1.0f - t * t) + 5.0f * ((frand() % 0xFFFF) / 65535.0f);
            data->scale = data->scale * (0.3f + 0.7f * sin(M_PI * (180.0f * (t2 * t2)) / 180.0));
            data->color.r = 127.0f + 128.0f * (1.0f - t);
            data->color.g = 8.0f + 16.0f * (1.0f - t);
            data->color.b = 8.0f + 16.0f * (1.0f - t);
            if (t < 0.5f) {
                t3 = 1.0f;
            } else {
                t3 = 1.0f - (t - 0.5f) / 0.5f;
            }
            data->color.a = 255.0f * ((1.0f - t2) * t3);
            if (stage->sparkT[i]++ > 10) {
                stage->sparkT[i] = 0;
                data->scale = 0.0f;
            }
            stage->sparkCount++;
            PSVECAdd(&stage->sparkCenter, &data->pos, &stage->sparkCenter);
        } else {
            data->scale = 0.0f;
        }
    }
    if (stage->sparkCount != 0) {
        PSVECScale(&stage->sparkCenter, &stage->sparkCenter, 1.0f / stage->sparkCount);
    }
}

/* Scene build: creates every static model (sky, track, trains, hooks, spectators) and the player
 * motion set on mdl44. Model ids are stored in scene as they are made. */
void fn_1_5FA0(M765SCENE *scene, M765GAME *game)
{
    s32 i;
    s16 mdl;
    s16 ta, tb, tc, td, te, tf;
    M765GAME *g = game;

    memset(scene, 0, sizeof(M765SCENE));
    scene->game = game;

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0006, HU_MEMNUM_OVL, 2));
    scene->mdl04 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.2f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0007, HU_MEMNUM_OVL, 2));
    scene->mdl06 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 1);

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0008, HU_MEMNUM_OVL, 2));
    scene->mdl08 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 1);

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0017, HU_MEMNUM_OVL, 2));
    scene->mdl0A = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelShadowMapSet(mdl);

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0018, HU_MEMNUM_OVL, 2));
    scene->mdl0C = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0020, HU_MEMNUM_OVL, 2));
    scene->mdl44 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, -11060.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
    Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 2);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrReset(mdl, 1);
    for (i = 0; i < 7; i++) {
        scene->mot[i] = Hu3DJointMotion(mdl, HuDataSelHeapReadNum(lbl_1_data_728[i], HU_MEMNUM_OVL, 2));
    }
    Hu3DMotionSet(mdl, scene->mot[0]);
    Hu3DModelAttrSet(mdl, 0x40000001);

    for (i = 0; i < 2; i++) {
        if (i == 0) {
            ta = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0014, HU_MEMNUM_OVL, 2));
        } else {
            ta = Hu3DModelLink(scene->mdlA[0]);
        }
        mdl = ta;
        scene->mdlA[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelShadowMapSet(mdl);
        if (i == 0) {
            tb = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0015, HU_MEMNUM_OVL, 2));
        } else {
            tb = Hu3DModelLink(scene->mdlB[0]);
        }
        mdl = tb;
        scene->mdlB[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DModelAttrSet(mdl, 1);
    }
    Hu3DModelPosSet(scene->mdlA[0], 0.0f, 0.0f, 3968.809f);
    Hu3DModelRotSet(scene->mdlA[0], 0.0f, 180.0f, 0.0f);
    Hu3DModelPosSet(scene->mdlA[1], 140.0f, 0.0f, -11196.7f);
    Hu3DModelRotSet(scene->mdlA[1], 0.0f, 0.0f, 0.0f);
    Hu3DModelPosSet(scene->mdlB[0], 0.0f, 0.0f, 3968.809f);
    Hu3DModelRotSet(scene->mdlB[0], 0.0f, 180.0f, 0.0f);
    Hu3DModelPosSet(scene->mdlB[1], 140.0f, 0.0f, -11196.7f);
    Hu3DModelRotSet(scene->mdlB[1], 0.0f, 0.0f, 0.0f);

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F000A, HU_MEMNUM_OVL, 2));
    scene->mdl1A = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    for (i = 0; i < 10; i++) {
        if (i == 0) {
            tc = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0009, HU_MEMNUM_OVL, 2));
        } else {
            tc = Hu3DModelLink(scene->mdl1C[0]);
        }
        mdl = tc;
        scene->mdl1C[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelHookSet(scene->mdl1A, lbl_1_data_744[i], mdl);
    }

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F000C, HU_MEMNUM_OVL, 2));
    scene->mdl30 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    for (i = 0; i < 3; i++) {
        if (i == 0) {
            td = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F000B, HU_MEMNUM_OVL, 2));
        } else {
            td = Hu3DModelLink(scene->mdl32[0]);
        }
        mdl = td;
        scene->mdl32[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 0.5f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
    }
    Hu3DModelHookSet(scene->mdl30, lbl_1_data_7E4, scene->mdl32[0]);
    Hu3DModelHookSet(scene->mdl30, lbl_1_data_7EC, scene->mdl32[1]);
    Hu3DModelHookSet(scene->mdl30, lbl_1_data_7F4, scene->mdl32[2]);

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F000D, HU_MEMNUM_OVL, 2));
    scene->mdl38 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);

    for (i = 0; i < 2; i++) {
        if (i == 0) {
            te = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F000E, HU_MEMNUM_OVL, 2));
        } else {
            te = Hu3DModelLink(scene->mdl3A[0]);
        }
        mdl = te;
        scene->mdl3A[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
    }
    for (i = 0; i < 2; i++) {
        if (i == 0) {
            tf = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F000F, HU_MEMNUM_OVL, 2));
        } else {
            tf = Hu3DModelLink(scene->mdl3E[0]);
        }
        mdl = tf;
        scene->mdl3E[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
    }
    Hu3DModelPosSet(scene->mdl3A[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(scene->mdl3A[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelPosSet(scene->mdl3A[1], 264.4012f, 0.0f, -7376.72f);
    Hu3DModelRotSet(scene->mdl3A[1], 0.0f, -170.97f, 0.0f);
    Hu3DModelPosSet(scene->mdl3E[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(scene->mdl3E[0], 0.0f, 0.0f, 0.0f);
    Hu3DModelPosSet(scene->mdl3E[1], 516.4699f, 0.0f, -7267.43f);
    Hu3DModelRotSet(scene->mdl3E[1], 0.0f, -169.824f, 0.0f);

    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0013, HU_MEMNUM_OVL, 2));
    scene->mdl42 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 2);
    Hu3DModelAttrSet(mdl, 1);
}

#define M765DBG_PRINT_BLOCK(px, py)                               \
    print8((px), (py), 1.5f, lbl_1_data_81C, p0.x);               \
    print8((px), (py) + 12, 1.5f, lbl_1_data_822, p0.y);          \
    print8((px), (py) + 24, 1.5f, lbl_1_data_828, p0.z);          \
    print8((px), (py) + 36, 1.5f, lbl_1_data_82E, t0.x);          \
    print8((px), (py) + 48, 1.5f, lbl_1_data_834, t0.y);          \
    print8((px), (py) + 60, 1.5f, lbl_1_data_83A, t0.z);          \
    print8((px), (py) + 72, 1.5f, lbl_1_data_840, lbl_1_data_818)

/* Debug free camera (dead code, no callers): pad drives the camera pos/target and FOV, then prints the values. */
void fn_1_79CC(M765CAM *cam)
{
    M765GAME *game = cam->game;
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
        dx = (M765_ABS(dx) < 0.1f) ? 0.0f : dx;
        dy = (M765_ABS(dy) < 0.1f) ? 0.0f : dy;
        PSMTXRotRad(rotY, 'Y', 0.05f * dx);
        PSMTXRotRad(rotX, 'X', 0.05f * dy);
        PSMTXMultVec(rotY, &diff, &diff);
        PSMTXMultVec(rotX, &diff, &diff);
        PSVECAdd(&diff, &base, &base);
        cam->pos = base;
        cam->posBase = cam->pos;
        cam->targetBase = cam->target;
        if (HuPadBtn[0] & 0x800) {
            lbl_1_data_818 = (0.2f + lbl_1_data_818 > 90.0f) ? 90.0f
                : ((0.2f + lbl_1_data_818 < 0.0f) ? 0.0f : 0.2f + lbl_1_data_818);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_818, 20.0f, 50000.0f, 1.2f);
        } else if (HuPadBtn[0] & 0x400) {
            lbl_1_data_818 = (lbl_1_data_818 - 0.2f > 90.0f) ? 90.0f
                : ((lbl_1_data_818 - 0.2f < 0.0f) ? 0.0f : lbl_1_data_818 - 0.2f);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_818, 20.0f, 50000.0f, 1.2f);
        }
    }
    p0 = cam->posBase;
    t0 = cam->targetBase;
    base = *game->player[0].pos;
    PSVECAdd(&p0, &base, &p0);
    PSVECAdd(&t0, &base, &t0);
    fontcolor = 0;
    M765DBG_PRINT_BLOCK(0x1BB, 0x150);
    fontcolor = 0;
    M765DBG_PRINT_BLOCK(0x1B5, 0x150);
    fontcolor = 0;
    M765DBG_PRINT_BLOCK(0x1B8, 0x152);
    fontcolor = 0;
    M765DBG_PRINT_BLOCK(0x1B8, 0x14E);
    fontcolor = 7;
    M765DBG_PRINT_BLOCK(0x1B8, 0x150);
}

/* Stage build: tile pools (tileA/tileB from the init tables, linked models), floor model pools, goal
 * and rail models, launchers (obj90), cannonballs (obj44), spark particles and the spot light. */
void fn_1_1978(M765STAGE *stage, M765GAME *game)
{
    s32 i;
    s32 j;
    s32 okA;
    s32 okB;
    s16 mdl;
    M765GAME *g = game;
    M765SCENE *scene = &g->scene;
    M765CAM *cam = &g->cam;
    M765TILE *tileA = stage->tileA;
    M765TILE *tileB = stage->tileB;
    f32 v;
    f32 sign;
    f32 rotY;
    HSF_MATERIAL *mat;
    s32 matNum;
    HU3D_PARTICLE *particleP;
    s16 spark;
    HU3D_PARTICLE_DATA *pd;

    memset(stage, 0, sizeof(M765STAGE));
    stage->game = game;
    stage->unk13A0 = 0.0f;
    for (i = 0; i < 50; i++) {
        tileA[i].active = 0;
        tileA[i].mdl = -1;
        tileA[i].slot = -1;
    }
    for (i = 0; i < 50; i++) {
        tileB[i].active = 0;
        tileB[i].mdl = -1;
        tileB[i].slot = -1;
    }
    lbl_1_bss_12 = lbl_1_bss_10 = 0;
    okA = okB = 1;
    for (i = 0; i < 50; i++) {
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0000, HU_MEMNUM_OVL, 2)) : Hu3DModelLink(tileA[0].mdl);
        tileA[i].mdl = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelScaleSet(mdl, 1.2f, 1.0f, 1.2f);
        Hu3DModelShadowMapSet(mdl);
        if (okA != 0 && lbl_1_data_70[i].mdl >= 0) {
            tileA[i].pos = lbl_1_data_70[i].pos;
            tileA[i].rot = lbl_1_data_70[i].rot;
            if (((i / 2) & 1) != 0) {
                sign = -1.0f;
            } else {
                sign = 1.0f;
            }
            v = 10.0f * (i % 3) * sign;
            if ((i & 1) != 0) {
                rotY = v;
            } else {
                rotY = 180.0f + v;
            }
            tileA[i].rot.y = rotY;
            Hu3DModelPosSetV(tileA[i].mdl, &tileA[i].pos);
            Hu3DModelAttrSet(tileA[i].mdl, 1);
            tileA[i].active = 1;
            tileA[i].slot = -1;
            tileA[i].link[0] = lbl_1_data_70[i].link[0];
            tileA[i].link[1] = lbl_1_data_70[i].link[1];
        } else {
            okA = 0;
        }
    }
    for (i = 0; i < 50; i++) {
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0002, HU_MEMNUM_OVL, 2)) : Hu3DModelLink(tileB[0].mdl);
        tileB[i].mdl = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelScaleSet(mdl, 1.2f, 1.0f, 1.2f);
        Hu3DModelShadowMapSet(mdl);
        if (okB != 0 && lbl_1_data_460[i].mdl >= 0) {
            tileB[i].pos = lbl_1_data_460[i].pos;
            tileB[i].rot = lbl_1_data_460[i].rot;
            Hu3DModelPosSetV(tileB[i].mdl, &tileB[i].pos);
            Hu3DModelAttrSet(tileB[i].mdl, 1);
            tileB[i].active = 1;
            tileB[i].slot = -1;
            tileB[i].link[0] = lbl_1_data_460[i].link[0];
            tileB[i].link[1] = lbl_1_data_460[i].link[1];
        } else {
            okB = 0;
        }
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0004, HU_MEMNUM_OVL, 2));
    stage->mdl12A4 = mdl;
    Hu3DModelPosSet(mdl, 50.0f, 0.0f, -3750.0f);
    Hu3DModelRotSet(mdl, 0.0f, 40.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelShadowMapSet(mdl);
    for (i = 0; i < 12; i++) {
        stage->idA[i] = -1;
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0001, HU_MEMNUM_OVL, 2)) : Hu3DModelLink(stage->mdlA[0]);
        stage->mdlA[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, -1000.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelScaleSet(mdl, 1.275f, 1.0f, 1.275f);
        Hu3DModelAttrSet(mdl, 1);
    }
    for (i = 0; i < 12; i++) {
        stage->idB[i] = -1;
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0003, HU_MEMNUM_OVL, 2)) : Hu3DModelLink(stage->mdlB[0]);
        stage->mdlB[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, -1000.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrSet(mdl, 0x40000001);
        Hu3DModelScaleSet(mdl, 1.275f, 1.0f, 1.275f);
        Hu3DModelAttrSet(mdl, 1);
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0005, HU_MEMNUM_OVL, 2));
    stage->mdlGround = mdl;
    Hu3DModelPosSet(mdl, 50.0f, 0.0f, -3750.0f);
    Hu3DModelRotSet(mdl, 0.0f, 40.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrSet(mdl, 1);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x8F0019, HU_MEMNUM_OVL, 2));
    stage->mdl10 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 1);
    mat = Hu3DData[mdl].hsf->material;
    matNum = Hu3DData[mdl].hsf->materialNum;
    for (j = 0; j < matNum; mat++, j++) {
        mat->color[0] = mat->color[1] = mat->color[2] = 0;
        mat->invAlpha = 1.0f;
    }
    {
        Vec o = { 50.0f, 0.0f, 4000.0f };
        Vec *p = &o;

        stage->objPos = *p;
    }
    for (i = 0; i < 3; i++) {
        fn_1_9E78(&stage->obj90[i], i, stage);
    }
    fn_1_B8B4(&stage->obj90[0], scene->mdl3A[0], lbl_1_data_704);
    fn_1_B8B4(&stage->obj90[1], scene->mdl3A[1], lbl_1_data_704);
    fn_1_B8B4(&stage->obj90[2], scene->mdl3E[1], lbl_1_data_70C);
    stage->obj90[0].target = &g->player[0];
    stage->obj90[1].target = &g->player[0];
    stage->obj90[2].target = &g->player[0];
    for (i = 0; i < 9; i++) {
        fn_1_581C(&stage->obj44[i], i, stage);
    }
    stage->sparkAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x8F0028, HU_MEMNUM_OVL, 2));
    stage->mdlSpark = spark = Hu3DParticleCreate(stage->sparkAnim, 80);
    Hu3DModelLayerSet(spark, 2);
    Hu3DModelCameraSet(spark, (u16)cam->cameraBit);
    Hu3DParticleHookSet(spark, fn_1_1938);
    Hu3DParticleBlendModeSet(spark, 1);
    Hu3DParticleAnimModeSet(spark, 0);
    particleP = Hu3DData[spark].hookData;
    particleP->emitCnt = 0;
    particleP->work = NULL;
    particleP->count = 1;
    pd = particleP->data;
    for (i = 0; i < particleP->maxCnt; i++) {
        stage->sparkT[i] = 0;
        pd->cameraBit = cam->cameraBit;
        pd->scale = 0.0f;
        pd++;
    }
    for (i = 0; i < 4; i++) {
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x8F001B, HU_MEMNUM_OVL, 2)) : Hu3DModelLink(stage->mdl1398[0]);
        stage->mdl1398[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, (u16)cam->cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 4.0f);
        Hu3DModelAttrReset(mdl, 0x40000001);
        Hu3DModelScaleSet(mdl, 1.0f, 1.0f, 1.0f);
        Hu3DModelAttrSet(mdl, 1);
    }
    stage->light = Hu3DGLightCreateV(&lbl_1_data_6E8, &lbl_1_data_6F4, &lbl_1_data_700);
    Hu3DGLightStaticSet(stage->light, 1);
    Hu3DGLightSpotSet(stage->light, 45.0f, 2);
    Hu3DGLightColorSet(stage->light, 0, 0, 0, 0);
}
