#ifndef REL_M786DLL_H
#define REL_M786DLL_H

#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"

/*
 * m786: 4 player cooperative game. Each player stops a spinning block (faces 1 to 10); the sum of the four faces is
 * added to the height of a tower (0 to 100). Two enemies and twelve other actors (stride 0x68) move around.
 * Everything lives in one work struct (lbl_1_bss_20). Field names are guesses from use.
 */

#define M786_ATTR_MOT_PAUSE 0x40000002
#define M786_ATTR_MOT_LOOP 0x40000001

extern void omVibrate(s16 padNo, s16 a, s16 b, s16 c);
extern s32 fontcolor;
extern u8 HuPadTrigL[4];
extern u8 HuPadTrigR[4];
extern s16 print8(s16 x, s16 y, f32 scale, const char *fmt, ...);

/* One of the four dice blocks (size 0x54), one per player. */
typedef struct M786Box_s {
    /* 0x00 */ s32 no;
    /* 0x04 */ s16 faces[10]; /* models of faces 1 to 10 */
    /* 0x18 */ s16 mdl;
    /* 0x1A */ s16 pad1A;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec home;
    /* 0x34 */ Vec scale;
    /* 0x40 */ s32 state; /* 0 off, 1 stopped, 2 spinning, 3 stopping bounce */
    /* 0x44 */ s32 timer;
    /* 0x48 */ s32 face; /* shown face, 1 to 10 */
    /* 0x4C */ s32 prevFace;
    /* 0x50 */ s32 se;
} M786BOX; /* size 0x54 */

/* The tower. */
typedef struct M786Stage_s {
    /* 0x00 */ s16 mdl[10];
    /* 0x14 */ s16 mdl14;
    /* 0x16 */ s16 mdl16;
    /* 0x18 */ s16 mdl18;
    /* 0x1A */ s16 mdl1A;
    /* 0x1C */ s16 mdl1C;
    /* 0x1E */ s16 pad1E;
    /* 0x20 */ s32 busy;
    /* 0x24 */ s32 progress; /* 0 to 100 */
    /* 0x28 */ f32 height;
    /* 0x2C */ f32 targetHeight;
    /* 0x30 */ s32 phase;
    /* 0x34 */ s32 add;
    /* 0x38 */ f32 remain;
    /* 0x3C */ f32 speed;
    /* 0x40 */ f32 minSpeed;
    /* 0x44 */ f32 t;
    /* 0x48 */ s32 shake;
    /* 0x4C */ f32 camX;
    /* 0x50 */ f32 camY;
    /* 0x54 */ Vec corner[4];
    /* 0x84 */ s16 sprGrp;
    /* 0x86 */ s16 spr[2];
    /* 0x8A */ s16 spr2;
    /* 0x8C */ s32 barMove;
    /* 0x90 */ s32 barTimer;
    /* 0x94 */ f32 barFrom;
    /* 0x98 */ f32 barTo;
    /* 0x9C */ s32 se;
} M786STAGE; /* size 0xA0 */

/* Main character. */
typedef struct M786Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 no;
    /* 0x06 */ s16 charNo;
    /* 0x08 */ s32 padNo;
    /* 0x0C */ s16 mdl;
    /* 0x0E */ s16 padE;
    /* 0x10 */ s16 *motions;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 clear;
    /* 0x1C */ s32 fail;
    /* 0x20 */ s32 hitState;
    /* 0x24 */ u32 hitMask; /* bit per actor no that hit the player */
    /* 0x28 */ s32 hitKind;
    /* 0x2C */ s32 hitTimer;
    /* 0x30 */ Vec hitPos;
    /* 0x3C */ Vec hitVel;
    /* 0x48 */ Vec rot;
} M786PLAYER; /* size 0x54 */

/* Particle object internals (Hu3DData[model] +0x120). */
typedef struct M786Spark_s {
    /* 0x00 */ s16 on;
    /* 0x02 */ s16 age;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ Vec vel;
    /* 0x14 */ u8 pad14[0x2C - 0x14];
    /* 0x2C */ f32 size;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ f32 unk34;
    /* 0x38 */ Vec accel;
    /* 0x44 */ GXColor col;
} M786SPARK; /* size 0x48 */

typedef struct M786ParticleObj_s {
    /* 0x00 */ s16 on;
    /* 0x02 */ s16 age;
    /* 0x04 */ u8 unk4[0x1C - 0x4];
    /* 0x1C */ void *user;
    /* 0x20 */ u8 unk20[0x30 - 0x20];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M786SPARK *sparks;
} M786PARTICLEOBJ;

/* One of the two chasers (size 0x11C). */
typedef struct M786Enemy_s {
    /* 0x00 */ s16 pad0;
    /* 0x02 */ s16 mdl;
    /* 0x04 */ s16 mdl4;
    /* 0x06 */ s16 mdls[3];
    /* 0x0C */ s16 particle;
    /* 0x0E */ s16 pad0E;
    /* 0x10 */ s16 *motions;
    /* 0x14 */ s32 state;
    /* 0x18 */ s32 sub;
    /* 0x1C */ f32 angle;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec pos2;
    /* 0x38 */ Vec p38;
    /* 0x44 */ Vec p44;
    /* 0x50 */ Vec pos3;
    /* 0x5C */ Vec rot;
    /* 0x68 */ Vec rot2;
    /* 0x74 */ Vec target;
    /* 0x80 */ u8 unk80[0x8C - 0x80];
    /* 0x8C */ Vec fwd; /* unit vector the chaser faces */
    /* 0x98 */ f32 speed;
    /* 0x9C */ s32 unk9C;
    /* 0xA0 */ s32 unkA0;
    /* 0xA4 */ Vec posA4;
    /* 0xB0 */ Vec velB0;
    /* 0xBC */ s32 bob;
    /* 0xC0 */ s32 arg0;
    /* 0xC4 */ s32 arg1;
    /* 0xC8 */ s32 arg2;
    /* 0xCC */ s32 arg3;
    /* 0xD0 */ s32 unkD0;
    /* 0xD4 */ s32 unkD4;
    /* 0xD8 */ s32 unkD8;
    /* 0xDC */ s32 unkDC;
    /* 0xE0 */ s32 unkE0;
    /* 0xE4 */ s32 unkE4;
    /* 0xE8 */ s32 unkE8;
    /* 0xEC */ s32 unkEC;
    /* 0xF0 */ struct M786Actor_s *tgtActor;
    /* 0xF4 */ s32 aiTarget;
    /* 0xF8 */ s32 aiNext;
    /* 0xFC */ s32 dir;
    /* 0x100 */ f32 f100;
    /* 0x104 */ s32 unk104;
    /* 0x108 */ s32 flag108;
    /* 0x10C */ s32 unk10C;
    /* 0x110 */ s32 unk110;
    /* 0x114 */ f32 unk114;
    /* 0x118 */ u8 unk118[4];
} M786ENEMY; /* size 0x11C */

/* One of the twelve other actors (size 0x68). Thrown by a chaser: shell (state 1), or beam (state 2, 3). */
typedef struct M786Actor_s {
    /* 0x00 */ s16 no;
    /* 0x02 */ s16 mdls[3]; /* mdls[2] is the effect model of state 1 */
    /* 0x08 */ s16 enemyNo; /* chaser that owns it */
    /* 0x0A */ s16 pad0A;
    /* 0x0C */ s32 state;
    /* 0x10 */ s32 sub;
    /* 0x14 */ u32 flags;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
    /* 0x30 */ Vec vel;
    /* 0x3C */ Vec acc;
    /* 0x48 */ s32 timer;
    /* 0x4C */ Vec boxLo;
    /* 0x58 */ Vec boxHi;
    /* 0x64 */ s32 se;
} M786ACTOR; /* size 0x68 */

/* Effect slot (14 of them at 0xC8). */
typedef struct M786Slot_s {
    /* 0x0 */ s16 id;
    /* 0x2 */ s16 mdl;
    /* 0x4 */ s16 mdl2;
    /* 0x6 */ s16 particle;
} M786SLOT;

/* Chaser director at 0xEE8: picks the next order for the chasers (mode) and runs the entrance of the second chaser. */
typedef struct M786Tally_s {
    /* 0x00 */ s32 mode; /* 0 pick, 1 wait for idle, 2 to 7 orders (BD00), 4 order (C230) */
    /* 0x04 */ s32 step;
    /* 0x08 */ s32 frame;
    /* 0x0C */ s32 left; /* chasers still busy */
    /* 0x10 */ s32 down; /* chasers hidden */
    /* 0x14 */ s32 timer; /* frames to wait before the next pick */
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 run2; /* consecutive picks of mode 2 */
    /* 0x20 */ s32 run3; /* consecutive picks of mode 3 */
    /* 0x24 */ s32 intro; /* chaser entrance running */
    /* 0x28 */ s32 introNo; /* chaser that enters */
    /* 0x2C */ s32 introStep;
} M786TALLY; /* size 0x30 */

/* Per slot data of the seq at 0x80 + 0x88 * i (slots 1 to 6: flying creature, landing burst and chaser sparks). */
typedef struct M786Elem_s {
    /* 0x00 */ s32 state; /* 0 free, 1 flying in */
    /* 0x04 */ s32 no;
    /* 0x08 */ s32 phase;
    /* 0x0C */ s16 mdl; /* flying creature */
    /* 0x0E */ s16 mdl2; /* landing burst, shown at pos78 */
    /* 0x10 */ s16 mdl3; /* sparks near the first chaser */
    /* 0x12 */ s16 particle;
    /* 0x14 */ Vec pos;
    /* 0x20 */ Vec rot;
    /* 0x2C */ s32 timer;
    /* 0x30 */ f32 scale;
    /* 0x34 */ Vec from;
    /* 0x40 */ Vec to;
    /* 0x4C */ f32 rotSpeed;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 step54;
    /* 0x58 */ f32 offX;
    /* 0x5C */ f32 offY;
    /* 0x60 */ u8 unk60[4];
    /* 0x64 */ Vec base;
    /* 0x70 */ s32 unk70;
    /* 0x74 */ s32 step74;
    /* 0x78 */ Vec pos78;
    /* 0x84 */ s32 se;
} M786ELEM; /* size 0x88 */

/* Mode state shared by the finish/win modes (at 0xAA8). */
typedef struct M786Seq_s {
    /* 0x00 */ s32 pad0;
    /* 0x04 */ s32 step;
    /* 0x08 */ s32 timer;
    /* 0x0C */ s32 count;
    /* 0x10 */ s32 count2;
    /* 0x14 */ u8 unk14[4];
    /* 0x18 */ Vec eyeA; /* intro camera: eye start, end, current; target start, end, current */
    /* 0x24 */ Vec eyeB;
    /* 0x30 */ Vec eye;
    /* 0x3C */ Vec tgtA;
    /* 0x48 */ Vec tgtB;
    /* 0x54 */ Vec tgt;
    /* 0x60 */ Vec vec60;
    /* 0x6C */ Vec vec6C;
    /* 0x78 */ s16 mdl78;
    /* 0x7A */ s16 mdl7A;
    /* 0x7C */ s16 mdl7C;
    /* 0x7E */ s16 pad7E;
    /* 0x80 */ M786ELEM elem[7];
    /* 0x438 */ s32 flag438;
    /* 0x43C */ s32 pad43C;
} M786SEQ; /* size 0x440 */

/* One aim request of the COM brain (size 0x14): masks the button script may use at angle ang. */
typedef struct M786QEnt_s {
    /* 0x00 */ u16 mask;
    /* 0x02 */ u8 b2;
    /* 0x03 */ u8 b3;
    /* 0x04 */ f32 ang;
    /* 0x08 */ f32 dist;
    /* 0x0C */ f32 lo; /* arc start */
    /* 0x10 */ f32 hi; /* arc end */
} M786QENT; /* size 0x14 */

/* Stick source of the player, set by the COM brain (at 0xF18). */
typedef struct M786Com_s {
    /* 0x00 */ s32 iscom;
    /* 0x04 */ M786PLAYER *player;
    /* 0x08 */ s32 stkX;
    /* 0x0C */ s32 stkY;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 btnDown;
    /* 0x1C */ s32 btn;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 timer;
    /* 0x30 */ s32 phase;
    /* 0x34 */ f32 ang;
    /* 0x38 */ s32 moving;
    /* 0x3C */ M786QENT queue[32]; /* aim queue, see fn_1_17104 */
    /* 0x2BC */ s32 queueNum;
    /* 0x2C0 */ s32 mode; /* 0 or 2 at init, 1 while a chaser attacks */
    /* 0x2C4 */ s32 step;
    /* 0x2C8 */ s32 wait;
    /* 0x2CC */ Vec wander; /* point around the player the COM runs to */
    /* 0x2D8 */ s32 prevMoving; /* moving of the last frame */
    /* 0x2DC */ s32 moveFrames; /* frames the stick has been held */
    /* 0x2E0 */ s32 restart; /* frames left of the restart pulse after the stick stopped */
    /* 0x2E4 */ s32 unk2E4;
    /* 0x2E8 */ u8 unk2E8[0x2F0 - 0x2E8];
} M786COM; /* size 0x2F0 */

typedef struct M786Game_s {
    /* 0x000 */ HUPROCESS *objman;
    /* 0x004 */ s16 light;
    /* 0x006 */ s16 pad6;
    /* 0x008 */ Vec lightPos;
    /* 0x014 */ Vec lightDir;
    /* 0x020 */ GXColor lightCol;
    /* 0x024 */ OMCAMERAVIEW cam;
    /* 0x040 */ s16 models[45];
    /* 0x09A */ s16 jmot[9];
    /* 0x0AC */ s16 playerMot[9];
    /* 0x0BE */ s16 bgModels[5];
    /* 0x0C8 */ M786SLOT slots[14];
    /* 0x138 */ ANIMDATA *anim[2];
    /* 0x140 */ s32 firstRound; /* GwSystem play counter was 0 */
    /* 0x144 */ s32 round;
    /* 0x148 */ s32 won;
    /* 0x14C */ M786PLAYER player;
    /* 0x1A0 */ M786ENEMY enemies[2];
    /* 0x3D8 */ M786ACTOR actors[12];
    /* 0x8B8 */ M786BOX box[4];
    /* 0xA08 */ M786STAGE stage;
    /* 0xAA8 */ M786SEQ seq;
    /* 0xEE8 */ M786TALLY tally;
    /* 0xF18 */ M786COM com;
} M786GAME;

extern f32 fn_1_11750(s32 a, s32 b);
extern f32 fn_1_11858(s32 a, s32 b);
extern f32 fn_1_117A8(s32 a, s32 b);
extern f32 fn_1_118F8(s32 a, s32 b);
extern Vec fn_1_119B8(f32 t, Vec *a, Vec *b);
extern s32 fn_1_12110(s32 se, s16 model, s16 cam);
extern void fn_1_12588(M786GAME *game);
extern void fn_1_E750(M786GAME *game);
extern void fn_1_E7C8(M786GAME *game, s16 frame);
extern void fn_1_D13C(M786GAME *game, s16 frame);
extern void fn_1_E2E4(M786SEQ *seq);
extern void fn_1_E33C(M786GAME *game, s16 frame);
extern void fn_1_FCE4(M786GAME *game, s16 frame);
extern void fn_1_B4C8(M786GAME *game);
extern void fn_1_B5B0(M786GAME *game);
extern s32 fn_1_B85C(M786GAME *game, M786TALLY *tally);
extern void fn_1_B9A0(M786GAME *game, M786TALLY *tally);
extern void fn_1_BD00(M786GAME *game, M786TALLY *tally);
extern void fn_1_C230(M786GAME *game, M786TALLY *tally);
extern void fn_1_CA08(M786GAME *game);
extern void fn_1_CD1C(M786GAME *game);
extern void fn_1_C594(M786GAME *game);
extern void fn_1_7E3C(M786GAME *game);
extern void fn_1_52E8(M786GAME *game, Vec *v);
extern void fn_1_B7C4(M786GAME *game, M786TALLY *tally);
extern void fn_1_36A8(M786GAME *game);
extern s32 fn_1_82B8(M786GAME *game, M786ENEMY *enemy);
extern struct M786Actor_s *fn_1_8F5C(M786GAME *game, M786ENEMY *enemy);
extern s32 fn_1_9DF0(M786GAME *game, M786ENEMY *enemy);
extern void fn_1_886C(M786GAME *game, M786ACTOR *actor);
extern M786ACTOR *fn_1_8094(M786GAME *game, s32 kind);
extern u32 fn_1_8BC8(M786GAME *game, M786ACTOR *actor);
extern u32 fn_1_9104(M786GAME *game, M786ACTOR *actor);
extern f32 fn_1_10DD4(f32 ang);
extern void fn_1_12358(s32 se, s16 model, s16 cam);
extern void fn_1_81D8(M786GAME *game, M786ACTOR *actor);
extern u32 fn_1_A8F0(M786GAME *game, M786ACTOR *actor);
extern void fn_1_AE74(M786GAME *game, M786ACTOR *actor);
extern void fn_1_B0FC(M786SLOT *slot);
extern void fn_1_B168(M786SLOT *slot);
extern void fn_1_9A40(M786GAME *game, M786ACTOR *actor);
extern void fn_1_A33C(M786GAME *game, M786ACTOR *actor);
extern void fn_1_3430(M786GAME *game, M786BOX *box);
extern void fn_1_579C(M786GAME *game, M786ENEMY *enemy, s32 arg);
extern void fn_1_6690(M786GAME *game);
extern void fn_1_AF24(M786GAME *game);
extern void fn_1_8234(M786GAME *game);
extern void fn_1_5C54(M786GAME *game);
extern void fn_1_1F04(M786GAME *game);
extern void fn_1_317C(M786GAME *game);
extern void fn_1_257C(M786GAME *game);
extern void fn_1_2D38(M786GAME *game);
extern void fn_1_B20(M786GAME *game);
extern void fn_1_1154(M786GAME *game);
extern void fn_1_102C(M786GAME *game);
extern void fn_1_12C4(M786GAME *game);
extern void fn_1_1530(M786GAME *game);
extern void fn_1_2880(M786GAME *game);

extern void fn_1_E48(M786GAME *game, Vec *eye, Vec *target);
extern void fn_1_1A4C(M786STAGE *stage, f32 h);
extern void fn_1_1D8C(M786GAME *game, M786STAGE *stage, s32 n);
extern void fn_1_1FD0(M786GAME *game, M786STAGE *stage);
extern void fn_1_24EC(M786GAME *game, s32 n);
extern void fn_1_2B1C(M786GAME *game, M786BOX *box, s32 n);
extern s32 fn_1_2BCC(M786GAME *game);
extern s32 fn_1_2C20(M786GAME *game);
extern void fn_1_2DD4(M786GAME *game, M786BOX *box);
extern void fn_1_2FDC(M786GAME *game, M786BOX *box);

extern s32 fn_1_9840(Vec a, Vec b, Vec c, f32 r);
extern void fn_1_3BB0(M786GAME *game, M786ENEMY *enemy);
extern void fn_1_5C8C(M786GAME *game, M786ENEMY *enemy);
extern void fn_1_7884(M786GAME *game, M786ENEMY *enemy);
extern void fn_1_3DB4(M786ENEMY *enemy);
extern void fn_1_4204(M786GAME *game);
extern void fn_1_425C(M786GAME *game, M786ENEMY *enemy);
extern void fn_1_4A50(M786GAME *game, M786ENEMY *enemy);
extern void fn_1_7CD8(void *model, M786PARTICLEOBJ *obj);
extern void fn_1_B1A0(void *model, M786PARTICLEOBJ *obj);
extern s16 fn_1_AFD4(M786GAME *game);
extern void fn_1_17C2C(M786GAME *game, M786COM *com);
extern void fn_1_17D18(M786GAME *game, M786COM *com);
extern void fn_1_FFA4(M786SEQ *seq);
extern void fn_1_FEF0(u8 *obj);
extern void fn_1_10324(M786GAME *game);
extern void fn_1_10944(M786GAME *game, M786ELEM *elem);
extern void fn_1_10A70(M786ELEM *elem);
extern void fn_1_10AA0(void *model, M786PARTICLEOBJ *obj);
extern void fn_1_108DC(M786SEQ *seq);
extern void fn_1_60DC(M786GAME *game, M786ENEMY *enemy);
extern void fn_1_633C(M786GAME *game, M786ENEMY *enemy);
extern void fn_1_5F20(M786GAME *game, M786ENEMY *enemy);
extern s32 fn_1_1038C(M786GAME *game);
extern f32 fn_1_12CE8(f32 ang);
extern void fn_1_C830(M786GAME *game, M786ACTOR *actor);

static inline void VecCopyTo(Vec *dst, Vec *src)
{
    Vec *p = src;

    *dst = *p;
}

#endif
