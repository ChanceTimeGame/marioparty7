
#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/mgscore.h"
#include "game/gamemes.h"
#include "game/object.h"
#include "game/sprite.h"

/*
 * m774: single-player race. The human player (racer 0) races one CPU racer along +Z.
 * The first racer whose Z reaches 10450 wins (fn_1_798). The result is lbl_1_bss_1E8[racer]
 * (-1 = no win, else the racer's value from lbl_1_bss_1C8). If racer 0 won, fn_1_BDC adds 10
 * to GwPlayer[0].mgCoinBonus unless flag 0x10010 is set. MgSeqWinSet is never used.
 */

extern void *memset(void *dst, int val, u32 n);
extern u32 frand(void);
extern void Hu3DLayerHookSet(s16 layer, void (*func)(s16 layer));
extern void Hu3DFogSet(f32 start, f32 end, u8 r, u8 g, u8 b);
extern void Hu3DModelKill(s16 model);
extern void omOutViewMulti(OMOBJ *obj);
extern void omCameraViewSetMulti(s16 mask, OMCAMERAVIEW *view);
extern void CharModelKill(s16 charNo);
extern void WipeColorSet(u8 r, u8 g, u8 b);
extern void Hu3D2Dto3D(Vec *src, s16 cameraBit, Vec *dst);
extern void HuAudFXFadeOut(int seNo, s32 speed);
extern void Hu3DShadowColSet(u8 r, u8 g, u8 b);
extern s16 Hu3DMotionCreate(void *data);
extern s16 Hu3DModelCameraCreate(s16 motion, u16 mask);
extern void Hu3DCameraMotionStart(s16 model, u16 mask);
extern void CharMotionDataClose(s16 charNo);
extern s16 CharMotionShiftIDGet(s16 charNo);
extern void CharModelAttrSet(s16 charNo, u32 attr);
extern void CharModelVoiceVolSet(s16 charNo, s16 vol);
extern f32 CharModelHeightGet(s16 charNo);
extern s8 HuPadStkX[4];
extern s8 HuPadStkY[4];
extern Vec CenterM[16];
extern Vec CRotM[16];
extern f32 CZoomM[16];

/* Light object work (bss_4A4). */
typedef struct M774Light_s {
    /* 0x00 */ s16 light;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec target;
    /* 0x20 */ Vec dir;
    /* 0x2C */ GXColor color;
} M774LIGHT; /* size 0x30 */

/* One entry of the fog table passed to fn_1_217C, terminated by layer == -1. */
typedef struct M774Fog_s {
    /* 0x00 */ s32 layer;
    /* 0x04 */ s32 cam;
    /* 0x08 */ s32 type;
    /* 0x0C */ f32 start;
    /* 0x10 */ f32 end;
    /* 0x14 */ GXColor color;
} M774FOG; /* size 0x18 */

/* Fog object work (bss_4A0). */
typedef struct M774FogWork_s {
    /* 0x00 */ M774FOG *table;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ f32 scale;
} M774FOGWORK; /* size 0xC */

/* Per camera state, 0xB8 bytes each. */
typedef struct M774Cam_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 motion;
    /* 0x08 */ s32 model;
    /* 0x0C */ OMCAMERAVIEW view;
    /* 0x28 */ OMCAMERAVIEW viewEnd;
    /* 0x44 */ Vec eye;
    /* 0x50 */ Vec up;
    /* 0x5C */ Vec target;
    /* 0x68 */ f32 fov;
    /* 0x6C */ f32 near;
    /* 0x70 */ f32 far;
    /* 0x74 */ f32 aspect;
    /* 0x78 */ f32 viewport[4];
    /* 0x88 */ f32 scissor[4];
    /* 0x98 */ s32 state;
    /* 0x9C */ s32 timer;
    /* 0xA0 */ f32 unkA0;
    /* 0xA4 */ u8 unkA4[0xB8 - 0xA4];
} M774CAM; /* size 0xB8 */

/* Light color followed by a fog table (see fn_1_217C). */
typedef struct M774Setup_s {
    /* 0x00 */ GXColor color;
    /* 0x04 */ M774FOG fog;
    /* 0x1C */ s32 end;
    /* 0x20 */ s32 pad[5];
} M774SETUP; /* size 0x34 */

/* Collision body registered with fn_1_10F84; first member of every actor work. */
typedef struct M774Body_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind; /* 0 dynamic body, 0xA/0xB ring/wall */
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ OMOBJ *ignore; /* owner object this body does not collide with */
    /* 0x1C */ void *update;
    /* 0x20 */ s32 status; /* set to 1 when something hit this body this frame */
    /* 0x24 */ void *hit;
    /* 0x28 */ Vec *pos;
    /* 0x2C */ Vec *vel;
    /* 0x30 */ Vec lastPos;
    /* 0x3C */ Vec unk3C;
    /* 0x48 */ f32 radius;
    /* 0x4C */ f32 unk4C;
    /* 0x50 */ f32 height;
    /* 0x54 */ f32 unk54;
} M774BODY; /* size 0x58 */

/* Per character tuning, copied from lbl_1_data_1DC. */
typedef struct M774Params_s {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 height;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s32 motIdle;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 motWin;
    /* 0x30 */ s32 motLose;
    /* 0x34 */ f32 unk34;
} M774PARAMS; /* size 0x38 */

/* Per character tuning copied from lbl_1_data_26C-style tables, 0x50 bytes. */
/* Ride radius and height offsets for the lose and get-up motions, per character. */
typedef struct M770HitOfs_s {
    /* 0x00 */ f32 loseRadius;
    /* 0x04 */ f32 loseHeight;
    /* 0x08 */ f32 getUpRadius;
    /* 0x0C */ f32 getUpHeight;
} M770HITOFS;

typedef struct M770Params_s {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 height;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s32 motIdle;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ f32 unk24;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 motWin;
    /* 0x30 */ s32 motLose;
    /* 0x34 */ s32 motGetUp;
    /* 0x38 */ s32 motResultWin;  /* motion shown when the race result is a win */
    /* 0x3C */ s32 motResultLose; /* motion shown when the race result is a loss */
    /* 0x40 */ M770HITOFS hitOfs;
} M770PARAMS; /* size 0x50 */

/* Racer work (player or COM), shares its first 0x58 bytes with the collision body. Layout is only partly known. */
typedef struct M770Racer_s {
    /* 0x000 */ M774BODY body;
    /* 0x058 */ u8 unk58[4];
    /* 0x05C */ s32 bodyRacerNo;
    /* 0x060 */ u8 unk60[0xF0 - 0x60];
    /* 0x0F0 */ s32 racerNo;
    /* 0x0F4 */ s32 side;
    /* 0x0F8 */ s32 slot;
    /* 0x0FC */ s32 active;
    /* 0x100 */ s32 camMask;
    /* 0x104 */ Vec pos;
    /* 0x110 */ Vec vel;
    /* 0x11C */ Vec rot;
    /* 0x128 */ u32 padDown;
    /* 0x12C */ u32 padBtn;
    /* 0x130 */ f32 dir;
    /* 0x134 */ f32 speed;
    /* 0x138 */ s32 motion;
    /* 0x13C */ s32 unk13C;
    /* 0x140 */ s32 reqMotion;
    /* 0x144 */ f32 reqSpeed;
    /* 0x148 */ s32 step;
    /* 0x14C */ s32 timer;
    /* 0x150 */ u8 unk150[0x168 - 0x150];
    /* 0x168 */ Vec landPos; /* jump target */
    /* 0x174 */ u8 unk174[0x190 - 0x174];
    /* 0x190 */ s32 iscom;
    /* 0x194 */ s32 dif;
    /* 0x198 */ s32 comState;
    /* 0x19C */ s32 comTimer;
    /* 0x1A0 */ f32 turn;
    /* 0x1A4 */ s32 busy;
    /* 0x1A8 */ u8 unk1A8[4];
    /* 0x1AC */ s32 airborne;
    /* 0x1B0 */ s32 jumpIn; /* jump heads into the wheel */
    /* 0x1B4 */ s32 onWheel;
    /* 0x1B8 */ s32 hitFlag;
    /* 0x1BC */ s32 motionEnd;
    /* 0x1C0 */ u32 attr;
    /* 0x1C4 */ f32 baseDir;
    /* 0x1C8 */ f32 rideRadius; /* eased offset from the wheel rim */
    /* 0x1CC */ f32 rideTime; /* distance the wheel has turned since landing */
    /* 0x1D0 */ f32 rideHeight;
    /* 0x1D4 */ s32 flight; /* frames left in the jump */
    /* 0x1D8 */ u8 unk1D8[4];
    /* 0x1DC */ s32 hitModel;
    /* 0x1E0 */ s32 stunTimer;
    /* 0x1E4 */ s32 hitTimer;
    /* 0x1E8 */ Vec startPos; /* where the jump began */
    /* 0x1F4 */ M770PARAMS params;
    /* 0x244 */ s32 playerNo;
    /* 0x248 */ s32 charNo;
    /* 0x24C */ s32 state;
    /* 0x250 */ s32 unk250;
    /* 0x254 */ s32 voiceTick;
    /* 0x258 */ s32 volOn;
} M770RACER;
#define M774RACER M770RACER

/* Stand-in racer (racer 4, the character that shows the contest to the players). Scene object work with the racer layout up to 0x1F4. */
typedef struct M770Stand_s {
    /* 0x000 */ M774BODY body;
    /* 0x058 */ u8 unk58[4];
    /* 0x05C */ s32 bodyRacerNo;
    /* 0x060 */ u8 unk60[0xF0 - 0x60];
    /* 0x0F0 */ s32 racerNo;
    /* 0x0F4 */ u8 unkF4[0x104 - 0xF4];
    /* 0x104 */ Vec pos;
    /* 0x110 */ Vec vel;
    /* 0x11C */ Vec rot;
    /* 0x128 */ u8 unk128[0x138 - 0x128];
    /* 0x138 */ s32 motion;
    /* 0x13C */ u8 unk13C[0x148 - 0x13C];
    /* 0x148 */ s32 step;
    /* 0x14C */ s32 stepTimer;
    /* 0x150 */ u8 unk150[0x160 - 0x150];
    /* 0x160 */ f32 targetAngle;
    /* 0x164 */ f32 orbitAngle;
    /* 0x168 */ Vec targetPos;
    /* 0x174 */ s32 seq;
    /* 0x178 */ s32 seqTimer;
    /* 0x17C */ f32 orbitStep;
    /* 0x180 */ s32 moveState;
    /* 0x184 */ s32 moveTimer;
    /* 0x188 */ u8 unk188[4];
    /* 0x18C */ f32 stepDist;
    /* 0x190 */ u8 unk190[0x1A4 - 0x190];
    /* 0x1A4 */ s32 busy;
    /* 0x1A8 */ u8 unk1A8[4];
    /* 0x1AC */ s32 jumping;
    /* 0x1B0 */ u8 unk1B0[0x1C0 - 0x1B0];
    /* 0x1C0 */ u32 attr;
    /* 0x1C4 */ u8 unk1C4[0x1D8 - 0x1C4];
    /* 0x1D8 */ s32 hookModel;
    /* 0x1DC */ u8 unk1DC[0x1F4 - 0x1DC];
    /* 0x1F4 */ M770PARAMS params;
    /* 0x244 */ u8 unk244[0x250 - 0x244];
    /* 0x250 */ Vec startPos;
    /* 0x25C */ u8 unk25C[4];
    /* 0x260 */ s32 state;
    /* 0x264 */ u8 unk264[0x270 - 0x264];
    /* 0x270 */ s32 listIdx;
    /* 0x274 */ u8 unk274[0x320 - 0x274];
    /* 0x320 */ s32 model;
} M770STAND; /* size 0x324 */

/* Step of the stand-in's show routine (table lbl_1_data_624): returns nonzero when done. */
typedef struct M770StandStep_s {
    s32 (*func)(M770STAND *stand, s32 arg);
    s32 arg;
} M770STANDSTEP;
extern M770STANDSTEP lbl_1_data_624[4];
extern Vec lbl_1_data_5D4[2];
extern char lbl_1_data_5EC[];
extern Vec lbl_1_data_644;
extern Vec lbl_1_data_650;
void fn_1_B8E8(OMOBJ *obj);
void fn_1_BACC(OMOBJ *obj);
s32 fn_1_BBA0(M770STAND *stand);
s32 fn_1_C014(M770STAND *stand);
s32 fn_1_C188(M770STAND *stand);
s32 fn_1_C344(M770STAND *stand, s32 arg);
s32 fn_1_C648(M770STAND *stand, s32 arg);
s32 fn_1_C814(M770STAND *stand, f32 speed);
s32 fn_1_C980(M770STAND *stand, f32 speed);
s32 fn_1_CE1C(M770STAND *stand, f32 delta, f32 step, s32 count, s32 angleMode);
void fn_1_A3D4(s32 kind, s32 owner, s32 slot, Vec *pos);

/* One motion record of a scene object description. */
typedef struct M774Mot_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M774MOT; /* size 0xC */

/* Scene object description (table lbl_1_data_304, terminated by count == -1). */
typedef struct M774Desc_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s16 id;
    /* 0x0E */ s16 layer;
    /* 0x10 */ u32 attr;
    /* 0x14 */ s32 shadow;
    /* 0x18 */ s32 dataNum;
    /* 0x1C */ M774MOT *motions;
    /* 0x20 */ Vec *pos;
    /* 0x24 */ f32 rotY;
    /* 0x28 */ OMOBJFUNC func;
} M774DESC; /* size 0x2C */

/* Obstacle lane entry (type 8 scene object), 0x398 bytes. */
typedef struct M774Lane_s {
    /* 0x00 */ s32 kind;
    /* 0x04 */ u8 unk4[0x2C - 4];
    /* 0x2C */ f32 x;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ f32 z;
    /* 0x38 */ u8 unk38[0x398 - 0x38];
} M774LANE;

/* Scene object work, 0x324 bytes. Same layout family as the racer work (camMask, pos, rot, motion at the same offsets). */
typedef struct M774Scene_s {
    /* 0x000 */ u8 unk0[0x100];
    /* 0x100 */ u32 camMask;
    /* 0x104 */ Vec pos;
    /* 0x110 */ u8 unk110[0x11C - 0x110];
    /* 0x11C */ Vec rot;
    /* 0x128 */ u8 unk128[0x138 - 0x128];
    /* 0x138 */ s32 motion;
    /* 0x13C */ s32 unk13C;
    /* 0x140 */ u8 unk140[0x1A4 - 0x140];
    /* 0x1A4 */ s32 unk180;
    /* 0x1A8 */ u8 unk184[0x1C0 - 0x1A8];
    /* 0x1C0 */ u32 attr;
    /* 0x1C4 */ u8 unk194[0x244 - 0x1C4];
    /* 0x244 */ M774DESC *desc;
    /* 0x248 */ s32 index;
    /* 0x24C */ s32 unk1E4;
    /* 0x250 */ Vec startPos;
    /* 0x25C */ u8 unk1F4[0x260 - 0x25C];
    /* 0x260 */ s32 cpuState;
    /* 0x264 */ u8 unk1FC[0x268 - 0x264];
    /* 0x268 */ s32 timer;
    /* 0x26C */ u8 unk204[0x280 - 0x26C];
    /* 0x280 */ f32 angA;
    /* 0x284 */ f32 unk21C;
    /* 0x288 */ f32 angB;
    /* 0x28C */ u8 unk224[0x318 - 0x28C];
    /* 0x318 */ M774LANE *lanes;
    /* 0x31C */ u8 unk2B4[0x324 - 0x31C];
} M774SCENE; /* size 0x324 */

/* Sound queue entry and manager work (bss_498). */
typedef struct M774Snd_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 b;
    /* 0x08 */ s32 c;
    /* 0x0C */ s32 d;
    /* 0x10 */ s32 e;
    /* 0x14 */ Vec *f;
} M774SND; /* size 0x18 */

typedef struct M774SndWork_s {
    /* 0x000 */ void *table;
    /* 0x004 */ void (*hook)(OMOBJ *obj);
    /* 0x008 */ M774SND queue[0x40];
} M774SNDWORK; /* size 0x608 */

typedef void (*M774CAMFUNC)(OMOBJ *obj, s32 mask, s32 cam);

/* Camera manager work (bss_49C). */
typedef struct M774CamWork_s {
    /* 0x000 */ u32 mask;
    /* 0x004 */ f32 shadowScale;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ Vec lightDir;
    /* 0x018 */ GXColor shadowColor;
    /* 0x01C */ M774CAMFUNC update;
    /* 0x020 */ M774CAM cam[16];
    /* 0xBA0 */ s32 initDone;
    /* 0xBA4 */ s32 unkBA4;
} M774CAMWORK; /* size 0xBA8 */

/* Camera pose: position, rotation (degrees) and zoom. */
typedef struct M774CamState_s {
    Vec pos;
    Vec rot;
    f32 zoom;
} M774CAMSTATE;

typedef struct M774Vp_s {
    s32 mask;
    f32 x, y, z, radius;
} M774VP;

/* Particle used by the effect manager (Hu3D particle layout), 0x48 bytes. */
typedef struct M774Ptcl_s {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 unk2[0x12];
    /* 0x14 */ Vec vel;
    /* 0x20 */ u8 unk20[0xC];
    /* 0x2C */ f32 scale;
    /* 0x30 */ u8 unk30[8];
    /* 0x38 */ Vec pos;
    /* 0x44 */ GXColor color;
} M774PTCL; /* size 0x48 */

typedef struct M774PtclSet_s {
    /* 0x00 */ u8 unk0[0x30];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M774PTCL *data;
} M774PTCLSET;

/* Screen copy texture used by the heat haze effect. */
typedef struct M774FxTex_s {
    /* 0x00 */ u8 unk0[0x20];
    /* 0x20 */ void *img;
    /* 0x24 */ u8 unk24[0x1BC - 0x24];
} M774FXTEX;

/* One fx particle (smoke puff), 0x20 bytes. */
typedef struct M774FxPtcl_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ GXColor color;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 vy;
    /* 0x10 */ f32 y;
    /* 0x14 */ Vec pos;
} M774FXPTCL;

/* Effect manager work (bss_15F8), 0xBC4 bytes. */
typedef struct M774FxWork_s {
    /* 0x000 */ ANIMDATA *anim;
    /* 0x004 */ M774FXPTCL ptcl[0x50];
    /* 0xA04 */ s32 enable;
    /* 0xA08 */ M774FXTEX tex;
} M774FXWORK; /* size 0xBC4 */

/* Per camera texture projection state. */
typedef struct M774GxCam_s {
    /* 0x00 */ u8 unk0[0x60];
    /* 0x60 */ Mtx mtxA;
    /* 0x90 */ Mtx mtxB;
    /* 0xC0 */ u8 unkC0[8];
} M774GXCAM; /* size 0xC8 */

typedef struct M774GxWork_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ void *texA;
    /* 0x28 */ void *texB;
    /* 0x2C */ M774GXCAM cam[16];
} M774GXWORK;


extern s32 CharFXPlayPan(s16 charNo, s16 seNo, s16 pan);
extern void CharMotionSpeedSet(s16 charNo, f32 speed);
extern f32 Hu3DMotionMotionMaxTimeGet(s16 motion);

/* Racer motion table entry. */
typedef struct M774MotEnt_s {
    u16 index;
    f32 speed;
    u32 attr;
} M774MOTENT;

/* Object node inside a model (position and rotation at 0x1C and 0x28). */
typedef struct M774HsfObj_s {
    u8 unk0[0x1C];
    Vec pos;
    Vec rot;
} M774HSFOBJ;

/* Data */
/* Bss, declared in reverse so it is emitted in address order. */
/* Scene object motion state update. */

/* CPU racer init: racer 1, a COM controlled racer with scene object storage. */

/* CPU racer update: runs the state handler, applies velocity, then motion and camera. */

/* CPU racer finish state: plays the win or lose motion, then waits 120 frames. */

/* Spawns dust puffs behind a racer every 40 units travelled. */


/* Mode 0: nothing to set up, advance at once. */

/* Mode 1: intro. Fades the circle mask (lbl_1_bss_1AC) in, waits for the object ready flags. */

/* Mode 2: start the BGM once. */

/* Mode change hook for mode 4. */

/*
 * Mode 3: the race. Every frame the two racers are visited in random order; the first one
 * whose Z (lbl_1_bss_194[i].z) has reached 10450 wins: lbl_1_bss_1E8[i] = lbl_1_bss_1C8[i].
 */

/* Mode 4: stop the BGM and the intro sound. */

/* Mode 5: wipe out, reload the camera motion, wipe in. */

/* Mode 6: result. Racer 0 (the player) winning gives +10 to GwPlayer[0].mgCoinBonus. */

/* Mode 7: fade the wipe sound. */

/* Mode 8: cleanup. */


#pragma dont_inline on
/* Queues a bounding sphere for camera mask (visibility test by the camera update hook). */

/* Interpolates two camera states (position, rotation, zoom). */

/* Flags: lbl_1_bss_1B4[idx], set by the objects and polled by the modes. */


#pragma dont_inline reset

/* Returns 1 if the world position projects inside the 576x480 screen. */

/* Returns 1 if any of 5 sample points of a box around pos is on screen for the camera. */

/* Removes cameras from the mask for which the box around pos (+ offset) is off screen. */

#pragma dont_inline on


#pragma dont_inline reset

/* Object manager root: the first object just holds a hook slot. */


/* Light manager. */


#pragma dont_inline on
#pragma dont_inline reset


/* Fog manager. */


/* Camera manager. */


/* Camera motion in progress: derive the view from the motion's eye/target, drop it when done. */

/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */


#pragma dont_inline on
#pragma dont_inline reset


/* Start the camera motion for every camera in mask. */

/* Model/motion data cache: lbl_1_bss_358 holds the data numbers, lbl_1_bss_218 the created models. */


/* Scene objects and racers. */


/* Racer manager: ticks the racer hit timers. */

/* Put a racer in the first free slot of the racer table and place it on its start position. */

/* The human racer (racer 0). */

/* Per frame update of a racer: runs the state handler, applies the velocity. */

/* State 0: run in from 500 units behind the start, then wait for the race (mode 5). */

/* State 2: after the race, wait for the flag then reset to the finish positions. */

/* State 3: play the win or lose motion according to the race result, then finish. */


/* Plays a positional sound effect for a racer and queues it for tracking. */


/* Starts racer motion number `motion` (from lbl_1_data_148), -1 clears it. */

/* TRUE when the character motion has ended (or none is playing). */


/* COM steering: heading to blend toward the aim point, damped by the distance to it. */


/* Effect manager: creates the particle models, hooks and work. */


/* Creates one particle model per camera (dust trail). */

/* Dust particle update hook. */

/* Creates the smoke particle model. */

/* Smoke particle update hook. */

/* Creates the haze hook model and loads its sprite. */

/* Fades and rises the fx particles. */

/* Lowest set bit index of a camera mask. */

/* Creates the screen copy and per camera hook models. */

/* Draws the haze for each camera when enabled. */


/* Copies the framebuffer into the screen texture. */

/* Loads texture A and its matrix for the camera in mask. */

/* Loads texture B and its matrix for the camera in mask. */

/* Sets up an indirect texture stage. */

/* Copies the framebuffer into the haze texture. */

/* Spawns a dust particle in the particle model of a racer. */

/* Spawns an fx particle in the first free slot. */

/* Collision world. */


/* Body table: 0x14 dynamic slots followed by 0x50 static slots. */


/* State 1: the race. A human reads the pad stick; COM uses fn_1_9218. Ends when mode 6 starts. */

/* Applies the racer transform to its model and queues it for culling. */

/* Speed of the racer with the given racer number, 0 if none. */

/* Scene objects described by lbl_1_data_304. */

#pragma dont_inline on
#pragma dont_inline reset

/* Add obj to the scene object list. */

/* Find the scene object with the given kind and index. */

/* Returns 1 if any camera in mask has an active motion. */

/* Sound queue manager (bss_498). */


/* Queue a sound request in the first free slot. */

/* Interpolates angle a toward b by t along the shortest way, result in [0, 360). */

/* Shortest signed angle from a to b, in [-180, 180]. */

/* Heading (degrees) from a toward b in the XZ plane. */

/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */

/* Distance between a and b in the XZ plane. */

/* Linear interpolation of two vectors. */

/* Picks the next lane target ahead of (right != 0) or behind pos, left or right by sign of x. */

/* Returns 1 if pos is close (x within 250, z within radius) to any obstacle of the lane object. */


/* Starts scene object motion number `motion` (from its description), -1 clears it. */


/* Applies the scene object transform to its model. */

/* Reads the position and rotation of a named object in a model (either output may be NULL). */


/* Returns 1 if the world position projects inside the vertical screen range. */

/* Returns 1 if any of the 8 sample points around pos projects inside the vertical screen range. */

/* Removes cameras from the mask that cannot see the point (checked per camera bit). */

/* Scene object init: shows the model on the right camera and sets the update function. */


/* Sum of a constant table of four weights. */

/* Scene object init (type 4): places the object at the x = 0 course point. */

#pragma dont_inline on
/* Scene object update (type 4): camera visibility. */
#pragma dont_inline reset

/* Scene object init (type 5): random x along the course edge. */

/* Scene object update (type 5): drifts along the course, sways and sheds smoke. */

/* Scene object init (type 6): random x along the course edge. */


extern s32 lbl_1_bss_1C0[0x50];
extern s32 lbl_1_bss_24[4];
extern OMOBJ * lbl_1_bss_300;
extern OMOBJ * lbl_1_bss_304;
extern OMOBJ * lbl_1_bss_308;
extern OMOBJ * lbl_1_bss_30C;
extern OMOBJ * lbl_1_bss_310;
extern s32 lbl_1_bss_318;
extern M774RACER * lbl_1_bss_31C[10];
extern s32 lbl_1_bss_34[4];
extern OMOBJ * lbl_1_bss_3D4[0x80];
extern s32 lbl_1_bss_4[5];
extern s32 lbl_1_bss_44[5];
extern s32 lbl_1_bss_54[5];
extern OMOBJ * lbl_1_bss_5D4;
extern OMOBJ * lbl_1_bss_5E8;
extern s32 lbl_1_bss_64;
extern s32 lbl_1_bss_68;
extern s32 lbl_1_bss_80[0x50];
extern Vec lbl_1_data_100;
extern GXColor lbl_1_data_10C;
extern M774MOTENT lbl_1_data_134[6];
extern Vec lbl_1_data_1A0[4];
extern f32 lbl_1_data_1D0[4];
extern f32 lbl_1_data_1E0[4];
extern M774DESC lbl_1_data_3D4[16];
/* DECLS */
extern MGTIMER *lbl_1_bss_74;
typedef struct M774SndRange_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 panMin;
    /* 0x08 */ s32 panMax;
    /* 0x0C */ s32 volMin;
    /* 0x10 */ s32 volMid;
    /* 0x14 */ s32 volMax;
    /* 0x18 */ f32 distFar;
    /* 0x1C */ f32 distMid;
    /* 0x20 */ f32 distNear;
} M774SNDRANGE; /* size 0x24 */

/* Score HUD of one player, 0x1C bytes. */
typedef struct M770Hud_s {
    /* 0x00 */ s32 score;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ s16 box;
    /* 0x0E */ s16 grp;
    /* 0x10 */ MGSCORE *digits;
    /* 0x14 */ s32 anim;
    /* 0x18 */ f32 scale;
} M770HUD;

/* HUD manager work (bss_5E0), 0x74 bytes. */
typedef struct M770HudWork_s {
    /* 0x00 */ s32 state;
    /* 0x04 */ M770HUD hud[4];
} M770HUDWORK;

extern OMOBJ *lbl_1_bss_36C[4];
extern OMOBJ *lbl_1_bss_37C;
extern OMOBJ *lbl_1_bss_5E0;
void fn_1_7100(OMOBJ *obj);
void fn_1_D814(OMOBJ *obj);
extern f32 lbl_1_rodata_A0[6];
void fn_1_D878(OMOBJ *obj);
void fn_1_DCE8(M770HUD *hud);
extern Vec lbl_1_data_660[4];
void fn_1_DD94(void);
extern s32 lbl_1_data_690[3];
extern s32 lbl_1_data_69C[3];
extern f32 lbl_1_bss_3D0;
extern s32 lbl_1_bss_3C0;
extern OMOBJ *lbl_1_bss_3C4;
extern f32 lbl_1_bss_3C8;
extern f32 lbl_1_bss_3CC;

/* Collision body of a wheel entry (0xF0 bytes, initialised from a constant template). */
typedef struct M770EntBody_s {
    /* 0x00 */ M774BODY body;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 kind;
    /* 0x60 */ u8 unk60[0xF0 - 0x60];
} M770ENTBODY;

/* One entry of the world object (a wheel slot), 0x168 bytes. */
typedef struct M770Ent_s {
    /* 0x000 */ s32 kind;
    /* 0x004 */ s32 slot;
    /* 0x008 */ s32 active;
    /* 0x00C */ s32 timer;
    /* 0x010 */ s32 timer2;
    /* 0x014 */ f32 lerp; /* progress of the flight to the player's HUD */
    /* 0x018 */ s32 owner;
    /* 0x01C */ s32 shown;
    /* 0x020 */ s32 taken;
    /* 0x024 */ s32 spin; /* position follows the wheel rotation */
    /* 0x028 */ Vec pos; /* position in wheel space */
    /* 0x034 */ Vec home; /* world position */
    /* 0x040 */ Vec rot;
    /* 0x04C */ f32 scale;
    /* 0x050 */ Vec vel;
    /* 0x05C */ Vec from;
    /* 0x068 */ Vec to;
    /* 0x074 */ s32 model;
    /* 0x078 */ M770ENTBODY body;
} M770ENT; /* size 0x168 */

/* World object work (bss_3C4 data): the rotating wheel and its 0x24 entries. */
typedef struct M770World_s {
    /* 0x000 */ u8 unk0[0x11C];
    /* 0x11C */ Vec rot;
    /* 0x128 */ u8 unk128[0x260 - 0x128];
    /* 0x260 */ s32 state;
    /* 0x264 */ u8 unk264[0x318 - 0x264];
    /* 0x318 */ M770ENT *ents;
    /* 0x31C */ s32 seHandle;
    /* 0x320 */ u8 unk320[0x330 - 0x320];
} M770WORLD;

/* Partial view of the racer work as seen by the collision hit callback (layout beyond M774RACER unresolved). */
typedef struct M770HitView_s {
    /* 0x000 */ u8 unk0[0x1B8];
    /* 0x1B8 */ s32 hitFlag;
    /* 0x1BC */ u8 unk1BC[0x1DC - 0x1BC];
    /* 0x1DC */ s32 hitModel;
} M770HITVIEW;

typedef struct M770PropBody_s {
    /* 0x00 */ M774BODY body;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ s32 model;
} M770PROPBODY;


extern Vec lbl_1_data_1F0[4];
extern f32 lbl_1_data_220[7];
typedef struct M770Tune_s {
    /* 0x00 */ s32 charNo;
    /* 0x04 */ M770HITOFS hitOfs;
} M770TUNE; /* size 0x14 */
extern s32 lbl_1_data_110[9];
extern M770PARAMS lbl_1_data_23C;
extern M770TUNE lbl_1_data_28C[];
extern HUPROCESS *lbl_1_bss_5DC;
extern OMOBJ *lbl_1_bss_5D8;
extern void *lbl_1_bss_0;
extern HUPROCESS *lbl_1_bss_78;
extern MGSEQPARAM lbl_1_data_B0;
extern Vec lbl_1_data_1C;
extern Vec lbl_1_data_28;
extern GXColor lbl_1_data_34;
extern OMCAMERAVIEW lbl_1_data_0;
extern u8 lbl_1_data_68[];
void fn_1_C50(OMOBJ *obj, s32 mask, s32 idx);
extern s32 lbl_1_bss_6C;
extern s32 lbl_1_bss_70;
extern s32 lbl_1_bss_24[4];
extern Vec lbl_1_data_F4;
extern s32 lbl_1_bss_380[16];
/* COM tuning per difficulty. */
typedef struct M770ComTune_s {
    f32 rate;
    f32 wait;
} M770COMTUNE;
extern M770COMTUNE lbl_1_data_2DC[4];

typedef void (*M774HITFUNC)(M774BODY *self, M774BODY *other);
/* One segment of a wall path: the point at 0 (flag at 0xC != 0 if a next point follows) and its derived data. */
typedef struct M774PathSeg_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 next;
    /* 0x10 */ Vec mid; /* midpoint to the next point */
    /* 0x1C */ f32 dist; /* projection of (pos - mid) onto the segment normal */
    /* 0x20 */ f32 sinA;
    /* 0x24 */ f32 cosA;
    /* 0x28 */ f32 sinB;
    /* 0x2C */ f32 cosB;
} M774PATHSEG; /* size 0x30 */
/* Wall path body (view): the axis pair is chosen by `axis` (tables lbl_1_data_10E0/10EC). */
typedef struct M774Path_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ s32 axis;
    /* 0x28 */ s32 ready; /* segments precomputed */
    /* 0x2C */ s32 loop;
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ M774PATHSEG *seg;
    /* 0x38 */ s32 count;
    /* 0x3C */ Vec contact; /* last contact point on the wall */
    /* 0x48 */ Vec push; /* total displacement applied to the body */
    /* 0x54 */ Vec surfVel; /* body velocity reflected into wall space */
} M774PATH;
/* Wall body (view): obj at 0x14, mode at 0x24 (1 = conveyor), scale at 0x30, surface velocity at 0x54. */
typedef struct M774Wall_s {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ s32 obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 mode;
    /* 0x28 */ u8 unk28[0x30 - 0x28];
    /* 0x30 */ f32 scale;
    /* 0x34 */ u8 unk34[0x54 - 0x34];
    /* 0x54 */ Vec surfVel;
} M774WALL;
/* Dynamic body with the contact fields at 0xB0: the object it stands on and a ground flag. */
typedef struct M774BodyExt_s {
    M774BODY body;
    s32 unk58;
    u8 unk5C[4];
    s32 colEnable; /* has a ColMap actor */
    s32 colId;
    u8 unk68[0xB0 - 0x68];
    void *hitObj; /* object stood on this frame */
    void *ground; /* hitObj of the previous frame */
} M774BODYEXT;
/* Collision actor parameters (first 0x30 bytes of a ColMap actor, copied by ColMapActorParamSet). */
typedef struct M774ColParam_s {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 unk10[0xC];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ void (*hit)(struct M774ColActor_s *actor, struct M774ColBody_s *body);
    /* 0x28 */ struct M774ColBody_s *body;
    /* 0x2C */ s32 unk2C;
} M774COLPARAM; /* size 0x30 */
/* One contact record of a collision actor. */
typedef struct M774Hit_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ u16 mesh;
    /* 0x1E */ u8 unk1E[0x28 - 0x1E];
} M774HIT; /* size 0x28 */
typedef struct M774ColActor_s {
    /* 0x00 */ M774COLPARAM param;
    /* 0x30 */ u32 flags;
    /* 0x34 */ u8 unk34[0x50 - 0x34];
    /* 0x50 */ s16 hitIdx;
    /* 0x54 */ M774HIT hit[1];
} M774COLACTOR;
typedef struct M774ColBody_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ s32 kind;
    /* 0x14 */ s32 obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 meshId; /* static */
    /* 0x28 */ s32 mask; /* static */
    /* 0x2C */ s32 model; /* static */
    /* 0x30 */ u8 unk30[0x60 - 0x30];
    /* 0x60 */ s32 colEnable; /* dynamic */
    /* 0x64 */ s32 colId;
    /* 0x68 */ M774COLPARAM param;
    /* 0x98 */ u8 unk98[0xB0 - 0x98];
    /* 0xB0 */ s32 hitObj;
    /* 0xB4 */ u8 unkB4[4];
    /* 0xB8 */ u16 hitMesh;
    /* 0xBC */ Vec hitA;
    /* 0xC8 */ Vec hitB;
    /* 0xD4 */ u32 hitFlags;
} M774COLBODY;
/* Body table object work (bss_1600): 0x14 dynamic slots then 0x50 static slots. */
typedef struct M774ColWork_s {
    M774COLBODY *dyn[0x14];
    M774COLBODY *stat[0x50];
} M774COLWORK; /* size 0x190 */
/* Circular boundary (kind 0xB body): center at 0x24, radius at 0x30, dir 0 keeps bodies outside, else inside. */
typedef struct M774Ring_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M774RING;
void fn_1_FB04(M774COLACTOR *actor, M774COLBODY *arg);
extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M774COLACTOR *ColMapActorGetSafe(s32 id);
extern void ColMapActorParamSet(M774COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);
void fn_1_8260(M770RACER *racer);
void fn_1_34C(s16 mode, s16 frame);
void fn_1_52C(s16 mode, s16 frame);
void fn_1_590(s16 mode, s16 frame);
void fn_1_618(s16 mode, s16 frame);
void fn_1_6BC(s16 mode, s16 frame);
s32 fn_1_AA0(s16 mode, s16 frame);
u32 fn_1_FA4(s32 racerNo);
s32 fn_1_FB0(s32 racerNo);
s32 fn_1_1040(void);
void fn_1_1150(void);
void fn_1_1154(OMOBJ *obj);
void fn_1_1EB8(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_229C(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size);
void fn_1_25E0(s32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2990(s32 mask, s32 model);
void fn_1_2E9C(s32 mask);
void fn_1_3AC8(OMOBJ *obj);
s32 fn_1_3D4C(s32 mask, Vec *pos);
s32 fn_1_3F6C(s32 mask, Vec *pos);
s32 fn_1_495C(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
f32 fn_1_5210(f32 a, f32 b, f32 t);
f32 fn_1_532C(f32 a, f32 b);
s32 fn_1_573C(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
void fn_1_5DDC(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
void fn_1_5F80(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
void fn_1_6490(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest);
void fn_1_6DDC(HUPROCESS *objman);
void fn_1_6FF8(M774RACER *racer);
s32 fn_1_7624(M774RACER *racer);
s32 fn_1_76C0(M770RACER *p);
s32 fn_1_7AE0(M770RACER *racer);
void fn_1_7D8C(OMOBJ *obj);
void fn_1_7F10(OMOBJ *obj);
void fn_1_7F6C(M774RACER *racer);
void fn_1_7F88(M774RACER *racer, s32 motion, f32 speed);
s32 fn_1_8F5C(M770RACER *racer, Vec *end, Vec *vel);
s32 fn_1_90B4(M774BODY *self, M774BODY *other);
void fn_1_9110(M774RACER *racer);
void fn_1_912C(M770RACER *racer);
void fn_1_96BC(M774RACER *racer);
void fn_1_96F0(M774RACER *racer, s32 model);
void fn_1_98DC(void);
void fn_1_9920(HUPROCESS *objman, M774DESC *desc);
f32 fn_1_D2A0(Vec *pos, Vec *rot);
f32 fn_1_D450(void);
s32 fn_1_D460(Vec *pos, s32 step);
s32 fn_1_D5C0(void);
s32 fn_1_D648(void);
s32 fn_1_D6D0(void);
void fn_1_D6E0(HUPROCESS *objman);
void fn_1_D784(OMOBJ *obj);
void fn_1_D788(HUPROCESS *objman);
void fn_1_D810(void);
void fn_1_DAEC(OMOBJ *obj);
s32 fn_1_DE64(s32 player);
void fn_1_DFA4(void);
void fn_1_DFE4(OMOBJ *obj);
s32 fn_1_E9B8(M774BODY *a, M774BODY *b);
s32 fn_1_EDC0(M774BODY *body, M774RING *ring);
s32 fn_1_F0A0(M774BODYEXT *ext, M774WALL *wall);
s32 fn_1_F278(M774BODY *body, M774PATH *path);
void fn_1_F92C(M774PATH *path);
void fn_1_1020(s32 idx);
void fn_1_1090(HUPROCESS *objman);
void fn_1_1154(OMOBJ *obj);
void fn_1_1158(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_1260(OMOBJ *obj);
void fn_1_12B8(void);
void fn_1_131C(s32 model, void *lightInfo, s32 arg2);
void fn_1_13D0(void (*func)(OMOBJ *obj));
void fn_1_13F8(Vec *pos);
void fn_1_1460(Vec *dir);
Vec *fn_1_14C8(void);
void fn_1_14F0(s32 r, s32 g, s32 b, s32 a);
void fn_1_1574(HUPROCESS *objman, M774FOG *table);
void fn_1_1674(OMOBJ *obj);
void fn_1_16CC(s16 layer);
void fn_1_17C0(void (*func)(OMOBJ *obj));
void fn_1_1800(f32 scale);
void fn_1_1840(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
void fn_1_1BAC(OMOBJ *obj);
void fn_1_1DC0(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_1EB8(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_229C(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size);
s32 fn_1_2448(u32 mask);
u32 fn_1_248C(void);
M774CAM *fn_1_24B4(u32 mask);
void fn_1_2544(M774CAMFUNC func);
void fn_1_256C(u32 mask, f32 aspect);
void fn_1_27A8(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2828(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_28A8(f32 v);
void fn_1_28D8(Vec *dir);
Vec *fn_1_2928(void);
void fn_1_2958(u8 r, u8 g, u8 b);
void fn_1_2DE4(s32 mask, void *data);
void fn_1_310(s16 mode, s16 frame);
s32 fn_1_333C(u32 mask);
void fn_1_396C(HUPROCESS *objman, void *data);
void fn_1_3A08(OMOBJ *obj);
void fn_1_3A70(OMOBJ *obj);
void fn_1_3AC8(OMOBJ *obj);
void fn_1_3B98(void (*func)(OMOBJ *obj));
void fn_1_3BD8(f32 x);
s32 fn_1_3C04(s32 mask, f32 x);
s32 fn_1_3D20(Vec *pos);
s32 fn_1_3D4C(s32 mask, Vec *pos);
s32 fn_1_3F40(Vec *pos);
s32 fn_1_3F6C(s32 mask, Vec *pos);
s32 fn_1_41D0(s32 effect, Vec *pos);
s32 fn_1_4204(s32 mask, s32 effect, Vec *pos);
void fn_1_46A4(s32 effect, Vec *pos);
s32 fn_1_46D8(s32 mask, s32 effect, Vec *pos);
void fn_1_4918(s32 effect, Vec *pos, s32 panOn, s32 volOn);
s32 fn_1_495C(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_4CC(s16 mode, s16 frame);
void fn_1_4E58(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_4EA4(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_4F1C(void);
s32 fn_1_4F74(s32 key);
s32 fn_1_4FF8(s32 dataNum);
s32 fn_1_5100(s32 model, s32 dataNum);
f32 fn_1_5210(f32 a, f32 b, f32 t);
f32 fn_1_53E0(Vec *a, Vec *b);
f32 fn_1_547C(Vec *a, Vec *b);
void fn_1_56E4(Vec *a, Vec *b, f32 t, Vec *out);
void fn_1_6ED8(void);
void fn_1_6EFC(OMOBJ *obj);
void fn_1_6F4C(OMOBJ *obj);
void fn_1_6FFC(M774RACER *racer);
void fn_1_74D8(OMOBJ *obj);
s32 fn_1_7624(M774RACER *racer);
s32 fn_1_76C0(M770RACER *p);
s32 fn_1_7AE0(M770RACER *racer);
s32 fn_1_7C74(M774RACER *racer);
void fn_1_7D8C(OMOBJ *obj);
void fn_1_7E9C(OMOBJ *obj, s32 se);
void fn_1_7F6C(M774RACER *racer);
void fn_1_7F88(M774RACER *racer, s32 motion, f32 speed);
void fn_1_7FE0(OMOBJ *obj);
void fn_1_8048(OMOBJ *obj, s32 motion);
s32 fn_1_81D4(OMOBJ *obj);
void fn_1_910(s16 mode, s16 frame);
void fn_1_9110(M774RACER *racer);
void fn_1_96BC(M774RACER *racer);
void fn_1_97F4(HUPROCESS *objman);
void fn_1_98E0(OMOBJ *obj);
void fn_1_990C(OMOBJ *obj);
void fn_1_9920(HUPROCESS *objman, M774DESC *desc);
void fn_1_9B78(OMOBJ *obj);
OMOBJ *fn_1_9BCC(s32 kind, s32 index);
void fn_1_9C54(OMOBJ *obj, s32 motion);
s32 fn_1_9DBC(OMOBJ *obj);
void fn_1_9E50(OMOBJ *obj);
void fn_1_A02C(s32 model, char *name, Vec *pos, Vec *rot);
void fn_1_A04(s16 mode, s16 frame);
void fn_1_A74(s16 mode, s16 frame);
s32 fn_1_AA0(s16 mode, s16 frame);
void fn_1_AA8(void);
s32 fn_1_AE4(void);
void fn_1_B24(void);
s32 fn_1_B58(void);
void fn_1_B90(M774CAMSTATE *a, M774CAMSTATE *b, M774CAMSTATE *out, f32 t);
void fn_1_D150(OMOBJ *obj);
void fn_1_AC40(OMOBJ *obj);
void fn_1_DEBC(s32 player, f32 *x, f32 *y);
void fn_1_AAE4(s32 player, Vec *out);
s32 fn_1_B6BC(M774BODY *self, M774BODY *other);
void fn_1_A508(void);
void fn_1_D810(void);
void fn_1_D850(OMOBJ *obj);
void fn_1_DAEC(OMOBJ *obj);
void fn_1_DF1C(HUPROCESS *objman);
void fn_1_DFA4(void);
void fn_1_DFA8(OMOBJ *obj);
void fn_1_DFE4(OMOBJ *obj);
void fn_1_E19C(OMOBJ *obj);
s32 fn_1_F54(s32 idx);
void fn_1_F6C(s32 idx);
void fn_1_F88(s32 idx);
s32 fn_1_FB8(void);
s32 fn_1_FC10(M774BODY *body);
s32 fn_1_FC88(M774BODY *body);
M774BODY *fn_1_FD64(s32 idx);
s32 fn_1_FD8(s32 idx);
u32 __cvt_fp2unsigned(f64 value);
void fn_1_FF0(s32 idx, s32 arg1, s32 arg2);

/* Game init: clears the per-player results, creates the object manager, timer, sequence and every scene object. */
void ObjectSetup(void)
{
    s32 i;
    void *data;

    lbl_1_bss_68 = -1;
    lbl_1_bss_64 = -1;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_54[i] = 0;
        lbl_1_bss_44[i] = -1;
    }
    for (i = 0; i < 8; i++) {
        lbl_1_bss_4[i] = 0;
    }
    lbl_1_bss_78 = omInitObjMan(0x50, 0x2000);
    omGameSysInit(lbl_1_bss_78);
    lbl_1_bss_74 = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_74, 900, 0, 0);
    MgSeqCreate(&lbl_1_data_B0);
    MgSeqModeHookAdd(4, fn_1_52C);
    fn_1_1090(lbl_1_bss_78);
    fn_1_1158(lbl_1_bss_78, &lbl_1_data_1C, &lbl_1_data_28, &lbl_1_data_34);
    fn_1_12B8();
    fn_1_1840(lbl_1_bss_78, 1, 20.0f, 20.0f, 20000.0f, 1000.0f, &lbl_1_data_0);
    lbl_1_bss_0 = HuDataSelHeapReadNum(0x940010, 0x10000000, 2);
    data = HuDataSelHeapReadNum(0x94000F, 0x10000000, 2);
    fn_1_2DE4(fn_1_248C(), data);
    fn_1_2544(fn_1_C50);
    fn_1_396C(lbl_1_bss_78, &lbl_1_data_68);
    fn_1_D788(lbl_1_bss_78);
    fn_1_DF1C(lbl_1_bss_78);
    fn_1_6DDC(lbl_1_bss_78);
    fn_1_97F4(lbl_1_bss_78);
    fn_1_D6E0(lbl_1_bss_78);
}

void fn_1_310(s16 mode, s16 frame)
{
    if (fn_1_AA0(mode, frame) == 0) {
        MgSeqModeNext();
    }
}

/* Mode 1: intro. Starts the intro sound, waits for the intro flags (2 and 4), then holds for 30 frames. */
void fn_1_34C(s16 mode, s16 frame)
{
    if (fn_1_AA0(mode, frame) == 0) {
        if (frame == 0) {
            lbl_1_bss_70 = 0;
        }
        switch (lbl_1_bss_70) {
            case 0:
                lbl_1_bss_70++;
                lbl_1_bss_6C = 0;
                lbl_1_bss_64 = HuAudFXPlay(0x738);
                MgSeqModeChangeOff();
                break;
            case 1:
                lbl_1_bss_70++;
                lbl_1_bss_6C = 0;
                fn_1_F6C(1);
            case 2:
                if (fn_1_F54(2) == 0) {
                    break;
                }
                if (fn_1_F54(4) == 0) {
                    break;
                }
                lbl_1_bss_70++;
                lbl_1_bss_6C = 0;
            case 3:
                if (++lbl_1_bss_6C >= 0x1E) {
                    MgSeqModeNext();
                }
                break;
        }
    }
}

void fn_1_4CC(s16 mode, s16 frame)
{
    if (fn_1_AA0(mode, frame) == 0 && lbl_1_bss_68 == -1) {
        lbl_1_bss_68 = HuAudBGMPlay(0x45);
    }
}

/* Mode change hook for mode 4: when mode 4 starts, show the timer and start the BGM-less countdown. */
void fn_1_52C(s16 mode, s16 frame)
{
    if (fn_1_AA0(mode, frame) == 0) {
        if (frame == 0) {
            MgTimerModeOnSet(lbl_1_bss_74, 0);
            fn_1_DD94();
        }
    }
}

/* Mode 3: the race. Ends when the timer runs out or no contest is left. */
void fn_1_590(s16 mode, s16 frame)
{
    s32 done = 0;

    if (fn_1_AA0(mode, frame) == 0) {
        if (MgTimerDoneCheck(lbl_1_bss_74)) {
            done = 1;
        }
        if (fn_1_D5C0() == 0) {
            if (fn_1_D6D0() == 0) {
                done = 1;
            }
        }
        if (done) {
            MgSeqModeNext();
        }
    }
}

/* Mode 4: hide the timer, fade out the BGM. */
void fn_1_618(s16 mode, s16 frame)
{
    if (fn_1_AA0(mode, frame) == 0 && frame == 0) {
        MgTimerModeOffSet(lbl_1_bss_74);
        MgTimerRecordDispOff(lbl_1_bss_74);
        if (lbl_1_bss_68 != -1) {
            HuAudSStreamFadeOut(lbl_1_bss_68, 1000);
            lbl_1_bss_68 = -1;
        }
    }
}

/* Mode 5: collects the per-player results, then runs the wipe out, camera reload and wipe in. Forced to end after 120 frames. */
void fn_1_6BC(s16 mode, s16 frame)
{
    s32 done = 0;
    s32 i;

    if (fn_1_AA0(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_70 = 0;
        for (i = 0; i < 4; i++) {
            if (fn_1_DE64(i) != 0) {
                lbl_1_bss_44[i] = lbl_1_bss_24[i];
            } else {
                lbl_1_bss_44[i] = -1;
            }
        }
    }
    switch (lbl_1_bss_70) {
        case 0:
            lbl_1_bss_70++;
            lbl_1_bss_6C = 0;
            MgSeqModeChangeOff();
        case 1:
            if (fn_1_D6D0() != 0) {
                break;
            }
            lbl_1_bss_70++;
            fn_1_AA8();
            fn_1_F6C(5);
        case 2:
            if (fn_1_AE4() != 0) {
                break;
            }
            lbl_1_bss_70++;
            lbl_1_bss_6C = 0;
            fn_1_2DE4(1, lbl_1_bss_0);
            fn_1_F6C(6);
            break;
        case 3:
            fn_1_B24();
            lbl_1_bss_70++;
        case 4:
            if (fn_1_B58() != 0) {
                break;
            }
            lbl_1_bss_70++;
            lbl_1_bss_6C = 0;
        case 5:
            lbl_1_bss_70++;
        case 6:
            done = 1;
            break;
    }
    if (frame >= 0x78) {
        done = 1;
    }
    if (done) {
        MgSeqModeNext();
    }
}

void fn_1_910(s16 mode, s16 frame)
{
    s32 won;
    s32 i;
    s16 newCoin;
    s32 coin;

    if (fn_1_AA0(mode, frame) == 0 && frame == 0) {
        won = 0;
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_44[i] >= 0) {
                coin = GwPlayer[i].mgCoinBonus;
                newCoin = coin + fn_1_DE64(i);
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = newCoin;
                }
                won = 1;
            }
        }
        if (won) {
            HuAudJinglePlay(0x68);
        } else {
            HuAudJinglePlay(0x69);
        }
    }
}

void fn_1_A04(s16 mode, s16 frame)
{
    if (fn_1_AA0(mode, frame) == 0 && lbl_1_bss_64 != -1) {
        HuAudFXFadeOut(lbl_1_bss_64, 1000);
        lbl_1_bss_64 = -1;
    }
}

void fn_1_A74(s16 mode, s16 frame)
{
    fn_1_98DC();
    fn_1_6ED8();
    fn_1_DFA4();
    fn_1_D810();
}

/* Mode hook guard: never paused, so every hook runs. */
s32 fn_1_AA0(s16 mode, s16 frame)
{
    return 0;
}

void fn_1_AA8(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}

s32 fn_1_AE4(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_F6C(7);
    return 0;
}

void fn_1_B24(void)
{
    WipeCreate(1, 5, 60);
    fn_1_F88(7);
}

s32 fn_1_B58(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}

void fn_1_B90(M774CAMSTATE *a, M774CAMSTATE *b, M774CAMSTATE *out, f32 t)
{
    fn_1_56E4(&a->pos, &b->pos, t, &out->pos);
    out->rot.x = fn_1_5210(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_5210(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_5210(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}

/* Camera update hook: after the setup it frames the shadow camera, then eases the view from the start pose to the end pose. */
void fn_1_C50(OMOBJ *obj, s32 mask, s32 idx)
{
    s32 frames = 60;
    M774CAMWORK *work;
    M774CAM *cam;
    OMCAMERAVIEW *view;
    OMCAMERAVIEW *viewEnd;
    f32 dx = 0.0f;
    f32 dy = 0.0f;
    f32 dz = 0.0f;
    f32 t;
    f32 x;
    f32 z;
    f32 zoom;

    work = obj->data;
    cam = &work->cam[idx];
    view = &cam->view;
    viewEnd = &cam->viewEnd;
    switch (cam->state) {
        case 0:
            cam->state++;
            cam->timer = 0;
            cam->unkA0 = 0.05f;
            fn_1_28D8(&lbl_1_data_F4);
        case 1:
            fn_1_2E9C(mask);
            cam->state++;
            cam->timer = 0;
            view->center.x += dx;
            view->center.z += dy;
            view->zoom += dz;
            fn_1_229C(mask, &work->lightDir, &view->center, 20.0f, 800.0f);
            Hu3DShadowMultiTPLvlSet(0.5f, mask);
            Hu3DShadowMultiColSet(0, 0, 0, mask);
        case 2:
            cam->state++;
            cam->timer = 0;
        case 3:
            t = (f32)cam->timer * (1.0 / (f32)frames);
            t = sin(M_PI * (90.0 * t) / 180.0);
            x = viewEnd->center.x + dx;
            z = viewEnd->center.z + dy;
            zoom = viewEnd->zoom + dz;
            view->center.x = x + t * (viewEnd->center.x - x);
            view->center.z = z + t * (viewEnd->center.z - z);
            view->zoom = zoom + t * (viewEnd->zoom - zoom);
            if (++cam->timer < frames) {
                break;
            }
            cam->state++;
            cam->timer = 0;
            break;
    }
}

#pragma dont_inline on
s32 fn_1_F54(s32 idx)
{
    return lbl_1_bss_4[idx];
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_F6C(s32 idx)
{
    lbl_1_bss_4[idx] = 1;
}
#pragma dont_inline reset

void fn_1_F88(s32 idx)
{
    lbl_1_bss_4[idx] = 0;
}

#pragma dont_inline on
/* Camera mask of a racer: every camera. */
u32 fn_1_FA4(s32 racerNo)
{
    return 0xFFFF;
}

/* Collision mask of a racer. */
s32 fn_1_FB0(s32 racerNo)
{
    return 0xF;
}
#pragma dont_inline reset

s32 fn_1_FB8(void)
{
    return MgSeqTimerValueGet();
}

#pragma dont_inline on
s32 fn_1_FD8(s32 idx)
{
    return lbl_1_bss_44[idx];
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_FF0(s32 idx, s32 arg1, s32 arg2)
{
    idx &= 3;
    lbl_1_bss_34[idx] = arg1;
    lbl_1_bss_24[idx] = arg2;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1020(s32 idx)
{
    idx &= 3;
    lbl_1_bss_54[idx] = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Returns 1 when all four players are ready. */
s32 fn_1_1040(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_54[i] == 0) {
            return 0;
        }
    }
    return 1;
}
#pragma dont_inline reset

void fn_1_1090(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_1154);
    lbl_1_bss_310 = obj;
    lbl_1_bss_30C = lbl_1_bss_308 = lbl_1_bss_304 = lbl_1_bss_300 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_4F1C();
}

void fn_1_1150(void)
{
}

/* Empty object hook. */
void fn_1_1154(OMOBJ *obj)
{
}

void fn_1_1158(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color)
{
    OMOBJ *obj;
    M774LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_1260);
    lbl_1_bss_30C = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774LIGHT), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774LIGHT));
    work->pos = *pos;
    work->target = *target;
    work->color = *color;
    work->light = -1;
    PSVECSubtract(&work->target, &work->pos, &work->dir);
    PSVECNormalize(&work->dir, &work->dir);
}

void fn_1_1260(OMOBJ *obj)
{
    M774LIGHT *work = lbl_1_bss_30C->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_12B8(void)
{
    M774LIGHT *work = lbl_1_bss_30C->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_28D8(&work->dir);
}

void fn_1_131C(s32 model, void *lightInfo, s32 arg2)
{
    M774LIGHT *work = lbl_1_bss_30C->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_28D8(&work->dir);
    }
}

void fn_1_13D0(void (*func)(OMOBJ *obj))
{
    M774LIGHT *work = lbl_1_bss_30C->data;

    work->update = func;
}

void fn_1_13F8(Vec *pos)
{
    M774LIGHT *work = lbl_1_bss_30C->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

void fn_1_1460(Vec *dir)
{
    M774LIGHT *work = lbl_1_bss_30C->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

Vec *fn_1_14C8(void)
{
    M774LIGHT *work = lbl_1_bss_30C->data;

    return &work->dir;
}

void fn_1_14F0(s32 r, s32 g, s32 b, s32 a)
{
    M774LIGHT *work = lbl_1_bss_30C->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}

void fn_1_1574(HUPROCESS *objman, M774FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M774FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_1674);
    lbl_1_bss_308 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    for (i = 0; table->layer != -1; i++, table++) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_16CC);
    }
}

void fn_1_1674(OMOBJ *obj)
{
    M774LIGHT *work = lbl_1_bss_308->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_16CC(s16 layer)
{
    M774FOGWORK *work = lbl_1_bss_308->data;
    M774FOG *entry = work->table;
    f32 fov;
    f32 near;
    f32 far;
    f32 end;

    for (; entry->layer != -1; entry++) {
        if (entry->layer == layer) {
            Hu3DCameraPerspectiveGet(entry->cam, &fov, &near, &far);
            end = entry->start + work->scale * (entry->end - entry->start);
            GXSetFog(entry->type, entry->start, end, near, far, entry->color);
            break;
        }
    }
}

void fn_1_17C0(void (*func)(OMOBJ *obj))
{
    M774FOGWORK *work;

    if (lbl_1_bss_308 != NULL) {
        work = lbl_1_bss_308->data;
        work->update = func;
    }
}

void fn_1_1800(f32 scale)
{
    M774FOGWORK *work;

    if (lbl_1_bss_308 != NULL) {
        work = lbl_1_bss_308->data;
        work->scale = scale;
    }
}

void fn_1_1840(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    OMOBJ *obj;
    M774CAMWORK *work;
    M774CAM *cam;
    s32 i;
    u32 bit;
    s32 last = 0;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_1BAC);
    lbl_1_bss_304 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 20.0f;
    work->shadowColor = lbl_1_data_10C;
    if (lbl_1_bss_30C == NULL) {
        work->lightDir = lbl_1_data_100;
    } else {
        work->lightDir = *fn_1_14C8();
    }
    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            last = i + 1;
            cam = &work->cam[i];
            cam->view = *view;
            cam->viewEnd = *view;
            cam->eye = view->center;
            cam->eye.z = cam->eye.z - 1000.0;
            cam->up.x = cam->up.z = 0.0f;
            cam->up.y = 1.0f;
            cam->target = view->center;
            cam->fov = fov;
            cam->near = nearZ;
            cam->far = farZ;
            cam->aspect = 1.2f;
            cam->viewport[0] = cam->scissor[0] = 0.0f;
            cam->viewport[1] = cam->scissor[1] = 0.0f;
            cam->viewport[2] = cam->scissor[2] = 640.0f;
            cam->viewport[3] = cam->scissor[3] = 480.0f;
        }
    }
    Hu3DCameraCreate(mask);
    Hu3DCameraPerspectiveSet(mask, fov, nearZ, farZ, 1.2f);
    omCameraViewSetMulti(mask, view);
    obj = omAddObjEx(objman, 0x1D, 0, 0, -1, omOutViewMulti);
    obj->work[0] = last;
    omOutViewMulti(obj);
}

void fn_1_1BAC(OMOBJ *obj)
{
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 i;
    s32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (work->mask & bit) {
            cam = &work->cam[i];
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            if (work->shadowScale > 0.0) {
                fn_1_229C(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_1DC0(obj, bit, i);
            }
            if (work->update != NULL) {
                work->update(obj, bit, i);
            }
            CenterM[i] = cam->view.center;
            CRotM[i] = cam->view.rot;
            CZoomM[i] = cam->view.zoom;
            Hu3DCameraPerspectiveSet(bit, cam->fov, cam->near, cam->far, cam->aspect);
            Hu3DCameraViewportSet(bit, cam->viewport[0], cam->viewport[1], cam->viewport[2], cam->viewport[3], 0.0f, 1.0f);
            Hu3DCameraScissorSet(bit, (u32)cam->scissor[0], (u32)cam->scissor[1], (u32)cam->scissor[2],
                (u32)cam->scissor[3]);
        }
    }
}

void fn_1_1DC0(OMOBJ *obj, s32 mask, s32 idx)
{
    M774CAMWORK *work = obj->data;
    M774CAM *cam = &work->cam[idx];

    fn_1_1EB8(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}

/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */
void fn_1_1EB8(OMOBJ *obj, s32 mask, s32 idx)
{
    M774CAMWORK *work = obj->data;
    M774CAM *cam = &work->cam[idx];
    Vec d;
    f32 distXZ;
    f32 dist;

    CenterM[idx] = cam->target;
    d.x = cam->eye.x - cam->target.x;
    d.y = cam->eye.y - cam->target.y;
    d.z = cam->eye.z - cam->target.z;
    distXZ = d.x * d.x + d.z * d.z;
    CRotM[idx].x = 180.0 * (atan2(-d.y, sqrtf(distXZ)) / M_PI);
    CRotM[idx].y = 180.0 * (atan2(d.x, d.z) / M_PI);
    CRotM[idx].z = 0.0f;
    dist = d.z * d.z + (d.x * d.x + d.y * d.y);
    CZoomM[idx] = sqrtf(dist);
    cam->view.center = CenterM[idx];
    cam->view.rot = CRotM[idx];
    cam->view.zoom = CZoomM[idx];
}

/* Creates the shadow camera for a camera mask: looks along dir at target from a distance at which a view of `size` fits. */
static inline f32 m770Tanf(f32 x) { return (f32)tan((f64)x); }

void fn_1_229C(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    Vec *up = (Vec *)lbl_1_rodata_A0;
    f32 half;
    f32 dist;

    half = M_PI * (fov / 2.0f) / 180.0;
    dist = size / m770Tanf(half);
    PSVECNormalize(dir, &norm);
    PSVECScale(&norm, &pos, dist);
    PSVECSubtract(target, &pos, &pos);
    if (fabs(norm.y) > 0.5) {
        up++;
    }
    Hu3DShadowMultiCreate(fov, dist - size, dist + size, mask);
    Hu3DShadowMultiPosSet(&pos, up, target, mask);
    Hu3DShadowMultiSizeSet(0x1E0, mask);
    Hu3DShadowMultiTPLvlSet(0.4f, mask);
}

s32 fn_1_2448(u32 mask)
{
    s32 i;

    for (i = 0; i < 16; i++, mask >>= 1) {
        if (mask & 1) {
            return i;
        }
    }
    return 0;
}

u32 fn_1_248C(void)
{
    M774CAMWORK *work = lbl_1_bss_304->data;

    return work->mask;
}

#pragma dont_inline on
M774CAM *fn_1_24B4(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAM *ret = NULL;
    M774CAMWORK *work;
    u32 m;
    s32 i;
    s32 idx;

    if (obj != NULL) {
        work = obj->data;
        m = mask;
        for (i = 0; i < 16; m >>= 1) {
            if (m & 1) {
                idx = i;
                goto found;
            }
            i++;
        }
        idx = 0;
found:
        ret = &work->cam[idx];
    }
    return ret;
}
#pragma dont_inline reset

void fn_1_2544(M774CAMFUNC func)
{
    M774CAMWORK *work = lbl_1_bss_304->data;

    work->update = func;
}

void fn_1_256C(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->aspect = aspect;
        }
    }
}

void fn_1_25E0(s32 mask, f32 x, f32 y, f32 w, f32 h)
{
    f32 shrinkW;
    f32 shrinkH;
    f32 offX;
    f32 offY;

    offX = 0.0f;
    offY = 0.0f;
    shrinkW = 32.0 * (1.0 - w / 640.0f);
    shrinkH = 80.0 * (1.0 - h / 480.0f);

    if (x + 0.5 * w >= 320.0) {
        offX = -shrinkW;
    }
    if (y + 0.5 * h >= 240.0) {
        offY = -shrinkH;
    }
    fn_1_27A8(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_2828(mask, x, y, w, h);
}

void fn_1_27A8(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->viewport[0] = x;
            cam->viewport[1] = y;
            cam->viewport[2] = w;
            cam->viewport[3] = h;
        }
    }
}

void fn_1_2828(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->scissor[0] = x;
            cam->scissor[1] = y;
            cam->scissor[2] = w;
            cam->scissor[3] = h;
        }
    }
}

void fn_1_28A8(f32 v)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;

    work->unk8 = v;
}

void fn_1_28D8(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}

Vec *fn_1_2928(void)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;

    return &work->lightDir;
}

void fn_1_2958(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}

/* Update the cameras in mask: read pose and projection from Hu3D, then derive the center/rot/zoom view. */
void fn_1_2990(s32 mask, s32 model)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;
    M774CAMWORK *w;
    M774CAM *cam;
    M774CAM *c;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            Hu3DModelCameraInfoSet(model, bit);
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            w = obj->data;
            c = &w->cam[i];
            CenterM[i] = c->target;
            d.x = c->eye.x - c->target.x;
            d.y = c->eye.y - c->target.y;
            d.z = c->eye.z - c->target.z;
            distXZ = d.x * d.x + d.z * d.z;
            CRotM[i].x = 180.0 * (atan2(-d.y, sqrtf(distXZ)) / M_PI);
            CRotM[i].y = 180.0 * (atan2(d.x, d.z) / M_PI);
            CRotM[i].z = 0.0f;
            dist = d.z * d.z + (d.x * d.x + d.y * d.y);
            CZoomM[i] = sqrtf(dist);
            c->view.center = CenterM[i];
            c->view.rot = CRotM[i];
            c->view.zoom = CZoomM[i];
        }
    }
}

void fn_1_2DE4(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;
    M774CAM *cam;
    s32 motion;
    s32 i;
    u32 bit;

    motion = Hu3DMotionCreate(data);
    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->motion = motion;
            cam->model = Hu3DModelCameraCreate(motion, bit);
            Hu3DCameraMotionStart(cam->model, bit);
            cam->active = 1;
        }
    }
}

/* Finish the camera motion of every active camera in mask: derive the final view, kill the motion model. */
void fn_1_2E9C(s32 mask)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;
    M774CAMWORK *w;
    M774CAM *cam;
    M774CAM *c;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            if (cam->active != 0) {
                w = obj->data;
                c = &w->cam[i];
                CenterM[i] = c->target;
                d.x = c->eye.x - c->target.x;
                d.y = c->eye.y - c->target.y;
                d.z = c->eye.z - c->target.z;
                distXZ = d.x * d.x + d.z * d.z;
                CRotM[i].x = 180.0 * (atan2(-d.y, sqrtf(distXZ)) / M_PI);
                CRotM[i].y = 180.0 * (atan2(d.x, d.z) / M_PI);
                CRotM[i].z = 0.0f;
                dist = d.z * d.z + (d.x * d.x + d.y * d.y);
                CZoomM[i] = sqrtf(dist);
                c->view.center = CenterM[i];
                c->view.rot = CRotM[i];
                c->view.zoom = CZoomM[i];
                Hu3DModelKill(cam->model);
                cam->viewEnd.center = CenterM[i];
                cam->viewEnd.rot = CRotM[i];
                cam->viewEnd.zoom = CZoomM[i];
                cam->active = 0;
            }
        }
    }
}

s32 fn_1_333C(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_304;
    M774CAMWORK *work = obj->data;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if ((mask & bit) && work->cam[i].active != 0) {
            return 1;
        }
    }
    return 0;
}

/* Camera fit parameters: look direction (target), up, vertical fov and viewport size with margins (pixels). */
typedef struct M770FitParams_s {
    /* 0x00 */ Vec direction;
    /* 0x0C */ Vec up;
    /* 0x18 */ f32 fov;
    /* 0x1C */ s32 width;
    /* 0x20 */ s32 height;
    /* 0x24 */ s32 marginX;
    /* 0x28 */ s32 marginY;
} M770FITPARAMS;

/* A sphere the camera must keep in view; `mask` selects which cameras it applies to. */
typedef struct M770FitSphere_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ Vec center;
    /* 0x10 */ f32 radius;
} M770FITSPHERE; /* size 0x14 */

#define M770_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M770_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))

/* Finds the camera position (written to out) from which all spheres selected by `mask` fit the viewport looking
 * along params->direction. Returns the camera distance. */
f64 fn_1_33C0(u32 mask, M770FITPARAMS *params, M770FITSPHERE *spheres, s32 count, Vec *out)
{
    Mtx view;
    Mtx inverse;
    Vec lower;
    Vec upper;
    Vec origin = { 0.0f, 0.0f, 0.0f };
    f64 nearZ;
    f64 extentX;
    f64 extentY;
    f64 slopeX;
    f64 slopeY;
    f64 distanceX;
    f64 distanceY;
    f64 tangent;
    f64 distance;
    M770FITSPHERE *sphere;
    s32 i;

    C_MTXLookAt(view, &origin, &params->up, &params->direction);
    PSMTXInverse(view, inverse);
    {
        f64 aspect = (f64)params->width / params->height;
        tangent = tan(params->fov / 2.0f);
        slopeX = aspect * (tangent * ((f64)(params->width - 2 * params->marginX) / params->width));
        slopeY = tangent * ((f64)(params->height - 2 * params->marginY) / params->height);
    }
    sphere = spheres;
    for (i = 1; i < count; i++, sphere++) {
        if ((mask & sphere->mask) != 0) {
            break;
        }
    }
    if (i > count) {
        return 1000.0;
    }
    PSMTXMultVecSR(view, &sphere->center, &lower);
    upper = lower;
    nearZ = lower.z - sphere->radius;
    sphere++;
    for (i = 1; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            nearZ = M770_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M770_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M770_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M770_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M770_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M770_FIT_MAX(distanceX, distanceY);
    if (distanceX > distanceY) {
        f64 height = (upper.x - lower.x) * (slopeY / slopeX);
        upper.y = lower.y + height;
    }
    {
        Vec center;
        Vec offset;

        center.x = (lower.x + upper.x) / 2.0f;
        center.y = (lower.y + upper.y) / 2.0f;
        center.z = nearZ;
        PSMTXMultVecSR(inverse, &center, &center);
        PSVECNormalize(&params->direction, &offset);
        PSVECScale(&offset, &offset, distance);
        PSVECSubtract(&center, &offset, out);
    }
    return distance;
}

void fn_1_396C(HUPROCESS *objman, void *data)
{
    OMOBJ *obj;
    M774SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_3A08);
    lbl_1_bss_300 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774SNDWORK));
    work->table = data;
    fn_1_3A70(obj);
}

void fn_1_3A08(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_300->data;

    fn_1_3AC8(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}

void fn_1_3A70(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_300->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->active = -1;
    }
}

/* Sound queue manager: drops finished sounds, updates pan and volume of the others. */
void fn_1_3AC8(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_300->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active != -1) {
            if (HuAudFXStatusGet(snd->active) != 2) {
                snd->active = -1;
            } else {
                if (snd->d != 0) {
                    HuAudFXPanning(snd->active, (s16)fn_1_3D4C(snd->c, (Vec *)snd->f));
                }
                if (snd->e != 0) {
                    HuAudFXVolSet(snd->active, (s16)fn_1_3F6C(snd->c, (Vec *)snd->f));
                }
            }
        }
    }
}

void fn_1_3B98(void (*func)(OMOBJ *obj))
{
    M774FOGWORK *work;

    if (lbl_1_bss_300 != NULL) {
        work = lbl_1_bss_300->data;
        work->update = func;
    }
}

void fn_1_3BD8(f32 x)
{
    fn_1_3C04(1, x);
}

/* Pan (0..127) for the camera mask from a screen X already scaled into the viewport. */
s32 fn_1_3C04(s32 mask, f32 x)
{
    M774SNDWORK *work;
    M774SNDRANGE *range;
    s32 pan = 0x40;

    if (lbl_1_bss_300 != NULL) {
        work = lbl_1_bss_300->data;
        for (range = work->table; range->mask != 0; range++) {
            if (range->mask & mask) {
                x *= (range->panMax - range->panMin) / 576.0f;
                pan = range->panMin + x;
                if (pan < range->panMin) {
                    pan = range->panMin;
                }
                if (pan > range->panMax) {
                    pan = range->panMax;
                }
                break;
            }
        }
    }
    return pan;
}

#pragma dont_inline on
s32 fn_1_3D20(Vec *pos)
{
    return fn_1_3D4C(1, pos);
}
#pragma dont_inline reset

/* Pan (0..127) of a world position for the camera mask, from its screen X. */
s32 fn_1_3D4C(s32 mask, Vec *pos)
{
    M774CAMWORK *camWork = lbl_1_bss_304->data;
    M774CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_2448(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_3C04(mask, x);
}

#pragma dont_inline on
s32 fn_1_3F40(Vec *pos)
{
    return fn_1_3F6C(1, pos);
}
#pragma dont_inline reset

/* Volume (0..127) of a world position for the camera mask, from its distance to the camera. */
s32 fn_1_3F6C(s32 mask, Vec *pos)
{
    M774SNDWORK *work;
    M774CAMWORK *camWork;
    M774CAM *cam;
    M774SNDRANGE *range;
    Mtx mtx;
    Vec local;
    f32 dist;
    f32 factor;
    s32 vol = 127;

    if (lbl_1_bss_300 != NULL) {
        work = lbl_1_bss_300->data;
        camWork = lbl_1_bss_304->data;
        cam = &camWork->cam[fn_1_2448(mask)];
        for (range = work->table; range->mask != 0; range++) {
            if (range->mask & mask) {
                C_MTXLookAt(mtx, &cam->eye, &cam->up, &cam->target);
                PSMTXMultVec(mtx, pos, &local);
                dist = -local.z;
                if (dist < range->distMid) {
                    factor = (range->distMid - dist) / (range->distMid - range->distNear);
                    factor *= range->volMax - range->volMid;
                    vol = range->volMid + factor;
                } else {
                    factor = (dist - range->distMid) / (range->distFar - range->distMid);
                    factor *= range->volMid - range->volMin;
                    vol = range->volMid - factor;
                }
                if (vol < range->volMin) {
                    vol = range->volMin;
                }
                if (vol > range->volMax) {
                    vol = range->volMax;
                }
                break;
            }
        }
    }
    return vol;
}

#pragma dont_inline on
s32 fn_1_41D0(s32 effect, Vec *pos)
{
    return fn_1_4204(1, effect, pos);
}
#pragma dont_inline reset

/* Plays a sound effect once per camera in the mask with both pan and volume taken from the position; returns the last handle. */
s32 fn_1_4204(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_3F6C(bit, pos), fn_1_3D4C(bit, pos));
        }
    }
    return handle;
}

#pragma dont_inline on
void fn_1_46A4(s32 effect, Vec *pos)
{
    fn_1_46D8(1, effect, pos);
}
#pragma dont_inline reset

/* Plays a sound effect once per camera in the mask, panned by the position; returns the last handle. */
s32 fn_1_46D8(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayPan(effect, fn_1_3D4C(bit, pos));
        }
    }
    return handle;
}

void fn_1_4918(s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_495C(1, effect, pos, panOn, volOn);
}

/* Play an effect per camera in mask and queue it so fn_1_3AC8 keeps updating its pan and volume. */
s32 fn_1_495C(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_3D4C(bit, pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_3F6C(bit, pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_4EA4(bit, effect, handle, pos, panOn, volOn);
        }
    }
    return handle;
}

#pragma dont_inline on
void fn_1_4E58(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_4EA4(1, effect, handle, pos, panOn, volOn);
}
#pragma dont_inline reset

void fn_1_4EA4(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    M774SNDWORK *work = lbl_1_bss_300->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active == -1) {
            snd->active = handle;
            snd->b = effect;
            snd->c = mask;
            snd->d = panOn;
            snd->e = volOn;
            snd->f = pos;
            return;
        }
    }
}

void fn_1_4F1C(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_1C0[i] = -1;
        lbl_1_bss_80[i] = -1;
    }
}

s32 fn_1_4F74(s32 key)
{
    s32 i;
    s32 cur;

    if (key != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_1C0[i];
            if (key == cur) {
                return i;
            }
            if (cur == -1) {
                lbl_1_bss_1C0[i] = key;
                return i;
            }
        }
    }
    return -1;
}

#pragma dont_inline on
s32 fn_1_4FF8(s32 dataNum)
{
    s32 slot;
    s32 model;
    s32 i;
    s32 cur;
    s32 found;

    if (dataNum != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_1C0[i];
            if (dataNum == cur) {
                found = i;
                goto done;
            }
            if (cur == -1) {
                lbl_1_bss_1C0[i] = dataNum;
                found = i;
                goto done;
            }
        }
    }
    found = -1;
done:
    slot = found;
    if (slot >= 0) {
        model = lbl_1_bss_80[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_80[slot] = model;
            return model;
        }
        return Hu3DModelLink(model);
    }
    return -1;
}
#pragma dont_inline reset

s32 fn_1_5100(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;

    slot = fn_1_4F74(dataNum);
    if (slot >= 0) {
        motion = lbl_1_bss_80[slot];
        if (motion == -1) {
            motion = (s16)Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_80[slot] = motion;
            return motion;
        }
        return motion;
    }
    return -1;
}

/* Queue a sound request in the first free slot. */
#pragma dont_inline on
/* Interpolates angle a toward b by t along the shortest way, result in [0, 360). */
f32 fn_1_5210(f32 a, f32 b, f32 t)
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

#pragma dont_inline on
/* Shortest signed angle from a to b, in [-180, 180]. */
f32 fn_1_532C(f32 a, f32 b)
{
    f32 diff;
    f32 diff2;

    diff = fmod(b - a, 360.0);
    diff2 = diff;
    if (diff2 < 0.0f) {
        diff2 += 360.0f;
    }
    if (diff2 > 180.0f) {
        diff2 -= 360.0f;
    }
    return diff2;
}
#pragma dont_inline reset

#pragma dont_inline on
f32 fn_1_53E0(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}
#pragma dont_inline reset

f32 fn_1_547C(Vec *a, Vec *b)
{
    f32 ang3;
    f32 dz;
    f32 dx;
    f32 ang;
    f32 ang2;

    dx = b->x - a->x;
    dz = b->z - a->z;
    ang = 180.0 * (atan2(dx, dz) / M_PI);
    ang2 = ang;
    ang3 = ang2;
    if (ang3 < 0.0f) {
        ang3 += 360.0f;
    }
    return ang3;
}

/* Distance between a and b in the XZ plane. */
f32 fn_1_5578(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}

#pragma dont_inline on
void fn_1_56E4(Vec *a, Vec *b, f32 t, Vec *out)
{
    out->x = a->x + t * (b->x - a->x);
    out->y = a->y + t * (b->y - a->y);
    out->z = a->z + t * (b->z - a->z);
}
#pragma dont_inline reset

/* Closest points between two segments (first and second), returns nonzero when they touch. */
s32 fn_1_5AA8(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest)
{
    Vec firstDirection;
    Vec secondDirection;
    Vec offset;
    f32 ratio = 0.0f;
    f32 firstLengthSquared;
    f32 secondLengthSquared;
    f32 directionDot;
    f32 denominator;
    f32 offsetDot;
    f32 reverseOffsetDot;
    f32 firstRatio;
    f32 secondRatio;

    PSVECSubtract(firstEnd, firstStart, &firstDirection);
    PSVECSubtract(secondEnd, secondStart, &secondDirection);
    firstLengthSquared = PSVECSquareMag(&firstDirection);
    secondLengthSquared = PSVECSquareMag(&secondDirection);
    if (firstLengthSquared < 0.010000001f) {
        *firstClosest = *firstStart;
        fn_1_5DDC(secondStart, &secondDirection, firstStart, 0, secondClosest, &ratio);
    } else if (secondLengthSquared < 0.010000001f) {
        *secondClosest = *secondStart;
        fn_1_5DDC(firstStart, &firstDirection, secondStart, 0, firstClosest, &ratio);
    } else {
        PSVECSubtract(secondStart, firstStart, &offset);
        directionDot = -PSVECDotProduct(&firstDirection, &secondDirection);
        denominator = (firstLengthSquared * secondLengthSquared) - (directionDot * directionDot);
        if (fabs(denominator) < 0.10000000149011612) {
            fn_1_5F80(firstStart, firstEnd, &firstDirection, secondStart, secondEnd, &secondDirection, firstClosest,
                secondClosest);
        } else {
            offsetDot = PSVECDotProduct(&firstDirection, &offset);
            reverseOffsetDot = -PSVECDotProduct(&secondDirection, &offset);
            secondRatio = ((firstLengthSquared * reverseOffsetDot) - (offsetDot * directionDot)) / denominator;
            firstRatio = (offsetDot - (directionDot * secondRatio)) / firstLengthSquared;
            PSVECScale(&firstDirection, firstClosest, firstRatio);
            PSVECAdd(firstClosest, firstStart, firstClosest);
            PSVECScale(&secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            if (firstRatio < 0.0f || firstRatio > 1.0f || secondRatio < 0.0f || secondRatio > 1.0f) {
                fn_1_6490(firstStart, &firstDirection, secondStart, &secondDirection, firstRatio, secondRatio,
                    firstClosest, secondClosest);
            }
        }
    }
    return PSVECSquareDistance(firstClosest, secondClosest) < 0.010000001f;
}

/* Projects a point onto a segment (origin, direction), optionally clamping the fraction to 0..1. */
void fn_1_5DDC(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio)
{
    Vec offset;
    f32 squaredLength;

    squaredLength = PSVECSquareMag(direction);
    if (squaredLength < 0.010000001f) {
        *result = *origin;
        return;
    }

    PSVECSubtract(point, origin, &offset);
    *ratio = PSVECDotProduct(direction, &offset) / squaredLength;
    if (clampResult == 0) {
        *ratio = 0.0f > (1.0f < *ratio ? 1.0f : *ratio) ? 0.0f : (1.0f < *ratio ? 1.0f : *ratio);
    }
    PSVECScale(direction, result, *ratio);
    PSVECAdd(result, origin, result);
}

typedef struct M770ProjRatios_s {
    f32 start;
    f32 end;
} M770PROJRATIOS;

/* Closest points of two nearly parallel segments, from the projections of the second segment's endpoints. */
void fn_1_5F80(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest)
{
    Vec secondEndProjection;
    M770PROJRATIOS ratios;
    f32 middleRatio;

    fn_1_5DDC(firstStart, firstDirection, secondStart, 1, firstClosest, &ratios.start);
    fn_1_5DDC(firstStart, firstDirection, secondEnd, 1, &secondEndProjection, &ratios.end);

    if (ratios.start < 0.0f && ratios.end < 0.0f) {
        *firstClosest = *firstStart;
        if (ratios.start < ratios.end) {
            *secondClosest = *secondEnd;
        } else {
            *secondClosest = *secondStart;
        }
    } else if (ratios.start > 1.0f && ratios.end > 1.0f) {
        *firstClosest = *firstEnd;
        if (ratios.start < ratios.end) {
            *secondClosest = *secondStart;
        } else {
            *secondClosest = *secondEnd;
        }
    } else {
        middleRatio = 0.5f
            * ((0.0f > (1.0f < ratios.start ? 1.0f : ratios.start) ? 0.0f : (1.0f < ratios.start ? 1.0f : ratios.start))
                + (0.0f > (1.0f < ratios.end ? 1.0f : ratios.end) ? 0.0f : (1.0f < ratios.end ? 1.0f : ratios.end)));
        PSVECScale(firstDirection, firstClosest, middleRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);

        fn_1_5DDC(secondStart, secondDirection, firstClosest, 1, secondClosest, &middleRatio);
    }
}

#define M770_CLAMP01(x) (0.0f > (1.0f < (x) ? 1.0f : (x)) ? 0.0f : (1.0f < (x) ? 1.0f : (x)))

/* Refines the closest points of two segments whose ratios (firstRatio, secondRatio) fell outside 0..1: clamps one
 * ratio, re-projects onto the other segment, clamps again. Degenerate (zero length) segments use their start. */
void fn_1_6490(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest)
{
    if ((firstRatio < 0.0f || firstRatio > 1.0f) && (secondRatio < 0.0f || secondRatio > 1.0f)) {
        firstRatio = M770_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_5DDC(secondStart, secondDirection, firstClosest, 1, secondClosest, &secondRatio);
        if (secondRatio < 0.0f || secondRatio > 1.0f) {
            secondRatio = M770_CLAMP01(secondRatio);
            PSVECScale(secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            fn_1_5DDC(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
            fn_1_5DDC(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
        }
    } else if (firstRatio < 0.0f || firstRatio > 1.0f) {
        firstRatio = M770_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_5DDC(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
    } else if (secondRatio < 0.0f || secondRatio > 1.0f) {
        secondRatio = M770_CLAMP01(secondRatio);
        PSVECScale(secondDirection, secondClosest, secondRatio);
        PSVECAdd(secondClosest, secondStart, secondClosest);
        fn_1_5DDC(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
    }
}

/* Object setup for the racers: the manager object, then one racer object per player. */
void fn_1_6DDC(HUPROCESS *objman)
{
    OMOBJ *obj;
    s32 i;

    lbl_1_bss_37C = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_6F4C);
    fn_1_6EFC(lbl_1_bss_37C);
    omMakeGroupEx(objman, 0, 4);
    for (i = 0; i < 4; i++) {
        obj = lbl_1_bss_36C[i] = omAddObjEx(objman, 0xA, 1, 9, 0, fn_1_7100);
        obj->work[0] = i;
        obj->work[1] = i;
        obj->work[2] = i;
        fn_1_FF0(i, i, GwPlayerConf[i].charNo);
    }
}

void fn_1_6ED8(void)
{
    CharModelKill(-1);
}

void fn_1_6EFC(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_31C[i] = NULL;
    }
    lbl_1_bss_318 = 0;
}

void fn_1_6F4C(OMOBJ *obj)
{
    M774RACER *racer;
    s32 i;

    if (lbl_1_bss_318 == 0) {
        lbl_1_bss_318 = 1;
    }
    for (i = 0; i < 4; i++) {
        racer = lbl_1_bss_31C[i];
        if (racer != NULL) {
            fn_1_6FF8(racer);
            if (racer->stunTimer > 0) {
                racer->stunTimer--;
            }
            fn_1_9110(racer);
        }
    }
}

void fn_1_6FF8(M774RACER *racer)
{
}

/* Put a racer in the first free slot of the racer table and place it on its start position. */
void fn_1_6FFC(M774RACER *racer)
{
    s32 i;
    s32 slot;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_31C[i] == NULL) {
            lbl_1_bss_31C[i] = racer;
            slot = racer->slot;
            racer->pos = lbl_1_data_1A0[slot];
            racer->pos.y += racer->body.radius;
            racer->body.lastPos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_1D0[slot];
            racer->baseDir = lbl_1_data_1E0[slot];
            return;
        }
    }
}

/* Racer object init: allocates the racer work, creates the character model and motions, registers the collision body. */
void fn_1_7100(OMOBJ *obj)
{
    M770RACER *racer;
    M774BODY *body;
    M770RACER *data;
    M770PARAMS *params;
    M770TUNE *tab;
    s32 i;
    s32 charNo;
    s32 k;
    s32 playerNo;
    s32 model;
    s32 racerNo;
    s32 pslot;
    s32 slot;
    s32 mot;

    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M770RACER), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M770RACER));
    obj->stat |= 0x100;
    racer = data;
    data->playerNo = playerNo = obj->work[0];
    data->charNo = charNo = GwPlayerConf[playerNo].charNo;
    racer->racerNo = racerNo = obj->work[1];
    racer->slot = slot = obj->work[2];
    racer->side = slot & 1;
    racer->active = 1;
    racer->camMask = fn_1_FA4(racerNo);
    racer->iscom = GwPlayerConf[playerNo].iscom;
    racer->dif = GwPlayerConf[playerNo].dif & 3;
    racer->comState = 0;
    model = CharModelCreate(charNo, 2);
    *obj->mdlId = model;
    Hu3DModelCameraSet(model, racer->camMask);
    Hu3DModelLayerSet(model, 3);
    Hu3DModelShadowSet(model);
    CharEffectLayerSet(5);
    for (i = 0; i < 9; i++) {
        mot = CharMotionCreate(charNo, lbl_1_data_110[i]);
        obj->mtnId[i] = mot;
    }
    CharMotionDataClose(charNo);
    racer->motion = -1;
    fn_1_8048(obj, 0);
    params = &racer->params;
    *params = lbl_1_data_23C;
    tab = lbl_1_data_28C;
    params->height = CharModelHeightGet(charNo);
    for (; tab->charNo >= 0; tab++) {
        if ((u32)tab->charNo == charNo) {
            params->hitOfs = tab->hitOfs;
            break;
        }
    }
    body = &racer->body;
    body->active = 1;
    body->mask = fn_1_FB0(racerNo);
    body->type = 0;
    body->id = playerNo;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_7F10;
    body->hit = fn_1_90B4;
    body->pos = &racer->pos;
    body->vel = &racer->vel;
    body->lastPos = *body->pos;
    body->radius = 50.0f;
    body->unk4C = 0.0f;
    body->height = params->height;
    body->unk54 = 0.0f;
    ((M770RACER *)body)->bodyRacerNo = racerNo;
    fn_1_FC10(body);
    for (k = 0; k < 4; k++) {
        if (lbl_1_bss_31C[k] == NULL) {
            lbl_1_bss_31C[k] = racer;
            racer->pos = lbl_1_data_1A0[pslot = racer->slot];
            racer->pos.y += racer->body.radius;
            racer->body.lastPos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_1D0[pslot];
            racer->baseDir = lbl_1_data_1E0[pslot];
            break;
        }
    }
    data->state = 0;
    data->volOn = 1;
    obj->objFunc = fn_1_74D8;
}

void fn_1_74D8(OMOBJ *obj)
{
    M774RACER *racer;
    M774RACER *racer2;
    M770PARAMS *params;

    racer = obj->data;
    racer2 = racer;
    params = &racer2->params;
    fn_1_96BC(racer2);
    fn_1_7F6C(racer2);
    racer2->motionEnd = fn_1_81D4(obj);
    switch (racer->state) {
        case 0:
            if (fn_1_7624(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 1:
            if (fn_1_76C0(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 2:
            if (fn_1_7AE0(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 3:
            if (fn_1_7C74(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
    }
    fn_1_7FE0(obj);
    PSVECAdd(&racer2->pos, &racer2->vel, &racer2->pos);
    fn_1_7D8C(obj);
}

/* State 0: wait for the race (mode 5). */
s32 fn_1_7624(M774RACER *racer)
{
    M770PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
        case 1:
            if (MgSeqModeGet() != 5) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    fn_1_8260(racer);
    return done;
}

/* State 1: reads the controller (or runs the COM) until the game ends. */
s32 fn_1_76C0(M770RACER *p)
{
    M770PARAMS *params = &p->params;
    s32 done = 0;
    M770RACER *p2;
    s32 pad;
    f32 sx;
    f32 sy;
    f32 ang;
    f32 angMod;
    f32 angMod2;

    switch (p->step) {
        case 0:
            p->step++;
            p->timer = 0;
        case 1:
            if (MgSeqModeGet() == MGSEQ_MODE_FINISH) {
                p->step++;
                p->timer = 0;
                break;
            }
            if (p->iscom != 0) {
                fn_1_912C(p);
            } else if (p->active != 0) {
                p2 = p;
                if (fn_1_FD8(p2->playerNo) < 0) {
                    pad = GwPlayerConf[p2->playerNo].padNo;
                    sx = HuPadStkX[pad];
                    sy = -HuPadStkY[pad];
                    p->padBtn = HuPadBtn[pad];
                    p->padDown = HuPadBtnDown[pad];
                    p->dir = 180.0 * (atan2(sx, sy) / M_PI);
                    p->speed = 0.017857144f * sqrtf(sx * sx + sy * sy);
                    if (p->speed > 1.0f) {
                        p->speed = 1.0f;
                    }
                    ang = p->dir + CRotM[0].y;
                    angMod = fmod(ang, 360.0);
                    angMod2 = angMod;
                    p->dir = angMod2;
                }
            }
            break;
        case 2:
            if (MgSeqModeGet() == 5) {
                break;
            }
            p->step++;
            p->timer = 0;
            p->stunTimer = 6000;
        case 3:
            if (++p->timer < 10) {
                break;
            }
            p->step++;
            p->timer = 0;
        default:
            done = 1;
            break;
    }
    fn_1_8260(p);
    return done;
}

/* State 2: after the game, wait for flag 6 then move to the finish positions. */
s32 fn_1_7AE0(M770RACER *racer)
{
    M770PARAMS *params = &racer->params;
    s32 done = 0;
    s32 slot;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->stunTimer = 6000;
        case 1:
            fn_1_8260(racer);
            if (fn_1_F54(6) == 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            slot = racer->slot;
            racer->pos = lbl_1_data_1F0[slot];
            racer->pos.y += racer->body.radius;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_220[slot];
            racer->rot.x = racer->rot.z = 0.0f;
            racer->body.active = 0;
            fn_1_7F88(racer, params->motIdle, 1.0f);
            if (racer->active != 0) {
                M770RACER *p = racer;

                fn_1_1020(p->playerNo);
            }
        case 2:
            if (MgSeqModeGet() != 8) {
                break;
            }
            if (fn_1_1040() == 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

s32 fn_1_7C74(M774RACER *racer)
{
    M770PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_FD8(racer->racerNo) >= 0) {
                fn_1_7F88(racer, params->motResultWin, 1.0f);
            } else {
                fn_1_7F88(racer, params->motResultLose, 1.0f);
            }
            if (racer->active != 0) {
                M774RACER *p = racer;

                p->volOn = 0;
                CharModelVoiceVolSet(p->charNo, 0x7F);
            }
            racer->step++;
            racer->timer = 0;
            break;
        case 1:
            if (++racer->timer < 0x5A) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

/* Racer sound update: finishes motion shifts, then pans (and optionally fades) the character voice by screen position. */
void fn_1_7D8C(OMOBJ *obj)
{
    M770RACER *racer = obj->data;
    M770RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    racer->voiceTick++;
    if (racer2->attr & 0x40000001) {
        if ((s16)CharMotionShiftIDGet(racer->charNo) < 0) {
            CharModelAttrSet(racer->charNo, 0x40000001);
            racer2->attr &= ~0x40000001;
        }
    }
    if (racer2->busy != 0) {
        if (fn_1_81D4(obj) != 0) {
            racer2->busy = 0;
        }
    }
    CharModelVoicePanSet(racer->charNo, fn_1_3D20(&racer2->pos));
    if (racer->volOn != 0) {
        CharModelVoiceVolSet(racer->charNo, fn_1_3F40(&racer2->pos));
    }
}

void fn_1_7E9C(OMOBJ *obj, s32 se)
{
    M774RACER *racer;
    M774RACER *p;
    s32 handle;

    racer = obj->data;
    p = racer;
    handle = CharFXPlayPan(racer->charNo, se, fn_1_3D20(&p->pos));
    fn_1_4E58(se, handle, &p->pos, 1, 0);
}

void fn_1_7F10(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    Vec pos;

    fn_1_96F0(racer2, model);
}

/* Clears the requested motion (speed back to 1). */
#pragma dont_inline on
void fn_1_7F6C(M774RACER *racer)
{
    racer->reqMotion = -1;
    racer->reqSpeed = 1.0f;
}
#pragma dont_inline reset

/* Requests racer motion number `motion` at `speed`. */
#pragma dont_inline on
void fn_1_7F88(M774RACER *racer, s32 motion, f32 speed)
{
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}
#pragma dont_inline reset

void fn_1_7F94(M774RACER *racer, s32 motion, f32 speed)
{
    if (speed < 0.8) {
        speed = 0.8f;
    }
    if (speed > 2.0) {
        speed = 2.0f;
    }
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}

void fn_1_7FE0(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_8048(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}

void fn_1_8048(OMOBJ *obj, s32 motion)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        racer2->motion = -1;
    } else if (racer2->motion != motion && motion < 9) {
        if (racer2->motion < 0 || fn_1_F54(7) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_134[motion].speed;
        }
        racer2->motion = motion;
        racer2->unk13C = 0;
        mot = obj->mtnId[lbl_1_data_134[motion].index];
        if (mot == -1) {
            racer2->motion = -1;
        }
        attr = lbl_1_data_134[motion].attr;
        racer2->attr = attr;
        attr &= ~0x40000001;
        CharMotionShiftSet(racer->charNo, mot, 0.0f, shift, attr);
        CharMotionSpeedSet(racer->charNo, 1.0f);
        if (attr & 0x40000004) {
            Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
        }
    }
}

#pragma dont_inline on
s32 fn_1_81D4(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    if (racer2->motion == -1) {
        return 1;
    }
    if (CharMotionEndCheck(racer->charNo)) {
        if ((s16)CharMotionShiftIDGet(racer->charNo) < 0) {
            return 1;
        }
    }
    return 0;
}
#pragma dont_inline reset

static void M770MotionReq(M770RACER *racer, s32 motion, f32 speed)
{
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}

static inline f32 M770Absf(f32 x)
{
    return fabsf(x);
}

/* Rumbles the pad of the racer's player. */
static void M770RacerVibrate(M770RACER *racer)
{
    M770RACER *racer2 = racer;

    omVibrate(racer2->playerNo, 20, 4, 4);
}

/* Racer movement and jump state machine, run every frame by the racer states. On the ground the stick moves the
 * racer along a fixed arc of the course; the jump button launches it toward the wheel (jumpIn), which it then
 * rides (onWheel) until it jumps back out to the arc. */
void fn_1_8260(M770RACER *racer)
{
    M770PARAMS *params = &racer->params;
    f32 speed = racer->speed;
    f32 dir = racer->dir;
    f32 wheelSpeed;
    s32 idx;
    f32 radius;
    f32 targetX;
    f32 walkScale;
    f32 ang;
    f32 step;
    s32 idleMot;
    s32 walkMot;
    f32 runScale;
    f32 targetZ;
    f32 height;
    f64 thresh;
    f32 wheelRot;
    s32 busy;
    s32 runMot;

    if (racer->onWheel == 0) {
        if (racer->airborne == 0) {
            if ((racer->padDown & 0x100) != 0) {
                racer->flight = fn_1_8F5C(racer, &racer->landPos, &racer->vel);
                racer->airborne = 1;
                racer->jumpIn = 1;
                racer->hitFlag = 0;
                racer->hitModel = -1;
                racer->rideRadius = 0.0f;
                racer->rideHeight = 0.0f;
                racer->startPos = racer->pos;
                racer->body.unk54 = 1.0f;
                racer->body.mask |= 0x10;
                M770MotionReq(racer, params->unk28, 1.0f);
                return;
            }
            walkScale = params->unk1C;
            runScale = params->unk24;
            idleMot = params->motIdle;
            walkMot = params->unk18;
            runMot = params->unk20;
            busy = racer->busy;
            if (racer->motion == params->motWin) {
                busy = 0;
            }
            if (speed >= 0.05f && racer->stunTimer == 0) {
                racer->busy = 0;
                step = speed * params->unk8;
                racer->vel.x = step * sin(M_PI * dir / 180.0);
                racer->vel.z = step * cos(M_PI * dir / 180.0);
                racer->rot.y = fn_1_5210(racer->rot.y, racer->dir, 0.5f);
                if (busy == 0) {
                    if (racer->motion == runMot) {
                        thresh = 0.45;
                    } else {
                        thresh = 0.5;
                    }
                    if (speed < thresh) {
                        M770MotionReq(racer, walkMot, speed * walkScale);
                    } else {
                        M770MotionReq(racer, runMot, speed * runScale);
                    }
                }
            } else {
                if (busy == 0) {
                    M770MotionReq(racer, idleMot, 1.0f);
                }
                racer->vel.x = racer->vel.z = 0.0f;
            }
            ang = 180.0 * (atan2(racer->pos.x, racer->pos.z) / M_PI);
            ang = fmodf(ang, 360.0f);
            if (ang < 0.0) {
                ang += 360.0;
            }
            wheelRot = racer->baseDir - 30.0;
            if (ang < wheelRot) {
                ang = wheelRot;
            }
            wheelRot = 30.0 + racer->baseDir;
            if (ang > wheelRot) {
                ang = wheelRot;
            }
            racer->pos.x = 610.0 * sin(M_PI * ang / 180.0);
            racer->pos.z = 610.0 * cos(M_PI * ang / 180.0);
            racer->pos.y = 175.0 + racer->body.radius;
            return;
        }
        if (racer->hitFlag != 0) {
            racer->hitFlag = 0;
            racer->jumpIn = 0;
            racer->body.mask &= ~0x10;
            racer->flight = fn_1_573C(&racer->pos, &racer->startPos, -params->unk10, 1200.0f, &racer->vel);
        }
        if (racer->jumpIn != 0) {
            ang = 180.0 * (atan2(-racer->pos.x, -racer->pos.z) / M_PI);
        } else {
            ang = 180.0 * (atan2(racer->pos.x, racer->pos.z) / M_PI);
        }
        racer->rot.y = fn_1_5210(racer->rot.y, ang, 0.3f);
        racer->vel.y += params->unk10;
        if (--racer->flight <= 0) {
            racer->vel.x = 0.0f;
            racer->vel.y = 0.0f;
            racer->vel.z = 0.0f;
            racer->airborne = 0;
            racer->busy = 1;
            M770MotionReq(racer, params->motWin, 1.0f);
            if (racer->jumpIn != 0) {
                racer->onWheel = 1;
                racer->rideTime = 0.0f;
                racer->body.unk54 = 0.0f;
                racer->body.mask |= 0x80;
            } else {
                racer->body.mask &= ~0x80;
            }
        }
        if (racer->flight < 3 && racer->jumpIn != 0) {
            step = 22.5f;
            wheelRot = fn_1_D2A0(NULL, NULL);
            wheelSpeed = fn_1_D450();
            ang = 180.0 * (atan2(racer->pos.x, racer->pos.z) / M_PI);
            ang -= wheelRot + wheelSpeed * (f32)(racer->flight + 1);
            ang = fmodf(ang, 360.0f);
            if (ang < 0.0) {
                ang += 360.0;
            }
            idx = ang / step;
            if (idx < 0) {
                idx = 0;
            }
            if (idx >= 16) {
                idx = 15;
            }
            ang = 0.5 * step + step * (f32)idx + (wheelRot + wheelSpeed);
            targetX = 405.0 * sin(M_PI * ang / 180.0);
            targetZ = 405.0 * cos(M_PI * ang / 180.0);
            if (racer->flight <= 0) {
                racer->pos.x = targetX;
                racer->pos.z = targetZ;
            } else {
                racer->pos.x += 0.4 * (targetX - racer->pos.x);
                racer->pos.z += 0.4 * (targetZ - racer->pos.z);
            }
        }
    } else {
        racer->rideTime += M770Absf(fn_1_D450());
        ang = fn_1_D2A0(&racer->pos, &racer->rot);
        if (racer->hitModel == 3) {
            racer->hitModel = -1;
            racer->busy = 1;
            racer->hitTimer = 150;
            M770MotionReq(racer, params->motLose, 1.0f);
            if (racer->active != 0) {
                M770RacerVibrate(racer);
            }
            fn_1_4918(0x737, &racer->pos, 1, 1);
        }
        if (racer->hitTimer == 120) {
            racer->busy = 0;
            M770MotionReq(racer, params->motGetUp, 1.0f);
        }
        if (racer->busy == 0 && racer->hitTimer == 0) {
            M770MotionReq(racer, params->motIdle, 1.0f);
            if (racer->rideTime > 180.0) {
                ang = 180.0 * (atan2(racer->pos.x, racer->pos.z) / M_PI);
                if (fabs(fn_1_532C(ang, racer->baseDir)) < 5.0) {
                    ang = racer->baseDir;
                    racer->landPos.x = 610.0 * sin(M_PI * ang / 180.0);
                    racer->landPos.z = 610.0 * cos(M_PI * ang / 180.0);
                    racer->landPos.y = 175.0 + racer->body.radius;
                    racer->flight = fn_1_573C(&racer->pos, &racer->landPos, -params->unk10, 1200.0f, &racer->vel);
                    racer->airborne = 1;
                    racer->jumpIn = 0;
                    racer->onWheel = 0;
                    M770MotionReq(racer, params->unk28, 1.0f);
                }
            }
        }
        radius = 0.0f;
        height = 0.0f;
        if (racer->motion == params->motLose) {
            radius = params->hitOfs.loseRadius;
            height = params->hitOfs.loseHeight;
        }
        if (racer->motion == params->motGetUp) {
            radius = params->hitOfs.getUpRadius;
            height = params->hitOfs.getUpHeight;
        }
        if (0.0 != radius) {
            racer->rideRadius += 0.5 * (radius - racer->rideRadius);
        } else {
            racer->rideRadius += 0.2 * (radius - racer->rideRadius);
        }
        if (0.0 != height) {
            racer->rideHeight += 0.5 * (height - racer->rideHeight);
        } else {
            racer->rideHeight += 0.1 * (height - racer->rideHeight);
        }
        ang = 180.0 * (atan2(racer->pos.x, racer->pos.z) / M_PI);
        radius = 405.0 + racer->rideRadius;
        height = 40.0 + racer->rideHeight;
        racer->pos.x = radius * sin(M_PI * ang / 180.0);
        racer->pos.y = height + racer->body.radius;
        racer->pos.z = radius * cos(M_PI * ang / 180.0);
    }
}

/* Launch velocity from the racer toward a point on the circle of radius 405 around the origin on the racer's bearing. */
s32 fn_1_8F5C(M770RACER *racer, Vec *end, Vec *vel)
{
    Vec endLocal;
    Vec velLocal;
    f32 ang;

    if (end == NULL) {
        end = &endLocal;
    }
    if (vel == NULL) {
        vel = &velLocal;
    }
    ang = 180.0 * (atan2(racer->pos.x, racer->pos.z) / M_PI);
    end->x = 405.0 * sin(M_PI * ang / 180.0);
    end->z = 405.0 * cos(M_PI * ang / 180.0);
    end->y = 40.0 + racer->body.radius;
    return fn_1_573C(&racer->pos, end, -racer->params.unk10, 1200.0f, vel);
}

/* Collision hit: a type 0 contact flags the racer, a type 2 contact records the other body's model. */
s32 fn_1_90B4(M774BODY *self, M774BODY *other)
{
    OMOBJ *obj = self->obj;
    M770RACER *racer = obj->data;
    M770RACER *racer2 = racer;

    if ((u32)other->type == 0) {
        racer2->hitFlag = 1;
    }
    if ((u32)other->type == 2) {
        racer2->hitModel = ((M770PROPBODY *)other)->model;
    }
    return 1;
}

/* Counts the hit timer (racer state field) down towards 0. */
void fn_1_9110(M774RACER *racer)
{
    if (racer->hitTimer > 0) {
        racer->hitTimer--;
    }
}

/* COM driver (replaces the pad for iscom racers). comState: 0/1 pick a random turn, 2 hold the heading, 3/4 wait a random time and decide whether to jump (presses the A bit), 5 wait for the racer to be free again. */
void fn_1_912C(M770RACER *racer)
{
    M770COMTUNE *tune = &lbl_1_data_2DC[racer->dif];
    f32 skill = 1.0 - tune->rate;
    s32 sector;

    switch (racer->comState) {
        case 0:
            racer->comState++;
        case 1:
            racer->comState++;
            racer->comTimer = 10.0 * skill + 20.0 * skill * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            racer->turn = ((s32)(2.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF))) == 0) ? -1.0 : 1.0;
        case 2:
            racer->speed = 0.8f;
            racer->dir = racer->baseDir + 110.0 * racer->turn;
            if (--racer->comTimer > 0) {
                break;
            }
            racer->comState++;
            racer->comTimer = 3;
        case 3:
            racer->speed = 0.8f;
            racer->dir = 180.0 + racer->baseDir;
            if (--racer->comTimer > 0) {
                break;
            }
            racer->comState++;
            racer->comTimer = 60.0 * tune->wait + 60.0 * tune->wait * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
        case 4:
            if (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF) > tune->wait) {
                if (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF) > tune->wait) {
                    racer->comTimer = 0;
                }
            } else {
                sector = fn_1_D460(&racer->pos, fn_1_8F5C(racer, NULL, NULL));
                if (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF) < tune->wait && fn_1_D648() != 0) {
                    if (sector == 1) {
                        racer->comTimer = 0;
                    }
                } else if (sector == 0 || sector == 1) {
                    racer->comTimer = 0;
                }
            }
            if (--racer->comTimer > 0) {
                break;
            }
            racer->padBtn |= 0x100;
            racer->padDown |= 0x100;
            racer->comState++;
        case 5:
            if (racer->onWheel == 0 && racer->airborne == 0) {
                racer->comState = 1;
            }
            break;
    }
}

#pragma dont_inline on
void fn_1_96BC(M774RACER *racer)
{
    racer->padDown = 0;
    racer->padBtn = 0;
    racer->dir = 0.0f;
    racer->speed = 0.0f;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Applies the racer transform to its model and queues it for culling. */
void fn_1_96F0(M774RACER *racer, s32 model)
{
    f32 y;
    f32 rot = racer->rot.y;
    f32 rotMod;
    f32 rotMod2;

    rotMod = fmod(rot, 360.0);
    rotMod2 = rotMod;
    racer->rot.y = rotMod2;
    if (racer->rot.y < 0.0) {
        racer->rot.y += 360.0;
    }
    y = racer->pos.y - racer->body.radius;
    Hu3DModelPosSet(model, racer->pos.x, y, racer->pos.z);
    Hu3DModelRotSetV(model, &racer->rot);
    racer->unk13C++;
}
#pragma dont_inline reset

void fn_1_97F4(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M774DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_3D4;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_98E0);
    lbl_1_bss_5D4 = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_3D4; desc->count != -1; desc++) {
        fn_1_9920(objman, desc);
    }
}

void fn_1_98DC(void)
{
}

void fn_1_98E0(OMOBJ *obj)
{
    s32 *data = obj->data;

    data[0] = 0;
    obj->objFunc = fn_1_990C;
}

void fn_1_990C(OMOBJ *obj)
{
    void *data = obj->data;
}

#pragma dont_inline on
void fn_1_9920(HUPROCESS *objman, M774DESC *desc)
{
    s32 j;
    OMOBJ *obj;
    s32 model;
    M774SCENE *work;
    M774SCENE *work2;
    M774MOT *mot;
    s32 i;
    s32 dataNum;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 9, 0, desc->func);
        fn_1_9B78(obj);
        work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774SCENE), HU_MEMNUM_OVL);
        obj->data = work;
        memset(work, 0, sizeof(M774SCENE));
        obj->stat |= 0x100;
        work2 = work;
        work->desc = desc;
        work->index = desc->id + i;
        work2->motion = -1;
        for (j = 0; j < 1; j++) {
            obj->mdlId[j] = -1;
        }
        for (j = 0; j < 9; j++) {
            obj->mtnId[j] = -1;
        }
        if (desc->dataNum >= 0) {
            if (desc->type != 0) {
                model = fn_1_4FF8(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, 2));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 9; mot++) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = (s16)fn_1_5100(model, dataNum);
                }
                j++;
            }
        }
        if (desc->pos != NULL) {
            work2->pos = *desc->pos;
        }
        work->startPos = work2->pos;
        work2->rot.y = desc->rotY;
        if (model >= 0) {
            Hu3DModelLayerSet(model, desc->layer);
            Hu3DModelAttrSet(model, desc->attr);
            switch (desc->shadow) {
                case 1:
                    Hu3DModelShadowSet(model);
                    break;
                case 2:
                    Hu3DModelShadowMapSet(model);
                    break;
            }
        }
    }
}
#pragma dont_inline reset

void fn_1_9B78(OMOBJ *obj)
{
    s32 i;
    OMOBJ **p;

    p = lbl_1_bss_3D4;
    for (i = 0; i < 0x80; i++, p++) {
        if (*p == NULL) {
            *p = obj;
            break;
        }
    }
}

OMOBJ *fn_1_9BCC(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **p;
    M774SCENE *work;
    s32 i;

    p = lbl_1_bss_3D4;
    for (i = 0; i < 0x80; i++, p++) {
        obj = *p;
        if (obj != NULL) {
            work = obj->data;
            if (work->desc->kind == kind && work->index == index) {
                return obj;
            }
        }
    }
    return NULL;
}

#pragma dont_inline on
void fn_1_9C54(OMOBJ *obj, s32 motion)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model;
    s32 mot;
    M774MOT *m;
    u32 attr;

    if (motion == -1) {
        scene2->motion = -1;
    } else if (scene2->motion != motion && motion < 9) {
        mot = obj->mtnId[motion];
        scene->unk1E4 = 0;
        scene2->unk13C = 0;
        if (mot == -1) {
            scene2->motion = -1;
        } else {
            model = *obj->mdlId;
            m = &scene->desc->motions[motion];
            attr = m->attr;
            scene2->attr = attr;
            if (scene2->motion < 0 || 0.0 == m->speed || fn_1_F54(7) != 0) {
                Hu3DMotionSet(model, mot);
                Hu3DModelAttrSet(model, attr);
            } else {
                attr &= ~0x40000001;
                Hu3DMotionShiftSet(model, mot, 0.0f, 60.0f * m->speed, attr);
            }
            if (attr & 0x40000004) {
                Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
            }
            scene2->motion = motion;
        }
    }
}
#pragma dont_inline reset

s32 fn_1_9DBC(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    if (racer2->motion == -1) {
        return 1;
    }
    if (Hu3DMotionEndCheck(model)) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            return 1;
        }
    }
    return 0;
}

void fn_1_9E50(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    if (scene2->attr & 0x40000001) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            Hu3DModelAttrSet(model, 0x40000001);
            scene2->attr &= ~0x40000001;
        }
    }
    if (scene2->unk180 != 0) {
        if (fn_1_9DBC(obj) != 0) {
            scene2->unk180 = 0;
        }
    }
}

/* Racer stand-in model setup: wrap the heading to [0, 360), place the model and advance the state. */
void fn_1_9F50(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    f32 ang;
    f32 ang2;
    f32 ang3;

    ang = racer2->rot.y;
    ang2 = fmod(ang, 360.0);
    ang3 = ang2;
    racer2->rot.y = ang3;
    racer2->rot.x = racer2->rot.z = 0.0f;
    Hu3DModelPosSetV(model, &racer2->pos);
    Hu3DModelRotSetV(model, &racer2->rot);
    racer->state++;
}

void fn_1_A02C(s32 model, char *name, Vec *pos, Vec *rot)
{
    M774HSFOBJ *hobj  = (M774HSFOBJ *)Hu3DModelObjPtrGet(model, name);

    if (hobj != NULL) {
        if (pos != NULL) {
            pos->x = hobj->pos.x;
            pos->y = hobj->pos.y;
            pos->z = hobj->pos.z;
        }
        if (rot != NULL) {
            rot->x = hobj->rot.x;
            rot->y = hobj->rot.y;
            rot->z = hobj->rot.z;
        }
    }
}

void fn_1_A0D8(OMOBJ *obj)
{
}

void fn_1_A110(OMOBJ *obj)
{
}

void fn_1_A0DC(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    obj->objFunc = fn_1_A110;
}

/* World object update: turns the wheel and runs the intro (spin up with a sound, then settle). */
void fn_1_A184(OMOBJ *obj)
{
    M770WORLD *world = obj->data;
    M770WORLD *world2 = world;
    s32 model = *obj->mdlId;
    f32 ang;
    f32 ang2;
    f32 ang3;

    lbl_1_bss_3C8 = lbl_1_bss_3CC;
    ang = lbl_1_bss_3CC + lbl_1_bss_3D0;
    ang2 = fmod(ang, 360.0);
    ang3 = ang2;
    lbl_1_bss_3CC = ang3;
    world2->rot.y = lbl_1_bss_3CC;
    Hu3DModelRotSetV(model, &world2->rot);
    switch (world->state) {
        case 0:
            world->state++;
            world->seHandle = -1;
        case 1:
            if (fn_1_F54(3) == 0) {
                break;
            }
            world->state++;
            world->seHandle = HuAudFXPlay(0x735);
        case 2:
            if ((lbl_1_bss_3D0 += 0.05) < 3.0) {
                break;
            }
            lbl_1_bss_3D0 = 3.0f;
            fn_1_F6C(4);
            world->state++;
        case 3:
            if (fn_1_F54(5) == 0) {
                break;
            }
            world->state++;
            if (world->seHandle != -1) {
                HuAudFXStop(world->seHandle);
                world->seHandle = -1;
            }
        case 4:
            if (fn_1_F54(6) == 0) {
                break;
            }
            lbl_1_bss_3D0 = 0.0f;
            world->state++;
            break;
    }
}

void fn_1_A114(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    lbl_1_bss_3D0 = 0.0f;
    lbl_1_bss_3CC = lbl_1_bss_3C8 = 0.0f;
    obj->objFunc = fn_1_A184;
}

void fn_1_A3D0(OMOBJ *obj)
{
}

void fn_1_A3C0(OMOBJ *obj)
{
    obj->objFunc = fn_1_A3D0;
}

/* Puts a wheel entry of `kind` into the first free entry of its class (kind 2 counts as 0, kind 4 as 3). */
void fn_1_A3D4(s32 kind, s32 owner, s32 slot, Vec *pos)
{
    OMOBJ *obj = lbl_1_bss_3C4;
    M770WORLD *world = obj->data;
    M770ENT *ent = world->ents;
    s32 type = kind;
    s32 i;
    M774BODY *body;

    if (type == 2) {
        type = 0;
    }
    if (type == 4) {
        type = 3;
    }
    for (i = 0; i < 0x24; i++, ent++) {
        if (ent->kind == type && ent->active == 0) {
            ent->active++;
            ent->kind = kind;
            ent->owner = owner;
            ent->slot = slot;
            ent->spin = 0;
            ent->pos = *pos;
            ent->home = *pos;
            if (kind != 2) {
                body = &ent->body.body;
                body->active |= 1;
                body->mask = fn_1_FB0(owner) | 0x80;
            }
            if (slot >= 0) {
                lbl_1_bss_380[slot] = kind;
            }
            break;
        }
    }
}

/* Wheel setup: shuffles the 16 slot kinds (slot 1 is forced to kind 0) and places an entry on a ring of radius 405. */
void fn_1_A508(void)
{
    s32 kinds[16] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 3, 3 };
    s32 i;
    s32 j;
    s32 pick;
    s32 kind;
    s32 tmp;
    s32 owner = 0;
    Vec pos;
    f32 ang;

    for (i = 0; i < 16; i++) {
        lbl_1_bss_380[i] = kinds[i];
    }
    for (i = 0; i < 50; i++) {
        for (j = 0; j < 16; j++) {
            pick = (s32)(16.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            tmp = lbl_1_bss_380[j];
            lbl_1_bss_380[j] = lbl_1_bss_380[pick];
            lbl_1_bss_380[pick] = tmp;
        }
    }
    pick = 1;
    tmp = 0;
    if (lbl_1_bss_380[pick] != 0) {
        for (j = 0; j < 16; j++) {
            if (tmp == lbl_1_bss_380[j]) {
                lbl_1_bss_380[j] = lbl_1_bss_380[pick];
                lbl_1_bss_380[pick] = tmp;
            }
        }
    }
    for (i = 0; i < 16; i++) {
        kind = lbl_1_bss_380[i];
        ang = 22.5 * (0.5 + (f32)i);
        pos.x = 405.0 * sin(M_PI * ang / 180.0);
        pos.z = 405.0 * cos(M_PI * ang / 180.0);
        pos.y = 70.0f;
        fn_1_A3D4(kind, owner, i, &pos);
    }
}

/* World object init: allocates the 0x24 wheel entries (30 of kind 0, 3 of kind 1, 3 of kind 3) with models and collision bodies, then lays out the wheel. */
void fn_1_A954(OMOBJ *obj)
{
    M770WORLD *world = obj->data;
    M770ENT *ent;
    M770ENTBODY *body;
    s32 size;
    s32 i;
    s32 model;
    static const M770ENTBODY init = { { 2, 0x80, 2, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 50.0f, 0.0f, 0.0f, 1.0f } };

    lbl_1_bss_3C4 = obj;
    lbl_1_bss_3C0 = 0;
    size = sizeof(M770ENT) * 0x24;
    ent = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    world->ents = ent;
    memset(ent, 0, size);
    for (i = 0; i < 0x24; i++, ent++) {
        if (i < 0x1E) {
            ent->kind = 0;
            model = fn_1_4FF8(0x94000B);
        } else if (i < 0x21) {
            ent->kind = 1;
            model = fn_1_4FF8(0x94000C);
        } else {
            ent->kind = 3;
            model = fn_1_4FF8(0x94000D);
        }
        ent->model = model;
        Hu3DModelShadowSet(model);
        Hu3DModelLayerSet(model, 4);
        Hu3DModelAttrSet(model, 1);
        body = &ent->body;
        *body = init;
        body->body.id += i;
        body->body.obj = obj;
        body->body.ignore = obj;
        body->body.hit = fn_1_B6BC;
        body->body.pos = &ent->home;
        body->kind = ent->kind;
        fn_1_FC10(&body->body);
    }
    fn_1_A508();
    obj->objFunc = fn_1_AC40;
}

void fn_1_AAE4(s32 player, Vec *out)
{
    Vec pos;
    s32 mask = fn_1_FA4(player);
    M774CAM *cam = fn_1_24B4(mask);
    f32 x = cam->viewport[0];
    f32 w = cam->viewport[2];
    f32 scale = w / 640.0;
    f32 dx;

    fn_1_DEBC(player, &pos.x, &pos.y);
    dx = 1.1111111111111112 * pos.x - (x + w / 2.0f);
    pos.x = 288.0 + (576.0f * scale) * (dx / w);
    pos.y += 15.0;
    pos.z = 750.0f;
    Hu3D2Dto3D(&pos, mask, out);
}

extern s32 lbl_1_data_508[4];
void fn_1_DDE8(s32 player, s32 add);

/* Wheel entry update, every frame: runs each active entry's state machine (appear, blink out, fall off the wheel,
 * fly to the owner's HUD), then moves its model. States: 1 init, 10 wait for pickup, 11/12 sink and blink,
 * 20/21/22 pickup pop, 30/31 fly to the HUD (score added on arrival), 40 end, 45/46 launched off the wheel. */
void fn_1_AC40(OMOBJ *obj)
{
    M770WORLD *world = obj->data;
    M770ENT *ent = world->ents;
    s32 i;
    s32 done;
    f32 wheelSin;
    f32 wheelCos;
    f32 floor;
    f32 ang;
    f32 scale;
    Vec *vec;
    Vec pos;

    lbl_1_bss_3C0 = 0;
    wheelSin = sin(M_PI * -lbl_1_bss_3CC / 180.0);
    wheelCos = cos(M_PI * -lbl_1_bss_3CC / 180.0);
    for (i = 0; i < 0x24; i++, ent++) {
        done = 0;
        switch (ent->active) {
            case 1:
                vec = &ent->rot;
                vec->x = vec->y = vec->z = 0.0f;
                vec = &ent->vel;
                vec->x = vec->y = vec->z = 0.0f;
                if (ent->kind < 3) {
                    ent->scale = 1.0f;
                } else {
                    ent->scale = 0.8f;
                }
                ent->shown = 1;
                Hu3DModelAttrReset(ent->model, 1);
                if (ent->kind == 2) {
                    lbl_1_bss_3C0 = 1;
                    ent->active = 30;
                    ent->rot.y = 180.0f;
                    break;
                }
                if (ent->kind == 4) {
                    ent->active = 45;
                    break;
                }
                ent->active = 10;
                ent->spin = 1;
            case 10:
                if (ent->taken == 0) {
                    break;
                }
                lbl_1_bss_3C0 = 1;
                if (ent->owner >= 4) {
                    ent->active = 40;
                    break;
                }
                if (ent->kind != 3) {
                    fn_1_41D0(0x732, &ent->home);
                    ent->active = 20;
                    break;
                }
                ent->active++;
                ent->vel.y = 23.333334f;
            case 11:
                lbl_1_bss_3C0 = 1;
                ent->pos.x *= 0.982;
                ent->pos.z *= 0.982;
                ent->vel.y -= 1.3333333333333333;
                if (ent->vel.y > 0.0) {
                    break;
                }
                floor = 108.0f;
                if (ent->home.y > floor) {
                    break;
                }
                ent->home.y = floor;
                ent->vel.y = 0.0f;
                ent->spin = 0;
                ent->active++;
                ent->timer = 0x30;
                break;
            case 12:
                lbl_1_bss_3C0 = 1;
                if ((ent->timer & 1) == 0) {
                    Hu3DModelAttrSet(ent->model, 1);
                } else {
                    Hu3DModelAttrReset(ent->model, 1);
                }
                if (--ent->timer <= 0) {
                    done = 1;
                }
                break;
            case 20:
                lbl_1_bss_3C0 = 1;
                ent->scale += 0.1;
                ent->home.y += 50.0;
                if (ent->scale < 1.5) {
                    break;
                }
                ent->active++;
            case 21:
                lbl_1_bss_3C0 = 1;
                ent->scale -= 0.15;
                if (ent->scale > 1.0) {
                    break;
                }
                ent->scale = 1.0f;
                if (ent->kind == 0) {
                    ent->active = 30;
                    break;
                }
                ent->active++;
                ent->timer = 5;
                ent->timer2 = 2;
            case 22:
                lbl_1_bss_3C0 = 1;
                if (--ent->timer2 > 0) {
                    break;
                }
                ent->scale -= 0.05;
                ent->timer2 = 8;
                fn_1_A3D4(2, ent->owner, -1, &ent->home);
                if (--ent->timer > 0) {
                    break;
                }
                done = 1;
                break;
            case 30:
                lbl_1_bss_3C0 = 1;
                ent->active++;
                ent->lerp = 0.0f;
                ent->from = ent->home;
                ent->spin = 0;
            case 31:
                lbl_1_bss_3C0 = 1;
                ent->rot.y += 10.0;
                ent->lerp += 0.04;
                fn_1_AAE4(ent->owner, &ent->to);
                fn_1_56E4(&ent->from, &ent->to, ent->lerp, &ent->home);
                if (ent->lerp < 1.0) {
                    break;
                }
                fn_1_DDE8(ent->owner, 1);
                HuAudFXPlay(lbl_1_data_508[ent->owner]);
                done = 1;
                break;
            case 40:
                done = 1;
                break;
            case 45:
                ent->active++;
                ent->spin = 0;
                ang = 33.75f;
                ent->pos.x = 405.0 * sin(M_PI * ang / 180.0);
                ent->pos.z = 405.0 * cos(M_PI * ang / 180.0);
                ent->pos.y = 40.0f;
                ent->timer = fn_1_573C(&ent->home, &ent->pos, 1.0896277f, 2000.0f, &ent->vel);
            case 46:
                ent->vel.y -= 1.0896277777777779;
                if (--ent->timer > 0) {
                    break;
                }
                ent->active = 10;
                ent->kind = 3;
                ent->spin = 1;
                ent->vel.x = 0.0f;
                ent->vel.y = 0.0f;
                ent->vel.z = 0.0f;
                if (ent->slot >= 0) {
                    lbl_1_bss_380[ent->slot] = ent->kind;
                }
                fn_1_F6C(3);
                break;
        }
        if (done != 0) {
            ent->active = 0;
            ent->shown = 0;
            Hu3DModelAttrSet(ent->model, 1);
            if (ent->kind == 2) {
                ent->kind = 0;
            }
        }
        if (ent->active != 0) {
            PSVECAdd(&ent->home, &ent->vel, &ent->home);
            if (ent->spin != 0) {
                ent->home.x = ent->pos.x * wheelCos - ent->pos.z * wheelSin;
                ent->home.z = ent->pos.x * wheelSin + ent->pos.z * wheelCos;
                ent->rot.y = lbl_1_bss_3CC;
            }
        }
        if (ent->shown != 0) {
            pos = ent->home;
            Hu3DModelPosSetV(ent->model, &pos);
            Hu3DModelRotSetV(ent->model, &ent->rot);
            scale = ent->scale;
            Hu3DModelScaleSet(ent->model, scale, scale, scale);
        }
    }
}

/* Collision hit of a wheel entry: a touch with a type 0 body marks the entry as taken by that racer and deactivates the body. */
s32 fn_1_B6BC(M774BODY *self, M774BODY *other)
{
    OMOBJ *obj;
    M770WORLD *world;
    M770ENT *ent;

    if (other->kind == 0) {
        obj = self->obj;
        world = obj->data;
        ent = world->ents;
        ent += self->id;
        ent->taken = 1;
        ent->owner = ((M770RACER *)other)->bodyRacerNo;
        self->active &= ~1;
        if (ent->slot >= 0) {
            lbl_1_bss_380[ent->slot] = -1;
        }
    }
    return 1;
}


/* Creates the stand-in racer: places it, loads the hook model (item held in hand) and registers its collision body. */
void fn_1_B74C(OMOBJ *obj)
{
    M770STAND *stand = obj->data;
    M770STAND *stand2 = stand;
    M770PARAMS *params = &stand2->params;
    s32 model = *obj->mdlId;
    M774BODY *body;

    stand->startPos = lbl_1_data_5D4[0];
    stand2->pos = lbl_1_data_5D4[1];
    stand2->racerNo = 4;
    stand->model = model;
    fn_1_9C54(obj, 0);
    stand2->hookModel = fn_1_4FF8(0x94000A);
    Hu3DModelHookSet(model, lbl_1_data_5EC, stand2->hookModel);
    Hu3DModelLayerSet(stand2->hookModel, 4);
    Hu3DModelAttrSet(stand2->hookModel, 0x40000002);
    Hu3DModelAttrSet(stand2->hookModel, 1);
    body = &stand2->body;
    body->active = 1;
    body->mask = 0x18F;
    body->type = 3;
    body->id = 0;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_BACC;
    body->hit = fn_1_90B4;
    body->pos = &stand2->pos;
    body->vel = &stand2->vel;
    body->radius = params->unk0;
    body->unk4C = 0.0f;
    body->height = stand2->params.height;
    body->unk54 = 0.0f;
    ((M770RACER *)body)->bodyRacerNo = stand2->racerNo;
    fn_1_FC10(body);
    obj->objFunc = fn_1_B8E8;
}

/* Stand-in update: runs the three phase routines (intro, show, outro) one after another, then applies velocity and motion. */
void fn_1_B8E8(OMOBJ *obj)
{
    M770STAND *stand = obj->data;
    M770STAND *stand2 = stand;

    fn_1_96BC((M774RACER *)stand2);
    fn_1_7F6C((M774RACER *)stand2);
    switch (stand->state) {
        case 0:
            stand->state++;
            stand2->step = 0;
        case 1:
            if (fn_1_BBA0(stand2) != 0) {
                stand->state++;
                stand2->step = 0;
            }
            break;
        case 2:
            if (fn_1_C014(stand2) != 0) {
                stand->state++;
                stand2->step = 0;
            }
            break;
        case 3:
            if (fn_1_C188(stand2) != 0) {
                stand->state++;
                stand2->step = 0;
            }
            break;
    }
    fn_1_D150(obj);
    PSVECAdd(&stand2->pos, &stand2->vel, &stand2->pos);
    fn_1_9E50(obj);
}

/* Collision update hook of the stand-in: same model placement as the racer stand-in. */
void fn_1_BACC(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    {
        M774RACER *racer3 = obj->data;
        M774RACER *racer4 = racer3;
        s32 model2 = *obj->mdlId;
        f32 ang;
        f32 ang2;
        f32 ang3;

        ang = racer4->rot.y;
        ang2 = fmod(ang, 360.0);
        ang3 = ang2;
        racer4->rot.y = ang3;
        racer4->rot.x = racer4->rot.z = 0.0f;
        Hu3DModelPosSetV(model2, &racer4->pos);
        Hu3DModelRotSetV(model2, &racer4->rot);
        racer3->state++;
    }
}

/* Intro of the stand-in: waits for the scene, jumps to the wheel rim and back, turns to face the players, drops its item onto the wheel. */
s32 fn_1_BBA0(M770STAND *stand)
{
    M770STAND *stand2 = stand;
    s32 done = 0;
    f32 ang;
    Vec pos;

    switch (stand->step) {
        case 0:
            stand->step++;
            stand->stepTimer = 0;
        case 1:
            if (fn_1_F54(1) == 0) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
            stand->moveState = 0;
            stand->targetPos = stand2->startPos;
            ang = 33.75f;
            stand->targetPos.x = 405.0 * sin(M_PI * ang / 180.0);
            stand->targetPos.z = 405.0 * cos(M_PI * ang / 180.0);
            stand->targetPos.y = 40.0f;
        case 2:
            if (fn_1_CE1C(stand, 2.1792555f, 1400.0f, 6, 1) == 0) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
            stand->moveState = 0;
            stand->targetPos = stand2->startPos;
        case 3:
            if (fn_1_CE1C(stand, 2.1792555f, 800.0f, 12, 1) == 0) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
            stand->moveState = 0;
            stand->targetAngle = 0.0f;
        case 4:
            if (fn_1_C814(stand, 0.3f) == 0) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
            stand->body.active &= ~1;
        case 5:
            if (++stand->stepTimer < 6) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
            fn_1_7F88((M774RACER *)stand, 7, 1.0f);
            Hu3DModelAttrReset(stand->hookModel, 1);
            Hu3DModelAttrReset(stand->hookModel, 0x40000002);
            stand->busy = 1;
        case 6:
            if (++stand->stepTimer < 0x8C) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
            Hu3DModelAttrSet(stand->hookModel, 1);
            Hu3DModelObjPosGet(stand2->model, lbl_1_data_5EC, &pos);
            fn_1_A3D4(4, 0, 1, &pos);
            fn_1_46A4(0x736, &stand->pos);
        case 7:
            if (stand->busy != 0) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
            fn_1_7F88((M774RACER *)stand, 0, 1.0f);
            fn_1_F6C(2);
        case 8:
            if (MgSeqModeGet() != 5) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

/* Show phase of the stand-in: cycles through the routines of table lbl_1_data_624 until the game ends. */
s32 fn_1_C014(M770STAND *stand)
{
    M770STAND *stand2 = stand;
    s32 done = 0;
    s32 count = 4;
    s32 idx;

    switch (stand->step) {
        case 0:
            stand->step++;
            stand->stepTimer = 0;
            stand->orbitAngle = 0.0f;
            stand2->listIdx = count - 1;
        case 1:
            stand->step++;
            stand->seq = 0;
            idx = stand2->listIdx + 1;
            if (idx >= count) {
                idx = 0;
            }
            stand2->listIdx = idx;
        case 2:
            idx = stand2->listIdx;
            if (lbl_1_data_624[idx].func(stand, lbl_1_data_624[idx].arg) != 0) {
                stand->step--;
            }
        case 3:
            if (MgSeqModeGet() == 5 || stand->motion == 5) {
                break;
            }
            stand->vel.x = 0.0f;
            stand->vel.y = 0.0f;
            stand->vel.z = 0.0f;
            fn_1_7F88((M774RACER *)stand, 0, 1.0f);
        default:
            done = 1;
            break;
    }
    return done;
}

/* Outro of the stand-in: returns to its start spot when the game ends, plays the finish motion and sound. */
s32 fn_1_C188(M770STAND *stand)
{
    M770STAND *stand2 = stand;
    s32 done = 0;

    switch (stand->step) {
        case 0:
            stand->step++;
        case 1:
            if (fn_1_F54(6) == 0) {
                break;
            }
            stand->pos = lbl_1_data_644;
            stand->rot.x = 0.0f;
            stand->rot.y = 0.0f;
            stand->rot.z = 0.0f;
            stand->vel.x = 0.0f;
            stand->vel.y = 0.0f;
            stand->vel.z = 0.0f;
            Hu3DModelAttrReset(stand2->model, 1);
            fn_1_7F88((M774RACER *)stand, 0, 1.0f);
            stand->step++;
        case 2:
            if (MgSeqModeGet() != 8) {
                break;
            }
            if (fn_1_1040() == 0) {
                break;
            }
            fn_1_7F88((M774RACER *)stand, 8, 1.0f);
            stand->step++;
            stand->stepTimer = 0;
        case 3:
            if (++stand->stepTimer < 0x4E) {
                break;
            }
            stand->step++;
            stand->stepTimer = 0;
            fn_1_46A4(0x32D, &stand->pos);
        default:
            done = 1;
            break;
    }
    return done;
}

/* Show routine: walks a circle around the wheel centre (random direction) for 180 frames, then turns to face front. */
s32 fn_1_C344(M770STAND *stand, s32 arg)
{
    s32 done = 0;
    f32 ang;
    f32 ang2;
    f32 ang3;

    switch (stand->seq) {
        case 0:
            stand->seq++;
            stand->seqTimer = 0;
            stand->moveState = 0;
            stand->targetAngle = 0.0f;
            stand->targetPos = lbl_1_data_650;
            stand->orbitStep = ((s32)(frand() & 1) == 0) ? -1.5 : 1.5;
            stand->orbitAngle = stand->orbitAngle + 20.0 * stand->orbitStep;
        case 1:
            ang = stand->orbitAngle + stand->orbitStep;
            ang2 = fmod(ang, 360.0);
            ang3 = ang2;
            stand->orbitAngle = ang3;
            stand->targetPos.x = lbl_1_data_650.x + 100.0 * sin(M_PI * stand->orbitAngle / 180.0);
            stand->targetPos.y = lbl_1_data_650.y;
            stand->targetPos.z = lbl_1_data_650.z + 100.0 * (0.9 * cos(M_PI * stand->orbitAngle / 180.0));
            fn_1_C980(stand, 4.1666665f);
            if (++stand->seqTimer < 0xB4) {
                break;
            }
            stand->seq++;
            stand->seqTimer = 0;
            stand->moveState = 0;
            stand->targetAngle = 0.0f;
            stand->vel.x = 0.0f;
            stand->vel.y = 0.0f;
            stand->vel.z = 0.0f;
            fn_1_7F88((M774RACER *)stand, 0, 1.0f);
        case 2:
            fn_1_C814(stand, 0.2f);
            if (++stand->seqTimer < 0x1E) {
                break;
            }
            stand->seq++;
        default:
            done = 1;
            break;
    }
    return done;
}

/* Show routine: turns to face front, then waves (motion 1, or 2 when arg is set) with a sound before settling. */
s32 fn_1_C648(M770STAND *stand, s32 arg)
{
    s32 done = 0;
    s32 motion;
    s32 motion2;

    switch (stand->seq) {
        case 0:
            stand->seq++;
            stand->moveState = 0;
            stand->targetAngle = 0.0f;
        case 1:
            if (fn_1_C814(stand, 0.2f) == 0) {
                break;
            }
            stand->seq++;
            stand->seqTimer = 0;
        case 2:
            if (++stand->seqTimer < 0x1E) {
                break;
            }
            stand->seq++;
            stand->seqTimer = 0;
            stand->busy = 0;
        case 3:
            if (stand->busy != 0) {
                break;
            }
            if (++stand->seqTimer <= 2) {
                stand->busy = 1;
                stand->motion = 5;
                if (arg == 0) {
                    motion = 1;
                } else {
                    motion = 2;
                }
                motion2 = motion;
                fn_1_7F88((M774RACER *)stand, motion2, 1.0f);
                fn_1_41D0(0x32D, &stand->pos);
                break;
            }
            stand->seq++;
            stand->seqTimer = 0;
            fn_1_7F88((M774RACER *)stand, 0, 1.0f);
        case 4:
            if (++stand->seqTimer < 0x1E) {
                break;
            }
            stand->seq++;
            stand->seqTimer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

/* Turns the stand-in towards targetAngle (speed = turn rate); returns nonzero once facing it. */
s32 fn_1_C814(M770STAND *stand, f32 speed)
{
    s32 done = 0;

    switch (stand->moveState) {
        case 0:
            stand->moveState++;
            if (fabs(fn_1_532C(stand->rot.y, stand->targetAngle)) > 30.0) {
                fn_1_7F88((M774RACER *)stand, 3, 1.0f);
            }
        case 1:
            stand->rot.y = fn_1_5210(stand->rot.y, stand->targetAngle, speed);
            if (fabs(fn_1_532C(stand->rot.y, stand->targetAngle)) > 3.0) {
                break;
            }
            stand->rot.y = stand->targetAngle;
            fn_1_7F88((M774RACER *)stand, 0, 1.0f);
        default:
            done = 1;
            break;
    }
    return done;
}

/* Walks the stand-in towards targetPos (speed = step length), turning to face it; returns nonzero when it has arrived and faces targetAngle. */
s32 fn_1_C980(M770STAND *stand, f32 speed)
{
    s32 stopMotion = 0;
    s32 movingMotion = 3;
    f32 dx;
    f32 dz;
    f32 dist;
    f32 ang;
    f32 vx;
    f32 vz;

    dx = stand->targetPos.x - stand->pos.x;
    dz = stand->targetPos.z - stand->pos.z;
    dist = sqrtf(dx * dx + dz * dz);
    if (dist < 30.0) {
        stand->vel.x *= 0.8;
        stand->vel.z *= 0.8;
        stand->rot.y = fn_1_5210(stand->rot.y, stand->targetAngle, 0.2f);
        if (fabs(fn_1_532C(stand->rot.y, stand->targetAngle)) > 3.0) {
            return 0;
        }
        fn_1_7F88((M774RACER *)stand, stopMotion, 1.0f);
        stand->rot.y = stand->targetAngle;
        stand->vel.x = 0.0f;
        stand->vel.y = 0.0f;
        stand->vel.z = 0.0f;
        return 1;
    }
    ang = 180.0 * (atan2(dx, dz) / M_PI);
    stand->rot.y = fn_1_5210(stand->rot.y, ang, 0.3f);
    if (dist < 50.0) {
        speed *= 0.5;
    }
    vx = speed * sin(M_PI * ang / 180.0);
    stand->vel.x = stand->vel.x + 0.3 * (vx - stand->vel.x);
    vz = speed * cos(M_PI * ang / 180.0);
    stand->vel.z = stand->vel.z + 0.3 * (vz - stand->vel.z);
    stand->stepDist += speed;
    if (stand->stepDist > 100.0) {
        stand->stepDist -= 100.0;
        fn_1_41D0(0x32B, &stand->pos);
    }
    fn_1_7F88((M774RACER *)stand, movingMotion, 1.0f);
    return 0;
}

/* Jumps the stand-in to targetPos along a ballistic arc (delta = gravity, step = launch speed), turning towards it
 * (angleMode 1: before the jump, else during it) and landing in a dust puff; count = frames spent landed. */
s32 fn_1_CE1C(M770STAND *stand, f32 delta, f32 step, s32 count, s32 angleMode)
{
    Vec dust;
    s32 finished = 0;

    switch (stand->moveState) {
        case 0:
            stand->moveState++;
            stand->moveTimer = 0;
            stand->targetAngle = fn_1_53E0(&stand->pos, &stand->targetPos);
        case 1:
            if (angleMode != 0) {
                stand->rot.y = fn_1_5210(stand->rot.y, stand->targetAngle, 0.2f);
                if (fabs(fn_1_532C(stand->rot.y, stand->targetAngle)) > 3.0) {
                    break;
                }
                stand->rot.y = stand->targetAngle;
            }
            stand->moveState++;
            stand->moveTimer = 7;
            fn_1_7F88((M774RACER *)stand, 5, 1.0f);
        case 2:
            if (angleMode == 0) {
                stand->rot.y = fn_1_5210(stand->rot.y, stand->targetAngle, 0.2f);
            }
            if (--stand->moveTimer > 0) {
                break;
            }
            stand->moveState++;
            stand->moveTimer = fn_1_573C(&stand->pos, &stand->targetPos, delta, step, &stand->vel);
            stand->jumping = 1;
            fn_1_41D0(0x36C, &stand->pos);
        case 3:
            if (angleMode == 0) {
                stand->rot.y = fn_1_5210(stand->rot.y, stand->targetAngle, 0.2f);
            }
            stand->vel.y -= delta;
            if (stand->moveTimer == 7) {
                fn_1_7F88((M774RACER *)stand, 6, 1.0f);
            }
            if (--stand->moveTimer > 0) {
                break;
            }
            stand->moveState++;
            stand->moveTimer = 0;
            stand->jumping = 0;
            stand->pos = stand->targetPos;
            stand->vel.x = 0.0f;
            stand->vel.y = 0.0f;
            stand->vel.z = 0.0f;
            fn_1_7F88((M774RACER *)stand, 6, 1.0f);
            dust = stand->pos;
            dust.y += 10.0;
            CharEffectDustCreate(-1, 1.0f, &dust);
        case 4:
            if (++stand->moveTimer < count) {
                break;
            }
            stand->moveState++;
        default:
            finished = 1;
            break;
    }
    return finished;
}

/*
 * Launch velocity for a jump from start to end under gravity. The vertical speed is at least
 * initialVerticalSpeed (raised when end is above start). Returns the flight time in frames.
 */
s32 fn_1_573C(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
{
    f32 verticalDelta;
    f32 distance;
    f32 flightValue;
    f32 verticalSpeed;

    verticalDelta = end->y - start->y;
    if (verticalDelta > 0.0) {
        flightValue = (f32)((2.0 * (f64)gravity) * (f64)verticalDelta);
        if (initialVerticalSpeed < flightValue) {
            initialVerticalSpeed = flightValue;
        }
    }

    velocity->x = end->x - start->x;
    velocity->y = initialVerticalSpeed;
    velocity->z = end->z - start->z;
    distance = PSVECMag(velocity);
    if (0.0 == distance) {
        if (0.0 == verticalDelta) {
            velocity->y = 0.0f;
        }
        return 1;
    }

    flightValue = 2.0 * (distance - verticalDelta);
    if (flightValue <= 0.0) {
        return 1;
    }

    verticalSpeed = (f32)sqrt((f64)((gravity * (distance * distance)) / flightValue));
    PSVECScale(velocity, velocity, verticalSpeed / distance);
    velocity->y = verticalSpeed;
    return (s32)(distance / verticalSpeed);
}

void fn_1_D150(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_9C54(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}

/* Racer stand-in update: places the racer model (fn_1_96F0), then wraps the heading and advances the state like fn_1_9F50. */
void fn_1_D1B8(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    fn_1_96F0(racer2, model);
    {
        M774RACER *racer3 = obj->data;
        M774RACER *racer4 = racer3;
        s32 model2 = *obj->mdlId;
        f32 ang;
        f32 ang2;
        f32 ang3;

        ang = racer4->rot.y;
        ang2 = fmod(ang, 360.0);
        ang3 = ang2;
        racer4->rot.y = ang3;
        racer4->rot.x = racer4->rot.z = 0.0f;
        Hu3DModelPosSetV(model2, &racer4->pos);
        Hu3DModelRotSetV(model2, &racer4->rot);
        racer3->state++;
    }
}

/* Turns a position (x, z) and a heading by the angle between the two course markers; returns the second marker. */
f32 fn_1_D2A0(Vec *pos, Vec *rot)
{
    f32 x;
    f32 z;
    f32 ang;
    f32 s;
    f32 c;
    f32 ry;
    f32 ryMod;
    f32 ryMod2;

    if (pos != NULL) {
        x = pos->x;
        z = pos->z;
        ang = lbl_1_bss_3C8 - lbl_1_bss_3CC;
        s = sin(M_PI * ang / 180.0);
        c = cos(M_PI * ang / 180.0);
        pos->x = x * c - z * s;
        pos->z = x * s + z * c;
    }
    if (rot != NULL) {
        ry = rot->y + (lbl_1_bss_3CC - lbl_1_bss_3C8);
        ryMod = fmod(ry, 360.0);
        ryMod2 = ryMod;
        rot->y = ryMod2;
    }
    return lbl_1_bss_3CC;
}

f32 fn_1_D450(void)
{
    return lbl_1_bss_3D0;
}

/* Maps a position to one of 16 sectors (22.5 degrees each) around the origin, relative to the course heading, and returns its value. */
s32 fn_1_D460(Vec *pos, s32 step)
{
    f32 ang;
    f32 angMod;
    s32 idx;

    ang = 180.0 * (atan2(pos->x, pos->z) / M_PI);
    ang -= lbl_1_bss_3CC + lbl_1_bss_3D0 * (f32)(step + 1);
    angMod = fmod(ang, 360.0);
    ang = angMod;
    if (ang < 0.0) {
        ang += 360.0;
    }
    idx = ang / 22.5;
    if (idx < 0) {
        idx = 0;
    }
    if (idx >= 16) {
        idx = 15;
    }
    return lbl_1_bss_380[idx];
}

/* Number of live world entries of kind 0 or 1 (the contests still running). */
s32 fn_1_D5C0(void)
{
    s32 count = 0;
    OMOBJ *obj = lbl_1_bss_3C4;
    M770WORLD *world;
    M770ENT *ent;
    s32 i;

    if (obj != NULL) {
        world = obj->data;
        ent = world->ents;
        for (i = 0; i < 0x24; i++, ent++) {
            if (ent->active != 0 && ent->kind < 2) {
                count++;
            }
        }
    }
    return count;
}

/* Number of live world entries of kind 1. */
s32 fn_1_D648(void)
{
    s32 count = 0;
    OMOBJ *obj = lbl_1_bss_3C4;
    M770WORLD *world;
    M770ENT *ent;
    s32 i;

    if (obj != NULL) {
        world = obj->data;
        ent = world->ents;
        for (i = 0; i < 0x24; i++, ent++) {
            if (ent->active != 0) {
                if (ent->kind == 1) {
                    count++;
                }
            }
        }
    }
    return count;
}

s32 fn_1_D6D0(void)
{
    return lbl_1_bss_3C0;
}

/* Creates the 4 byte object that tracks the finish state (hook D784 does nothing). */
void fn_1_D6E0(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    lbl_1_bss_5DC = objman;
    obj = omAddObjEx(lbl_1_bss_5DC, 0x10, 1, 0, -1, fn_1_D784);
    lbl_1_bss_5D8 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
}

void fn_1_D780(OMOBJ *obj)
{
}

void fn_1_D784(OMOBJ *obj)
{
}

/* Collision world. */
void fn_1_D788(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x14, 0, 0, -1, fn_1_D814);
    lbl_1_bss_5E0 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x74, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x74);
}

void fn_1_D810(void)
{
}

void fn_1_D814(OMOBJ *obj)
{
    fn_1_D878(obj);
    obj->objFunc = fn_1_D850;
}

void fn_1_D850(OMOBJ *obj)
{
    fn_1_DAEC(obj);
}

/* Creates the score boxes, digit counters and icons of the four players. */
void fn_1_D878(OMOBJ *obj)
{
    M770HUD *hud;
    s32 i;
    s32 j;
    MGSCORE *digits;
    HUSPR_GROUPID box;
    M770HUDWORK *work = obj->data;
    s16 grp;
    ANIMDATA *iconAnim;
    ANIMDATA *backAnim;


    iconAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x94000E, 0x10000000, 2));
    backAnim = HuSprAnimRead(HuDataSelHeapReadNum(0xBA0019, 0x10000000, 2));
    for (i = 0; i < 4; i++) {
        hud = &work->hud[i];
        box = MgScoreBoxCreateChar(0x70, 0x30, GwPlayerConf[i].charNo);
        hud->box = box;
        MgScoreBoxCharColorSet(box, (s16)i);
        MgScoreBoxDispSet(box, 0);
        MgScoreBoxTPLvlSet(box, 0.0f);
        digits = MgScoreCreate(0xBA001A, -1, 1);
        hud->digits = digits;
        MgScoreDigitNumSet(digits, 2);
        MgScoreDispOff(digits);
        MgScoreColorSet(digits, 0xFF, 0xD8, 0x15);
        MgScorePriSet(digits, 10);
        hud->anim = 0;
        hud->scale = 1.0f;
        hud->grp = grp = HuSprGrpCreate(2);
        HuSprGrpMemberSet(grp, 0, HuSprCreate(iconAnim, 0x32, 0));
        HuSprPosSet(grp, 0, -11.0f, 0.0f);
        HuSprGrpMemberSet(grp, 1, HuSprCreate(backAnim, 0x32, 0));
        HuSprPosSet(grp, 1, 4.0f, 0.0f);
        HuSprBankSet(grp, 1, 0xF);
        HuSprColorSet(grp, 1, 0xFF, 0xFF, 0xFF);
        for (j = 0; j < 2; j++) {
            HuSprAttrSet(grp, j, 1);
            HuSprAttrSet(grp, j, 4);
        }
        hud->x = lbl_1_data_660[i].x;
        hud->y = lbl_1_data_660[i].y;
        fn_1_DCE8(hud);
    }
}

/* HUD update: state 1 shows everything, state 2 animates the counters. */
void fn_1_DAEC(OMOBJ *obj)
{
    M770HUD *hud;
    s32 i;
    M770HUDWORK *work = obj->data;
    MGSCORE *digits;
    s32 j;
    HUSPR_GROUPID box;
    s16 grp;


    switch (work->state) {
        case 0:
            break;
        case 1:
            for (i = 0; i < 4; i++) {
                hud = &work->hud[i];
                box = hud->box;
                MgScoreBoxDispSet(box, 1);
                MgScoreBoxTPLvlSet(box, 1.0f);
                digits = hud->digits;
                MgScoreDispOn(digits);
                grp = hud->grp;
                for (j = 0; j < 2; j++) {
                    HuSprAttrReset(grp, j, 4);
                }
            }
            work->state++;
        case 2:
            for (i = 0; i < 4; i++) {
                hud = &work->hud[i];
                switch (hud->anim) {
                    case 0:
                        break;
                    case 1:
                        hud->anim++;
                        hud->scale = 1.0f;
                    case 2:
                        if ((hud->scale += 0.2) < 1.8) {
                            break;
                        }
                        hud->anim++;
                    case 3:
                        if ((hud->scale -= 0.1) > 1.0) {
                            break;
                        }
                        hud->anim = 0;
                        hud->scale = 1.0f;
                        break;
                }
                digits = hud->digits;
                if (hud->score > 99) {
                    hud->score = 99;
                }
                MgScoreValueIntSet(digits, hud->score);
                MgScoreDigitScaleSet(digits, hud->scale, hud->scale);
            }
            break;
    }
}

void fn_1_DCE8(M770HUD *hud)
{
    f32 x = hud->x;
    f32 y = hud->y;

    MgScoreBoxPosSet(hud->box, x, y);
    MgScorePosSet(hud->digits, 37.0f + (39.0f + (-56.0f + x)), y);
    HuSprGrpPosSet(hud->grp, x, y);
}

/* Starts the game: the HUD state goes from 0 to 1 once. */
void fn_1_DD94(void)
{
    M770HUDWORK *work;

    if (lbl_1_bss_5E0 != NULL) {
        work = lbl_1_bss_5E0->data;
        if (work->state == 0) {
            work->state++;
        }
    }
}

/* Adds to a player's counter (max 99). */
void fn_1_DDE8(s32 player, s32 add)
{
    M770HUDWORK *work;
    M770HUD *hud;

    if (lbl_1_bss_5E0 != NULL) {
        work = lbl_1_bss_5E0->data;
        if (work->state != 0) {
            hud = &work->hud[player];
            add += hud->score;
            if (add > 99) {
                add = 99;
            }
            hud->score = add;
            hud->anim = 1;
        }
    }
}

/* Returns a player's counter. */
s32 fn_1_DE64(s32 player)
{
    s32 score = 0;
    M770HUDWORK *work;

    if (lbl_1_bss_5E0 != NULL) {
        work = lbl_1_bss_5E0->data;
        score = work->hud[player].score;
    }
    return score;
}

/* Returns a player's HUD position. */
void fn_1_DEBC(s32 player, f32 *x, f32 *y)
{
    M770HUDWORK *work;
    M770HUD *hud;

    if (lbl_1_bss_5E0 != NULL) {
        work = lbl_1_bss_5E0->data;
        hud = &work->hud[player];
        *x = hud->x;
        *y = hud->y;
    }
}

void fn_1_DF1C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x12, 0, 0, -1, fn_1_DFA8);
    lbl_1_bss_5E8 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x4D8, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x4D8);
}

void fn_1_DFA4(void)
{
}

void fn_1_DFA8(OMOBJ *obj)
{
    fn_1_DFE4(obj);
    obj->objFunc = fn_1_E19C;
}

/* Builds the collision map from the registered bodies and installs fn_1_FB04 as every dynamic body's hit callback. */
void fn_1_DFE4(OMOBJ *obj)
{
    M774COLBODY **tbl = (M774COLBODY **)obj->data;
    s16 models[0xA];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M774COLACTOR *actor;
    M774COLPARAM *param;
    M774COLBODY *b;

    for (i = 0; i < 0x12C; i++) {
        b = tbl[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            b->colId = nDyn++;
        }
    }
    for (i = 0; i < 0xA; i++) {
        b = *(M774COLBODY **)((u8 *)tbl + i * 4 + 0x4B0);
        if (b != NULL && b->kind == 0xC) {
            models[nStatic] = b->model;
            b->meshId = nStatic++;
        }
    }
    ColMapInit(models, nStatic, nDyn);
    for (i = 0; i < 0x12C; i++) {
        b = tbl[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            actor = ColMapActorGetSafe(b->colId);
            param = &b->param;
            param->unkC = actor->param.unkC;
            param->unk1C = actor->param.unk1C;
            param->unk20 = actor->param.unk20;
            param->hit = fn_1_FB04;
            param->body = b;
            ColMapActorParamSet(param, b->colId);
        }
    }
    for (i = 0; i < 0xA; i++) {
        b = *(M774COLBODY **)((u8 *)tbl + i * 4 + 0x4B0);
        if (b != NULL && b->kind == 0xC) {
            ColMapMaskSet(b->meshId, b->mask);
        }
    }
}


/* Floating point classification (NaN and infinity checks of the position). */
#define M774_HI(x) (*(int *)&(x))
#define M774_FP_NAN 1
#define M774_FP_INF 2
#define M774_FP_ZERO 3
#define M774_FP_NORMAL 4
#define M774_FP_SUBNORMAL 5

inline s32 M774FpClassify(f32 value)
{
    switch (M774_HI(value) & 0x7F800000) {
    case 0x7F800000:
        if ((M774_HI(value) & 0x007FFFFF) != 0) {
            return M774_FP_NAN;
        }
        return M774_FP_INF;
    case 0:
        if ((M774_HI(value) & 0x007FFFFF) != 0) {
            return M774_FP_SUBNORMAL;
        }
        return M774_FP_ZERO;
    }
    return M774_FP_NORMAL;
}

#define M774_ISNAN(x) (M774FpClassify(x) == M774_FP_NAN)
#define M774_ISINF(x) (M774FpClassify(x) == M774_FP_INF)

static inline s32 M774PosInvalid(Vec *pos)
{
    return M774_ISNAN(pos->x) || M774_ISINF(pos->x) || M774_ISNAN(pos->y) || M774_ISINF(pos->y)
        || M774_ISNAN(pos->z) || M774_ISINF(pos->z);
}

typedef struct M774BodySlots_s {
    M774BODYEXT *dyn[0x12C];
    M774BODYEXT *stat[0xA];
} M774BODYSLOTS;

extern void fn_800821B0(void);
extern void ColMapActorExec(void);
extern void ColMapActorPosSet(Vec *pos, s32 id);
extern void ColMapActorPosGet(Vec *pos, s32 id);

void fn_1_E19C(OMOBJ *obj)
{
    M774BODYSLOTS *work;
    M774BODYEXT *first;
    M774BODYEXT *second;
    M774BODYEXT *ext;
    M774BODYEXT *hdr1;
    M774BODYEXT *hdr2;
    Vec *pos;
    u32 mask;
    s32 i;
    s32 j;

    work = obj->data;
    for (i = 0; i < 0x12C; i++) {
        first = work->dyn[i];
        if (first != NULL) {
            if (first->body.kind == 0) {
                first->ground = first->hitObj;
                first->hitObj = NULL;
                first->unk58 = 0;
            }
        }
    }
    for (j = 0; j < 0xA; j++) {
        second = work->stat[j];
        if (second != NULL) {
            hdr2 = second;
            hdr2->body.status = 0;
        }
    }
    fn_800821B0();
    for (i = 0; i < 0x12C; i++) {
        first = work->dyn[i];
        if (first != NULL && first->body.kind == 0) {
            ext = first;
            if (ext->colEnable != 0) {
                ext->body.pos->y -= 5.0;
                ColMapActorPosSet(ext->body.pos, ext->colId);
            }
        }
    }
    ColMapActorExec();
    for (i = 0; i < 0x12C; i++) {
        first = work->dyn[i];
        if (first != NULL && first->body.kind == 0) {
            ext = first;
            if (ext->colEnable != 0) {
                ColMapActorPosGet(ext->body.pos, ext->colId);
                if (ext->hitObj == NULL) {
                    ext->body.pos->y += 5.0;
                }
            }
        }
    }
    for (i = 0; i < 0x12C; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if ((hdr1->body.active & 1U) == 0 || hdr1->body.kind != 0) {
            continue;
        }
        for (j = i + 1; j < 0x12C; j++) {
            second = work->dyn[j];
            if (second == NULL) {
                continue;
            }
            hdr2 = second;
            if ((hdr2->body.active & 1U) == 0) {
                continue;
            }
            mask = hdr1->body.mask & hdr2->body.mask;
            if ((mask & 0xF) == 0 || (mask & ~0xF) == 0) {
                continue;
            }
            if (hdr1->body.ignore != NULL && hdr1->body.ignore == hdr2->body.obj) {
                continue;
            }
            if (hdr2->body.ignore != NULL && hdr2->body.ignore == hdr1->body.obj) {
                continue;
            }
            if (hdr2->body.kind == 0) {
                fn_1_E9B8(&first->body, &second->body);
            }
        }
        if ((hdr1->body.active & 2U) != 0) {
            continue;
        }
        for (j = 0; j < 0xA; j++) {
            second = work->stat[j];
            if (second == NULL) {
                continue;
            }
            hdr2 = second;
            if ((hdr2->body.active & 1U) == 0) {
                continue;
            }
            mask = hdr1->body.mask & hdr2->body.mask;
            if ((mask & 0xF) == 0 || (mask & ~0xF) == 0) {
                continue;
            }
            if (hdr1->body.ignore != NULL && hdr1->body.ignore == hdr2->body.obj) {
                continue;
            }
            if (hdr2->body.ignore != NULL && hdr2->body.ignore == hdr1->body.obj) {
                continue;
            }
            switch (hdr2->body.kind) {
            case 10:
                if (fn_1_EDC0(&first->body, (struct M774Ring_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 11:
                if (fn_1_F0A0(first, (struct M774Wall_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            }
        }
    }
    for (i = 0; i < 0x12C; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if (hdr1->body.kind == 0) {
            ext = first;
            pos = ext->body.pos;
            if (M774PosInvalid(pos)) {
                *ext->body.pos = ext->body.lastPos;
            }
        }
        if (hdr1->body.update != NULL) {
            ((void (*)(OMOBJ *))hdr1->body.update)(hdr1->body.obj);
        }
        if (hdr1->body.kind == 0) {
            ext = first;
            ext->body.lastPos = *ext->body.pos;
        }
    }
}

/* Pushes two overlapping dynamic bodies apart in XZ (spheres of radius body.radius) and calls their hit callbacks. */
s32 fn_1_E9B8(M774BODY *a, M774BODY *b)
{
    Vec *posA = a->pos;
    Vec *posB = b->pos;
    f32 x;
    f32 y;
    f32 z;
    f32 reach;
    f32 dist;
    f32 dirX;
    f32 dirZ;

    x = posB->x - posA->x;
    y = posB->y - posA->y;
    z = posB->z - posA->z;
    dist = sqrtf(z * z + (x * x + y * y));
    reach = a->radius + b->radius;
    if (reach > dist) {
        if (0.0 == dist) {
            dirX = 0.0f;
            dirZ = -1.0f;
        } else {
            dirX = x / dist;
            dirZ = z / dist;
        }
        if (0.0 != a->unk54 || 0.0 == b->unk54) {
            a->pos->x += x - dirX * reach;
            a->pos->z += z - dirZ * reach;
        }
        if (0.0 != b->unk54 || 0.0 == a->unk54) {
            b->pos->x += -x + dirX * reach;
            b->pos->z += -z + dirZ * reach;
        }
        if (a->vel != NULL) {
            a->unk3C = *a->vel;
        }
        if (b->vel != NULL) {
            b->unk3C = *b->vel;
        }
        if (a->hit != NULL) {
            ((M774HITFUNC)a->hit)(a, b);
        }
        if (b->hit != NULL) {
            ((M774HITFUNC)b->hit)(b, a);
        }
        return 1;
    }
    return 0;
}

/* Pushes a body back onto the ring boundary when it crosses it, and calls its hit callback. */
s32 fn_1_EDC0(M774BODY *body, M774RING *ring)
{
    f32 x;
    f32 z;
    f32 dist;
    f32 reach;
    f32 angle;

    x = body->pos->x - ring->center.x;
    z = body->pos->z - ring->center.z;
    dist = sqrtf(x * x + z * z);
    reach = body->radius + ring->radius;
    if ((ring->dir != 0 && dist >= reach) || (ring->dir == 0 && dist <= reach)) {
        angle = (f32)(180.0 * (atan2(x, z) / M_PI));
        body->pos->x = ring->center.x + reach * sin((M_PI * angle) / 180.0);
        body->pos->z = ring->center.z + reach * cos((M_PI * angle) / 180.0);
        if (body->hit != NULL) {
            ((M774HITFUNC)body->hit)(body, (M774BODY *)ring);
        }
        return 1;
    }
    return 0;
}

/* Tests a body against a wall; if it was resting on something, retries a step lower. On a hit records the wall
 * (or applies the conveyor velocity) and calls the body's hit callback. */
s32 fn_1_F0A0(M774BODYEXT *ext, M774WALL *wall)
{
    s32 hit;
    f32 vy;
    Vec save;

    hit = fn_1_F278(&ext->body, (M774PATH *)wall);
    if (hit == 0 && ext->hitObj == NULL && wall->mode != 1) {
        vy = (ext->body.vel != NULL) ? ext->body.vel->y : 0.0;
        if (vy <= 0.0 && ext->ground != NULL) {
            save = *ext->body.pos;
            ext->body.pos->y -= 10.0;
            hit = fn_1_F278(&ext->body, (M774PATH *)wall);
            if (hit == 0) {
                *ext->body.pos = save;
            }
        }
    }
    if (hit != 0) {
        if (wall->mode != 1) {
            ext->hitObj = (void *)wall->obj;
        } else if (0.0 != wall->scale && ext->body.vel != NULL) {
            fn_1_56E4(ext->body.vel, &wall->surfVel, wall->scale, ext->body.vel);
        }
        if (ext->body.hit != NULL) {
            ((M774HITFUNC)ext->body.hit)(&ext->body, (M774BODY *)wall);
        }
    }
    return hit;
}

s32 fn_1_F278(M774BODY *body, M774PATH *path)
{
    s32 ax1 = lbl_1_data_690[path->axis];
    s32 ax2 = lbl_1_data_69C[path->axis];
    s32 i;
    s32 hit;
    f32 *pos;
    f32 *oldPos;
    f32 *vel;
    f32 *surf;
    f32 *contact;
    M774PATHSEG *seg;
    f32 *mid;
    f32 u;
    f32 q;
    f32 v;
    f32 dz;
    f32 dx;
    f32 angc;
    f32 edge;
    f32 len;
    f64 vAbs;
    f64 vAbs2;
    f32 ang;
    Vec prev;
    Vec delta;
    Vec *push;
    hit = 0;

    if (path->ready == 0) {
        fn_1_F92C(path);
        path->ready = 1;
    }
    pos = &body->pos->x;
    oldPos = &body->lastPos.x;
    prev = *body->pos;
    path->push.x = 0.0f;
    path->push.y = 0.0f;
    path->push.z = 0.0f;
    push = &path->push; // MATCH HACK
    vel = &body->vel->x;
    path->surfVel.x = 0.0f;
    path->surfVel.y = 0.0f;
    path->surfVel.z = 0.0f;
    surf = &path->surfVel.x;
    path->contact.x = 0.0f;
    path->contact.y = 0.0f;
    path->contact.z = 0.0f;
    contact = &path->contact.x;
    seg = path->seg;
    if (seg->next == 0) {
        return hit;
    }
    for (i = 0; i < path->count; i++, seg++) {
        mid = &seg->mid.x;
        dx = oldPos[ax1] - mid[ax1];
        dz = oldPos[ax2] - mid[ax2];
        u = dx * seg->cosA - dz * seg->sinA;
        v = dx * seg->sinA + dz * seg->cosA;
        if (u < 0.0) {
            continue;
        }
        dx = pos[ax1] - mid[ax1];
        dz = pos[ax2] - mid[ax2];
        v = dx * seg->sinA + dz * seg->cosA;
        vAbs = __fabs(v);
        if (vAbs > seg->dist + body->radius) {
            continue;
        }
        u = dx * seg->cosA - dz * seg->sinA;
        vAbs2 = __fabs(v);
        if (vAbs2 - seg->dist <= 0.0) {
            if (u > body->radius) {
                continue;
            }
            u = body->radius;
        } else {
            if (v >= 0.0) {
                edge = seg->dist;
            } else {
                edge = -seg->dist;
            }
            dz = edge;
            q = v - dz;
            len = sqrt(u * u + q * q);
            if (len > body->radius) {
                continue;
            }
            ang = atan2(u, q);
            angc = ang;
            u = body->radius * sin(angc);
            v = dz + body->radius * cos(angc);
        }
        pos[ax1] = mid[ax1] + u * seg->cosB - v * seg->sinB;
        pos[ax2] = v * seg->cosB + (mid[ax2] + u * seg->sinB);
        contact[ax1] = mid[ax1] - v * seg->sinB;
        contact[ax2] = mid[ax2] + v * seg->cosB;
        PSVECSubtract(body->pos, &prev, &delta);
        PSVECAdd(&path->push, &delta, &path->push);
        prev = *body->pos;
        if (vel != NULL) {
            dx = vel[ax1];
            dz = vel[ax2];
            u = dx * seg->cosA - dz * seg->sinA;
            v = dx * seg->sinA + dz * seg->cosA;
            u = -u;
            surf[ax1] = u * seg->cosB - v * seg->sinB;
            surf[ax2] = u * seg->sinB + v * seg->cosB;
        }
        hit = 1;
    }
    return hit;
}

/* Precomputes the midpoint, heading and normal offset of every segment of a path (closing the loop if path->loop). */
void fn_1_F92C(M774PATH *path)
{
    s32 ax1 = lbl_1_data_690[path->axis];
    s32 ax2 = lbl_1_data_69C[path->axis];
    s32 done = 0;
    s32 wrapped = 0;
    M774PATHSEG *seg;
    M774PATHSEG *next;
    f32 *a;
    f32 *b;
    f32 d1;
    f32 d2;
    f32 ang;
    f32 angc;

    path->count = 0;
    seg = path->seg;
    if (seg->next != 0) {
        next = seg + 1;
        while (done == 0) {
            done = wrapped;
            PSVECAdd(&seg->pos, &next->pos, &seg->mid);
            PSVECScale(&seg->mid, &seg->mid, 0.5f);
            a = &seg->pos.x;
            b = &seg->mid.x;
            d1 = a[ax1] - b[ax1];
            d2 = a[ax2] - b[ax2];
            ang = atan2(d1, d2);
            angc = ang;
            seg->sinA = sin(angc);
            seg->cosA = cos(angc);
            seg->sinB = sin(-angc);
            seg->cosB = cos(-angc);
            seg->dist = d1 * seg->sinA + d2 * seg->cosA;
            if (next->next != 0) {
                next++;
            } else if (path->loop != 0) {
                next = path->seg;
                wrapped = 1;
            } else {
                done = 1;
            }
            seg++;
            path->count++;
        }
    }
}

/* Collision hit callback: finds the static body whose mesh was hit and records the contact in the dynamic body. */
void fn_1_FB04(M774COLACTOR *actor, M774COLBODY *arg)
{
    M774COLBODY *body = arg;
    OMOBJ *obj;
    M774COLWORK *work;
    M774HIT *hit;
    M774COLBODY *st;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_5E8;
        work = obj->data;
        hit = &actor->hit[actor->hitIdx];
        for (i = 0; i < 0xA; i++) {
            st = *(M774COLBODY **)((u8 *)work + 0x4B0 + i * 4);
            if (st != NULL && st->kind == 0xC && st->meshId == hit->mesh) {
                body->hitObj = st->obj;
                body->hitFlags = actor->flags;
                body->hitB = hit->b;
                body->hitMesh = hit->mesh;
                body->hitA = hit->a;
                break;
            }
        }
    }
}

s32 fn_1_FC10(M774BODY *body)
{
    OMOBJ *obj = lbl_1_bss_5E8;
    M774BODY **list = obj->data;
    M774BODY **p = list;
    s32 i;

    for (i = 0; i < 0x12C; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i;
        }
    }
    return -1;
}

s32 fn_1_FC88(M774BODY *body)
{
    OMOBJ *obj = lbl_1_bss_5E8;
    void *data = obj->data;
    M774BODY **p = (M774BODY **)((u8 *)data + 0x4B0);
    s32 i;

    for (i = 0; i < 0xA; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i + 0x12C;
        }
    }
    return -1;
}

/* Frees slot idx of the body table (the first 0x12C are dynamic bodies, the next 10 static ones at data+0x4B0). */
void fn_1_FD00(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_5E8;
    M774BODY **list = obj->data;

    if (idx >= 0) {
        if (idx < 0x12C) {
            list[idx] = NULL;
        }
        idx -= 0x12C;
        if (idx < 10) {
            *(M774BODY **)((u8 *)list + idx * 4 + 0x4B0) = NULL;
        }
    }
}

M774BODY *fn_1_FD64(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_5E8;
    M774BODY **list = obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 0x12C) {
        return list[idx];
    }
    idx -= 0x12C;
    if (idx < 0xA) {
        return *(M774BODY **)((u8 *)list + idx * 4 + 0x4B0);
    }
    return NULL;
}


/* Finds the body with the given type and id in the ten-slot table at data+0x4b0. */
M774BODY *fn_1_FDD4(u32 type, s32 id)
{
    OMOBJ *obj;
    M774BODY **list;
    M774BODY *slot;
    M774BODY *body;
    s32 i;

    if (lbl_1_bss_5E8 != NULL) {
        obj = lbl_1_bss_5E8;
        list = obj->data;
        for (i = 0; i < 10; i++) {
            slot = *(M774BODY **)((u8 *)list + i * 4 + 0x4b0);
            if (slot != NULL) {
                body = slot;
                if (body->type == type && body->id == id) {
                    return slot;
                }
            }
        }
    }
    return NULL;
}

/* Divide an unsigned two-word integer; the C expression calls this assembly helper. */
asm unsigned long long fn_1_100D0(unsigned long long dividend, unsigned long long divisor) {
	nofralloc
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	adde    r4,r4,r4
	adde    r3,r3,r3
	blr
lab9:
	li      r4,0
	li      r3,0
	blr
}


/* Divide a signed two-word integer; the C expression calls this assembly helper. */
asm long long fn_1_101BC(long long dividend, long long divisor) {
	nofralloc
	stwu    r1,-16(r1)
	rlwinm. r9,r3,0,0,0
	beq     cr0,positive1
	subfic  r4,r4,0
	subfze  r3,r3
positive1:
	stw     r9,8(r1)
	rlwinm. r10,r5,0,0,0
	beq     cr0,positive2
	subfic  r6,r6,0
	subfze  r5,r5
positive2:
	stw     r10,12(r1)
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	adde    r4,r4,r4
	adde    r3,r3,r3
	lwz     r9,8(r1)
	lwz     r10,12(r1)
	xor.    r7,r9,r10
	beq     cr0,no_adjust
	cmpwi   cr0,r9,0
	subfic  r4,r4,0
	subfze  r3,r3

no_adjust:
	b       func_end

lab9:
	li      r4,0
	li      r3,0
func_end:
	addi    r1,r1,16
	blr
}

/* fn_1_102F4: runtime __mod2u (statically linked copy). */
asm unsigned long long fn_1_102F4(unsigned long long dividend, unsigned long long divisor) {
	nofralloc
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	mr      r4,r8
	mr      r3,r7
	blr
lab9:
	blr
}

/* fn_1_103D8: runtime __mod2i (statically linked copy). */
asm long long fn_1_103D8(long long dividend, long long divisor) {
	nofralloc

	cmpwi   cr7,r3,0
	bge     cr7,positive1
	subfic  r4,r4,0
	subfze  r3,r3
positive1:
	cmpwi   cr0,r5,0
	bge     cr0,positive2
	subfic   r6,r6,0
	subfze   r5,r5
positive2:
	cmpwi   cr0,r3,0
	cntlzw  r0,r3
	cntlzw  r9,r4
	bne     cr0,lab1
	addi    r0,r9,32
lab1:
	cmpwi   cr0,r5,0
	cntlzw  r9,r5
	cntlzw  r10,r6
	bne     cr0,lab2
	addi    r9,r10,32
lab2:
	cmpw    cr0,r0,r9
	subfic  r10,r0,64
	bgt     cr0,lab9
	addi    r9,r9,1
	subfic  r9,r9,64
	add     r0,r0,r9
	subf    r9,r9,r10
	mtctr   r9
	cmpwi   cr0,r9,32
	addi    r7,r9,-32
	blt     cr0,lab3
	srw     r8,r3,r7
	li      r7,0
	b       lab4
lab3:
	srw     r8,r4,r9
	subfic  r7,r9,32
	slw     r7,r3,r7
	or      r8,r8,r7
	srw     r7,r3,r9
lab4:
	cmpwi   cr0,r0,32
	addic   r9,r0,-32
	blt     cr0,lab5
	slw     r3,r4,r9
	li      r4,0
	b       lab6
lab5:
	slw     r3,r3,r0
	subfic  r9,r0,32
	srw     r9,r4,r9
	or      r3,r3,r9
	slw     r4,r4,r0
lab6:
	li      r10,-1
	addic   r7,r7,0
lab7:
	adde    r4,r4,r4
	adde    r3,r3,r3
	adde    r8,r8,r8
	adde    r7,r7,r7
	subfc   r0,r6,r8
	subfe.  r9,r5,r7
	blt     cr0,lab8
	mr      r8,r0
	mr      r7,r9
	addic   r0,r10,1
lab8:
	bdnz    lab7
	mr      r4,r8
	mr      r3,r7
lab9:
	bge     cr7,no_adjust
	subfic  r4,r4,0
	subfze  r3,r3
no_adjust:
	blr
}

/* fn_1_104E4: runtime __shl2i (statically linked copy). */
asm long long fn_1_104E4(long long value, int shift) {
	nofralloc
	subfic  r8,r5,32
	subic   r9,r5,32
	slw     r3,r3,r5
	srw     r10,r4,r8
	or      r3,r3,r10
	slw     r10,r4,r9
	or      r3,r3,r10
	slw     r4,r4,r5
	blr
}

/* fn_1_10508: runtime __shr2u (statically linked copy). */
asm unsigned long long fn_1_10508(unsigned long long value, int shift) {
	nofralloc
	subfic  r8,r5,32
	subic   r9,r5,32
	srw     r4,r4,r5
	slw     r10,r3,r8
	or      r4,r4,r10
	srw     r10,r3,r9
	or      r4,r4,r10
	srw     r3,r3,r5
	blr
}

/* fn_1_1052C: runtime __shr2i (statically linked copy). */
asm long long fn_1_1052C(long long value, int shift) {
	nofralloc
	subfic  r8, r5, 0x20
	addic.  r9, r5, -0x20
	srw     r4, r4, r5
	slw     r10, r3, r8
	or      r4, r4, r10
	sraw    r10, r3, r9
	ble     around
	or      r4, r4, r10
around:
	sraw    r3, r3, r5
	blr
}

/* fn_1_10554: runtime __cvt_sll_dbl (statically linked copy). */
asm double fn_1_10554(long long value) {
	nofralloc
	stwu     r1, -16(r1)
	rlwinm.  r5, r3, 0, 0, 0
	beq      positive
	subfic   r4, r4, 0
	subfze   r3, r3
positive:
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	sub      r6, r6, r7
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
	or       r3, r5, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	addi     r1, r1, 16
	blr
}
/* fn_1_10604: runtime __cvt_ull_dbl (statically linked copy). */
asm double fn_1_10604(unsigned long long value) {
	nofralloc
	stwu     r1, -16(r1)
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	addi     r1, r1, 16
	blr
}
/* fn_1_106A0: runtime __cvt_sll_flt (statically linked copy). */
asm float fn_1_106A0(long long value)
{
	nofralloc
	stwu     r1, -0x10(r1)
	rlwinm. r5, r3, 0, 0, 0
	beq      magnitude
	subfic   r4, r4, 0
	subfze   r3, r3
magnitude:
	or. r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 0x1a, 0, 4
	srawi    r9, r9, 0x1f
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 0x20
	addic    r9, r7, -32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 0x15, 0x1f
	cmpwi    r7, 0x400
	addi     r6, r6, 0x43e
	blt      noround
	bgt      round
	rlwinm. r7, r4, 0, 0x14, 0x14
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 0x15, 0, 0x1f
	rlwimi   r4, r3, 0x15, 0, 0xa
	rlwinm   r3, r3, 0x15, 0xc, 0x1f
	rlwinm   r6, r6, 0x14, 0, 0xb
	or       r3, r6, r3
	or       r3, r5, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 0xc(r1)
	lfd      f1, 8(r1)
	frsp     f1, f1
	addi     r1, r1, 0x10
	blr
}

/* fn_1_10754: runtime __cvt_ull_flt (statically linked copy). */
asm float fn_1_10754(unsigned long long value) {
	nofralloc
	stwu     r1, -16(r1)
	or.      r7, r3, r4
	li       r6, 0
	beq      zero
	cntlzw   r7, r3
	cntlzw   r8, r4
	rlwinm   r9, r7, 26, 0, 4
	srawi    r9, r9, 31
	and      r9, r9, r8
	add      r7, r7, r9
	subfic   r8, r7, 32
	subic    r9, r7, 32
	slw      r3, r3, r7
	srw      r10, r4, r8
	or       r3, r3, r10
	slw      r10, r4, r9
	or       r3, r3, r10
	slw      r4, r4, r7
	subf     r6, r7, r6
	rlwinm   r7, r4, 0, 21, 31
	cmpwi    r7, 0x400
	addi     r6, r6, 1086
	blt      noround
	bgt      round
	rlwinm.  r7, r4, 0, 20, 20
	beq      noround
round:
	addic    r4, r4, 0x800
	addze    r3, r3
	addze    r6, r6
noround:
	rlwinm   r4, r4, 21, 0, 31
	rlwimi   r4, r3, 21, 0, 10
	rlwinm   r3, r3, 21, 12, 31
	rlwinm   r6, r6, 20, 0, 11
	or       r3, r6, r3
zero:
	stw      r3, 8(r1)
	stw      r4, 12(r1)
	lfd      f1, 8(r1)
	frsp     f1, f1
	addi     r1, r1, 16
	blr
}
