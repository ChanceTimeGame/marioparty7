#include "dolphin.h"
#include "game/board/opening_ext.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/gamemes.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/sprite.h"

/*
 * m769: two-player minigame built on the same scene framework as m774 (light, fog, camera
 * managers, model cache, collision bodies). Framework names follow m774 with m769 addresses.
 */

extern void *memset(void *dst, int val, u32 n);
extern u32 frand(void);
extern void Hu3D2Dto3D(Vec *src, s16 cameraBit, Vec *dst);
extern s8 HuPadStkX[4];
extern s8 HuPadStkY[4];
extern Vec CenterM[16];
extern Vec CRotM[16];
extern f32 CZoomM[16];

/* Light object work (bss_4A4). */
typedef struct M769Light_s {
    /* 0x00 */ s16 light;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec target;
    /* 0x20 */ Vec dir;
    /* 0x2C */ GXColor color;
} M769LIGHT; /* size 0x30 */

/* One entry of the fog table passed to fn_1_1CA4, terminated by layer == -1. */
typedef struct M769Fog_s {
    /* 0x00 */ s32 layer;
    /* 0x04 */ s32 cam;
    /* 0x08 */ s32 type;
    /* 0x0C */ f32 start;
    /* 0x10 */ f32 end;
    /* 0x14 */ GXColor color;
} M769FOG; /* size 0x18 */

/* Fog object work (bss_4A0). */
typedef struct M769FogWork_s {
    /* 0x00 */ M769FOG *table;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ f32 scale;
} M769FOGWORK; /* size 0xC */

/* Per camera state, 0xB8 bytes each. */
typedef struct M769Cam_s {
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
    /* 0x98 */ s32 state; /* fn_1_E38 intro state */
    /* 0x9C */ s32 timer;
    /* 0xA0 */ f32 blend; /* interpolation factor of the intro move */
    /* 0xA4 */ u8 unkA4[0xB8 - 0xA4];
} M769CAM; /* size 0xB8 */

/* Collision body registered with fn_1_10F84; first member of every actor work. */
typedef struct M769Body_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind; /* 0 dynamic body, 0xA/0xB ring/wall, 0xC static mesh */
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
} M769BODY; /* size 0x58 */

/* Sound queue entry and manager work (bss_498). */
typedef struct M769Snd_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 b;
    /* 0x08 */ s32 c;
    /* 0x0C */ s32 d;
    /* 0x10 */ s32 e;
    /* 0x14 */ s32 f;
} M769SND; /* size 0x18 */

typedef struct M769SndWork_s {
    /* 0x000 */ void *table;
    /* 0x004 */ void (*hook)(OMOBJ *obj);
    /* 0x008 */ M769SND queue[0x40];
} M769SNDWORK; /* size 0x608 */

/* Pan and volume range for a group of sound masks; the table ends at mask 0. */
typedef struct M769SndRange_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 panMin;
    /* 0x08 */ s32 panMax;
    /* 0x0C */ s32 volMin;
    /* 0x10 */ s32 volMid;
    /* 0x14 */ s32 volMax;
    /* 0x18 */ f32 distFar;
    /* 0x1C */ f32 distMid;
    /* 0x20 */ f32 distNear;
} M769SNDRANGE; /* size 0x24 */


typedef void (*M769CAMFUNC)(OMOBJ *obj, s32 mask, s32 cam);

/* Camera manager work (bss_49C). */
typedef struct M769CamWork_s {
    /* 0x000 */ u32 mask;
    /* 0x004 */ f32 shadowScale;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ Vec lightDir;
    /* 0x018 */ GXColor shadowColor;
    /* 0x01C */ M769CAMFUNC update;
    /* 0x020 */ M769CAM cam[16];
    /* 0xBA0 */ s32 initDone;
    /* 0xBA4 */ s32 unkBA4;
} M769CAMWORK; /* size 0xBA8 */

/* Camera fit parameters: look direction (target), up, vertical fov and viewport size with margins (pixels). */
typedef struct M769FitParams_s {
    /* 0x00 */ Vec direction;
    /* 0x0C */ Vec up;
    /* 0x18 */ f32 fov;
    /* 0x1C */ s32 width;
    /* 0x20 */ s32 height;
    /* 0x24 */ s32 marginX;
    /* 0x28 */ s32 marginY;
} M769FITPARAMS;

/* A sphere the camera must keep in view; `mask` selects which cameras it applies to. */
typedef struct M769FitSphere_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ Vec center;
    /* 0x10 */ f32 radius;
} M769FITSPHERE; /* size 0x14 */

#define M769_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M769_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))


typedef struct M769Params_s {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 height;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s32 mot[8];
    /* 0x34 */ s32 unk34;
} M769PARAMS; /* size 0x38 */
/* One motion record of a scene object description. */
typedef struct M769MotDesc_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M769MOTDESC; /* size 0xC */

/* Scene object description (table lbl_1_data_30C, terminated by count == -1). */
typedef struct M769Desc_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s16 id;
    /* 0x0E */ s16 layer;
    /* 0x10 */ u32 attr;
    /* 0x14 */ s32 shadow;
    /* 0x18 */ s32 dataNum;
    /* 0x1C */ M769MOTDESC *motions;
    /* 0x20 */ Vec *pos;
    /* 0x24 */ f32 rotY;
    /* 0x28 */ OMOBJFUNC func;
} M769DESC; /* size 0x2C */

/* Scene object work, 0x310 bytes. */
typedef struct M769Scene_s {
    /* 0x000 */ u8 unk0[0x100];
    /* 0x100 */ s32 camMask;
    /* 0x104 */ Vec pos;
    /* 0x110 */ u8 unk110[0x11C - 0x110];
    /* 0x11C */ Vec rot;
    /* 0x128 */ u8 unk128[0x138 - 0x128];
    /* 0x138 */ s32 motion;
    /* 0x13C */ s32 unk13C;
    /* 0x140 */ u8 unk140[0x1A0 - 0x140];
    /* 0x1A0 */ s32 unk1A0;
    /* 0x1A4 */ u8 unk1A4[0x1B8 - 0x1A4];
    /* 0x1B8 */ u32 attr;
    /* 0x1BC */ u8 unk1BC[0x234 - 0x1BC];
    /* 0x234 */ M769DESC *desc;
    /* 0x238 */ s32 index;
    /* 0x23C */ s32 unk23C;
    /* 0x240 */ Vec startPos;
    /* 0x24C */ u8 unk24C[0x250 - 0x24C];
    /* 0x250 */ s32 phase;
    /* 0x254 */ u8 unk254[0x308 - 0x254];
    /* 0x308 */ struct M769Ent_s *ents; /* only the pickup object (fn_1_A748) uses these */
    /* 0x30C */ s32 model;
} M769SCENE; /* size 0x310 */

/* Score slot of one player (UI handles plus the points). */
typedef struct M769ScoreSlot_s {
    /* 0x00 */ s32 score;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ s32 box;
    /* 0x10 */ s32 grp;
    /* 0x14 */ MGSCORE *digits;
    /* 0x18 */ s32 dirty; /* nonzero starts the pop animation of the digits */
    /* 0x1C */ f32 scale;
} M769SCORESLOT; /* size 0x20 */

typedef struct M769ScoreExt_s {
    /* 0x00 */ s32 a; /* shown (otherwise hidden) */
    /* 0x04 */ s32 b; /* first sprite bank 0 or 1 */
    /* 0x08 */ s32 c; /* second sprite bank 2 or 3 */
    /* 0x0C */ s32 grp;
    /* 0x10 */ f32 x;
    /* 0x14 */ f32 y;
} M769SCOREEXT; /* size 0x18 */

/* Score manager work (bss_B38), 0xE8 bytes. */
typedef struct M769ScoreWork_s {
    /* 0x00 */ s32 state; /* 0 disabled, 1 reveal the HUD, 2 running */
    /* 0x04 */ M769SCORESLOT slot[4];
    /* 0x84 */ s32 unk84;
    /* 0x88 */ M769SCOREEXT ext[4];
} M769SCOREWORK; /* size 0xE8 */


/* Tracker sub-object of a racer (initialized by fn_1_D260). */
typedef struct M769Trk_s {
    /* 0x00 */ s32 state;
    /* 0x04 */ s32 racerNo;
    /* 0x08 */ f32 radius;
    /* 0x0C */ f32 angle; /* degrees, rotation of the disc about x */
    /* 0x10 */ Vec *pos;
    /* 0x14 */ Vec *data; /* offset added to pos */
} M769TRK; /* size 0x18 */

/* One motion record: index into the object's motion ids, speed, attributes. */
typedef struct M769Mot_s {
    /* 0x00 */ u16 index;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M769MOT; /* size 0xC */

/* Racer work, 0x254 bytes. */
typedef struct M769Racer_s {
    /* 0x000 */ M769BODY body;
    /* 0x058 */ u8 unk58[0xF0 - 0x58];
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
    /* 0x150 */ u8 unk150[0x188 - 0x150];
    /* 0x188 */ f32 unk188;
    /* 0x18C */ s32 iscom;
    /* 0x190 */ s32 dif;
    /* 0x194 */ s32 comState; /* COM steering state (fn_1_92B0) */
    /* 0x198 */ s32 comWait;
    /* 0x19C */ f32 comDir; /* heading the COM steers towards */
    /* 0x1A0 */ s32 busy; /* waiting for the motion to end (fn_1_8CA4) */
    /* 0x1A4 */ s32 airborne; /* set while jumping in fn_1_7DAC */
    /* 0x1A8 */ s32 unk1A8;
    /* 0x1AC */ s32 motionEnd;
    /* 0x1B0 */ s32 sePlaying; /* looping SE 0x72A started */
    /* 0x1B4 */ s32 hudOn;
    /* 0x1B8 */ u32 attr;
    /* 0x1BC */ s32 hudSide;
    /* 0x1C0 */ s32 camKey; /* next camera keyframe the racer runs to */
    /* 0x1C4 */ f32 unk1C4;
    /* 0x1C8 */ f32 unk1C8;
    /* 0x1CC */ s32 timerA;
    /* 0x1D0 */ s32 seHandle;
    /* 0x1D4 */ s32 hudSidePrev;
    /* 0x1D8 */ Vec savePos;
    /* 0x1E4 */ M769TRK trk;
    /* 0x1FC */ M769PARAMS params;
    /* 0x234 */ s32 playerNo;
    /* 0x238 */ s32 charNo;
    /* 0x23C */ s32 state;
    /* 0x240 */ u8 unk240[4];
    /* 0x244 */ s32 voiceTick;
    /* 0x248 */ s32 flag248;
    /* 0x24C */ u8 unk24C[0x250 - 0x24C];
    /* 0x250 */ s32 phase;
} M769RACER; /* size 0x254 */

/* Light color followed by a fog table (see fn_1_1CA4). */
typedef struct M769Setup_s {
    /* 0x00 */ GXColor color;
    /* 0x04 */ M769FOG fog;
    /* 0x1C */ s32 end;
    /* 0x20 */ s32 pad[5];
} M769SETUP; /* size 0x34 */

/* Body of a pickup entity: the collision body plus its extra fields. */
typedef struct M769EntBody_s {
    /* 0x00 */ M769BODY body;
    /* 0x58 */ u8 unk58[0xF0 - 0x58];
} M769ENTBODY; /* size 0xF0 */

/* One pickup entity (0x80 of kind 0, then 4 of kind 1), owned by the object of fn_1_A748. */
typedef struct M769Ent_s {
    /* 0x00 */ s32 kind; /* 0 pickup, 1 special pickup, 2 score popup flying to the HUD */
    /* 0x04 */ s32 active; /* update state of fn_1_AB20, 0 = slot free */
    /* 0x08 */ s32 timer;
    /* 0x0C */ s32 subTimer;
    /* 0x10 */ f32 flyT; /* 0..1 progress of the flight to the HUD (state 7) */
    /* 0x14 */ s32 owner; /* player the pickup belongs to */
    /* 0x18 */ s32 visible;
    /* 0x1C */ s32 hit; /* set by fn_1_B1C0 when the body is touched */
    /* 0x20 */ Vec home;
    /* 0x2C */ Vec rot;
    /* 0x38 */ f32 scale;
    /* 0x3C */ Vec flyStart;
    /* 0x48 */ Vec flyEnd;
    /* 0x54 */ s32 model;
    /* 0x58 */ M769ENTBODY body;
} M769ENT; /* size 0x148 */

void fn_1_368(s16 mode, s16 frame);
void fn_1_3A4(s16 mode, s16 frame);
void fn_1_5D0(s16 mode, s16 frame);
void fn_1_630(s16 mode, s16 frame);
void fn_1_680(s16 mode, s16 frame);
void fn_1_7E8(s16 mode, s16 frame);
void fn_1_86C(s16 mode, s16 frame);
void fn_1_AF8(s16 mode, s16 frame);
void fn_1_BEC(s16 mode, s16 frame);
void fn_1_C5C(s16 mode, s16 frame);

/* Data */
OMCAMERAVIEW lbl_1_data_0 = { { 0.0f, 2000.0f, 0.0f }, { -20.0f, 0.0f, 0.0f }, 2500.0f };
s32 lbl_1_data_1C = 2;
Vec lbl_1_data_20 = { 0.0f, 800.0f, 0.0f };
Vec lbl_1_data_2C = { 0.0f, 0.0f, 0.0f };
M769SETUP lbl_1_data_38 = { { 0xFF, 0xFF, 0xFF, 0xFF }, { 0, 1, 0, 20.0f, 5000.0f, { 0xC0, 0xC0, 0xC0, 0x00 } }, -1, { 0 } };
u32 lbl_1_data_6C[18] = { 0xFFFF, 0x30, 0x50, 0x40, 0x60, 0x7F, 0x45160000, 0x45034000, 0x44ED8000 };
MGSEQPARAM lbl_1_data_B4
    = { 0, 1, fn_1_368, fn_1_3A4, fn_1_5D0, fn_1_680, fn_1_7E8, fn_1_86C, fn_1_AF8, fn_1_BEC, fn_1_C5C };
Vec lbl_1_data_114 = { 0.3f, -1.0f, -0.3f };
s32 lbl_1_data_120[4] = { 1, 2, 4, 8 };
s32 lbl_1_data_130[4] = { 1, 2, 4, 8 };
s32 lbl_1_data_A00[4] = { 0x722, 0x723, 0x724, 0x725 };
s32 lbl_1_data_A10[4] = { 0x726, 0x727, 0x728, 0x729 };
f32 lbl_1_data_A40[5] = { 2.0f, 1.0f, 1.0f, 1.0f, 0.0f };
char lbl_1_data_A54[8] = "null%c";
Vec lbl_1_data_A5C = { 0.0f, 2680.0f, -500.0f };
Vec lbl_1_data_A68 = { 0.0f, 2680.0f, -400.0f };
s32 lbl_1_data_A74[13] = { 1, 3, 5, 7, 9, 9, 11 };
s32 lbl_1_data_AA8[14] = { 2, 4, 6, 8, 10, 10, 12 };
u16 lbl_1_data_B58 = 0xFFFF;
s32 lbl_1_data_B5C = 2;
f32 lbl_1_data_B60 = 1.2f;
Vec lbl_1_data_140 = { 0.0f, -1.0f, 0.0f };
GXColor lbl_1_data_14C = { 0, 0, 0, 0 };
s32 lbl_1_data_150[8] = { 0xB00000, 0xB00001, 0xB00002, 0xB00003, 0xB00004, 0xAA006F, 0xB00006, 0xB00007 };
M769MOT lbl_1_data_170[8] = { { 0, 0.2f, 0x40000001 }, { 1, 0.2f, 0x40000001 }, { 2, 0.2f, 0x40000001 },
    { 3, 0.2f, 0 }, { 4, 0.2f, 0 }, { 5, 0.2f, 0x40000001 }, { 6, 0.2f, 0 }, { 7, 0.2f, 0 } };
Vec lbl_1_data_1D0[4] = { { 100.0f, 2680.0f, -500.0f }, { 100.0f, 2680.0f, -500.0f }, { 100.0f, 2680.0f, -500.0f },
    { 100.0f, 2680.0f, -500.0f } };
f32 lbl_1_data_200[4] = { 0.0f, 0.0f, 0.0f, 0.0f };
Vec lbl_1_data_210[4] = { { -400.0f, 2680.0f, -400.0f }, { -225.0f, 2680.0f, -400.0f }, { 225.0f, 2680.0f, -400.0f },
    { 400.0f, 2680.0f, -400.0f } };
f32 lbl_1_data_240[7] = { 0 };
M769PARAMS lbl_1_data_25C = { 50.0f, 200.0f, 10.0f, 16.666666f, -1.3333334f, { 0, 6, 7, 1, 2, 3, 4, 5 }, 0 };
s32 lbl_1_data_294[2] = { -1, 0 };
Vec lbl_1_data_29C = { 5.0f, -7.0f, -15.0f };
void fn_1_A748(OMOBJ *obj);
void fn_1_B90C(OMOBJ *obj);
void fn_1_A660(OMOBJ *obj);
void fn_1_9FA4(OMOBJ *obj);
void fn_1_BFFC(OMOBJ *obj);
s32 lbl_1_data_2A8[7] = { 0x72D, 0x72E, 0x72F, 0x730, 0, 0, 0 };
M769MOTDESC lbl_1_data_2C4[6] = {
    { 0x00930001, 0.2f, 0x40000001 }, { -1, 0.0f, 0 }, { 0x00930002, 0.2f, 0 },
    { 0x00930003, 0.2f, 0 }, { 0x00930004, 0.2f, 0 }, { -2, 0.0f, 0 } };
M769DESC lbl_1_data_30C[] = {
    { 1, 0, 8, 0, 5, 0, 0, -1, 0, 0, 0.0f, fn_1_A748 },
    { 1, 0, 9, 0, 5, 0x40000002, 0, 0x00930024, 0, 0, 0.0f, fn_1_B90C },
    { 1, 0, 1, 0, 1, 0x40000001, 0, 0x0093000B, 0, 0, 0.0f, fn_1_A660 },
    { 1, 0, 2, 0, 6, 0x40000001, 0, 0x00930015, 0, 0, 0.0f, fn_1_A660 },
    { 1, 0, 2, 1, 6, 0x40000001, 0, 0x00930016, 0, 0, 0.0f, fn_1_A660 },
    { 1, 0, 2, 2, 6, 0x40000001, 0, 0x00930017, 0, 0, 0.0f, fn_1_A660 },
    { 1, 0, 2, 3, 6, 0x40000001, 0, 0x00930018, 0, 0, 0.0f, fn_1_A660 },
    { 1, 0, 0, 0, 4, 0x40000001, 0, 0x0093000C, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 0, 1, 4, 0x40000001, 0, 0x0093000D, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 0, 2, 4, 0x40000001, 0, 0x0093000E, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 0, 3, 4, 0x40000001, 0, 0x0093000F, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 0, 4, 4, 0x40000001, 0, 0x00930010, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 0, 5, 4, 0x40000001, 0, 0x00930011, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 0, 6, 4, 0x40000001, 0, 0x00930012, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 0, 7, 4, 0x40000001, 0, 0x00930013, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 0, 8, 4, 0x40000001, 0, 0x00930014, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 3, 0, 1, 0, 2, 0x00930019, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 3, 1, 1, 0, 0, 0x0093001A, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 3, 2, 1, 0, 0, 0x0093001B, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 3, 3, 1, 0, 0, 0x0093001C, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 4, 0, 3, 0, 0, 0x0093001D, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 4, 1, 3, 0, 0, 0x0093001E, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 4, 2, 3, 0, 0, 0x0093001F, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 4, 3, 3, 0, 0, 0x00930020, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 5, 0, 6, 0, 0, 0x00930021, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 5, 1, 6, 0, 0, 0x00930022, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 6, 0, 6, 0, 0, 0x00930023, 0, 0, 0.0f, fn_1_9FA4 },
    { 1, 0, 10, 0, 5, 0, 1, 0x00930000, lbl_1_data_2C4, 0, 0.0f, fn_1_BFFC },
    { -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0.0f, 0 },
};

/* Bss, declared in reverse so it is emitted in address order. */
u16 lbl_1_bss_B48;
OMOBJ *lbl_1_bss_B40;
OMOBJ *lbl_1_bss_B38;
HUPROCESS *lbl_1_bss_B34;
OMOBJ *lbl_1_bss_B30;
OMOBJ *lbl_1_bss_B28;
OMOBJ *lbl_1_bss_928[0x80];
OMOBJ *lbl_1_bss_924;
s32 lbl_1_bss_920;
s32 lbl_1_bss_91C;
f32 lbl_1_bss_918;
s32 lbl_1_bss_914;
s32 lbl_1_bss_910;
HSF_OBJECT *lbl_1_bss_8DC[13];
Vec lbl_1_bss_840[13];
Vec lbl_1_bss_7A4[13];
Vec lbl_1_bss_708[13];
s32 lbl_1_bss_638[13][4];
Vec lbl_1_bss_3C8[13][4];
OMOBJ *lbl_1_bss_3C4;
OMOBJ *lbl_1_bss_3B4[4];
M769RACER *lbl_1_bss_364[20];
s32 lbl_1_bss_360;
OMOBJ *lbl_1_bss_358;
OMOBJ *lbl_1_bss_354;
OMOBJ *lbl_1_bss_350;
OMOBJ *lbl_1_bss_34C;
OMOBJ *lbl_1_bss_348;
s32 lbl_1_bss_208[0x50];
s32 lbl_1_bss_C8[0x50];
HUPROCESS *lbl_1_bss_C0;
s32 lbl_1_bss_B8;
s32 lbl_1_bss_B4;
s32 lbl_1_bss_B0;
s32 lbl_1_bss_AC;
s32 lbl_1_bss_9C[4];
s32 lbl_1_bss_8C[4];
s32 lbl_1_bss_7C[4];
s32 lbl_1_bss_6C[4];
s32 lbl_1_bss_3C[12];
void *lbl_1_bss_38;
void *lbl_1_bss_34;
f32 lbl_1_bss_30;
Vec lbl_1_bss_0[4];

void fn_1_1990(OMOBJ *obj);
void fn_1_1884(OMOBJ *obj);
M769CAM *fn_1_2B58(u32 mask);
void fn_1_1DA4(OMOBJ *obj);
void fn_1_1DFC(s16 layer);
void fn_1_22DC(OMOBJ *obj);
void fn_1_2464(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_255C(OMOBJ *obj, s32 mask, s32 idx);
s32 fn_1_2AEC(u32 mask);
u32 fn_1_2B30(void);
void fn_1_2940(u32 mask, Vec *dir, Vec *target, f32 fov, f32 size);
void fn_1_2F7C(Vec *dir);
void fn_1_2E4C(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2ECC(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_55C0(void);
s32 fn_1_11F4(s32 idx);
void fn_1_120C(s32 idx);
void fn_1_1228(s32 idx);
s32 fn_1_1244(s32 idx);
s32 fn_1_1260(s32 idx);
void fn_1_17C0(HUPROCESS *objman);
void fn_1_1888(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_19E8(void);
void fn_1_1F70(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
void fn_1_2BE8(void (*func)(OMOBJ *obj, s32 mask, s32 cam));
void fn_1_E38(OMOBJ *obj, s32 mask, s32 cam);
void fn_1_109FC(s32 arg);
void fn_1_10CCC(s32 v);
void fn_1_10AFC(s32 on);
void fn_1_10BB8(f32 v);
void fn_1_10B74(u16 bits);
void fn_1_10B94(u16 bits);
void fn_1_10278(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1);
void fn_1_10E3C(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_10DAC(s32 *xs, s32 nx);
s32 fn_1_10CDC(void);
void fn_1_4010(HUPROCESS *objman, void *table);
void fn_1_D304(HUPROCESS *objman);
void fn_1_DE78(HUPROCESS *objman);
void fn_1_7480(HUPROCESS *objman);
void fn_1_96BC(HUPROCESS *objman);
void fn_1_C9CC(HUPROCESS *objman);
void fn_1_CA80(void);
void fn_1_CA84(OMOBJ *obj);
void fn_1_CD78(OMOBJ *obj);
void fn_1_757C(void);
void fn_1_DF00(void);
void fn_1_D38C(void);
s32 fn_1_C820(s32 idx, Vec *out);
void fn_1_C928(s32 idx, Vec *a, Vec *b);
s32 fn_1_C908(void);
f32 fn_1_C918(void);
s32 fn_1_C88(s16 mode, s16 frame);
void fn_1_C90(void);
s32 fn_1_CCC(void);
void fn_1_D0C(void);
s32 fn_1_D40(void);
void fn_1_1750(s32 idx);
s32 fn_1_1770(void);
void fn_1_8D30(M769RACER *racer);
void fn_1_8A58(M769RACER *racer, s32 motion, f32 speed);
void fn_1_D19C(s32 racerNo, Vec *pos, Vec *vel);
s32 fn_1_C994(s32 idx, s32 sel);
void fn_1_DD1C(s32 player, f32 *x, f32 *y);
void fn_1_DC48(s32 player, s32 points);
void fn_1_97A8(OMOBJ *obj);
void fn_1_97D4(OMOBJ *obj);
void fn_1_97E8(HUPROCESS *objman, M769DESC *desc);
void fn_1_9A40(OMOBJ *obj);
void fn_1_97A4(void);
void fn_1_A744(OMOBJ *obj);
void fn_1_AB20(OMOBJ *obj);
s32 fn_1_B1C0(M769BODY *self, M769BODY *other);
void fn_1_A894(s32 kind, s32 owner, Vec *pos);
void fn_1_A308(OMOBJ *obj);
void fn_1_40AC(OMOBJ *obj);
void fn_1_416C(OMOBJ *obj);
void fn_1_4114(OMOBJ *obj);
s32 fn_1_43F0(s32 mask, Vec *pos);
s32 fn_1_4610(s32 mask, Vec *pos);
s32 fn_1_42A8(s32 mask, f32 x);
s32 fn_1_48A8(s32 mask, s32 effect, Vec *pos);
void fn_1_4D48(s32 a, Vec *b);
s32 fn_1_1338(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz);
s32 fn_1_4D7C(s32 mask, s32 effect, Vec *pos);
s32 fn_1_5000(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_5548(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_D390(OMOBJ *obj);
void fn_1_D3D4(OMOBJ *obj);
void fn_1_D40C(OMOBJ *obj);
void fn_1_D680(OMOBJ *obj);
void fn_1_D930(OMOBJ *obj);
void fn_1_DAEC(OMOBJ *obj);
void fn_1_DF04(OMOBJ *obj);
void fn_1_DF40(OMOBJ *obj);
void fn_1_E0F8(OMOBJ *obj);
void fn_1_DBF4(void);
s32 fn_1_DCC4(s32 player);
void fn_1_9B1C(OMOBJ *obj, s32 motion);
s32 fn_1_9C84(OMOBJ *obj);
void fn_1_9D18(OMOBJ *obj);
s32 fn_1_A048(s32 cam, Vec *pos);
s32 fn_1_A0C4(s32 cam, Vec *pos, f32 sy, f32 sz);
u32 fn_1_A1C8(u32 mask, Vec *pos, f32 sy, f32 sz);
void fn_1_75A0(OMOBJ *obj);
void fn_1_75F0(OMOBJ *obj);
void fn_1_769C(M769RACER *racer);
void fn_1_77AC(OMOBJ *obj);
void fn_1_7C60(OMOBJ *obj);
void fn_1_92AC(M769RACER *racer);
void fn_1_92B0(M769RACER *racer);
s32 fn_1_7DAC(M769RACER *racer);
s32 fn_1_7FB8(M769RACER *racer);
s32 fn_1_83D8(M769RACER *racer);
s32 fn_1_8584(M769RACER *racer);
void fn_1_869C(OMOBJ *obj);
void fn_1_87D8(OMOBJ *obj);
void fn_1_DD7C(s32 player, s32 val);
void fn_1_DDD0(s32 player, s32 val);
void fn_1_DE24(s32 player, s32 val);
void fn_1_8980(OMOBJ *obj);
void fn_1_953C(M769RACER *racer, s32 model);
s32 fn_1_9280(M769BODY *body);
void fn_1_8A3C(M769RACER *racer);
void fn_1_8AB0(OMOBJ *obj);
s32 fn_1_8CA4(OMOBJ *obj);
void fn_1_8B18(OMOBJ *obj, s32 motion);
void fn_1_9508(M769RACER *racer);
s32 fn_1_C298(M769RACER *racer);
s32 fn_1_C52C(M769RACER *racer);
s32 fn_1_C574(M769RACER *racer);
void fn_1_C1C4(OMOBJ *obj);
void fn_1_C6D0(OMOBJ *obj);
void fn_1_C0A0(OMOBJ *obj);
s32 fn_1_FB6C(M769BODY *body);
void fn_1_D260(M769TRK *trk);
void fn_1_3488(s32 mask, void *data);
void fn_1_3034(s32 mask, s32 model);
void fn_1_3540(s32 mask);
void fn_1_55C0(void);
s32 fn_1_5618(s32 key);
s32 fn_1_569C(s32 dataNum);
s32 fn_1_57A4(s32 model, s32 dataNum);
f32 fn_1_58B4(f32 a, f32 b, f32 t);
f32 fn_1_59D0(f32 a, f32 b);
f32 fn_1_5A84(Vec *a, Vec *b);
f32 fn_1_5B20(Vec *a, Vec *b);
f32 fn_1_5C1C(Vec *a, Vec *b);
void fn_1_5D88(Vec *a, Vec *b, f32 t, Vec *out);
s32 fn_1_5DE0(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
void fn_1_6480(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
void fn_1_6624(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
void fn_1_6B34(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest);

void ObjectSetup(void)
{
    s32 i;

    lbl_1_bss_B0 = -1;
    lbl_1_bss_AC = -1;
    lbl_1_bss_30 = (f32)(640.0 + (f64)lbl_1_data_1C);
    for (i = 0; i < 4; i++) {
        lbl_1_bss_9C[i] = 0;
        lbl_1_bss_8C[i] = -1;
    }
    for (i = 0; i < 12; i++) {
        lbl_1_bss_3C[i] = 0;
    }
    lbl_1_bss_C0 = omInitObjMan(0x50, 0x2000);
    omGameSysInit(lbl_1_bss_C0);
    MgSeqCreate(&lbl_1_data_B4);
    MgSeqModeHookAdd(4, fn_1_630);
    fn_1_17C0(lbl_1_bss_C0);
    fn_1_1888(lbl_1_bss_C0, &lbl_1_data_20, &lbl_1_data_2C, &lbl_1_data_38.color);
    fn_1_19E8();
    fn_1_1F70(lbl_1_bss_C0, 0xF, 20.0f, 20.0f, 20000.0f, 0.0f, &lbl_1_data_0);
    lbl_1_bss_34 = HuDataSelHeapReadNum(0x930009, 0x10000000, 2);
    lbl_1_bss_38 = HuDataSelHeapReadNum(0x930008, 0x10000000, 2);
    fn_1_3488(1, HuDataSelHeapReadNum(0x93000A, 0x10000000, 2));
    fn_1_2BE8(fn_1_E38);
    fn_1_109FC(3);
    lbl_1_data_1C = fn_1_10CDC() / 2;
    fn_1_4010(lbl_1_bss_C0, &lbl_1_data_6C);
    fn_1_D304(lbl_1_bss_C0);
    fn_1_DE78(lbl_1_bss_C0);
    fn_1_7480(lbl_1_bss_C0);
    fn_1_96BC(lbl_1_bss_C0);
    fn_1_C9CC(lbl_1_bss_C0);
}

/* Mode 0: nothing to set up, advance at once. */
void fn_1_368(s16 mode, s16 frame)
{
    if (fn_1_C88(mode, frame) == 0) {
        MgSeqModeNext();
    }
}

/* Mode 1 (fade in): circle mask scale lbl_1_bss_30, waits for the object ready flags. */
void fn_1_3A4(s16 mode, s16 frame)
{
    if (fn_1_C88(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_B8 = 0;
    }
    switch (lbl_1_bss_B8) {
        case 0:
            lbl_1_bss_B8++;
            lbl_1_bss_B4 = 0;
            lbl_1_bss_AC = HuAudFXPlay(0x731);
            MgSeqModeChangeOff();
            break;
        case 1:
            if (fn_1_11F4(3) == 0) {
                break;
            }
            lbl_1_bss_B8++;
            lbl_1_bss_B4 = 0;
        case 2:
            lbl_1_bss_B8++;
            fn_1_C90();
            fn_1_120C(6);
        case 3:
            if (fn_1_CCC() != 0) {
                break;
            }
            lbl_1_bss_B8++;
            lbl_1_bss_B4 = 0;
            lbl_1_bss_30 = 160.0f;
            fn_1_3488(fn_1_2B30(), lbl_1_bss_38);
            fn_1_120C(0);
            fn_1_120C(7);
            fn_1_120C(8);
            break;
        case 4:
            fn_1_D0C();
            lbl_1_bss_B8++;
        case 5:
            if (fn_1_D40() != 0) {
                break;
            }
            lbl_1_bss_B8++;
            lbl_1_bss_B4 = 0;
        case 6:
            lbl_1_bss_B8++;
            MgSeqModeNext();
            break;
    }
}

/* Mode 2: start the BGM once. */
void fn_1_5D0(s16 mode, s16 frame)
{
    if (fn_1_C88(mode, frame) == 0 && lbl_1_bss_B0 == -1) {
        lbl_1_bss_B0 = HuAudBGMPlay(0x45);
    }
}

/* Mode change hook for mode 4. */
void fn_1_630(s16 mode, s16 frame)
{
    if (fn_1_C88(mode, frame) == 0 && frame == 0) {
        fn_1_DBF4();
    }
}

/* Mode 3: the game. Runs the camera sequence, then advances. */
void fn_1_680(s16 mode, s16 frame)
{
    s32 done = 0;

    if (fn_1_C88(mode, frame) == 0) {
        if (frame == 0) {
            lbl_1_bss_B8 = 0;
        }
        switch (lbl_1_bss_B8) {
            case 0:
                if (fn_1_C918() > 180.0f) {
                    break;
                }
                lbl_1_bss_B8++;
                lbl_1_bss_B4 = 0;
            case 1:
                if (fn_1_C820(0, NULL) == 0) {
                    break;
                }
                if (fn_1_C908() == 0) {
                    lbl_1_bss_B8--;
                    lbl_1_bss_B4 = 0;
                    break;
                }
                lbl_1_bss_B8++;
                lbl_1_bss_B4 = 0;
            case 2:
                done = 1;
                break;
        }
        if (done) {
            MgSeqModeNext();
        }
    }
}

/* Mode 4: stop the BGM. */
void fn_1_7E8(s16 mode, s16 frame)
{
    if (fn_1_C88(mode, frame) == 0 && frame == 0) {
        if (lbl_1_bss_B0 != -1) {
            HuAudSStreamFadeOut(lbl_1_bss_B0, 1000);
            lbl_1_bss_B0 = -1;
        }
    }
}

/* Mode 5: collect the results, wipe out, reload the camera motion, wipe in. */
void fn_1_86C(s16 mode, s16 frame)
{
    s32 done = 0;
    s32 i;

    if (fn_1_C88(mode, frame) == 0) {
        if (frame == 0) {
            lbl_1_bss_B8 = 0;
            for (i = 0; i < 4; i++) {
                if (fn_1_DCC4(i) != 0) {
                    lbl_1_bss_8C[i] = lbl_1_bss_6C[i];
                } else {
                    lbl_1_bss_8C[i] = -1;
                }
            }
        }
        switch (lbl_1_bss_B8) {
            case 0:
                lbl_1_bss_B8++;
                lbl_1_bss_B4 = 0;
            case 1:
                lbl_1_bss_B8++;
                fn_1_C90();
                fn_1_120C(9);
            case 2:
                if (fn_1_CCC() != 0) {
                    break;
                }
                lbl_1_bss_B8++;
                lbl_1_bss_B4 = 0;
                lbl_1_bss_30 = lbl_1_data_1C + 640;
                fn_1_3488(1, lbl_1_bss_34);
                fn_1_1228(0);
                fn_1_120C(10);
                break;
            case 3:
                fn_1_D0C();
                lbl_1_bss_B8++;
            case 4:
                if (fn_1_D40() != 0) {
                    break;
                }
                lbl_1_bss_B8++;
                lbl_1_bss_B4 = 0;
            case 5:
                lbl_1_bss_B8++;
            case 6:
                done = 1;
                break;
        }
        if (frame >= 120) {
            done = 1;
        }
        if (done) {
            MgSeqModeNext();
        }
    }
}

/* Mode 6: result. Every player with a result gets fn_1_DCC4(i) coins in GwPlayer.mgCoinBonus. */
void fn_1_AF8(s16 mode, s16 frame)
{
    s32 won;
    s32 i;
    s16 newCoin;
    s32 coin;

    if (fn_1_C88(mode, frame) == 0 && frame == 0) {
        won = 0;
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_8C[i] >= 0) {
                coin = GwPlayer[i].mgCoinBonus;
                newCoin = coin + fn_1_DCC4(i);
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

/* Mode 7: fade the intro sound. */
void fn_1_BEC(s16 mode, s16 frame)
{
    if (fn_1_C88(mode, frame) == 0 && lbl_1_bss_AC != -1) {
        HuAudFXFadeOut(lbl_1_bss_AC, 1000);
        lbl_1_bss_AC = -1;
    }
}

/* Mode 8: cleanup. */
void fn_1_C5C(s16 mode, s16 frame)
{
    fn_1_97A4();
    fn_1_757C();
    fn_1_DF00();
    fn_1_D38C();
}

s32 fn_1_C88(s16 mode, s16 frame)
{
    return 0;
}

void fn_1_C90(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}

s32 fn_1_CCC(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_120C(11);
    return 0;
}

void fn_1_D0C(void)
{
    WipeCreate(1, 5, 60);
    fn_1_1228(11);
}

s32 fn_1_D40(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}

/* Interpolates two camera views (center, rot, zoom). */
void fn_1_D78(OMCAMERAVIEW *a, OMCAMERAVIEW *b, OMCAMERAVIEW *out, f32 t)
{
    fn_1_5D88(&a->center, &b->center, t, &out->center);
    out->rot.x = fn_1_58B4(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_58B4(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_58B4(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}

#pragma dont_inline on
/* Flags: lbl_1_bss_3C[idx], set by the objects and polled by the modes. */
s32 fn_1_11F4(s32 idx)
{
    return lbl_1_bss_3C[idx];
}

void fn_1_120C(s32 idx)
{
    lbl_1_bss_3C[idx] = 1;
}

void fn_1_1228(s32 idx)
{
    lbl_1_bss_3C[idx] = 0;
}

s32 fn_1_1244(s32 idx)
{
    return lbl_1_data_120[idx & 3];
}

s32 fn_1_1260(s32 idx)
{
    return lbl_1_data_130[idx & 3];
}

#pragma dont_inline reset

/* Returns 1 if the world position projects inside the 576x480 screen. */
s32 fn_1_127C(s32 cam, Vec *pos)
{
    Vec screen;

    Hu3D3Dto2D(pos, cam, &screen);
    if (screen.x < 0.0) {
        return 0;
    }
    if (screen.x > 576.0f) {
        return 0;
    }
    if (screen.y < 0.0) {
        return 0;
    }
    if (screen.y > 480.0f) {
        return 0;
    }
    return 1;
}

/* Camera motion object init: places the object at the start point and shows it to camera 1. */
void fn_1_BFFC(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    M769SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    scene->model = model;
    scene2->pos = lbl_1_data_A5C;
    scene2->camMask = 1;
    Hu3DModelCameraSet(model, scene2->camMask);
    fn_1_9B1C(obj, 0);
    obj->objFunc = fn_1_C0A0;
}

/* Intro of the finish camera racer: waits, jumps to the first camera keyframe, lands and waits for mode 5. */
s32 fn_1_C298(M769RACER *racer)
{
    M769SCENE *scene = (M769SCENE *)racer;
    s32 done = 0;
    f32 range = 250.0f;
    Vec target;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
        case 1:
            if (++racer->timer < 0x30) {
                break;
            }
            racer->step++;
            fn_1_C928(0, &target, NULL);
            racer->timer = fn_1_5DE0(&racer->pos, &target, 0.5448139f, 500.0f, &racer->vel);
            racer->airborne = 1;
            fn_1_8A58(racer, 2, 1.0f);
            fn_1_4D48(0x36C, &racer->pos);
        case 2:
            racer->vel.y -= 0.5448138888888889;
            if (racer->timer == 5) {
                fn_1_8A58(racer, 3, 1.0f);
            }
            if (--racer->timer > 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            fn_1_C928(0, &racer->pos, NULL);
            racer->vel.x = 0.0f;
            racer->vel.y = 0.0f;
            racer->vel.z = 0.0f;
            racer->airborne = 0;
            HuAudFXPlay(0x72B);
        case 3:
            racer->step++;
            racer->timer = 0;
            fn_1_120C(1);
        case 4:
            if (fn_1_C820(0, &racer->pos) == 0) {
                if (fn_1_1338(racer->camMask, &racer->pos, range, range, range) != 0) {
                    break;
                }
            }
            racer->step++;
            racer->timer = 0;
            Hu3DModelAttrSet(scene->model, 1);
            fn_1_120C(2);
            fn_1_120C(4);
        case 5:
            if (MgSeqModeGet() != 5) {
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

s32 fn_1_C52C(M769RACER *racer)
{
    M769RACER *racer2 = racer;
    s32 done = 0;

    if (MgSeqModeGet() != 5) {
        done = 1;
    }
    return done;
}

s32 fn_1_C574(M769RACER *racer)
{
    M769SCENE *scene = (M769SCENE *)racer;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            racer->step++;
        case 1:
            if (fn_1_11F4(10) == 0) {
                break;
            }
            racer->pos = lbl_1_data_A68;
            Hu3DModelAttrReset(scene->model, 1);
            fn_1_8A58(racer, 0, 1.0f);
            racer->step++;
        case 2:
            if (MgSeqModeGet() != 8) {
                break;
            }
            if (fn_1_1770() == 0) {
                break;
            }
            fn_1_8A58(racer, 4, 1.0f);
            racer->step++;
            racer->timer = 0;
        case 3:
            if (++racer->timer < 0x4E) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            fn_1_4D48(0x32D, &racer->pos);
        default:
            done = 1;
            break;
    }
    return done;
}

void fn_1_C1C4(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;
    {
        M769RACER *racer3 = obj->data;
        M769RACER *racer4 = racer3;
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

void fn_1_C738(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    fn_1_953C(racer2, model);
    {
        M769RACER *racer3 = obj->data;
        M769RACER *racer4 = racer3;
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

/* World position (z = 2000) behind the 2D score position of a player in the 4 way split screen. */
void fn_1_A990(s32 player, Vec *out)
{
    Vec pos;
    s32 mask = fn_1_1244(player);
    M769CAM *cam = fn_1_2B58(mask);
    f32 x = 160.0 * player;
    f32 w = 160.0f;
    f32 scale = w / 640.0;
    f32 dx;

    fn_1_DD1C(player, &pos.x, &pos.y);
    dx = 1.1111111111111112 * pos.x - (x + w / 2.0f);
    pos.x = 288.0 + (576.0f * scale) * (dx / w);
    pos.y += 15.0;
    pos.z = 2000.0f;
    Hu3D2Dto3D(&pos, mask, out);
}

void fn_1_A894(s32 kind, s32 owner, Vec *pos)
{
    OMOBJ *obj = lbl_1_bss_924;
    M769SCENE *scene = obj->data;
    M769ENT *ent = scene->ents;
    s32 i;
    s32 type = kind;
    M769BODY *body;

    if (type == 2) {
        type = 0;
    }
    for (i = 0; i < 0x84; i++, ent++) {
        if (ent->kind == type && ent->active == 0) {
            ent->active++;
            ent->kind = kind;
            ent->owner = owner;
            ent->home = *pos;
            Hu3DModelCameraSet(ent->model, fn_1_1244(owner));
            if (kind != 2) {
                body = &ent->body.body;
                body->active |= 1;
                body->mask = fn_1_1260(owner) | 0x80;
            }
            break;
        }
    }
}

/* Pickup update: pop on hit, grow and shrink, score popup flies to the HUD of its player and scores. */
void fn_1_AB20(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    M769ENT *ent = scene->ents;
    Vec *rot;
    s32 i;
    s32 range;
    s32 cam;
    range = 0x28;

    for (i = 0; i < 0x84; i++, ent++) {
        switch (ent->active) {
            case 1:
                rot = &ent->rot;
                rot->x = rot->y = rot->z = 0.0f;
                ent->scale = 1.0f;
                ent->visible = 1;
                Hu3DModelAttrReset(ent->model, 1);
                if (ent->kind == 2) {
                    ent->active = 6;
                    ent->rot.y = 180.0f;
                    break;
                }
                ent->active++;
            case 2:
                if (ent->hit == 0) {
                    break;
                }
                ent->active++;
                HuAudFXPlay(lbl_1_data_A00[ent->owner]);
            case 3:
                ent->scale += 0.1;
                ent->home.y += 10.0;
                if (ent->scale < 1.5) {
                    break;
                }
                ent->active++;
            case 4:
                ent->scale -= 0.15;
                if (ent->scale > 1.0) {
                    break;
                }
                ent->scale = 1.0f;
                if (ent->kind == 0) {
                    ent->active = 6;
                    break;
                }
                ent->active++;
                ent->timer = 5;
                ent->subTimer = 2;
            case 5:
                if (--ent->subTimer > 0) {
                    break;
                }
                ent->scale -= 0.05;
                ent->subTimer = 8;
                fn_1_A894(2, ent->owner, &ent->home);
                if (--ent->timer > 0) {
                    break;
                }
                goto reset;
            case 6:
                ent->active++;
                ent->flyT = 0.0f;
                ent->flyStart = ent->home;
            case 7:
                ent->rot.y += 10.0;
                ent->flyT += 0.05;
                fn_1_A990(ent->owner, &ent->flyEnd);
                fn_1_5D88(&ent->flyStart, &ent->flyEnd, ent->flyT, &ent->home);
                if (ent->flyT < 1.0) {
                    break;
                }
                fn_1_DC48(ent->owner, 1);
                HuAudFXPlay(lbl_1_data_A10[ent->owner]);
            reset:
                ent->active = 0;
                ent->visible = 0;
                Hu3DModelAttrSet(ent->model, 1);
                if (ent->kind == 2) {
                    ent->kind = 0;
                }
                break;
        }
        if (ent->visible != 0) {
            cam = fn_1_1244(ent->owner);
            if (fn_1_1338(cam, &ent->home, range, range, range) != 0) {
                Vec pos;

                Hu3DModelAttrReset(ent->model, 1);
                pos = ent->home;
                if (ent->kind == 1) {
                    pos.y -= 15.0;
                }
                Hu3DModelPosSetV(ent->model, &pos);
                Hu3DModelRotSetV(ent->model, &ent->rot);
                {
                    f32 s = 0.5 * ent->scale;

                    Hu3DModelScaleSet(ent->model, s, s, s);
                }
            } else {
                Hu3DModelAttrSet(ent->model, 1);
            }
        }
    }
}

/* Returns 1 if any of 5 sample points of a box around pos is on screen for the camera. */
s32 fn_1_1338(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz)
{
    static const Vec offsets[4] = {
        { -1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { -1.0f, -1.0f, -1.0f }, { 1.0f, -1.0f, -1.0f },
    };
    M769CAM *c = fn_1_2B58(cam);
    const Vec *off = offsets;
    Vec p;
    s32 n = 4;
    s32 i;

    if (c != NULL) {
        for (i = 0; i < n; i++, off++) {
            p.x = pos->x + off->x * sx;
            p.y = pos->y + off->y * sy;
            p.z = pos->z + off->z * sz;
            if (fn_1_127C(cam, &p) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* Removes cameras from the mask for which the box around pos (+ offset) is off screen. */
u32 fn_1_14A4(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz)
{
    u32 bit = 1;
    Vec p;
    s32 i;

    if (lbl_1_bss_3C[0] != 0) {
        mask &= fn_1_2B30();
    } else {
        mask &= 1;
    }
    if (offset == NULL) {
        p = *pos;
    } else {
        PSVECAdd(pos, offset, &p);
    }
    for (i = 0; i < 16; i++, bit <<= 1) {
        if (bit & mask) {
            if (fn_1_1338(bit, &p, sx, sy, sz) == 0) {
                mask &= ~bit;
            }
        }
    }
    return mask;
}

#pragma dont_inline on
void fn_1_16A8(s32 idx, Vec *pos)
{
    lbl_1_bss_0[idx] = *pos;
}

void fn_1_16D4(s32 idx, Vec *pos)
{
    *pos = lbl_1_bss_0[idx];
}

s32 fn_1_1700(void)
{
    return 0;
}

s32 fn_1_1708(s32 idx)
{
    return lbl_1_bss_8C[idx];
}

void fn_1_1720(s32 idx, s32 arg1, s32 arg2)
{
    idx &= 3;
    lbl_1_bss_7C[idx] = arg1;
    lbl_1_bss_6C[idx] = arg2;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1750(s32 idx)
{
    idx &= 3;
    lbl_1_bss_9C[idx] = 1;
}

s32 fn_1_1770(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_9C[i] == 0) {
            return 0;
        }
    }
    return 1;
}

#pragma dont_inline reset

/* Object manager root: the first object just holds a hook slot. */
void fn_1_17C0(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_1884);
    lbl_1_bss_358 = obj;
    lbl_1_bss_354 = lbl_1_bss_350 = lbl_1_bss_34C = lbl_1_bss_348 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_55C0();
}

void fn_1_1880(OMOBJ *obj)
{
}

void fn_1_1884(OMOBJ *obj)
{
}


void fn_1_1888(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color)
{
    OMOBJ *obj;
    M769LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_1990);
    lbl_1_bss_354 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M769LIGHT), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M769LIGHT));
    work->pos = *pos;
    work->target = *target;
    work->color = *color;
    work->light = -1;
    PSVECSubtract(&work->target, &work->pos, &work->dir);
    PSVECNormalize(&work->dir, &work->dir);
}

void fn_1_1990(OMOBJ *obj)
{
    M769LIGHT *work = lbl_1_bss_354->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_19E8(void)
{
    M769LIGHT *work = lbl_1_bss_354->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_2F7C(&work->dir);
}

#pragma dont_inline on
void fn_1_1A4C(s32 model, void *lightInfo, s32 arg2)
{
    M769LIGHT *work = lbl_1_bss_354->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_2F7C(&work->dir);
    }
}
#pragma dont_inline reset

void fn_1_1B00(void (*func)(OMOBJ *obj))
{
    M769LIGHT *work = lbl_1_bss_354->data;

    work->update = func;
}

void fn_1_1B28(Vec *pos)
{
    M769LIGHT *work = lbl_1_bss_354->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

void fn_1_1B90(Vec *dir)
{
    M769LIGHT *work = lbl_1_bss_354->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

Vec *fn_1_1BF8(void)
{
    M769LIGHT *work = lbl_1_bss_354->data;

    return &work->dir;
}

void fn_1_1C20(s32 r, s32 g, s32 b, s32 a)
{
    M769LIGHT *work = lbl_1_bss_354->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}


/* Fog manager. */
void fn_1_1CA4(HUPROCESS *objman, M769FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M769FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_1DA4);
    lbl_1_bss_350 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M769FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M769FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    for (i = 0; table->layer != -1; i++, table++) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_1DFC);
    }
}

void fn_1_1DA4(OMOBJ *obj)
{
    M769FOGWORK *work = lbl_1_bss_350->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_1DFC(s16 layer)
{
    M769FOGWORK *work = lbl_1_bss_350->data;
    M769FOG *entry = work->table;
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

void fn_1_1EF0(void (*func)(OMOBJ *obj))
{
    M769FOGWORK *work;

    if (lbl_1_bss_350 != NULL) {
        work = lbl_1_bss_350->data;
        work->update = func;
    }
}

void fn_1_1F30(f32 scale)
{
    M769FOGWORK *work;

    if (lbl_1_bss_350 != NULL) {
        work = lbl_1_bss_350->data;
        work->scale = scale;
    }
}


void fn_1_1F70(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    OMOBJ *obj;
    M769CAMWORK *work;
    M769CAM *cam;
    s32 i;
    u32 bit;
    s32 last = 0;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_22DC);
    lbl_1_bss_34C = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M769CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M769CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 20.0f;
    work->shadowColor = lbl_1_data_14C;
    if (lbl_1_bss_354 == NULL) {
        work->lightDir = lbl_1_data_140;
    } else {
        work->lightDir = *fn_1_1BF8();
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

void fn_1_22DC(OMOBJ *obj)
{
    M769CAMWORK *work = obj->data;
    M769CAM *cam;
    s32 i;
    s32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (work->mask & bit) {
            cam = &work->cam[i];
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            if (work->shadowScale > 0.0) {
                fn_1_2940(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_2464(obj, bit, i);
            }
            if (work->update != NULL) {
                work->update(obj, bit, i);
            }
            CenterM[i] = cam->view.center;
            CRotM[i] = cam->view.rot;
            CZoomM[i] = cam->view.zoom;
        }
    }
}

/* Camera motion in progress: derive the view from the motion's eye/target, drop it when done. */
void fn_1_2464(OMOBJ *obj, s32 mask, s32 idx)
{
    M769CAMWORK *work = obj->data;
    M769CAM *cam = &work->cam[idx];

    fn_1_255C(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}

/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */
void fn_1_255C(OMOBJ *obj, s32 mask, s32 idx)
{
    M769CAMWORK *work = obj->data;
    M769CAM *cam = &work->cam[idx];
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


static const Vec lbl_1_rodata_F8[2] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

/* Creates the shadow camera for a camera mask: looks along dir at target from a distance at which a view of `size` fits. */
static inline f32 m769Tanf(f32 x) { return (f32)tan((f64)x); }

void fn_1_2940(u32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    Vec *up = (Vec *)lbl_1_rodata_F8;
    f32 half;
    f32 dist;

    half = M_PI * (fov / 2.0f) / 180.0;
    dist = size / m769Tanf(half);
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

s32 fn_1_2AEC(u32 mask)
{
    s32 i;

    for (i = 0; i < 16; i++, mask >>= 1) {
        if (mask & 1) {
            return i;
        }
    }
    return 0;
}

#pragma dont_inline on
u32 fn_1_2B30(void)
{
    M769CAMWORK *work = lbl_1_bss_34C->data;

    return work->mask;
}
#pragma dont_inline reset


M769CAM *fn_1_2B58(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAM *ret = NULL;
    M769CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        ret = &work->cam[fn_1_2AEC(mask)];
    }
    return ret;
}

void fn_1_2BE8(M769CAMFUNC func)
{
    M769CAMWORK *work = lbl_1_bss_34C->data;

    work->update = func;
}

void fn_1_2C10(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;
    M769CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->aspect = aspect;
        }
    }
}

void fn_1_2C84(s32 mask, f32 x, f32 y, f32 w, f32 h)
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
    fn_1_2E4C(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_2ECC(mask, x, y, w, h);
}

void fn_1_2E4C(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;
    M769CAM *cam;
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

void fn_1_2ECC(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;
    M769CAM *cam;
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

void fn_1_2F4C(f32 v)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;

    work->unk8 = v;
}

void fn_1_2F7C(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}

Vec *fn_1_2FCC(void)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;

    return &work->lightDir;
}

void fn_1_2FFC(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}


/* Starts reading the view of camera motion `model` for every camera in mask, and derives the center/rot/zoom view from it. */
void fn_1_3034(s32 mask, s32 model)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;
    M769CAM *cam;
    M769CAM *c;
    M769CAMWORK *data;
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
            data = obj->data;
            c = &data->cam[i];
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

/* Start the camera motion for every camera in mask. */
void fn_1_3488(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;
    M769CAM *cam;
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

/* Stops the camera motion of every camera in mask that has one and freezes the current view as the end view. */
void fn_1_3540(s32 mask)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;
    M769CAM *cam;
    M769CAM *c;
    M769CAMWORK *data;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            if (cam->active != 0) {
                data = obj->data;
                c = &data->cam[i];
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

s32 fn_1_39E0(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M769CAMWORK *work = obj->data;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if ((mask & bit) && work->cam[i].active != 0) {
            return 1;
        }
    }
    return 0;
}

f64 fn_1_3A64(u32 mask, M769FITPARAMS *params, M769FITSPHERE *spheres, s32 count, Vec *out)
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
    M769FITSPHERE *sphere;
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
            nearZ = M769_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M769_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M769_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M769_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M769_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M769_FIT_MAX(distanceX, distanceY);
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

void fn_1_55C0(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_208[i] = -1;
        lbl_1_bss_C8[i] = -1;
    }
}

s32 fn_1_5618(s32 key)
{
    s32 i;
    s32 cur;

    if (key != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_208[i];
            if (key == cur) {
                return i;
            }
            if (cur == -1) {
                lbl_1_bss_208[i] = key;
                return i;
            }
        }
    }
    return -1;
}

/* Creates the pickup entities: a model and a collision body for each (0x84 in all). */
void fn_1_A748(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    M769ENT *ent;
    M769ENTBODY *body;
    s32 size;
    s32 i;
    s32 model;
    static const M769ENTBODY init = { { 2, 0x80, 4, 0, 0, NULL, NULL, NULL, 0, NULL, NULL, NULL, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, 25.0f, 0.0f, 0.0f, 1.0f } };

    lbl_1_bss_924 = obj;
    size = sizeof(M769ENT) * 0x84;
    ent = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->ents = ent;
    memset(ent, 0, size);
    for (i = 0; i < 0x84; i++, ent++) {
        if (i < 0x80) {
            ent->kind = 0;
            model = fn_1_569C(0x930005);
        } else {
            ent->kind = 1;
            model = fn_1_569C(0x930006);
        }
        ent->model = model;
        Hu3DModelLayerSet(model, 5);
        Hu3DModelAttrSet(model, 1);
        body = &ent->body;
        *body = init;
        body->body.id += i;
        body->body.obj = obj;
        body->body.ignore = obj;
        body->body.hit = fn_1_B1C0;
        body->body.pos = &ent->home;
        fn_1_FB6C(&body->body);
    }
    obj->objFunc = fn_1_AB20;
}

s32 fn_1_569C(s32 dataNum)
{
    s32 slot;
    s32 model;

    slot = fn_1_5618(dataNum);
    if (slot >= 0) {
        model = lbl_1_bss_C8[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_C8[slot] = model;
            return model;
        }
        return (s16)Hu3DModelLink(model);
    }
    return -1;
}

s32 fn_1_57A4(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;

    slot = fn_1_5618(dataNum);
    if (slot >= 0) {
        motion = lbl_1_bss_C8[slot];
        if (motion == -1) {
            motion = (s16)Hu3DJointMotion((s16)model, HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_C8[slot] = motion;
            return motion;
        }
        return motion;
    }
    return -1;
}


#pragma dont_inline on
/* Interpolates angle a toward b by t along the shortest way, result in [0, 360). */
f32 fn_1_58B4(f32 a, f32 b, f32 t)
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

/* Shortest signed angle from a to b, in [-180, 180]. */
f32 fn_1_59D0(f32 a, f32 b)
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

#pragma dont_inline on
/* Heading (degrees) from a toward b in the XZ plane. */
f32 fn_1_5A84(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}
#pragma dont_inline reset

/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */
f32 fn_1_5B20(Vec *a, Vec *b)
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
f32 fn_1_5C1C(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}

/* Linear interpolation of two vectors. */
#pragma dont_inline on
void fn_1_5D88(Vec *a, Vec *b, f32 t, Vec *out)
{
    out->x = a->x + t * (b->x - a->x);
    out->y = a->y + t * (b->y - a->y);
    out->z = a->z + t * (b->z - a->z);
}
#pragma dont_inline reset

/* Racer intro/outro state machine (step in racer->step): waits for flag 4, plays the jump motion towards the
 * camera path start (keyframe 0), lands, stops, lights flags 5 and 3 and waits for mode 5. Returns 1 when done. */
s32 fn_1_7DAC(M769RACER *racer)
{
    M769PARAMS *params = &racer->params;
    s32 done = 0;
    Vec target;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
        case 1:
            if (fn_1_11F4(4) == 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            fn_1_8A58(racer, params->mot[5], 1.0f);
        case 2:
            if (++racer->timer < 2) {
                break;
            }
            racer->step++;
            fn_1_C928(0, &target, NULL);
            racer->timer = fn_1_5DE0(&racer->pos, &target, 0.27240694f, params->unkC, &racer->vel);
            racer->airborne = 1;
        case 3:
            racer->vel.y -= 0.27240694444444447;
            if (racer->timer == 5) {
                fn_1_8A58(racer, params->mot[7], 1.0f);
            }
            if (--racer->timer > 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            fn_1_C928(0, &racer->pos, NULL);
            racer->vel.x = 0.0f;
            racer->vel.y = 0.0f;
            racer->vel.z = 0.0f;
            racer->airborne = 0;
            racer->trk.state = 1;
            fn_1_120C(5);
            fn_1_120C(3);
        case 4:
            if (MgSeqModeGet() != 5) {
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

/*
 * Launch velocity for a jump from start to end under gravity. The vertical speed is at least
 * initialVerticalSpeed (raised when end is above start). Returns the flight time in frames.
 */
s32 fn_1_5DE0(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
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

/* Closest points between two segments (first and second), returns nonzero when they touch. */
s32 fn_1_614C(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest)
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
        fn_1_6480(secondStart, &secondDirection, firstStart, 0, secondClosest, &ratio);
    } else if (secondLengthSquared < 0.010000001f) {
        *secondClosest = *secondStart;
        fn_1_6480(firstStart, &firstDirection, secondStart, 0, firstClosest, &ratio);
    } else {
        PSVECSubtract(secondStart, firstStart, &offset);
        directionDot = -PSVECDotProduct(&firstDirection, &secondDirection);
        denominator = (firstLengthSquared * secondLengthSquared) - (directionDot * directionDot);
        if (fabs(denominator) < 0.10000000149011612) {
            fn_1_6624(firstStart, firstEnd, &firstDirection, secondStart, secondEnd, &secondDirection, firstClosest,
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
                fn_1_6B34(firstStart, &firstDirection, secondStart, &secondDirection, firstRatio, secondRatio,
                    firstClosest, secondClosest);
            }
        }
    }
    return PSVECSquareDistance(firstClosest, secondClosest) < 0.010000001f;
}

void fn_1_6480(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio)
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

typedef struct M769ProjRatios_s {
    f32 start;
    f32 end;
} M769PROJRATIOS;

void fn_1_6624(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest)
{
    Vec secondEndProjection;
    M769PROJRATIOS ratios;
    f32 middleRatio;

    fn_1_6480(firstStart, firstDirection, secondStart, 1, firstClosest, &ratios.start);
    fn_1_6480(firstStart, firstDirection, secondEnd, 1, &secondEndProjection, &ratios.end);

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

        fn_1_6480(secondStart, secondDirection, firstClosest, 1, secondClosest, &middleRatio);
    }
}

#define M769_CLAMP01(x) (0.0f > (1.0f < (x) ? 1.0f : (x)) ? 0.0f : (1.0f < (x) ? 1.0f : (x)))

/*
 * Refines the closest points of two segments when the unclamped ratios fall outside [0, 1]:
 * projects back and forth between the segments with clamping.
 */
void fn_1_6B34(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest)
{
    if ((firstRatio < 0.0f || firstRatio > 1.0f) && (secondRatio < 0.0f || secondRatio > 1.0f)) {
        firstRatio = M769_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_6480(secondStart, secondDirection, firstClosest, 1, secondClosest, &secondRatio);
        if (secondRatio < 0.0f || secondRatio > 1.0f) {
            secondRatio = M769_CLAMP01(secondRatio);
            PSVECScale(secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            fn_1_6480(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
            fn_1_6480(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
        }
    } else if (firstRatio < 0.0f || firstRatio > 1.0f) {
        firstRatio = M769_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_6480(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
    } else if (secondRatio < 0.0f || secondRatio > 1.0f) {
        secondRatio = M769_CLAMP01(secondRatio);
        PSVECScale(secondDirection, secondClosest, secondRatio);
        PSVECAdd(secondClosest, secondStart, secondClosest);
        fn_1_6480(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
    }
}

void fn_1_40AC(OMOBJ *obj)
{
    M769SNDWORK *work = lbl_1_bss_348->data;

    fn_1_416C(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}

/* Picks the next lane target ahead of (right != 0) or behind pos, left or right by sign of x. */

/* Sound queue manager. */
void fn_1_416C(OMOBJ *obj)
{
    M769SNDWORK *work = lbl_1_bss_348->data;
    M769SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active != -1) {
            if (HuAudFXStatusGet(snd->active) != 2) {
                snd->active = -1;
            } else {
                if (snd->d != 0) {
                    HuAudFXPanning(snd->active, (s16)fn_1_43F0(snd->c, (Vec *)snd->f));
                }
                if (snd->e != 0) {
                    HuAudFXVolSet(snd->active, (s16)fn_1_4610(snd->c, (Vec *)snd->f));
                }
            }
        }
    }
}


void fn_1_4010(HUPROCESS *objman, void *data)
{
    OMOBJ *obj;
    M769SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_40AC);
    lbl_1_bss_348 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M769SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M769SNDWORK));
    work->table = data;
    fn_1_4114(obj);
}


void fn_1_4114(OMOBJ *obj)
{
    M769SNDWORK *work = lbl_1_bss_348->data;
    M769SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->active = -1;
    }
}

void fn_1_423C(void (*hook)(OMOBJ *obj))
{
    M769SNDWORK *work;

    if (lbl_1_bss_348 != NULL) {
        work = lbl_1_bss_348->data;
        work->hook = hook;
    }
}

void fn_1_427C(f32 x)
{
    fn_1_42A8(1, x);
}

/* Stereo pan (0 to 127) for a screen x position, scaled to the pan range of `mask`. */
s32 fn_1_42A8(s32 mask, f32 x)
{
    M769SNDWORK *work;
    M769SNDRANGE *range;
    s32 pan = 0x40;

    if (lbl_1_bss_348 != NULL) {
        work = lbl_1_bss_348->data;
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
s32 fn_1_43C4(Vec *pos)
{
    return fn_1_43F0(1, pos);
}
#pragma dont_inline reset

/* Stereo pan (0 to 127) of a world position as seen by the camera of `mask`. */
s32 fn_1_43F0(s32 mask, Vec *pos)
{
    M769CAMWORK *camWork = lbl_1_bss_34C->data;
    M769CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_2AEC(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_42A8(mask, x);
}

void fn_1_45E4(Vec *pos)
{
    fn_1_4610(1, pos);
}

s32 fn_1_4610(s32 mask, Vec *pos)
{
    M769SNDWORK *work;
    M769CAMWORK *camWork;
    M769CAM *cam;
    M769SNDRANGE *range;
    Mtx mtx;
    Vec local;
    f32 dist;
    f32 factor;
    s32 vol = 127;

    if (lbl_1_bss_348 != NULL) {
        work = lbl_1_bss_348->data;
        camWork = lbl_1_bss_34C->data;
        cam = &camWork->cam[fn_1_2AEC(mask)];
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

void fn_1_4874(s32 effect, Vec *pos)
{
    fn_1_48A8(1, effect, pos);
}

/* Plays sound effect `effect` once per camera in mask, panned and with volume attenuated by the camera. Returns the last handle. */
s32 fn_1_48A8(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_4610(bit, pos), fn_1_43F0(bit, pos));
        }
    }
    return handle;
}

#pragma dont_inline on
void fn_1_4D48(s32 a, Vec *b)
{
    fn_1_4D7C(1, a, b);
}
#pragma dont_inline reset

/* Plays `effect` once per camera bit of `mask`, panned by where `pos` is on that camera; returns the last handle. */
s32 fn_1_4D7C(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayPan(effect, fn_1_43F0(bit, pos));
        }
    }
    return handle;
}

void fn_1_4FBC(s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_5000(1, effect, pos, panOn, volOn);
}

/* Like fn_1_48A8, with pan and volume attenuation switchable; the sound is also queued so the sound manager keeps updating it. */
s32 fn_1_5000(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_43F0(bit, pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_4610(bit, pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_5548(bit, effect, handle, pos, panOn, volOn);
        }
    }
    return handle;
}

void fn_1_54FC(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_5548(1, effect, handle, pos, panOn, volOn);
}

/* Queue a sound request in the first free slot. */
void fn_1_5548(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    M769SNDWORK *work = lbl_1_bss_348->data;
    M769SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active == -1) {
            snd->active = handle;
            snd->b = effect;
            snd->c = mask;
            snd->d = panOn;
            snd->e = volOn;
            snd->f = (s32)pos;
            return;
        }
    }
}

/* Scene objects and racers. */
void fn_1_7480(HUPROCESS *objman)
{
    OMOBJ *obj;
    s32 i;

    lbl_1_bss_3C4 = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_75F0);
    fn_1_75A0(lbl_1_bss_3C4);
    omMakeGroupEx(objman, 0, 4);
    for (i = 0; i < 4; i++) {
        obj = lbl_1_bss_3B4[i] = omAddObjEx(objman, 0xA, 1, 8, 0, fn_1_77AC);
        obj->work[0] = i;
        obj->work[1] = i;
        obj->work[2] = i;
        fn_1_1720(i, i, GwPlayerConf[i].charNo);
    }
}

void fn_1_757C(void)
{
    CharModelKill(-1);
}

void fn_1_75A0(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_364[i] = NULL;
    }
    lbl_1_bss_360 = 0;
}

/* Racer manager: ticks the racer hit timers. */
void fn_1_75F0(OMOBJ *obj)
{
    M769RACER *racer;
    s32 i;

    if (lbl_1_bss_360 == 0) {
        lbl_1_bss_360 = 1;
    }
    for (i = 0; i < 4; i++) {
        racer = lbl_1_bss_364[i];
        if (racer != NULL) {
            fn_1_769C(racer);
            if (racer->timerA > 0) {
                racer->timerA--;
            }
            fn_1_92AC(racer);
        }
    }
}

#pragma dont_inline on
void fn_1_769C(M769RACER *racer)
{
}
#pragma dont_inline reset

/* Racer object (one per player). */
void fn_1_77AC(OMOBJ *obj)
{
    M769RACER *racer;
    M769RACER *data;
    M769BODY *body;
    M769PARAMS *params;
    s32 *tab;
    s32 i;
    s32 charNo;
    s32 j;
    s32 playerNo;
    s32 model;
    s32 racerNo;
    s32 slot2;
    s32 slot;
    s16 mot;

    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x24c, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x24c);
    obj->stat |= 0x100;
    racer = data;
    playerNo = obj->work[0];
    data->playerNo = playerNo;
    data->charNo = charNo = GwPlayerConf[playerNo].charNo;
    racerNo = obj->work[1];
    racer->racerNo = racerNo;
    slot = obj->work[2];
    racer->slot = slot;
    racer->side = slot & 1;
    racer->active = 1;
    racer->camMask = fn_1_1244(racerNo);
    racer->iscom = GwPlayerConf[playerNo].iscom;
    racer->dif = GwPlayerConf[playerNo].dif & 3;
    racer->comState = 0;
    model = CharModelCreate(charNo, 16);
    *obj->mdlId = model;
    Hu3DModelCameraSet(model, racer->camMask);
    Hu3DModelLayerSet(model, 5);
    Hu3DModelShadowSet(model);
    CharEffectLayerSet(5);
    for (i = 0; i < 8; i++) {
        mot = (s16)CharMotionCreate(charNo, lbl_1_data_150[i]);
        obj->mtnId[i] = mot;
    }
    CharMotionDataClose(charNo);
    racer->motion = -1;
    fn_1_8B18(obj, 0);
    params = &racer->params;
    *params = lbl_1_data_25C;
    tab = lbl_1_data_294;
    params->height = CharModelHeightGet(charNo);
    for (; *tab >= 0; tab += 2) {
        if ((u32)*tab == charNo) {
            params->unk34 = tab[1];
            break;
        }
    }
    body = &racer->body;
    body->active = 1;
    body->mask = fn_1_1260(racerNo) | 0x10 | 0x80;
    body->type = 0;
    body->id = playerNo;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_8980;
    body->hit = fn_1_9280;
    body->pos = &racer->pos;
    body->vel = &racer->vel;
    body->lastPos = *body->pos;
    body->radius = 37.5f;
    body->unk4C = 0.0f;
    body->height = params->height;
    body->unk54 = 0.0f;
    fn_1_FB6C(body);
    racer->trk.state = 0;
    racer->trk.racerNo = racer->racerNo;
    racer->trk.radius = 25.0f;
    racer->trk.angle = 20.0f;
    racer->trk.pos = &racer->savePos;
    racer->trk.data = &lbl_1_data_29C;
    fn_1_D260(&racer->trk);
    for (j = 0; j < 4; j++) {
        if (lbl_1_bss_364[j] == NULL) {
            lbl_1_bss_364[j] = racer;
            slot2 = racer->slot;
            racer->pos = lbl_1_data_1D0[slot2];
            racer->body.lastPos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_200[slot2];
            racer->unk188 = 0.0f;
            racer->unk1C4 = 0.0f;
            racer->unk1C8 = 0.0f;
            break;
        }
    }
    racer->body.lastPos = racer->pos;
    racer->savePos = racer->pos;
    data->state = 0;
    data->flag248 = 1;
    racer->hudSide = 0;
    racer->seHandle = -1;
    racer->hudOn = 0;
    racer->hudSidePrev = racer->hudSide;
    obj->objFunc = fn_1_7C60;
}

/* Per frame update of a racer: runs the state handler, applies the velocity. */
void fn_1_7C60(OMOBJ *obj)
{
    M769RACER *racer;
    M769RACER *racer2;
    M769PARAMS *params;

    racer = obj->data;
    racer2 = racer;
    params = &racer2->params;
    fn_1_9508(racer2);
    fn_1_8A3C(racer2);
    racer2->motionEnd = fn_1_8CA4(obj);
    switch (racer->state) {
        case 0:
            if (fn_1_7DAC(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 1:
            if (fn_1_7FB8(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 2:
            if (fn_1_83D8(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 3:
            if (fn_1_8584(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
    }
    fn_1_8AB0(obj);
    PSVECAdd(&racer2->pos, &racer2->vel, &racer2->pos);
    fn_1_869C(obj);
}

/* State 2: after the game, wait for flag 10 then move to the finish positions. */
s32 fn_1_83D8(M769RACER *racer)
{
    M769PARAMS *params = &racer->params;
    s32 done = 0;
    s32 slot;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->timerA = 6000;
        case 1:
            fn_1_8D30(racer);
            if (fn_1_11F4(10) == 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            slot = racer->slot;
            racer->pos = lbl_1_data_210[slot];
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_240[slot];
            racer->rot.x = racer->rot.z = 0.0f;
            racer->unk1C4 = 0.0f;
            racer->unk1C8 = 0.0f;
            racer->body.active = 0;
            racer->trk.state = 0;
            fn_1_8A58(racer, params->mot[0], 1.0f);
            if (racer->active != 0) {
                M769RACER *p = racer;

                fn_1_1750(p->playerNo);
            }
        case 2:
            if (MgSeqModeGet() != 8) {
                break;
            }
            if (fn_1_1770() == 0) {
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

/* State 3: play the win or lose motion according to the result, then finish. */
s32 fn_1_8584(M769RACER *racer)
{
    M769PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_1708(racer->racerNo) >= 0) {
                fn_1_8A58(racer, params->mot[1], 1.0f);
            } else {
                fn_1_8A58(racer, params->mot[2], 1.0f);
            }
            if (racer->active != 0) {
                M769RACER *p = racer;

                p->flag248 = 0;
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

/* Plays a positional sound effect for a racer and queues it for tracking. */
#pragma dont_inline on
void fn_1_890C(OMOBJ *obj, s32 se)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;
    s32 handle;

    handle = CharFXPlayPan(racer->charNo, se, fn_1_43C4(&racer2->pos));
    fn_1_54FC(se, handle, &racer2->pos, 1, 0);
}
#pragma dont_inline reset

void fn_1_8A3C(M769RACER *racer)
{
    racer->reqMotion = -1;
    racer->reqSpeed = 1.0f;
}


/* Racer control state machine: step 1 reads the stick (human) or runs the COM steering, step 2 waits for the
 * main mode to end, step 3 counts 10 frames. Always runs fn_1_8D30. Returns 1 when finished. */
s32 fn_1_7FB8(M769RACER *racer)
{
    M769PARAMS *params = &racer->params;
    s32 done = 0;
    M769RACER *racer2;
    s32 pad;
    f32 sx;
    f32 sy;
    f32 ang;
    f32 angMod;
    f32 angMod2;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
        case 1:
            if (MgSeqModeGet() == MGSEQ_MODE_FINISH) {
                racer->step++;
                racer->timer = 0;
                break;
            }
            if (racer->iscom != 0) {
                fn_1_92B0(racer);
            } else if (racer->active != 0) {
                racer2 = racer;
                if (fn_1_1708(racer2->playerNo) < 0) {
                    pad = GwPlayerConf[racer2->playerNo].padNo;
                    sx = HuPadStkX[pad];
                    sy = -HuPadStkY[pad];
                    racer->padBtn = HuPadBtn[pad];
                    racer->padDown = HuPadBtnDown[pad];
                    racer->dir = 180.0 * (atan2(sx, sy) / M_PI);
                    racer->speed = 0.017857144f * sqrtf(sx * sx + sy * sy);
                    if (racer->speed > 1.0f) {
                        racer->speed = 1.0f;
                    }
                    ang = racer->dir + CRotM[0].y;
                    angMod = fmod(ang, 360.0);
                    angMod2 = angMod;
                    racer->dir = angMod2;
                }
            }
            break;
        case 2:
            if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            racer->timerA = 6000;
        case 3:
            if (++racer->timer < 10) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    fn_1_8D30(racer);
    return done;
}

void fn_1_8A58(M769RACER *racer, s32 motion, f32 speed)
{
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}

/* Racer physics/animation update: SE, lean from sideways speed, keyframe progress, tilt from the movement,
 * dust particles. */
void fn_1_8D30(M769RACER *racer)
{
    M769PARAMS *params = &racer->params;
    f32 speed = racer->speed;
    f32 dir = racer->dir;
    f32 rollTarget;
    f32 leanTarget;
    f32 lateral;
    f32 dzF;
    f32 yaw;
    f32 pitch;
    f32 dy;
    f32 dzz;
    f32 lean;
    f32 dz;
    f64 latAbs;
    f64 leanAbs;
    f64 leanAbs2;
    f64 dzAbs;
    f64 dzAbs2;
    Vec pos;
    Vec vel;

    if ((u32)racer->racerNo == 0 && racer->sePlaying == 0) {
        racer->seHandle = HuAudFXPlay(0x72A);
        racer->sePlaying = 1;
    }
    leanTarget = 0.0f;
    rollTarget = 0.0f;
    lateral = speed * sin(M_PI * racer->dir / 180.0);
    latAbs = __fabs(lateral);
    if (latAbs > 0.1 && (fn_1_C908() == 0 || fn_1_C918() < 180.0)) {
        leanTarget = 11.0 * lateral;
        rollTarget = 20.0 * lateral;
    }
    racer->unk1C4 = racer->unk1C4 + 0.1 * (leanTarget - racer->unk1C4);
    racer->unk1C8 = fn_1_58B4(racer->unk1C8, rollTarget, 0.25f);
    lean = racer->unk1C4;
    leanAbs = __fabs(lean);
    leanAbs2 = leanAbs;
    if (leanAbs2 > 1.5) {
        if (racer->unk1C4 < 0.0) {
            racer->hudSide = 0;
        } else {
            racer->hudSide = 1;
        }
    }
    if (fn_1_C820(racer->camKey, &racer->pos) != 0) {
        if (fn_1_C908() == 0) {
            racer->camKey = fn_1_C994(racer->camKey, racer->hudSide);
        } else {
            fn_1_8A58(racer, params->mot[0], 1.0f);
            if (racer->seHandle != -1) {
                HuAudFXFadeOut(racer->seHandle, 0x64);
                racer->seHandle = -1;
            }
        }
    }
    dz = racer->body.lastPos.z - racer->pos.z;
    dzAbs = __fabs(dz);
    dzAbs2 = dzAbs;
    dzF = dzAbs2;
    racer->unk188 += dzF;
    if (dzF < 0.5) {
        yaw = 0.0f;
        pitch = 0.0f;
    } else {
        yaw = fn_1_5A84(&racer->body.lastPos, &racer->pos);
        dy = racer->pos.y - racer->body.lastPos.y;
        dzz = racer->pos.z - racer->body.lastPos.z;
        pitch = 180.0 * (atan2(dzz, dy) / M_PI) - 90.0;
    }
    racer->rot.y = fn_1_58B4(racer->rot.y, yaw, 0.1f);
    yaw = pitch;
    if (yaw >= 180.0 || yaw < 0.0) {
        yaw = 0.0f;
    }
    racer->rot.x = fn_1_58B4(racer->rot.x, 0.7 * yaw, 0.1f);
    if (pitch >= 180.0 || pitch < 20.0) {
        pitch = 20.0f;
    }
    racer->trk.angle = fn_1_58B4(racer->trk.angle, pitch, 0.2f);
    dzF = 30.0f;
    if (racer->unk188 > dzF) {
        if ((racer->unk188 -= dzF) > dzF) {
            racer->unk188 = dzF;
        }
        pos = racer->pos;
        pos.y += 30.0;
        pos.z -= 25.0;
        vel.x = vel.z = 0.0f;
        vel.y = 3.0f;
        fn_1_D19C(racer->racerNo, &pos, &vel);
    }
}

void fn_1_8A64(M769RACER *racer, s32 motion, f32 speed)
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

void fn_1_8AB0(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_8B18(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}

/* Starts racer motion number `motion` (from lbl_1_data_170), -1 clears it. */
void fn_1_8B18(OMOBJ *obj, s32 motion)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        racer2->motion = -1;
    } else if (racer2->motion != motion && motion < 8) {
        if (racer2->motion < 0 || fn_1_11F4(11) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_170[motion].speed;
        }
        racer2->motion = motion;
        racer2->unk13C = 0;
        mot = obj->mtnId[lbl_1_data_170[motion].index];
        if (mot == -1) {
            racer2->motion = -1;
        }
        attr = lbl_1_data_170[motion].attr;
        racer2->attr = attr;
        attr &= ~0x40000001;
        CharMotionShiftSet(racer->charNo, mot, 0.0f, shift, attr);
        CharMotionSpeedSet(racer->charNo, 1.0f);
        if (attr & 0x40000004) {
            Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
        }
    }
}

/* Racer object function: voice tick, motion attribute handling, ground shadow position and the HUD marker. */
void fn_1_869C(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    racer->voiceTick++;
    if (racer2->attr & 0x40000001) {
        if ((s16)CharMotionShiftIDGet(racer->charNo) < 0) {
            CharModelAttrSet(racer->charNo, 0x40000001);
            racer2->attr &= ~0x40000001;
        }
    }
    if (racer2->busy != 0) {
        if (fn_1_8CA4(obj) != 0) {
            racer2->busy = 0;
        }
    }
    if (racer2->airborne == 0) {
        racer2->savePos = racer2->pos;
        racer2->savePos.x += racer2->unk1C4;
    } else {
        racer2->savePos.x = racer2->pos.x;
        racer2->savePos.z = racer2->pos.z;
    }
    fn_1_87D8(obj);
    CharModelVoicePanSet(racer->charNo, fn_1_43C4(&racer2->pos));
}

/* Per racer HUD marker: hidden until the camera motion has little time left, plays a sound when it appears and
 * when the racer changes side, and shows the left or right icon of the score HUD. */
void fn_1_87D8(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;

    if (fn_1_C908() != 0 || fn_1_C918() > 90.0) {
        fn_1_DD7C(racer2->racerNo, 0);
        racer2->hudOn = 0;
        racer2->hudSidePrev = racer2->hudSide;
        return;
    }
    if (racer2->hudOn == 0) {
        racer2->hudOn = 1;
        racer2->hudSidePrev = racer2->hudSide;
        if ((u32)racer2->racerNo == 0) {
            HuAudFXPlay(0x72C);
        }
    }
    if (racer2->hudSidePrev != racer2->hudSide) {
        racer2->hudSidePrev = racer2->hudSide;
        HuAudFXPlay(lbl_1_data_2A8[racer2->racerNo]);
    }
    fn_1_DD7C(racer2->racerNo, 1);
    if (racer2->hudSide == 0) {
        fn_1_DDD0(racer2->racerNo, 1);
        fn_1_DE24(racer2->racerNo, 0);
    } else {
        fn_1_DDD0(racer2->racerNo, 0);
        fn_1_DE24(racer2->racerNo, 1);
    }
}

/* TRUE when the character motion has ended (or none is playing). */
s32 fn_1_8CA4(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;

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

void fn_1_92AC(M769RACER *racer)
{
}

void fn_1_9508(M769RACER *racer)
{
    racer->padDown = 0;
    racer->padBtn = 0;
    racer->dir = 0.0f;
    racer->speed = 0.0f;
}

void fn_1_96BC(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M769DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_928;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_97A8);
    lbl_1_bss_B28 = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_30C; desc->count != -1; desc++) {
        fn_1_97E8(objman, desc);
    }
}

void fn_1_97A4(void)
{
}

void fn_1_97A8(OMOBJ *obj)
{
    s32 *data = obj->data;

    data[0] = 0;
    obj->objFunc = fn_1_97D4;
}

void fn_1_97D4(OMOBJ *obj)
{
    void *data = obj->data;
}

#pragma dont_inline on
void fn_1_97E8(HUPROCESS *objman, M769DESC *desc)
{
    OMOBJ *obj;
    s32 model;
    M769SCENE *work;
    M769SCENE *work2;
    M769MOTDESC *mot;
    s32 i;
    s32 j;
    s32 dataNum;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 5, 0, desc->func);
        fn_1_9A40(obj);
        work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M769SCENE), HU_MEMNUM_OVL);
        obj->data = work;
        memset(work, 0, sizeof(M769SCENE));
        obj->stat |= 0x100;
        work2 = work;
        work->desc = desc;
        work->index = desc->id + i;
        work2->motion = -1;
        for (j = 0; j < 1; j++) {
            obj->mdlId[j] = -1;
        }
        for (j = 0; j < 5; j++) {
            obj->mtnId[j] = -1;
        }
        if (desc->dataNum >= 0) {
            if (desc->type != 0) {
                model = fn_1_569C(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 5; mot++) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = fn_1_57A4(model, dataNum);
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

/* Add obj to the scene object list. */
void fn_1_9A40(OMOBJ *obj)
{
    s32 i;
    OMOBJ **p;

    p = lbl_1_bss_928;
    for (i = 0; i < 0x80; i++, p++) {
        if (*p == NULL) {
            *p = obj;
            break;
        }
    }
}

/* Find the scene object with the given kind and index. */
OMOBJ *fn_1_9A94(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **p;
    M769SCENE *work;
    s32 i;

    p = lbl_1_bss_928;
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

/* Racer stand-in model setup: wrap the heading to [0, 360), place the model and advance the state. */
#pragma dont_inline on
void fn_1_9E18(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;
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
#pragma dont_inline reset

/* Object node inside a model (position and rotation at 0x1C and 0x28). */
typedef struct M769HsfObj_s {
    u8 unk0[0x1C];
    Vec pos;
    Vec rot;
} M769HSFOBJ;

/* Reads the position and rotation of a named object in a model (either output may be NULL). */
void fn_1_9EF4(s32 model, char *name, Vec *pos, Vec *rot)
{
    M769HSFOBJ *hobj = (M769HSFOBJ *)Hu3DModelObjPtrGet(model, name);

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

/* Small leaf helpers. */
#pragma dont_inline on
void fn_1_A734(OMOBJ *obj)
{
    obj->objFunc = fn_1_A744;
}

void fn_1_A744(OMOBJ *obj)
{
}

void fn_1_9FA0(void)
{
}

/* Per frame camera update (the callback of the camera manager). Intro: stop the motion, set up the shadow camera,
 * fly the camera to a point above keyframe 7 while flag 10 is clear; then set the circle mask of the split screen. */
void fn_1_E38(OMOBJ *obj, s32 mask, s32 cam)
{
    M769CAMWORK *work = obj->data;
    M769CAM *c = &work->cam[cam];
    Vec *center = &c->view.center;
    Vec *endCenter = &c->viewEnd.center;
    Vec target;
    Vec back;
    f32 minY;
    f32 scale;
    s32 xs[3];

    switch (c->state) {
        case 0:
            c->state++;
            c->timer = 0;
            fn_1_2F7C(&lbl_1_data_114);
        case 1:
            fn_1_3540(mask);
            c->state++;
            c->timer = 0;
            if ((u32)mask == 1) {
                fn_1_2940(mask, &work->lightDir, center, 20.0f, 800.0f);
                Hu3DShadowMultiTPLvlSet(0.5f, mask);
                Hu3DShadowMultiColSet(0, 0, 0, mask);
            }
        case 2:
            if (fn_1_11F4(8) == 0) {
                break;
            }
            c->state++;
            c->timer = 0;
            c->blend = 0.02f;
            if ((u32)mask == 1) {
                Hu3DShadowMultiCreate(20.0f, 1.0f, 2.0f, 0);
            }
        case 3:
            if (fn_1_11F4(10) != 0) {
                c->state++;
                c->timer = 0;
                if ((u32)mask == 1) {
                    fn_1_2940(mask, &work->lightDir, center, 20.0f, 800.0f);
                    Hu3DShadowMultiTPLvlSet(0.5f, mask);
                    Hu3DShadowMultiColSet(0, 0, 0, mask);
                }
                break;
            }
            target = lbl_1_bss_0[cam];
            fn_1_C928(7, NULL, &back);
            minY = 200.0 + back.y;
            if (target.y < minY) {
                target.y = minY;
            }
            fn_1_5D88(center, &target, c->blend, center);
            c->blend = c->blend + 0.05 * (0.2 - c->blend);
            break;
    }
    if ((u32)mask == 1) {
        scale = (640.0 - lbl_1_bss_30) / 3.0;
        if (scale < 0.0f) {
            scale = 0.0f;
        }
        xs[0] = (s32)lbl_1_bss_30;
        xs[1] = (s32)((f32)xs[0] + scale);
        xs[2] = (s32)((f32)xs[1] + scale);
        fn_1_10DAC(xs, 3);
    }
}

void fn_1_C0A0(OMOBJ *obj)
{
    M769RACER *work = obj->data;
    M769RACER *state;

    state = work;
    fn_1_9508(state);
    fn_1_8A3C(state);
    switch (work->phase) {
    case 0:
        work->phase++;
        state->step = 0;
    case 1:
        if (fn_1_C298(state) != 0) {
            work->phase++;
            state->step = 0;
        }
        break;
    case 2:
        if (fn_1_C52C(state) != 0) {
            work->phase++;
            state->step = 0;
        }
        break;
    case 3:
        if (fn_1_C574(state) != 0) {
            work->phase++;
            state->step = 0;
        }
        break;
    }
    fn_1_C6D0(obj);
    PSVECAdd(&state->pos, &state->vel, &state->pos);
    fn_1_C1C4(obj);
}

void fn_1_C6D0(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_9B1C(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}

void fn_1_C9CC(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    lbl_1_bss_B34 = objman;
    obj = omAddObjEx(lbl_1_bss_B34, 0x10, 8, 0, -1, (void (*)(OMOBJ *))fn_1_CA80);
    lbl_1_bss_B30 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_CA84(obj);
    fn_1_CD78(obj);
}

void fn_1_CA7C(void)
{
}

void fn_1_CA80(void)
{
}

typedef struct M769Ptcl_s {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 unk02[0x14 - 0x02];
    /* 0x14 */ Vec vel;
    /* 0x20 */ u8 unk20[0x2C - 0x20];
    /* 0x2C */ f32 scale;
    /* 0x30 */ u8 unk30[0x38 - 0x30];
    /* 0x38 */ Vec pos;
    /* 0x44 */ u8 unk44[0x48 - 0x44];
} M769Ptcl;

typedef struct M769PtclSet_s {
    /* 0x00 */ u8 unk00[0x30];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M769Ptcl *data;
} M769PtclSet;


void fn_1_D19C(s32 racerNo, Vec *pos, Vec *vel)
{
    OMOBJ *obj = lbl_1_bss_B30;
    s32 model = obj->mdlId[racerNo];
    M769PtclSet *set = *(M769PtclSet **)((u8 *)Hu3DData + model * 0x134 + 0x120);
    M769Ptcl *p = set->data;
    s32 i;

    i = 0;
    while (i < set->count) {
        if (p->state < 0) {
            p->state = 0;
            p->pos = *pos;
            p->vel = *vel;
            break;
        }
        i++;
        p++;
    }
}

void fn_1_D38C(void)
{
}

void fn_1_DF00(void)
{
}

s32 fn_1_9280(M769BODY *body)
{
    OMOBJ *obj = body->obj;
    M769RACER *racer = obj->data;
    void *unused = racer;

    return 1;
}

s32 fn_1_C908(void)
{
    return lbl_1_bss_914;
}

f32 fn_1_C918(void)
{
    return lbl_1_bss_918;
}

s32 fn_1_C994(s32 idx, s32 sel)
{
    if (sel == 0) {
        return lbl_1_data_A74[idx];
    }
    return lbl_1_data_AA8[idx];
}

void fn_1_109FC(s32 arg)
{
    fn_1_10CCC(2);
    switch (arg) {
    case 0:
        fn_1_10AFC(1);
        fn_1_10BB8(2.057143f);
        fn_1_10B74(1);
        fn_1_10B94(2);
        break;
    case 1:
        fn_1_10AFC(1);
        fn_1_10BB8(0.6333333f);
        fn_1_10B74(1);
        fn_1_10B94(2);
        break;
    case 2:
        fn_1_10AFC(1);
        fn_1_10BB8(1.0857143f);
        fn_1_10B74(1);
        fn_1_10B94(14);
        break;
    case 3:
        fn_1_10AFC(0);
        fn_1_10BB8(0.3f);
        fn_1_10B74(1);
        fn_1_10B94(14);
        break;
    }
}

/* Match settings: lbl_1_data_B58/lbl_1_bss_B48 are 16 bit masks, B5C a count, B60 a scale. */
void fn_1_10AFC(s32 on)
{
    lbl_1_data_B58 = on ? 0xFFFF : 0;
}

void fn_1_10B38(s32 on)
{
    lbl_1_bss_B48 = on ? 0xFFFF : 0;
}

void fn_1_10B74(u16 bits)
{
    lbl_1_bss_B48 |= bits;
}

void fn_1_10B94(u16 bits)
{
    lbl_1_bss_B48 &= ~bits;
}

void fn_1_10BB8(f32 v)
{
    lbl_1_data_B60 = v;
}

f32 fn_1_10BC8(f32 a, f32 b)
{
    return (276480.0f * a) / (307200.0f * b);
}

void fn_1_10BF0(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    u16 mask = 1;
    s32 n = 0;
    s32 i;
    s32 j;

    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            s32 x0 = xs[i * 2];
            s32 x1 = xs[i * 2 + 1];
            s32 y0 = ys[j * 2];
            s32 y1 = ys[j * 2 + 1];

            fn_1_10278(mask, x0, x1, y0, y1);
            if (++n >= 16) {
                return;
            }
            mask <<= 1;
        }
    }
}

void fn_1_10CCC(s32 v)
{
    lbl_1_data_B5C = v;
}

s32 fn_1_10CDC(void)
{
    return lbl_1_data_B5C;
}

void fn_1_10CEC(s32 x)
{
    struct {
        s32 v;
    } zero = { 0 };

    fn_1_10E3C(&x, &zero.v, 1, 0);
}

typedef struct ZeroV_s {
    s32 v;
} ZEROV;

void fn_1_10D30(s32 y)
{
    ZEROV zero = { 0 };

    fn_1_10E3C(&zero.v, &y, 0, 1);
}

void fn_1_10D74(s32 w, s32 h)
{
    fn_1_10E3C(&w, &h, 1, 1);
}

void fn_1_10DAC(s32 *xs, s32 nx)
{
    ZEROV zero = { 0 };

    fn_1_10E3C(xs, &zero.v, nx, 0);
}

void fn_1_10DF4(s32 *ys, s32 ny)
{
    ZEROV zero = { 0 };

    fn_1_10E3C(&zero.v, ys, 0, ny);
}
#pragma dont_inline reset

/* Score manager object. */
#pragma dont_inline on
void fn_1_D304(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x14, 0, 0, -1, fn_1_D390);
    lbl_1_bss_B38 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M769SCOREWORK), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M769SCOREWORK));
}

void fn_1_D390(OMOBJ *obj)
{
    fn_1_D40C(obj);
    fn_1_D930(obj);
    obj->objFunc = fn_1_D3D4;
}

void fn_1_D3D4(OMOBJ *obj)
{
    fn_1_D680(obj);
    fn_1_DAEC(obj);
}

/* Enables point changes; called when mode 4 starts. */
void fn_1_DBF4(void)
{
    M769SCOREWORK *work;

    if (lbl_1_bss_B38 != NULL) {
        work = lbl_1_bss_B38->data;
        if (work->state == 0) {
            work->state++;
        }
    }
}

/* Adds points to a player, capped at 99. */
void fn_1_DC48(s32 player, s32 points)
{
    M769SCOREWORK *work;
    M769SCORESLOT *slot;

    if (lbl_1_bss_B38 != NULL) {
        work = lbl_1_bss_B38->data;
        if (work->state != 0) {
            slot = &work->slot[player];
            points += slot->score;
            if (points > 99) {
                points = 99;
            }
            slot->score = points;
            slot->dirty = 1;
        }
    }
}

s32 fn_1_DCC4(s32 player)
{
    s32 score = 0;
    M769SCOREWORK *work;

    if (lbl_1_bss_B38 != NULL) {
        work = lbl_1_bss_B38->data;
        score = work->slot[player].score;
    }
    return score;
}

void fn_1_DD1C(s32 player, f32 *x, f32 *y)
{
    M769SCOREWORK *work;
    M769SCORESLOT *slot;

    if (lbl_1_bss_B38 != NULL) {
        work = lbl_1_bss_B38->data;
        slot = &work->slot[player];
        *x = slot->x;
        *y = slot->y;
    }
}

void fn_1_DD7C(s32 player, s32 val)
{
    M769SCOREWORK *work;
    M769SCOREEXT *ext;

    if (lbl_1_bss_B38 != NULL) {
        work = lbl_1_bss_B38->data;
        ext = &work->ext[player];
        ext->a = val;
    }
}

void fn_1_DDD0(s32 player, s32 val)
{
    M769SCOREWORK *work;
    M769SCOREEXT *ext;

    if (lbl_1_bss_B38 != NULL) {
        work = lbl_1_bss_B38->data;
        ext = &work->ext[player];
        ext->b = val;
    }
}

void fn_1_DE24(s32 player, s32 val)
{
    M769SCOREWORK *work;
    M769SCOREEXT *ext;

    if (lbl_1_bss_B38 != NULL) {
        work = lbl_1_bss_B38->data;
        ext = &work->ext[player];
        ext->c = val;
    }
}

void fn_1_DE78(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x12, 0, 0, -1, fn_1_DF04);
    lbl_1_bss_B40 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x4D8, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x4D8);
}

void fn_1_DF04(OMOBJ *obj)
{
    fn_1_DF40(obj);
    obj->objFunc = fn_1_E0F8;
}
#pragma dont_inline reset

void fn_1_9B1C(OMOBJ *obj, s32 motion)
{
    M769SCENE *scene = obj->data;
    M769SCENE *scene2 = scene;
    s32 model;
    s32 mot;
    M769MOTDESC *m;
    u32 attr;

    if (motion == -1) {
        scene2->motion = -1;
    } else if (scene2->motion != motion && motion < 5) {
        mot = obj->mtnId[motion];
        scene->unk23C = 0;
        scene2->unk13C = 0;
        if (mot == -1) {
            scene2->motion = -1;
        } else {
            model = *obj->mdlId;
            m = &scene->desc->motions[motion];
            attr = m->attr;
            scene2->attr = attr;
            if (scene2->motion < 0 || 0.0 == m->speed || fn_1_11F4(11) != 0) {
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


s32 fn_1_9C84(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;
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


void fn_1_9D18(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    M769SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    if (scene2->attr & 0x40000001) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            Hu3DModelAttrSet(model, 0x40000001);
            scene2->attr &= ~0x40000001;
        }
    }
    if (scene2->unk1A0 != 0) {
        if (fn_1_9C84(obj) != 0) {
            scene2->unk1A0 = 0;
        }
    }
}

s32 fn_1_A048(s32 cam, Vec *pos)
{
    Vec screen;

    Hu3D3Dto2D(pos, cam, &screen);
    if (screen.y < 0.0) {
        return 0;
    }
    if (screen.y > 480.0f) {
        return 0;
    }
    return 1;
}


s32 fn_1_A0C4(s32 cam, Vec *pos, f32 sy, f32 sz)
{
    static const Vec offsets[5] = {
        { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.4f, 0.0f }, { 0.0f, -0.4f, 0.0f }, { 0.0f, 1.0f, -1.0f },
        { 0.0f, -1.0f, -1.0f },
    };
    const Vec *off = offsets;
    Vec p;
    s32 n = 5;
    s32 i;

    for (i = 0; i < n; i++, off++) {
        p.x = pos->x;
        p.y = pos->y + off->y * sy;
        p.z = pos->z + off->z * sz;
        if (fn_1_A048(cam, &p) != 0) {
            return 1;
        }
    }
    return 0;
}


u32 fn_1_A1C8(u32 mask, Vec *pos, f32 sy, f32 sz)
{
    u32 bit = 1;
    s32 i;

    mask &= fn_1_2B30();
    for (i = 0; i < 16; i++, bit <<= 1) {
        if (bit & mask) {
            if (fn_1_A0C4(bit, pos, sy, sz) == 0) {
                mask &= ~bit;
            }
        }
    }
    return mask;
}


/* One segment of a wall path: the point at 0 (flag at 0xC != 0 if a next point follows) and its derived data. */
typedef struct M769PathSeg_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 next;
    /* 0x10 */ Vec mid; /* midpoint to the next point */
    /* 0x1C */ f32 dist; /* projection of (pos - mid) onto the segment normal */
    /* 0x20 */ f32 sinA;
    /* 0x24 */ f32 cosA;
    /* 0x28 */ f32 sinB;
    /* 0x2C */ f32 cosB;
} M769PATHSEG; /* size 0x30 */

/* Wall path body (view): the axis pair is chosen by `axis` (tables lbl_1_data_B40/10EC). */
typedef struct M769Path_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ s32 axis;
    /* 0x28 */ s32 ready; /* segments precomputed */
    /* 0x2C */ s32 loop;
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ M769PATHSEG *seg;
    /* 0x38 */ s32 count;
    /* 0x3C */ Vec contact; /* last contact point on the wall */
    /* 0x48 */ Vec push; /* total displacement applied to the body */
    /* 0x54 */ Vec surfVel; /* body velocity reflected into wall space */
} M769PATH;

s32 lbl_1_data_B40[3] = { 1, 0, 0 };
s32 lbl_1_data_B4C[3] = { 2, 2, 1 };

extern void fn_1_F888(M769PATH *path);

/* Pushes a body out of every segment of a wall path (a thick line of the body's radius). Records the push,
 * the contact point and the reflected velocity in the path; returns 1 if any segment was hit. */
s32 fn_1_F1D4(M769BODY *body, M769PATH *path)
{
    s32 ax1 = lbl_1_data_B40[path->axis];
    s32 ax2 = lbl_1_data_B4C[path->axis];
    s32 i;
    s32 hit;
    f32 *pos;
    f32 *oldPos;
    f32 *vel;
    f32 *surf;
    f32 *contact;
    M769PATHSEG *seg;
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
    Vec *pushp;
    Vec prev;
    Vec delta;
    hit = 0;

    if (path->ready == 0) {
        fn_1_F888(path);
        path->ready = 1;
    }
    pos = &body->pos->x;
    oldPos = &body->lastPos.x;
    prev = *body->pos;
    path->push.x = 0.0f;
    path->push.y = 0.0f;
    path->push.z = 0.0f;
    pushp = &path->push;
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
void fn_1_F888(M769PATH *path)
{
    s32 ax1 = lbl_1_data_B40[path->axis];
    s32 ax2 = lbl_1_data_B4C[path->axis];
    s32 done = 0;
    s32 wrapped = 0;
    M769PATHSEG *seg;
    M769PATHSEG *next;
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

/* Adds a body to the second slot table (ids 0x12c..0x135). Returns its id, or -1 if full. */
s32 fn_1_FBE4(M769BODY *body)
{
    OMOBJ *obj = lbl_1_bss_B40;
    M769BODY **list = obj->data;
    M769BODY **p = (M769BODY **)((u8 *)list + 0x4b0);
    s32 i;

    for (i = 0; i < 0xa; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i + 0x12c;
        }
    }
    return -1;
}

/* Removes the body with the given id from its slot table. */
void fn_1_FC5C(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_B40;
    M769BODY **list = obj->data;

    if (idx >= 0) {
        if (idx < 0x12c) {
            list[idx] = NULL;
        }
        idx -= 0x12c;
        if (idx < 0xa) {
            *(M769BODY **)((u8 *)list + idx * 4 + 0x4b0) = NULL;
        }
    }
}

/* Returns the body with the given id, or NULL. */
M769BODY *fn_1_FCC0(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_B40;
    M769BODY **list = obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 0x12c) {
        return list[idx];
    }
    idx -= 0x12c;
    if (idx < 0xa) {
        return *(M769BODY **)((u8 *)list + idx * 4 + 0x4b0);
    }
    return NULL;
}

/* Finds the body in the second slot table with the given type and id. */
M769BODY *fn_1_FD30(u32 type, s32 id)
{
    OMOBJ *obj;
    M769BODY **list;
    M769BODY *slot;
    M769BODY *body;
    s32 i;

    if (lbl_1_bss_B40 != NULL) {
        obj = lbl_1_bss_B40;
        list = obj->data;
        for (i = 0; i < 0xa; i++) {
            slot = *(M769BODY **)((u8 *)list + i * 4 + 0x4b0);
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

typedef void (*M769HITFUNC)(M769BODY *self, M769BODY *other);

/* Collision actor parameters (first 0x30 bytes of a ColMap actor, copied by ColMapActorParamSet). */
typedef struct M769ColParam_s {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 unk10[0xC];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ void (*hit)(struct M769ColActor_s *actor, struct M769ColBody_s *body);
    /* 0x28 */ struct M769ColBody_s *body;
    /* 0x2C */ s32 unk2C;
} M769COLPARAM; /* size 0x30 */

/* One contact record of a collision actor. */
typedef struct M769Hit_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ u16 mesh;
    /* 0x1E */ u8 unk1E[0x28 - 0x1E];
} M769HIT; /* size 0x28 */

typedef struct M769ColActor_s {
    /* 0x00 */ M769COLPARAM param;
    /* 0x30 */ u32 flags;
    /* 0x34 */ u8 unk34[0x50 - 0x34];
    /* 0x50 */ s16 hitIdx;
    /* 0x54 */ M769HIT hit[1];
} M769COLACTOR;

/* Collision body as seen by the body table: kind 0 is a dynamic body (an actor; overlays the work past M769BODY),
 * kind 0xC is a static collision mesh. Only the fields each kind uses are named. */
typedef struct M769ColBody_s {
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
    /* 0x68 */ M769COLPARAM param;
    /* 0x98 */ u8 unk98[0xB0 - 0x98];
    /* 0xB0 */ s32 hitObj;
    /* 0xB4 */ u8 unkB4[4];
    /* 0xB8 */ u16 hitMesh;
    /* 0xBC */ Vec hitA;
    /* 0xC8 */ Vec hitB;
    /* 0xD4 */ u32 hitFlags;
} M769COLBODY;

/* Body table object work (bss_B40): 0x12C dynamic slots (ids 0..0x12B) and 10 static mesh slots (ids 0x12C..0x135). */
typedef struct M769ColWork_s {
    M769COLBODY *dyn[0x12C];
    M769COLBODY *stat[0xA];
} M769COLWORK; /* size 0x4D8 */

/* Dynamic body with the contact fields at 0xB0: the object it stands on and a ground flag. */
typedef struct M769BodyExt_s {
    M769BODY body;
    s32 unk58;
    u8 unk5C[4];
    s32 colEnable; /* has a ColMap actor */
    s32 colId;
    u8 unk68[0xB0 - 0x68];
    void *hitObj; /* object stood on this frame */
    void *ground; /* hitObj of the previous frame */
} M769BODYEXT;

/* Wall body (view): obj at 0x14, mode at 0x24 (1 = conveyor), scale at 0x30, surface velocity at 0x54. */
typedef struct M769Wall_s {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ s32 obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 mode;
    /* 0x28 */ u8 unk28[0x30 - 0x28];
    /* 0x30 */ f32 scale;
    /* 0x34 */ u8 unk34[0x54 - 0x34];
    /* 0x54 */ Vec surfVel;
} M769WALL;

extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M769COLACTOR *ColMapActorGetSafe(s32 id);
extern void ColMapActorParamSet(M769COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);


/* Floating point classification (NaN and infinity checks of the position). */
#define M769_HI(x) (*(int *)&(x))
#define M769_FP_NAN 1
#define M769_FP_INF 2
#define M769_FP_ZERO 3
#define M769_FP_NORMAL 4
#define M769_FP_SUBNORMAL 5

inline s32 M769FpClassify(f32 value)
{
    switch (M769_HI(value) & 0x7F800000) {
    case 0x7F800000:
        if ((M769_HI(value) & 0x007FFFFF) != 0) {
            return M769_FP_NAN;
        }
        return M769_FP_INF;
    case 0:
        if ((M769_HI(value) & 0x007FFFFF) != 0) {
            return M769_FP_SUBNORMAL;
        }
        return M769_FP_ZERO;
    }
    return M769_FP_NORMAL;
}

#define M769_ISNAN(x) (M769FpClassify(x) == M769_FP_NAN)
#define M769_ISINF(x) (M769FpClassify(x) == M769_FP_INF)

static inline s32 M769PosInvalid(Vec *pos)
{
    return M769_ISNAN(pos->x) || M769_ISINF(pos->x) || M769_ISNAN(pos->y) || M769_ISINF(pos->y)
        || M769_ISNAN(pos->z) || M769_ISINF(pos->z);
}

typedef struct M769BodySlots_s {
    M769BODYEXT *dyn[0x12C];
    M769BODYEXT *stat[0xA];
} M769BODYSLOTS;

extern s32 fn_1_E914(M769BODY *a, M769BODY *b);
extern s32 fn_1_ED1C(M769BODY *body, struct M769Ring_s *ring);
extern s32 fn_1_EFFC(M769BODYEXT *ext, struct M769Wall_s *wall);

/* Body table update (object func of the body manager): ColMap ground check, body vs body and body vs ring/wall resolution, update callbacks. */
void fn_1_E0F8(OMOBJ *obj)
{
    M769BODYSLOTS *work;
    M769BODYEXT *first;
    M769BODYEXT *second;
    M769BODYEXT *hdr1;
    M769BODYEXT *ext;
    M769BODYEXT *hdr2;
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
                fn_1_E914(&first->body, &second->body);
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
                if (fn_1_ED1C(&first->body, (struct M769Ring_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 11:
                if (fn_1_EFFC(first, (struct M769Wall_s *)second) != 0) {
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
            if (M769PosInvalid(pos)) {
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

/* Collision hit callback: finds the static body whose mesh was hit and records the contact in the dynamic body. */
void fn_1_FA60(M769COLACTOR *actor, M769COLBODY *arg)
{
    M769COLBODY *body = arg;
    OMOBJ *obj;
    M769COLWORK *work;
    M769HIT *hit;
    M769COLBODY *st;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_B40;
        work = obj->data;
        hit = &actor->hit[actor->hitIdx];
        for (i = 0; i < 0xA; i++) {
            st = work->stat[i];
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


/* Registers a body in the first free dynamic slot. Returns its id, or -1 if full. */
s32 fn_1_FB6C(M769BODY *body)
{
    OMOBJ *obj = lbl_1_bss_B40;
    M769BODY **list = obj->data;
    M769BODY **p = list;
    s32 i;

    for (i = 0; i < 0x12C; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i;
        }
    }
    return -1;
}

/* Collision init pass: numbers the ColMap actors and static meshes, then wires each dynamic body to its actor. */
void fn_1_DF40(OMOBJ *obj)
{
    M769COLWORK *work = obj->data;
    s16 models[0xA];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M769COLACTOR *actor;
    M769COLPARAM *param;
    M769COLBODY *b;

    for (i = 0; i < 0x12C; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            b->colId = nDyn++;
        }
    }
    for (i = 0; i < 0xA; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            models[nStatic] = b->model;
            b->meshId = nStatic++;
        }
    }
    ColMapInit(models, nStatic, nDyn);
    for (i = 0; i < 0x12C; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            actor = ColMapActorGetSafe(b->colId);
            param = &b->param;
            param->unkC = actor->param.unkC;
            param->unk1C = actor->param.unk1C;
            param->unk20 = actor->param.unk20;
            param->hit = fn_1_FA60;
            param->body = b;
            ColMapActorParamSet(param, b->colId);
        }
    }
    for (i = 0; i < 0xA; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            ColMapMaskSet(b->meshId, b->mask);
        }
    }
}

/* Moves a body against a wall. When it touches, records the stood-on object or applies the conveyor surface velocity. */
s32 fn_1_EFFC(M769BODYEXT *ext, M769WALL *wall)
{
    s32 hit;
    f32 vy;
    Vec save;

    hit = fn_1_F1D4(&ext->body, (M769PATH *)wall);
    if (hit == 0 && ext->hitObj == NULL && wall->mode != 1) {
        vy = (ext->body.vel != NULL) ? ext->body.vel->y : 0.0;
        if (vy <= 0.0 && ext->ground != NULL) {
            save = *ext->body.pos;
            ext->body.pos->y -= 10.0;
            hit = fn_1_F1D4(&ext->body, (M769PATH *)wall);
            if (hit == 0) {
                *ext->body.pos = save;
            }
        }
    }
    if (hit != 0) {
        if (wall->mode != 1) {
            ext->hitObj = (void *)wall->obj;
        } else if (0.0 != wall->scale && ext->body.vel != NULL) {
            fn_1_5D88(ext->body.vel, &wall->surfVel, wall->scale, ext->body.vel);
        }
        if (ext->body.hit != NULL) {
            ((M769HITFUNC)ext->body.hit)(&ext->body, (M769BODY *)wall);
        }
    }
    return hit;
}

/* Pushes two bodies apart when their spheres overlap and calls both hit callbacks. */
s32 fn_1_E914(M769BODY *a, M769BODY *b)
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
            ((M769HITFUNC)a->hit)(a, b);
        }
        if (b->hit != NULL) {
            ((M769HITFUNC)b->hit)(b, a);
        }
        return 1;
    }
    return 0;
}

/* Circular boundary (kind 0xB body): center at 0x24, radius at 0x30, dir 0 keeps bodies outside, else inside. */
typedef struct M769Ring_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M769RING;

/* Keeps a body inside (dir != 0) or outside (dir == 0) of a ring by projecting it onto the ring edge. */
s32 fn_1_ED1C(M769BODY *body, M769RING *ring)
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
            ((M769HITFUNC)body->hit)(body, (M769BODY *)ring);
        }
        return 1;
    }
    return 0;
}

Vec lbl_1_data_AE0[4] = { { 72.0f, 60.0f, 0.0f }, { 216.66667f, 60.0f, 0.0f },
    { 361.33334f, 60.0f, 0.0f }, { 506.0f, 60.0f, 0.0f } };
Vec lbl_1_data_B10[4] = { { 72.0f, 336.0f, 0.0f }, { 216.0f, 336.0f, 0.0f },
    { 360.0f, 336.0f, 0.0f }, { 504.0f, 336.0f, 0.0f } };

/* Places the score box, digits and icon group of a slot at its x, y. */
#pragma dont_inline on
void fn_1_D87C(M769SCORESLOT *slot)
{
    f32 x = slot->x;
    f32 y = slot->y;

    MgScoreBoxPosSet(slot->box, x, y);
    MgScorePosSet(slot->digits, 37.0f + (39.0f + (-56.0f + x)), y);
    HuSprGrpPosSet(slot->grp, x, y);
}
#pragma dont_inline reset

/* Score manager init: per player score box, two digit counter and icon group, all hidden. */
void fn_1_D40C(OMOBJ *obj)
{
    M769SCORESLOT *slot;
    s32 i;
    s32 j;
    s32 grp;
    s32 box;
    MGSCORE *digits;
    M769SCOREWORK *work = obj->data;
    ANIMDATA *iconAnim;
    ANIMDATA *backAnim;

    iconAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x930007, 0x10000000, 2));
    backAnim = HuSprAnimRead(HuDataSelHeapReadNum(0xBA0019, 0x10000000, 2));
    for (i = 0; i < 4; i++) {
        slot = &work->slot[i];
        box = MgScoreBoxCreateChar(0x70, 0x30, GwPlayerConf[i].charNo);
        slot->box = box;
        MgScoreBoxCharColorSet(box, i);
        MgScoreBoxDispSet(box, 0);
        MgScoreBoxTPLvlSet(box, 0.0f);
        digits = MgScoreCreate(0xBA001A, -1, 1);
        slot->digits = digits;
        MgScoreDigitNumSet(digits, 2);
        MgScoreDispOff(digits);
        MgScoreColorSet(digits, 0xFF, 0xD8, 0x15);
        MgScorePriSet(digits, 10);
        slot->dirty = 0;
        slot->scale = 1.0f;
        slot->grp = grp = HuSprGrpCreate(2);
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
        slot->x = lbl_1_data_AE0[i].x;
        slot->y = lbl_1_data_AE0[i].y;
        fn_1_D87C(slot);
    }
}

/* Second HUD init: per player icon pair (banks 0/1 and 1/2 later picked by fn_1_DAEC) at lbl_1_data_B10. */
void fn_1_D930(OMOBJ *obj)
{
    M769SCOREEXT *ext;
    s32 i;
    s32 grp;
    s32 j;
    M769SCOREWORK *work = obj->data;
    ANIMDATA *anim;

    work->unk84 = 0;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x930026, 0x10000000, 2));
    for (i = 0; i < 4; i++) {
        ext = &work->ext[i];
        ext->a = 0;
        ext->b = 0;
        ext->c = 0;
        grp = HuSprGrpCreate(2);
        ext->grp = grp;
        HuSprGrpMemberSet(grp, 0, HuSprCreate(anim, 0x32, 0));
        HuSprPosSet(grp, 0, -24.0f, 0.0f);
        HuSprBankSet(grp, 0, 0);
        HuSprGrpMemberSet(grp, 1, HuSprCreate(anim, 0x32, 0));
        HuSprPosSet(grp, 1, 24.0f, 0.0f);
        HuSprBankSet(grp, 1, 2);
        for (j = 0; j < 2; j++) {
            HuSprAttrSet(grp, j, 1);
            HuSprAttrSet(grp, j, 4);
        }
        ext->x = lbl_1_data_B10[i].x;
        ext->y = lbl_1_data_B10[i].y;
        HuSprGrpPosSet(grp, ext->x, ext->y);
    }
}

/* Per frame update of the second HUD: shows or hides each player's icon pair and picks the banks. */
void fn_1_DAEC(OMOBJ *obj)
{
    M769SCOREEXT *ext;
    s32 i;
    s32 j;
    s32 grp;
    s32 bank;
    M769SCOREWORK *work = obj->data;

    for (i = 0; i < 4; i++) {
        ext = &work->ext[i];
        grp = ext->grp;
        if (ext->a != 0) {
            for (j = 0; j < 2; j++) {
                HuSprAttrReset(grp, j, 4);
            }
            bank = (ext->b != 0) ? 0 : 1;
            HuSprBankSet(grp, 0, bank);
            bank = (ext->c != 0) ? 2 : 3;
            HuSprBankSet(grp, 1, bank);
        } else {
            for (j = 0; j < 2; j++) {
                HuSprAttrSet(grp, j, 4);
            }
        }
    }
}

/* Score HUD update: state 1 shows every score box, state 2 animates the digits and applies the scores. */
void fn_1_D680(OMOBJ *obj)
{
    M769SCORESLOT *slot;
    s32 i;
    M769SCOREWORK *work = obj->data;
    MGSCORE *digits;
    s32 j;
    s32 box;
    s32 grp;

    switch (work->state) {
        case 0:
            break;
        case 1:
            for (i = 0; i < 4; i++) {
                slot = &work->slot[i];
                box = slot->box;
                MgScoreBoxDispSet(box, 1);
                MgScoreBoxTPLvlSet(box, 1.0f);
                digits = slot->digits;
                MgScoreDispOn(digits);
                grp = slot->grp;
                for (j = 0; j < 2; j++) {
                    HuSprAttrReset(grp, j, 4);
                }
            }
            work->state++;
        case 2:
            for (i = 0; i < 4; i++) {
                slot = &work->slot[i];
                switch (slot->dirty) {
                    case 0:
                        break;
                    case 1:
                        slot->dirty++;
                        slot->scale = 1.0f;
                    case 2:
                        if ((slot->scale += 0.2) < 1.8) {
                            break;
                        }
                        slot->dirty++;
                    case 3:
                        if ((slot->scale -= 0.1) > 1.0) {
                            break;
                        }
                        slot->dirty = 0;
                        slot->scale = 1.0f;
                        break;
                }
                digits = slot->digits;
                if (slot->score > 99) {
                    slot->score = 99;
                }
                MgScoreValueIntSet(digits, slot->score);
                MgScoreDigitScaleSet(digits, slot->scale, slot->scale);
            }
            break;
    }
}
/* Cuts the screen along the given x and y lines (each widened by lbl_1_data_B5C pixels) and sets the viewport mask of each resulting cell. */
void fn_1_10E3C(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    s32 xe[32];
    s32 ye[32];
    s32 i;
    s32 *px;
    s32 *py;
    s32 j;
    s32 k;
    s32 half;
    u16 bit;
    s32 rest;
    s32 cnt;

    half = lbl_1_data_B5C / 2;
    rest = lbl_1_data_B5C - half;
    px = xe;
    py = ye;

    *px++ = 0;
    for (i = 0; i < nx; i++) {
        *px++ = xs[i] - half;
        *px++ = rest + xs[i];
    }
    *px = 640;

    *py++ = 0;
    for (i = 0; i < ny; i++) {
        *py++ = ys[i] - half;
        *py++ = rest + ys[i];
    }
    *py = 480;

    bit = 1;
    cnt = 0;
    for (j = 0; j < ny + 1; j++) {
        for (k = 0; k < nx + 1; k++) {
            s32 y1, y0, x1, x0;
            x0 = xe[k * 2];
            x1 = xe[k * 2 + 1];
            y0 = ye[j * 2];
            y1 = ye[j * 2 + 1];

            fn_1_10278(bit, x0, x1, y0, y1);
            if (++cnt >= 16) {
                return;
            }
            bit <<= 1;
        }
    }
}

/* Hook data of the shadow model of lbl_1_bss_B30: the trackers drawn for it (first free slot). */
typedef struct M769TrkSlots_s {
    M769TRK *entries[2];
} M769TRKSLOTS;

/* Registers a tracker in the first free slot of the hook data of its racer's model. */
void fn_1_D260(M769TRK *trk)
{
    M769TRK **entry;
    s32 i;
    OMOBJ *obj;
    HU3D_MODEL *model;
    s32 modelId;
    M769TRKSLOTS *work;

    if (trk != NULL) {
        obj = lbl_1_bss_B30;
        modelId = obj->mdlId[trk->racerNo + 4];
        model = &Hu3DData[modelId];
        work = model->hookData;
        entry = work->entries;
        for (i = 0; i < 2; i++, entry++) {
            if (*entry == NULL) {
                *entry = trk;
                break;
            }
        }
    }
}

/* Collision callback of a pickup: flags the entity and disables its body. */
s32 fn_1_B1C0(M769BODY *self, M769BODY *other)
{
    OMOBJ *obj;
    M769SCENE *world;
    M769ENT *ent;

    obj = self->obj;
    world = obj->data;
    ent = world->ents;
    ent += self->id;
    ent->hit = 1;
    self->active &= ~1;
    return 1;
}


/* Object function of a hideable scene model: shown while flag 0 is set. */
void fn_1_A6C0(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    M769SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    if (fn_1_11F4(0) != 0) {
        Hu3DModelAttrSet(model, 1);
    } else {
        Hu3DModelAttrReset(model, 1);
    }
}

/* Init of that object: the model is drawn by camera 1 only. */
void fn_1_A660(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    M769SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    Hu3DModelCameraSet(model, 1);
    obj->objFunc = fn_1_A6C0;
}

/* Scene object shown only for some (kind, index) pairs; x0..z1 give the box a visible object must overlap. */
typedef struct M769VisEnt_s {
    /* 0x00 */ s32 kind;
    /* 0x04 */ s32 index;
    /* 0x08 */ f32 y0;
    /* 0x0C */ f32 y1;
    /* 0x10 */ f32 z0;
    /* 0x14 */ f32 z1;
} M769VISENT; /* size 0x18 */

M769VISENT lbl_1_data_808[] = {
    { 0, 0, 3750.0f, 2650.0f, -360.0f, -1550.0f },
    { 0, 1, 2830.0f, 1260.0f, 0.0f, -1520.0f },
    { 0, 2, 1900.0f, 210.0f, -260.0f, -1600.0f },
    { 0, 3, 520.0f, -700.0f, -200.0f, -1600.0f },
    { 0, 5, 4100.0f, 1500.0f, 300.0f, -1800.0f },
    { 0, 6, 2900.0f, 1500.0f, -100.0f, -1800.0f },
    { 0, 7, 2070.0f, 300.0f, -500.0f, -1300.0f },
    { 0, 8, 350.0f, -680.0f, -50.0f, -1260.0f },
    { 3, 0, 2800.0f, 1800.0f, 840.0f, -300.0f },
    { 3, 1, 1920.0f, 840.0f, 1780.0f, 720.0f },
    { 3, 2, 930.0f, -80.0f, 2700.0f, 1680.0f },
    { 3, 3, 40.0f, -680.0f, 3500.0f, 2590.0f },
    { 4, 0, 2800.0f, 1800.0f, 840.0f, -300.0f },
    { 4, 1, 1920.0f, 840.0f, 1780.0f, 720.0f },
    { 4, 2, 930.0f, -80.0f, 2700.0f, 1680.0f },
    { 4, 3, 40.0f, -680.0f, 3500.0f, 2590.0f },
    { -1, 0, 0.0f, 0.0f, 0.0f, 0.0f },
};
M769VISENT lbl_1_data_9A0[] = {
    { 0, 4, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0, 5, 0.0f, 0.0f, 0.0f, 0.0f },
    { 0, 6, 0.0f, 0.0f, 0.0f, 0.0f },
    { -1, 0, 0.0f, 0.0f, 0.0f, 0.0f },
};

/* Init of a scene object that is hidden by default: loads its model state and starts the update. */
void fn_1_9FA4(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    M769SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    if (scene->desc->kind == 0 && scene->index == 0) {
        fn_1_1A4C(model, NULL, 1);
    }
    Hu3DModelAttrSet(model, 0x4000);
    Hu3DModelCameraSet(model, 1);
    Hu3DModelAttrSet(model, 1);
    obj->objFunc = fn_1_A308;
}

/* Update of that object: flag 0 set means the scene is in the intro; otherwise it steps through phases and
 * shows the model to the cameras that see the box of its table entry. */
void fn_1_A308(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    M769SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    M769VISENT *ent;
    Vec pos;
    f32 sy;
    f32 sz;
    u32 mask;

    if (fn_1_11F4(0) == 0) {
        for (ent = lbl_1_data_9A0; ent->kind >= 0; ent++) {
            if (scene->desc->kind == ent->kind && scene->index == ent->index) {
                Hu3DModelCameraSet(model, 1);
                Hu3DModelAttrReset(model, 1);
                return;
            }
        }
        Hu3DModelAttrSet(model, 1);
        return;
    }
    Hu3DModelAttrReset(model, 1);
    switch (scene->phase) {
        case 0:
            scene->phase++;
        case 1:
            if (fn_1_11F4(3) != 0) {
                Hu3DModelCameraSet(model, 0xFFFF);
                scene->phase++;
            } else {
                break;
            }
        case 2:
            if (fn_1_11F4(10) != 0) {
                Hu3DModelCameraSet(model, 1);
                scene->phase++;
            } else {
                for (ent = lbl_1_data_808; ent->kind >= 0; ent++) {
                    if (scene->desc->kind == ent->kind && scene->index == ent->index) {
                        pos.x = 0.0f;
                        pos.y = (ent->y0 + ent->y1) / 2.0f;
                        pos.z = (ent->z0 + ent->z1) / 2.0f;
                        sy = (ent->y0 - ent->y1) / 2.0f;
                        sz = (ent->z0 - ent->z1) / 2.0f;
                        mask = fn_1_A1C8(0xFFFF, &pos, sy, sz);
                        Hu3DModelCameraSet(model, (u16)mask);
                        break;
                    }
                }
            }
            break;
    }
}

/* Spawns a pickup of `kind` at pos for player `owner`: takes the first idle entity of that kind. */


/* Registers a racer in the first free slot of the racer table and puts it at its start position. */
void fn_1_76A0(M769RACER *racer)
{
    s32 j;
    s32 slot;

    for (j = 0; j < 4; j++) {
        if (lbl_1_bss_364[j] == NULL) {
            lbl_1_bss_364[j] = racer;
            slot = racer->slot;
            racer->pos = lbl_1_data_1D0[slot];
            racer->body.lastPos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_200[slot];
            racer->unk188 = 0.0f;
            racer->unk1C4 = 0.0f;
            racer->unk1C8 = 0.0f;
            break;
        }
    }
}

/* Samples the object's motion at 4 times and stores the positions of the 13 tracked joints (lbl_1_bss_8DC) of each
 * sample in lbl_1_bss_3C8 (y raised by 25), clearing lbl_1_bss_638. Then resets the motion to time 0. */
void fn_1_B214(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    f32 maxTime;
    f32 t;
    HSF_OBJECT *joint;
    s32 model = *obj->mdlId;
    Vec *dst;
    s32 i;
    s32 j;

    Hu3DModelAttrReset(model, 0x40000002);
    Hu3DMotionSpeedSet(model, 0.0f);
    maxTime = Hu3DMotionMaxTimeGet(model);
    for (i = 0; i < 4; i++) {
        t = 0.4 + 0.29999999999999993 * ((f32)i / 3.0f);
        Hu3DMotionTimeSet(model, maxTime * t);
        Hu3DMotionCalc(model);
        for (j = 0; j < 13; j++) {
            lbl_1_bss_638[j][i] = -1;
            joint = lbl_1_bss_8DC[j];
            if (joint != NULL) {
                dst = &lbl_1_bss_3C8[j][i];
                dst->x = joint->mesh.curr.pos.x;
                dst->y = 25.0 + joint->mesh.curr.pos.y;
                dst->z = joint->mesh.curr.pos.z;
            }
        }
    }
    Hu3DModelAttrSet(model, 0x40000002);
    Hu3DMotionTimeSet(model, 0.0f);
}

/* Particle hook of the dust effect: each live particle grows, spins and fades, and dies when its alpha wraps. */
void fn_1_CBD0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    HU3D_PARTICLE_DATA *entry = particle->data;
    s32 index;

    for (index = 0; index < particle->maxCnt; index++, entry++) {
        switch (entry->time) {
            case 0:
                entry->time++;
                entry->scale = (f32)(30.0 + 5.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF)));
                entry->zRot = 0.0f;
                entry->color.a = 0x78;
            case 1:
                entry->scale += 4.0;
                entry->zRot += 0.008726646192371845;
                entry->color.a -= 8;
                if (entry->scale <= 0.0f || entry->color.a > 0xF0) {
                    entry->time = -1;
                    entry->scale = 0.0f;
                } else {
                    PSVECAdd(&entry->pos, &entry->accel, &entry->pos);
                }
                break;
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
    PPCSync();
}

/* Creates the per player dust particle models (4, camera mask of the player, layer 5). */
void fn_1_CA84(OMOBJ *obj)
{
    s32 i;
    s32 model;
    ANIMDATA *anim;
    M769PtclSet *set;
    M769Ptcl *p;
    s32 j;
    u32 camMask;

    for (i = 0; i < 4; i++) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0x930025, 0x10000000, 2));
        model = Hu3DParticleCreate(anim, 0x80);
        obj->mdlId[i] = model;
        set = Hu3DData[model].hookData;
        Hu3DParticleColSet(model, 0xEF, 0xED, 0xE9);
        Hu3DParticleBlendModeSet(model, 0);
        Hu3DParticleHookSet(model, fn_1_CBD0);
        camMask = fn_1_1244(i);
        Hu3DModelCameraSet(model, camMask);
        Hu3DModelLayerSet(model, 5);
        Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
        p = set->data;
        for (j = 0; j < set->count; j++, p++) {
            p->state = -1;
            p->scale = 0.0f;
        }
    }
}

/* Draws every tracker disc registered for the model (a fan of 16 triangles on the floor, translucent). */
void fn_1_CE38(HU3D_MODEL *model, Mtx *view)
{
    M769TRK *trk;
    s32 i;
    s32 j;
    M769TRK **trks = model->hookData;
    f32 angle;
    f32 radius;
    f32 x;
    f32 z;
    Mtx matrix;
    Vec position;

    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_GREATER, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetZCompLoc(1);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 0xFF);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    for (i = 0; i < 2; i++) {
        trk = trks[i];
        if (trk != NULL && trk->state != 0) {
            radius = trk->radius;
            PSVECAdd(trk->pos, trk->data, &position);
            PSMTXRotRad(matrix, 'x', 0.017453292f * trk->angle);
            PSMTXTransApply(matrix, matrix, position.x, position.y, position.z);
            PSMTXConcat(*view, matrix, matrix);
            GXLoadPosMtxImm(matrix, GX_PNMTX0);
            GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 18);
            GXPosition3f32(0.0f, 0.0f, 0.0f);
            GXColor1u32(0xA0);
            for (j = 0, angle = 0.0f; j < 16; j++, angle += 22.5) {
                z = radius * cos(3.141592653589793 * angle / 180.0);
                x = radius * sin(3.141592653589793 * angle / 180.0);
                GXPosition3f32(x, 0.0f, z);
                GXColor1u32(0x10);
            }
            GXPosition3f32(0.0f, 0.0f, radius);
            GXColor1u32(0x10);
            GXEnd();
        }
    }
}

/* Creates the 4 tracker disc models (hook models, camera mask of the player, layer 2); the trackers they draw are
 * registered later by fn_1_D260. */
void fn_1_CD78(OMOBJ *obj)
{
    s32 i;
    s32 modelId;
    HU3D_MODEL *model;
    M769TRKSLOTS *work;

    for (i = 0; i < 4; i++) {
        modelId = Hu3DHookFuncCreate(fn_1_CE38);
        obj->mdlId[i + 4] = modelId;
        Hu3DModelCameraSet(modelId, fn_1_1244(i));
        Hu3DModelLayerSet(modelId, 2);
        model = &Hu3DData[modelId];
        work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(*work), HU_MEMNUM_OVL);
        model->hookData = work;
        memset(work, 0, sizeof(*work));
    }
}

/* Racer view update: syncs the model, shows it to camera 1 when flag 10 is set, hides the shadow while the tracker
 * is active, and publishes the position in lbl_1_bss_0. */
void fn_1_8980(OMOBJ *obj)
{
    M769RACER *racer = obj->data;
    M769RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    Vec pos;

    fn_1_953C(racer2, model);
    if (fn_1_11F4(10) != 0) {
        Hu3DModelCameraSet(model, 1);
    }
    if (racer2->trk.state != 0) {
        Hu3DModelShadowDispOff(model);
    } else {
        Hu3DModelShadowDispOn(model);
    }
    pos = racer2->pos;
    fn_1_16A8(racer2->racerNo, &pos);
}

/* Applies the racer's position, wrapped heading and scale (0.5 while flag 0 is set) to its model. */
void fn_1_953C(M769RACER *racer, s32 model)
{
    f32 scale;
    f32 ang;
    f32 ang2;
    f32 ang3;
    Vec pos;
    Vec rot;

    if (fn_1_11F4(0) != 0) {
        scale = 0.5f;
    } else {
        scale = 1.0f;
    }
    ang = racer->rot.y;
    ang2 = fmod(ang, 360.0);
    ang3 = ang2;
    racer->rot.y = ang3;
    if (racer->rot.y < 0.0) {
        racer->rot.y += 360.0;
    }
    pos = racer->pos;
    pos.x += racer->unk1C4;
    rot = racer->rot;
    rot.y += racer->unk1C8;
    Hu3DModelPosSetV(model, &pos);
    Hu3DModelRotSetV(model, &rot);
    Hu3DModelScaleSet(model, scale, scale, scale);
    racer->unk13C++;
}


/* Camera motion keyframe `idx` (0 to 12) reached: copies its point, advances the cutscene stage (bss_920) and
 * returns the camera motion end flag. */
s32 fn_1_C820(s32 idx, Vec *out)
{
    if (idx < 13) {
        if (out != NULL) {
            *out = lbl_1_bss_840[idx];
        }
        if (idx >= 7) {
            lbl_1_bss_910 = 1;
        }
        if (lbl_1_bss_920 < 1 && idx >= 1) {
            lbl_1_bss_920 = 1;
        }
        if (lbl_1_bss_920 < 2 && idx >= 3) {
            lbl_1_bss_920 = 2;
        }
        if (lbl_1_bss_920 < 3 && idx >= 7) {
            lbl_1_bss_920 = 3;
        }
    }
    return lbl_1_bss_91C;
}

/* Copies the two points of keyframe `idx` (either output may be NULL). */
void fn_1_C928(s32 idx, Vec *a, Vec *b)
{
    if (a != NULL) {
        *a = lbl_1_bss_7A4[idx];
    }
    if (b != NULL) {
        *b = lbl_1_bss_708[idx];
    }
}


/* COM steering: alternates between waiting a random time and picking a random side (90 or 270) to steer to. */
void fn_1_92B0(M769RACER *racer)
{
    switch (racer->comState) {
        case 0:
            racer->comState++;
            racer->comWait = (s32)(30.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))) + 0x14;
        case 1:
            if (--racer->comWait > 0) {
                break;
            }
            racer->comState++;
            racer->comWait = (s32)(30.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))) + 0xA;
            if ((s32)(2.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))) == 0) {
                racer->comDir = 270.0f;
            } else {
                racer->comDir = 90.0f;
            }
        case 2:
            racer->speed = 0.8f;
            racer->dir = racer->comDir;
            if (--racer->comWait > 0) {
                break;
            }
            racer->comState--;
            racer->comWait = (s32)(30.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))) + 0x14;
            break;
    }
}


/* Saved fov of each of the 16 cameras (restored by fn_1_FEFC). */
f32 lbl_1_data_B64[16] = { 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f, 45.0f,
    45.0f, 45.0f, 45.0f, 45.0f };

/* Saves the fov of the cameras of mask, then hides and kills them. */
void fn_1_FDD8(u16 mask)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov > 0.0f) {
                lbl_1_data_B64[i] = fov;
            }
        }
        i++;
        bit <<= 1;
    }
    Hu3DCameraViewportSet(mask, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, 0, 0, 0, 0);
    Hu3DCameraKill(mask);
}

/* Restores the saved fov of the cameras of mask (when they have none) and sets their aspect. */
void fn_1_FEFC(u16 mask, f32 aspect)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov <= 0.0f) {
                fov = lbl_1_data_B64[i];
            }
            Hu3DCameraPerspectiveSet(bit, fov, near, far, aspect);
        }
        i++;
        bit <<= 1;
    }
}

/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */
f32 fn_1_FFC8(f32 y0, f32 y1, f32 *a, f32 *b)
{
    f32 h = y1 - y0;
    f32 w = *b - *a;

    if (480.0f * h > 640.0f * w) {
        w = (480.0f * h) / 640.0f - w;
        *a = *a - w / 2;
        *b = *b + w / 2;
        return lbl_1_data_B60;
    }
    return fn_1_10BC8(h, w);
}

/* Moves the span a..b inside m..(total - m): pushes it back by the largest overshoot at either end. */
void fn_1_100DC(f32 *a, f32 *b, f32 total, f32 m)
{
    f32 lo = *a;
    f32 hi = *b;
    f32 margin = m;
    f32 limit = total - m;
    f32 under = (lo < margin) ? margin - lo : 0.0f;
    f32 over = (hi > limit) ? hi - limit : 0.0f;
    f32 shift = (under > over) ? under : over;

    lo = ((lo < margin) ? margin : ((lo > limit) ? limit : lo)) - shift;
    hi = shift + ((hi < margin) ? margin : ((hi > limit) ? limit : hi));
    *a = lo;
    *b = hi;
}

/* Sets viewport and scissor of the cameras in mask to the box x0..x1, y0..y1 (640x480 screen).
 * An empty or off-screen box hides the cameras instead. Flags data_B58 / bss_B48 select the margin fit
 * and the 4:3 aspect fit. */
void fn_1_10278(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1)
{
    f32 wf;
    f32 hf;
    f32 aspect;
    f32 x0f;
    f32 x1f;
    f32 y0f;
    f32 y1f;

    if (x1 <= x0 || y1 <= y0 || x1 <= 0 || y1 <= 0 || x0 >= 640 || y0 >= 480) {
        fn_1_FDD8(mask);
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > 640) {
        x1 = 640;
    }
    if (y1 > 480) {
        y1 = 480;
    }
    wf = x1 - x0;
    hf = y1 - y0;
    x0f = x0;
    x1f = x1;
    y0f = y0;
    y1f = y1;
    aspect = lbl_1_data_B60;
    if ((lbl_1_data_B58 & mask) != 0) {
        fn_1_100DC(&x0f, &x1f, 640.0f, 17.777779f);
        fn_1_100DC(&y0f, &y1f, 480.0f, 40.0f);
    }
    if ((lbl_1_bss_B48 & mask) != 0) {
        aspect = fn_1_FFC8(x0f, x1f, &y0f, &y1f);
    }
    Hu3DCameraViewportSet(mask, x0f, y0f, x1f - x0f, y1f - y0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, x0, y0, (u32)wf, (u32)hf);
    fn_1_FEFC(mask, aspect);
}

/* Pickup placement. Marks the grid cells of lbl_1_bss_638 that must stay empty (-2), then fills cells with
 * pickups for every player: first a random walk over the rows (3 steps, cell 10 gets kind 1), then random cells
 * of the rows 1 to 12 until 27 are used. Kind 2 is the plain marker (no collision body). */
void fn_1_B3E0(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    s32 n;
    s32 row;
    s32 col;
    s32 count;
    s32 bonusAt;
    s32 total;
    s32 kind;
    s32 owner;

    for (col = 0; col < 4; col++) {
        lbl_1_bss_638[0][col] = -2;
    }
    for (row = 7; row < 13; row++) {
        lbl_1_bss_638[row][3] = -2;
    }
    row = 0;
    count = 0;
    bonusAt = 10;
    for (n = 1; n < 4; n++) {
        row = fn_1_C994(row, (s32)(2.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))));
        for (col = 0; col < 4; col++) {
            if (lbl_1_bss_638[row][col] == -1) {
                kind = (count == bonusAt) ? 1 : 0;
                for (owner = 0; owner < 4; owner++) {
                    fn_1_A894(kind, owner, &lbl_1_bss_3C8[row][col]);
                    lbl_1_bss_638[row][col] = kind;
                    if (row == 4) {
                        lbl_1_bss_638[5][col] = -2;
                    }
                    if (row == 5) {
                        lbl_1_bss_638[4][col] = -2;
                    }
                }
                count++;
            }
        }
    }
    kind = 0;
    total = 0x20;
    total -= 5;
    count--;
    while (count < total) {
        row = (s32)(12.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))) + 1;
        col = (s32)(4.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF)));
        if (lbl_1_bss_638[row][col] == -1) {
            for (owner = 0; owner < 4; owner++) {
                fn_1_A894(kind, owner, &lbl_1_bss_3C8[row][col]);
                lbl_1_bss_638[row][col] = kind;
                if (row == 4) {
                    lbl_1_bss_638[5][col] = -2;
                }
                if (row == 5) {
                    lbl_1_bss_638[4][col] = -2;
                }
            }
            count++;
        }
    }
}

/* Intro cutscene driver of the scene (phase 0x250): follows the camera motion model, tracks joint 0 and the
 * motion end, and speeds up with the keyframe stage (lbl_1_bss_920). */
void fn_1_BCA4(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    Vec *dst;
    s32 model = *obj->mdlId;
    f32 speed;
    HSF_OBJECT *joint;
    s32 i;

    lbl_1_bss_914 = lbl_1_bss_910;
    switch (scene->phase) {
        case 0:
            scene->phase++;
            Hu3DModelAttrSet(model, 0x40000002);
            Hu3DMotionTimeSet(model, 0.0f);
        case 1:
            if (fn_1_11F4(1) == 0) {
                break;
            }
            Hu3DModelAttrReset(model, 0x40000002);
            scene->phase++;
        case 2:
            speed = 4.0f;
            Hu3DMotionSpeedSet(model, speed);
            joint = lbl_1_bss_8DC[0];
            if (joint != NULL) {
                dst = &lbl_1_bss_840[0];
                dst->x = joint->mesh.curr.pos.x;
                dst->y = joint->mesh.curr.pos.y;
                dst->z = joint->mesh.curr.pos.z;
            }
            if (Hu3DMotionEndCheck(model)) {
                lbl_1_bss_91C = 1;
            }
            if (fn_1_11F4(2) == 0) {
                break;
            }
            Hu3DModelAttrSet(model, 0x40000002);
            Hu3DMotionTimeSet(model, 0.0f);
            lbl_1_bss_91C = 0;
            scene->phase++;
        case 3:
            if (MgSeqModeGet() != 5) {
                break;
            }
            scene->phase++;
            Hu3DModelAttrReset(model, 0x40000002);
        case 4:
            speed = lbl_1_data_A40[lbl_1_bss_920];
            Hu3DMotionSpeedSet(model, speed);
            for (i = 0; i < 13; i++) {
                joint = lbl_1_bss_8DC[i];
                if (joint != NULL) {
                    dst = &lbl_1_bss_840[i];
                dst->x = joint->mesh.curr.pos.x;
                    dst->y = joint->mesh.curr.pos.y;
                    dst->z = joint->mesh.curr.pos.z;
                }
            }
            speed = lbl_1_data_A40[lbl_1_bss_920];
            if (speed <= 0.0) {
                lbl_1_bss_918 = 0.0f;
            } else {
                lbl_1_bss_918 = (Hu3DMotionMaxTimeGet(model) - Hu3DMotionTimeGet(model)) / speed;
            }
            if (Hu3DMotionEndCheck(model)) {
                lbl_1_bss_91C = 1;
                if (lbl_1_bss_914 != 0) {
                    scene->phase++;
                } else {
                    Hu3DMotionTimeSet(model, 0.0f);
                }
            } else {
                lbl_1_bss_91C = 0;
            }
            break;
    }
}

/* Init of the camera motion object: samples the joint positions (start, end, fixed time samples), then runs B3E0. */
void fn_1_B90C(OMOBJ *obj)
{
    M769SCENE *scene = obj->data;
    s32 model = *obj->mdlId;
    s32 i;
    HSF_OBJECT *joint;
    Vec *dst;
    char name[8];

    lbl_1_bss_920 = 0;
    lbl_1_bss_91C = 0;
    lbl_1_bss_918 = 3600.0f;
    lbl_1_bss_914 = 0;
    lbl_1_bss_910 = 0;
    for (i = 0; i < 13; i++) {
        sprintf(name, lbl_1_data_A54, i + 0x41);
        joint = Hu3DModelObjPtrGet(model, name);
        lbl_1_bss_8DC[i] = joint;
        if (joint != NULL) {
            dst = &lbl_1_bss_840[i];
            dst->x = joint->mesh.curr.pos.x;
            dst->y = joint->mesh.curr.pos.y;
            dst->z = joint->mesh.curr.pos.z;
            lbl_1_bss_7A4[i] = *dst;
        }
    }
    Hu3DModelAttrReset(model, 0x40000002);
    Hu3DMotionTimeSet(model, Hu3DMotionMaxTimeGet(model));
    Hu3DMotionCalc(model);
    for (i = 0; i < 13; i++) {
        joint = lbl_1_bss_8DC[i];
        if (joint != NULL) {
            dst = &lbl_1_bss_708[i];
            dst->x = joint->mesh.curr.pos.x;
            dst->y = joint->mesh.curr.pos.y;
            dst->z = joint->mesh.curr.pos.z;
        }
    }
    Hu3DModelAttrSet(model, 0x40000002);
    Hu3DMotionTimeSet(model, 0.0f);
    fn_1_B214(obj);
    fn_1_B3E0(obj);
    obj->objFunc = fn_1_BCA4;
}
