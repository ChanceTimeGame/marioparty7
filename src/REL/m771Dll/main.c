#include "dolphin.h"
#include "game/hsfex.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/gamemes.h"
#include "game/mgscore.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/sprite.h"

/*
 * m774: single-player race. The human player (racer 0) races one CPU racer along +Z.
 * The first racer whose Z reaches 10450 wins (fn_1_798). The result is lbl_1_bss_54[racer]
 * (-1 = no win, else the racer's value from lbl_1_bss_34). If racer 0 won, fn_1_9B0 adds 10
 * to GwPlayer[0].unk32 unless flag 0x10010 is set. MgSeqWinSet is never used.
 */

extern void *memset(void *dst, int val, u32 n);
extern u32 frand(void);
extern void Hu3DLayerHookSet(s16 layer, void (*func)(s16 layer));
extern void fn_1_4FD8(void);
extern void Hu3DFogSet(f32 start, f32 end, u8 r, u8 g, u8 b);
extern void Hu3DModelKill(s16 model);
extern void omOutViewMulti(OMOBJ *obj);
extern void omCameraViewSetMulti(s16 mask, OMCAMERAVIEW *view);
extern void CharModelKill(s16 charNo);
extern void WipeColorSet(u8 r, u8 g, u8 b);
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

/* One entry of the fog table passed to fn_1_1630, terminated by layer == -1. */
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

/* Light color followed by a fog table (see fn_1_1630). */
typedef struct M774Setup_s {
    /* 0x00 */ GXColor color;
    /* 0x04 */ M774FOG fog;
    /* 0x1C */ s32 end;
    /* 0x20 */ s32 pad[5];
} M774SETUP; /* size 0x34 */

/* Collision body registered with fn_1_113E0; first member of every actor work. */
typedef struct M774Body_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind; /* 0 dynamic body, 0xA ring, 0xB wall */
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

/* Collision actor parameters (first 0x30 bytes of a ColMap actor, copied by ColMapActorParamSet). */
struct M774ColActor_s;
struct M774ColBody_s;
typedef struct M774ColParam_s {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 unk4;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ void (*hit)(struct M774ColActor_s *actor, struct M774ColBody_s *body);
    /* 0x28 */ struct M774ColBody_s *body;
    /* 0x2C */ s32 unk2C;
} M774COLPARAM; /* size 0x30 */

/* Per character tuning entry (table lbl_1_data_2F4, terminated by charNo < 0). */
typedef struct M771Tune_s {
    s32 charNo;
    s32 value;
} M771TUNE;

/* Per character tuning, copied from lbl_1_data_168..., 0x54 bytes. */
typedef struct M771Params_s {
    /* 0x00 */ f32 unk0[5];
    /* 0x14 */ s32 motIdle;
    /* 0x18 */ s32 unk18[4];
    /* 0x28 */ s32 motWalk;
    /* 0x2C */ s32 motRun;
    /* 0x30 */ f32 speedWalk;
    /* 0x34 */ s32 motFast;
    /* 0x38 */ f32 speedFast;
    /* 0x3C */ s32 unk3C[3];
    /* 0x48 */ s32 motWin;
    /* 0x4C */ s32 motLose;
    /* 0x50 */ s32 unk50;
} M771PARAMS;

/* Player work (one per player), shares its first 0x58 bytes with the collision body. */
typedef struct M771Racer_s {
    /* 0x000 */ M774BODY body;
    /* 0x058 */ u8 unk58[4];
    /* 0x05C */ s32 bodyRacerNo;
    /* 0x060 */ s32 colEnable;
    /* 0x064 */ s32 unk64;
    /* 0x068 */ s32 colId;
    /* 0x06C */ M774COLPARAM param;
    /* 0x09C */ u8 unk9C[0xB4 - 0x9C];
    /* 0x0B4 */ void *hitObj;
    /* 0x0B8 */ void *ground;
    /* 0x0BC */ u8 unkBC[0xF4 - 0xBC];
    /* 0x0F4 */ s32 racerNo;
    /* 0x0F8 */ s32 side;
    /* 0x0FC */ s32 slot;
    /* 0x100 */ s32 active;
    /* 0x104 */ s32 camMask;
    /* 0x108 */ Vec pos;
    /* 0x114 */ Vec vel;
    /* 0x120 */ Vec rot;
    /* 0x12C */ u32 padDown;
    /* 0x130 */ u32 padBtn;
    /* 0x134 */ f32 dir;
    /* 0x138 */ f32 speed;
    /* 0x13C */ s32 motion;
    /* 0x140 */ s32 unk13C;
    /* 0x144 */ s32 reqMotion;
    /* 0x148 */ f32 reqSpeed;
    /* 0x14C */ s32 step;
    /* 0x150 */ s32 timer;
    /* 0x154 */ u8 unk154[0x194 - 0x154];
    /* 0x194 */ s32 iscom;
    /* 0x198 */ s32 cpuDif;
    /* 0x19C */ s32 comState;
    /* 0x1A0 */ s32 aiTimer; /* frames left in the current COM phase */
    /* 0x1A4 */ f32 aiAngle; /* wanted heading */
    /* 0x1A8 */ f32 aiSpeed; /* wanted speed */
    /* 0x1AC */ f32 curAngle; /* smoothed heading */
    /* 0x1B0 */ f32 curSpeed; /* smoothed speed */
    /* 0x1B4 */ f32 range; /* distance from the centre where COM turns back */
    /* 0x1B8 */ f32 jitter; /* random aim offset */
    /* 0x1BC */ f32 turnRate; /* heading blend towards the target */
    /* 0x1C0 */ s32 busy;
    /* 0x1C4 */ u8 unk1C4[4];
    /* 0x1C8 */ s32 alive;
    /* 0x1CC */ s32 landed;
    /* 0x1D0 */ s32 unk1D0;
    /* 0x1D4 */ s32 jumping;
    /* 0x1D8 */ u8 unk1D8[4];
    /* 0x1DC */ s32 motionEnd;
    /* 0x1E0 */ u32 attr;
    /* 0x1E4 */ u8 unk1E4[4];
    /* 0x1E8 */ f32 unk1E8f;
    /* 0x1EC */ f32 unk1EC;
    /* 0x1F0 */ f32 unk1F0;
    /* 0x1F4 */ s32 timerA;
    /* 0x1F8 */ s32 timerB;
    /* 0x1FC */ M771PARAMS params;
    /* 0x250 */ s32 playerNo;
    /* 0x254 */ s32 charNo;
    /* 0x258 */ s32 state;
    /* 0x25C */ s32 unk1E8[2];
    /* 0x264 */ s32 flag1F0;
} M771RACER; /* size 0x268 */
#define M774RACER M771RACER

/* Collision body of a world entry (0xF4 bytes, initialised from lbl_1_rodata_440). */
typedef struct M771EntBody_s {
    /* 0x00 */ M774BODY body;
    /* 0x58 */ u8 unk58[0xF4 - 0x58];
} M771ENTBODY;

/* Entry of the object table owned by the world object (bss_390), 0x158 bytes, 0x34 entries. */
typedef struct M771Ent_s {
    /* 0x000 */ s32 kind;
    /* 0x004 */ s32 active;
    /* 0x008 */ s32 count;
    /* 0x00C */ s32 count2;
    /* 0x010 */ f32 t; /* flight progress 0..1 */
    /* 0x014 */ s32 owner;
    /* 0x018 */ s32 visible;
    /* 0x01C */ s32 hit;
    /* 0x020 */ Vec pos;
    /* 0x02C */ Vec rot;
    /* 0x038 */ f32 scale;
    /* 0x03C */ Vec vel;
    /* 0x048 */ Vec startPos;
    /* 0x054 */ Vec endPos;
    /* 0x060 */ s32 model;
    /* 0x064 */ M771ENTBODY body;
} M771ENT;

/* World object work (bss_390 data). */
typedef struct M771World_s {
    /* 0x000 */ u8 unk0[0x324];
    /* 0x324 */ M771ENT *ents;
    /* 0x328 */ u8 unk328[4];
    /* 0x32C */ s32 flag32C;
} M771WORLD;

typedef struct M771PropHead_s {
    s32 w[12];
} M771PROPHEAD;

/* Collision prop (bss_3A8), 0xF4 bytes; the first 0x30 bytes start as a body descriptor. */
typedef struct M771Prop_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ s32 unk18[4];
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 model;
    /* 0x30 */ u8 unk30[0xF4 - 0x30];
} M771PROP;

/* Score HUD of one player, 0x1C bytes. */
typedef struct M771Hud_s {
    /* 0x00 */ s32 score;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ s16 box;
    /* 0x0E */ s16 grp;
    /* 0x10 */ MGSCORE *digits;
    /* 0x14 */ s32 anim;
    /* 0x18 */ f32 scale;
} M771HUD;

/* HUD manager work (bss_6A8), 0x74 bytes. */
typedef struct M771HudWork_s {
    /* 0x00 */ s32 state;
    /* 0x04 */ M771HUD hud[4];
} M771HUDWORK;

/* One motion record of a scene object description. */
typedef struct M774Mot_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M774MOT; /* size 0xC */

/* Scene object description (table lbl_1_data_42C, terminated by count == -1). */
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

/* Scene object work, 0x340 bytes (same allocation size as the player work). */
typedef struct M771Scene_s {
    /* 0x000 */ M774BODY body;
    /* 0x058 */ u8 unk58[4];
    /* 0x05C */ s32 bodyRacerNo;
    /* 0x060 */ s32 colEnable;
    /* 0x064 */ s32 unk64;
    /* 0x068 */ s32 colId;
    /* 0x06C */ M774COLPARAM param;
    /* 0x09C */ u8 unk9C[0xB4 - 0x9C];
    /* 0x0B4 */ void *hitObj;
    /* 0x0B8 */ void *ground;
    /* 0x0BC */ u8 unkBC[0xF4 - 0xBC];
    /* 0x0F4 */ s32 racerNo;
    /* 0x0F8 */ u8 unkF8[0x104 - 0xF8];
    /* 0x104 */ u32 camMask;
    /* 0x108 */ Vec pos;
    /* 0x114 */ Vec vel;
    /* 0x120 */ Vec rot;
    /* 0x12C */ u8 unk12C[0x134 - 0x12C];
    /* 0x134 */ f32 dir;
    /* 0x138 */ f32 speed;
    /* 0x13C */ s32 motion;
    /* 0x140 */ s32 unk13C;
    /* 0x144 */ u8 unk144[0x14C - 0x144];
    /* 0x14C */ s32 step;
    /* 0x150 */ s32 stepTimer;
    /* 0x154 */ u8 unk154[0x164 - 0x154];
    /* 0x164 */ f32 targetAngle;
    /* 0x168 */ f32 orbitAngle;
    /* 0x16C */ Vec targetPos;
    /* 0x178 */ s32 seq;
    /* 0x17C */ s32 seqTimer;
    /* 0x180 */ f32 orbitStep;
    /* 0x184 */ s32 moveState;
    /* 0x188 */ s32 moveTimer;
    /* 0x18C */ u8 unk18C[4];
    /* 0x190 */ f32 stepDist;
    /* 0x194 */ u8 unk194[0x1C0 - 0x194];
    /* 0x1C0 */ s32 busy;
    /* 0x1C4 */ u8 unk1C4[0x1C8 - 0x1C4];
    /* 0x1C8 */ s32 alive;
    /* 0x1CC */ u8 unk1CC[0x1D0 - 0x1CC];
    /* 0x1D0 */ s32 unk1D0;
    /* 0x1D4 */ s32 jumping;
    /* 0x1D8 */ u8 unk1D8[0x1E0 - 0x1D8];
    /* 0x1E0 */ u32 attr;
    /* 0x1E4 */ s32 hookModel;
    /* 0x1E8 */ u8 unk1E8[4];
    /* 0x1EC */ f32 roll;
    /* 0x1F0 */ u8 unk1F0[0x1FC - 0x1F0];
    /* 0x1FC */ M771PARAMS params;
    /* 0x250 */ M774DESC *desc;
    /* 0x254 */ s32 index;
    /* 0x258 */ s32 unk1E4;
    /* 0x25C */ Vec startPos;
    /* 0x268 */ u8 unk1F4[0x26C - 0x268];
    /* 0x26C */ s32 cpuState;
    /* 0x270 */ u8 unk1FC[0x274 - 0x270];
    /* 0x274 */ s32 timer;
    /* 0x278 */ u8 unk278[4];
    /* 0x27C */ s32 listIdx;
    /* 0x280 */ u8 unk280[0x28C - 0x280];
    /* 0x28C */ f32 angA;
    /* 0x290 */ f32 unk21C;
    /* 0x294 */ f32 angB;
    /* 0x298 */ u8 unk224[0x324 - 0x298];
    /* 0x324 */ M774LANE *lanes;
    /* 0x328 */ s32 shown;
    /* 0x32C */ s32 hitFlag;
    /* 0x330 */ s32 unk330;
    /* 0x334 */ s32 shadowModel;
    /* 0x338 */ f32 rollSum;
    /* 0x33C */ s32 model;
} M771SCENE; /* size 0x340 */
#define M774SCENE M771SCENE

/* Step of the show routine (table lbl_1_data_718): returns nonzero when done. */
typedef struct M771Step_s {
    s32 (*func)(M771SCENE *scene, s32 arg);
    s32 arg;
} M771STEP;
s32 fn_1_D480(M771SCENE *scene, f32 speed);
s32 fn_1_D2B4(M771SCENE *scene, s32 arg);
void fn_1_C878(OMOBJ *obj);
void fn_1_A094(OMOBJ *obj);
s32 fn_1_C994(M771SCENE *scene);
s32 fn_1_CFA0(M771SCENE *scene, s32 arg);
s32 fn_1_57F8(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
s32 fn_1_D5EC(M771SCENE *scene, f32 speed);
s32 fn_1_DA88(M771SCENE *scene, f32 delta, f32 step, s32 count, s32 angleMode);

/* Sound queue entry and manager work (bss_498). */
typedef struct M774Snd_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 b;
    /* 0x08 */ s32 c;
    /* 0x0C */ s32 d;
    /* 0x10 */ s32 e;
    /* 0x14 */ s32 f;
} M774SND; /* size 0x18 */

/* Pan and volume range for a camera mask; the table ends with mask == 0. */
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

typedef struct M774SndWork_s {
    /* 0x000 */ M774SNDRANGE *table;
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
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ f32 unk34;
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

/* Dynamic body with the contact fields at 0xB4: the object it stands on and a ground flag. */
typedef struct M774BodyExt_s {
    M774BODY body;
    s32 unk58;
    u8 unk5C[4];
    s32 colEnable; /* has a ColMap actor */
    s32 snap; /* nonzero: lowered 5 units around the ColMap step */
    s32 colId;
    u8 unk6C[0xB4 - 0x6C];
    void *hitObj; /* object stood on this frame */
    void *ground; /* hitObj of the previous frame */
} M774BODYEXT;

extern s32 fn_1_10A48(M774BODY *body, M774PATH *path);
extern void fn_1_110FC(M774PATH *path);

typedef void (*M774HITFUNC)(M774BODY *self, M774BODY *other);

typedef struct M774Ring_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M774RING;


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

/* Collision body as seen by the body table: kind 0 is a dynamic body (an actor; overlays the work past M774BODY),
 * kind 0xC is a static collision mesh. Only the fields each kind uses are named. */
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
    /* 0x64 */ u8 unk64[4];
    /* 0x68 */ s32 colId;
    /* 0x6C */ M774COLPARAM param;
    /* 0x9C */ u8 unk9C[0xB4 - 0x9C];
    /* 0xB4 */ s32 hitObj;
    /* 0xB8 */ u8 unkB8[4];
    /* 0xBC */ u16 hitMesh;
    /* 0xC0 */ Vec hitA;
    /* 0xCC */ Vec hitB;
    /* 0xD8 */ u32 hitFlags;
} M774COLBODY;

/* Body table object work (bss_6B0): 0x12C dynamic slots then 10 static slots. */
typedef struct M774ColWork_s {
    M774COLBODY *dyn[0x12C];
    M774COLBODY *stat[10];
} M774COLWORK; /* size 0x4D8 */
extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M774COLACTOR *ColMapActorGetSafe(s32 id);
extern void ColMapActorParamSet(M774COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);
void fn_1_112D4(M774COLACTOR *actor, M774COLBODY *arg);
void fn_1_338(s16 mode, s16 frame);
void fn_1_3CC(s16 mode, s16 frame);
void fn_1_578(s16 mode, s16 frame);
void fn_1_798(s16 mode, s16 frame);
void fn_1_63C(s16 mode, s16 frame);
void fn_1_76C(s16 mode, s16 frame);
void fn_1_9B0(s16 mode, s16 frame);
void fn_1_AA4(s16 mode, s16 frame);
void fn_1_B14(s16 mode, s16 frame);
void fn_1_5D8(s16 mode, s16 frame);
void fn_1_CF0(OMOBJ *obj, s32 mask, s32 cam);
s32 fn_1_B40(s16 mode, s16 frame);
void fn_1_B48(void);
s32 fn_1_B84(void);
void fn_1_BC4(void);
s32 fn_1_BF8(void);
void fn_1_E6C(void);
s32 fn_1_1004(s32 idx);
void fn_1_101C(s32 idx);
void fn_1_1038(s32 idx);
s32 fn_1_1774(s32 idx);
s32 fn_1_1790(s32 idx);
void fn_1_1BD8(s32 idx, Vec *pos);
void fn_1_1C04(s32 idx, Vec *pos);
s32 fn_1_1068(void);
s32 fn_1_1094(s32 idx);
void fn_1_10AC(s32 idx, s32 arg1, s32 arg2);
void fn_1_114C(HUPROCESS *objman);
void fn_1_1210(OMOBJ *obj);
void fn_1_1214(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_131C(OMOBJ *obj);
void fn_1_1730(OMOBJ *obj);
void fn_1_1788(s16 layer);
void fn_1_1C68(OMOBJ *obj);
void fn_1_1E7C(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_2994(Vec *dir);
void fn_1_2F58(s32 mask);
void fn_1_2A4C(s32 mask, s32 model);
void fn_1_4FD8(void);
void fn_1_2358(s32 mask, Vec *dir, Vec *target, f32 a, f32 b);
void fn_1_1F74(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_2864(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_28E4(u32 mask, f32 x, f32 y, f32 w, f32 h);
Vec *fn_1_1584(void);
void fn_1_18FC(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
M774CAM *fn_1_2570(u32 mask);
u32 fn_1_2548(void);
void fn_1_2EA0(s32 mask, void *data);
void fn_1_2600(M774CAMFUNC func);
void fn_1_269C(s32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_3A28(HUPROCESS *objman, void *data);
void fn_1_F6D4(HUPROCESS *objman);
void fn_1_EF40(HUPROCESS *objman);
void fn_1_EFC8(void);
void fn_1_F5A0(s32 player, s32 add);
void fn_1_EFCC(OMOBJ *obj);
void fn_1_F008(OMOBJ *obj);
void fn_1_F030(OMOBJ *obj);
void fn_1_F2A4(OMOBJ *obj);
u32 fn_1_1054(s32 player);
void fn_1_F674(s32 player, f32 *x, f32 *y);
u32 fn_1_1060(s32 player);
void fn_1_10DC(s32 idx);
s32 fn_1_10FC(void);
s32 fn_1_DFA0(void);
void fn_1_E010(s32 idx);
void fn_1_E04C(s32 idx, f32 dir, f32 speed);
s32 fn_1_E088(s32 idx, Vec *pos, Vec *rot);
f32 fn_1_E140(s32 idx);
s32 fn_1_E198(s32 idx);
void fn_1_A108(OMOBJ *obj);
void fn_1_A1F4(OMOBJ *obj);
void fn_1_83DC(M771RACER *racer);
s32 fn_1_E1E0(void);
void fn_1_9288(M771RACER *racer);
void fn_1_9698(void);
s32 fn_1_AEBC(M774BODY *self, M774BODY *other);
s32 fn_1_C444(M774BODY *self, M774BODY *other);
void fn_1_92B0(M771RACER *racer);
void fn_1_E718(OMOBJ *obj);
void fn_1_92AC(M771RACER *racer);
void fn_1_8AE4(void);
s32 fn_1_7728(M771RACER *racer);
void fn_1_9158(M771RACER *racer, s32 model);
void fn_1_E71C(OMOBJ *obj);
void fn_1_E83C(HU3D_MODEL *model, M774PTCLSET *set, Mtx mtx);
void fn_1_F4A0(M771HUD *hud);
void fn_1_F54C(void);
s32 fn_1_F61C(s32 player);
void fn_1_6E98(HUPROCESS *objman);
void fn_1_96E4(HUPROCESS *objman);
void fn_1_E66C(HUPROCESS *objman);
void fn_1_97CC(void);
void fn_1_6F94(void);
void fn_1_F75C(void);
void fn_1_6FB8(OMOBJ *obj);
void fn_1_75D4(OMOBJ *obj);
void fn_1_3AC4(OMOBJ *obj);
void fn_1_3B2C(OMOBJ *obj);
void fn_1_3B84(OMOBJ *obj);
s32 fn_1_3CC0(s32 mask, f32 x);
s32 fn_1_3E08(s32 a, Vec *pos);
s32 fn_1_4028(s32 a, Vec *pos);
s32 fn_1_42C0(s32 a, s32 b, s32 c);
s32 fn_1_4794(s32 a, s32 b, s32 c);
s32 fn_1_4A18(s32 a, s32 b, s32 c, s32 d, s32 e);
void fn_1_4F60(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);
void fn_1_9B44(OMOBJ *obj, s32 motion);

void fn_1_97D0(OMOBJ *obj);
void fn_1_9810(HUPROCESS *objman, M774DESC *desc);
void fn_1_9A68(OMOBJ *obj);
void fn_1_A658(OMOBJ *obj);
void fn_1_AAB4(OMOBJ *obj);
void fn_1_ABD8(OMOBJ *obj);
void fn_1_B9D0(OMOBJ *obj);
void fn_1_BB24(OMOBJ *obj);
void fn_1_C030(OMOBJ *obj);
void fn_1_C4AC(OMOBJ *obj);

s32 fn_1_8240(M774RACER *racer);
s32 fn_1_77BC(M774RACER *racer);
void fn_1_8B04(M774RACER *racer);
void fn_1_8678(M774RACER *racer);
s32 fn_1_7BE4(M774RACER *racer);
s32 fn_1_7DC0(M774RACER *racer);
void fn_1_7ED8(OMOBJ *obj);
void fn_1_80E8(M774RACER *racer);
void fn_1_8104(M774RACER *racer, s32 motion, f32 speed);
void fn_1_815C(OMOBJ *obj);
s32 fn_1_8350(OMOBJ *obj);
void fn_1_8E98(M774RACER *racer);
void fn_1_9218(M774RACER *racer);
void fn_1_9124(M774RACER *racer);
void fn_1_9158(M774RACER *racer, s32 model);
void fn_1_97FC(OMOBJ *obj);
s32 fn_1_3DDC(Vec *pos);
void fn_1_F760(OMOBJ *obj);
void fn_1_F79C(OMOBJ *obj);
void fn_1_F954(OMOBJ *obj);

void fn_1_71A4(OMOBJ *obj);
void fn_1_808C(OMOBJ *obj);
s32 fn_1_91D0(M774BODY *body);
void fn_1_8AE8(M774RACER *racer);
void fn_1_81C4(OMOBJ *obj, s32 motion);
s32 fn_1_113E0(M774BODY *body);
s32 fn_1_50B4(s32 dataNum);
s32 fn_1_51BC(s32 model, s32 dataNum);

void fn_1_7008(OMOBJ *obj);
void fn_1_70B4(M771RACER *racer);
s32 fn_1_33F8(u32 mask);
s32 fn_1_17AC(s32 cam, Vec *pos);
void fn_1_8018(OMOBJ *obj, s32 se);
void fn_1_4F14(s32 a, s32 b, s32 c, s32 d, s32 e);
f32 fn_1_9978(u32 racerNo);
void fn_1_A05C(OMOBJ *obj);
s32 fn_1_A398(s32 cam, Vec *pos);
void fn_1_A1F4(OMOBJ *obj);
s32 fn_1_AB84(void);
void fn_1_E714(OMOBJ *obj);
void fn_1_D1C4(OMOBJ *obj);
void fn_1_D79C(OMOBJ *obj);
void fn_1_DC80(OMOBJ *obj);
extern s32 CharFXPlayPan(s16 charNo, s16 seNo, s16 pan);
f32 fn_1_5538(Vec *a, Vec *b);
f32 fn_1_5634(Vec *a, Vec *b);
void fn_1_E80(u32 mask, f32 x, f32 y, f32 z, f32 radius);
void fn_1_C30(M774CAMSTATE *a, M774CAMSTATE *b, M774CAMSTATE *out, f32 t);
f32 fn_1_52CC(f32 a, f32 b, f32 t);
f32 fn_1_53E8(f32 a, f32 b);
f32 fn_1_549C(Vec *a, Vec *b);
void fn_1_57A0(Vec *a, Vec *b, f32 t, Vec *out);

void fn_1_120C(OMOBJ *obj);
void fn_1_1374(void);
void fn_1_13D8(s32 model, void *lightInfo, s32 arg2);
void fn_1_148C(void (*func)(OMOBJ *obj));
void fn_1_14B4(Vec *pos);
void fn_1_151C(Vec *dir);
void fn_1_15AC(s32 r, s32 g, s32 b, s32 a);
void fn_1_1630(HUPROCESS *objman, M774FOG *table);
void fn_1_187C(void (*func)(OMOBJ *obj));
void fn_1_18BC(f32 scale);
s32 fn_1_2504(u32 mask);
void fn_1_2628(u32 mask, f32 aspect);
void fn_1_2964(f32 v);
Vec *fn_1_29E4(void);
void fn_1_2A14(u8 r, u8 g, u8 b);
void fn_1_70B8(M774RACER *racer);
void fn_1_8110(M774RACER *racer, s32 motion, f32 speed);
void fn_1_D334(void *model, M774PTCLSET *set);
void fn_1_D5C0(void *model, M774PTCLSET *set);
void fn_1_DCF8(void *model, s32 arg);
void fn_1_DD28(void *model, s32 arg);
void fn_1_E3BC(u32 mask, M774GXWORK *work, s32 texMap, u32 mtxId);
void fn_1_E464(u32 mask, M774GXWORK *work, s32 texMap, u32 mtxId);
void fn_1_E50C(GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord);
s32 fn_1_11458(M774BODY *body);
void fn_1_114D0(s32 idx);
M774BODY *fn_1_11534(s32 idx);
OMOBJ *fn_1_9ABC(s32 kind, s32 index);
void fn_1_3C54(void (*hook)(OMOBJ *obj));
void fn_1_3C94(f32 x);
s32 fn_1_3FFC(Vec *pos);
void fn_1_428C(s32 a, s32 b);
void fn_1_4760(s32 a, s32 b);
void fn_1_49D4(s32 a, s32 b, s32 c, s32 d);
s32 fn_1_D0E8(s32 idx);
s32 fn_1_9CAC(OMOBJ *obj);
void fn_1_DDC4(OMOBJ *obj);
void fn_1_CD34(OMOBJ *obj);

s32 fn_1_5030(s32 key);
void fn_1_D1FC(OMOBJ *obj);
void fn_1_E71C(OMOBJ *obj);
void fn_1_D720(OMOBJ *obj);
s32 fn_1_DB78(u32 mask);
void fn_1_DBBC(OMOBJ *obj);
void fn_1_E1C0(M774FXTEX *tex);
void fn_1_E55C(void *model, s32 arg);

void fn_1_A728(OMOBJ *obj);
void fn_1_BC34(OMOBJ *obj);
void fn_1_C134(OMOBJ *obj);
void fn_1_F1C4(Vec *pos, f32 a, f32 b, f32 c, s32 d);
s32 fn_1_CE1C(M774RACER *racer);
void fn_1_CA88(OMOBJ *obj);
void fn_1_EA5C(s32 racerNo, Vec *pos, Vec *vel);
void fn_1_D82C(void *model, s32 arg);
void fn_1_DD58(OMOBJ *obj, M774FXTEX *tex);
void fn_1_DF10(u32 mask, M774FXTEX *tex);
void fn_1_E5DC(void *model, s32 arg);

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

void fn_1_9D40(OMOBJ *obj);
void fn_1_9E40(OMOBJ *obj);
void fn_1_9FB0(s32 model, char *name, Vec *pos, Vec *rot);

s32 fn_1_A414(s32 cam, Vec *pos, f32 sy, f32 sz);
u32 fn_1_A518(u32 mask, Vec *pos, f32 sy, f32 sz);

s32 fn_1_1868(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz);
u32 fn_1_19D4(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz);

extern Vec *lbl_1_data_106C[4];
extern M774PARAMS lbl_1_data_26C;
extern f32 lbl_1_data_10C4[5];

void fn_1_BA60(OMOBJ *obj);

void fn_1_C68C(OMOBJ *obj);
f32 fn_1_E25C(s32 kind, Vec *from, f32 facing, f32 fov, f32 maxDist, Vec *out);
void fn_1_A43C(OMOBJ *obj);
void fn_1_AF08(OMOBJ *obj);
void fn_1_B294(void);
void fn_1_BBF0(OMOBJ *obj);
s32 fn_1_CCA8(M771SCENE *scene);

f32 fn_1_9678(M774RACER *racer);

void fn_1_CDDC(Vec *pos, s32 right, Vec *out, f32 x);

s32 fn_1_CF10(Vec *pos, f32 radius);


/* Data */
extern u8 lbl_1_data_0[112];
extern u8 lbl_1_data_70[12];
extern u8 lbl_1_data_7C[12];
extern u8 lbl_1_data_88[52];
extern u8 lbl_1_data_BC[72];
extern u8 lbl_1_data_104[40];
extern Vec lbl_1_data_148;
/* Rodata tables used through externs. */
extern Vec lbl_1_rodata_2B0[4];
extern Vec lbl_1_rodata_2EC[4];
void fn_1_EB20(Vec *position, f32 radius, s32 count);
extern f32 lbl_1_rodata_328[4];
extern s32 lbl_1_rodata_33C[4];
extern M771ENTBODY lbl_1_rodata_440;
extern Vec lbl_1_data_158;
extern GXColor lbl_1_data_164;
extern s32 lbl_1_data_168[10];
extern /* Data */
M774MOTENT lbl_1_data_190[6];
extern Vec lbl_1_data_214[2];
extern f32 lbl_1_data_244[2];
extern Vec lbl_1_data_254[4];
extern f32 lbl_1_data_284[7];
extern u8 lbl_1_data_2A0[84];
extern M771TUNE lbl_1_data_2F4[1];
typedef struct M771AIParam_s {
    f32 a; /* aim skill: smaller range, more turning back */
    f32 b; /* view distance and aim accuracy */
    f32 c; /* response rate */
} M771AIPARAM;
extern M771AIPARAM lbl_1_data_2FC[4];
extern u8 lbl_1_data_33C[84];
extern u8 lbl_1_data_390[156];
extern M774DESC lbl_1_data_42C[16];
extern s32 lbl_1_data_610[4];
extern Vec lbl_1_data_620;
extern Vec lbl_1_data_6D4;
extern char lbl_1_data_6E0[];
extern M771STEP lbl_1_data_718[4];
extern u8 lbl_1_data_738[12];
extern Vec lbl_1_data_744;
extern Vec lbl_1_data_750[4];
extern s32 lbl_1_data_780[3];
extern s32 lbl_1_data_78C[3];

/* Bss, declared in reverse so it is emitted in address order. */
/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_6B0;
OMOBJ *lbl_1_bss_6A8;
HUPROCESS *lbl_1_bss_6A4;
OMOBJ *lbl_1_bss_6A0;
OMOBJ *lbl_1_bss_69C;
OMOBJ *lbl_1_bss_49C[0x80];
s32 lbl_1_bss_3A8[61];
M771RACER *lbl_1_bss_394[5];
OMOBJ *lbl_1_bss_390;
OMOBJ *lbl_1_bss_38C;
OMOBJ *lbl_1_bss_37C[1];
M774RACER *lbl_1_bss_32C[10];
s32 lbl_1_bss_328;
OMOBJ *lbl_1_bss_320;
OMOBJ *lbl_1_bss_31C;
OMOBJ *lbl_1_bss_318;
OMOBJ *lbl_1_bss_314;
OMOBJ *lbl_1_bss_310;
s32 lbl_1_bss_1D0[0x50];
s32 lbl_1_bss_90[0x50];
HUPROCESS *lbl_1_bss_88;
MGTIMER *lbl_1_bss_84;
s32 lbl_1_bss_80;
s32 lbl_1_bss_7C;
s32 lbl_1_bss_78;
s32 lbl_1_bss_74;
s32 lbl_1_bss_64[4];
s32 lbl_1_bss_54[4];
s32 lbl_1_bss_44[4];
s32 lbl_1_bss_34[4];
s32 lbl_1_bss_4[5];
void *lbl_1_bss_0;

s32 fn_1_9CAC(OMOBJ *obj)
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


/* Scene object motion state update. */
void fn_1_9D40(OMOBJ *obj)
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
    if (scene2->busy != 0) {
        if (fn_1_9CAC(obj) != 0) {
            scene2->busy = 0;
        }
    }
}
void fn_1_C4AC(OMOBJ *obj)
{
    M771SCENE *scene = obj->data;
    M771RACER *racer = (M771RACER *)scene;
    M771PARAMS *params = &racer->params;
    s32 model = *obj->mdlId;
    M774BODY *body;

    scene->model = model;
    scene->startPos = lbl_1_data_6D4;
    racer->rot.y = 135.0f;
    racer->racerNo = 4;
    ((M771SCENE *)racer)->hookModel = fn_1_50B4(0x95000C);
    Hu3DModelHookSet(model, lbl_1_data_6E0, ((M771SCENE *)racer)->hookModel);
    Hu3DModelLayerSet(((M771SCENE *)racer)->hookModel, 3);
    Hu3DModelAttrSet(((M771SCENE *)racer)->hookModel, 0x40000002);
    Hu3DModelAttrSet(((M771SCENE *)racer)->hookModel, 1);
    racer->params = *(M771PARAMS *)lbl_1_data_33C;
    body = (M774BODY *)racer;
    body->active = 0;
    body->mask = 0x24F;
    body->type = 5;
    body->id = 0;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_C878;
    body->hit = fn_1_8AE4;
    body->pos = &racer->pos;
    body->vel = &racer->vel;
    body->radius = params->unk0[0];
    body->unk4C = 0.0f;
    body->height = racer->params.unk0[1];
    body->unk54 = 0.0f;
    ((M771RACER *)body)->bodyRacerNo = racer->racerNo;
    fn_1_113E0(body);
    racer->alive = 1;
    scene->startPos.y += racer->body.radius;
    fn_1_9288(racer);
    fn_1_9B44(obj, 5);
    obj->objFunc = fn_1_C68C;
}

void fn_1_C68C(OMOBJ *obj)
{
    M771SCENE *scene = obj->data;
    M771SCENE *scene2 = scene;

    fn_1_9124((M774RACER *)scene2);
    fn_1_80E8((M774RACER *)scene2);
    switch (scene->cpuState) {
        case 0:
            scene->cpuState++;
            scene2->step = 0;
        case 1:
            if (fn_1_C994(scene2) != 0) {
                scene->cpuState++;
                scene2->step = 0;
            }
            break;
        case 2:
            if (fn_1_CCA8(scene2) != 0) {
                scene->cpuState++;
                scene2->step = 0;
            }
            break;
        case 3:
            if (fn_1_CE1C((M774RACER *)scene2) != 0) {
                scene->cpuState++;
                scene2->step = 0;
            }
            break;
    }
    fn_1_DDC4(obj);
    PSVECAdd(&scene2->pos, &scene2->vel, &scene2->pos);
    fn_1_92B0((M771RACER *)scene2);
    fn_1_9D40(obj);
}

void fn_1_C878(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    fn_1_9D40(obj);
    fn_1_9158((M771RACER *)scene2, model);
}

s32 fn_1_C994(M771SCENE *scene)
{
    M771SCENE *scene2 = scene;
    s32 done = 0;
    f32 dist;

    switch (scene->step) {
        case 0:
            scene->step++;
            scene->stepTimer = 0;
        case 1:
            if (fn_1_1004(1) == 0) {
                break;
            }
            scene->step++;
            scene->stepTimer = 0;
        case 2:
            scene->dir = scene->rot.y;
            scene->speed = 1.0f;
            fn_1_83DC((M771RACER *)scene);
            dist = fn_1_5634(&scene->pos, &scene2->startPos);
            if (dist > 750.0) {
                break;
            }
            scene->step++;
            scene->stepTimer = 0;
            scene->moveState = 0;
            scene->targetPos = scene2->startPos;
        case 3:
            scene->dir = scene->rot.y;
            scene->speed = 1.0f;
            if (fn_1_DA88(scene, 2.1792555f, 1000.0f, 6, 1) == 0) {
                break;
            }
            scene->step++;
            scene->stepTimer = 0;
            scene->moveState = 0;
            scene->targetAngle = 0.0f;
        case 4:
            if (fn_1_D480(scene, 0.3f) == 0) {
                break;
            }
            scene->step++;
            scene->stepTimer = 0;
        case 5:
            if (fn_1_1004(3) == 0) {
                break;
            }
            scene->step++;
            scene->stepTimer = 0;
            fn_1_8104((M774RACER *)scene, 10, 1.0f);
            scene->busy = 1;
        case 6:
            scene->stepTimer++;
            if (fn_1_1004(4) == 0) {
                break;
            }
            Hu3DModelAttrReset(scene->hookModel, 1);
            Hu3DModelAttrReset(scene->hookModel, 0x40000002);
            Hu3DMotionTimeSet(scene2->model, scene->stepTimer);
            scene->step++;
            scene->stepTimer = 0;
        case 7:
            if (scene->busy != 0) {
                break;
            }
            scene->step++;
            scene->stepTimer = 0;
            fn_1_8104((M774RACER *)scene, 0, 1.0f);
            fn_1_101C(2);
            fn_1_101C(0);
            Hu3DModelAttrSet(scene->hookModel, 1);
        case 8:
            if (MgSeqModeGet() != 5) {
                break;
            }
            scene->step++;
            scene->stepTimer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

s32 fn_1_CCA8(M771SCENE *scene)
{
    M771SCENE *scene2 = scene;
    s32 done = 0;
    s32 count = 4;
    s32 idx;

    switch (scene->step) {
        case 0:
            scene->step++;
            scene->stepTimer = 0;
            scene->orbitAngle = 0.0f;
            scene2->listIdx = count - 1;
        case 1:
            scene->step++;
            scene->seq = 0;
            idx = scene2->listIdx + 1;
            if (idx >= count) {
                idx = 0;
            }
            scene2->listIdx = idx;
        case 2:
            idx = scene2->listIdx;
            if (lbl_1_data_718[idx].func(scene, lbl_1_data_718[idx].arg) != 0) {
                scene->step--;
            }
        case 3:
            if (MgSeqModeGet() == 5 || scene->motion == 8) {
                break;
            }
            scene->vel.x = 0.0f;
            scene->vel.y = 0.0f;
            scene->vel.z = 0.0f;
            fn_1_8104((M774RACER *)scene, 0, 1.0f);
        default:
            done = 1;
            break;
    }
    return done;
}

/* CPU racer finish state: plays the win or lose motion, then waits 120 frames. */
s32 fn_1_CE1C(M774RACER *racer)
{
    extern f32 lbl_1_rodata_270;
    extern f32 lbl_1_rodata_56C;
    M771SCENE *scene = (M771SCENE *)racer;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            racer->step++;
        case 1:
            if (fn_1_1004(10) == 0) {
                break;
            }
            racer->pos = *(Vec *)lbl_1_data_738;
            racer->pos.y += racer->body.radius;
            racer->rot.y = lbl_1_rodata_270;
            fn_1_E010(racer->racerNo);
            Hu3DModelAttrReset((s16)scene->model, 1);
            fn_1_8104(racer, 0, lbl_1_rodata_56C);
            racer->step++;
        case 2:
            if ((u32)MgSeqModeGet() != 8 || fn_1_10FC() == 0) {
                break;
            }
            fn_1_8104(racer, 0xb, lbl_1_rodata_56C);
            racer->step++;
            racer->timer = 0;
        case 3:
            if (++racer->timer < 0x4E) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            fn_1_4760(0x32D, (s32)&racer->pos);
        default:
            done = 1;
            break;
    }
    return done;
}
s32 fn_1_CFA0(M771SCENE *scene, s32 arg)
{
    s32 done = 0;
    f32 ang;
    f32 ang2;
    f32 ang3;

    switch (scene->seq) {
        case 0:
            scene->seq++;
            scene->seqTimer = 0;
            scene->moveState = 0;
            scene->targetAngle = 0.0f;
            scene->targetPos = lbl_1_data_744;
            scene->orbitStep = ((s32)(frand() & 1) == 0) ? -1.5 : 1.5;
            scene->orbitAngle = scene->orbitAngle + 20.0 * scene->orbitStep;
        case 1:
            ang = scene->orbitAngle + scene->orbitStep;
            ang2 = fmod(ang, 360.0);
            ang3 = ang2;
            scene->orbitAngle = ang3;
            scene->targetPos.x = lbl_1_data_744.x + 100.0 * (0.75 * sin(M_PI * scene->orbitAngle / 180.0));
            scene->targetPos.y = lbl_1_data_744.y;
            scene->targetPos.z = lbl_1_data_744.z + 100.0 * (0.75 * cos(M_PI * scene->orbitAngle / 180.0));
            fn_1_D5EC(scene, 2.0f);
            if (++scene->seqTimer < 0xB4) {
                break;
            }
            scene->seq++;
            scene->seqTimer = 0;
            scene->moveState = 0;
            scene->targetAngle = 0.0f;
            scene->vel.x = 0.0f;
            scene->vel.y = 0.0f;
            scene->vel.z = 0.0f;
            fn_1_8104((M774RACER *)scene, 0, 1.0f);
        case 2:
            fn_1_D480(scene, 0.2f);
            if (++scene->seqTimer < 0x1E) {
                break;
            }
            scene->seq++;
        default:
            done = 1;
            break;
    }
    return done;
}

s32 fn_1_D2B4(M771SCENE *scene, s32 arg)
{
    s32 done = 0;
    s32 motion;
    s32 motion2;

    switch (scene->seq) {
        case 0:
            scene->seq++;
            scene->moveState = 0;
            scene->targetAngle = 0.0f;
        case 1:
            if (fn_1_D480(scene, 0.2f) == 0) {
                break;
            }
            scene->seq++;
            scene->seqTimer = 0;
        case 2:
            if (++scene->seqTimer < 0x1E) {
                break;
            }
            scene->seq++;
            scene->seqTimer = 0;
            scene->busy = 0;
        case 3:
            if (scene->busy != 0) {
                break;
            }
            if (++scene->seqTimer <= 2) {
                scene->busy = 1;
                scene->motion = 8;
                if (arg == 0) {
                    motion = 1;
                } else {
                    motion = 2;
                }
                motion2 = motion;
                fn_1_8104((M774RACER *)scene, motion2, 1.0f);
                fn_1_428C(0x32D, (s32)&scene->pos);
                break;
            }
            scene->seq++;
            scene->seqTimer = 0;
            fn_1_8104((M774RACER *)scene, 0, 1.0f);
        case 4:
            if (++scene->seqTimer < 0x1E) {
                break;
            }
            scene->seq++;
            scene->seqTimer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

s32 fn_1_D480(M771SCENE *scene, f32 speed)
{
    s32 done = 0;

    switch (scene->moveState) {
        case 0:
            scene->moveState++;
            if (fabs(fn_1_53E8(scene->rot.y, scene->targetAngle)) > 30.0) {
                fn_1_8104((M774RACER *)scene, 3, 1.0f);
            }
        case 1:
            scene->rot.y = fn_1_52CC(scene->rot.y, scene->targetAngle, speed);
            if (fabs(fn_1_53E8(scene->rot.y, scene->targetAngle)) > 3.0) {
                break;
            }
            scene->rot.y = scene->targetAngle;
            fn_1_8104((M774RACER *)scene, 0, 1.0f);
        default:
            done = 1;
            break;
    }
    return done;
}

s32 fn_1_D5EC(M771SCENE *scene, f32 speed)
{
    s32 stopMotion = 0;
    s32 movingMotion = 3;
    f32 dx;
    f32 dz;
    f32 dist;
    f32 ang;
    f32 vx;
    f32 vz;

    dx = scene->targetPos.x - scene->pos.x;
    dz = scene->targetPos.z - scene->pos.z;
    dist = sqrtf(dx * dx + dz * dz);
    if (dist < 30.0) {
        scene->vel.x *= 0.8;
        scene->vel.z *= 0.8;
        scene->rot.y = fn_1_52CC(scene->rot.y, scene->targetAngle, 0.2f);
        if (fabs(fn_1_53E8(scene->rot.y, scene->targetAngle)) > 3.0) {
            return 0;
        }
        fn_1_8104((M774RACER *)scene, stopMotion, 1.0f);
        scene->rot.y = scene->targetAngle;
        scene->vel.x = 0.0f;
        scene->vel.y = 0.0f;
        scene->vel.z = 0.0f;
        return 1;
    }
    ang = 180.0 * (atan2(dx, dz) / M_PI);
    scene->rot.y = fn_1_52CC(scene->rot.y, ang, 0.3f);
    if (dist < 50.0) {
        speed *= 0.5;
    }
    vx = speed * sin(M_PI * ang / 180.0);
    scene->vel.x = scene->vel.x + 0.3 * (vx - scene->vel.x);
    vz = speed * cos(M_PI * ang / 180.0);
    scene->vel.z = scene->vel.z + 0.3 * (vz - scene->vel.z);
    scene->stepDist += speed;
    if (scene->stepDist > 100.0) {
        scene->stepDist -= 100.0;
        fn_1_428C(0x32B, (s32)&scene->pos);
    }
    fn_1_8104((M774RACER *)scene, movingMotion, 1.0f);
    return 0;
}

s32 fn_1_DA88(M771SCENE *scene, f32 delta, f32 step, s32 count, s32 angleMode)
{
    Vec dust;
    s32 finished = 0;

    switch (scene->moveState) {
        case 0:
            scene->moveState++;
            scene->moveTimer = 0;
            scene->targetAngle = fn_1_549C(&scene->pos, &scene->targetPos);
        case 1:
            if (angleMode != 0) {
                scene->rot.y = fn_1_52CC(scene->rot.y, scene->targetAngle, 0.2f);
                if (fabs(fn_1_53E8(scene->rot.y, scene->targetAngle)) > 3.0) {
                    break;
                }
                scene->rot.y = scene->targetAngle;
            }
            scene->moveState++;
            scene->moveTimer = 7;
            fn_1_8104((M774RACER *)scene, 8, 1.0f);
        case 2:
            if (angleMode == 0) {
                scene->rot.y = fn_1_52CC(scene->rot.y, scene->targetAngle, 0.2f);
            }
            if (--scene->moveTimer > 0) {
                break;
            }
            scene->moveState++;
            scene->moveTimer = fn_1_57F8(&scene->pos, &scene->targetPos, delta, step, &scene->vel);
            scene->jumping = 1;
            fn_1_E010(scene->racerNo);
            fn_1_428C(0x36C, (s32)&scene->pos);
        case 3:
            if (angleMode == 0) {
                scene->rot.y = fn_1_52CC(scene->rot.y, scene->targetAngle, 0.2f);
            }
            scene->vel.y -= delta;
            if (scene->moveTimer == 7) {
                fn_1_8104((M774RACER *)scene, 9, 1.0f);
            }
            if (--scene->moveTimer > 0) {
                break;
            }
            scene->moveState++;
            scene->moveTimer = 0;
            scene->jumping = 0;
            scene->pos = scene->targetPos;
            scene->vel.x = 0.0f;
            scene->vel.y = 0.0f;
            scene->vel.z = 0.0f;
            fn_1_8104((M774RACER *)scene, 9, 1.0f);
            dust = scene->pos;
            dust.y += 10.0;
            CharEffectDustCreate(-1, 1.0f, &dust);
        case 4:
            if (++scene->moveTimer < count) {
                break;
            }
            scene->moveState++;
        default:
            finished = 1;
            break;
    }
    return finished;
}

void fn_1_DDC4(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_9B44(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}
/* Mode 0: nothing to set up, advance at once. */
void fn_1_338(s16 mode, s16 frame)
{
    if (fn_1_B40(mode, frame) == 0) {
        MgSeqModeNext();
    }
}
/* Mode 1: intro. Plays SFX 0x741, waits for the camera and flags, then 30 frames. */
void fn_1_374(s16 mode, s16 frame)
{
    if (fn_1_B40(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_80 = 0;
    }
    switch (lbl_1_bss_80) {
        case 0:
            lbl_1_bss_80++;
            lbl_1_bss_7C = 0;
            lbl_1_bss_74 = HuAudFXPlay(0x741);
            MgSeqModeChangeOff();
            break;
        case 1:
            lbl_1_bss_80++;
            lbl_1_bss_7C = 0;
            fn_1_101C(1);
        case 2:
            if (fn_1_1004(2) == 0) {
                break;
            }
            lbl_1_bss_80++;
            lbl_1_bss_7C = 0;
        case 3:
            lbl_1_bss_80++;
            lbl_1_bss_7C = 0;
            fn_1_101C(5);
            fn_1_101C(7);
        case 4:
            if (fn_1_1004(6) == 0) {
                break;
            }
            if (fn_1_1004(8) == 0) {
                break;
            }
            lbl_1_bss_80++;
            lbl_1_bss_7C = 0;
        case 5:
            if (++lbl_1_bss_7C >= 30) {
                MgSeqModeNext();
            }
            break;
    }
}

/* Mode 3: the game. Ends when the timer is done or fn_1_DFA0/fn_1_E1E0 report the end. */
void fn_1_63C(s16 mode, s16 frame)
{
    s32 done = 0;

    if (fn_1_B40(mode, frame) == 0) {
        if (MgTimerDoneCheck(lbl_1_bss_84)) {
            done = 1;
        }
        if (fn_1_DFA0() == 0) {
            done = 1;
        }
        if (fn_1_E1E0() == 0) {
            done = 1;
        }
        if (done) {
            MgSeqModeNext();
        }
    }
}

/* Mode 4: hide the timer, fade out the BGM. */
void fn_1_6C8(s16 mode, s16 frame)
{
    if (fn_1_B40(mode, frame) == 0 && frame == 0) {
        MgTimerModeOffSet(lbl_1_bss_84);
        MgTimerRecordDispOff(lbl_1_bss_84);
        if (lbl_1_bss_78 != -1) {
            HuAudSStreamFadeOut(lbl_1_bss_78, 1000);
            lbl_1_bss_78 = -1;
        }
    }
}

/* Mode 5: pick the winners (fn_1_F61C per player), wipe out/in, restart the camera motion. */
void fn_1_76C(s16 mode, s16 frame)
{
    s32 done = 0;
    s32 i;

    if (fn_1_B40(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_80 = 0;
        for (i = 0; i < 4; i++) {
            if (fn_1_F61C(i) != 0) {
                lbl_1_bss_54[i] = lbl_1_bss_34[i];
            } else {
                lbl_1_bss_54[i] = -1;
            }
        }
    }
    switch (lbl_1_bss_80) {
        case 0:
            lbl_1_bss_80++;
            lbl_1_bss_7C = 0;
        case 1:
            lbl_1_bss_80++;
            fn_1_B48();
            fn_1_101C(9);
        case 2:
            if (fn_1_B84() != 0) {
                break;
            }
            lbl_1_bss_80++;
            lbl_1_bss_7C = 0;
            fn_1_2EA0(1, lbl_1_bss_0);
            fn_1_101C(0xA);
            break;
        case 3:
            fn_1_BC4();
            lbl_1_bss_80++;
        case 4:
            if (fn_1_BF8() != 0) {
                break;
            }
            lbl_1_bss_80++;
            lbl_1_bss_7C = 0;
        case 5:
            lbl_1_bss_80++;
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

void ObjectSetup(void)
{
    s32 i;
    void *data;

    lbl_1_bss_78 = -1;
    lbl_1_bss_74 = -1;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_64[i] = 0;
        lbl_1_bss_54[i] = -1;
    }
    for (i = 0; i < 12; i++) {
        lbl_1_bss_4[i] = 0;
    }
    lbl_1_bss_88 = omInitObjMan(0x50, 0x2000);
    omGameSysInit(lbl_1_bss_88);
    lbl_1_bss_84 = MgTimerCreate(0);
    MgTimerParamSet(lbl_1_bss_84, 900, 0, 0);
    MgTimerPosSet(lbl_1_bss_84, 52.0f, 61.0f);
    MgSeqCreate((MGSEQPARAM *)lbl_1_data_104);
    MgSeqModeHookAdd(4, fn_1_5D8);
    fn_1_114C(lbl_1_bss_88);
    fn_1_1214(lbl_1_bss_88, (Vec *)lbl_1_data_70, (Vec *)lbl_1_data_7C, (GXColor *)lbl_1_data_88);
    fn_1_1374();
    fn_1_18FC(lbl_1_bss_88, 1, 20.0f, 20.0f, 20000.0f, 0.0f, (OMCAMERAVIEW *)lbl_1_data_0);
    lbl_1_bss_0 = HuDataSelHeapReadNum(0x950011, 0x10000000, 2);
    data = HuDataSelHeapReadNum(0x950010, 0x10000000, 2);
    fn_1_2EA0(fn_1_2548(), data);
    fn_1_2600(fn_1_CF0);
    fn_1_3A28(lbl_1_bss_88, lbl_1_data_BC);
    fn_1_EF40(lbl_1_bss_88);
    fn_1_F6D4(lbl_1_bss_88);
    fn_1_6E98(lbl_1_bss_88);
    fn_1_96E4(lbl_1_bss_88);
    fn_1_E66C(lbl_1_bss_88);
}

/* Mode 2: start the BGM once. */
void fn_1_578(s16 mode, s16 frame)
{
    if (fn_1_B40(mode, frame) == 0 && lbl_1_bss_78 == -1) {
        lbl_1_bss_78 = HuAudBGMPlay(0x45);
    }
}
/* Mode change hook for mode 4: when mode 4 starts, show the timer and start the BGM-less countdown. */
void fn_1_5D8(s16 mode, s16 frame)
{
    if (fn_1_B40(mode, frame) == 0) {
        if (frame == 0) {
            MgTimerModeOnSet(lbl_1_bss_84, 0);
            fn_1_F54C();
        }
    }
}
/* Mode 6: result. Racer 0 (the player) winning gives +10 to GwPlayer[0].unk32. */
void fn_1_9B0(s16 mode, s16 frame)
{
    s32 won;
    s32 i;
    s16 newCoin;
    s32 coin;

    if (fn_1_B40(mode, frame) == 0 && frame == 0) {
        won = 0;
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_54[i] >= 0) {
                coin = GwPlayer[i].mgCoinBonus;
                newCoin = coin + fn_1_F61C(i);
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
/* Mode 7: fade the wipe sound. */
void fn_1_AA4(s16 mode, s16 frame)
{
    if (fn_1_B40(mode, frame) == 0 && lbl_1_bss_74 != -1) {
        HuAudFXFadeOut(lbl_1_bss_74, 1000);
        lbl_1_bss_74 = -1;
    }
}
/* Mode 8: cleanup. */
void fn_1_B14(s16 mode, s16 frame)
{
    fn_1_97CC();
    fn_1_6F94();
    fn_1_F75C();
    fn_1_EFC8();
}
void fn_1_B48(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}
s32 fn_1_B84(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_101C(11);
    return 0;
}
void fn_1_BC4(void)
{
    WipeCreate(1, 5, 60);
    fn_1_1038(11);
}
s32 fn_1_BF8(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}
/* Interpolates two camera states (position, rotation, zoom). */
#pragma dont_inline on
void fn_1_C30(M774CAMSTATE *a, M774CAMSTATE *b, M774CAMSTATE *out, f32 t)
{
    fn_1_57A0(&a->pos, &b->pos, t, &out->pos);
    out->rot.x = fn_1_52CC(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_52CC(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_52CC(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}
void fn_1_CF0(OMOBJ *obj, s32 mask, s32 idx)
{
    s32 frames = 60;
    M774CAMWORK *work;
    M774CAM *cam;
    OMCAMERAVIEW *view;
    OMCAMERAVIEW *viewEnd;
    f32 dx = 300.0f;
    f32 dy = -300.0f;
    f32 dz = -500.0f;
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
            fn_1_2994(&lbl_1_data_148);
        case 1:
            fn_1_2F58(mask);
            cam->state++;
            cam->timer = 0;
            view->center.x += dx;
            view->center.z += dy;
            view->zoom += dz;
            fn_1_2358(mask, &work->lightDir, &view->center, 20.0f, 1200.0f);
            Hu3DShadowMultiTPLvlSet(0.5f, mask);
            Hu3DShadowMultiColSet(0, 0, 0, mask);
        case 2:
            if (fn_1_1004(0) == 0) {
                break;
            }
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

#pragma dont_inline reset
/* Flags: lbl_1_bss_4[idx], set by the objects and polled by the modes. */
#pragma dont_inline on
s32 fn_1_1004(s32 idx)
{
    return lbl_1_bss_4[idx];
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_101C(s32 idx)
{
    lbl_1_bss_4[idx] = 1;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_1038(s32 idx)
{
    lbl_1_bss_4[idx] = 0;
}
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_1068(void)
{
    return MgTimerValueGet(lbl_1_bss_84);
}
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_1094(s32 idx)
{
    return lbl_1_bss_54[idx];
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_10AC(s32 idx, s32 arg1, s32 arg2)
{
    idx &= 3;
    lbl_1_bss_44[idx] = arg1;
    lbl_1_bss_34[idx] = arg2;
}
#pragma dont_inline reset
/* Object manager root: the first object just holds a hook slot. */
void fn_1_114C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_1210);
    lbl_1_bss_320 = obj;
    lbl_1_bss_31C = lbl_1_bss_318 = lbl_1_bss_314 = lbl_1_bss_310 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_4FD8();
}
void fn_1_120C(OMOBJ *obj)
{
}
void fn_1_1210(OMOBJ *obj)
{
}
/* Light manager. */
void fn_1_1214(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color)
{
    OMOBJ *obj;
    M774LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_131C);
    lbl_1_bss_31C = obj;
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
void fn_1_131C(OMOBJ *obj)
{
    M774LIGHT *work = lbl_1_bss_31C->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}
void fn_1_1374(void)
{
    M774LIGHT *work = lbl_1_bss_31C->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_2994(&work->dir);
}
#pragma dont_inline on
void fn_1_13D8(s32 model, void *lightInfo, s32 arg2)
{
    M774LIGHT *work = lbl_1_bss_31C->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_2994(&work->dir);
    }
}
#pragma dont_inline reset
void fn_1_148C(void (*func)(OMOBJ *obj))
{
    M774LIGHT *work = lbl_1_bss_31C->data;

    work->update = func;
}
void fn_1_14B4(Vec *pos)
{
    M774LIGHT *work = lbl_1_bss_31C->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}
void fn_1_151C(Vec *dir)
{
    M774LIGHT *work = lbl_1_bss_31C->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}
Vec *fn_1_1584(void)
{
    M774LIGHT *work = lbl_1_bss_31C->data;

    return &work->dir;
}
void fn_1_15AC(s32 r, s32 g, s32 b, s32 a)
{
    M774LIGHT *work = lbl_1_bss_31C->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}
/* Fog manager. */
void fn_1_1630(HUPROCESS *objman, M774FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M774FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_1730);
    lbl_1_bss_318 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    for (i = 0; table->layer != -1; i++, table++) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_1788);
    }
}
void fn_1_1730(OMOBJ *obj)
{
    M774FOGWORK *work = lbl_1_bss_318->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}
void fn_1_1788(s16 layer)
{
    M774FOGWORK *work = lbl_1_bss_318->data;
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
void fn_1_187C(void (*func)(OMOBJ *obj))
{
    M774FOGWORK *work;

    if (lbl_1_bss_318 != NULL) {
        work = lbl_1_bss_318->data;
        work->update = func;
    }
}
void fn_1_18BC(f32 scale)
{
    M774FOGWORK *work;

    if (lbl_1_bss_318 != NULL) {
        work = lbl_1_bss_318->data;
        work->scale = scale;
    }
}
/* Camera manager. */
void fn_1_18FC(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    OMOBJ *obj;
    M774CAMWORK *work;
    M774CAM *cam;
    s32 i;
    u32 bit;
    s32 last = 0;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_1C68);
    lbl_1_bss_314 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 20.0f;
    work->shadowColor = lbl_1_data_164;
    if (lbl_1_bss_31C == NULL) {
        work->lightDir = lbl_1_data_158;
    } else {
        work->lightDir = *fn_1_1584();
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
void fn_1_1C68(OMOBJ *obj)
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
                fn_1_2358(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_1E7C(obj, bit, i);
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
/* Camera motion in progress: derive the view from the motion's eye/target, drop it when done. */
void fn_1_1E7C(OMOBJ *obj, s32 mask, s32 idx)
{
    M774CAMWORK *work = obj->data;
    M774CAM *cam = &work->cam[idx];

    fn_1_1F74(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}
/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */
void fn_1_1F74(OMOBJ *obj, s32 mask, s32 idx)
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
extern Vec lbl_1_rodata_B0[2];
static inline f32 M771Tanf(f32 x)
{
    return (f32)tan((f64)x);
}

void fn_1_2358(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    Vec *up = lbl_1_rodata_B0;
    f32 half;
    f32 dist;

    half = M_PI * (fov / 2.0f) / 180.0;
    dist = size / M771Tanf(half);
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

s32 fn_1_2504(u32 mask)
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
u32 fn_1_2548(void)
{
    M774CAMWORK *work = lbl_1_bss_314->data;

    return work->mask;
}
#pragma dont_inline reset
/* The camera index search is written out here. */
#pragma dont_inline on
M774CAM *fn_1_2570(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_314;
    M774CAM *ret = NULL;
    M774CAMWORK *work;
    s32 i;
    s32 idx;
    u32 bits;

    if (obj != NULL) {
        work = obj->data;
        bits = mask;
        for (i = 0; i < 16; bits >>= 1) {
            if (bits & 1) {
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
void fn_1_2600(M774CAMFUNC func)
{
    M774CAMWORK *work = lbl_1_bss_314->data;

    work->update = func;
}
void fn_1_2628(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_314;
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
void fn_1_269C(s32 mask, f32 x, f32 y, f32 w, f32 h)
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
    fn_1_2864(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_28E4(mask, x, y, w, h);
}
void fn_1_2864(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_314;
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
void fn_1_28E4(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_314;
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
void fn_1_2964(f32 v)
{
    OMOBJ *obj = lbl_1_bss_314;
    M774CAMWORK *work = obj->data;

    work->unk8 = v;
}
void fn_1_2994(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_314;
    M774CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}
Vec *fn_1_29E4(void)
{
    OMOBJ *obj = lbl_1_bss_314;
    M774CAMWORK *work = obj->data;

    return &work->lightDir;
}
void fn_1_2A14(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_314;
    M774CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}
void fn_1_2A4C(s32 mask, s32 model)
{
    OMOBJ *obj = lbl_1_bss_314;
    M774CAMWORK *work = obj->data;
    M774CAMWORK *w;
    M774CAM *cam;
    M774CAM *c;
    Vec d;
    f32 distXZ;
    f32 dist;
    u32 bit;
    s32 i;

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

/* Start the camera motion for every camera in mask. */
void fn_1_2EA0(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_314;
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

/* Camera fit parameters: look direction (target), up, vertical fov and viewport size with margins (pixels). */
typedef struct M774FitParams_s {
    /* 0x00 */ Vec direction;
    /* 0x0C */ Vec up;
    /* 0x18 */ f32 fov;
    /* 0x1C */ s32 width;
    /* 0x20 */ s32 height;
    /* 0x24 */ s32 marginX;
    /* 0x28 */ s32 marginY;
} M774FITPARAMS;

/* A sphere the camera must keep in view; `mask` selects which cameras it applies to. */
typedef struct M774FitSphere_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ Vec center;
    /* 0x10 */ f32 radius;
} M774FITSPHERE; /* size 0x14 */

#define M774_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M774_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))

/* Finds the camera position (written to out) from which all spheres selected by `mask` fit the viewport looking
 * along params->direction. Returns the camera distance. */
f64 fn_1_347C(u32 mask, M774FITPARAMS *params, M774FITSPHERE *spheres, s32 count, Vec *out)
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
    M774FITSPHERE *sphere;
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
            nearZ = M774_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M774_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M774_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M774_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M774_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M774_FIT_MAX(distanceX, distanceY);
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

/* Model/motion data cache: lbl_1_bss_1D0 holds the data numbers, lbl_1_bss_90 the created models. */
void fn_1_4FD8(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_1D0[i] = -1;
        lbl_1_bss_90[i] = -1;
    }
}
s32 fn_1_5030(s32 key)
{
    s32 i;
    s32 cur;

    if (key != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_1D0[i];
            if (key == cur) {
                return i;
            }
            if (cur == -1) {
                lbl_1_bss_1D0[i] = key;
                return i;
            }
        }
    }
    return -1;
}
void fn_1_A060(OMOBJ *obj)
{
    M771SCENE *scene = obj->data;
    M771SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    obj->objFunc = fn_1_A094;
}

void fn_1_A094(OMOBJ *obj)
{
    M771SCENE *scene = obj->data;
    M771SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    switch (scene->cpuState) {
        case 0:
            scene->cpuState++;
        case 1:
            scene->cpuState++;
        case 2:
            scene->cpuState++;
    }
}


void fn_1_A1F8(OMOBJ *obj)
{
    M771SCENE *scene = obj->data;
    M771RACER *racer = (M771RACER *)scene;
    M774BODY *body;
    M774COLPARAM *cp;
    s32 model = *obj->mdlId;
    s32 shadow;

    racer->alive = 1;
    Hu3DModelAttrSet(model, 1);
    racer->racerNo = scene->index;
    lbl_1_bss_394[scene->index] = racer;
    racer->pos = lbl_1_rodata_2B0[scene->index];
    scene->startPos = racer->pos;
    racer->rot.y = lbl_1_rodata_328[scene->index];
    scene->unk330 = 0;
    shadow = fn_1_50B4(lbl_1_rodata_33C[scene->index]);
    scene->shadowModel = shadow;
    Hu3DModelLayerSet(shadow, 3);
    Hu3DModelAttrSet(shadow, 0x40000002);
    Hu3DModelAttrSet(shadow, 1);
    body = (M774BODY *)racer;
    body->active = 0;
    body->mask = fn_1_1060(racer->racerNo) | 0x100 | 0x10 | 0x40 | 0x80;
    body->type = 1;
    body->id = scene->index;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_AF08;
    body->hit = fn_1_AEBC;
    body->pos = &racer->pos;
    body->vel = &racer->vel;
    body->lastPos = *body->pos;
    body->radius = 75.0f;
    body->unk54 = 0.0f;
    ((M771RACER *)body)->bodyRacerNo = racer->racerNo;
    ((M771RACER *)body)->colEnable = 1;
    ((M771RACER *)body)->unk64 = 1;
    cp = &((M771RACER *)body)->param;
    cp->unk0 = body->height;
    cp->unk4 = body->radius;
    cp->unk10 = 1;
    cp->unk14 = scene->index;
    cp->unk18 = -1;
    cp->unk8 = 0.2f;
    cp->unk2C = 0x1000005;
    fn_1_113E0(body);
    obj->objFunc = fn_1_A43C;
}

/* Object func of the scene kind 8 prop (index 0..3): drop in, roll around under the COM-like steering, fall off
 * and bounce. `cpuState` 0 start (stand-in racerNo >= 4 jumps ahead), 1 wait for intro flag 7, 2 enable body,
 * 3 play; `unk330` marks the fall (knocked out below the floor). */
void fn_1_A43C(OMOBJ *obj)
{
    M771SCENE *scene = obj->data;
    M771SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    s32 shadow = scene->shadowModel;
    s32 landed = 0;
    extern f32 lbl_1_rodata_358;
    extern f32 lbl_1_rodata_270;
    f32 velX;
    f32 velZ;
    f32 step;
    f32 rate;
    f32 speed;
    f32 want;
    f32 invScale = lbl_1_rodata_358;
    f32 turn = lbl_1_rodata_270;

    Vec effectPos;

    scene2->unk1D0 = scene->hitFlag;
    scene->hitFlag = 0;
    switch (scene->cpuState) {
        case 0:
            if ((u32)scene2->racerNo >= 4) {
                scene->cpuState = 2;
                scene2->pos.y -= 200.0;
                scene2->body.active |= 1;
                Hu3DModelAttrReset(model, 1);
                break;
            }
            scene->cpuState++;
            scene2->pos.y += 1000.0;
        case 1:
            if (fn_1_1004(7) == 0) {
                break;
            }
            scene->cpuState++;
            scene2->vel.y = -16.666666f;
            Hu3DModelAttrReset(model, 1);
        case 2:
            scene->cpuState++;
            scene2->body.active |= 1;
        case 3:
            if (scene->unk330 != 0) {
                scene2->vel.x *= 0.97;
                scene2->vel.z *= 0.97;
                if (Hu3DMotionEndCheck(shadow) != 0 || fn_1_1004(10) != 0) {
                    scene->cpuState++;
                    scene2->body.active = 0;
                    scene2->colEnable = 0;
                    scene2->param.unk2C = 0;
                    scene2->body.lastPos = scene2->pos;
                    Hu3DModelAttrSet(shadow, 1);
                }
            } else if (fn_1_1004(10) != 0) {
                scene->cpuState++;
                scene2->vel.x = scene2->vel.y = scene2->vel.z = 0.0f;
                if ((u32)scene2->racerNo < 4) {
                    scene2->pos = lbl_1_rodata_2EC[scene->index];
                    scene2->pos.y += scene2->body.radius;
                    scene2->rot.x = scene2->rot.y = 0.0f;
                    scene2->rot.z = 90.0f;
                }
                scene2->body.active = 0;
                scene2->colEnable = 0;
                scene2->param.unk2C = 0;
                scene2->body.lastPos = scene2->pos;
                break;
            }
            speed = scene2->speed;
            velX = scene2->vel.x;
            velZ = scene2->vel.z;
            want = sqrtf(velX * velX + velZ * velZ) / invScale;
            if (want < speed) {
                want = speed;
            }
            if (want >= 0.05) {
                if (speed >= 0.05) {
                    rate = 0.02 * want;
                    step = fn_1_52CC(scene2->rot.y, scene2->dir, rate);
                    turn = fabsf(fn_1_53E8(step, scene2->rot.y)) / 3.0;

                    scene2->rot.y = step;
                }
                rate = scene2->rot.y;
                step = speed * invScale;
                velX = step * sin((M_PI * rate) / 180.0);
                velZ = step * cos((M_PI * rate) / 180.0);
                scene2->vel.x = scene2->vel.x + 0.05 * (velX - scene2->vel.x);
                scene2->vel.z = scene2->vel.z + 0.05 * (velZ - scene2->vel.z);
            } else {
                scene2->vel.x *= 0.98;
                scene2->vel.z *= 0.98;
            }
            if (scene2->hitObj == NULL) {
                scene2->vel.y -= 1.0896277777777779;
            } else if (scene2->ground != NULL) {
                scene2->vel.y = -8.717022f;
                landed = 1;
            } else {
                if (scene->unk330 == 0 && scene2->alive == 0 && scene2->pos.y < -50.0) {
                    scene->unk330 = 1;
                    scene2->vel.y = -1.0896277f;
                    landed = 1;
                    effectPos = scene2->pos;
                    effectPos.y += 45.0;
                    fn_1_EB20(&effectPos, 75.0f, 0xF);
                    Hu3DModelAttrSet(model, 1);
                    Hu3DModelAttrReset(shadow, 1);
                    Hu3DModelAttrReset(shadow, 0x40000002);
                    fn_1_428C(0x73E, (s32)&scene2->pos);
                }
                if (landed == 0 && scene2->vel.y < 0.0) {
                    scene2->vel.y = -0.3 * scene2->vel.y;
                    if (scene2->vel.y < 1.6666666666666667) {
                        scene2->vel.y = 0.0f;
                        landed = 1;
                    }
                    if ((u32)scene2->racerNo == 0) {
                        HuAudFXPlay(0x740);
                        if (scene->shown == 0) {
                            fn_1_9698();
                            scene->shown = 1;
                        }
                    }
                }
            }
            velX = scene2->vel.x;
            velZ = scene2->vel.z;
            rate = sqrtf(velX * velX + velZ * velZ) / 120.0;
            scene2->roll = 57.29578f * rate;
            scene2->roll += turn;
            scene2->rot.x += scene2->roll;
            scene->rollSum += fabsf(scene2->roll);
            step = 90.0f;
            if (scene->rollSum >= step) {
                if ((scene->rollSum -= step) >= step) {
                    scene->rollSum = step;

                }
                fn_1_428C(0x73F, (s32)&scene2->pos);
            }
            if (scene2->alive == 0) {
                scene2->speed *= 0.95;
            }
            if ((u32)scene2->racerNo < 4 && landed != 0) {
                fn_1_101C(8);
            }
            PSVECAdd(&scene2->pos, &scene2->vel, &scene2->pos);
            if (scene2->pos.y <= -300.0 + scene2->body.radius) {
                scene2->pos.y = -300.0 + scene2->body.radius;
            }
            break;
    }
}

void fn_1_B940(OMOBJ *obj)
{
    M771WORLD *world = obj->data;
    M774BODY *body;
    M771ENT *ent;
    s32 size;
    s32 i;
    s32 model;

    lbl_1_bss_390 = obj;
    size = sizeof(M771ENT) * 0x34;
    ent = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    world->ents = ent;
    memset(ent, 0, size);
    for (i = 0; i < 0x34; i++, ent++) {
        if (i < 0x32) {
            ent->kind = 0;
            model = fn_1_50B4(0x95000D);
        } else {
            ent->kind = 1;
            model = fn_1_50B4(0x95000E);
        }
        ent->model = model;
        Hu3DModelLayerSet(model, 2);
        Hu3DModelAttrSet(model, 1);
        body = &ent->body.body;
        *(M771ENTBODY *)body = lbl_1_rodata_440;
        body->id += i;
        body->obj = obj;
        body->ignore = obj;
        body->hit = fn_1_C444;
        body->pos = &ent->pos;
        fn_1_113E0(body);
    }
    fn_1_B294();
    obj->objFunc = fn_1_BBF0;
}

/* Creates the collision prop and its model (kind 7 scene object). */
void fn_1_A108(OMOBJ *obj)
{
    static const M771PROPHEAD init = { { 1, 0x40, 3, 0, 0xC, 0, 0, 0, 0, 0, -1, 0 } };
    M771PROP *prop = (M771PROP *)lbl_1_bss_3A8;

    memset(prop, 0, sizeof(M771PROP));
    *(M771PROPHEAD *)prop = init;
    prop->obj = obj;
    prop->model = fn_1_50B4(0x950014);
    Hu3DModelAttrSet(prop->model, 1);
    fn_1_11458((M774BODY *)prop++);
    obj->objFunc = fn_1_A1F4;
}

s32 fn_1_50B4(s32 dataNum)
{
    s32 slot;
    s32 model;

    slot = fn_1_5030(dataNum);
    if (slot >= 0) {
        model = lbl_1_bss_90[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_90[slot] = model;
            return model;
        }
        return Hu3DModelLink(model);
    }
    return -1;
}
s32 fn_1_51BC(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;

    slot = fn_1_5030(dataNum);
    if (slot >= 0) {
        motion = lbl_1_bss_90[slot];
        if (motion == -1) {
            motion = (s16)Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_90[slot] = motion;
            return motion;
        }
        return motion;
    }
    return -1;
}
/* Scene objects and racers. */
void fn_1_6E98(HUPROCESS *objman)
{
    OMOBJ *obj;
    s32 i;

    lbl_1_bss_38C = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_7008);
    fn_1_6FB8(lbl_1_bss_38C);
    omMakeGroupEx(objman, 0, 4);
    for (i = 0; i < 4; i++) {
        obj = lbl_1_bss_37C[i] = omAddObjEx(objman, 0xA, 1, 0xA, 0, fn_1_71A4);
        obj->work[0] = i;
        obj->work[1] = i;
        obj->work[2] = i;
        fn_1_10AC(i, i, GwPlayerConf[i].charNo);
    }
}
void fn_1_6F94(void)
{
    CharModelKill(-1);
}
void fn_1_6FB8(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_32C[i] = NULL;
    }
    lbl_1_bss_328 = 0;
}
/* Racer manager: ticks the racer hit timers. */
void fn_1_7008(OMOBJ *obj)
{
    M774RACER *racer;
    s32 i;

    if (lbl_1_bss_328 == 0) {
        lbl_1_bss_328 = 1;
    }
    for (i = 0; i < 4; i++) {
        racer = lbl_1_bss_32C[i];
        if (racer != NULL) {
            fn_1_70B4(racer);
            if (racer->timerA > 0) {
                racer->timerA--;
            }
            fn_1_8AE8(racer);
        }
    }
}
/* Put a racer in the first free slot of the racer table and place it on its start position. */
void fn_1_70B8(M774RACER *racer)
{
    s32 i;
    s32 slot;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_32C[i] == NULL) {
            lbl_1_bss_32C[i] = racer;
            slot = racer->slot;
            racer->pos = lbl_1_data_214[slot];
            racer->pos.y += racer->body.radius;
            racer->body.lastPos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_244[slot];
            return;
        }
    }
}
void fn_1_71A4(OMOBJ *obj)
{
    M771RACER *data;
    M771RACER *racer;
    M771PARAMS *params;
    M771TUNE *tab;
    M774BODY *body;
    M774COLPARAM *cp;
    s32 racerNo;
    s32 i;
    s32 model;
    s32 playerNo;
    s32 charNo;
    s32 j;
    s32 slot2;
    s32 mot;
    s32 slot;


    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M771RACER), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M771RACER));
    obj->stat |= 0x100;
    racer = data;
    playerNo = obj->work[0];
    data->playerNo = playerNo;
    charNo = GwPlayerConf[playerNo].charNo;
    data->charNo = charNo;
    racerNo = obj->work[1];
    racer->racerNo = racerNo;
    slot = racer->slot = obj->work[2]; // MATCH HACK
    racer->side = 0;
    racer->active = 1;
    racer->camMask = fn_1_1054(racerNo);
    racer->iscom = GwPlayerConf[playerNo].iscom;
    racer->cpuDif = GwPlayerConf[playerNo].dif & 3;
    racer->comState = 0;
    model = CharModelCreate(charNo, 0x10);
    *obj->mdlId = model;
    Hu3DModelCameraSet(model, (u16)racer->camMask);
    Hu3DModelLayerSet(model, 3);
    Hu3DModelShadowSet(model);
    Hu3DModelAttrSet(model, 1);
    CharEffectLayerSet(4);
    for (i = 0; i < 10; i++) {
        mot = CharMotionCreate(charNo, lbl_1_data_168[i]);
        obj->mtnId[i] = mot;
    }
    (void)i; // MATCH HACK

    CharMotionDataClose(charNo);
    racer->motion = -1;
    fn_1_81C4(obj, 3);
    params = &racer->params;
    *params = *(M771PARAMS *)lbl_1_data_2A0;
    tab = lbl_1_data_2F4;
    params->unk0[1] = CharModelHeightGet(charNo);
    for (; tab->charNo >= 0; tab++) {
        if ((u32)tab->charNo == charNo) {
            params->unk50 = tab->value;
            break;
        }
    }
    body = (M774BODY *)racer;
    body->active = 0;
    body->mask = fn_1_1060(racerNo) | 0x10 | 0x80;
    body->type = 0;
    body->id = playerNo;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_808C;
    body->hit = fn_1_8AE4;
    body->pos = &racer->pos;
    body->vel = &racer->vel;
    body->lastPos = *body->pos;
    body->radius = 75.0f;
    body->unk4C = 0.0f;
    body->height = params->unk0[1];
    body->unk54 = 1.0f;
    ((M771RACER *)body)->bodyRacerNo = racer->racerNo;
    ((M771RACER *)body)->colEnable = 1;
    ((M771RACER *)body)->unk64 = 1;
    cp = &((M771RACER *)body)->param;
    cp->unk0 = body->height;
    cp->unk4 = body->radius;
    cp->unk10 = 0;
    cp->unk14 = playerNo;
    cp->unk18 = -1;
    cp->unk8 = 0.2f;
    cp->unk2C = 0x1000005;
    fn_1_113E0(body);
    for (j = 0; j < 4; j++) {
        if (lbl_1_bss_32C[j] == NULL) {
            lbl_1_bss_32C[j] = racer;
            slot2 = racer->slot;
            racer->pos = lbl_1_data_214[slot2];
            racer->pos.y += racer->body.radius;
            racer->body.lastPos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_244[slot2];
            break;
        }
    }
    racer->alive = 1;
    fn_1_9288(racer);
    data->state = 0;
    data->flag1F0 = 1;
    obj->objFunc = fn_1_75D4;
}

/* Per frame update of a racer: runs the state handler, applies the velocity. */
void fn_1_75D4(OMOBJ *obj)
{
    M771RACER *racer;
    M771RACER *racer2;
    M771PARAMS *params;

    racer = obj->data;
    racer2 = racer;
    params = &racer2->params;
    fn_1_9124(racer2);
    fn_1_80E8(racer2);
    racer2->motionEnd = fn_1_8350(obj);
    switch (racer->state) {
        case 0:
            if (fn_1_7728(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 1:
            if (fn_1_77BC(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 2:
            if (fn_1_7BE4(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 3:
            if (fn_1_7DC0(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
    }
    fn_1_815C(obj);
    PSVECAdd(&racer2->pos, &racer2->vel, &racer2->pos);
    fn_1_92B0(racer2);
    fn_1_7ED8(obj);
}
/* State 0: wait for the race (mode 5). */
s32 fn_1_7728(M771RACER *racer)
{
    M771PARAMS *params = &racer->params;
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
    return done;
}
s32 fn_1_77BC(M774RACER *p)
{
    M771PARAMS *params = &p->params;
    s32 done = 0;
    M774RACER *p2;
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
                fn_1_8B04(p);
            } else if (p->active != 0) {
                p2 = p;
                if (fn_1_1094(p2->playerNo) < 0) {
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
            if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                break;
            }
            p->step++;
            p->timer = 0;
            p->timerA = 6000;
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
    fn_1_83DC(p);
    fn_1_8678(p);
    return done;
}

s32 fn_1_7BE4(M774RACER *racer)
{
    M771PARAMS *params = &racer->params;
    s32 done = 0;
    s32 slot;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->timerA = 6000;
        case 1:
            fn_1_83DC(racer);
            fn_1_8678(racer);
            if (fn_1_1004(10) == 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            slot = racer->slot;
            racer->pos = lbl_1_data_254[slot];
            racer->pos.y += racer->body.radius;
            racer->jumping = 0;
            fn_1_E010(racer->racerNo);
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_284[slot];
            racer->rot.x = racer->rot.z = 0.0f;
            racer->body.active = 0;
            racer->body.lastPos = racer->pos;
            racer->colEnable = 0;
            racer->param.unk2C = 0;
            racer->busy = 0;
            fn_1_8104(racer, params->motIdle, 1.0f);
            if (racer->active != 0) {
                M774RACER *p = racer;

                fn_1_10DC(p->playerNo);
            }
        case 2:
            if (MgSeqModeGet() != 8) {
                break;
            }
            if (fn_1_10FC() == 0) {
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

/* State 3: play the win or lose motion according to the race result, then finish. */
s32 fn_1_7DC0(M774RACER *racer)
{
    M771PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_1094(racer->racerNo) >= 0) {
                fn_1_8104(racer, params->motWin, 1.0f);
            } else {
                fn_1_8104(racer, params->motLose, 1.0f);
            }
            if (racer->active != 0) {
                M774RACER *p = racer;

                p->flag1F0 = 0;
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

void fn_1_7ED8(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    racer->unk1E8[1]++;
    if (racer2->attr & 0x40000001) {
        if ((s16)CharMotionShiftIDGet(racer->charNo) < 0) {
            CharModelAttrSet(racer->charNo, 0x40000001);
            racer2->attr &= ~0x40000001;
        }
    }
    if (fn_1_1004(8) == 0 && fn_1_1004(7) != 0) {
        Hu3DModelAttrReset(model, 1);
    }
    if (racer2->busy != 0) {
        if (fn_1_8350(obj) != 0) {
            racer2->busy = 0;
        }
    }
    CharModelVoicePanSet(racer->charNo, fn_1_3DDC(&racer2->pos));
    if (racer->flag1F0 != 0) {
        CharModelVoiceVolSet(racer->charNo, fn_1_3FFC(&racer2->pos));
    }
}
/* Plays a positional sound effect for a racer and queues it for tracking. */
void fn_1_8018(OMOBJ *obj, s32 se)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 handle;

    handle = CharFXPlayPan(racer->charNo, se, fn_1_3DDC(&racer2->pos));
    fn_1_4F14(se, handle, (s32)&racer2->pos, 1, 0);
}
void fn_1_80E8(M774RACER *racer)
{
    racer->reqMotion = -1;
    racer->reqSpeed = 1.0f;
}
void fn_1_8104(M774RACER *racer, s32 motion, f32 speed)
{
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}
void fn_1_8110(M774RACER *racer, s32 motion, f32 speed)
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
void fn_1_815C(OMOBJ *obj)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_81C4(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}
/* Starts racer motion number `motion` (from lbl_1_data_190), -1 clears it. */
void fn_1_81C4(OMOBJ *obj, s32 motion)
{
    M774RACER *racer = obj->data;
    M774RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        racer2->motion = -1;
    } else if (racer2->motion != motion && motion < 11) {
        if (racer2->motion < 0 || fn_1_1004(11) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_190[motion].speed;
        }
        racer2->motion = motion;
        racer2->unk13C = 0;
        mot = obj->mtnId[lbl_1_data_190[motion].index];
        if (mot == -1) {
            racer2->motion = -1;
        }
        attr = lbl_1_data_190[motion].attr;
        racer2->attr = attr;
        attr &= ~0x40000001;
        CharMotionShiftSet(racer->charNo, mot, 0.0f, shift, attr);
        CharMotionSpeedSet(racer->charNo, 1.0f);
        if (attr & 0x40000004) {
            Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
        }
    }
}
/* TRUE when the character motion has ended (or none is playing). */
s32 fn_1_8350(OMOBJ *obj)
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
void fn_1_8AE8(M774RACER *racer)
{
    if (racer->timerB > 0) {
        racer->timerB--;
    }
}
void fn_1_9124(M774RACER *racer)
{
    racer->padDown = 0;
    racer->padBtn = 0;
    racer->dir = 0.0f;
    racer->speed = 0.0f;
}
void fn_1_97CC(void)
{
}
void fn_1_97D0(OMOBJ *obj)
{
    s32 *data = obj->data;

    data[0] = 0;
    obj->objFunc = fn_1_97FC;
}
void fn_1_97FC(OMOBJ *obj)
{
    void *data = obj->data;
}
void fn_1_E714(OMOBJ *obj)
{
}
/* Particle hook of the dust effect (bss_6A0): puffs grow, fade and drift, then are freed. */
void fn_1_E83C(HU3D_MODEL *model, M774PTCLSET *set, Mtx mtx)
{
    M774PTCL *p = set->data;
    s32 i;

    for (i = 0; i < set->count; i++, p++) {
        switch (p->state) {
            case 0:
                p->state++;
                p->scale = 50.0 + 20.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
                p->unk34 = 0.0f;
                p->color.a = 100;
            case 1:
                p->scale += 4.0;
                p->unk34 += 0.008726646192371845;
                p->color.a -= 3;
                if (p->pos.y < -100.0 || p->scale <= 0.0f || p->color.a == 0 || p->color.a > 0xF0) {
                    p->state = -1;
                    p->scale = 0.0f;
                    break;
                }
                PSVECAdd(&p->pos, &p->vel, &p->pos);
                p->vel.x *= 0.98;
                p->vel.y -= 0.03;
                p->vel.z *= 0.98;
                break;
        }
    }
    DCStoreRangeNoSync(set->data, set->count * sizeof(M774PTCL));
    PPCSync();
}

/* Spawns a dust particle in the particle model of a racer. */
void fn_1_EA5C(s32 racerNo, Vec *pos, Vec *vel)
{
    OMOBJ *obj = lbl_1_bss_6A0;
    s16 model = *obj->mdlId;
    M774PTCLSET *set = (M774PTCLSET *)Hu3DData[model].hookData;
    M774PTCL *p = set->data;
    s32 i;

    for (i = 0; i < set->count; i++, p++) {
        if (p->state < 0) {
            p->state = 0;
            p->pos = *(Vec *)racerNo;
            p->vel = *pos;
            break;
        }
    }
}
/* Collision world. */
void fn_1_F6D4(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x12, 0, 0, -1, fn_1_F760);
    lbl_1_bss_6B0 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x4D8, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x4D8);
}
void fn_1_F75C(void)
{
}
void fn_1_F760(OMOBJ *obj)
{
    fn_1_F79C(obj);
    obj->objFunc = fn_1_F954;
}
void fn_1_F79C(OMOBJ *obj)
{
    M774COLWORK *work = obj->data;
    s16 models[10];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M774COLACTOR *actor;
    M774COLPARAM *param;
    M774COLBODY *b;

    for (i = 0; i < 0x12C; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            b->colId = nDyn++;
        }
    }
    for (i = 0; i < 10; i++) {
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
            param->hit = fn_1_112D4;
            param->body = b;
            ColMapActorParamSet(param, b->colId);
        }
    }
    for (i = 0; i < 10; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            ColMapMaskSet(b->meshId, b->mask);
        }
    }
}

extern s32 fn_1_10188(M774BODY *a, M774BODY *b);
extern s32 fn_1_10590(M774BODY *body, M774RING *ring);
extern s32 fn_1_10870(M774BODYEXT *ext, M774WALL *wall);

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
    M774BODYEXT *stat[10];
} M774BODYSLOTS;

extern void fn_800821B0(void);
extern void ColMapActorExec(void);
extern void ColMapActorPosSet(Vec *pos, s32 id);
extern void ColMapActorPosGet(Vec *pos, s32 id);

/* Collision world step: ground carry-over, ColMap actors, body vs body, body vs ring/wall, then body update callbacks. */
void fn_1_F954(OMOBJ *obj)
{
    M774BODYSLOTS *work;
    M774BODYEXT *first;
    M774BODYEXT *hdr2;
    M774BODYEXT *second;
    M774BODYEXT *ext;
    M774BODYEXT *hdr1;
    Vec *pos;
    u32 mask;
    s32 i;
    s32 j;

    work = obj->data;
    for (i = 0; i < 0x12C; i++) {
        first = work->dyn[i];
        if (first != NULL && first->body.kind == 0) {
            first->ground = first->hitObj;
            first->hitObj = NULL;
            first->unk58 = 0;
        }
    }
    for (j = 0; j < 10; j++) {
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
                if (ext->snap != 0) {
                    ext->body.pos->y -= 5.0;
                }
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
                if (ext->hitObj == NULL && ext->snap != 0) {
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
                fn_1_10188(&first->body, &second->body);
            }
        }
        if ((hdr1->body.active & 2U) != 0) {
            continue;
        }
        for (j = 0; j < 10; j++) {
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
                if (fn_1_10590(&first->body, (M774RING *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 11:
                if (fn_1_10870(first, (M774WALL *)second) != 0) {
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

s32 fn_1_10188(M774BODY *a, M774BODY *b)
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

s32 fn_1_10590(M774BODY *body, M774RING *ring)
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

s32 fn_1_10870(M774BODYEXT *ext, M774WALL *wall)
{
    s32 hit;
    f32 vy;
    Vec save;

    hit = fn_1_10A48(&ext->body, (M774PATH *)wall);
    if (hit == 0 && ext->hitObj == NULL && wall->mode != 1) {
        vy = (ext->body.vel != NULL) ? ext->body.vel->y : 0.0;
        if (vy <= 0.0 && ext->ground != NULL) {
            save = *ext->body.pos;
            ext->body.pos->y -= 10.0;
            hit = fn_1_10A48(&ext->body, (M774PATH *)wall);
            if (hit == 0) {
                *ext->body.pos = save;
            }
        }
    }
    if (hit != 0) {
        if (wall->mode != 1) {
            ext->hitObj = (void *)wall->obj;
        } else if (0.0 != wall->scale && ext->body.vel != NULL) {
            fn_1_57A0(ext->body.vel, &wall->surfVel, wall->scale, ext->body.vel);
        }
        if (ext->body.hit != NULL) {
            ((M774HITFUNC)ext->body.hit)(&ext->body, (M774BODY *)wall);
        }
    }
    return hit;
}

/* Pushes a body out of every segment of a wall path (a thick line of the body's radius). Records the push,
 * the contact point and the reflected velocity in the path; returns 1 if any segment was hit. */
s32 fn_1_10A48(M774BODY *body, M774PATH *path)
{
    s32 ax1 = lbl_1_data_780[path->axis];
    s32 ax2 = lbl_1_data_78C[path->axis];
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
        fn_1_110FC(path);
        path->ready = 1;
    }
    pos = &body->pos->x;
    oldPos = &body->lastPos.x;
    prev = *body->pos;
    path->push.x = 0.0f;
    path->push.y = 0.0f;
    path->push.z = 0.0f;
    push = &path->push;
    vel = (f32 *)body->vel;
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
void fn_1_110FC(M774PATH *path)
{
    s32 ax1 = lbl_1_data_780[path->axis];
    s32 ax2 = lbl_1_data_78C[path->axis];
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

void fn_1_112D4(M774COLACTOR *actor, M774COLBODY *arg)
{
    M774COLBODY *body = arg;
    OMOBJ *obj;
    M774COLWORK *work;
    M774HIT *hit;
    M774COLBODY *st;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_6B0;
        work = obj->data;
        hit = &actor->hit[actor->hitIdx];
        for (i = 0; i < 10; i++) {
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

/* Body table: 0x14 dynamic slots followed by 0x50 static slots. */
s32 fn_1_113E0(M774BODY *body)
{
    OMOBJ *obj = lbl_1_bss_6B0;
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
s32 fn_1_11458(M774BODY *body)
{
    OMOBJ *obj = lbl_1_bss_6B0;
    M774COLWORK *work = (M774COLWORK *)obj->data;
    M774COLBODY **p = work->stat;
    s32 i;

    for (i = 0; i < 10; i++, p++) {
        if (*p == NULL) {
            *p = (M774COLBODY *)body;
            return i + 0x12C;
        }
    }
    return -1;
}
void fn_1_114D0(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_6B0;
    M774COLWORK *work = obj->data;

    if (idx >= 0) {
        if (idx < 0x12C) {
            work->dyn[idx] = NULL;
        }
        idx -= 0x12C;
        if (idx < 10) {
            work->stat[idx] = NULL;
        }
    }
}
M774BODY *fn_1_11534(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_6B0;
    M774COLWORK *work = (M774COLWORK *)obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 0x12C) {
        return (M774BODY *)work->dyn[idx];
    }
    idx -= 0x12C;
    if (idx < 0xA) {
        return (M774BODY *)work->stat[idx];
    }
    return NULL;
}
/* Scene objects described by lbl_1_data_42C. */
void fn_1_96E4(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M774DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_49C;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_97D0);
    lbl_1_bss_69C = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_42C; desc->count != -1; desc++) {
        fn_1_9810(objman, desc);
    }
}
#pragma dont_inline on
void fn_1_9810(HUPROCESS *objman, M774DESC *desc)
{
    OMOBJ *obj;
    s32 model;
    M774SCENE *work;
    M774SCENE *work2;
    M774MOT *mot;
    s32 dataNum;
    s32 i;
    s32 j;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 0xC, 0, desc->func);
        fn_1_9A68(obj);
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
        for (j = 0; j < 12; j++) {
            obj->mtnId[j] = -1;
        }
        if (desc->dataNum >= 0) {
            if (desc->type != 0) {
                model = fn_1_50B4(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 12; mot++) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = fn_1_51BC(model, dataNum);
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
void fn_1_9A68(OMOBJ *obj)
{
    s32 i;
    OMOBJ **p;

    p = lbl_1_bss_49C;
    for (i = 0; i < 0x80; i++, p++) {
        if (*p == NULL) {
            *p = obj;
            break;
        }
    }
}
/* Find the scene object with the given kind and index. */
OMOBJ *fn_1_9ABC(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **p;
    M774SCENE *work;
    s32 i;

    p = lbl_1_bss_49C;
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
void fn_1_2F58(s32 mask)
{
    OMOBJ *obj = lbl_1_bss_314;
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

/* Returns 1 if any camera in mask has an active motion. */
s32 fn_1_33F8(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_314;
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
/* Sound queue manager (bss_498). */
void fn_1_3A28(HUPROCESS *objman, void *data)
{
    OMOBJ *obj;
    M774SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_3AC4);
    lbl_1_bss_310 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M774SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M774SNDWORK));
    work->table = data;
    fn_1_3B2C(obj);
}
void fn_1_3AC4(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_310->data;

    fn_1_3B84(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}
void fn_1_3B2C(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_310->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->active = -1;
    }
}
void fn_1_3B84(OMOBJ *obj)
{
    M774SNDWORK *work = lbl_1_bss_310->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active != -1) {
            if (HuAudFXStatusGet(snd->active) != 2) {
                snd->active = -1;
            } else {
                if (snd->d != 0) {
                    HuAudFXPanning(snd->active, (s16)fn_1_3E08(snd->c, (Vec *)snd->f));
                }
                if (snd->e != 0) {
                    HuAudFXVolSet(snd->active, (s16)fn_1_4028(snd->c, (Vec *)snd->f));
                }
            }
        }
    }
}
void fn_1_3C54(void (*hook)(OMOBJ *obj))
{
    M774SNDWORK *work;

    if (lbl_1_bss_310 != NULL) {
        work = lbl_1_bss_310->data;
        work->hook = hook;
    }
}
void fn_1_3C94(f32 x)
{
    fn_1_3CC0(1, x);
}
s32 fn_1_3CC0(s32 mask, f32 x)
{
    M774SNDWORK *work;
    M774SNDRANGE *range;
    s32 pan = 0x40;

    if (lbl_1_bss_310 != NULL) {
        work = lbl_1_bss_310->data;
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
s32 fn_1_3DDC(Vec *pos)
{
    return fn_1_3E08(1, pos);
}
s32 fn_1_3E08(s32 mask, Vec *pos)
{
    M774CAMWORK *camWork = lbl_1_bss_314->data;
    M774CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_2504(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_3CC0(mask, x);
}

s32 fn_1_3FFC(Vec *pos)
{
    return fn_1_4028(1, pos);
}
s32 fn_1_4028(s32 mask, Vec *pos)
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

    if (lbl_1_bss_310 != NULL) {
        work = lbl_1_bss_310->data;
        camWork = lbl_1_bss_314->data;
        cam = &camWork->cam[fn_1_2504(mask)];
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
void fn_1_428C(s32 a, s32 b)
{
    fn_1_42C0(1, a, b);
}
/* Play an effect per camera in mask with both pan and volume from the position; returns the last handle. */
s32 fn_1_42C0(s32 mask, s32 effect, s32 pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_4028(bit, (Vec *)pos), fn_1_3E08(bit, (Vec *)pos));
        }
    }
    return handle;
}
void fn_1_4760(s32 a, s32 b)
{
    fn_1_4794(1, a, b);
}
/* Plays a sound effect once per camera in the mask, panned by the position's screen X. Returns the last handle. */
s32 fn_1_4794(s32 mask, s32 effect, s32 pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayPan(effect, fn_1_3E08(bit, (Vec *)pos));
        }
    }
    return handle;
}
void fn_1_49D4(s32 a, s32 b, s32 c, s32 d)
{
    fn_1_4A18(1, a, b, c, d);
}
/* Play an effect per camera in mask and queue it so fn_1_46D0 keeps updating its pan and volume. */
s32 fn_1_4A18(s32 mask, s32 effect, s32 pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_3E08(bit, (Vec *)pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_4028(bit, (Vec *)pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_4F60(bit, effect, handle, pos, panOn, volOn);
        }
    }
    return handle;
}
void fn_1_4F14(s32 a, s32 b, s32 c, s32 d, s32 e)
{
    fn_1_4F60(1, a, b, c, d, e);
}

/* COM steering for one racer (tuning row picked by cpuDif): walks toward the nearest world entry in view, or back to the
 * arena centre when too far out, and writes the smoothed heading and speed to dir/speed. */
void fn_1_8B04(M774RACER *racer)
{
    M771AIPARAM *param = &lbl_1_data_2FC[racer->cpuDif];
    f32 viewDist;
    f32 target;
    f32 distCenter;
    f32 homeAngle;
    f32 unused;
    f32 px;
    f32 pz;
    Vec found;

    viewDist = 200.0 + 800.0 * param->b;
    unused = fn_1_E25C(-1, &racer->pos, racer->rot.y, 180.0f, viewDist, &found);
    target = fn_1_549C(&racer->pos, &found);
    px = racer->pos.x;
    pz = racer->pos.z;
    distCenter = sqrtf(px * px + pz * pz);
    homeAngle = 180.0 * (atan2(-racer->pos.x, -racer->pos.z) / M_PI);
    switch (racer->comState) {
        case 0:
            racer->comState++;
            racer->aiAngle = racer->curAngle = racer->rot.y;
            racer->aiSpeed = racer->curSpeed = 0.0f;
        case 1:
            racer->comState++;
            racer->aiTimer = 60.0 + (s32)(60.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF)));
            racer->range = 410.0f;
            racer->range = racer->range - 75.0 * param->a;
            viewDist = 100.0 * param->a;
            racer->range = racer->range - viewDist * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
            viewDist = 1.0 - param->b;
            racer->jitter = viewDist * (0.000030517578125 * (f32)((u16)frand() - 32768));
            racer->turnRate = 0.0f;
            racer->turnRate = racer->turnRate + 0.1 * param->b;
            viewDist = 0.15 * param->b;
            racer->turnRate = racer->turnRate + viewDist * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
        case 2:
            if (racer->alive == 0) {
                racer->comState++;
                racer->aiSpeed = 0.0f;
                break;
            }
            target = target + 20.0 * racer->jitter;
            if (distCenter < racer->range) {
                racer->aiAngle = target;
                racer->aiSpeed = 1.0f;
            } else {
                racer->aiAngle = fn_1_52CC(homeAngle, target, racer->turnRate);
                racer->aiSpeed = 1.0f;
            }
            if (--racer->aiTimer <= 0) {
                racer->comState--;
            }
            break;
    }
    racer->curAngle = fn_1_52CC(racer->curAngle, racer->aiAngle, 0.4 * param->c);
    racer->curSpeed = racer->curSpeed + param->c * (0.4 * (racer->aiSpeed - racer->curSpeed));
    racer->dir = racer->curAngle;
    racer->speed = racer->curSpeed;
}

/* Queue a sound request in the first free slot. */
void fn_1_4F60(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f)
{
    M774SNDWORK *work = lbl_1_bss_310->data;
    M774SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active == -1) {
            snd->active = c;
            snd->b = b;
            snd->c = a;
            snd->d = e;
            snd->e = f;
            snd->f = d;
            return;
        }
    }
}

/* Interpolates angle a toward b by t along the shortest way, result in [0, 360). */
f32 fn_1_52CC(f32 a, f32 b, f32 t)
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
void fn_1_AF08(OMOBJ *obj)
{
    M771SCENE *scene = obj->data;
    M771SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    s32 shadow = scene->shadowModel;
    f32 rx = scene2->rot.x;
    f32 ry;
    f32 rz;
    f32 diff;
    f32 rxMod;
    f32 rxMod2;
    f32 ryMod;
    f32 ryMod2;
    f32 rzMod;
    f32 rzMod2;
    f32 y;
    f64 absDiffD;
    f32 absDiff;
    f32 absDiff2;

    rxMod = fmod(rx, 360.0);
    rxMod2 = rxMod;
    scene2->rot.x = rxMod2;
    ry = scene2->rot.y;
    ryMod = fmod(ry, 360.0);
    ryMod2 = ryMod;
    scene2->rot.y = ryMod2;
    rz = scene2->rot.z;
    rzMod = fmod(rz, 360.0);
    rzMod2 = rzMod;
    scene2->rot.z = rzMod2;
    y = scene2->pos.y - scene2->body.radius;
    if (y < -50.0) {
        scene2->alive = 0;
    }
    diff = fn_1_53E8(scene2->rot.z, 0.0f);
    absDiffD = __fabs(diff);
    absDiff = absDiffD;

    absDiff2 = absDiff;
    if (absDiff2 < 45.0) {
        y += 60.0;
    } else {
        y += 85.0;
    }
    Hu3DModelPosSet(model, scene2->pos.x, y, scene2->pos.z);
    Hu3DModelRotSetV(model, &scene2->rot);
    Hu3DModelPosSet(shadow, scene2->pos.x, y, scene2->pos.z);
    Hu3DModelRotSet(shadow, 0.0f, scene2->rot.y, 0.0f);
    scene->unk1E4++;
}

f32 fn_1_85A0(f32 angle, f32 target)
{
    f32 step = 15.0f;
    f32 diff = fn_1_53E8(angle, target);
    f32 delta;

    if (fabsf(diff) < step) {
        if (diff > 0.0) {
            delta = -step;
        } else {
            delta = step;
        }
        angle += delta;
    }
    return angle;
}
static inline f32 M771AngleAvoid(f32 angle, f32 target)
{
    f32 step = 15.0f;
    f32 diff = fn_1_53E8(angle, target);

    if (fabsf(diff) < step) {
        angle += diff > 0.0 ? -step : step;
    }
    return angle;
}

void fn_1_8678(M774RACER *racer)
{
    f32 floorY = -500.0f;
    void *hitObj = racer->hitObj;
    M771PARAMS *params = &racer->params;
    f32 speed;
    f32 ang;
    s32 motion;
    M774RACER *p;
    Vec dust;

    if (racer->alive != 0) {
        return;
    }
    if (racer->jumping == 0) {
        if (hitObj != NULL) {
            return;
        }
        if (racer->landed != 0) {
            racer->pos.y -= 10.0;
            return;
        }
        racer->body.active |= 1;
        speed = 9.166667f;
        ang = 180.0 * (atan2(racer->pos.x, racer->pos.z) / M_PI);
        ang = M771AngleAvoid(ang, 135.0f);
        ang = M771AngleAvoid(ang, 220.0f);
        racer->vel.x = speed * sin(M_PI * ang / 180.0);
        racer->vel.z = speed * cos(M_PI * ang / 180.0);
        racer->vel.y = 10.0f;
        racer->jumping = 1;
        fn_1_E04C(racer->racerNo, ang, 1.0f);
        return;
    }
    racer->vel.y -= 1.6666666666666667;
    if (racer->vel.y < 0.0 && (racer->pos.y <= floorY || hitObj != NULL)) {
        motion = params->unk3C[2];
        racer->reqMotion = motion;
        racer->reqSpeed = 1.0f;
        racer->landed = 1;
        racer->busy = 1;
        if (racer->active != 0) {
            p = racer;
            omVibrate(p->playerNo, 20, 20, 0);
        }
        if (racer->active == 0) {
            dust = racer->pos;
            dust.y += 10.0;
            CharEffectDustCreate(-1, 1.0f, &dust);
        }
        racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
        racer->jumping = 0;
    }
}

/* Shortest signed angle from a to b, in [-180, 180]. */
f32 fn_1_53E8(f32 a, f32 b)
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
/* Heading (degrees) from a toward b in the XZ plane. */
f32 fn_1_549C(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}
/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */
f32 fn_1_5538(Vec *a, Vec *b)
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
f32 fn_1_5634(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}
/* Linear interpolation of two vectors. */
#pragma dont_inline on
void fn_1_57A0(Vec *a, Vec *b, f32 t, Vec *out)
{
    out->x = a->x + t * (b->x - a->x);
    out->y = a->y + t * (b->y - a->y);
    out->z = a->z + t * (b->z - a->z);
}
#pragma dont_inline reset

void fn_1_B188(s32 kind, s32 owner, Vec *pos)
{
    OMOBJ *obj = lbl_1_bss_390;
    M771WORLD *world = obj->data;
    M771ENT *ent = world->ents;
    s32 i;
    s32 want;

    want = kind;
    if (want == 2) {
        want = 0;
    }
    for (i = 0; i < 0x34; i++, ent++) {
        if (ent->kind == want && ent->active == 0) {
            ent->active++;
            ent->kind = kind;
            ent->owner = owner;
            ent->pos = *pos;
            Hu3DModelCameraSet(ent->model, fn_1_1054(owner));
            Hu3DModelLayerSet(ent->model, 2);
            if (kind != 2) {
                M774BODY *body = &ent->body.body;

                body->active |= 1;
                body->mask = fn_1_1060(owner) | 0x80;
            }
            break;
        }
    }
}

/* Places the initial world entries: a ring of 15 at radius 260, a ring of 20 at radius 480 (skipping every fifth
 * pair), one kind 1 entry at the centre, and one more at height 100 for owner 4. */
void fn_1_B294(void)
{
    s32 owner = 0;
    s32 kind = 0;
    s32 count = 15;
    s32 i;
    f32 angle;
    f32 radius;
    Vec pos;

    pos.y = 1000.0f;
    radius = 260.0f;
    for (i = 0; i < count; i++) {
        angle = (360.0 / (f32)count) * (0.5 + (f32)i);
        pos.x = radius * sin((M_PI * angle) / 180.0);
        pos.z = radius * cos((M_PI * angle) / 180.0);
        fn_1_B188(kind, owner, &pos);
    }
    owner = 0;
    kind = 0;
    count = 20;
    radius = 480.0f;
    for (i = 0; i < count; i++) {
        if (count / 8 == i % (count / 4)) {
            continue;
        }
        angle = (360.0 / (f32)count) * (0.5 + (f32)i);
        pos.x = radius * sin((M_PI * angle) / 180.0);
        pos.z = radius * cos((M_PI * angle) / 180.0);
        fn_1_B188(kind, owner, &pos);
    }
    kind = 1;
    pos.x = 0.0f;
    pos.z = 0.0f;
    fn_1_B188(kind, owner, &pos);
    owner = 4;
    kind = 0;
    pos.x = 0.0f;
    pos.y = 100.0f;
    pos.z = 0.0f;
    fn_1_B188(kind, owner, &pos);
}

/* Update of the world object (bss_390): runs the state machine of every entry. `active` is the state: 1 spawn,
 * 2 wait for the drop, 3 fall and bounce, 10 idle on the ground, 20/21/22 pick-up pop and trail (kind 2 trail
 * pieces are spawned), 30/31 fly to the owner's HUD, 40/41 thrown to the centre arc. Entry kind 2 is the trail,
 * owner >= 4 is the stand-in. */
static inline void M771HudTarget(s32 owner, Vec *out)
{
    s32 mask;
    M774CAM *cam;
    f32 viewX;
    f32 viewW;
    f32 widthScale;
    f32 dx;
    Vec v;

    mask = fn_1_1054(owner);
    cam = fn_1_2570(mask);
    viewX = cam->viewport[0];
    viewW = cam->viewport[2];
    widthScale = viewW / 640.0;
    fn_1_F674(owner, &v.x, &v.y);
    dx = 1.1111111111111112 * v.x - (viewX + viewW / 2.0f);
    v.x = 288.0 + (576.0f * widthScale) * (dx / viewW);
    v.y -= 10.0;
    v.z = 750.0f;
    Hu3D2Dto3D(&v, (s16)mask, out);
}

void fn_1_BBF0(OMOBJ *obj)
{
    M771WORLD *world = obj->data;
    M771ENT *ent = world->ents;
    extern f32 lbl_1_rodata_434;
    f32 scale;
    f32 top = lbl_1_rodata_434;
    s32 i;
    s32 done;
    Vec *vec;
    Vec p;


    if (fn_1_1004(10) != 0) {
        for (i = 0; i < 0x34; i++, ent++) {
            ent->body.body.active &= ~1;
            Hu3DModelAttrSet(ent->model, 1);
        }
        return;
    }
    for (i = 0; i < 0x34; i++, ent++) {
        done = 0;
        switch (ent->active) {
            case 1:
                vec = &ent->rot;
                vec->x = vec->y = vec->z = 0.0f;
                vec = &ent->vel;
                vec->x = vec->y = vec->z = 0.0f;
                ent->scale = 1.0f;
                if (ent->kind == 2) {
                    ent->active = 30;
                    ent->rot.y = 180.0f;
                    ent->visible = 1;
                    Hu3DModelAttrReset(ent->model, 1);
                    break;
                }
                if (ent->owner >= 4) {
                    ent->active = 10;
                    ent->visible = 1;
                    ent->body.body.radius += 40.0;
                    Hu3DModelAttrReset(ent->model, 1);
                    break;
                }
                ent->active++;
            case 2:
                if (fn_1_1004(5) == 0) {
                    break;
                }
                ent->active++;
                ent->vel.y = -16.666666f;
                ent->visible = 1;
                Hu3DModelAttrReset(ent->model, 1);
            case 3:
                ent->vel.y -= 1.0896277777777779;
                if (ent->pos.y > top) {
                    break;
                }
                ent->pos.y = top;
                if (ent->vel.y > 0.0) {
                    break;
                }
                ent->vel.y = -0.3 * ent->vel.y;
                if (ent->vel.y > 1.6666666666666667) {
                    break;
                }
                ent->active = 10;
                ent->vel.y = 0.0f;
                fn_1_101C(6);
            case 10:
                if (ent->hit != 0) {
                    fn_1_428C(0x739, (s32)&ent->pos);
                    if (ent->owner >= 4) {
                        ent->active = 40;
                    } else {
                        ent->active = 20;
                    }
                }
                break;
            case 20:
                ent->scale += 0.1;
                ent->pos.y += 30.0;
                if (ent->scale < 1.5) {
                    break;
                }
                ent->active++;
            case 21:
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
                ent->count = 5;
                ent->count2 = 2;
            case 22:
                if (--ent->count2 > 0) {
                    break;
                }
                ent->scale -= 0.05;
                ent->count2 = 8;
                fn_1_B188(2, ent->owner, &ent->pos);
                if (--ent->count > 0) {
                    break;
                }
                done = 1;
                break;
            case 30:
                ent->active++;
                ent->t = 0.0f;
                ent->startPos = ent->pos;
                Hu3DModelLayerSet(ent->model, 7);
            case 31:
                ent->rot.y += 10.0;
                ent->t += 0.035;
                M771HudTarget(ent->owner, &ent->endPos);

                fn_1_57A0(&ent->startPos, &ent->endPos, ent->t, &ent->pos);
                if (ent->t < 1.0) {
                    break;
                }
                fn_1_F5A0(ent->owner, 1);
                HuAudFXPlay(lbl_1_data_610[ent->owner]);
                done = 1;
                break;
            case 40:
                ent->active++;
                ent->count = fn_1_57F8(&ent->pos, &lbl_1_data_620, 0.27240694f, 3000.0f, &ent->vel);
            case 41:
                ent->vel.y -= 0.27240694444444447;
                if (ent->count < 25) {
                    fn_1_101C(3);
                }
                if (--ent->count > 0) {
                    break;
                }
                fn_1_101C(4);
                done = 1;
                break;
        }
        if (done != 0) {
            ent->active = 0;
            ent->visible = 0;
            Hu3DModelAttrSet(ent->model, 1);
            if (ent->kind == 2) {
                ent->kind = 0;
            }
            if (ent->owner >= 4) {
                ent->body.body.radius -= 40.0;
            }
        }
        if (ent->active != 0) {
            PSVECAdd(&ent->pos, &ent->vel, &ent->pos);
        }
        if (ent->visible != 0) {
            p = ent->pos;
            if (ent->kind != 0) {
                p.y -= 30.0;
            }
            Hu3DModelPosSetV(ent->model, &p);
            Hu3DModelRotSetV(ent->model, &ent->rot);
            scale = ent->scale;
            Hu3DModelScaleSet(ent->model, scale, scale, scale);
        }
    }
}
/* Launch velocity for a ballistic arc from start to end; returns the flight time in frames (1 if none). */
s32 fn_1_57F8(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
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

typedef struct M771ProjRatios {
    f32 start;
    f32 end;
} M771ProjRatios;


void fn_1_5E98(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
void fn_1_603C(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
void fn_1_654C(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest);

s32 fn_1_5B64(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest)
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
        fn_1_5E98(secondStart, &secondDirection, firstStart, 0, secondClosest, &ratio);
    } else if (secondLengthSquared < 0.010000001f) {
        *secondClosest = *secondStart;
        fn_1_5E98(firstStart, &firstDirection, secondStart, 0, firstClosest, &ratio);
    } else {
        PSVECSubtract(secondStart, firstStart, &offset);
        directionDot = -PSVECDotProduct(&firstDirection, &secondDirection);
        denominator = (firstLengthSquared * secondLengthSquared) - (directionDot * directionDot);
        if (fabs(denominator) < 0.10000000149011612) {
            fn_1_603C(firstStart, firstEnd, &firstDirection, secondStart, secondEnd, &secondDirection, firstClosest,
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
                fn_1_654C(firstStart, &firstDirection, secondStart, &secondDirection, firstRatio, secondRatio,
                    firstClosest, secondClosest);
            }
        }
    }
    return PSVECSquareDistance(firstClosest, secondClosest) < 0.010000001f;
}

void fn_1_5E98(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio)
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

void fn_1_603C(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest)
{
    Vec secondEndProjection;
    M771ProjRatios ratios;
    f32 middleRatio;

    fn_1_5E98(firstStart, firstDirection, secondStart, 1, firstClosest, &ratios.start);
    fn_1_5E98(firstStart, firstDirection, secondEnd, 1, &secondEndProjection, &ratios.end);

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

        fn_1_5E98(secondStart, secondDirection, firstClosest, 1, secondClosest, &middleRatio);
    }
}

/* Closest points of two segments when the unclamped closest points of the infinite lines fall outside them:
 * clamps each ratio and re-projects the other point until both lie on their segment. */
void fn_1_654C(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest)
{
    if ((firstRatio < 0.0f || firstRatio > 1.0f) && (secondRatio < 0.0f || secondRatio > 1.0f)) {
        firstRatio = (0.0f > (1.0f < firstRatio ? 1.0f : firstRatio) ? 0.0f : (1.0f < firstRatio ? 1.0f : firstRatio));
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_5E98(secondStart, secondDirection, firstClosest, 1, secondClosest, &secondRatio);
        if (secondRatio < 0.0f || secondRatio > 1.0f) {
            secondRatio = (0.0f > (1.0f < secondRatio ? 1.0f : secondRatio) ? 0.0f : (1.0f < secondRatio ? 1.0f : secondRatio));
            PSVECScale(secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            fn_1_5E98(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
            fn_1_5E98(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
        }
    } else if (firstRatio < 0.0f || firstRatio > 1.0f) {
        firstRatio = (0.0f > (1.0f < firstRatio ? 1.0f : firstRatio) ? 0.0f : (1.0f < firstRatio ? 1.0f : firstRatio));
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_5E98(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
    } else if (secondRatio < 0.0f || secondRatio > 1.0f) {
        secondRatio = (0.0f > (1.0f < secondRatio ? 1.0f : secondRatio) ? 0.0f : (1.0f < secondRatio ? 1.0f : secondRatio));
        PSVECScale(secondDirection, secondClosest, secondRatio);
        PSVECAdd(secondClosest, secondStart, secondClosest);
        fn_1_5E98(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
    }
}

/* Starts scene object motion number `motion` (from its description), -1 clears it. */
void fn_1_9B44(OMOBJ *obj, s32 motion)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model;
    s32 mot;
    M774MOT *m;
    u32 attr;

    if (motion == -1) {
        scene2->motion = -1;
    } else if (scene2->motion != motion && motion < 12) {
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
            if (scene2->motion < 0 || 0.0 == m->speed || fn_1_1004(11) != 0) {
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
/* Applies the scene object transform to its model. */
void fn_1_9E40(OMOBJ *obj)
{
    M774SCENE *scene = obj->data;
    M774SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    f32 rx = scene2->rot.x;
    f32 ry;
    f32 rz;
    f32 rxMod;
    f32 rxMod2;
    f32 ryMod;
    f32 ryMod2;
    f32 rzMod;
    f32 rzMod2;

    rxMod = fmod(rx, 360.0);
    rxMod2 = rxMod;
    scene2->rot.x = rxMod2;
    ry = scene2->rot.y;
    ryMod = fmod(ry, 360.0);
    ryMod2 = ryMod;
    scene2->rot.y = ryMod2;
    rz = scene2->rot.z;
    rzMod = fmod(rz, 360.0);
    rzMod2 = rzMod;
    scene2->rot.z = rzMod2;
    Hu3DModelPosSetV(model, &scene2->pos);
    Hu3DModelRotSetV(model, &scene2->rot);
    scene->unk1E4++;
}
/* Reads the position and rotation of a named object in a model (either output may be NULL). */
void fn_1_9FB0(s32 model, char *name, Vec *pos, Vec *rot)
{
    M774HSFOBJ *hobj = (M774HSFOBJ *)Hu3DModelObjPtrGet(model, name);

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
void fn_1_A05C(OMOBJ *obj)
{
}
void fn_1_A1F4(OMOBJ *obj)
{
}

/* Returns the mask of all four player cameras. */
#pragma dont_inline on
u32 fn_1_1054(s32 player)
{
    return 0xFFFF;
}
#pragma dont_inline reset

/* Returns the mask of all four players. */
#pragma dont_inline on
u32 fn_1_1060(s32 player)
{
    return 0xF;
}
#pragma dont_inline reset

/* Marks player idx as ready. */
void fn_1_10DC(s32 idx)
{
    idx &= 3;
    lbl_1_bss_64[idx] = 1;
}

/* Returns 1 when all four players are ready. */
s32 fn_1_10FC(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_64[i] == 0) {
            return 0;
        }
    }
    return 1;
}

/* Picks the requested motion and speed of a racer from its state and its run input. */
void fn_1_83DC(M771RACER *racer)
{
    M771PARAMS *params = &racer->params;
    s32 motFast;
    M771RACER *racer2;
    s32 motWalk;
    s32 motRun;
    s32 motIdle;
    f32 speedWalk;
    f32 speedFast;
    f32 run;
    f64 limit;

    if (racer->jumping != 0) {
        return;
    }
    if (racer->alive == 0) {
        if (racer->busy == 0) {
            motIdle = params->motIdle;
            racer->reqMotion = motIdle;
            racer->reqSpeed = 1.0f;
        }
        return;
    }
    if (fn_1_E198(racer->racerNo) != 0) {
        if (racer->timerB == 0) {
            if (racer->active != 0) {
                racer2 = racer;
                omVibrate(racer2->playerNo, 12, 4, 4);
            }
            racer->timerB = 30;
        } else {
            racer->timerB++;
        }
    }
    speedWalk = params->speedWalk;
    speedFast = params->speedFast;
    motWalk = params->motWalk;
    motRun = params->motRun;
    motFast = params->motFast;
    racer->unk1EC = fn_1_E140(racer->racerNo);
    run = 0.1 * racer->unk1EC;
    if (run >= 0.03) {
        if (racer->motion == motFast) {
            limit = 0.45;
        } else {
            limit = 0.5;
        }
        if (run < limit) {
            racer->reqMotion = motRun;
            racer->reqSpeed = run * speedWalk;
        } else {
            racer->reqMotion = motFast;
            racer->reqSpeed = run * speedFast;
        }
    } else {
        racer->reqMotion = motWalk;
        racer->reqSpeed = 1.0f;
    }
}

/* Copies the player's position from its world racer and keeps it on the ground. */
void fn_1_92B0(M771RACER *racer)
{
    Vec pos;
    Vec rot;

    if ((racer->alive = fn_1_E088(racer->racerNo, &pos, &rot)) != 0) {
        racer->pos = pos;
        racer->pos.y += racer->body.radius;
        racer->rot.y = rot.y;
        fn_1_E04C(racer->racerNo, racer->dir, racer->speed);
    }
}

void fn_1_DE2C(OMOBJ *obj)
{
    struct {
        s32 model;
        M774SCENE *scene;
    } st;
    M774SCENE *base;
    M774SCENE *scene;
    M774SCENE *scene2;
    s32 model;
    f32 rx;
    f32 ry;
    f32 rz;
    f32 rxMod;
    f32 rxMod2;
    f32 ryMod;
    f32 ryMod2;
    f32 rzMod;
    f32 rzMod2;

    base = obj->data;
    st.scene = base;
    st.model = *obj->mdlId;
    scene = obj->data;
    scene2 = scene;
    model = *obj->mdlId;
    rx = scene2->rot.x;
    rxMod = fmod(rx, 360.0);
    rxMod2 = rxMod;
    scene2->rot.x = rxMod2;
    ry = scene2->rot.y;
    ryMod = fmod(ry, 360.0);
    ryMod2 = ryMod;
    scene2->rot.y = ryMod2;
    rz = scene2->rot.z;
    rzMod = fmod(rz, 360.0);
    rzMod2 = rzMod;
    scene2->rot.z = rzMod2;
    Hu3DModelPosSetV(model, &scene2->pos);
    Hu3DModelRotSetV(model, &scene2->rot);
    scene->unk1E4++;
}

/* Number of players whose racer is alive. */
s32 fn_1_DFA0(void)
{
    M771RACER *racer;
    s32 count = 0;
    s32 i;

    for (i = 0; i < 4; i++) {
        racer = lbl_1_bss_394[i];
        if (racer != NULL && racer->alive != 0) {
            count++;
        }
    }
    return count;
}

/* Kills the racer of player idx. */
void fn_1_E010(s32 idx)
{
    M771RACER *racer = lbl_1_bss_394[idx];

    if (racer != NULL) {
        racer->alive = 0;
    }
}

/* Sets the direction and speed of the racer of player idx. */
void fn_1_E04C(s32 idx, f32 dir, f32 speed)
{
    M771RACER *racer = lbl_1_bss_394[idx];

    if (racer != NULL) {
        racer->dir = dir;
        racer->speed = speed;
    }
}


/* Reads the position and rotation of the racer of player idx, returns whether it is alive. */
s32 fn_1_E088(s32 idx, Vec *pos, Vec *rot)
{
    M771RACER *racer = lbl_1_bss_394[idx];
    s32 alive = 0;

    if (racer != NULL) {
        if (pos != NULL) {
            *pos = racer->pos;
            pos->y += 120.0 + -racer->body.radius;
        }
        if (rot != NULL) {
            *rot = racer->rot;
        }
        alive = racer->alive;
    }
    return alive;
}

f32 fn_1_E140(s32 idx)
{
    M771RACER *racer = lbl_1_bss_394[idx];
    f32 v = 0.0f;

    if (racer != NULL) {
        v = racer->unk1EC;
    }
    return v;
}

s32 fn_1_E198(s32 idx)
{
    M771RACER *racer = lbl_1_bss_394[idx];
    s32 v = 0;

    if (racer != NULL) {
        v = racer->unk1D0;
    }
    return v;
}

/* Number of active entries of the world object table. */
s32 fn_1_E1E0(void)
{
    s32 count = 0;
    OMOBJ *obj = lbl_1_bss_390;
    M771WORLD *world;
    M771ENT *ent;
    s32 i;

    if (obj != NULL) {
        world = obj->data;
        ent = world->ents;
        for (i = 0; i < 0x34; i++, ent++) {
            if (ent->active != 0) {
                count++;
            }
        }
    }
    return count;
}

void fn_1_9288(M771RACER *racer)
{
    racer->unk1E8f = 0.0f;
    racer->unk1F0 = 1.0f;
}

M771RACER *fn_1_9334(s32 team, M771RACER *exclude, Vec *from, f32 facing, f32 fov, f32 maxDist, s32 nearest)
{
    M771RACER *nearestPlayer = NULL;
    M771RACER *farPlayer = NULL;
    M771RACER *p;
    f32 minDist = 100000.0f;
    f32 maxFound = 0.0f;
    f32 dx;
    f32 dz;
    f32 val; /* angle to the target, then its distance */
    s32 i;
    f32 mod;

    for (i = 0; i < 4; i++) {
        p = lbl_1_bss_32C[i];
        if (p != NULL) {
            if (p != exclude) {
                if (team == -1 || (u32)p->racerNo == (u32)team) {
                    if (p->alive == 0) {
                        continue;
                    }
                    dx = p->pos.x - from->x;
                    dz = p->pos.z - from->z;
                    if (fov < 180.0) {
                        val = 180.0 * (atan2(dx, dz) / M_PI);
                        mod = fmod(val - facing, 360.0);
                        val = mod;
                        if (val < 0.0f) {
                            val += 360.0f;
                        }
                        if (val > fov && val < 360.0f - fov) {
                            continue;
                        }
                    }
                    val = sqrtf(dx * dx + dz * dz);
                    if (val > maxDist) {
                        continue;
                    }
                    if (val < minDist) {
                        minDist = val;
                        nearestPlayer = p;
                    }
                    if (val > maxFound) {
                        maxFound = val;
                        farPlayer = p;
                    }
                }
            }
        }
    }
    if (nearest != 0) {
        return nearestPlayer;
    }
    return farPlayer;
}

/* Vibrates all four pads. */
void fn_1_9698(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        omVibrate(i, 12, 4, 4);
    }
}


/* Collision hit: a type 1 contact sets the flags of the owner. */
s32 fn_1_AEBC(M774BODY *self, M774BODY *other)
{
    OMOBJ *obj = self->obj;
    M771WORLD *world = obj->data;
    M771RACER *racer = (M771RACER *)world;

    if ((u32)other->type == 1) {
        racer->unk1D0 = world->flag32C = 1;
    }
    return 1;
}


void fn_1_BA94(s32 player, Vec *out)
{
    Vec pos;
    s32 mask = fn_1_1054(player);
    M774CAM *cam = fn_1_2570(mask);
    f32 x = cam->viewport[0];
    f32 w = cam->viewport[2];
    f32 scale = w / 640.0;
    f32 dx;

    fn_1_F674(player, &pos.x, &pos.y);
    dx = 1.1111111111111112 * pos.x - (x + w / 2.0f);
    pos.x = 288.0 + (576.0f * scale) * (dx / w);
    pos.y -= 10.0;
    pos.z = 750.0f;
    Hu3D2Dto3D(&pos, (s16)mask, out);
}

s32 fn_1_C444(M774BODY *self, M774BODY *other)
{
    OMOBJ *obj;
    M771WORLD *world;
    M771ENT *ent;

    if (other->kind == 0) {
        obj = self->obj;
        world = obj->data;
        ent = world->ents;
        ent += self->id;
        ent->hit = 1;
        ent->owner = *(s32 *)((u8 *)other + 0x5C);
        self->active &= ~1;
    }
    return 1;
}

#pragma dont_inline on
void fn_1_92AC(M771RACER *racer)
{
}
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_8AE4(void)
{
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_E718(OMOBJ *obj)
{
}
#pragma dont_inline reset


void fn_1_808C(OMOBJ *obj)
{
    M771RACER *racer = obj->data;
    M771RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    Vec pos;

    fn_1_9158(racer2, model);
}

/* Applies the racer transform to its model and queues it for culling. */
void fn_1_9158(M771RACER *racer, s32 model)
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
    fn_1_92AC(racer);
    y = racer->pos.y - racer->body.radius;
    Hu3DModelPosSet(model, racer->pos.x, y, racer->pos.z);
    Hu3DModelRotSetV(model, &racer->rot);
    Hu3DModelScaleSet(model, 1.0f, racer->unk1F0, 1.0f);
    racer->unk13C++;
}

f32 fn_1_E25C(s32 kind, Vec *from, f32 facing, f32 fov, f32 maxDist, Vec *out)
{
    OMOBJ *obj;
    M771WORLD *world;
    M771ENT *ent;
    M771ENT *nearest = NULL;
    f32 best = 100000.0f;
    f32 dx;
    f32 dz;
    f32 val; /* angle to the target, then its distance */
    s32 i;
    f32 mod;

    obj = lbl_1_bss_390;
    if (obj != NULL) {
        world = obj->data;
        ent = world->ents;
        for (i = 0; i < 0x34; i++, ent++) {
            if (ent->active != 0 && ((u32)ent->body.body.active & 1) != 0 && ent->kind >= 0 && ent->kind <= 1) {
                if (ent->kind == kind || kind == -1) {
                    dx = ent->pos.x - from->x;
                    dz = ent->pos.z - from->z;
                    if (fov < 180.0) {
                        val = 180.0 * (atan2(dx, dz) / M_PI);
                        mod = fmod(val - facing, 360.0);
                        val = mod;
                        if (val < 0.0f) {
                            val += 360.0f;
                        }
                        if (val > fov && val < 360.0f - fov) {
                            continue;
                        }
                    }
                    val = sqrtf(dx * dx + dz * dz);
                    if (val > maxDist) {
                        continue;
                    }
                    if (val < best) {
                        best = val;
                        nearest = ent;
                    }
                }
            }
        }
    }
    if (nearest != NULL) {
        if (out != NULL) {
            *out = nearest->pos;
        }
    } else if (out != NULL) {
        *out = *from;
        out->x += best * sin(M_PI * facing / 180.0);
        out->z += best * cos(M_PI * facing / 180.0);
    }
    return best;
}

/* Effect manager: creates the particle model. */
void fn_1_E66C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *work;

    lbl_1_bss_6A4 = objman;
    obj = omAddObjEx(lbl_1_bss_6A4, 0x10, 1, 0, -1, fn_1_E718);
    lbl_1_bss_6A0 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, 4);
    fn_1_E71C(obj);
}

/* Creates the dust particle model. */
void fn_1_E71C(OMOBJ *obj)
{
    s16 model;
    ANIMDATA *anim;
    M774PTCLSET *set;
    M774PTCL *p;
    s32 j;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x95001F, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0x50);
    obj->mdlId[0] = model;
    set = (M774PTCLSET *)Hu3DData[model].hookData;
    Hu3DParticleColSet(model, 0xFF, 0xFF, 0xFF);
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_E83C);
    Hu3DModelLayerSet(model, 4);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (j = 0; j < set->count; j++, p++) {
        p->state = -1;
        p->scale = 0.0f;
    }
}


/* Debug/skip stub: always 0. */
s32 fn_1_B40(s16 mode, s16 frame)
{
    return 0;
}

void fn_1_70B4(M771RACER *racer)
{
}

void fn_1_EB20(Vec *position, f32 radius, s32 count)
{
    s32 index;

    for (index = 0; index < count; index++) {
        Vec start;
        Vec velocity;
        f32 sine;
        f32 cosine;
        f32 angle;

        angle = (f32)(360.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF)));
        sine = sin((3.141592653589793 * angle) / 180.0);
        cosine = cos((3.141592653589793 * angle) / 180.0);
        start.x = (f32)(position->x + (sine * radius) + (15.0 * (0.000030517578125 * (f32)((u16)frand() - 32768))));
        start.y = (f32)(position->y + (40.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF))) + 20.0);
        start.z = (f32)(position->z + (cosine * radius) + (15.0 * (0.000030517578125 * (f32)((u16)frand() - 32768))));
        velocity.x = (f32)((f64)sine + (2.0 * (0.000030517578125 * (f32)((u16)frand() - 32768))));
        velocity.y = (f32)(4.0 + (2.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF))));
        velocity.z = (f32)((f64)cosine + (2.0 * (0.000030517578125 * (f32)((u16)frand() - 32768))));
        {
            OMOBJ *obj = lbl_1_bss_6A0;
            s16 model = *obj->mdlId;
            M774PTCLSET *set = (M774PTCLSET *)Hu3DData[model].hookData;
            M774PTCL *p = set->data;
            s32 i;

            for (i = 0; i < set->count; i++, p++) {
                if (p->state < 0) {
                    p->state = 0;
                    p->pos = start;
                    p->vel = velocity;
                    break;
                }
            }
        }
    }
}

/* Score HUD: collection counters per player. */
void fn_1_EF40(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x14, 0, 0, -1, fn_1_EFCC);
    lbl_1_bss_6A8 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x74, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x74);
}

void fn_1_EFC8(void)
{
}

void fn_1_EFCC(OMOBJ *obj)
{
    fn_1_F030(obj);
    obj->objFunc = fn_1_F008;
}

void fn_1_F008(OMOBJ *obj)
{
    fn_1_F2A4(obj);
}

/* Creates the score boxes, digit counters and icons of the four players. */
void fn_1_F030(OMOBJ *obj)
{
    M771HUD *hud;
    s32 i;
    s32 j;
    MGSCORE *digits;
    HUSPR_GROUPID box;
    M771HUDWORK *work = obj->data;
    s16 grp;
    ANIMDATA *iconAnim;
    ANIMDATA *backAnim;

    iconAnim = HuSprAnimRead(HuDataSelHeapReadNum(0x95000F, 0x10000000, 2));
    backAnim = HuSprAnimRead(HuDataSelHeapReadNum(0xBA0019, 0x10000000, 2));
    for (i = 0; i < 4; i++) {
        hud = &work->hud[i];
        box = MgScoreBoxCreateChar(0x70, 0x30, GwPlayerConf[i].charNo);
        hud->box = box;
        MgScoreBoxCharColorSet(box, i);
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
        hud->x = lbl_1_data_750[i].x;
        hud->y = lbl_1_data_750[i].y;
        fn_1_F4A0(hud);
    }
}

/* HUD update: state 1 shows everything, state 2 animates the counters. */
void fn_1_F2A4(OMOBJ *obj)
{
    M771HUD *hud;
    s32 i;
    M771HUDWORK *work = obj->data;
    MGSCORE *digits;
    s32 j;
    s16 box;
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

void fn_1_F4A0(M771HUD *hud)
{
    f32 x = hud->x;
    f32 y = hud->y;

    MgScoreBoxPosSet(hud->box, x, y);
    MgScorePosSet(hud->digits, 37.0f + (39.0f + (-56.0f + x)), y);
    HuSprGrpPosSet(hud->grp, x, y);
}

/* Starts the game: the HUD state goes from 0 to 1 once. */
void fn_1_F54C(void)
{
    M771HUDWORK *work;

    if (lbl_1_bss_6A8 != NULL) {
        work = lbl_1_bss_6A8->data;
        if (work->state == 0) {
            work->state++;
        }
    }
}

/* Adds to a player's counter (max 99). */
void fn_1_F5A0(s32 player, s32 add)
{
    M771HUDWORK *work;
    M771HUD *hud;

    if (lbl_1_bss_6A8 != NULL) {
        work = lbl_1_bss_6A8->data;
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
s32 fn_1_F61C(s32 player)
{
    s32 score = 0;
    M771HUDWORK *work;

    if (lbl_1_bss_6A8 != NULL) {
        work = lbl_1_bss_6A8->data;
        score = work->hud[player].score;
    }
    return score;
}

/* Returns a player's HUD position. */
void fn_1_F674(s32 player, f32 *x, f32 *y)
{
    M771HUDWORK *work;
    M771HUD *hud;

    if (lbl_1_bss_6A8 != NULL) {
        work = lbl_1_bss_6A8->data;
        hud = &work->hud[player];
        *x = hud->x;
        *y = hud->y;
    }
}

M774BODY *fn_1_115A4(u32 type, s32 id)
{
    OMOBJ *obj;
    M774BODY **list;
    M774BODY *slot;
    M774BODY *body;
    s32 i;

    if (lbl_1_bss_6B0 != NULL) {
        obj = lbl_1_bss_6B0;
        list = obj->data;
        for (i = 0; i < 10; i++) {
            slot = *(M774BODY **)((u8 *)list + i * 4 + 0x4B0);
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
