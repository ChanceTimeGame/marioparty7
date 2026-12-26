#ifndef _REL_M763DLL_H
#define _REL_M763DLL_H

#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"

#define M763_WORK_SIZE 0xAD4

/* COM brain of a player, 0x50 bytes (set up by fn_1_4B34, cleared by fn_1_4C24). */
typedef struct M763Com_s {
    /* 0x00 */ struct M763Player_s *player;
    /* 0x04 */ s32 iscom;
    /* 0x08 */ s16 level;       /* 0 = hardest .. 3 = easiest, from the CPU difficulty */
    /* 0x0A */ s16 unk0A;       /* route step: switch of fn_1_4C54 (0..60), 10 at the start */
    /* 0x0C */ s16 unk0C;       /* sub-state inside the current route step (fn_1_5540..fn_1_8D74) */
    /* 0x0E */ u8 unk0E[0x02];
    /* 0x10 */ s32 unk10;       /* cleared each time unk0A advances */
    /* 0x14 */ s32 unk14;       /* frame counter of the sub-state */
    /* 0x18 */ f32 unk18;       /* player x relative to stage camX, set each frame by fn_1_4C54 */
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ f32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ Vec target;      /* point the COM runs toward */
    /* 0x34 */ s16 unk34;
    /* 0x36 */ u8 unk36[0x02];
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ s32 stkX;        /* pad output, passed to MgPlayerPadSet by fn_1_2F5C */
    /* 0x44 */ s32 stkY;
    /* 0x48 */ s32 btn;         /* held buttons (MgPlayerPadSet last arg) */
    /* 0x4C */ s32 btnDown;     /* pressed this frame */
} M763Com; /* size 0x50 */

/* Player actor, 0xD0 bytes; M763Work holds four of them at 0x28. Offsets for the fields used so
 * far match the twin player layout of m765dll; the rest is raw until a job needs it. Some
 * functions see it as a generic slot (M763Slot). */
typedef struct M763Player_s {
    /* 0x00 */ struct M763Work_s *game;
    /* 0x04 */ s16 state;       /* fn_1_2F5C: 0 run, 10 fell (fn_1_4510), 20 stunned (fn_1_49FC -> fn_1_4644),
                                 * 30 caught by a trap (fn_1_D5B8 -> fn_1_3AB0), 40 squashed by a prop
                                 * (fn_1_F284 -> fn_1_3D24, back to 0), 50/51 out, 60 goal, 70 result pose */
    /* 0x06 */ s16 mode;        /* sub-step of state, cleared on each state change */
    /* 0x08 */ s32 unk08;       /* frames in the current state */
    /* 0x0C */ s32 unk0C;
    /* 0x10 */ MGPLAYER *mg;
    /* 0x14 */ s16 no;          /* player index (GwPlayerConf) */
    /* 0x16 */ u8 unk16[0x02];
    /* 0x18 */ s32 charNo;
    /* 0x1C */ s16 mdl;         /* Hu3D model id */
    /* 0x1E */ s16 mot[12];     /* motion ids, indexed by motNo */
    /* 0x36 */ u8 unk36[0x02];
    /* 0x38 */ Vec *pos;        /* position vector of the model */
    /* 0x3C */ Vec *rot;        /* rotation vector of the model */
    /* 0x40 */ u8 unk40[0x04];
    /* 0x44 */ s16 motNo;       /* current index into mot */
    /* 0x46 */ s16 motNoNext;   /* index to play next */
    /* 0x48 */ s32 unk48;       /* set to 1 on despawn */
    /* 0x4C */ f32 velY;
    /* 0x50 */ s32 spawned;     /* spawn flag, copied from the spawn argument */
    /* 0x54 */ Vec *actorPos;   /* &mg->actor->pos */
    /* 0x58 */ f32 *actorRot;   /* &mg->actor->rotY */
    /* 0x5C */ struct M763Player_s *near; /* nearest other player (COM avoidance) */
    /* 0x60 */ f32 nearDist;   /* distance to near */
    /* 0x64 */ s32 hit;         /* set when the player is out (fail paths of fn_1_3AB0..fn_1_4644) */
    /* 0x68 */ s32 goal;        /* 1 once actor x >= 16500 on the ground (fn_1_2F5C); winners get 10 coins */
    /* 0x6C */ s32 unk6C;
    /* 0x70 */ u8 unk70[0x08];
    /* 0x78 */ s16 gridX;       /* track grid column, (x - 8062.5) / 187.5, set by fn_1_6E00 */
    /* 0x7A */ s16 gridZ;       /* track grid row, (z + 400) / 160 */
    /* 0x7C */ s16 mdlSub;      /* extra per-character model */
    /* 0x7E */ u8 unk7E[0x02];
    /* 0x80 */ M763Com com;
} M763Player; /* size 0xD0 */

typedef M763Player M763Slot;

/* Camera work, embedded in M763Work at 0x9E4. Offsets follow the shake fields used by fn_1_9D3C and
 * the chase fields used by fn_1_99FC. */
typedef struct M763Cam_s {
    /* 0x00 */ struct M763Work_s *game; /* owning work area */
    /* 0x04 */ s32 cameraBit;
    /* 0x08 */ s16 mode;        /* 0 follows posBase, 1 constant-speed chase */
    /* 0x0A */ u8 unk0A[0x02];
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec target;
    /* 0x24 */ Vec posBase;
    /* 0x30 */ Vec targetBase;
    /* 0x3C */ Vec posSm;       /* smoothed pos */
    /* 0x48 */ Vec targetSm;    /* smoothed target */
    /* 0x54 */ Vec shakePos;    /* shake offset, x/y/z by shakeType */
    /* 0x60 */ Vec shakeTarget; /* shake target, same axes */
    /* 0x6C */ Vec up;
    /* 0x78 */ f32 follow;      /* follow factor */
    /* 0x7C */ f32 unk7C;
    /* 0x80 */ f32 unk80;
    /* 0x84 */ s32 unk84;
    /* 0x88 */ s32 unk88;
    /* 0x8C */ u16 shakeType;   /* 0 x, 1 y, 2 z, 3 all */
    /* 0x8E */ u8 unk8E[0x02];
    /* 0x90 */ s32 shakeTime;   /* frames left; the reset path does not clear it */
    /* 0x94 */ Vec shakeAmp;    /* x amplitude, y decay, z phase step */
    /* 0xA0 */ f32 shakePhase;  /* degrees */
} M763Cam;


/* One 0x30-byte hazard thrown by M763Obj (array of 9 at 0x254). fn_1_CB50 claims a free entry
 * (busy 0) for a lane; fn_1_DB90 runs it (0 init, 1 grow, 2 roll toward +x, 3 hide) and fn_1_E040
 * puts a player it touches into state 30. */
typedef struct M763Req_s {
    /* 0x00 */ struct M763Obj_s *owner;
    /* 0x04 */ s16 state;       /* cleared on claim */
    /* 0x06 */ u8 unk06[0x02];
    /* 0x08 */ s32 frame;       /* frames in the current state, cleared on claim */
    /* 0x0C */ s32 busy;        /* 0 free, 1 claimed; fn_1_DB90 clears it when done */
    /* 0x10 */ s16 mdlA;        /* scaled to 0.8 * grow */
    /* 0x12 */ s16 mdlB;        /* shadow-like model, scaled 0.6 * grow, drawn at y = 1 */
    /* 0x14 */ s16 lane;        /* row of lbl_1_data_53C (z -315, 0, 315), set on claim */
    /* 0x16 */ u8 unk16[0x02];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec rot;
} M763Req; /* size 0x30 */

struct M763Obj_s;
struct M763Stage_s;

/* One 0xB0-byte sub-object; M763Obj holds three of them at 0x44. */
typedef struct M763Sub_s {
    /* 0x00 */ struct M763Obj_s *owner;
    /* 0x04 */ s32 frame;
    /* 0x08 */ s32 unk08;       /* pause countdown set by fn_1_BB0C */
    /* 0x0C */ s32 unk0C;       /* emit countdown set by fn_1_BB0C */
    /* 0x10 */ s32 active;      /* emits new particles while set */
    /* 0x14 */ s32 running;     /* particles alive or emitting */
    /* 0x18 */ s32 enable;
    /* 0x1C */ s32 visible;     /* follows enable; clearing hides every particle */
    /* 0x20 */ s16 mdl;         /* particle model */
    /* 0x22 */ u8 unk22[0x02];
    /* 0x24 */ Vec pos;         /* emitter position */
    /* 0x30 */ f32 sway;        /* start angle for new particles */
    /* 0x34 */ s16 slot[20];    /* age per particle, 0 = free */
    /* 0x5C */ f32 phase[20];   /* angle per particle, degrees */
    /* 0xAC */ s32 se;          /* loop SE, -1 when stopped */
} M763Sub; /* size 0xB0 */

/* 0x41C-byte object torn down by fn_1_BA5C. fn_1_CB50 and fn_1_D5B8 take it as raw bytes. */
typedef struct M763Obj_s {
    /* 0x000 */ struct M763Stage_s *stage;
    /* 0x004 */ u8 unk004[0x04];
    /* 0x008 */ s32 time;
    /* 0x00C */ s16 mdl0C;
    /* 0x00E */ u8 unk00E[0x02];
    /* 0x010 */ s16 mdl10;
    /* 0x012 */ s16 mdl12;
    /* 0x014 */ s16 mdl14;
    /* 0x016 */ u8 unk016[0x02];
    /* 0x018 */ f32 unk18;
    /* 0x01C */ f32 unk1C;
    /* 0x020 */ f32 unk20;
    /* 0x024 */ Vec pos;         /* thrower position; hazards spawn at pos.x + lane x + 50 */
    /* 0x030 */ f32 unk30;       /* set to -80 when a hazard lands (recoil) */
    /* 0x034 */ f32 unk34;
    /* 0x038 */ s32 unk38;
    /* 0x03C */ s32 unk3C;
    /* 0x040 */ ANIMDATA *anim;  /* particle sprite animation */
    /* 0x044 */ M763Sub sub[3];
    /* 0x254 */ M763Req req[9];
    /* 0x404 */ s32 wait;        /* random countdown set by fn_1_BB0C */
    /* 0x408 */ s16 hold;        /* counts live particles of the subs */
    /* 0x40A */ s16 reqNum;      /* busy entries of req, recounted each frame by fn_1_BB0C */
    /* 0x40C */ s16 light;
    /* 0x40E */ u8 unk40E[0x02];
    /* 0x410 */ f32 dark;        /* 0..1, dims the light and ambient color */
    /* 0x414 */ s32 unk414;
    /* 0x418 */ s32 unk418;     /* -1 after init */
} M763Obj; /* size 0x41C */

/* One 0x28-byte decoration of M763Stage (two models). */
typedef struct M763Deco_s {
    /* 0x00 */ struct M763Stage_s *stage;
    /* 0x04 */ s16 state;       /* fn_1_E608: 0 spawn, 10 scroll, 20 done */
    /* 0x06 */ u8 unk06[0x02];
    /* 0x08 */ s32 time;
    /* 0x0C */ s16 mdlA;
    /* 0x0E */ s16 mdlB;
    /* 0x10 */ Vec pos;
    /* 0x1C */ s32 active;
    /* 0x20 */ f32 speed;       /* x units per frame */
    /* 0x24 */ s32 se;          /* loop SE, -1 when stopped */
} M763Deco; /* size 0x28 */

/* One 0x24-byte animated prop of M763Stage (two models, three motions). */
typedef struct M763Prop_s {
    /* 0x00 */ struct M763Stage_s *stage;
    /* 0x04 */ s16 idx;         /* row of lbl_1_data_560 */
    /* 0x06 */ s16 state;       /* fn_1_EDDC; 20 = dropping (fn_1_F284 tests it) */
    /* 0x08 */ s32 time;
    /* 0x0C */ s16 wait;        /* random delay before the next drop */
    /* 0x0E */ s16 mdlA;
    /* 0x10 */ s16 mot[3];
    /* 0x16 */ s16 mdlB;
    /* 0x18 */ Vec pos;
} M763Prop; /* size 0x24 */

/* Stage data, embedded in M763Work at 0x368, torn down by fn_1_2250. */
typedef struct M763Stage_s {
    /* 0x00 */ struct M763Work_s *game;
    /* 0x04 */ s16 phase;
    /* 0x06 */ u8 unk06[0x02];
    /* 0x08 */ s32 phaseTime;
    /* 0x0C */ s16 unk0C;
    /* 0x0E */ u8 unk0E[0x02];
    /* 0x10 */ f32 camX;        /* camera x offset added in fn_1_99FC mode 0 */
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 unk16[0x02];
    /* 0x18 */ f32 decoX;       /* camX at which the next decoration is released */
    /* 0x1C */ s16 mdlA[16];
    /* 0x3C */ s16 mdlB[16];
    /* 0x5C */ M763Prop prop[6];
    /* 0x134 */ M763Deco deco[5];
    /* 0x1FC */ M763Obj obj;
    /* 0x618 */ s32 unk618[3];   /* -1 after init */
} M763Stage; /* size 0x624 */

/* One 0x48-byte element of the list that fn_1_D5B8 tests a slot against. Only the position is named. */
typedef struct M763Hit_s {
    /* 0x00 */ u8 unk00[0x38];
    /* 0x38 */ Vec pos;
    /* 0x44 */ u8 unk44[0x04];
} M763Hit; /* size 0x48 */

/* Scene models, embedded in M763Work at 0x98C. */
typedef struct M763Scene_s {
    /* 0x00 */ struct M763Work_s *game;
    /* 0x04 */ s16 mdlBg;       /* placed at stage camX, turned by rotY */
    /* 0x06 */ s16 mdlA[16];
    /* 0x26 */ s16 mdlB[8];
    /* 0x36 */ s16 mdl;
    /* 0x38 */ s16 mot[7];
    /* 0x46 */ s16 mdlC[3];
    /* 0x4C */ s16 mdlD[2];
    /* 0x50 */ f32 rotY;        /* degrees, one turn per 240000 units of camX */
    /* 0x54 */ f32 bgY;
} M763Scene; /* size 0x58 */

/* Main work area: allocated in the MgSeq init phase (fn_1_E8, HuMemDirectMallocNum 0xAD4 bytes,
 * zeroed), pointer in lbl_1_bss_0, freed in the close phase (fn_1_180). Only fields the foundation
 * pass could confirm are named; the rest are raw offsets. */
typedef struct M763Work_s {
    /* 0x00 */ HUPROCESS *process;
    /* 0x04 */ u8 unk04[0x04];
    /* 0x08 */ s16 stage;       /* phase/stage counter: 3 set in fn_1_2D0, 4 in fn_1_390, 8 in fn_1_5A4 (fadeOut) */
    /* 0x0A */ u8 unk0A[0x02];
    /* 0x0C */ s32 unk0C;       /* 0 after init */
    /* 0x10 */ s16 step;        /* sub-step of the current phase */
    /* 0x12 */ u8 unk12[0x02];
    /* 0x14 */ s32 cnt;         /* frames in the current step */
    /* 0x18 */ s32 gmes;        /* GMes id, -1 when none */
    /* 0x1C */ s32 bgm;         /* stream id, -1 when stopped */
    /* 0x20 */ s32 se;          /* stream id, -1 when stopped */
    /* 0x24 */ s16 light;
    /* 0x26 */ u8 unk26[0x02];
    /* 0x28 */ M763Player player[4];
    /* 0x368 */ M763Stage stageInfo;
    /* 0x98C */ M763Scene scene;
    /* 0x9E4 */ M763Cam cam;
    /* 0xA88 */ s32 hold;        /* 1 while the finish phase runs */
    /* 0xA8C */ s16 colMdl[27]; /* model id per collision mesh */
    /* 0xAC2 */ u8 unkAC2[0x04];
    /* 0xAC6 */ s16 colNum;
    /* 0xAC8 */ s32 frame;
    /* 0xACC */ ANIMDATA *anim;  /* fade sprite */
    /* 0xAD0 */ s16 sprGrp;
    /* 0xAD2 */ u8 unkAD2[M763_WORK_SIZE - 0xAD2];
} M763Work;

/* Particle parameters, 0x38 bytes per particle (same layout as the m768dll effect parameters). */
typedef struct M763EffParam_s {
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
} M763EffParam; /* size 0x38 */

#endif
