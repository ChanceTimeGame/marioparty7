#define HU3D_3DTO2D_UNDECLARED /* sibling modules (m767, m768) call Hu3D3Dto2D with no prototype; check fn_1_7A2C */
/* MATCH HACK */
#define CharFXPlay CharFXPlay_s16Args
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
#include "game/mg/colman.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/pad.h"
#include "game/printfunc.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"
#undef CharFXPlay
s32 CharFXPlay(s32 charNo, s32 seId);

/* m766: solo minigame (one player work, MgPlayer actor), 30 second timer. Same engine glue as
 * m767/m768 (camera, stage, audio wrappers, winner cutscenes) plus a spinning arena with 16
 * items, a sweep-and-prune collision list, 16 spotlight lamps and a staffdll-style particle
 * system. Work structs are guesses from field use. The game work lives in lbl_1_bss_0 (0xF6C
 * bytes). */

extern void *memset(void *dst, int val, u32 n);

struct M766Game_s;
struct M766Scene_s;
struct M766Player_s;

/* Particle parameters, 0x38 bytes (same layout as the charman/staffdll effect parameters). */
typedef struct M766EffParam_s {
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
} M766EFFPARAM; /* size 0x38 */

/* One body in the collision list (scene->col), 0x1C bytes. */
typedef struct M766ColEntry_s {
    /* 0x00 */ u16 type; /* 0 player, 1 item, 2 coin (scene->sub) */
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ s32 flags;
    /* 0x08 */ void *owner; /* M766PLAYER, M766ITEM or M766SCENESUB by type */
    /* 0x0C */ Vec pos;
    /* 0x18 */ f32 radius;
} M766COLENTRY; /* size 0x1C */

typedef void (*M766COLHOOK)(M766COLENTRY *a, M766COLENTRY *b);

/* A set of bodies, 8 bytes. The head of M766COLLIST; fn_1_EEDC also builds temporary sets on its stack. */
typedef struct M766ColSet_s {
    /* 0x00 */ u16 num;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ M766COLENTRY *entry;
} M766COLSET; /* size 0x8 */

/* Sweep endpoint, 0xC bytes: one begin and one end per body along the split axis (fn_1_F21C), sorted by val. */
typedef struct M766SweepEntry_s {
    /* 0x00 */ u16 end; /* 0 begin (pos - radius), 1 end (pos + radius) */
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ f32 val;
    /* 0x08 */ M766COLENTRY *body;
} M766SWEEPENTRY; /* size 0xC */

typedef struct M766SweepList_s {
    /* 0x00 */ u16 num;
    /* 0x02 */ u8 unk2[2];
    /* 0x04 */ M766SWEEPENTRY *entry;
} M766SWEEPLIST; /* size 0x8 */

/* Collision list header (scene->col), 0x10 bytes. Refilled every frame by fn_1_213C, resolved by fn_1_EE2C. */
typedef struct M766ColList_s {
    /* 0x00 */ M766COLSET set; /* entry: HuMemDirectMallocNum(max * sizeof(M766COLENTRY)) */
    /* 0x08 */ M766COLHOOK hook; /* called per overlapping pair (fn_1_38B8) */
    /* 0x0C */ s16 max;
    /* 0x0E */ u8 unkE[2];
} M766COLLIST; /* size 0x10 */

/* Camera work (game->cam), 0xA4 bytes. Same layout as M768CAM. */
typedef struct M766Cam_s {
    /* 0x00 */ struct M766Game_s *game;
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
    /* 0x8C */ u16 shakeType; /* 0 x, 1 y, 2 z, 3 all */
    /* 0x8E */ u8 unk8E[2];
    /* 0x90 */ s32 shakeTime;
    /* 0x94 */ Vec shakeAmp; /* x amplitude, y decay, z phase step */
    /* 0xA0 */ f32 shakePhase;
} M766CAM; /* size 0xA4 */

/* Input work (player->input), 0x48 bytes. Human pad or COM brain (fn_1_D2CC). */
typedef struct M766Input_s {
    /* 0x00 */ struct M766Player_s *player;
    /* 0x04 */ s32 iscom; /* cleared by the finish handler fn_1_3C8 */
    /* 0x08 */ s16 level; /* COM level: 0 = hardest .. 3 = easiest */
    /* 0x0A */ s16 state; /* COM state (jumptable_1_data_430) */
    /* 0x0C */ s16 unkC;
    /* 0x0E */ u8 unkE[2];
    /* 0x10 */ s32 counter;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ Vec goal; /* COM walk target */
    /* 0x28 */ s32 flee; /* COM: running away from a close item */
    /* 0x2C */ s32 wander; /* COM: a wander goal is set */
    /* 0x30 */ f32 stickFX; /* smoothed stick */
    /* 0x34 */ f32 stickFY;
    /* 0x38 */ s32 stickX;
    /* 0x3C */ s32 stickY;
    /* 0x40 */ s32 btn;
    /* 0x44 */ s32 btnDown;
} M766INPUT; /* size 0x48 */

/* Player work (game->player[0]), 0xE0 bytes. Wraps an MgPlayer actor (like M765PLAYER). */
typedef struct M766Player_s {
    /* 0x00 */ struct M766Game_s *game;
    /* 0x04 */ s16 state; /* fn_1_7A2C state (jumptable_1_data_1FC): 0, 10, 20, 30, 40..54 */
    /* 0x06 */ s16 cnt;
    /* 0x08 */ s32 timer;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ MGPLAYER *mg;
    /* 0x14 */ s16 no;
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ s32 charNo;
    /* 0x1C */ s16 mdl; /* mg->actor->mdlId */
    /* 0x1E */ s16 mot[15]; /* CharMotionCreate(charNo, lbl_1_data_180[i]) */
    /* 0x3C */ Vec *pos; /* &Hu3DData[mdl].pos */
    /* 0x40 */ Vec *rot; /* &Hu3DData[mdl].rot */
    /* 0x44 */ s16 motNo;
    /* 0x46 */ s16 motNoNext;
    /* 0x48 */ s32 motLoop;
    /* 0x4C */ f32 velY; /* hop velocity (fn_1_8FE4) */
    /* 0x50 */ u8 unk50[0xC];
    /* 0x5C */ s32 spawned; /* MgPlayer spawned (actor drives the model) */
    /* 0x60 */ Vec *actorPos; /* &mg->actor->pos */
    /* 0x64 */ f32 *actorRot; /* &mg->actor->rotY */
    /* 0x68 */ s16 hit; /* nonzero while a hit reaction runs */
    /* 0x6A */ u8 unk6A[2];
    /* 0x6C */ s32 failed; /* hit: ends MAIN, winner runs the failure cutscene */
    /* 0x70 */ s32 cleared; /* coin found: ends MAIN, winner runs the success cutscene */
    /* 0x74 */ s32 active; /* set by the START_END hook, cleared by finish */
    /* 0x78 */ u8 unk78[8];
    /* 0x80 */ s32 carry; /* coin follows the hand hook (fn_1_7A2C states 42..48) */
    /* 0x84 */ s32 carryHeld; /* coin reached the hand: snap instead of easing */
    /* 0x88 */ M766INPUT input;
    /* 0xD0 */ u8 unkD0[0xC];
    /* 0xDC */ s16 mdlDC; /* per-character extra model (lbl_1_data_1BC) */
    /* 0xDE */ u8 unkDE[2];
} M766PLAYER; /* size 0xE0 */

/* Arena item (scene->item[i]), 0x78 bytes. Item 0 loads the models, the others link to them. */
typedef struct M766Item_s {
    /* 0x00 */ struct M766Scene_s *scene;
    /* 0x04 */ s16 state; /* fn_1_A584 state (jumptable_1_data_314): 0, 10 .. 70; 70 = parked */
    /* 0x06 */ s16 cnt;
    /* 0x08 */ s32 timer;
    /* 0x0C */ s32 wait; /* states 61/66: frames to wait (66: frand() % 5 + 5) */
    /* 0x10 */ u16 prevState; /* state of the previous frame; 0 -> nonzero snaps pos and rot.y */
    /* 0x12 */ s16 idx; /* 0..15; idx == scene->prize hides the coin */
    /* 0x14 */ s32 active; /* in the collision list when set */
    /* 0x18 */ s16 mdl;
    /* 0x1A */ s16 mot[9]; /* Hu3DJointMotion(lbl_1_data_2F0[i]) */
    /* 0x2C */ s16 mdl2C; /* shadow/marker model, material alpha faded */
    /* 0x2E */ u8 unk2E[2];
    /* 0x30 */ s32 hidden; /* set by the scene patterns and by finish */
    /* 0x34 */ Vec pos;
    /* 0x40 */ Vec unk40;
    /* 0x4C */ Vec rot; /* model rotation; rot.y eases toward the state's heading */
    /* 0x58 */ f32 unk58;
    /* 0x5C */ f32 angle; /* heading in degrees; copied into the lamp by fn_1_3130 */
    /* 0x60 */ s16 motNo;
    /* 0x62 */ s16 motNoNext;
    /* 0x64 */ s32 motLoop;
    /* 0x68 */ s32 go; /* set by the scene pattern for every active item */
    /* 0x6C */ struct M766Lamp_s *lamp; /* claimed by fn_1_C644 while the item roams */
    /* 0x70 */ s16 lampStep; /* fn_1_C644 state 0..3 */
    /* 0x72 */ u8 unk72[2];
    /* 0x74 */ s32 lampCnt;
} M766ITEM; /* size 0x78 */

/* Spotlight lamp (scene->lamp[i]), 0x4C bytes. Each owns a particle model; the sum of lamp->level dims the
 * scene spot light (fn_1_213C). */
typedef struct M766Lamp_s {
    /* 0x00 */ struct M766Scene_s *scene;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 cnt;
    /* 0x08 */ s32 used; /* claimed by fn_1_3130 */
    /* 0x0C */ s32 busy;
    /* 0x10 */ s32 unk10; /* nonzero freezes the lamp (fn_1_CA28 skips it) */
    /* 0x14 */ s32 visible;
    /* 0x18 */ s32 shown; /* follows visible; clearing it zeroes every particle scale */
    /* 0x1C */ s16 mdl; /* particle model (hook fn_1_C86C), 12 particles */
    /* 0x1E */ u8 unk1E[2];
    /* 0x20 */ Vec pos;
    /* 0x2C */ f32 angle; /* beam heading in degrees (the item's angle) */
    /* 0x30 */ s16 partTime[12]; /* per particle age 1..30, 0 = idle */
    /* 0x48 */ s16 level; /* live particles this frame */
    /* 0x4A */ u8 unk4A[2];
} M766LAMP; /* size 0x4C */

/* Coin popup (scene->sub), 0x28 bytes. state 0 = hidden; fn_1_A584 sets 10 when the prize item opens. */
typedef struct M766SceneSub_s {
    /* 0x00 */ struct M766Scene_s *scene;
    /* 0x04 */ u16 state;
    /* 0x06 */ s16 timer;
    /* 0x08 */ s16 mdl;
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec rot;
    /* 0x24 */ f32 velY; /* pop-up velocity (fn_1_32F4) */
} M766SCENESUB; /* size 0x28 */

/* Arena work (game->scene), 0xD08 bytes. */
typedef struct M766Scene_s {
    /* 0x000 */ struct M766Game_s *game;
    /* 0x004 */ s16 state; /* reset by fn_1_11E30 (PREWIN) */
    /* 0x006 */ u8 unk6[2];
    /* 0x008 */ s32 frame;
    /* 0x00C */ s16 pattern; /* 0..9 fn_1_2664, 10..19 fn_1_2978, 20..29 fn_1_2D5C; start 0, 10 or 20 at random */
    /* 0x00E */ u8 unkE[2];
    /* 0x010 */ s32 patCnt;
    /* 0x014 */ s32 spin; /* arena angle, += spinDir per frame */
    /* 0x018 */ s32 patTime;
    /* 0x01C */ s16 spinDir; /* +1 / -1 */
    /* 0x01E */ s16 tiltDir; /* +1 / -1, fn_1_2D5C */
    /* 0x020 */ s32 tilt; /* -30..30, fn_1_2D5C */
    /* 0x024 */ s16 event; /* sub step of the pattern functions */
    /* 0x026 */ u8 unk26[2];
    /* 0x028 */ s32 eventCnt;
    /* 0x02C */ s32 eventArg; /* 2664: event duration; 2978/2D5C: spin burst flag */
    /* 0x030 */ s16 mdl[4]; /* 0x900000..0x900003; mdl[2] is the collision floor */
    /* 0x038 */ u8 unk38[4];
    /* 0x03C */ M766COLLIST col;
    /* 0x04C */ s16 mdl4C[2]; /* 0x900004 and a link */
    /* 0x050 */ s32 cnt;
    /* 0x054 */ M766ITEM item[16];
    /* 0x7D4 */ s16 fxMdl[15];
    /* 0x7F2 */ s16 fxTimer[15]; /* model hidden after 35 frames */
    /* 0x810 */ M766LAMP lamp[16];
    /* 0xCD0 */ ANIMDATA *anim; /* 0x90002F, used by the lamp particles */
    /* 0xCD4 */ s16 light; /* spot light, colour scaled by the lamp levels */
    /* 0xCD6 */ u8 unkCD6[2];
    /* 0xCD8 */ M766SCENESUB sub;
    /* 0xD00 */ s16 prize; /* frand() & 15: the item that hides the coin */
    /* 0xD02 */ u8 unkD02[2];
    /* 0xD04 */ s32 seLoop; /* SE 0x6F0 while the pattern spins, -1 when stopped */
} M766SCENE; /* size 0xD08 */

/* Stage work (game->stage), 0x88 bytes. Same layout as M768STAGE (fn_1_5160 is identical to m768 fn_1_25F8). */
typedef struct M766Stage_s {
    /* 0x00 */ struct M766Game_s *game;
    /* 0x04 */ s32 dist;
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
    /* 0x84 */ s32 unk84; /* looping SE 0x6E7 handle, -1 when stopped (fn_1_5A4C) */
} M766STAGE; /* size 0x88 */

/* Game work (lbl_1_bss_0), 0xF6C bytes. */
typedef struct M766Game_s {
    /* 0x000 */ HUPROCESS *objman;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ s16 mode; /* last MgSeq mode handler that ran (0 init .. 8 fadeOut) */
    /* 0x00A */ u8 unkA[2];
    /* 0x00C */ s32 time; /* 1800 */
    /* 0x010 */ s16 step; /* cutscene step (intro, winner) */
    /* 0x012 */ u8 unk12[2];
    /* 0x014 */ s32 cnt; /* cutscene frame counter */
    /* 0x018 */ s32 se[3]; /* [0] GMes id, [1] BGM handle */
    /* 0x024 */ s16 light;
    /* 0x026 */ u8 unk26[2];
    /* 0x028 */ M766PLAYER player[1];
    /* 0x108 */ M766SCENE scene;
    /* 0xE10 */ M766STAGE stage;
    /* 0xE98 */ M766CAM cam;
    /* 0xF3C */ Vec lightDir;
    /* 0xF48 */ s32 hold; /* 1 during MAIN */
    /* 0xF4C */ s32 frame;
    /* 0xF50 */ s32 frameMain; /* counts only in mode 4 */
    /* 0xF54 */ s16 colMdl[8]; /* MgActorColMapInit models */
    /* 0xF64 */ s16 colMdlNum;
    /* 0xF66 */ u8 unkF66[2];
    /* 0xF68 */ s32 unkF68; /* set by the success cutscene; releases player state 46 (walk to the stage) */
} M766GAME; /* size 0xF6C */

/* Prototypes, in address order. */
void ObjectSetup(void);
void fn_1_E8(s16 mode, s16 frame);
void fn_1_180(s16 mode, s16 frame);
void fn_1_1DC(s16 mode, s16 frame);
void fn_1_248(s16 mode, s16 frame);
void fn_1_2CC(s16 mode, s16 frame);
void fn_1_36C(s16 mode, s16 frame);
void fn_1_3C8(s16 mode, s16 frame);
void fn_1_4AC(s16 mode, s16 frame);
void fn_1_500(s16 mode, s16 frame);
void fn_1_5A4(s16 mode, s16 frame);
s32 fn_1_5EC(s32 se);
void fn_1_614(s32 se);
void fn_1_63C(s32 se, s32 speed);
void fn_1_66C(s32 se, s16 pan);
void fn_1_69C(s32 se, s16 vol);
void fn_1_6CC(Vec *pos, Vec *heading, f32 dist, f32 speed, f32 start, f32 front, f32 back);
s32 fn_1_724(s16 stream);
void fn_1_74C(s32 stream, s32 time);
void fn_1_77C(void);
s32 fn_1_79C(s16 bgm);
s32 fn_1_7C4(s16 jingle);
s32 fn_1_7EC(s16 stream, s16 chan);
void fn_1_81C(s32 se, Vec *pos, s32 useVol, s32 usePan);
void fn_1_9C4(M766GAME *game, HUPROCESS *objman);
void fn_1_C80(M766GAME *game);
s32 fn_1_D28(M766GAME *game, s32 arg);
void fn_1_EC0(Quaternion *out, Vec *a, Vec *b);
void fn_1_1230(Vec *out, Vec *v, Vec *dir);
void fn_1_12AC(Vec *pos, Vec *limit);
void fn_1_13A4(Vec *p, Vec *a, Vec *b, Vec *out);
s32 fn_1_158C(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags);
f32 fn_1_1750(f32 a, f32 b, f32 t);
void fn_1_186C(M766SCENE *scene, M766GAME *game);
void fn_1_2034(M766SCENE *scene);
s32 fn_1_213C(M766SCENE *scene);
void fn_1_2664(M766SCENE *scene);
void fn_1_2978(M766SCENE *scene);
void fn_1_2D5C(M766SCENE *scene);
M766LAMP *fn_1_3130(M766SCENE *scene, M766ITEM *item);
void fn_1_31B8(M766SCENESUB *sub, M766SCENE *scene);
void fn_1_32B4(M766SCENESUB *sub);
void fn_1_32F4(M766SCENESUB *sub);
void fn_1_38B8(M766COLENTRY *a, M766COLENTRY *b);
void fn_1_3A00(M766ITEM *a, M766ITEM *b);
void fn_1_3F54(M766PLAYER *player, M766ITEM *item);
void fn_1_47B4(M766SCENESUB *sub, M766ITEM *item);
void fn_1_4C50(M766PLAYER *player, M766SCENESUB *sub);
void fn_1_5160(M766STAGE *stage, M766GAME *game);
void fn_1_5940(M766STAGE *stage);
void fn_1_5A4C(M766STAGE *stage);
void fn_1_6078(M766CAM *cam, M766GAME *game);
void fn_1_61CC(M766CAM *cam, s32 bit);
void fn_1_629C(M766CAM *cam);
void fn_1_62CC(M766CAM *cam);
void fn_1_6628(M766CAM *cam);
void fn_1_67D4(M766CAM *cam, s32 time, f32 x, f32 y, f32 z);
void fn_1_6800(M766CAM *cam);
void fn_1_7644(M766PLAYER *player, s32 no, M766GAME *game);
void fn_1_79E4(M766PLAYER *player);
s32 fn_1_7A2C(M766PLAYER *player);
s32 fn_1_8FE4(M766PLAYER *player);
s32 fn_1_9374(M766PLAYER *player);
void fn_1_9AE0(M766PLAYER *player, s32 spawn, s16 mot);
void fn_1_9C1C(Vec *world, s16 cameraMask, Vec *out);
s32 fn_1_9E78(M766PLAYER *player, Vec *dir, f32 t);
void fn_1_A164(s16 model, f32 alpha);
void fn_1_A1F4(M766ITEM *item, s16 idx, M766SCENE *scene);
void fn_1_A504(M766ITEM *item);
void fn_1_A584(M766ITEM *item);
void fn_1_C644(M766ITEM *item);
void fn_1_C86C(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_C8AC(M766LAMP *lamp, M766SCENE *scene);
void fn_1_C9F8(M766LAMP *lamp);
void fn_1_CA28(M766LAMP *lamp);
void fn_1_CFE0(M766LAMP *lamp);
void fn_1_D1A8(M766INPUT *input, M766PLAYER *player);
void fn_1_D29C(M766INPUT *input);
void fn_1_D2CC(M766INPUT *input);
void fn_1_ED54(M766COLLIST *list, s16 max);
void fn_1_EDD0(M766COLLIST *list);
void fn_1_EE24(M766COLLIST *list, M766COLHOOK hook);
void fn_1_EE2C(M766COLLIST *list);
void fn_1_EE74(M766COLLIST *list, u16 type, s32 flags, Vec *pos, f32 radius, void *owner);
void fn_1_EEDC(M766COLLIST *list, M766COLSET *set, u16 axis, u16 axis2, u16 axis3);
void fn_1_F21C(u16 axis, M766SWEEPLIST *out, M766COLSET *set);
void fn_1_F3D8(M766SWEEPLIST *sweep);
void fn_1_F41C(M766SWEEPENTRY *entry, s16 lo, s16 hi);
u16 fn_1_F8E4(M766SWEEPENTRY *entry, s16 lo, s16 hi);
void fn_1_FB0C(M766GAME *game);
s32 fn_1_FDF8(M766GAME *game);
void fn_1_10FF8(M766GAME *game);
s32 fn_1_11050(M766GAME *game);
s32 fn_1_110A4(M766GAME *game);
s32 fn_1_1164C(M766GAME *game);
void fn_1_11E30(M766GAME *game);
void fn_1_11F70(void);
void fn_1_11FC0(void);
void fn_1_12054(s16 cameraBit, Vec *pos);
s16 fn_1_123BC(s16 cameraMask, f32 x, f32 y, f32 z, f32 scale, M766EFFPARAM *tmpl);
void fn_1_12664(void);
void fn_1_128D0(void);
void fn_1_12AF8(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);

/* bss (declared in reverse). */
void *lbl_1_bss_48; /* particle param buffer (fn_1_128D0 / fn_1_12664), freed by fn_1_11FC0 */
s16 lbl_1_bss_28[16]; /* particle model per camera slot, -1 when free */
s32 lbl_1_bss_24; /* intro SE handle (fn_1_FB0C / fn_1_FDF8), -1 when stopped */
s16 lbl_1_bss_20; /* intro (fn_1_FDF8) */
s16 lbl_1_bss_18[4]; /* COM toggle counter (fn_1_D2CC), bit 0 tested */
MGPLAYER *lbl_1_bss_10[2]; /* MgPlayerCreate result per player no */
s16 lbl_1_bss_8[4]; /* [0] counts START frames */
HUPROCESS *lbl_1_bss_4;
M766GAME *lbl_1_bss_0;

/* Data. The jump tables (0x1FC, 0x314, 0x430, 0x4E4, 0x540, 0x564) belong to fn_1_7A2C, fn_1_A584, fn_1_D2CC,
 * fn_1_FDF8, fn_1_110A4 and fn_1_1164C. */
s32 lbl_1_data_0 = 1;
MGSEQPARAM lbl_1_data_4 = { 30, 0, fn_1_E8, fn_1_1DC, fn_1_248, fn_1_36C, fn_1_3C8, fn_1_4AC, fn_1_500, fn_1_5A4, fn_1_180 };
Vec lbl_1_data_30 = { 0.0f, -250.0f, 1000.0f }; /* main light position */
Vec lbl_1_data_3C = { 0.0f, 0.0f, 0.0f }; /* main light direction (normalised in place) */
GXColor lbl_1_data_48[2] = { { 0xE5, 0x7F, 0x7F, 0xFF }, { 0, 0, 0, 0 } }; /* main light colour, [1] unused */
Vec lbl_1_data_50 = { 0.0f, 1000.0f, 1.0f }; /* spot light position */
Vec lbl_1_data_5C = { 0.0f, 0.0f, 0.0f }; /* spot light direction */
GXColor lbl_1_data_68[2] = { { 0xFF, 0x00, 0x00, 0xFF }, { 0, 0, 0, 0 } }; /* spot light colour at full level */
u32 lbl_1_data_70[10] = { 0x900025, 0x900026, 0x900027, 0x900028, 0x900029, 0x90002A, 0x90002B, 0x90002C, 0x90002D, 0x90002E };
/* Unreferenced (part of the lbl_1_data_70 object in symbols.txt). */
char lbl_1_data_98[10][16] = { "hook_a0", "hook_a1", "hook_a2", "hook_a3", "hook_a4", "hook_a5", "hook_a6", "hook_a7", "hook_a8",
    "hook_a9" };
Vec lbl_1_data_138 = { 0.0f, 1120.0f, 1366.0f }; /* camera pos */
Vec lbl_1_data_144 = { 0.0f, 387.0f, 495.0f }; /* camera target */
f32 lbl_1_data_150 = 55.0f; /* debug camera fov (fn_1_6800) */
char lbl_1_data_154[6] = "PX:%f";
char lbl_1_data_15A[6] = "PY:%f";
char lbl_1_data_160[6] = "PZ:%f";
char lbl_1_data_166[6] = "IX:%f";
char lbl_1_data_16C[6] = "IY:%f";
char lbl_1_data_172[6] = "IZ:%f";
char lbl_1_data_178[8] = "FOVY:%f";
u32 lbl_1_data_180[15] = { 0xB00000, 0xB00001, 0xB00002, 0xB00015, 0xB00016, 0xB00018, 0xB0001B, 0xB00006, 0xAA0031, 0xB00013, 0xAA002A,
    0xAA0063, 0xAA0064, 0xAA0065, 0xB00029 }; /* player motions */
u32 lbl_1_data_1BC[16] = { 0x90000C, 0x90000D, 0x90000E, 0x90000F, 0x900010, 0x900011, 0x900012, 0x900013, 0x900014, 0x900015, 0x900016,
    0x900017, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF }; /* per-character extra model (player->mdlDC) */
u32 lbl_1_data_2F0[9] = { 0x900019, 0x90001A, 0x90001B, 0x90001C, 0x90001D, 0x90001E, 0x90001F, 0x900020, 0x900021 }; /* item motions */
Vec lbl_1_data_490 = { 0.0f, 2000.0f, -25987.5f };
Vec lbl_1_data_49C = { 0.0f, 0.0f, -26087.5f };
Vec lbl_1_data_4A8 = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_4B4 = { 0.0f, 2000.0f, 100.0f };
Vec lbl_1_data_4C0 = { 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_4CC = { 0.0f, 1.0f, 0.0f };
Vec lbl_1_data_4D8 = { 0.0f, 0.0f, 0.0f };
/* Particle parameter template for the burst (fn_1_12054). */
M766EFFPARAM lbl_1_data_588 = { 0, { 0xE0, 0xE0, 0xE0, 0x7F }, { 0, 0, 0, 0x7F }, { 0.0f, 2.0f, 1.0f }, { 0.95f, 0.99f, 0.95f }, 0.0f, 0, 1.0f, -4.0f, 0.0f };

void ObjectSetup(void)
{
    lbl_1_bss_4 = MgActorObjectSetup();
    MgSeqCreate(&lbl_1_data_4);
    MgSeqModeHookAdd(MGSEQ_MODE_START_END, fn_1_2CC);
}

/* INIT: allocates and clears the game work, builds everything (fn_1_9C4) and poses the intro (fn_1_FB0C). */
void fn_1_E8(s16 mode, s16 frame)
{
    M766GAME *game;

    game = lbl_1_bss_0 = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M766GAME), HU_MEMNUM_OVL);
    memset(lbl_1_bss_0, 0, sizeof(M766GAME));
    fn_1_9C4(game, lbl_1_bss_4);
    game->mode = 0;
    game->step = 0;
    game->time = game->cnt = 0;
    fn_1_FB0C(game);
    MgSeqModeNext();
}

void fn_1_180(s16 mode, s16 frame)
{
    M766GAME *game = lbl_1_bss_0;

    fn_1_C80(game);
    HuMemDirectFree(lbl_1_bss_0);
    lbl_1_bss_0 = NULL;
    MgSeqModeNext();
}

void fn_1_1DC(s16 mode, s16 frame)
{
    M766GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    if (fn_1_FDF8(game) != 0) {
        lbl_1_bss_8[0] = 0;
        MgSeqModeNext();
    }
    game->mode = 1;
    fn_1_D28(game, 0);
}

/* START: BGM 0x42 into game->se[1] (once), counts START frames in lbl_1_bss_8[0]. */
void fn_1_248(s16 mode, s16 frame)
{
    M766GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOn();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] < 0) {
        game->se[1] = fn_1_79C(0x42);
    }
    lbl_1_bss_8[0]++;
    game->mode = 2;
    fn_1_D28(game, 0);
}

/* START_END hook: hands the player to its MgPlayer actor and starts play. */
void fn_1_2CC(s16 mode, s16 frame)
{
    s32 i;
    M766GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 3;
    for (i = 0; i < 1; i++) {
        M766PLAYER *player = &game->player[i];

        fn_1_9AE0(player, 1, -1);
        player->active = 1;
    }
    fn_1_D28(game, 0);
    lbl_1_data_0 = 1;
}

void fn_1_36C(s16 mode, s16 frame)
{
    M766GAME *game = lbl_1_bss_0;

    game->hold = 1;
    game->mode = 4;
    MgSeqModeChangeOff();
    if (fn_1_D28(game, 1) != 0) {
        MgSeqModeNext();
    }
}

/* FINISH: once (lbl_1_data_0), stops the player (active, COM off) and hides every item. */
void fn_1_3C8(s16 mode, s16 frame)
{
    M766GAME *game = lbl_1_bss_0;
    M766SCENE *scene = &game->scene;
    M766STAGE *stage = &game->stage;
    s32 i;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    if (lbl_1_data_0 != 0) {
        for (i = 0; i < 1; i++) {
            M766PLAYER *player = &game->player[i];

            player->active = 0;
            player->input.iscom = 0;
        }
        for (i = 0; i < 16; i++) {
            M766ITEM *item = &scene->item[i];

            item->hidden = 1;
        }
        lbl_1_data_0 = 0;
    }
    game->hold = 0;
    game->mode = 5;
    fn_1_D28(game, 0);
}

void fn_1_4AC(s16 mode, s16 frame)
{
    M766GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOff();
    MgSeqModeNext();
    fn_1_10FF8(game);
    game->mode = 6;
    fn_1_D28(game, 0);
}

/* WINNER: fades the BGM out once the timer GMes has closed, runs the winner cutscene (fn_1_11050) until it ends. */
void fn_1_500(s16 mode, s16 frame)
{
    M766GAME *game = lbl_1_bss_0;
    s16 gmesId;

    MgSeqModeChangeOff();
    gmesId = MgSeqTimerGMesIDGet();
    if (game->se[1] >= 0 && (GMesStatGet(gmesId) & 0x10)) {
        fn_1_74C(game->se[1], 1000);
        game->se[1] = -1;
    }
    if (fn_1_11050(game) != 0) {
        MgSeqModeNext();
    }
    game->mode = 7;
    fn_1_D28(game, 0);
}

void fn_1_5A4(s16 mode, s16 frame)
{
    M766GAME *game = lbl_1_bss_0;

    MgSeqModeChangeOn();
    game->mode = 8;
    fn_1_D28(game, 0);
}

#pragma dont_inline on
s32 fn_1_5EC(s32 se)
{
    return HuAudFXPlay(se);
}

void fn_1_614(s32 se)
{
    HuAudFXStop(se);
}

void fn_1_63C(s32 se, s32 speed)
{
    HuAudFXFadeOut(se, speed);
}

void fn_1_66C(s32 se, s16 pan)
{
    HuAudFXPanning(se, pan);
}

void fn_1_69C(s32 se, s16 vol)
{
    HuAudFXVolSet(se, vol);
}

void fn_1_6CC(Vec *pos, Vec *heading, f32 dist, f32 speed, f32 start, f32 front, f32 back)
{
    HuAudFXListnerSetEX(pos, heading, dist, speed, start, front, back);
}

s32 fn_1_724(s16 stream)
{
    return HuAudSStreamPlay(stream);
}

void fn_1_74C(s32 stream, s32 time)
{
    HuAudSStreamFadeOut(stream, time);
}

void fn_1_77C(void)
{
    HuAudAllStop();
}

s32 fn_1_79C(s16 bgm)
{
    return HuAudBGMPlay(bgm);
}

s32 fn_1_7C4(s16 jingle)
{
    return HuAudJinglePlay(jingle);
}

s32 fn_1_7EC(s16 stream, s16 chan)
{
    return HuAudSStreamChanPlay(stream, chan);
}
#pragma dont_inline reset

/* Pans / sets the volume of a playing SE from a screen position: pan from x (576 wide), volume from y (480 high). */
void fn_1_81C(s32 se, Vec *pos, s32 useVol, s32 usePan)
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
/* Game init: camera, main light, stage, scene (items start hidden), collision map (the arena floor scene->mdl[2]),
 * player, wipe in, shadow, particles. */
void fn_1_9C4(M766GAME *game, HUPROCESS *objman)
{
    Vec dirN;
    s32 i;
    M766ITEM *item;
    M766SCENE *scene = &game->scene;

    memset(game, 0, sizeof(M766GAME));
    game->objman = objman;
    game->time = 1800;
    {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Vec *p = &v;

        game->lightDir = *p;
    }
    game->se[0] = -1;
    game->se[1] = -1;
    game->se[2] = -1;
    fn_1_6078(&game->cam, game);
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
    game->light = Hu3DGLightCreateV(&lbl_1_data_30, &lbl_1_data_3C, lbl_1_data_48);
    Hu3DGLightStaticSet(game->light, 1);
    Hu3DGLightInfinitytSet(game->light);
    Hu3DAmbColorSet(1.0f, 0.9f, 0.9f);
    fn_1_5160(&game->stage, game);
    fn_1_186C(&game->scene, game);
    for (i = 0; i < 16; i++) {
        item = &scene->item[i];

        item->hidden = 1;
    }
    game->colMdlNum = 0;
    game->colMdl[game->colMdlNum++] = game->scene.mdl[2];
    ColMapKill();
    MgActorColMapInit(game->colMdl, game->colMdlNum, 8);
    for (i = 0; i < 1; i++) {
        fn_1_7644(&game->player[i], i, game);
    }
    Hu3DBGColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    Hu3DNoSyncSet(1);
    Hu3DShadowCreate(55.0f, 20.0f, 50000.0f);
    Hu3DShadowTPLvlSet(0.6f);
    Hu3DShadowSizeSet(200);
    fn_1_11F70();
    fn_1_128D0();
    CharEffectLayerSet(2);
}
/* fn_1_C80: game kill, reverse of fn_1_9C4. */
void fn_1_C80(M766GAME *game)
{
    s32 i;

    fn_1_11FC0();
    Hu3DGLightKill(game->light);
    for (i = 0; i < 1; i++) {
        fn_1_79E4(&game->player[i]);
    }
    fn_1_5940(&game->stage);
    fn_1_2034(&game->scene);
    fn_1_629C(&game->cam);
    if (game->se[0] >= 0) {
        GMesKill(game->se[0]);
    }
    GMesClose();
    memset(game, 0, sizeof(M766GAME));
    fn_1_77C();
}
/* Per-frame update: camera, scene, stage, player, then the MgPlayer actors in modes FADEIN..WINNER.
 * Returns 1 once the player failed or cleared (ends MAIN). */
s32 fn_1_D28(M766GAME *game, s32 arg)
{
    M766SCENE *scene = &game->scene;
    M766CAM *cam = &game->cam;
    s32 ret = 0;
    s32 i;

    fn_1_62CC(&game->cam);
    fn_1_213C(&game->scene);
    fn_1_5A4C(&game->stage);
    for (i = 0; i < 1; i++) {
        fn_1_7A2C(&game->player[i]);
    }
    if (MgSeqModeGet() == MGSEQ_MODE_FADEIN || MgSeqModeGet() == MGSEQ_MODE_START || MgSeqModeGet() == MGSEQ_MODE_START_END
        || MgSeqModeGet() == MGSEQ_MODE_MAIN || MgSeqModeGet() == MGSEQ_MODE_FINISH || MgSeqModeGet() == MGSEQ_MODE_PREWIN
        || MgSeqModeGet() == MGSEQ_MODE_WINNER) {
        MgActorExec();
    }
    if (game->mode == 4) {
        Vec pos = lbl_1_data_30;

        pos.x = cam->targetBase.x + lbl_1_data_30.x;
        pos.z = cam->targetBase.z + lbl_1_data_30.z;
        Hu3DGLightPosSetV(game->light, &pos, &lbl_1_data_3C);
    }
    if (game->player[0].failed != 0 || game->player[0].cleared != 0) {
        ret = 1;
    }
    game->frame++;
    if (game->mode == 4) {
        game->frameMain++;
    }
    return ret;
}

/* Shortest-arc rotation taking unit vector a to unit vector b (180 degrees about y when opposite). */
void fn_1_EC0(Quaternion *out, Vec *a, Vec *b)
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

void fn_1_1230(Vec *out, Vec *v, Vec *dir)
{
    Vec dirN;
    Vec proj;
    f32 dot;

    PSVECNormalize(dir, &dirN);
    dot = PSVECDotProduct(&dirN, v);
    PSVECScale(&dirN, &proj, dot);
    *out = proj;
}

/* Moves pos so that its component along limit is limit itself (projection capped at |limit|). Unreferenced. */
void fn_1_12AC(Vec *pos, Vec *limit)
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
void fn_1_13A4(Vec *pArg, Vec *a, Vec *b, Vec *out)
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

/* Clips segment p0-p1 against the plane n . x + d >= 0. Bits 0/1 of flags mark which end moved. Returns 0 when the
 * whole segment is outside. */
s32 fn_1_158C(Vec *n, f32 d, Vec *p0, Vec *p1, u16 *flags)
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

/* Angle lerp in degrees along the shortest arc: from + t * wrap(to - from), result in 0..360. */
#pragma dont_inline on
f32 fn_1_1750(f32 from, f32 to, f32 t)
{
    f32 delta;
    f32 diff;
    f32 wrapped;

    delta = (f32)fmod(to - from, 360.0f);
    diff = delta;
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    wrapped = (f32)fmod(from + t * diff, 360.0f);
    diff = wrapped;
    if (diff < 0.0f) {
        diff += 360.0f;
    }
    return diff;
}
#pragma dont_inline reset

/* Scene (arena) init: picks the starting spin pattern (0, 10 or 20), creates the 4 arena models (mdl[2] is the
 * collision floor and casts the shadow map), the turntable pair mdl4C (0x900004 and a link, the link turned 180),
 * the 16 items, 15 fx models, the lamp particle anim, 16 lamps, the spot light (off until fn_1_213C colours it), the
 * coin popup, the prize item and the collision list (18 bodies: player, 16 items, coin). */
void fn_1_186C(M766SCENE *scene, M766GAME *game)
{
    s32 i;
    s32 pattern;
    M766GAME *g;
    M766STAGE *stage;
    M766CAM *cam;
    s16 mdl;

    g = game;
    stage = &g->stage;
    cam = &g->cam;
    memset(scene, 0, sizeof(M766SCENE));
    scene->game = game;
    pattern = frand() % 3;
    switch (pattern) {
        case 0:
            scene->pattern = 0;
            break;
        case 1:
            scene->pattern = 10;
            break;
        case 2:
            scene->pattern = 20;
            break;
    }
    scene->patCnt = 0;

    scene->mdl[0] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900000, 0x10000000, 2));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);

    scene->mdl[1] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900001, 0x10000000, 2));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 0.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelShadowMapSet(mdl);

    scene->mdl[2] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900002, 0x10000000, 2));
    Hu3DModelPosSet(mdl, 0.0f, 2.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);

    scene->mdl[3] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900003, 0x10000000, 2));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, g->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);

    for (i = 0; i < 2; i++) {
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x900004, 0x10000000, 2)) : Hu3DModelLink(scene->mdl4C[0]);
        scene->mdl4C[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, g->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 0.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrReset(mdl, 0x40000001);
    }
    Hu3DMotionTimeSet(scene->mdl4C[0], 0.0f);
    Hu3DMotionTimeSet(scene->mdl4C[1], 0.0f);
    Hu3DModelRotSet(scene->mdl4C[1], 0.0f, 180.0f, 0.0f);

    for (i = 0; i < 16; i++) {
        fn_1_A1F4(&scene->item[i], i, scene);
    }
    for (i = 0; i < 15; i++) {
        scene->fxMdl[i] = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900022, 0x10000000, 2));
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelScaleSet(mdl, 0.4f, 0.4f, 0.4f);
        Hu3DModelCameraSet(mdl, g->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrSet(mdl, 1);
        Hu3DModelAttrReset(mdl, 0x40000001);
    }
    scene->anim = HuSprAnimRead(HuDataSelHeapReadNum(0x90002F, 0x10000000, 2));
    for (i = 0; i < 16; i++) {
        fn_1_C8AC(&scene->lamp[i], scene);
    }
    {
        Vec dirN;

        dirN = (Vec){ -lbl_1_data_50.x, -lbl_1_data_50.y, -lbl_1_data_50.z };
        PSVECNormalize(&dirN, &lbl_1_data_5C);
    }
    scene->light = Hu3DGLightCreateV(&lbl_1_data_50, &lbl_1_data_5C, lbl_1_data_68);
    Hu3DGLightStaticSet(scene->light, 1);
    Hu3DGLightSpotSet(scene->light, 45.0f, GX_SP_COS);
    Hu3DGLightColorSet(scene->light, 0, 0, 0, 0);
    fn_1_31B8(&scene->sub, scene);
    scene->prize = frand() & 15;
    fn_1_ED54(&scene->col, 18);
    fn_1_EE24(&scene->col, fn_1_38B8);
    scene->seLoop = -1;
}

/* Scene kill: collision list, coin popup, spot light, lamps, fx models, items, arena models. */
void fn_1_2034(M766SCENE *scene)
{
    s32 i;

    fn_1_EDD0(&scene->col);
    fn_1_32B4(&scene->sub);
    Hu3DGLightKill(scene->light);
    for (i = 0; i < 16; i++) {
        fn_1_C9F8(&scene->lamp[i]);
    }
    for (i = 0; i < 15; i++) {
        Hu3DModelKill(scene->fxMdl[i]);
    }
    for (i = 0; i < 16; i++) {
        fn_1_A504(&scene->item[i]);
    }
    for (i = 0; i < 2; i++) {
        Hu3DModelKill(scene->mdl4C[i]);
    }
    Hu3DModelKill(scene->mdl[3]);
    Hu3DModelKill(scene->mdl[2]);
    Hu3DModelKill(scene->mdl[1]);
    Hu3DModelKill(scene->mdl[0]);
    memset(scene, 0, sizeof(M766SCENE));
}

/* Scene update. In MAIN runs the spin pattern picked by scene->pattern, otherwise stops the spin loop SE. Updates the
 * items, fills the collision list (active items type 1, the player type 0, the coin type 2 while out) and resolves
 * it, hides fx models 35 frames after they start, updates the lamps and dims the spot light colour by the summed
 * lamp levels (full at 96 live particles), then the coin popup. Always returns 0. */
s32 fn_1_213C(M766SCENE *scene)
{
    M766GAME *game = scene->game;
    M766CAM *cam = &game->cam;
    M766STAGE *stage = &game->stage;
    M766PLAYER *player = &game->player[0];
    s32 ret = 0;
    s32 i;
    M766ITEM *item;
    s32 level;
    f32 t;
    f32 radius;
    GXColor color;
    Vec pos;

    if (game->mode == 4) {
        if (scene->pattern >= 0 && scene->pattern < 10) {
            fn_1_2664(scene);
        } else if (scene->pattern >= 10 && scene->pattern < 20) {
            fn_1_2978(scene);
        } else if (scene->pattern >= 20 && scene->pattern < 30) {
            fn_1_2D5C(scene);
        }
    } else if (scene->seLoop >= 0) {
        fn_1_614(scene->seLoop);
        scene->seLoop = -1;
    }
    for (i = 0; i < 16; i++) {
        item = &scene->item[i];
        fn_1_A584(item);
        if (item->active) {
            pos = item->pos;
            pos.y += 60.0f;
            radius = 60.0f;
            fn_1_EE74(&scene->col, 1, 0, &pos, radius, item);
        }
    }
    radius = 75.0f;
    if (player->spawned) {
        pos = *player->actorPos;
    } else {
        pos = *player->pos;
    }
    pos.y += radius;
    fn_1_EE74(&scene->col, 0, 0, &pos, radius, player);
    if (scene->sub.state != 0) {
        pos = scene->sub.pos;
        pos.y += 60.0f;
        radius = 60.0f;
        fn_1_EE74(&scene->col, 2, 0, &pos, radius, &scene->sub);
    }
    fn_1_EE2C(&scene->col);
    for (i = 0; i < 15; i++) {
        if (scene->fxTimer[i] != 0) {
            if (scene->fxTimer[i]++ > 35) {
                Hu3DModelAttrSet(scene->fxMdl[i], 1);
                scene->fxTimer[i] = 0;
            }
        } else {
            Hu3DModelAttrSet(scene->fxMdl[i], 1);
        }
    }
    level = 0;
    for (i = 0; i < 16; i++) {
        scene->lamp[i].visible = 1;
        fn_1_CA28(&scene->lamp[i]);
        level += scene->lamp[i].level;
    }
    t = (s16)level / 96.0f;
    t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
    color.r = lbl_1_data_68[0].r * t;
    color.g = lbl_1_data_68[0].g * t;
    color.b = lbl_1_data_68[0].b * t;
    color.a = lbl_1_data_68[0].a * t;
    Hu3DGLightColorSet(scene->light, color.r, color.g, color.b, color.a);
    fn_1_32F4(&scene->sub);
    scene->frame++;
    scene->cnt++;
    return ret;
}

/* Spin patterns. scene->pattern steps the arena spin, scene->event drives the items: while event 0 waits, items
 * may be sent roaming (item->go) only between frameMain 120 and 1680 and when the player is not hit/staggered. */

/* Pattern 0..2: random spin direction, reversed every 180..239 frames; items go for 60..89 frames,
 * then rest 240..359 frames. */
void fn_1_2664(M766SCENE *scene)
{
    M766GAME *game = scene->game;
    M766CAM *cam = &game->cam;
    M766STAGE *stage = &game->stage;
    M766PLAYER *player = &game->player[0];
    s32 i;
    M766ITEM *item;

    switch (scene->pattern) {
    case 0:
        for (i = 0; i < 16; i++) {
            item = &scene->item[i];
            item->state = 10;
            item->hidden = 0;
        }
        scene->spinDir = (frand() & 1) ? 1 : -1;
        scene->pattern++;
        scene->patCnt = 0;
    case 1:
        scene->patTime = frand() % 60 + 180;
        scene->spinDir = (scene->spinDir == -1) ? 1 : -1;
        scene->pattern++;
        scene->patCnt = 0;
    case 2:
        scene->spin += scene->spinDir;
        if (scene->patCnt >= scene->patTime) {
            scene->pattern = 1;
            scene->patCnt = 0;
        }
        break;
    }
    scene->patCnt++;
    switch (scene->event) {
    case 0:
        if (game->frameMain >= 120 && game->frameMain < 1680 && player->hit == 0 && player->state != 10) {
            for (i = 0; i < 16; i++) {
                item = &scene->item[i];
                if (item->active) {
                    item->go = 1;
                }
            }
            if (scene->seLoop < 0) {
                scene->seLoop = fn_1_5EC(0x6F0);
            }
            scene->eventArg = frand() % 30 + 60;
            scene->event++;
            scene->eventCnt = 0;
        }
        break;
    case 1:
        if (scene->eventCnt > scene->eventArg) {
            for (i = 0; i < 16; i++) {
                item = &scene->item[i];
                if (item->active) {
                    item->go = 0;
                }
            }
            if (scene->seLoop >= 0) {
                fn_1_614(scene->seLoop);
                scene->seLoop = -1;
            }
            scene->eventArg = frand() % 120 + 240;
            scene->event++;
            scene->eventCnt = 0;
        }
        break;
    case 2:
        if (scene->eventCnt > scene->eventArg) {
            scene->event = 0;
            scene->eventCnt = 0;
        }
        break;
    }
    scene->eventCnt++;
}

/* Pattern 10..14: spin 240..359 frames, then keep spinning and toggle the burst flag on the 60/180 beats of a
 * 240 frame cycle; items go from the flag rising until 60 frames after it falls. */
void fn_1_2978(M766SCENE *scene)
{
    M766GAME *game = scene->game;
    M766CAM *cam = &game->cam;
    M766STAGE *stage = &game->stage;
    M766PLAYER *player = &game->player[0];
    s32 i;
    M766ITEM *item;

    switch (scene->pattern) {
    case 10:
        for (i = 0; i < 16; i++) {
            item = &scene->item[i];
            item->state = 20;
            item->hidden = 0;
        }
        scene->pattern++;
        scene->patCnt = 0;
    case 11:
        scene->patTime = frand() % 120 + 240;
        scene->spinDir = (scene->spinDir == -1) ? 1 : -1;
        scene->pattern++;
        scene->patCnt = 0;
    case 12:
        scene->eventArg = 0;
        scene->spin += scene->spinDir;
        if (scene->patCnt >= scene->patTime) {
            scene->pattern++;
            scene->patCnt = 0;
        }
        break;
    case 13:
        scene->eventArg = 0;
        scene->spin += scene->spinDir;
        if (game->frameMain % 240 == 60 || game->frameMain % 240 == 180) {
            scene->eventArg = 1;
            scene->pattern++;
            scene->patCnt = 0;
        }
        break;
    case 14:
        scene->spin += scene->spinDir;
        if (game->frameMain % 240 == 60 || game->frameMain % 240 == 180) {
            scene->eventArg = 0;
            scene->pattern = 11;
            scene->patCnt = 0;
        }
        break;
    }
    scene->patCnt++;
    switch (scene->event) {
    case 0:
        if (scene->eventArg && game->frameMain >= 120 && game->frameMain < 1680 && player->hit == 0 && player->state != 10) {
            for (i = 0; i < 16; i++) {
                item = &scene->item[i];
                if (item->active) {
                    item->go = 1;
                }
            }
            if (scene->seLoop < 0) {
                scene->seLoop = fn_1_5EC(0x6F0);
            }
            scene->event++;
            scene->eventCnt = 0;
        }
        break;
    case 1:
        if (!scene->eventArg) {
            scene->event++;
            scene->eventCnt = 0;
        }
        break;
    case 2:
        if (scene->eventCnt > 60) {
            if (scene->seLoop >= 0) {
                fn_1_614(scene->seLoop);
                scene->seLoop = -1;
            }
            for (i = 0; i < 16; i++) {
                item = &scene->item[i];
                if (item->active) {
                    item->go = 0;
                }
            }
            scene->event = 0;
            scene->eventCnt = 0;
        }
        break;
    }
    scene->eventCnt++;
}

/* Pattern 20..23: spin 300..419 frames with a burst on its first 90 frames, then tilt the arena (scene->tilt)
 * toward +-30 before spinning again; the tilt direction flips every round. */
void fn_1_2D5C(M766SCENE *scene)
{
    M766GAME *game = scene->game;
    M766CAM *cam = &game->cam;
    M766STAGE *stage = &game->stage;
    M766PLAYER *player = &game->player[0];
    s32 i;
    M766ITEM *item;

    switch (scene->pattern) {
    case 20:
        for (i = 0; i < 16; i++) {
            item = &scene->item[i];
            item->state = 30;
            item->hidden = 0;
        }
        scene->spinDir = (frand() & 1) ? 1 : -1;
        scene->tiltDir = (frand() & 1) ? 1 : -1;
        scene->pattern++;
        scene->patCnt = 0;
    case 21:
        scene->eventArg = 0;
        scene->patTime = frand() % 120 + 300;
        scene->spinDir = (scene->spinDir == -1) ? 1 : -1;
        scene->pattern++;
        scene->patCnt = 0;
    case 22:
        if (scene->patCnt == 0) {
            scene->eventArg = 1;
        } else if (scene->patCnt == 90) {
            scene->eventArg = 0;
        }
        scene->spin += scene->spinDir;
        if (scene->patCnt >= scene->patTime) {
            scene->eventArg = 0;
            scene->tiltDir = (scene->tiltDir == -1) ? 1 : -1;
            scene->pattern++;
            scene->patCnt = 0;
        }
        break;
    case 23:
        scene->tilt += scene->tiltDir;
        scene->tilt = (scene->tilt > 30) ? 30 : ((scene->tilt < -30) ? -30 : scene->tilt);
        if (((scene->tilt >= 0) ? scene->tilt : -scene->tilt) >= 30) {
            scene->pattern = 21;
            scene->patCnt = 0;
        }
        break;
    }
    scene->patCnt++;
    switch (scene->event) {
    case 0:
        if (scene->eventArg && game->frameMain >= 120 && game->frameMain < 1680 && player->hit == 0 && player->state != 10) {
            for (i = 0; i < 16; i++) {
                item = &scene->item[i];
                if (item->active) {
                    item->go = 1;
                }
            }
            if (scene->seLoop < 0) {
                scene->seLoop = fn_1_5EC(0x6F0);
            }
            scene->event++;
            scene->eventCnt = 0;
        }
        break;
    case 1:
        if (!scene->eventArg) {
            scene->event++;
            scene->eventCnt = 0;
        }
        break;
    case 2:
        if (scene->eventCnt > 60) {
            if (scene->seLoop >= 0) {
                fn_1_614(scene->seLoop);
                scene->seLoop = -1;
            }
            for (i = 0; i < 16; i++) {
                item = &scene->item[i];
                if (item->active) {
                    item->go = 0;
                }
            }
            scene->event = 0;
            scene->eventCnt = 0;
        }
        break;
    }
    scene->eventCnt++;
}

/* Claims the first lamp that is neither busy nor used for the item: copies its position and heading. */
#pragma dont_inline on
M766LAMP *fn_1_3130(M766SCENE *scene, M766ITEM *item)
{
    s32 i;
    M766LAMP *lamp;

    for (i = 0; i < 16; i++) {
        lamp = &scene->lamp[i];
        if (lamp->busy != 0) {
            continue;
        }
        if (lamp->used != 0) {
            continue;
        }
        lamp->used = 1;
        lamp->pos = item->pos;
        lamp->angle = item->angle;
        return lamp;
    }
    return NULL;
}
#pragma dont_inline reset

/* Coin popup init: the coin model (0x90000B), hidden until the prize item opens. */
void fn_1_31B8(M766SCENESUB *sub, M766SCENE *sceneArg)
{
    M766SCENE *scene = sceneArg;
    M766GAME *game = scene->game;
    M766CAM *cam = &game->cam;
    HU3D_MODELID mdl;

    memset(sub, 0, sizeof(M766SCENESUB));
    sub->scene = sceneArg;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x90000B, 0x10000000, 2));
    sub->mdl = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DModelShadowSet(mdl);
}

void fn_1_32B4(M766SCENESUB *sub)
{
    Hu3DModelKill(sub->mdl);
    memset(sub, 0, sizeof(M766SCENESUB));
}

/* Coin popup update. 0 hidden; 10 (set by fn_1_A584 when the prize item opens) pops the coin up (velocity velY,
 * gravity 0.45) while it grows, 20 lands at y 70 (sparkle every 24 frames), 30 sparkles every 12. While the coin is
 * out (10..20) a player that cleared, is not failed and not mid-jump (MgPlayer mode 1) starts the coin choreography
 * (state 40). During MAIN the coin stays inside +-600 unless player->carry is set. */
void fn_1_32F4(M766SCENESUB *sub)
{
    M766SCENE *scene = sub->scene;
    M766GAME *game = scene->game;
    M766PLAYER *player = &game->player[0];
    M766CAM *cam = &game->cam;
    f32 t;

    switch (sub->state) {
    case 0:
        Hu3DModelAttrSet(sub->mdl, 1);
        break;
    case 10:
        Hu3DModelScaleSet(sub->mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelAttrReset(sub->mdl, 1);
        sub->velY = sqrtf(450.0f);
        fn_1_5EC(0x6EA);
        sub->pos.y = 70.0f;
        sub->state++;
        sub->timer = 0;
    case 11:
        t = sub->timer / 15.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        Hu3DModelScaleSet(sub->mdl, 0.25f * t, 0.25f * t, 0.25f * t);
        sub->rot.y += 30.0f;
        sub->velY -= 0.45000002f;
        sub->pos.y += sub->velY;
        if (sub->pos.y <= 70.0) {
            sub->rot.y = 0.0f;
            sub->pos.y = 70.0f;
            sub->state = 20;
            sub->timer = 0;
        }
        if (game->frame % 6 == 0) {
            CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
        }
        break;
    case 20:
        if (game->frame % 24 == 0) {
            CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
        }
        break;
    case 30:
        if (game->frame % 12 == 0) {
            CharEffectCoinGlowCreate(cam->cameraBit, &sub->pos);
        }
        break;
    }
    if (player->state < 40 && player->cleared && !player->failed && player->mg->mode != 1 && sub->state >= 10
        && sub->state <= 20) {
        player->timer = 0;
        player->state = 40;
        player->unkC = 0;
        player->cnt = 0;
    }
    if (player->carry == 0 && game->mode == 4) {
        sub->pos.x = (sub->pos.x > 600.0f) ? 600.0f : ((sub->pos.x < -600.0f) ? -600.0f : sub->pos.x);
        sub->pos.z = (sub->pos.z > 600.0f) ? 600.0f : ((sub->pos.z < -600.0f) ? -600.0f : sub->pos.z);
    }
    Hu3DModelPosSetV(sub->mdl, &sub->pos);
    Hu3DModelRotSetV(sub->mdl, &sub->rot);
    sub->timer++;
}

/* Collision pair hook (scene->col): dispatches by body type with the lower type first. */
void fn_1_38B8(M766COLENTRY *a, M766COLENTRY *b)
{
    if (a->type == 1 && b->type == 1) {
        fn_1_3A00(a->owner, b->owner);
    } else if (a->type == 0 && b->type == 1) {
        fn_1_3F54(a->owner, b->owner);
    } else if (a->type == 1 && b->type == 0) {
        fn_1_3F54(b->owner, a->owner);
    } else if (a->type == 2 && b->type == 1) {
        fn_1_47B4(a->owner, b->owner);
    } else if (a->type == 1 && b->type == 2) {
        fn_1_47B4(b->owner, a->owner);
    } else if (a->type == 0 && b->type == 2) {
        fn_1_4C50(a->owner, b->owner);
    } else if (a->type == 2 && b->type == 0) {
        fn_1_4C50(b->owner, a->owner);
    }
}

/* Item vs item: when both are active, their 120 unit tall columns overlap and they stand closer than 80, push them
 * apart in XZ by the overlap, weighted by the vertical overlap. An item in states 60..69 (opening) only moves
 * whichever of the two is nearer the centre line (smaller |x|). */
void fn_1_3A00(M766ITEM *a, M766ITEM *b)
{
    Vec delta;
    f32 aLo;
    f32 aHi;
    f32 bLo;
    f32 bHi;
    f32 dist;
    f32 aMid;
    f32 bMid;
    f32 aHalf;
    f32 bHalf;
    f32 big;
    f32 small;
    f32 midDist;
    f32 weight;

    aLo = a->pos.y;
    aHi = 120.0f + aLo;
    bLo = b->pos.y;
    bHi = 120.0f + bLo;
    if (a->active && b->active
        && ((aLo >= bLo && aHi <= bHi) || (aLo <= bLo && aHi >= bHi) || (aHi >= bLo && aHi <= bHi))) {
        delta.x = a->pos.x - b->pos.x;
        delta.y = 0.0f;
        delta.z = a->pos.z - b->pos.z;
        dist = PSVECMag(&delta);
        if (dist < 80.0f) {
            if (delta.x || delta.z) {
                PSVECNormalize(&delta, &delta);
            } else {
                delta.x = 0.0f;
                delta.z = 1.0f;
            }
            PSVECScale(&delta, &delta, 80.0f - dist);
            aMid = 0.5f * (aLo + aHi);
            bMid = 0.5f * (bLo + bHi);
            aHalf = (aMid - aLo >= 0.0f) ? aMid - aLo : -(aMid - aLo);
            bHalf = (bMid - bLo >= 0.0f) ? bMid - bLo : -(bMid - bLo);
            big = (aHalf > bHalf) ? aHalf : bHalf;
            small = (aHalf > bHalf) ? bHalf : aHalf;
            midDist = (aMid - bMid >= 0.0f) ? aMid - bMid : -(aMid - bMid);
            weight = (midDist < big) ? 1.0f : 1.0f - (midDist - big) / small;
            if (a->state >= 60 && a->state < 70) {
                if (((a->pos.x >= 0.0f) ? a->pos.x : -a->pos.x) < ((b->pos.x >= 0.0f) ? b->pos.x : -b->pos.x)) {
                    a->pos.x += 0.5f * delta.x * weight;
                    a->pos.z += 0.5f * delta.z * weight;
                } else {
                    b->pos.x -= 0.5f * delta.x * weight;
                    b->pos.z -= 0.5f * delta.z * weight;
                }
            } else {
                a->pos.x += 0.5f * delta.x * weight;
                a->pos.z += 0.5f * delta.z * weight;
                b->pos.x -= 0.5f * delta.x * weight;
                b->pos.z -= 0.5f * delta.z * weight;
            }
        }
    }
}

/* Player vs item: when the item is active and the player's 150 unit column overlaps the item's 120 unit one closer
 * than 100, push them apart (player gets half, at most 20 per frame, the model follows only while despawned).
 * Touching an item that is beaming its lamp (motion 7) staggers an idle player (state 10). A player falling onto
 * the item from above (feet over the item's middle, closer than 80, MgPlayer jump mode) bounces back up with the
 * velocity that reaches 15000 / gravity units of height, vibrates the pad, and opens a resting item (state 40,
 * one fx model at its position) unless the item is beaming, which staggers the player instead. */
void fn_1_3F54(M766PLAYER *player, M766ITEM *item)
{
    M766SCENE *scene = item->scene;
    M766GAME *game = scene->game;
    Vec delta;
    Vec fxPos;
    f32 pLo;
    f32 pHi;
    f32 iLo;
    f32 iHi;
    f32 dist;
    f32 weight;
    f32 pMid;
    f32 iMid;
    f32 pHalf;
    f32 iHalf;
    f32 big;
    f32 small;
    f32 midDist;
    s32 i;

    pLo = player->actorPos->y;
    pHi = 150.0f + pLo;
    iLo = item->pos.y;
    iHi = 120.0f + iLo;
    if (item->active
        && ((pHi == iHi && pLo == iLo) || (pHi <= iHi && pHi >= iLo) || (pLo <= iHi && pLo >= iLo)
            || (iHi <= pHi && iHi >= pLo) || (iLo <= pHi && iLo >= pLo))) {
        delta.x = player->actorPos->x - item->pos.x;
        delta.y = 0.0f;
        delta.z = player->actorPos->z - item->pos.z;
        dist = PSVECMag(&delta);
        if (dist < 100.0f) {
            if (delta.x || delta.z) {
                PSVECNormalize(&delta, &delta);
            } else {
                delta.x = 0.0f;
                delta.z = 1.0f;
            }
            PSVECScale(&delta, &delta, 100.0f - dist);
            if (dist > 20.0f) {
                PSVECScale(&delta, &delta, 20.0f / dist);
            }
            pMid = 0.5f * (pLo + pHi);
            iMid = 0.5f * (iLo + iHi);
            pHalf = (pMid - pLo >= 0.0f) ? pMid - pLo : -(pMid - pLo);
            iHalf = (iMid - iLo >= 0.0f) ? iMid - iLo : -(iMid - iLo);
            big = (pHalf > iHalf) ? pHalf : iHalf;
            small = (pHalf > iHalf) ? iHalf : pHalf;
            midDist = (pMid - iMid >= 0.0f) ? pMid - iMid : -(pMid - iMid);
            weight = (midDist < big) ? 1.0f : 1.0f - (midDist - big) / small;
            player->actorPos->x += 0.5f * delta.x * weight;
            player->actorPos->z += 0.5f * delta.z * weight;
            if (!player->spawned) {
                player->pos->x += 0.5f * delta.x * weight;
                player->pos->z += 0.5f * delta.z * weight;
            }
            item->pos.x -= 0.5f * delta.x * weight;
            item->pos.z -= 0.5f * delta.z * weight;
            if (item->motNoNext == 7 && player->state == 0 && player->hit == 0) {
                player->unkC = 0;
                player->cnt = 0;
                player->timer = 0;
                player->state = 10;
            }
            if (pLo > iMid && dist < 80.0f && item->state < 40 && player->mg->mode == 1
                && player->mg->actor->velY < 0.0f) {
                player->mg->actor->velY = (player->mg->actor->gravity)
                    ? player->mg->actor->gravity
                        + player->mg->actor->gravity
                            * ((-1.0f + sqrtf(1.0f + 8.0f * (15000.0f / player->mg->actor->gravity))) / 2.0f)
                    : 0.0f;
                omVibrate(player->no, 10, 7, 3);
                if (player->state == 0 && item->motNoNext != 7) {
                    item->state = 40;
                    item->timer = 0;
                    for (i = 0; i < 15; i++) {
                        if (scene->fxTimer[i] == 0) {
                            fxPos = item->pos;
                            fxPos.z -= 10.0f;
                            Hu3DModelPosSetV(scene->fxMdl[i], &fxPos);
                            Hu3DMotionTimeSet(scene->fxMdl[i], 0.0f);
                            Hu3DModelAttrReset(scene->fxMdl[i], 1);
                            scene->fxTimer[i] = 1;
                            break;
                        }
                    }
                } else if (player->state == 0 && player->hit == 0) {
                    player->unkC = 0;
                    player->cnt = 0;
                    player->timer = 0;
                    player->state = 10;
                }
            }
        }
    }
}

/* Coin vs item: outside the intro (game->mode 1), an active item whose 120 unit column overlaps the coin's and stands
 * closer than 80 pushes the coin and itself apart by half the overlap each, at most 20 units per frame (scaled down
 * when the bodies are more than 20 apart), weighted by the vertical overlap. */
void fn_1_47B4(M766SCENESUB *sub, M766ITEM *item)
{
    M766SCENE *scene = item->scene;
    M766GAME *game = scene->game;
    Vec delta;
    f32 cLo;
    f32 cHi;
    f32 iLo;
    f32 iHi;
    f32 dist;
    f32 weight;
    f32 cMid;
    f32 iMid;
    f32 cHalf;
    f32 iHalf;
    f32 big;
    f32 small;
    f32 midDist;

    cLo = sub->pos.y;
    cHi = 120.0f + cLo;
    iLo = item->pos.y;
    iHi = 120.0f + iLo;
    if (item->active && game->mode != 1
        && ((cHi == iHi && cLo == iLo) || (cHi <= iHi && cHi >= iLo) || (cLo <= iHi && cLo >= iLo)
            || (iHi <= cHi && iHi >= cLo) || (iLo <= cHi && iLo >= cLo))) {
        delta.x = sub->pos.x - item->pos.x;
        delta.y = 0.0f;
        delta.z = sub->pos.z - item->pos.z;
        dist = PSVECMag(&delta);
        if (dist < 80.0f) {
            if (delta.x || delta.z) {
                PSVECNormalize(&delta, &delta);
            } else {
                delta.x = 0.0f;
                delta.z = 1.0f;
            }
            PSVECScale(&delta, &delta, 80.0f - dist);
            if (dist > 20.0f) {
                PSVECScale(&delta, &delta, 20.0f / dist);
            }
            cMid = 0.5f * (cLo + cHi);
            iMid = 0.5f * (iLo + iHi);
            cHalf = (cMid - cLo >= 0.0f) ? cMid - cLo : -(cMid - cLo);
            iHalf = (iMid - iLo >= 0.0f) ? iMid - iLo : -(iMid - iLo);
            big = (cHalf > iHalf) ? cHalf : iHalf;
            small = (cHalf > iHalf) ? iHalf : cHalf;
            midDist = (cMid - iMid >= 0.0f) ? cMid - iMid : -(cMid - iMid);
            weight = (midDist < big) ? 1.0f : 1.0f - (midDist - big) / small;
            sub->pos.x += 0.5f * delta.x * weight;
            sub->pos.z += 0.5f * delta.z * weight;
            item->pos.x -= 0.5f * delta.x * weight;
            item->pos.z -= 0.5f * delta.z * weight;
        }
    }
}

/* Player vs coin: while the coin is out and player->carry is clear, a player whose 150 unit column overlaps the
 * coin's 120 unit one and stands closer than 100 pushes the coin and itself apart by half the overlap each, at most
 * 20 units per frame, weighted by the vertical overlap. The player's model follows the actor only while despawned. */
void fn_1_4C50(M766PLAYER *player, M766SCENESUB *sub)
{
    M766SCENE *scene = sub->scene;
    M766GAME *game = scene->game;
    Vec delta;
    f32 pLo;
    f32 pHi;
    f32 cLo;
    f32 cHi;
    f32 dist;
    f32 weight;
    f32 pMid;
    f32 cMid;
    f32 pHalf;
    f32 cHalf;
    f32 big;
    f32 small;
    f32 midDist;

    pLo = player->actorPos->y;
    pHi = 150.0f + pLo;
    cLo = sub->pos.y;
    cHi = 120.0f + cLo;
    if (sub->state != 0 && !player->carry
        && ((pHi == cHi && pLo == cLo) || (pHi <= cHi && pHi >= cLo) || (pLo <= cHi && pLo >= cLo)
            || (cHi <= pHi && cHi >= pLo) || (cLo <= pHi && cLo >= pLo))) {
        delta.x = player->actorPos->x - sub->pos.x;
        delta.y = 0.0f;
        delta.z = player->actorPos->z - sub->pos.z;
        dist = PSVECMag(&delta);
        if (dist < 100.0f) {
            if (delta.x || delta.z) {
                PSVECNormalize(&delta, &delta);
            } else {
                delta.x = 0.0f;
                delta.z = 1.0f;
            }
            PSVECScale(&delta, &delta, 100.0f - dist);
            if (dist > 20.0f) {
                PSVECScale(&delta, &delta, 20.0f / dist);
            }
            pMid = 0.5f * (pLo + pHi);
            cMid = 0.5f * (cLo + cHi);
            pHalf = (pMid - pLo >= 0.0f) ? pMid - pLo : -(pMid - pLo);
            cHalf = (cMid - cLo >= 0.0f) ? cMid - cLo : -(cMid - cLo);
            big = (pHalf > cHalf) ? pHalf : cHalf;
            small = (pHalf > cHalf) ? cHalf : pHalf;
            midDist = (pMid - cMid >= 0.0f) ? pMid - cMid : -(pMid - cMid);
            weight = (midDist < big) ? 1.0f : 1.0f - (midDist - big) / small;
            player->actorPos->x += 0.5f * delta.x * weight;
            player->actorPos->z += 0.5f * delta.z * weight;
            if (!player->spawned) {
                player->pos->x += 0.5f * delta.x * weight;
                player->pos->z += 0.5f * delta.z * weight;
            }
            sub->pos.x -= 0.5f * delta.x * weight;
            sub->pos.z -= 0.5f * delta.z * weight;
        }
    }
}

/* Stage init (same as m768 fn_1_25F8): the track models scrolled by fn_1_5A4C (two single models, the start/goal
   pieces mdlC/mdlD, 12 + 18 linked repeating segments) and the motion model mdl54 with its 10 joint motions. */
void fn_1_5160(M766STAGE *stage, M766GAME *gameArg)
{
    M766GAME *game = gameArg;
    HU3D_MODELID mdl;
    s32 i;

    memset(stage, 0, sizeof(M766STAGE));
    stage->game = gameArg;
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900007, 0x10000000, 2));
    stage->mdl48 = mdl;
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, game->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrReset(mdl, 1);
    Hu3DModelAttrSet(mdl, 0x40000001);
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900008, 0x10000000, 2));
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
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900009, 0x10000000, 2));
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
        mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x90000A, 0x10000000, 2));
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
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x900005, 0x10000000, 2)) : Hu3DModelLink(stage->mdlA[0]);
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
        mdl = (i == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x900006, 0x10000000, 2)) : Hu3DModelLink(stage->mdlB[0]);
        stage->mdlB[i] = mdl;
        Hu3DModelPosSet(mdl, 0.0f, 0.0f, 1785.0f * (i - 1));
        Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
        Hu3DModelCameraSet(mdl, game->cam.cameraBit);
        Hu3DModelLayerSet(mdl, 0);
        Hu3DMotionSpeedSet(mdl, 1.0f);
        Hu3DModelAttrReset(mdl, 1);
        Hu3DModelAttrSet(mdl, 0x40000001);
    }
    mdl = Hu3DModelCreate(HuDataSelHeapReadNum(0x900024, 0x10000000, 2));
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

/* Stage kill (same as m768 fn_1_2DD8). */
void fn_1_5940(M766STAGE *stage)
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
    memset(stage, 0, sizeof(M766STAGE));
}

/* Stage update (m768 fn_1_2EE4 plus a clamped second motion set): scrolls the track models by stage->dist,
   which follows game->frameMain (0..1800) while playing and speeds up to the end once the player cleared. */
void fn_1_5A4C(M766STAGE *stage)
{
    M766GAME *game = stage->game;
    M766PLAYER *player = &game->player[0];
    M766CAM *cam = &game->cam;
    M766SCENE *scene = &game->scene;
    s32 prev;
    s32 i;
    f32 t;

    if (stage->unk84 < 0 && game->mode == 4 && player->cleared == 0 && player->failed == 0) {
        stage->unk84 = fn_1_5EC(0x6E7);
        fn_1_67D4(cam, 30, 20.0f, 0.95f, 95.0f);
    }
    prev = stage->dist;
    if (player->cleared != 0) {
        stage->speed = (0.1f + stage->speed > 8.0f) ? 8.0f : ((0.1f + stage->speed < 1.0f) ? 1.0f : 0.1f + stage->speed);
        stage->dist += (s32)stage->speed;
        if (prev < 1800 && stage->dist >= 1800) {
            fn_1_67D4(cam, 30, 20.0f, 0.95f, 95.0f);
            if (stage->unk84 >= 0) {
                fn_1_614(stage->unk84);
                stage->unk84 = -1;
            }
            fn_1_5EC(0x6E8);
        }
    } else if (player->failed == 0) {
        stage->dist = game->frameMain;
        if (prev < 1800 && stage->dist >= 1800) {
            fn_1_67D4(cam, 10, 10.0f, 0.95f, 90.0f);
            if (stage->unk84 >= 0) {
                fn_1_614(stage->unk84);
                stage->unk84 = -1;
            }
            fn_1_5EC(0x6E8);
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
    Hu3DMotionTimeSet(scene->mdl[0], t * Hu3DMotionMaxTimeGet(scene->mdl[0]));
    t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
    Hu3DMotionTimeSet(scene->mdl[0], t * Hu3DMotionMaxTimeGet(scene->mdl[0]));
    Hu3DModelPosSetV(stage->mdl54, &stage->pos6C);
}

/* Camera init: fixed view lbl_1_data_138 -> lbl_1_data_144, mode 0. */
void fn_1_6078(M766CAM *cam, M766GAME *game)
{
    memset(cam, 0, sizeof(M766CAM));
    cam->game = game;
    cam->cameraBit = 1;
    fn_1_61CC(cam, cam->cameraBit);
    {
        Vec up = { 0.0f, 1.0f, 0.0f };
        Vec *p = &up;

        cam->up = *p;
    }
    cam->posBase = lbl_1_data_138;
    cam->pos = cam->posBase;
    cam->targetBase = lbl_1_data_144;
    cam->target = cam->targetBase;
    cam->follow = 0.4f;
    cam->unk8 = 0;
    cam->unk7C = 0.0f;
    cam->unk80 = 0.0f;
    cam->unk84 = 0;
    cam->unk88 = 0;
}

void fn_1_61CC(M766CAM *cam, s32 bit)
{
    Hu3DCameraCreate(bit);
    Hu3DCameraPerspectiveSet(bit, 55.0f, 20.0f, 50000.0f, 1.2f);
    Hu3DCameraViewportSet(bit, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(bit, 0, 0, 640, 480);
}

void fn_1_629C(M766CAM *cam)
{
    memset(cam, 0, sizeof(M766CAM));
}

/* Camera update: mode 0 eases toward the fixed view, mode 1 follows pos/target at a capped speed, then smooths. */
void fn_1_62CC(M766CAM *cam)
{
    M766GAME *game = cam->game;
    M766SCENE *scene = &game->scene;
    Vec vDelta;
    Vec vOut;
    Vec vOut2;
    Vec vTarget;
    Vec vPos;
    f32 dist;

    fn_1_6628(cam);
    switch (cam->unk8) {
    case 0:
        cam->pos = lbl_1_data_138;
        cam->target = lbl_1_data_144;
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

/* Camera shake step: decaying sine on the axis picked by shakeType, cleared when shakeTime runs out. */
void fn_1_6628(M766CAM *cam)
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
void fn_1_67D4(M766CAM *cam, s32 time, f32 x, f32 y, f32 z)
{
    cam->shakeType = 1;
    cam->shakeTime = time;
    cam->shakeAmp.x = x;
    cam->shakeAmp.y = y;
    cam->shakeAmp.z = z;
    cam->shakePhase = 90.0f;
}
#pragma dont_inline reset

#define M766DBG_ABS(x) ((x) >= 0.0f ? (x) : -(x))
#define M766DBG_PRINT_BLOCK(px, py)                      \
    print8((px), (py), 1.5f, lbl_1_data_154, p0.x);      \
    print8((px), (py) + 12, 1.5f, lbl_1_data_15A, p0.y); \
    print8((px), (py) + 24, 1.5f, lbl_1_data_160, p0.z); \
    print8((px), (py) + 36, 1.5f, lbl_1_data_166, t0.x); \
    print8((px), (py) + 48, 1.5f, lbl_1_data_16C, t0.y); \
    print8((px), (py) + 60, 1.5f, lbl_1_data_172, t0.z); \
    print8((px), (py) + 72, 1.5f, lbl_1_data_178, lbl_1_data_150)

/* Debug free camera (dead code, no callers; twin of m765 fn_1_79CC). Pad 1: Z pans pos and target with the sticks,
 * R dollies along the view line, Z+R orbits around targetBase (and X/Y step the FOV); then the values are printed
 * with print8 (four black shadow passes, one white pass). Positions are shown relative to player 0. */
void fn_1_6800(M766CAM *cam)
{
    M766GAME *game = cam->game;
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
        dx = (M766DBG_ABS(dx) < 0.1f) ? 0.0f : dx;
        dy = (M766DBG_ABS(dy) < 0.1f) ? 0.0f : dy;
        PSMTXRotRad(rotY, 'Y', 0.05f * dx);
        PSMTXRotRad(rotX, 'X', 0.05f * dy);
        PSMTXMultVec(rotY, &diff, &diff);
        PSMTXMultVec(rotX, &diff, &diff);
        PSVECAdd(&diff, &base, &base);
        cam->pos = base;
        cam->posBase = cam->pos;
        cam->targetBase = cam->target;
        if (HuPadBtn[0] & 0x800) {
            lbl_1_data_150 = (0.2f + lbl_1_data_150 > 90.0f) ? 90.0f
                : ((0.2f + lbl_1_data_150 < 0.0f) ? 0.0f : 0.2f + lbl_1_data_150);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_150, 20.0f, 50000.0f, 1.2f);
        } else if (HuPadBtn[0] & 0x400) {
            lbl_1_data_150 = (lbl_1_data_150 - 0.2f > 90.0f) ? 90.0f
                : ((lbl_1_data_150 - 0.2f < 0.0f) ? 0.0f : lbl_1_data_150 - 0.2f);
            Hu3DCameraPerspectiveSet(cam->cameraBit, lbl_1_data_150, 20.0f, 50000.0f, 1.2f);
        }
    }
    p0 = cam->posBase;
    t0 = cam->targetBase;
    base = *game->player[0].pos;
    PSVECAdd(&p0, &base, &p0);
    PSVECAdd(&t0, &base, &t0);
    fontcolor = 0;
    M766DBG_PRINT_BLOCK(0x1BB, 0x150);
    fontcolor = 0;
    M766DBG_PRINT_BLOCK(0x1B5, 0x150);
    fontcolor = 0;
    M766DBG_PRINT_BLOCK(0x1B8, 0x152);
    fontcolor = 0;
    M766DBG_PRINT_BLOCK(0x1B8, 0x14E);
    fontcolor = 7;
    M766DBG_PRINT_BLOCK(0x1B8, 0x150);
}

/* Player init: input/COM, MgPlayer (stored in lbl_1_bss_10[no]) at x 360 - 200 * no facing -90, 15 motions and the
 * per-character extra model mdlDC (hidden). */
void fn_1_7644(M766PLAYER *player, s32 no, M766GAME *game)
{
    M766GAME *gameCopy = game;
    M766CAM *cam = &game->cam;
    MGPLAYERPARAM param;
    s32 i;
    s16 mdl;

    memset(player, 0, sizeof(M766PLAYER));
    player->game = game;
    player->no = no;
    player->charNo = GwPlayerConf[player->no].charNo;
    player->failed = 0;
    player->active = 0;
    player->spawned = 0;
    fn_1_D1A8(&player->input, player);
    param.height = 150.0f;
    param.radius = 40.0f;
    param.param = no;
    param.type = 0;
    param.attr = 0;
    param.narrowHook = NULL;
    param.correctHook = NULL;
    param.correctHookParam = (int)player;
    player->mg = lbl_1_bss_10[no] = MgPlayerCreate(no, &param, 2, cam->cameraBit, -0x1D, NULL);
    player->mdl = player->mg->actor->mdlId;
    player->pos = &Hu3DData[player->mdl].pos;
    player->rot = &Hu3DData[player->mdl].rot;
    player->actorPos = &player->mg->actor->pos;
    player->actorRot = &player->mg->actor->rotY;
    player->state = 0;
    player->mg->actor->velY = 0.0f;
    player->pos->x = player->actorPos->x = 360.0f - 200.0f * no;
    player->pos->y = 0.0f;
    player->pos->z = player->actorPos->z = 0.0f;
    player->rot->y = *player->actorRot = -90.0f;
    MgActorPosSetRaw(player->mg->actor, player->pos);
    for (i = 0; i < 15; i++) {
        player->mot[i] = CharMotionCreate(player->charNo, lbl_1_data_180[i]);
    }
    player->mdlDC = mdl = Hu3DModelCreate(HuDataSelHeapReadNum(lbl_1_data_1BC[player->charNo], 0x10000000, HEAP_DATA));
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, gameCopy->cam.cameraBit);
    Hu3DModelLayerSet(mdl, 0);
    Hu3DMotionSpeedSet(mdl, 1.0f);
    Hu3DModelAttrSet(mdl, 0x40000001);
    Hu3DModelAttrReset(mdl, 0x40000002);
    Hu3DModelAttrSet(mdl, 1);
    Hu3DModelAttrSet(mdl, 2);
    Hu3DModelShadowSet(player->mdl);
    MgPlayerVibrateCreate(player->mg);
}

void fn_1_79E4(M766PLAYER *player)
{
    fn_1_D29C(&player->input);
    Hu3DModelKill(player->mdlDC);
    memset(player, 0, sizeof(M766PLAYER));
}

#pragma dont_inline on
/* Player update, once per frame from fn_1_D28. Voice pan/volume from the screen position, COM input into the
 * MgPlayer, hit blink, then the state machine: 10 stagger (fn_1_8FE4), 20 hidden, 30 squash (fn_1_9374) -> 60,
 * 40..54 the success choreography after the coin popup (open every item, walk to the coin, take it, carry it to
 * the front, turn to the camera, toss it away, hand it over to the stage, cheer, walk off), 60 idle. Afterwards the
 * motion shift, the carried coin (player->carry) and the arena bounds. Returns 1 on the frame state 40 starts. */
s32 fn_1_7A2C(M766PLAYER *player)
{
    M766GAME *game = player->game;
    M766CAM *cam = &game->cam;
    M766SCENE *scene = &game->scene;
    M766STAGE *stage = &game->stage;
    M766SCENESUB *sub = &scene->sub;
    M766INPUT *input = &player->input;
    /* Declaration order below sets the register and stack assignment (found by search); keep it. */
    s32 ret;
    f32 t;
    Mtx mtx;
    Vec dir;
    Vec pos;
    f32 pan;
    Vec back;
    f32 vol;
    s32 i;
    Vec up;
    f32 dist;
    f32 shift;
    M766ITEM *item;
    f32 scale;
    Vec screen;
    Mtx hookMtx;
    s32 j;
    Quaternion qTurn;
    Quaternion qMdl;
    MtxPtr subMtx;
    Quaternion qOut;

    Hu3D3Dto2D(player->pos, cam->cameraBit, &screen);
    t = 2.0f * (screen.x / 576.0f - 0.5f);
    t = (t > 1.0f) ? 1.0f : ((t < -1.0f) ? -1.0f : t);
    pan = 64.0f + 16.0f * t;
    CharModelVoicePanSet(player->charNo, pan);
    t = screen.y / 480.0f;
    t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
    vol = 104.0f + 23.0f * t;
    CharModelVoiceVolSet(player->charNo, vol);
    ret = 0;
    if (input->iscom && !player->failed) {
        fn_1_D2CC(input);
        MgPlayerPadSet(player->mg, input->stickX, input->stickY, input->btnDown, input->btn);
    }
    if (player->state != 30 && player->hit) {
        if (player->hit & 1) {
            Hu3DModelAttrSet(player->mdl, 1);
        } else {
            Hu3DModelAttrReset(player->mdl, 1);
        }
        player->hit--;
        if (player->hit == 0) {
            Hu3DModelAttrReset(player->mdl, 1);
        }
    }
    switch (player->state) {
    case 10:
        if (fn_1_8FE4(player)) {
            player->state = 0;
            player->timer = 0;
        }
        break;
    case 20:
        Hu3DModelAttrSet(player->mdl, 1);
        break;
    case 30:
        if (fn_1_9374(player)) {
            player->state = 60;
            player->timer = 0;
        }
        break;
    case 40:
        for (i = 0; i < 16; i++) {
            item = &scene->item[i];
            if (item->active) {
                item->state = 40;
                item->timer = 0;
                for (j = 0; j < 15; j++) {
                    if (scene->fxTimer[j] == 0) {
                        pos = item->pos;
                        pos.z -= 10.0f;
                        Hu3DModelPosSetV(scene->fxMdl[j], &pos);
                        Hu3DMotionTimeSet(scene->fxMdl[j], 0.0f);
                        Hu3DModelAttrReset(scene->fxMdl[j], 1);
                        scene->fxTimer[j] = 1;
                        break;
                    }
                }
            }
        }
        fn_1_9AE0(player, 0, 0);
        player->hit = 0;
        player->state++;
        player->timer = 0;
        ret = 1;
    case 41:
        if (sub->state < 20) {
            break;
        }
        PSVECSubtract(&sub->pos, player->pos, &dir);
        dir.y = 0.0f;
        dist = PSVECMag(&dir);
        if (dist) {
            PSVECNormalize(&dir, &dir);
        } else {
            dir.z = 1.0f;
        }
        if (fn_1_9E78(player, &dir, 0.9f) && dist <= 120.0f) {
            player->motNoNext = 0;
            player->motLoop = 1;
            player->state++;
            player->timer = 0;
            break;
        }
        if (dist > 120.0f) {
            player->motNoNext = 2;
            player->motLoop = 1;
            PSVECScale(&dir, &dir, 20.0f);
            PSVECAdd(player->pos, &dir, player->pos);
        }
        break;
    case 42:
        player->motNoNext = 10;
        player->motLoop = 0;
        if (player->timer == 25) {
            player->carry = 1;
        } else if (player->timer >= 30) {
            player->motNoNext = 11;
            player->motLoop = 1;
            player->state++;
            player->timer = 0;
        }
        break;
    case 43:
        if (player->timer >= 30) {
            player->state++;
            player->timer = 0;
        }
        break;
    case 44:
        pos = (Vec){ 0.0f, 0.0f, -550.0f };
        PSVECSubtract(&pos, player->pos, &dir);
        dir.y = 0.0f;
        dist = PSVECMag(&dir);
        if (dist < 20.0f) {
            player->state++;
            player->timer = 0;
            break;
        }
        PSVECNormalize(&dir, &dir);
        fn_1_9E78(player, &dir, 0.94f);
        player->motNoNext = 13;
        player->motLoop = 1;
        PSVECScale(&dir, &dir, 12.0f);
        PSVECAdd(player->pos, &dir, player->pos);
        break;
    case 45:
        dir = (Vec){ 0.0f, 0.0f, -1.0f };
        if (fn_1_9E78(player, &dir, 0.9f)) {
            player->motNoNext = 11;
            player->motLoop = 1;
            player->state++;
            player->timer = 0;
        } else {
            player->motNoNext = 12;
            player->motLoop = 1;
        }
        break;
    case 46:
        if (game->unkF68) {
            player->state++;
            player->timer = 0;
        }
        break;
    case 47:
        pos = (Vec){ 0.0f, 0.0f, -1250.0f };
        PSVECSubtract(&pos, player->pos, &dir);
        dir.y = 0.0f;
        dist = PSVECMag(&dir);
        if (dist < 20.0f) {
            player->motNoNext = 14;
            player->motLoop = 0;
            player->state++;
            player->timer = 0;
            break;
        }
        PSVECNormalize(&dir, &dir);
        fn_1_9E78(player, &dir, 0.94f);
        player->motNoNext = 13;
        player->motLoop = 1;
        PSVECScale(&dir, &dir, 12.0f);
        PSVECAdd(player->pos, &dir, player->pos);
        break;
    case 48:
        if (player->timer == 14) {
            player->motNoNext = 0;
            player->motLoop = 1;
            player->carry = 0;
            sub->state = 30;
            fn_1_5EC(0x6E1);
            player->state++;
            player->timer = 0;
        }
        break;
    case 49:
        t = player->timer / 45.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        sub->rot.z = 180.0f + 630.0f * t;
        pos = (Vec){ 0.0f, 460.0f, -1600.0f };
        PSVECSubtract(&pos, &sub->pos, &dir);
        dist = PSVECMag(&dir);
        if (player->timer > 60) {
            sub->pos = pos;
            player->state++;
            player->timer = 0;
            break;
        }
        PSVECNormalize(&dir, &dir);
        PSVECScale(&dir, &dir, 10.0f);
        PSVECAdd(&sub->pos, &dir, &sub->pos);
        if (player->timer > 30) {
            subMtx = Hu3DData[sub->mdl].mtx;
            up.x = subMtx[0][1];
            up.y = subMtx[1][1];
            up.z = subMtx[2][1];
            back = (Vec){ 0.0f, 0.0f, -1.0f };
            fn_1_EC0(&qTurn, &up, &back);
            C_QUATMtx(&qMdl, subMtx);
            PSQUATMultiply(&qTurn, &qMdl, &qOut);
            C_QUATSlerp(&qMdl, &qOut, &qOut, 0.1f);
            PSMTXQuat(mtx, &qOut);
            PSMTXCopy(mtx, subMtx);
        }
        scale = 0.25f + 0.75f * t;
        Hu3DModelScaleSet(sub->mdl, scale, scale, scale);
        break;
    case 50:
        t = player->timer / 30.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        sub->pos.z = -1600.0f + -300.0f * t;
        dir = (Vec){ 0.0f, 0.0f, 1.0f };
        fn_1_9E78(player, &dir, 0.9f);
        if (player->timer > 60) {
            player->motNoNext = 7;
            player->motLoop = 0;
            player->state++;
            player->timer = 0;
        }
        break;
    case 51:
        sub->rot.z = (sub->rot.z - 10.0f > 90.0f) ? 90.0f
                   : ((sub->rot.z - 10.0f < -90.0f) ? -90.0f : sub->rot.z - 10.0f);
        if (player->timer > 45) {
            fn_1_5EC(0x6E2);
            player->state++;
            player->timer = 0;
        }
        break;
    case 52:
        t = player->timer / 30.0f;
        t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
        scale = 1.0f - t;
        Hu3DModelScaleSet(sub->mdl, scale, scale, scale);
        if (player->timer > 45) {
            sub->state = 0;
            Hu3DModelAttrSet(stage->mdl4A, 0x40000004);
            Hu3DMotionSpeedSet(stage->mdl4A, 1.0f);
            fn_1_5EC(0x6E3);
            player->state++;
            player->timer = 0;
        }
        break;
    case 53:
        if (player->timer == 22) {
            fn_1_5EC(0x6DF);
        } else if (player->timer > 90) {
            if (player->charNo == 0) {
                player->motNo = player->motNoNext = 1;
                Hu3DModelAttrReset(player->mdl, HU3D_MOTATTR_LOOP);
                Hu3DMotionSet(player->mdl, player->mot[player->motNo]);
                CharMotionSet(player->charNo, lbl_1_data_180[player->motNo]);
            }
            player->state++;
            player->timer = 0;
        }
        break;
    case 54:
        dir = (Vec){ 0.0f, 0.0f, -1.0f };
        fn_1_9E78(player, &dir, 0.9f);
        pos = (Vec){ 0.0f, 0.0f, -4000.0f };
        PSVECSubtract(&pos, player->pos, &dir);
        dir.y = 0.0f;
        dist = PSVECMag(&dir);
        if (dist < 20.0f) {
            player->motNoNext = 0;
            player->motLoop = 1;
            player->state = 60;
            player->timer = 0;
            break;
        }
        PSVECNormalize(&dir, &dir);
        player->motNoNext = 2;
        player->motLoop = 1;
        PSVECScale(&dir, &dir, 12.0f);
        PSVECAdd(player->pos, &dir, player->pos);
        break;
    case 0:
    case 60:
        break;
    }
    if (!player->active || player->failed) {
        MgPlayerPadSet(player->mg, 0, 0, 0, 0);
    }
    if (!player->spawned && player->motNo != player->motNoNext && Hu3DMotionShiftIDGet(player->mdl) < 0) {
        shift = 4.0f;
        player->motNo = player->motNoNext;
        Hu3DModelAttrReset(player->mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(player->mdl, player->mot[player->motNo], 0.0f, shift,
                           player->motLoop ? HU3D_MOTATTR_LOOP : 0);
    }
    if (player->carry) {
        Hu3DModelObjMtxGet(player->mdl, CharModelItemHookGet(player->charNo, 2, 0), hookMtx);
        pos.x = hookMtx[0][3];
        pos.y = hookMtx[1][3];
        pos.z = hookMtx[2][3];
        PSVECSubtract(&pos, &sub->pos, &dir);
        dist = PSVECMag(&dir);
        if (!player->carryHeld && dist > 10.0f) {
            PSVECScale(&dir, &dir, 0.2f);
        } else {
            player->carryHeld = 1;
        }
        PSVECAdd(&sub->pos, &dir, &sub->pos);
        if (sub->pos.y <= 70.0f) {
            sub->pos.y = 70.0f;
        }
        if (player->carryHeld) {
            sub->rot.y = player->rot->y;
            sub->rot.z = 180.0f;
        } else {
            sub->rot.y = fn_1_1750(player->rot->y, sub->rot.y, 0.2f);
            sub->rot.z = fn_1_1750(180.0f, sub->rot.z, 0.8f);
        }
    }
    if (player->actorPos->y < -500.0f) {
        player->actorPos->y = 1000.0f;
        player->mg->actor->velY = 0.0f;
        player->input.unkC = player->input.unk14 = 0;
    }
    player->pos->x = (player->pos->x > 600.0f) ? 600.0f : ((player->pos->x < -600.0f) ? -600.0f : player->pos->x);
    player->actorPos->x = (player->actorPos->x > 600.0f) ? 600.0f
                        : ((player->actorPos->x < -600.0f) ? -600.0f : player->actorPos->x);
    if (game->mode == 4) {
        player->pos->z = (player->pos->z > 600.0f) ? 600.0f : ((player->pos->z < -600.0f) ? -600.0f : player->pos->z);
        player->actorPos->z = (player->actorPos->z > 600.0f) ? 600.0f
                            : ((player->actorPos->z < -600.0f) ? -600.0f : player->actorPos->z);
    }
    player->timer++;
    return ret;
}
#pragma dont_inline reset

/* Stagger reaction (player state 10), steps in player->cnt, frames in player->unkC: despawn into the knocked
 * motion (9) with a hop (velocity velY, gravity 1.5), land (motion 3), get up after 60 frames (motion 4), and when
 * that motion ends respawn the MgPlayer with 90 frames of hit blink. Returns 1 when done. */
s32 fn_1_8FE4(M766PLAYER *player)
{
    s32 done = 0;

    switch (player->cnt) {
    case 0:
        omVibrate(player->no, 30, 7, 3);
        fn_1_9AE0(player, 0, 9);
        CharFXPlay(player->charNo, 0x1FE);
        player->motNoNext = 9;
        player->motLoop = 1;
        player->velY = sqrtf(1200.0f);
        player->cnt++;
        player->unkC = 0;
    case 1:
        player->velY -= 1.5f;
        player->pos->y += player->velY;
        if (player->velY < 0.0f && player->pos->y <= 0.0f) {
            player->pos->y = 0.0f;
            player->velY = 0.0f;
            player->motNoNext = 3;
            player->motLoop = 1;
            player->cnt++;
            player->unkC = 0;
        }
        break;
    case 2:
        if (player->pos->y > 0.0f) {
            player->velY -= 1.5f;
            player->pos->y += player->velY;
        } else {
            player->velY = 0.0f;
            player->pos->y = 0.0f;
        }
        if (player->unkC >= 60) {
            player->motNoNext = 4;
            player->motLoop = 0;
            player->cnt++;
            player->unkC = 0;
        }
        break;
    case 3:
        if (player->motNo == 4 && Hu3DMotionTimeGet(player->mdl) >= Hu3DMotionMaxTimeGet(player->mdl)) {
            fn_1_9AE0(player, 1, 0);
            player->mg->actor->velY = 0.0f;
            player->unkC = 0;
            player->cnt = 0;
            player->hit = 90;
            done = 1;
        }
        break;
    }
    player->unkC++;
    return done;
}

/* Squash sequence after an item lands on the player: flatten the model, show the flattened extra model mdlDC and set
 * player->failed, then shrink both away and hide the player. Always returns 0; fn_1_7A2C moves on by cnt. */
s32 fn_1_9374(M766PLAYER *player)
{
    f32 t;
    f32 sx;
    f32 sy;

    switch (player->cnt) {
        case 0:
            omVibrate(player->no, 30, 20, 0);
            CharFXPlay(player->charNo, 0x204);
            Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
            fn_1_9AE0(player, 0, 0);
            player->cnt++;
            player->unkC = 0;
        case 1:
            t = (f32)player->unkC / 15.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            sx = 1.0f + 0.5f * t;
            sy = 0.05f + 0.95f * (1.0f - t);
            Hu3DModelScaleSet(player->mdl, sx, sy, sx);
            if (player->unkC >= 15) {
                Hu3DMotionClusterSpeedSet(player->mdlDC, 0, 2.0f);
                Hu3DMotionClusterTimeSet(player->mdlDC, 0, 0.0f);
                Hu3DModelClusterAttrReset(player->mdlDC, 0, 0xC0000001);
                Hu3DModelClusterAttrSet(player->mdlDC, 0, 0xC0000002);
                Hu3DModelAttrReset(player->mdlDC, 1);
                Hu3DModelScaleSet(player->mdlDC, 0.0f, 1.0f, 0.0f);
                Hu3DModelScaleSet(player->mdl, 1.05f, 0.05f, 1.05f);
                Hu3DModelPosSet(player->mdlDC, player->pos->x, 10.0f + player->pos->y, player->pos->z);
                Hu3DModelRotSet(player->mdlDC, 0.0f, *player->actorRot, 0.0f);
                player->failed = 1;
                player->cnt++;
                player->unkC = 0;
            }
            break;
        case 2:
            t = (f32)player->unkC / 4.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            Hu3DModelScaleSet(player->mdlDC, t, 0.1f, t);
            t = (f32)player->unkC / 8.0f;
            t = 1.0f - ((t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t));
            Hu3DModelScaleSet(player->mdl, 1.05f * t, 0.05f, 1.05f * t);
            if (player->pos->x < -520.0f) {
                player->pos->x += 10.0f;
            }
            if (player->pos->x > 520.0f) {
                player->pos->x -= 10.0f;
            }
            if (player->pos->z < -520.0f) {
                player->pos->z += 10.0f;
            }
            if (player->pos->z > 520.0f) {
                player->pos->z -= 10.0f;
            }
            Hu3DModelPosSet(player->mdlDC, player->pos->x, 10.0f + player->pos->y, player->pos->z);
            if (player->unkC >= 15) {
                Hu3DModelAttrSet(player->mdl, 1);
                Hu3DModelScaleSet(player->mdl, 1.0f, 1.0f, 1.0f);
                player->velY = sqrtf(150.0f);
                player->cnt++;
                player->unkC = 0;
            }
            break;
        case 3:
            break;
    }
    player->unkC++;
    return 0;
}

/* spawn != 0: hand the model to the MgPlayer actor. Else despawn and blend the model into motion mot (-1 = 0). */
#pragma dont_inline on
void fn_1_9AE0(M766PLAYER *player, s32 spawn, s16 mot)
{
    if (spawn != 0) {
        MgPlayerPadSet(player->mg, 0, 0, 0, 0);
        MgPlayerSpawn(player->mg, player->pos);
        MgPlayerModeSet(player->mg, 0);
        MgPlayerModeAttrReset(player->mg, 2);
        MgPlayerAttrReset(player->mg, 0x300);
    } else {
        MgPlayerVibrateKill(player->mg);
        MgPlayerDespawn(player->mg);
        if (mot >= 0) {
            player->motNoNext = mot;
            player->motNo = mot;
        } else {
            player->motNo = player->motNoNext = 0;
        }
        player->motLoop = 1;
        Hu3DModelAttrReset(player->mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(player->mdl, player->mot[player->motNo], 0.0f, 4.0f,
                           player->motLoop ? HU3D_MOTATTR_LOOP : 0);
    }
    player->spawned = spawn;
}
#pragma dont_inline reset

/* World to screen through the first camera in cameraMask (m768 fn_1_8080). Unreferenced. */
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

/* Turns the player's model (rot->y) toward dir in the XZ plane by t while more than 3 degrees off, with the walk
 * motion (1); returns 1 once it faces dir (motion 0). */
s32 fn_1_9E78(M766PLAYER *player, Vec *dir, f32 t)
{
    s32 done = 0;
    Vec facing;
    Vec d;
    f32 dot;
    f32 ang;
    f32 angDeg;
    f32 heading;

    facing.x = sin(M_PI * player->rot->y / 180.0);
    facing.y = 0.0f;
    facing.z = cos(M_PI * player->rot->y / 180.0);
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
    heading = (heading > 180.0f) ? heading - 360.0f : ((heading <= -180.0f) ? heading + 360.0f : heading);
    if (((angDeg >= 0.0f) ? angDeg : -angDeg) > 3.0f) {
        player->motNoNext = 1;
        player->motLoop = 1;
        player->rot->y = fn_1_1750(heading, player->rot->y, t);
    } else {
        player->motNoNext = 0;
        player->motLoop = 1;
        done = 1;
    }
    return done;
}

/* Sets every material of a model to white with the given alpha (m767 fn_1_9DD8). Unreferenced. */
void fn_1_A164(s16 model, f32 alpha)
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

/* Item init: item 0 loads the item model (0x900018), its 9 motions and the marker model (0x900023); the others
 * link to item 0's. Starts parked (state 70) and hidden. */
void fn_1_A1F4(M766ITEM *item, s16 idx, M766SCENE *sceneArg)
{
    M766SCENE *scene = sceneArg;
    M766GAME *game = scene->game;
    M766CAM *cam = &game->cam;
    HU3D_MODELID mdl;
    HSF_MATERIAL *material;
    s32 num;
    s32 i;
    s32 j;

    memset(item, 0, sizeof(M766ITEM));
    item->scene = sceneArg;
    item->idx = idx;
    item->mdl = mdl = (idx == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x900018, 0x10000000, 2)) : Hu3DModelLink(scene->item[0].mdl);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DModelAttrReset(mdl, 1);
    for (i = 0; i < 9; i++) {
        item->mot[i] = (idx == 0) ? Hu3DJointMotion(mdl, HuDataSelHeapReadNum(lbl_1_data_2F0[i], 0x10000000, 2))
                                  : scene->item[0].mot[i];
    }
    Hu3DMotionSet(mdl, item->mot[0]);
    Hu3DModelAttrSet(mdl, HU3D_MOTATTR_LOOP);
    item->motNo = item->motNoNext = 0;
    item->motLoop = 1;
    item->mdl2C = mdl
        = (idx == 0) ? Hu3DModelCreate(HuDataSelHeapReadNum(0x900023, 0x10000000, 2)) : Hu3DModelLink(scene->item[0].mdl2C);
    Hu3DModelPosSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelRotSet(mdl, 0.0f, 0.0f, 0.0f);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DModelLayerSet(mdl, 1);
    Hu3DModelAttrReset(mdl, 1);
    material = Hu3DData[mdl].hsf->material;
    num = Hu3DData[mdl].hsf->materialNum;
    for (j = 0; j < num; j++) {
        material->color[0] = material->color[1] = material->color[2] = 255;
        material->invAlpha = 0.3f;
        material++;
    }
    item->active = 1;
    item->state = 70;
    item->prevState = 0;
    item->hidden = 1;
}

/* Item kill: item 0 owns the motions (the others link to them). */
void fn_1_A504(M766ITEM *item)
{
    s32 i;

    Hu3DModelKill(item->mdl2C);
    if (item->idx == 0) {
        for (i = 0; i < 9; i++) {
            Hu3DMotionKill(item->mot[i]);
        }
    }
    Hu3DModelKill(item->mdl);
    memset(item, 0, sizeof(M766ITEM));
}

/* Wraps an angle in degrees into (-180, 180]; float and double flavours (arguments are evaluated per use). */
#define M766ANGWRAP(a) (((a) > 180.0f) ? ((a) - 360.0f) : (((a) <= -180.0f) ? (360.0f + (a)) : (a)))
#define M766ANGWRAPD(a) (((a) > 180.0) ? ((a) - 360.0) : (((a) <= -180.0) ? (360.0 + (a)) : (a)))

/* Item update. Every state computes a goal position (pos) and a heading; afterwards the item eases 10% toward pos
 * and turns 10% toward the heading (snapping on the first frame after state 0).
 * 0 hide; 10/20/30 roam on a ring around the centre (radius 250..550, angle from scene->spin and idx; 10/20
 * breathe with frameMain, 30 follows scene->tilt); 40 open (SE 0x6EF, the prize item places the coin and sets
 * player->cleared; fades out over 15 frames, then inactive); 50 walk back to the ring slot (hidden once there);
 * 60 walk out to x = +-550 then 65; 61/66 pause for item->wait frames (61 then continues as 65); 65 walk off to
 * x = +-800 and go inactive (state 67), pausing (66) when a nearer-to-centre item blocks within 80; 70 parked. */
#pragma dont_inline on
void fn_1_A584(M766ITEM *item)
{
    M766SCENE *scene = item->scene;
    M766GAME *game = scene->game;
    M766CAM *cam = &game->cam;
    M766PLAYER *player = &game->player[0];
    M766ITEM *nearest;
    HU3D_MODELID mdl;
    M766ITEM *other;
    HSF_MATERIAL *matA;
    HSF_MATERIAL *matB;
    HU3D_MODELID mdlA;
    HU3D_MODELID mdlB;
    s32 se;
    s32 numA;
    s32 numB;
    s32 i;
    s32 j;
    s32 k;
    f32 mag;
    f32 nearDist;
    f32 t;
    f32 heading;
    Vec center;
    Vec d;
    Vec target;
    Vec pos;
    Vec scr;
    /* The unit calls Hu3D3Dto2D undeclared elsewhere (HU3D_3DTO2D_UNDECLARED). */
    void Hu3D3Dto2D(Vec *pos, s16 camera, Vec *out);

    if (!item->active) {
        item->state = 0;
        item->timer = 0;
        Hu3DModelAttrSet(item->mdl, 1);
        Hu3DModelAttrSet(item->mdl2C, 1);
        return;
    }
    Hu3DModelAttrReset(item->mdl, 1);
    Hu3DModelAttrReset(item->mdl2C, 1);
    {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Vec *p = &v;

        center = *p;
    }
    PSVECSubtract(&item->pos, &center, &d);
    d.y = 0.0f;
    mag = PSVECMag(&d);
    if (mag) {
        PSVECNormalize(&d, &d);
        item->angle = M766ANGWRAPD(180.0 * (atan2(d.x, d.z) / M_PI));
    } else {
        item->angle = 0.0f;
    }
    if (item->state >= 60) {
        nearest = NULL;
        nearDist = 99999.99f;
        for (i = 0; i < 16; i++) {
            other = &scene->item[i];
            if (other == item || !other->active) {
                continue;
            }
            PSVECSubtract(&item->pos, &other->pos, &d);
            d.y = 0.0f;
            mag = PSVECMag(&d);
            if (mag < nearDist) {
                nearest = other;
                nearDist = mag;
            }
        }
    }
    pos = item->pos;
    switch (item->state) {
    case 0:
        Hu3DModelAttrSet(item->mdl, 1);
        Hu3DModelAttrSet(item->mdl2C, 1);
        item->active = 0;
        break;
    case 10:
        item->motNoNext = 2;
        item->motLoop = 1;
        t = (game->frameMain % 300) / 300.0f;
        t = 0.5 * (1.0 + sin(M_PI * (360.0f * t) / 180.0));
        mag = 250.0f + 300.0f * t;
        t = (scene->spin % 480) / 480.0f;
        heading = M766ANGWRAP(360.0f * t + 22.5f * item->idx);
        d.x = mag * sin(M_PI * heading / 180.0);
        d.y = 0.0f;
        d.z = mag * cos(M_PI * heading / 180.0);
        PSVECAdd(&d, &center, &pos);
        break;
    case 20:
        item->motNoNext = 2;
        item->motLoop = 1;
        t = (game->frameMain % 240) / 240.0f;
        t = 0.5 * (1.0 + sin(M_PI * (360.0f * t) / 180.0));
        mag = 250.0f + 300.0f * t;
        t = (scene->spin % 480) / 480.0f;
        heading = M766ANGWRAP(360.0f * t + 22.5f * item->idx);
        d.x = mag * sin(M_PI * heading / 180.0);
        d.y = 0.0f;
        d.z = mag * cos(M_PI * heading / 180.0);
        PSVECAdd(&d, &center, &pos);
        break;
    case 30:
        item->motNoNext = 2;
        item->motLoop = 1;
        t = (scene->tilt + 30) / 60.0f;
        mag = 250.0f + 300.0f * t;
        t = (scene->spin % 480) / 480.0f;
        heading = M766ANGWRAP(360.0f * t + 22.5f * item->idx);
        d.x = mag * sin(M_PI * heading / 180.0);
        d.y = 0.0f;
        d.z = mag * cos(M_PI * heading / 180.0);
        PSVECAdd(&d, &center, &pos);
        break;
    case 40:
        item->go = 0;
        if (item->lamp) {
            item->lamp->used = 0;
            item->lamp = NULL;
        }
        item->motNoNext = 5;
        item->motLoop = 0;
        if (item->timer == 0 && !player->cleared) {
            se = fn_1_5EC(0x6EF);
            Hu3D3Dto2D(&item->pos, cam->cameraBit, &scr);
            {
                Vec v = scr;
                Vec *p = &v;

                fn_1_81C(se, p, 0, 1);
            }
        }
        if ((s16)item->idx == scene->prize && scene->sub.state == 0) {
            scene->sub.pos = item->pos;
            scene->sub.state = 10;
            player->cleared = 1;
        }
        t = item->timer / 15.0f;
        t = 0.3f + 0.7f * t;
        {
            mdlA = item->mdl2C;
            matA = Hu3DData[mdlA].hsf->material;
            numA = Hu3DData[mdlA].hsf->materialNum;
            for (j = 0; j < numA; j++) {
                matA->color[0] = matA->color[1] = matA->color[2] = 255;
                matA->invAlpha = t;
                matA++;
            }
        }
        pos = item->pos;
        if (item->timer > 15) {
            item->active = 0;
            Hu3DModelAttrSet(item->mdl, 1);
            Hu3DModelAttrSet(item->mdl2C, 1);
            {
                mdlB = item->mdl2C;
                matB = Hu3DData[mdlB].hsf->material;
                numB = Hu3DData[mdlB].hsf->materialNum;
                for (k = 0; k < numB; k++) {
                    matB->color[0] = matB->color[1] = matB->color[2] = 255;
                    matB->invAlpha = 0.3f;
                    matB++;
                }
            }
            return;
        }
        break;
    case 50:
        t = (game->frameMain % 300) / 300.0f;
        t = 0.5 * (1.0 + sin(M_PI * (360.0f * t) / 180.0));
        mag = 250.0f + 300.0f * t;
        t = (scene->spin % 480) / 480.0f;
        heading = M766ANGWRAP(360.0f * t + 22.5f * item->idx);
        d.x = mag * sin(M_PI * heading / 180.0);
        d.y = 0.0f;
        d.z = mag * cos(M_PI * heading / 180.0);
        PSVECAdd(&d, &center, &target);
        PSVECSubtract(&target, &item->pos, &d);
        d.y = 0.0f;
        mag = PSVECMag(&d);
        if (mag) {
            PSVECNormalize(&d, &d);
        }
        if (mag > 25.0f) {
            item->motNoNext = 2;
            item->motLoop = 1;
            item->hidden = 0;
            PSVECScale(&d, &d, 20.0f);
            PSVECAdd(&item->pos, &d, &item->pos);
            PSVECNormalize(&d, &d);
            heading = M766ANGWRAPD(180.0 * (atan2(d.x, d.z) / M_PI));
        } else {
            item->pos = target;
            item->motNoNext = 0;
            item->motLoop = 1;
            item->hidden = 1;
        }
        if (item->pos.x > 600.0f) {
            item->pos.z = 0.0f;
        }
        pos = item->pos;
        break;
    case 60:
        item->hidden = 0;
        item->motNoNext = 2;
        item->motLoop = 1;
        if (item->pos.x < 0.0f) {
            Vec v = { -550.0f, 0.0f, 0.0f };
            Vec *p = &v;

            target = *p;
            heading = -90.0f;
        } else {
            Vec v = { 550.0f, 0.0f, 0.0f };
            Vec *p = &v;

            target = *p;
            heading = 90.0f;
        }
        PSVECSubtract(&target, &item->pos, &d);
        d.y = 0.0f;
        mag = PSVECMag(&d);
        if (mag < 30.0f) {
            item->state = 65;
            item->timer = 0;
            break;
        }
        PSVECNormalize(&d, &d);
        PSVECScale(&d, &d, 15.0f);
        PSVECAdd(&item->pos, &d, &pos);
        item->pos = pos;
        break;
    case 61:
        heading = item->rot.y;
        item->motNoNext = 0;
        item->motLoop = 1;
        if (item->timer > item->wait) {
            item->state = 60;
            item->timer = 0;
        }
        /* fallthrough */
    case 65:
        item->motNoNext = 2;
        item->motLoop = 1;
        if (nearest && nearDist < 80.0f
            && ((item->pos.x >= 0.0f) ? item->pos.x : -item->pos.x) < ((nearest->pos.x >= 0.0f) ? nearest->pos.x : -nearest->pos.x)) {
            item->state = 66;
            item->timer = 0;
            item->wait = frand() % 5 + 5;
            break;
        }
        if (item->pos.x < 0.0f) {
            target = (Vec){ -800.0f, 0.0f, 0.0f };
            heading = -90.0f;
        } else {
            target = (Vec){ 800.0f, 0.0f, 0.0f };
            heading = 90.0f;
        }
        PSVECSubtract(&target, &item->pos, &d);
        d.y = 0.0f;
        mag = PSVECMag(&d);
        if (mag < 30.0f) {
            item->active = 0;
            item->state = 67;
            item->timer = 0;
            break;
        }
        PSVECNormalize(&d, &d);
        PSVECScale(&d, &d, 15.0f);
        PSVECAdd(&item->pos, &d, &pos);
        item->pos = pos;
        break;
    case 66:
        heading = item->rot.y;
        item->motNoNext = 0;
        item->motLoop = 1;
        if (item->timer > item->wait) {
            item->state = 65;
            item->timer = 0;
        }
        break;
    case 70:
        heading = item->rot.y;
        break;
    }
    if (item->hidden) {
        item->motNoNext = 0;
        item->motLoop = 1;
    }
    fn_1_C644(item);
    PSVECSubtract(&pos, &item->pos, &d);
    mag = PSVECMag(&d);
    PSVECScale(&d, &d, 0.1f);
    PSVECAdd(&item->pos, &d, &item->pos);
    item->rot.y = M766ANGWRAP(item->rot.y + 0.1f * M766ANGWRAP(heading - item->rot.y));
    if (item->prevState == 0 && item->state != 0) {
        item->pos = pos;
        item->rot.y = heading;
    }
    mdl = item->mdl;
    if (item->motNo != item->motNoNext && Hu3DMotionShiftIDGet(mdl) < 0) {
        item->motNo = item->motNoNext;
        Hu3DModelAttrReset(mdl, HU3D_MOTATTR_LOOP);
        Hu3DMotionShiftSet(mdl, item->mot[item->motNo], 0.0f, 4.0f, item->motLoop ? HU3D_MOTATTR_LOOP : 0);
    }
    if (item->lamp) {
        item->lamp->pos = item->pos;
        item->lamp->angle = item->angle;
    }
    Hu3DModelPosSetV(mdl, &item->pos);
    Hu3DModelRotSetV(mdl, &item->rot);
    Hu3DModelPosSet(item->mdl2C, item->pos.x, 5.0f, item->pos.z);
    item->prevState = item->state;
    item->timer++;
}
#pragma dont_inline reset

/* Item lamp follow: while the item can roam (state 10/20/30, not hidden), wait for item->go, claim a lamp after
 * 30 frames (motion 6), hold it while go stays set (motion 7), release it, and fall back to motion 2 after 60
 * frames. Hidden or other states release the lamp at once. */
void fn_1_C644(M766ITEM *item)
{
    M766SCENE *scene = item->scene;
    M766GAME *game = scene->game;
    M766PLAYER *player = &game->player[0];
    M766LAMP *lamp;

    if (item->hidden || (item->state != 10 && item->state != 20 && item->state != 30)) {
        if (item->lamp) {
            item->lamp->used = 0;
            item->lamp = NULL;
        }
        item->lampStep = 0;
        item->lampCnt = 0;
        return;
    }
    switch (item->lampStep) {
    case 0:
        if (item->go) {
            item->lampCnt = 0;
            item->lampStep++;
        }
        break;
    case 1:
        item->motNoNext = 6;
        item->motLoop = 1;
        if (item->lampCnt > 30) {
            lamp = fn_1_3130(scene, item);
            if (!lamp) {
                item->lampCnt = 0;
                item->lampStep = 0;
            } else {
                item->lamp = lamp;
                item->lampCnt = 0;
                item->lampStep++;
            }
        }
        break;
    case 2:
        if (!item->lamp) {
            item->lampCnt = 0;
            item->lampStep = 0;
            break;
        }
        item->motNoNext = 7;
        item->motLoop = 1;
        if (!item->go) {
            item->lamp->used = 0;
            item->lampStep++;
            item->lampCnt = 0;
        }
        break;
    case 3:
        if (!item->lamp) {
            item->lampCnt = 0;
            item->lampStep = 0;
            break;
        }
        if (item->lampCnt > 60) {
            item->motNoNext = 2;
            item->motLoop = 1;
            item->lampStep = 0;
            item->lampCnt = 0;
            item->lamp = NULL;
        }
        break;
    }
    item->lampCnt++;
}

void fn_1_C86C(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    HU3D_PARTICLE_DATA *data = particleP->data;

    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Lamp init: a 12 particle beam model from scene->anim, all particles idle. */
void fn_1_C8AC(M766LAMP *lamp, M766SCENE *sceneArg)
{
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    HU3D_MODELID mdl;
    s32 i;
    M766SCENE *scene;
    M766CAM *cam;
    M766GAME *game;

    scene = sceneArg;
    game = scene->game;
    cam = &game->cam;

    memset(lamp, 0, sizeof(M766LAMP));
    lamp->scene = sceneArg;
    lamp->used = 0;
    lamp->busy = 0;
    lamp->visible = 0;
    lamp->shown = 0;
    lamp->mdl = mdl = Hu3DParticleCreate(scene->anim, 12);
    Hu3DModelLayerSet(mdl, 2);
    Hu3DModelCameraSet(mdl, cam->cameraBit);
    Hu3DParticleHookSet(mdl, fn_1_C86C);
    Hu3DParticleBlendModeSet(mdl, 1);
    Hu3DParticleAnimModeSet(mdl, 0);
    particle = Hu3DData[mdl].hookData;
    particle->emitCnt = 0;
    particle->work = NULL;
    particle->count = 1;
    data = particle->data;
    for (i = 0; i < particle->maxCnt; i++) {
        lamp->partTime[i] = 0;
        data->cameraBit = cam->cameraBit;
        data->scale = 0.0f;
        data++;
    }
}

void fn_1_C9F8(M766LAMP *lamp)
{
    memset(lamp, 0, sizeof(M766LAMP));
}

/* Lamp update: while the lamp is used, start a particle every 3 frames; each particle flies 30 frames along the
 * lamp heading (growing, fading from orange to dark), and dies early when it reaches the player. level counts the
 * live particles; while any live, fn_1_CFE0 checks the player against the beam. */
void fn_1_CA28(M766LAMP *lamp)
{
    M766SCENE *scene = lamp->scene;
    M766GAME *game = scene->game;
    M766PLAYER *player = &game->player[0];
    M766STAGE *stage = &game->stage;
    M766CAM *cam = &game->cam;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s32 i;
    s16 level;
    s32 started;
    s16 mdl;
    f32 t;
    f32 dist;
    Vec pos;
    Vec delta;

    lamp->level = 0;
    if (lamp->visible && !lamp->shown) {
        lamp->shown = 1;
    } else if (!lamp->visible && lamp->shown) {
        particle = Hu3DData[lamp->mdl].hookData;
        data = particle->data;
        for (i = 0; i < particle->maxCnt; data++, i++) {
            data->scale = 0.0f;
        }
        lamp->shown = 0;
    }
    if (lamp->shown && !lamp->unk10) {
        if (!lamp->busy) {
            if (lamp->used) {
                lamp->busy = 1;
            } else {
                return;
            }
        }
        mdl = lamp->mdl;
        particle = Hu3DData[mdl].hookData;
        data = particle->data;
        started = 0;
        level = 0;
        for (i = 0; i < particle->maxCnt; data++, i++) {
            if (lamp->partTime[i] != 0) {
                t = lamp->partTime[i] / 30.0f;
                pos.x = lamp->pos.x + (30.0f + 100.0f * t) * sin(M_PI * lamp->angle / 180.0);
                pos.y = 40.0f + lamp->pos.y + 10.0f * ((1.0f - t) * (1.0f - t));
                pos.z = lamp->pos.z + (30.0f + 100.0f * t) * cos(M_PI * lamp->angle / 180.0);
                data->cameraBit = cam->cameraBit;
                data->scale = 20.0f + 60.0f * (t * t) + 10.0f * ((frand() % 10000) / 10000.0f);
                data->color.r = 96.0f + 32.0f * (1.0f - t);
                data->color.g = 64.0f + 64.0f * (1.0f - t);
                data->color.b = 64.0f + 64.0f * (1.0f - t);
                data->color.a = 255;
                data->pos.x = pos.x;
                data->pos.y = pos.y;
                data->pos.z = pos.z;
                pos.y = lamp->pos.y;
                PSVECSubtract(player->pos, &pos, &delta);
                dist = PSVECMag(&delta);
                if (dist < 40.0f) {
                    lamp->partTime[i] = 30;
                    data->color.r = data->color.g = data->color.b = 0;
                    data->scale = 0.0f;
                }
                if (lamp->partTime[i]++ > 30) {
                    lamp->partTime[i] = 0;
                    data->scale = 0.0f;
                }
                level++;
            } else {
                if (lamp->used && !started && lamp->cnt % 3 == 0) {
                    lamp->partTime[i] = 1;
                    started = 1;
                }
                data->scale = 0.0f;
            }
        }
        if (level) {
            fn_1_CFE0(lamp);
        }
        lamp->level = level;
        if (level == 0 && !lamp->used && lamp->busy) {
            lamp->busy = 0;
        }
        lamp->cnt++;
    }
}

/* Beam hit test: a player within 170 units and inside the lamp's 30 degree half-cone is staggered (state 10). */
void fn_1_CFE0(M766LAMP *lamp)
{
    M766SCENE *scene = lamp->scene;
    M766GAME *game = scene->game;
    M766PLAYER *player = &game->player[0];
    Vec delta;
    Vec dir;
    Vec aim;
    f32 dist;
    f32 dot;

    if (player->hit == 0) {
        PSVECSubtract(player->actorPos, &lamp->pos, &delta);
        dist = PSVECMag(&delta);
        if (dist < 170.0f) {
            if (!delta.x && !delta.z) {
                delta.z = 1.0f;
            }
            PSVECNormalize(&delta, &dir);
            aim.x = sin(M_PI * lamp->angle / 180.0);
            aim.y = 0.0f;
            aim.z = cos(M_PI * lamp->angle / 180.0);
            dot = PSVECDotProduct(&dir, &aim);
            if (dot >= cos(M_PI / 6) && player->state == 0 && player->hit == 0) {
                player->unkC = 0;
                player->cnt = 0;
                player->timer = 0;
                player->state = 10;
            }
        }
    }
}

/* Input init: COM flag and level (0 hardest .. 3 easiest) from the player's GwPlayerConf. */
void fn_1_D1A8(M766INPUT *input, M766PLAYER *playerArg)
{
    M766PLAYER *player = playerArg;

    memset(input, 0, sizeof(M766INPUT));
    input->player = playerArg;
    input->iscom = GwPlayerConf[player->no].iscom;
    input->level = (GwPlayerConf[player->no].dif == 3) ? 0
        : (GwPlayerConf[player->no].dif == 2)          ? 1
        : (GwPlayerConf[player->no].dif == 1)          ? 2
                                                       : 3;
}

void fn_1_D29C(M766INPUT *input)
{
    memset(input, 0, sizeof(M766INPUT));
}

/* Uniform random in [0, 1] (frand() is evaluated per use). */
#define M766FRAND() ((frand() % 65535) / 65535.0f)
#define M766ABS(x) (((x) >= 0.0f) ? (x) : -(x))
#define M766CLAMP(x, lo, hi) (((x) > (hi)) ? (hi) : (((x) < (lo)) ? (lo) : (x)))

/* COM brain. Finds the nearest active item (ignoring items that stay open), then by input->state:
 * 0 init, 10 stay outside the nearest item's ring (flee to a corner when an item is close, else wander), 11 stay
 * inside the ring (flee to the centre), 20 press A to open an idle item, 21 hold A while walking into it (moving on
 * once it opens), 22 run to a corner (level 2/3) or the centre. The walk direction is smoothed into the stick. */
void fn_1_D2CC(M766INPUT *input)
{
    M766PLAYER *player = input->player;
    M766GAME *game = player->game;
    M766SCENE *scene = &game->scene;
    M766ITEM *nearest = NULL;
    M766ITEM *item;
    f32 minDist = 99999.99f;
    s32 i;
    Vec d;
    f32 dist;
    f32 itemR;
    f32 playerR;
    f32 itemAngle;
    f32 dirX;
    f32 dirZ;
    f32 playerAngle;
    f32 angle;
    f32 rate;
    s32 go;

    for (i = 0; i < 16; i++) {
        item = &scene->item[i];
        if (item->active && (item->state != 40 || item->prevState != 40)) {
            PSVECSubtract(player->actorPos, &item->pos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (dist < minDist) {
                nearest = item;
                minDist = dist;
            }
        }
    }
    if (!nearest) {
        return;
    }

    d = nearest->pos;
    d.y = 0.0f;
    itemR = PSVECMag(&d);
    itemAngle = 0.0f;
    if (itemR) {
        PSVECNormalize(&d, &d);
        itemAngle = M766ANGWRAPD(180.0 * (atan2(d.x, d.z) / M_PI));
    }
    d = *player->actorPos;
    d.y = 0.0f;
    playerR = PSVECMag(&d);
    if (playerR) {
        PSVECNormalize(&d, &d);
        playerAngle = M766ANGWRAPD(180.0 * (atan2(d.x, d.z) / M_PI));
    }

    input->stickX = 0;
    input->stickY = 0;
    input->btnDown = 0;
    input->btn = 0;
    dirX = dirZ = 0.0f;
    go = 0;

    switch (input->state) {
    case 0:
        lbl_1_bss_18[0] = (u16)frand();
        input->state = 10;
        input->counter = 0;
        break;

    case 10:
        if (itemR > playerR + 10.0f) {
            input->state = 11;
            input->counter = 0;
            input->wander = 0;
            break;
        }
        go = (input->level == 3)   ? ((game->frameMain >= 120) ? 1 : 0)
            : (input->level == 2) ? ((game->frameMain >= 60) ? 1 : 0)
            : (input->level == 1) ? ((game->frameMain >= 30) ? 1 : 0)
                                  : 1;
        if (go && nearest->lampStep == 0 && !nearest->lamp
) {
            input->flee = 0;
            input->wander = 0;
            PSVECSubtract(&nearest->pos, player->actorPos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (M766ABS(dist) >= 40.0f) {
                PSVECNormalize(&d, &d);
                dirX = d.x;
                dirZ = d.z;
            }
            if (dist < 300.0f) {
                input->state = 20;
                input->counter = 0;
            }
            break;
        }
        if (minDist < 250.0f) {
            input->flee = 1;
        }
        else if (minDist > 400.0f) {
            input->flee = 0;
        }
        if (input->flee) {
            input->goal.x = (M766ABS(player->actorPos->x) < 50.0f) ? ((lbl_1_bss_18[0] & 1) ? -550.0f : 550.0f)
                                                                   : ((player->actorPos->x < 0.0f) ? -550.0f : 550.0f);
            input->goal.z = (M766ABS(player->actorPos->z) < 50.0f) ? ((lbl_1_bss_18[0] & 1) ? -550.0f : 550.0f)
                                                                   : ((player->actorPos->z < 0.0f) ? -550.0f : 550.0f);
            PSVECSubtract(&input->goal, player->actorPos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (M766ABS(dist) >= 40.0f) {
                PSVECNormalize(&d, &d);
                dirX = d.x;
                dirZ = d.z;
            }
            input->wander = 0;
            break;
        }
        if (!input->wander) {
            angle = M766ANGWRAP(playerAngle + 180.0f * M766FRAND() - 90.0f);
            dist = 450.0f + 100.0f * M766FRAND();
            input->goal.x = dist * sin(M_PI * angle / 180.0);
            input->goal.z = dist * cos(M_PI * angle / 180.0);
            input->wander = 1;
        }
        PSVECSubtract(&input->goal, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M766ABS(dist) >= 20.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        if (dist < 40.0f) {
            input->wander = 0;
        }
        break;

    case 11:
        if (itemR < playerR - 10.0f) {
            input->state = 10;
            input->counter = 0;
            input->wander = 0;
            break;
        }
        if (nearest->lampStep == 0 && !nearest->lamp
) {
            input->flee = 0;
            input->wander = 0;
            PSVECSubtract(&nearest->pos, player->actorPos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (M766ABS(dist) >= 40.0f) {
                PSVECNormalize(&d, &d);
                dirX = d.x;
                dirZ = d.z;
            }
            if (dist < 300.0f) {
                input->state = 20;
                input->counter = 0;
            }
            break;
        }
        if (minDist < 150.0f) {
            input->flee = 1;
        }
        else if (minDist > 300.0f) {
            input->flee = 0;
        }
        if (input->flee) {
            input->goal = (Vec){ 0.0f, 0.0f, 0.0f };
            PSVECSubtract(&input->goal, player->actorPos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (M766ABS(dist) >= 40.0f) {
                PSVECNormalize(&d, &d);
                dirX = d.x;
                dirZ = d.z;
            }
            input->wander = 0;
            break;
        }
        if (!input->wander) {
            angle = M766ANGWRAP(playerAngle + 180.0f * M766FRAND() - 90.0f);
            dist = itemR - 100.0f - 50.0f * M766FRAND();
            dist = M766CLAMP(dist, 10.0f, 300.0f);
            input->goal.x = dist * sin(M_PI * angle / 180.0);
            input->goal.z = dist * cos(M_PI * angle / 180.0);
            input->wander = 1;
        }
        PSVECSubtract(&input->goal, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M766ABS(dist) >= 20.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        if (dist < 40.0f) {
            input->wander = 0;
        }
        break;

    case 20:
        if (player->mg->mode != 1) {
            input->btnDown |= PAD_BUTTON_A;
            input->btn |= PAD_BUTTON_A;
            break;
        }
        input->state++;
        input->counter = 0;
        break;

    case 21:
        input->btn |= PAD_BUTTON_A;
        if ((nearest->lampStep == 0 && !nearest->lamp
) || input->level == 3 || input->level == 2) {
            PSVECSubtract(&nearest->pos, player->actorPos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (M766ABS(dist) >= 20.0f) {
                PSVECNormalize(&d, &d);
                dirX = d.x;
                dirZ = d.z;
            }
            if (nearest->state == 40 && nearest->prevState != 40) {
                if (input->level == 3) {
                    input->state++;
                    input->counter = 0;
                }
                else if (input->level == 2 && frand() % 1000 > 400) {
                    input->state++;
                    input->counter = 0;
                }
            }
        }
        else {
            input->state++;
            input->counter = 0;
        }
        if (player->mg->mode != 1) {
            input->state = 10;
            input->counter = 0;
            input->flee = 0;
            input->wander = 0;
        }
        break;

    case 22:
        if (input->level == 3 || input->level == 2) {
            input->goal.x = (player->actorPos->x < 0.0f) ? -550.0f : 550.0f;
            input->goal.z = (player->actorPos->z < 0.0f) ? -550.0f : 550.0f;
        }
        else {
            input->goal = (Vec){ 0.0f, 0.0f, 0.0f };
            PSVECSubtract(&input->goal, player->actorPos, &d);
            d.y = 0.0f;
            dist = PSVECMag(&d);
            if (M766ABS(dist) >= 20.0f) {
                PSVECNormalize(&d, &d);
                dirX = d.x;
                dirZ = d.z;
            }
        }
        PSVECSubtract(&input->goal, player->actorPos, &d);
        d.y = 0.0f;
        dist = PSVECMag(&d);
        if (M766ABS(dist) >= 20.0f) {
            PSVECNormalize(&d, &d);
            dirX = d.x;
            dirZ = d.z;
        }
        if (player->mg->mode != 1) {
            input->state = 10;
            input->counter = 0;
            input->flee = 0;
            input->wander = 0;
        }
        break;
    }

    rate = (player->mg->mode != 1) ? 0.1f : 0.2f;
    input->stickFX += rate * (dirX - input->stickFX);
    input->stickFY += rate * (dirZ - input->stickFY);
    input->stickFX = M766CLAMP(input->stickFX, -1.0f, 1.0f);
    input->stickFY = M766CLAMP(input->stickFY, -1.0f, 1.0f);
    input->stickX = (s8)(56.0f * input->stickFX);
    input->stickY = (s8)(56.0f * -input->stickFY);
    input->counter++;
}

void fn_1_ED54(M766COLLIST *list, s16 max)
{
    memset(list, 0, sizeof(M766COLLIST));
    list->set.num = 0;
    list->max = max;
    list->set.entry = HuMemDirectMallocNum(HEAP_SYSTEM, max * sizeof(M766COLENTRY), HU_MEMNUM_OVL);
    memset(list->set.entry, 0, max * sizeof(M766COLENTRY));
}

void fn_1_EDD0(M766COLLIST *list)
{
    if (list->set.entry) {
        HuMemDirectFree(list->set.entry);
        list->set.num = 0;
    }
    memset(list, 0, sizeof(M766COLLIST));
}

void fn_1_EE24(M766COLLIST *list, M766COLHOOK hook)
{
    list->hook = hook;
}

void fn_1_EE2C(M766COLLIST *list)
{
    fn_1_EEDC(list, &list->set, 2, 1, 0);
    list->set.num = 0;
}

void fn_1_EE74(M766COLLIST *list, u16 type, s32 flags, Vec *pos, f32 radius, void *owner)
{
    M766COLENTRY *entry;

    if (list->set.num < list->max) {
        entry = &list->set.entry[list->set.num];
        entry->type = type;
        entry->owner = owner;
        entry->pos = *pos;
        entry->radius = radius;
        entry->flags = flags;
        list->set.num++;
    }
}

/* Broad phase. Under 10 bodies (or axis 3) test every pair and call list->hook on overlaps. Otherwise sweep the
 * set along axis: bodies whose intervals chain together form a group, and each group recurses on the next axis
 * (axis2, then axis3, then 3 = brute force). When a group closes before the last endpoint the split worked, and
 * the remaining axes are picked again from the other two (2 -> 1,0; 1 -> 2,0; 0 -> 2,1). */
void fn_1_EEDC(M766COLLIST *list, M766COLSET *set, u16 axis, u16 axis2, u16 axis3)
{
    s32 j;
    M766COLENTRY *a;
    M766COLENTRY *b;
    M766SWEEPENTRY *sweepEntry;
    Vec delta;
    f32 dist;
    M766SWEEPLIST sweep;
    M766COLSET group;
    u16 open;
    u16 numFlag0;
    u16 numFlag1;
    u16 nextAxis;
    u16 nextAxis2;
    u16 nextAxis3;
    s32 split;
    s32 i;
    M766COLHOOK hook;

    if (set->num < 10 || axis == 3) {
        if (list->hook) {
            for (i = 0; i < set->num; i++) {
                for (j = i + 1; j < set->num; j++) {
                    a = &set->entry[i];
                    b = &set->entry[j];
                    PSVECSubtract(&a->pos, &b->pos, &delta);
                    dist = PSVECMag(&delta);
                    if (dist <= a->radius + b->radius) {
                        hook = list->hook;
                        hook(a, b);
                    }
                }
            }
        }
    } else {
    fn_1_F21C(axis, &sweep, set);
    fn_1_F3D8(&sweep);
    group.num = 0;
    group.entry = HuMemDirectMallocNum(HEAP_SYSTEM, set->num * sizeof(M766COLENTRY), HU_MEMNUM_OVL);
    memset(group.entry, 0, set->num * sizeof(M766COLENTRY));
    open = 0;
    numFlag0 = 0;
    numFlag1 = 0;
    nextAxis = axis2;
    nextAxis2 = axis3;
    nextAxis3 = 3;
    split = 0;
    for (i = 0; i < sweep.num; i++) {
        sweepEntry = &sweep.entry[i];
        if (sweepEntry->end == 0) {
            open++;
            if (group.num < set->num) {
                group.entry[group.num] = *sweepEntry->body;
                group.num++;
            }
            if (sweepEntry->body->flags) {
                numFlag1++;
            } else {
                numFlag0++;
            }
        } else {
            open--;
            if (numFlag0 == 0) {
                group.num--;
            }
            if (sweepEntry->body->flags) {
                numFlag1--;
            } else {
                numFlag0--;
            }
            if (open == 0) {
                if (i < sweep.num - 1) {
                    split = 1;
                }
                if (split) {
                    if (axis == 2) {
                        nextAxis = 1;
                        nextAxis2 = 0;
                    } else if (axis == 1) {
                        nextAxis = 2;
                        nextAxis2 = 0;
                    } else if (axis == 0) {
                        nextAxis = 2;
                        nextAxis2 = 1;
                    }
                }
                if (group.num) {
                    fn_1_EEDC(list, &group, nextAxis, nextAxis2, 3);
                }
                group.num = 0;
            }
        }
    }
    if (group.entry) {
        HuMemDirectFree(group.entry);
        group.num = 0;
    }
    if (sweep.entry) {
        HuMemDirectFree(sweep.entry);
        sweep.num = 0;
    }
    }
}

/* Builds the sweep list for a set: a begin and an end endpoint per body along axis (0 x, 1 y, 2 z). */
void fn_1_F21C(u16 axis, M766SWEEPLIST *out, M766COLSET *set)
{
    u16 i;
    M766COLENTRY *body;
    f32 center;
    f32 radius;

    out->num = set->num * 2;
    out->entry = HuMemDirectMallocNum(HEAP_SYSTEM, out->num * sizeof(M766SWEEPENTRY), HU_MEMNUM_OVL);
    memset(out->entry, 0, out->num * sizeof(M766SWEEPENTRY));
    for (i = 0; i < set->num; i++) {
        body = &set->entry[i];
        radius = body->radius;
        center = (axis == 0) ? body->pos.x : ((axis == 1) ? body->pos.y : body->pos.z);
        out->entry[i * 2].end = 0;
        out->entry[i * 2].val = center - radius;
        out->entry[i * 2].body = body;
        out->entry[i * 2 + 1].end = 1;
        out->entry[i * 2 + 1].val = center + radius;
        out->entry[i * 2 + 1].body = body;
    }
}

void fn_1_F3D8(M766SWEEPLIST *sweep)
{
    fn_1_F41C(sweep->entry, 0, (s16)sweep->num - 1);
}

/* Quicksort of sweep endpoints by val (lo..hi inclusive). */
void fn_1_F41C(M766SWEEPENTRY *entry, s16 lo, s16 hi)
{
    s16 pivot;

    if (lo < hi) {
        pivot = fn_1_F8E4(entry, lo, hi);
        fn_1_F41C(entry, lo, pivot - 1);
        fn_1_F41C(entry, pivot + 1, hi);
    }
}

/* Quicksort partition around entry[hi].val (Hoare-style scan); returns the pivot's final index. */
u16 fn_1_F8E4(M766SWEEPENTRY *entry, s16 lo, s16 hi)
{
    s16 i = lo - 1;
    s16 j = hi;
    f32 pivot = entry[hi].val;
    u16 end;
    f32 val;
    M766COLENTRY *body;

    while (TRUE) {
        while (entry[++i].val < pivot) {
        }
        while (i < --j && pivot < entry[j].val) {
        }
        if (i >= j) {
            break;
        }
        end = entry[i].end;
        val = entry[i].val;
        body = entry[i].body;
        entry[i].end = entry[j].end;
        entry[i].val = entry[j].val;
        entry[i].body = entry[j].body;
        entry[j].end = end;
        entry[j].val = val;
        entry[j].body = body;
    }
    end = entry[i].end;
    val = entry[i].val;
    body = entry[i].body;
    entry[i].end = entry[hi].end;
    entry[i].val = entry[hi].val;
    entry[i].body = entry[hi].body;
    entry[hi].end = end;
    entry[hi].val = val;
    entry[hi].body = body;
    return i;
}

/* Intro setup (INIT): stage motion 0, camera on the far approach (follow mode), the player despawned in front of
 * the arena (pos zero, facing 0) and hidden, items held, shadow over the approach, intro SE 0x6F1 in game->se[2]. */
void fn_1_FB0C(M766GAME *game)
{
    M766STAGE *stage = &game->stage;
    M766SCENE *scene = &game->scene;
    M766CAM *cam = &game->cam;
    M766PLAYER *player = &game->player[0];
    s32 i;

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
    Hu3DMotionTimeSet(scene->mdl4C[0], Hu3DMotionMaxTimeGet(scene->mdl4C[0]));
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
    fn_1_9AE0(player, 0, 0);
    {
        Vec v = { 0.0f, 0.0f, 0.0f };
        Vec *p = &v;

        *player->pos = *p;
    }
    player->rot->y = *player->actorRot = 0.0f;
    Hu3DModelAttrSet(player->mdl, 1);
    for (i = 0; i < 16; i++) {
        scene->item[i].active = 0;
    }
    Hu3DShadowPosSet(&lbl_1_data_490, &lbl_1_data_4A8, &lbl_1_data_49C);
    Hu3DModelShadowSet(stage->mdl54);
    game->step = 0;
    game->cnt = 0;
    if (game->se[2] < 0) {
        game->se[2] = fn_1_5EC(0x6F1);
    }
    lbl_1_bss_24 = -1;
}

/* FADEIN intro cutscene (game->step, game->cnt). 0..2 stage fly-in on the approach (camera shake at 67, follow cam
 * at 140), wipe out; 10..11 wipe in on the arena with the coin popup over item 0 (parked at (50,0,0)); 12..13 item 0
 * opens, the coin shrinks into it; 14 item 0 walks to (900,0,-30) with looping SE lbl_1_bss_24; 15..18 the other 15
 * items enter from (900,0,0) one every 4 frames (state 50); 19 stops the SE; 20..21 player pose, then returns 1.
 * During steps 14..15 the player walks from z 1000 to 600. */
#pragma dont_inline on
s32 fn_1_FDF8(M766GAME *game)
{
    M766STAGE *stage = &game->stage;
    M766SCENE *scene = &game->scene;
    M766CAM *cam = &game->cam;
    M766PLAYER *player = &game->player[0];
    M766ITEM *item = &scene->item[0];
    M766SCENESUB *sub = &scene->sub;
    f32 t;
    f32 scale;
    f32 mag;
    Vec dir;
    Vec target;
    Vec screen;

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
            fn_1_5EC(0x34F);
        } else if (game->cnt == 47) {
            Hu3DMotionSpeedSet(stage->mdl4A, 1.0f);
            fn_1_5EC(0x6DE);
        } else if (game->cnt == 67) {
            fn_1_67D4(cam, 30, 20.0f, 0.95f, 95.0f);
        } else if (game->cnt == 90) {
            fn_1_5EC(0x6E0);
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
            fn_1_5EC(0x34D);
        } else if (game->cnt > 50) {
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
                Vec v = { 0.0f, 310.0f, 330.0f };
                Vec *p = &v;

                cam->pos = cam->posBase = cam->posSm = *p;
            }
            {
                Vec v = { 0.0f, 40.0f, 0.0f };
                Vec *p = &v;

                cam->target = cam->targetBase = cam->targetSm = *p;
            }
            sub->state = 30;
            {
                Vec v = { 0.0f, 0.0f, 0.0f };
                Vec *p = &v;

                sub->pos = *p;
            }
            {
                Vec v = { 90.0f, 225.0f, 0.0f };
                Vec *p = &v;

                sub->rot = *p;
            }
            Hu3DModelAttrReset(sub->mdl, 1);
            scale = 0.25f;
            Hu3DModelScaleSet(sub->mdl, scale, scale, scale);
            item->active = 1;
            {
                Vec v = { 50.0f, 0.0f, 0.0f };
                Vec *p = &v;

                item->pos = *p;
            }
            {
                Vec v = { 0.0f, -45.0f, 0.0f };
                Vec *p = &v;

                item->rot = *p;
            }
            item->state = 70;
            item->hidden = 0;
            Hu3DModelAttrSet(stage->mdl54, 1);
            Hu3DMotionTimeSet(stage->mdlC[0], 0.0f);
            Hu3DShadowPosSet(&lbl_1_data_4B4, &lbl_1_data_4CC, &lbl_1_data_4C0);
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
        if (game->cnt > 20) {
            item->motNoNext = 8;
            item->motLoop = 0;
            Hu3DMotionSpeedSet(stage->mdlD[1], 1.0f);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 13:
        if (game->cnt > 20) {
            t = (game->cnt - 20) / 20.0f;
            t = (t > 1.0f) ? 1.0f : ((t < 0.0f) ? 0.0f : t);
            target = item->pos;
            target.y = 40.0f;
            PSVECSubtract(&target, &sub->pos, &dir);
            PSVECScale(&dir, &dir, 0.1f);
            PSVECAdd(&sub->pos, &dir, &sub->pos);
            scale = 0.25f * (1.0f - t);
            Hu3DModelScaleSet(sub->mdl, scale, scale, scale);
            if (game->cnt == 25) {
                fn_1_5EC(0x6EC);
            } else if (game->cnt == 40) {
                sub->state = 0;
                {
                    Vec v = { 0.0f, 0.0f, 0.0f };
                    Vec *p = &v;

                    sub->pos = *p;
                }
                {
                    Vec v = { 0.0f, 0.0f, 0.0f };
                    Vec *p = &v;

                    sub->rot = *p;
                }
            }
        }
        if (game->cnt > 60) {
            item->motNoNext = 2;
            item->motLoop = 1;
            {
                Vec v = { -10.0f, 0.0f, 10.0f };
                Vec *p = &v;

                lbl_1_data_4D8 = *p;
            }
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

                *player->pos = *player->actorPos = *p;
            }
            player->rot->y = *player->actorRot = 180.0f;
            Hu3DModelAttrReset(player->mdl, 1);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 14:
        if (lbl_1_bss_24 < 0) {
            lbl_1_bss_24 = fn_1_5EC(0x6ED);
        } else {
            Hu3D3Dto2D(&item->pos, cam->cameraBit, &screen);
            {
                Vec v = screen;
                Vec *p = &v;

                fn_1_81C(lbl_1_bss_24, p, 0, 1);
            }
        }
        {
            Vec v = { 900.0f, 0.0f, -30.0f };
            Vec *p = &v;

            target = *p;
        }
        PSVECSubtract(&target, &item->pos, &dir);
        dir.y = 0.0f;
        mag = PSVECMag(&dir);
        if (mag < 50.0f) {
            game->step++;
            game->cnt = 0;
            if (lbl_1_bss_24 >= 0) {
                fn_1_614(lbl_1_bss_24);
                lbl_1_bss_24 = -1;
            }
            fn_1_5EC(0x6EB);
            item->active = 0;
            Hu3DModelAttrSet(stage->mdlD[0], 0x40000004);
            Hu3DModelAttrSet(stage->mdlD[1], 0x40000004);
            break;
        }
        if (mag) {
            PSVECNormalize(&dir, &dir);
        }
        PSVECScale(&dir, &dir, 1.8f);
        PSVECAdd(&lbl_1_data_4D8, &dir, &lbl_1_data_4D8);
        mag = PSVECMag(&lbl_1_data_4D8);
        if (mag > 15.0f) {
            PSVECScale(&lbl_1_data_4D8, &lbl_1_data_4D8, 15.0f / mag);
        }
        PSVECAdd(&item->pos, &lbl_1_data_4D8, &item->pos);
        if (mag) {
            PSVECNormalize(&lbl_1_data_4D8, &dir);
        }
        item->rot.y = M766ANGWRAPD(180.0 * (atan2(dir.x, dir.z) / M_PI));
        break;
    case 15:
        if (game->cnt > 45) {
            Hu3DMotionSpeedSet(stage->mdlD[1], 0.0f);
            Hu3DModelAttrReset(stage->mdlD[1], 0x40000004);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 16:
        Hu3DMotionSpeedSet(stage->mdlD[1], 1.0f);
        fn_1_5EC(0x6EB);
        Hu3DModelAttrSet(stage->mdlC[1], 0x40000004);
        Hu3DMotionSpeedSet(stage->mdlC[1], 0.5f);
        fn_1_5EC(0x6E4);
        lbl_1_bss_20 = 0;
        game->step++;
        game->cnt = 0;
        break;
    case 17:
        if (game->cnt < 30) {
            stage->ofs50 += 10.0f;
            if (game->cnt == 15) {
                Hu3DModelAttrSet(scene->mdl4C[0], 0x40000004);
                Hu3DMotionSpeedSet(scene->mdl4C[0], 1.0f);
            }
        } else if (game->cnt > 30) {
            if (lbl_1_bss_24 < 0) {
                lbl_1_bss_24 = fn_1_5EC(0x6EE);
            }
            game->step++;
            game->cnt = 0;
        }
        break;
    case 18:
        if (game->cnt == 10) {
            fn_1_5EC(0x6F2);
        }
        if (game->cnt % 4 == 0) {
            {
                Vec v = { 900.0f, 0.0f, 0.0f };
                Vec *p = &v;

                scene->item[lbl_1_bss_20].pos = *p;
            }
            scene->item[lbl_1_bss_20].active = 1;
            scene->item[lbl_1_bss_20].state = 50;
            scene->item[lbl_1_bss_20].timer = 0;
            scene->item[lbl_1_bss_20].hidden = 0;
            lbl_1_bss_20++;
            if (lbl_1_bss_20 >= 16) {
                Hu3DModelAttrSet(stage->mdlD[0], 0x40000004);
                Hu3DModelAttrSet(stage->mdlD[1], 0x40000004);
                fn_1_5EC(0x6EB);
                game->step++;
                game->cnt = 0;
            }
        }
        break;
    case 19:
        if (game->cnt == 30) {
            if (lbl_1_bss_24 >= 0) {
                fn_1_614(lbl_1_bss_24);
                lbl_1_bss_24 = -1;
            }
        } else if (game->cnt > 60) {
            Hu3DMotionSpeedSet(stage->mdlD[1], 0.0f);
            Hu3DModelAttrReset(stage->mdlD[0], 0x40000004);
            Hu3DModelAttrReset(stage->mdlD[1], 0x40000004);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 20:
        if (game->cnt > 10) {
            player->motNoNext = 5;
            player->motLoop = 0;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 21:
        if (game->cnt > 45) {
            player->motNoNext = 0;
            player->motLoop = 1;
            Hu3DModelAttrReset(scene->mdl4C[0], 0x40000004);
            Hu3DModelAttrReset(stage->mdlC[1], 0x40000004);
            Hu3DMotionSpeedSet(scene->mdl4C[0], 0.0f);
            Hu3DMotionSpeedSet(stage->mdlC[1], 0.0f);
            game->step = 0;
            game->cnt = 0;
            return 1;
        }
        break;
    }
    if (game->step >= 14 && game->step <= 15) {
        if (player->pos->z > 600.0f) {
            player->motNoNext = 2;
            player->motLoop = 1;
            player->pos->z -= 8.0f;
        } else {
            player->motNoNext = 0;
            player->motLoop = 1;
            player->pos->z = 600.0f;
        }
    }
    game->cnt++;
    return 0;
}
#pragma dont_inline reset

void fn_1_10FF8(M766GAME *game)
{
    M766STAGE *stage = &game->stage;
    M766SCENE *scene = &game->scene;
    M766CAM *cam = &game->cam;

    fn_1_11E30(game);
    game->step = 0;
    game->cnt = 0;
}

s32 fn_1_11050(M766GAME *game)
{
    M766PLAYER *player = &game->player[0];

    if (player->cleared != 0) {
        return fn_1_110A4(game);
    }
    return fn_1_1164C(game);
}

#define M766CLAMP(x, lo, hi) (((x) > (hi)) ? (hi) : (((x) < (lo)) ? (lo) : (x)))

/* Success cutscene (player->cleared): the stage character drops in, lands with a camera shake and a particle burst,
 * then celebrates. Writes mgCoinBonus = 10 and returns 1 when done (m767 fn_1_CFD8). */
s32 fn_1_110A4(M766GAME *game)
{
    M766STAGE *stage = &game->stage;
    M766SCENE *scene = &game->scene;
    M766CAM *cam = &game->cam;
    M766PLAYER *player = &game->player[0];
    f32 t;

    switch (game->step) {
    case 0:
        if (stage->dist >= 1800) {
            game->step++;
            game->cnt = 0;
        }
        break;
    case 1:
        if (player->state >= 43 || game->cnt >= 180) {
            Hu3DMotionSpeedSet(scene->mdl4C[1], 1.0f);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (game->cnt >= 20) {
            Hu3DMotionSpeedSet(stage->mdlC[0], 1.0f);
            fn_1_5EC(0x6E5);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 3:
        if (game->cnt == 30) {
            fn_1_5EC(0x6E6);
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
            game->unkF68 = 1;
            game->step++;
            game->cnt = 0;
        }
        break;
    case 4:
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
    case 5:
        stage->fall -= 0.75f;
        if (stage->pos6C.y >= 500.0f && stage->pos6C.y + stage->fall < 500.0f) {
            Hu3DModelShadowSet(stage->mdl54);
            Hu3DShadowTPLvlSet(0.1f);
        }
        if (stage->pos6C.y < 500.0f) {
            t = (stage->pos6C.y - 200.0f) / 300.0f;
            t = 1.0f - M766CLAMP(t, 0.0f, 1.0f);
            Hu3DShadowTPLvlSet(0.1f + 0.5f * t);
        }
        stage->pos6C.y += stage->fall;
        if (stage->pos6C.y <= 5.0f) {
            stage->pos6C.y = 5.0f;
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[9], 0.0f, 4.0f, 0);
            fn_1_67D4(cam, 30, 20.0f, 0.95f, 95.0f);
            fn_1_12054(cam->cameraBit, &stage->pos6C);
            fn_1_5EC(0x34C);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 6:
        if (game->cnt > 30) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[0], 0.0f, 4.0f, 0x40000001);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 7:
        if (player->motNoNext == 7) {
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[6], 0.0f, 4.0f, 0);
            fn_1_7C4(0x68);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 8:
        if (game->cnt >= 240) {
            s32 no;

            if (game->se[2] >= 0) {
                fn_1_614(game->se[2]);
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

/* Failure cutscene (player->cleared not set: squashed, staggered out or timed out). Every active item walks off
 * stage to the side it stands on (item state 60, stage side doors mdlD opened), the camera frames the player, then
 * once the items are gone (or after 480 frames) the stage character drops onto the player (player state 30, the
 * squash sequence), lands with a shake and a burst and laughs. Writes mgCoinBonus = 0, wipes out and closes the
 * MgSeq itself (m768 fn_1_C140). Returns 1 when done. */
s32 fn_1_1164C(M766GAME *game)
{
    M766STAGE *stage = &game->stage;
    M766SCENE *scene = &game->scene;
    M766CAM *cam = &game->cam;
    M766PLAYER *player = &game->player[0];
    M766ITEM *item;
    f32 t;
    s32 i;
    s16 num;
    s16 left;
    s16 right;

    switch (game->step) {
    case 0: {
        Vec dir;

        left = right = 0;
        for (i = 0; i < 16; i++) {
            item = &scene->item[i];
            if (item->active != 0) {
                if (item->pos.x < 0.0f) {
                    left++;
                } else {
                    right++;
                }
                item->state = 60;
                item->timer = 0;
            }
        }
        if (left != 0) {
            Hu3DMotionSpeedSet(stage->mdlD[0], 1.0f);
        }
        if (right != 0) {
            Hu3DMotionSpeedSet(stage->mdlD[1], 1.0f);
        }
        fn_1_5EC(0x6EB);
        PSVECSubtract(&cam->posBase, &cam->targetBase, &dir);
        PSVECNormalize(&dir, &dir);
        cam->target = *player->pos;
        cam->target.y = 100.0f;
        PSVECScale(&dir, &dir, 800.0f);
        dir.y *= 0.75f;
        PSVECAdd(&cam->target, &dir, &cam->pos);
        cam->follow = 120.0f;
        cam->unk8 = 1;
        game->step++;
        game->cnt = 0;
        break;
    }
    case 1:
        num = 0;
        for (i = 0; i < 16; i++) {
            item = &scene->item[i];
            if (item->active != 0) {
                num++;
            }
        }
        if (num == 0 || game->cnt > 480) {
            Hu3DModelAttrSet(stage->mdlD[0], 0x40000004);
            Hu3DModelAttrSet(stage->mdlD[1], 0x40000004);
            fn_1_5EC(0x6EB);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 2:
        if (game->cnt > 10) {
            Vec v = { 0.0f, 2000.0f, 0.0f };
            Vec *p;

            v.x = player->pos->x;
            v.z = player->pos->z;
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
            player->state = 30;
            player->timer = 0;
            player->cnt = 0;
            player->unkC = 0;
        }
        if (stage->pos6C.y >= 500.0f && stage->pos6C.y + stage->fall < 500.0f) {
            Hu3DModelShadowSet(stage->mdl54);
            Hu3DShadowTPLvlSet(0.1f);
        }
        if (stage->pos6C.y < 500.0f) {
            t = (stage->pos6C.y - 200.0f) / 300.0f;
            t = 1.0f - M766CLAMP(t, 0.0f, 1.0f);
            Hu3DShadowTPLvlSet(0.1f + 0.5f * t);
        }
        stage->pos6C.y += stage->fall;
        if (stage->pos6C.y <= 15.0f) {
            stage->pos6C.y = 15.0f;
            Hu3DMotionShiftSet(stage->mdl54, stage->mot[9], 0.0f, 4.0f, 0);
            fn_1_67D4(cam, 30, 20.0f, 0.95f, 95.0f);
            fn_1_12054(cam->cameraBit, &stage->pos6C);
            fn_1_5EC(0x34C);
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
            fn_1_7C4(0x69);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 6:
        if (game->cnt == 3) {
            fn_1_5EC(0x34D);
        } else if (game->cnt >= 175) {
            WipeCreate(2, 0x89, 60);
            game->step++;
            game->cnt = 0;
        }
        break;
    case 7:
        if (WipeCheckEnd() == 0) {
            s32 no;

            if (game->se[2] >= 0) {
                fn_1_614(game->se[2]);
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
    stage->pos6C.x = M766CLAMP(stage->pos6C.x, -500.0f, 500.0f);
    stage->pos6C.z = M766CLAMP(stage->pos6C.z, -500.0f, 500.0f);
    game->cnt++;
    return 0;
}

/* Pre-win setup (PREWIN): resets the scene step and frame, snaps the camera to the fixed view and shows the player
 * model with the hit blink cleared (m767 fn_1_DD30). */
void fn_1_11E30(M766GAME *game)
{
    M766STAGE *stage = &game->stage;
    M766SCENE *scene = &game->scene;
    M766CAM *cam = &game->cam;
    M766PLAYER *player = &game->player[0];

    scene->state = 0;
    scene->frame = 0;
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
    player->hit = 0;
    Hu3DModelAttrReset(player->mdl, 1);
}

void fn_1_11F70(void)
{
    s32 i;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_28[i] = -1;
    }
    lbl_1_bss_48 = NULL;
}

/* Particle slots free: frees the shared param buffer, all 16 camera slots to -1 (staffdll StaffSlotsFree). */
void fn_1_11FC0(void)
{
    s32 i;

    if (lbl_1_bss_48) {
        HuMemDirectFree(lbl_1_bss_48);
        lbl_1_bss_48 = NULL;
    }
    for (i = 0; i < 16; i++) {
        lbl_1_bss_28[i] = -1;
    }
    lbl_1_bss_48 = NULL;
}

/* Particle burst at pos: an inner ring of 6 (speed 4) and an outer ring of 6 offset by 30 degrees (speed 3.95),
 * all rising at 2 (template lbl_1_data_588, MP5 m507 fn_1_7770). */
void fn_1_12054(s16 cameraBit, Vec *pos)
{
    s16 i;
    f32 scale;

    scale = 4.5f;
    for (i = 0; i < 6; i++) {
        lbl_1_data_588.vel.x = scale * (4.0 * sin(M_PI * (270.0f + 60.0f * i) / 180.0));
        lbl_1_data_588.vel.y = 2.0f;
        lbl_1_data_588.vel.z = scale * (4.0 * cos(M_PI * (270.0f + 60.0f * i) / 180.0));
        fn_1_123BC(cameraBit, pos->x, pos->y, pos->z, 100.0f, &lbl_1_data_588);
    }
    for (i = 0; i < 6; i++) {
        lbl_1_data_588.vel.x = scale * (3.95f * sin(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
        lbl_1_data_588.vel.y = 2.0f;
        lbl_1_data_588.vel.z = scale * (3.95f * cos(M_PI * (270.0f + (30.0f + 60.0f * i)) / 180.0));
        fn_1_123BC(cameraBit, pos->x, pos->y, pos->z, 90.0f, &lbl_1_data_588);
    }
}

/* Spawns one particle from tmpl into each camera in cameraMask that has a particle model (fn_1_12664 creates
 * missing ones first): the first free slot from emitCnt, else from 0. Returns the last slot used, -1 if none or
 * when a camera has no model (staffdll fn_1_3960). */
s16 fn_1_123BC(s16 cameraMask, f32 x, f32 y, f32 z, f32 scale, M766EFFPARAM *tmpl)
{
    s16 cam;
    s16 bit;
    s16 spawned;

    fn_1_12664();
    spawned = -1;
    for (cam = 0, bit = 1; cam < 16; cam++, bit <<= 1) {
        HU3D_PARTICLE_DATA *p;
        HU3D_PARTICLE *particle;
        s16 i;
        HU3D_MODEL *modelP;
        M766EFFPARAM *work;
        s16 model;

        if ((bit & cameraMask) == 0) {
            continue;
        }
        if (Hu3DCamera[cam].fov == -1.0f) {
            continue;
        }
        model = lbl_1_bss_28[cam];
        if (model == -1) {
            return -1;
        }
        modelP = &Hu3DData[model];
        particle = (HU3D_PARTICLE *)modelP->hookData;
        work = (M766EFFPARAM *)particle->work;
        for (p = &particle->data[particle->emitCnt], i = particle->emitCnt; i < particle->maxCnt; i++, p++) {
            if (!p->scale) {
                break;
            }
        }
        if (i >= particle->maxCnt) {
            for (p = particle->data, i = 0; i < particle->maxCnt; i++, p++) {
                if (!p->scale) {
                    break;
                }
            }
        }
        if (i == particle->maxCnt) {
            continue;
        }
        work[i] = *tmpl;
        p->cameraBit = cameraMask;
        p->pos.x = x;
        p->pos.y = y;
        p->pos.z = z;
        p->vel = tmpl->vel;
        p->color = tmpl->colorBegin;
        p->scaleBase = scale;
        p->scale = scale;
        p->time = 0;
        p->parManId = -1;
        particle->emitCnt = i;
        spawned = i;
    }
    return spawned;
}

/* Creates the particle model (150 particles, 0x900030, hook fn_1_12AF8) for every camera with a set fov and no
 * slot yet, reusing the animation of an existing slot (staffdll fn_1_3C08). */
void fn_1_12664(void)
{
    void *animFile;
    ANIMDATA *anim;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s16 i;
    s16 j;

    anim = NULL;
    for (i = 0; i < 16; i++) {
        if (Hu3DCamera[i].fov == -1.0f) {
            continue;
        }
        if (lbl_1_bss_28[i] != -1) {
            particle = (HU3D_PARTICLE *)Hu3DData[lbl_1_bss_28[i]].hookData;
            if (particle->anim) {
                anim = particle->anim;
            }
            continue;
        }
        if (!anim) {
            animFile = HuDataSelHeapReadNum(0x900030, 0x10000000, 2);
            anim = HuSprAnimRead(animFile);
        }
        lbl_1_bss_28[i] = Hu3DParticleCreate(anim, 150);
        Hu3DModelLayerSet(lbl_1_bss_28[i], 1);
        Hu3DParticleHookSet(lbl_1_bss_28[i], fn_1_12AF8);
        Hu3DModelCameraSet(lbl_1_bss_28[i], (u16)(1 << i));
        if (!lbl_1_bss_48) {
            lbl_1_bss_48 = HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M766EFFPARAM), HU_MEMNUM_OVL);
        }
        Hu3DParticleBlendModeSet(lbl_1_bss_28[i], 0);
        particle = (HU3D_PARTICLE *)Hu3DData[lbl_1_bss_28[i]].hookData;
        particle->emitCnt = 0;
        particle->work = lbl_1_bss_48;
        particle->count = 1;
        for (data = particle->data, j = 0; j < particle->maxCnt; j++, data++) {
            data->scale = 0.0f;
        }
    }
}

/* Particle set at init: same as fn_1_12664 but never reuses an animation (staffdll fn_1_3E74). */
void fn_1_128D0(void)
{
    void *animFile;
    ANIMDATA *anim;
    HU3D_PARTICLE *particle;
    HU3D_PARTICLE_DATA *data;
    s16 i;
    s16 j;

    anim = NULL;
    for (i = 0; i < 16; i++) {
        if (Hu3DCamera[i].fov == -1.0f) {
            continue;
        }
        if (lbl_1_bss_28[i] != -1) {
            continue;
        }
        if (!anim) {
            animFile = HuDataSelHeapReadNum(0x900030, 0x10000000, 2);
            anim = HuSprAnimRead(animFile);
        }
        lbl_1_bss_28[i] = Hu3DParticleCreate(anim, 150);
        Hu3DModelLayerSet(lbl_1_bss_28[i], 1);
        Hu3DParticleHookSet(lbl_1_bss_28[i], fn_1_12AF8);
        Hu3DModelCameraSet(lbl_1_bss_28[i], (u16)(1 << i));
        if (!lbl_1_bss_48) {
            lbl_1_bss_48 = HuMemDirectMallocNum(HEAP_SYSTEM, 150 * sizeof(M766EFFPARAM), HU_MEMNUM_OVL);
        }
        Hu3DParticleBlendModeSet(lbl_1_bss_28[i], 0);
        particle = (HU3D_PARTICLE *)Hu3DData[lbl_1_bss_28[i]].hookData;
        particle->emitCnt = 0;
        particle->work = lbl_1_bss_48;
        particle->count = 1;
        for (data = particle->data, j = 0; j < particle->maxCnt; j++, data++) {
            data->scale = 0.0f;
        }
    }
}

/* Particle hook: velocity decay, gravity, colour fade toward colorEnd, alpha step (dies under 1), optional flicker,
 * scale step (dies at 0.01) (staffdll StaffParticleHook). */
void fn_1_12AF8(HU3D_MODEL *modelP, HU3D_PARTICLE *particle, Mtx mtx)
{
    M766EFFPARAM *param = particle->work;
    HU3D_PARTICLE_DATA *particleDataP;
    s16 color;
    s16 i;

    if (particle->count == 0) {
        for (particleDataP = &particle->data[0], i = 0; i < particle->maxCnt; i++, particleDataP++) {
            particleDataP->scale = 0;
        }
    }
    for (particleDataP = &particle->data[0], i = 0; i < particle->maxCnt; i++, particleDataP++) {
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
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}
