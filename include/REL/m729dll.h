#ifndef M729DLL_H
#define M729DLL_H

#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/flag.h"
#include "game/frand.h"
#include "game/mic.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"

/* Names and fields are guesses from use. */

extern s32 fontcolor;
extern u8 HuPadTrigL[4];
extern void print8(s16 x, s16 y, f32 scale, const char *fmt, ...);
extern void omVibrate(s16 padNo, s16 a, s16 b, s16 c);

typedef struct M729Player_s M729PLAYER;

/* Stick source of a player (also used by the COM brain library at the end of the file). */
typedef struct M729ComEntry_s {
    /* 0x00 */ u16 type;
    /* 0x02 */ u16 pad02;
    /* 0x04 */ f32 from;
    /* 0x08 */ f32 to;
    /* 0x0C */ f32 unk0C;
    /* 0x10 */ f32 unk10;
} M729COMENTRY; /* size 0x14 */

/* Stick source of a player and COM brain (also used by the COM library at the end of the file). */
typedef struct M729Com_s {
    /* 0x000 */ s32 iscom;
    /* 0x004 */ s32 dif;
    /* 0x008 */ M729PLAYER *player;
    /* 0x00C */ s32 stkX;
    /* 0x010 */ s32 stkY;
    /* 0x014 */ s32 unk14;
    /* 0x018 */ s32 unk18;
    /* 0x01C */ s32 btnDown;
    /* 0x020 */ s32 btn;
    /* 0x024 */ s32 unk24;
    /* 0x028 */ s32 count;
    /* 0x02C */ M729COMENTRY entry[16];
    /* 0x16C */ s32 unk16C;
    /* 0x170 */ s32 req;
    /* 0x174 */ s32 timer;
    /* 0x178 */ s32 phase;
    /* 0x17C */ f32 ang;
    /* 0x180 */ s32 moving;
    /* 0x184 */ s32 unk184;
    /* 0x188 */ s32 unk188;
    /* 0x18C */ s32 wait;
    /* 0x190 */ s32 unk190;
    /* 0x194 */ s32 unk194;
    /* 0x198 */ f32 unk198;
    /* 0x19C */ Vec target;
} M729COM; /* size 0x1A8 */

typedef struct M729Game_s M729GAME;
typedef struct M729Mob_s M729MOB;

#define M729_ATTR_MOT_LOOP 0x40000001
#define M729_ATTR_MOT_PAUSE 0x40000002

/* Per-player work (game + 0xA4, stride 0x50). Player 0 is the solo player, 1 to 3 are the team. */
struct M729Player_s {
    /* 0x00 */ MGPLAYER *mg;
    /* 0x04 */ s16 no;
    /* 0x06 */ s16 charNo;
    /* 0x08 */ s32 padNo;
    /* 0x0C */ s16 mdl;
    /* 0x0E */ s16 pad0E;
    /* 0x10 */ s16 *motions;
    /* 0x14 */ s32 cmd; /* solo player: last voice command */
    /* 0x18 */ s32 state; /* 0 normal, 1 hit, 2 fell off */
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ Vec knockFrom;
    /* 0x30 */ Vec knockTo;
    /* 0x3C */ f32 gravity; /* saved actor gravity */
    /* 0x40 */ f32 vy;
    /* 0x44 */ f32 finishRot;
    /* 0x48 */ s32 caught;
    /* 0x4C */ M729COM *com;
};

/* Spinner in the middle of the arena (game + 0x894). */
typedef struct M729Spin_s {
    /* 0x00 */ s16 mdl[4];
    /* 0x08 */ s16 state;
    /* 0x0A */ s16 mdlA;
    /* 0x0C */ s16 *motA;
    /* 0x10 */ s16 mdlB;
    /* 0x12 */ s16 mdlLink;
    /* 0x14 */ s32 flip;
    /* 0x18 */ f32 angle;
    /* 0x1C */ s32 timer;
    /* 0x20 */ f32 speed;
    /* 0x24 */ s32 unk24;
    /* 0x28 */ MGACTOR *actor;
} M729SPIN; /* size 0x2C */

/* Chaser (game + 0x8C0, two of them). */
struct M729Mob_s {
    /* 0x00 */ MGACTOR *actor;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ s16 no;
    /* 0x0A */ s16 state;
    /* 0x0C */ s16 mdl;
    /* 0x0E */ s16 pad0E;
    /* 0x10 */ s16 *motions;
    /* 0x14 */ s16 mdlAttack;
    /* 0x16 */ s16 pad16;
    /* 0x18 */ s32 hits;
    /* 0x1C */ Vec from;
    /* 0x28 */ Vec to;
    /* 0x34 */ Vec pos;
    /* 0x40 */ f32 rotY;
    /* 0x44 */ Vec vel;
    /* 0x50 */ s32 timer;
    /* 0x54 */ s16 particle;
    /* 0x56 */ s16 pad56;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 wait;
}; /* size 0x60 */

/* Swinging object (game + 0x980, two of them). */
typedef struct M729Obj_s {
    /* 0x00 */ MGACTOR *actor;
    /* 0x04 */ MGACTOR *actor2;
    /* 0x08 */ ANIMDATA *anim;
    /* 0x0C */ s16 no;
    /* 0x0E */ s16 state;
    /* 0x10 */ s16 mdlA;
    /* 0x12 */ s16 mdlB;
    /* 0x14 */ s16 mdlC;
    /* 0x16 */ s16 mdlD[2];
    /* 0x1A */ s16 pad1A;
    /* 0x1C */ s16 *motions;
    /* 0x20 */ s32 dir;
    /* 0x24 */ f32 baseRot;
    /* 0x28 */ f32 swing;
    /* 0x2C */ f32 swingVel;
    /* 0x30 */ Vec pos;
    /* 0x3C */ s32 timer;
    /* 0x40 */ Vec vel;
    /* 0x4C */ Vec fallPos;
    /* 0x58 */ s16 particle;
    /* 0x5A */ s16 pad5A;
    /* 0x5C */ s32 unk5C;
} M729OBJ; /* size 0x60 */

/* Mode step state (game + 0xA48). */
typedef struct M729Seq_s {
    /* 0x00 */ s32 step;
    /* 0x04 */ s32 timer;
    /* 0x08 */ f32 rot[3];
    /* 0x14 */ s16 saved[3];
    /* 0x1A */ s16 pad1A;
    /* 0x1C */ s32 teamWon; /* 0 when the solo player wins (all team players caught) */
} M729SEQ; /* size 0x20 */

struct M729Game_s {
    /* 0x000 */ HUPROCESS *objman;
    /* 0x004 */ s16 light[2];
    /* 0x008 */ s32 pad008;
    /* 0x00C */ Vec lightPos;
    /* 0x018 */ Vec lightDir;
    /* 0x024 */ GXColor lightCol;
    /* 0x028 */ OMCAMERAVIEW cam;
    /* 0x044 */ s16 mdl[14];
    /* 0x060 */ s16 motions[4][6];
    /* 0x090 */ s16 jointMotion[8];
    /* 0x0A0 */ s16 colMdl[2];
    /* 0x0A4 */ M729PLAYER playerData[4];
    /* 0x1E4 */ M729PLAYER *solo;
    /* 0x1E8 */ M729PLAYER *team[3];
    /* 0x1F4 */ M729COM com[4];
    /* 0x894 */ M729SPIN spin;
    /* 0x8C0 */ M729MOB mob[2];
    /* 0x980 */ M729OBJ obj[2];
    /* 0xA40 */ s32 mcHandle;
    /* 0xA44 */ s16 mcContext;
    /* 0xA46 */ s16 padA46;
    /* 0xA48 */ M729SEQ seq;
}; /* size 0xA68 */

/* Particle internals (see Hu3DParticle). */
typedef struct M729Spark_s {
    /* 0x00 */ s16 on;
    /* 0x02 */ s16 decay;
    /* 0x04 */ u8 pad04[4];
    /* 0x08 */ Vec vel;
    /* 0x14 */ u8 pad14[0x28 - 0x14];
    /* 0x28 */ f32 f28;
    /* 0x2C */ f32 size;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ f32 f34;
    /* 0x38 */ Vec accel;
    /* 0x44 */ GXColor col;
} M729SPARK; /* size 0x48 */

typedef struct M729ParticleObj_s {
    /* 0x00 */ s16 on;
    /* 0x02 */ s16 age;
    /* 0x04 */ u8 unk4[0x1C - 0x4];
    /* 0x1C */ void *user;
    /* 0x20 */ u8 unk20[0x30 - 0x20];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M729SPARK *sparks;
} M729PARTICLEOBJ;

extern f32 fn_1_8684(s32 a, s32 b);
extern f32 fn_1_882C(s32 a, s32 b);
extern f32 fn_1_878C(s32 a, s32 b);
extern Vec fn_1_88EC(f32 t, Vec *a, Vec *b);
extern void fn_1_3C34(M729GAME *game);
extern void fn_1_902C(M729GAME *game);
extern void fn_1_2398(M729GAME *game);
extern void fn_1_61F8(M729GAME *game);
extern void fn_1_73F4(M729GAME *game);
extern void fn_1_7824(M729GAME *game);
extern void fn_1_1124(M729GAME *game);
extern void fn_1_19C8(M729GAME *game);
extern void fn_1_1560(M729GAME *game);
extern void fn_1_1C54(M729GAME *game);
extern void fn_1_6B00(M729GAME *game);
extern void fn_1_2B10(M729GAME *game);
extern void fn_1_4884(M729GAME *game);
extern void fn_1_184C(M729GAME *game);
extern void fn_1_18C8(M729GAME *game);
extern void fn_1_193C(M729GAME *game);
extern void fn_1_1980(M729GAME *game);
extern void fn_1_1EE8(M729GAME *game);
extern void fn_1_2074(M729GAME *game);
extern void fn_1_3B54(M729GAME *game);
extern void fn_1_4BE4(M729GAME *game);
extern void fn_1_5EE8(M729GAME *game);
extern void fn_1_2E18(M729GAME *game, s16 no);
extern void fn_1_5C14(M729GAME *game, s16 no);
extern void fn_1_3160(M729GAME *game, M729MOB *mob);
extern void fn_1_37D4(M729GAME *game, M729MOB *mob);
extern int fn_1_37CC(void);
extern int fn_1_5DF8(void);
extern int fn_1_5A30(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
extern s32 fn_1_8E88(s32 se, s16 model, s16 cam);
extern void fn_1_5E00(M729GAME *game, s16 no);
extern s32 fn_1_6FE8(M729GAME *game, s32 cmd);
extern void fn_1_9328(M729GAME *game, M729COM *com);
extern void fn_1_9370(M729GAME *game);
extern void fn_1_C36C(M729GAME *game, M729COM *com);
extern void fn_1_CA34(M729GAME *game, M729COM *com);
extern void fn_1_D4F4(M729GAME *game, M729COM *com);
extern void fn_1_DB1C(M729GAME *game, M729COM *com);
extern void fn_1_DC44(M729GAME *game, M729COM *com);
extern void fn_1_9C58(M729GAME *game, M729COM *com);
extern void fn_1_96BC(M729COM *com);
extern void fn_1_9918(M729COM *com);
extern void fn_1_A5DC(M729GAME *game, M729COM *com);
extern void fn_1_9CC4(M729COM *com, f32 center, f32 half, s16 kind);
extern s32 fn_1_BDA8(M729COM *com, u16 mask);
extern s32 fn_1_C140(f32 a, f32 b, f32 c);
extern void fn_1_9E34(M729GAME *game, M729COM *com);
extern void fn_1_A900(M729GAME *game, M729COM *com);
extern void fn_1_B468(M729GAME *game, M729COM *com);
extern void fn_1_735C(M729GAME *game);
extern s32 fn_1_760C(M729GAME *game, M729PLAYER *p, s16 no);
extern void fn_1_76F4(M729GAME *game, M729PLAYER *p);
extern s32 fn_1_4DC0(M729GAME *game);
extern s32 fn_1_1FB8(M729GAME *game);
extern s32 fn_1_2F88(M729GAME *game);
extern s32 fn_1_603C(M729GAME *game, s16 no);
extern int fn_1_74C8(COL_NARROW_PARAM *a, COL_NARROW_PARAM *b);
extern s16 fn_1_2EA4(M729GAME *game);
extern void fn_1_2924(void);
extern void fn_1_C3F8(M729GAME *game, M729COM *com);
extern void fn_1_77A8(M729GAME *game, M729PLAYER *p);
extern void fn_1_4EAC(M729GAME *game, s16 no);
extern void fn_1_56F8(M729GAME *game, s16 no);
extern void fn_1_5B20(M729GAME *game, s16 no);
extern void fn_1_5CF8(M729GAME *game, s16 no);
extern void fn_1_5FA8(M729GAME *game, s16 no);
extern void fn_1_60C4(M729GAME *game, s16 no);
extern void fn_1_4C24(M729GAME *game, s16 no);
extern void fn_1_3A40(M729GAME *game, M729MOB *mob);
extern void fn_1_3118(M729GAME *game, M729MOB *mob);
extern void fn_1_38A8(M729GAME *game, M729MOB *mob);
extern void fn_1_324C(M729GAME *game, M729MOB *mob);
extern void fn_1_4434(M729GAME *game, s16 no);
extern void fn_1_5398(M729GAME *game, s16 no);
extern void fn_1_427C(M729GAME *game, s16 no);
extern void fn_1_51E0(M729GAME *game, s16 no);
extern void fn_1_4720(void *model, M729PARTICLEOBJ *obj);
extern void fn_1_5628(void *model, M729PARTICLEOBJ *obj);
extern void fn_1_2CDC(M729GAME *game, s16 no);
extern void fn_1_1794(MCResponse_s *resp);

extern void fn_1_D8(s16 mode, s16 frame);
extern void fn_1_16C(s16 mode, s16 frame);
extern void fn_1_854(s16 mode, s16 frame);
extern void fn_1_8D8(s16 mode, s16 frame);
extern void fn_1_9D4(s16 mode, s16 frame);
extern void fn_1_B28(s16 mode, s16 frame);
extern void fn_1_DE4(s16 mode, s16 frame);
extern void fn_1_1098(s16 mode, s16 frame);
extern void fn_1_10D8(s16 mode, s16 frame);

extern f32 fn_1_98C0(f32 ang);

#endif
