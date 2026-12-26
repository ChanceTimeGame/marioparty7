#include "dolphin.h"
#include "game/board/opening_ext.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"

/* m706: timed 4 player course game. Each player (player object, fn_1_8234) controls a character
 * with the collision bodies of the shared collision manager. The first to finish records a time. */

extern void *memset(void *dst, int val, u32 n);
extern u32 frand(void);
extern void Hu3DLayerHookSet(s16 layer, void (*func)(s16 layer));
extern void Hu3DFogSet(f32 start, f32 end, u8 r, u8 g, u8 b);
extern void Hu3DModelKill(s16 model);
extern void omOutViewMulti(OMOBJ *obj);
extern void omCameraViewSetMulti(s16 mask, OMCAMERAVIEW *view);
extern void CharModelKill(s16 charNo);
extern s16 MgScoreBoxCreate(s16 sizeX, s16 sizeY);
extern void MgScoreBoxCharColorSet(s16 box, s16 charNo);
extern void MgScoreBoxPosSet(s16 box, f32 x, f32 y);
extern void MgScoreBoxDispSet(s16 box, s32 disp);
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
typedef struct M706Light_s {
    /* 0x00 */ s16 light;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec target;
    /* 0x20 */ Vec dir;
    /* 0x2C */ GXColor color;
} M706LIGHT; /* size 0x30 */

/* One entry of the fog table passed to fn_1_217C, terminated by layer == -1. */
typedef struct M706Fog_s {
    /* 0x00 */ s32 layer;
    /* 0x04 */ s32 cam;
    /* 0x08 */ s32 type;
    /* 0x0C */ f32 start;
    /* 0x10 */ f32 end;
    /* 0x14 */ GXColor color;
} M706FOG; /* size 0x18 */

/* Fog object work (bss_4A0). */
typedef struct M706FogWork_s {
    /* 0x00 */ M706FOG *table;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ f32 scale;
} M706FOGWORK; /* size 0xC */

/* Per camera state, 0xB8 bytes each. */
typedef struct M706Cam_s {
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
    /* 0x98 */ s32 state; /* update hook state machine */
    /* 0x9C */ s32 timer;
    /* 0xA0 */ f32 unkA0;
    /* 0xA4 */ u8 unkA4[0xB8 - 0xA4];
} M706CAM; /* size 0xB8 */

/* Light color followed by a fog table (see fn_1_217C). */
typedef struct M706Setup_s {
    /* 0x00 */ GXColor color;
    /* 0x04 */ M706FOG fog;
    /* 0x1C */ s32 end;
    /* 0x20 */ s32 pad[5];
} M706SETUP; /* size 0x34 */

/* Collision body registered with fn_1_10F84; first member of every actor work. */
typedef struct M706Body_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ u32 type;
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
} M706BODY; /* size 0x58 */

typedef void (*M706HITFUNC)(M706BODY *self, M706BODY *other);

/* One motion record of a scene object description. */
typedef struct M706Mot_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M706MOT; /* size 0xC */

/* Scene object description (table lbl_1_data_304, terminated by count == -1). */
typedef struct M706Desc_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s16 id;
    /* 0x0E */ s16 layer;
    /* 0x10 */ u32 attr;
    /* 0x14 */ s32 shadow;
    /* 0x18 */ s32 dataNum;
    /* 0x1C */ M706MOT *motions;
    /* 0x20 */ Vec *pos;
    /* 0x24 */ f32 rotY;
    /* 0x28 */ OMOBJFUNC func;
} M706DESC; /* size 0x2C */

/* Sound queue entry and manager work (bss_498). */
typedef struct M706Snd_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 b;
    /* 0x08 */ s32 c;
    /* 0x0C */ s32 d;
    /* 0x10 */ s32 e;
    /* 0x14 */ s32 f;
} M706SND; /* size 0x18 */

/* Pan and volume range for a camera mask; the table ends with mask == 0. */
typedef struct M706SndRange_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 panMin;
    /* 0x08 */ s32 panMax;
    /* 0x0C */ s32 volMin;
    /* 0x10 */ s32 volMid;
    /* 0x14 */ s32 volMax;
    /* 0x18 */ f32 distFar;
    /* 0x1C */ f32 distMid;
    /* 0x20 */ f32 distNear;
} M706SNDRANGE; /* size 0x24 */

typedef struct M706SndWork_s {
    /* 0x000 */ M706SNDRANGE *table;
    /* 0x004 */ void (*hook)(OMOBJ *obj);
    /* 0x008 */ M706SND queue[0x40];
} M706SNDWORK; /* size 0x608 */

typedef void (*M706CAMFUNC)(OMOBJ *obj, s32 mask, s32 cam);

/* Camera manager work (bss_49C). */
typedef struct M706CamWork_s {
    /* 0x000 */ u32 mask;
    /* 0x004 */ f32 shadowScale;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ Vec lightDir;
    /* 0x018 */ GXColor shadowColor;
    /* 0x01C */ M706CAMFUNC update;
    /* 0x020 */ M706CAM cam[16];
    /* 0xBA0 */ s32 initDone;
    /* 0xBA4 */ s32 unkBA4;
} M706CAMWORK; /* size 0xBA8 */

/* Camera pose: position, rotation (degrees) and zoom. */
typedef struct M706CamState_s {
    Vec pos;
    Vec rot;
    f32 zoom;
} M706CAMSTATE;

typedef struct M706Vp_s {
    s32 mask;
    f32 x, y, z, radius;
} M706VP;

/* Camera fit parameters: look direction (target), up, vertical fov and viewport size with margins (pixels). */
typedef struct M706FitParams_s {
    /* 0x00 */ Vec direction;
    /* 0x0C */ Vec up;
    /* 0x18 */ f32 fov;
    /* 0x1C */ s32 width;
    /* 0x20 */ s32 height;
    /* 0x24 */ s32 marginX;
    /* 0x28 */ s32 marginY;
} M706FITPARAMS;

/* A sphere the camera must keep in view; `mask` selects which cameras it applies to. */
typedef struct M706FitSphere_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ Vec center;
    /* 0x10 */ f32 radius;
} M706FITSPHERE; /* size 0x14 */

#define M706_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M706_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))
/* Per character tuning, copied from lbl_1_data_2BC (0x4C bytes) into the player work at 0x39C. */
typedef struct M706Params_s {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 height; /* from CharModelHeightGet */
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 motion[9]; /* indices 7 8 1 2 3 4 5 6 6 (see lbl_1_data_2BC) */
    /* 0x48 */ s32 unk48; /* per character value looked up in lbl_1_data_308 */
} M706PARAMS; /* size 0x4C */

/* Player work, 0x400 bytes (obj->data). obj->work[0..2] hold playerNo, 2D0 value and slot. */
typedef struct M706Player_s {
    /* 0x000 */ M706BODY body; /* main body, update fn_1_9448, hit fn_1_9FC4 */
    /* 0x058 */ u8 unk58[0xB0 - 0x58];
    /* 0x0B0 */ void *hitObj; /* object stood on this frame */
    /* 0x0B4 */ void *ground; /* hitObj of the previous frame */
    /* 0x0B8 */ u8 unkB8[0xF0 - 0xB8];
    /* 0x0F0 */ M706BODY bodyB; /* second body at pos 0x364 */
    /* 0x148 */ u8 unk148[0x1E0 - 0x148];
    /* 0x1E0 */ M706BODY bodyC; /* third body at pos 0x370 */
    /* 0x238 */ u8 unk238[0x2D0 - 0x238];
    /* 0x2D0 */ s32 playerNo; /* compared with the player index by fn_1_AEFC */
    /* 0x2D4 */ s32 parity; /* obj->work[2] & 1 */
    /* 0x2D8 */ s32 slot; /* obj->work[2], index into the start tables */
    /* 0x2DC */ s32 active;
    /* 0x2E0 */ u32 camMask;
    /* 0x2E4 */ Vec pos;
    /* 0x2F0 */ Vec vel;
    /* 0x2FC */ Vec rot;
    /* 0x308 */ u32 padDown;
    /* 0x30C */ u32 padBtn;
    /* 0x310 */ f32 dir; /* wanted heading (degrees) */
    /* 0x314 */ f32 speed; /* wanted speed 0..1 */
    /* 0x318 */ s32 motion;
    /* 0x31C */ s32 motionTime; /* frames since the motion started */
    /* 0x320 */ s32 reqMotion; /* -1 = none */
    /* 0x324 */ f32 reqSpeed;
    /* 0x328 */ s32 step; /* state step inside the state functions */
    /* 0x32C */ s32 timer;
    /* 0x330 */ Vec savePos; /* position when the race started */
    /* 0x33C */ s32 iscom;
    /* 0x340 */ u32 dif; /* COM level 0..3 */
    /* 0x344 */ s32 unk344;
    /* 0x348 */ u8 unk348[4];
    /* 0x34C */ f32 wobble; /* COM steering wobble phase (degrees) */
    /* 0x350 */ s32 motionSet; /* a jump motion was requested this frame */
    /* 0x354 */ s32 airborne;
    /* 0x358 */ s32 landing;
    /* 0x35C */ s32 hitFlag; /* set by the hit callback */
    /* 0x360 */ s32 hitFlag2; /* second hit flag, cleared with hitFlag by fn_1_98F4 */
    /* 0x364 */ Vec posB;
    /* 0x370 */ Vec posC;
    /* 0x37C */ s32 itemModel;
    /* 0x380 */ s32 effModel;
    /* 0x384 */ u32 attr; /* motion attributes */
    /* 0x388 */ s32 skidCount; /* frames of sharp turning, plays a skid sound */
    /* 0x38C */ s32 timerA; /* counted down by fn_1_A0CC */
    /* 0x390 */ s32 timerB;
    /* 0x394 */ s32 timerC;
    /* 0x398 */ f32 dust; /* distance walked since the last dust puff */
    /* 0x39C */ M706PARAMS params;
    /* 0x3E8 */ s32 playerIdx; /* obj->work[0] */
    /* 0x3EC */ s32 charNo;
    /* 0x3F0 */ s32 state; /* state of the player object function (fn_1_87F8) */
    /* 0x3F4 */ u8 unk3F4[4];
    /* 0x3F8 */ s32 animFrame; /* frames since the player object was created */
    /* 0x3FC */ s32 voiceFlag;
} M706PLAYER; /* size 0x400 */

/* Particle of the effect model (Hu3D particle layout), 0x48 bytes. */
typedef struct M706Ptcl_s {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 unk2[0x12];
    /* 0x14 */ Vec vel;
    /* 0x20 */ u8 unk20[0xC];
    /* 0x2C */ f32 scale;
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ f32 zRot;
    /* 0x38 */ Vec pos;
    /* 0x44 */ GXColor color;
} M706PTCL; /* size 0x48 */

typedef struct M706PtclSet_s {
    /* 0x00 */ u8 unk0[0x30];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M706PTCL *data;
} M706PTCLSET;

/* Hook data of the dust effect model (bss_AA8 object): ring buffers of dust positions per player (see fn_1_F920). */
typedef struct M706Dust_s {
    /* 0x000 */ s32 count;
    /* 0x004 */ f32 scale[0x50];
    /* 0x144 */ Vec posA[0x50];
    /* 0x504 */ Vec posB[0x50];
} M706DUST;

/* Item of the scene object of kind 2 (stride 0xF40, 23 of them along the course): z position at 8. */
typedef struct M706SceneItemA_s {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ f32 z;
    /* 0x0C */ u8 unkC[0xF40 - 0xC];
} M706SCENEITEMA; /* size 0xF40 */

/* Item of the scene object of kind 3 (stride 0x400, 3 of them): z position at 8. */
typedef struct M706SceneItemB_s {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ f32 z;
    /* 0x0C */ u8 unkC[0x400 - 0xC];
} M706SCENEITEMB; /* size 0x400 */

/* COM skill level (index = dif): scales the look ahead distance, the steering wobble and the reaction. */
typedef struct M706Level_s {
    f32 ahead;
    f32 wobble;
    f32 react;
} M706LEVEL;

/* Motion table entry (index in the high half). */
typedef struct M706MotEnt_s {
    u16 index;
    f32 speed;
    u32 attr;
} M706MOTENT;

/* Scene object work, 0x4C0 bytes (created by fn_1_B0A8 from a lbl_1_data_3D0 entry). */
typedef struct M706Scene_s {
    /* 0x000 */ M706BODY body; /* collision body of the object (radius is set by some objects) */
    /* 0x058 */ u8 unk58[0x2E0 - 0x58];
    /* 0x2E0 */ u32 camMask;
    /* 0x2E4 */ Vec pos;
    /* 0x2F0 */ Vec vel;
    /* 0x2FC */ Vec rot;
    /* 0x308 */ u8 unk308[0x318 - 0x308];
    /* 0x318 */ s32 motion;
    /* 0x31C */ s32 motTime; /* cleared when a motion starts */
    /* 0x320 */ u8 unk320[0x37C - 0x320];
    /* 0x37C */ s32 itemModel; /* second model (shadow) of the object */
    /* 0x380 */ u8 unk380[0x3E8 - 0x380];
    /* 0x3E8 */ M706DESC *desc;
    /* 0x3EC */ s32 index; /* desc->layer-independent id: desc->id + copy number */
    /* 0x3F0 */ s32 step; /* state of the object function */
    /* 0x3F4 */ Vec startPos;
    /* 0x400 */ u8 unk400[4];
    /* 0x404 */ s32 phase; /* 0 until the end flag (fn_1_1AF0(3)) was handled */
    /* 0x408 */ u8 unk408[0x4BC - 0x408];
    /* 0x4BC */ u8 *list; /* kind specific item array (see fn_1_D41C) */
} M706SCENE; /* size 0x4C0 */

/* Timer object work (bss_AB0, fn_1_FAE4): one MGTIMER and score box per player. */
typedef struct M706TimerWork_s {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s32 box[4];
    /* 0x14 */ MGTIMER *timer[4];
    /* 0x24 */ u8 unk24[0x34 - 0x24];
} M706TIMERWORK; /* size 0x34 */

struct M706ColActor_s;
struct M706ColBody_s;

/* One segment of a wall path: the point at 0 (flag at 0xC != 0 if a next point follows) and its derived data. */
typedef struct M706PathSeg_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 next;
    /* 0x10 */ Vec mid; /* midpoint to the next point */
    /* 0x1C */ f32 dist; /* projection of (pos - mid) onto the segment normal */
    /* 0x20 */ f32 sinA;
    /* 0x24 */ f32 cosA;
    /* 0x28 */ f32 sinB;
    /* 0x2C */ f32 cosB;
} M706PATHSEG; /* size 0x30 */

/* Path body (kind 0xB): a polyline of M706PATHSEG points that bodies cannot cross; the axis pair is chosen by `axis`
 * (tables lbl_1_data_14D8/14E4). */
typedef struct M706Path_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ u32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind;
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 axis;
    /* 0x28 */ s32 ready; /* segments precomputed */
    /* 0x2C */ s32 loop;
    /* 0x30 */ f32 scale;
    /* 0x34 */ M706PATHSEG *seg;
    /* 0x38 */ s32 count;
    /* 0x3C */ Vec contact; /* last contact point on the wall */
    /* 0x48 */ Vec push; /* total displacement applied to the body */
    /* 0x54 */ Vec surfVel; /* body velocity reflected into wall space */
} M706PATH; /* size 0x60 */

/* Path body as stored by the scene objects (0xF0 bytes each). */
typedef struct M706PathBody_s {
    M706PATH path;
    u8 unk60[0xF0 - sizeof(M706PATH)];
} M706PATHBODY; /* size 0xF0 */

/* Wall body (view): obj at 0x14, mode at 0x24 (1 = conveyor), scale at 0x30, surface velocity at 0x54. */
typedef struct M706Wall_s {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ s32 obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 mode;
    /* 0x28 */ u8 unk28[0x30 - 0x28];
    /* 0x30 */ f32 scale;
    /* 0x34 */ u8 unk34[0x54 - 0x34];
    /* 0x54 */ Vec surfVel;
} M706WALL;

/* Dynamic body with the contact fields at 0xB0: the object it stands on and a ground flag. */
typedef struct M706BodyExt_s {
    M706BODY body;
    s32 unk58;
    u8 unk5C[4];
    s32 colEnable; /* has a ColMap actor */
    s32 colId;
    u8 unk68[0xB0 - 0x68];
    void *hitObj; /* object stood on this frame */
    void *ground; /* hitObj of the previous frame */
} M706BODYEXT;

/* Circular boundary (kind 0xA body): center at 0x24, radius at 0x30, dir 0 keeps bodies outside, else inside. */
typedef struct M706Ring_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ u32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind;
    /* 0x14 */ u8 unk14[0x24 - 0x14];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M706RING;

/* Hurdle piece of the scene object of kind 2 (0x3D0 bytes; four of them make one M706SCENEITEMA): a model with two
 * path bodies (the sides) and their points. */
typedef struct M706Obst_s {
    /* 0x000 */ Vec pos;
    /* 0x00C */ s32 model;
    /* 0x010 */ M706PATHSEG seg[2][5];
    /* 0x1F0 */ M706PATHBODY body[2];
} M706OBST; /* size 0x3D0 */

/* Pillar of the scene object of kind 3 (0x100 bytes; four of them make one M706SCENEITEMB): a model with a ring body. */
typedef struct M706ObstB_s {
    /* 0x000 */ Vec pos;
    /* 0x00C */ s32 model;
    /* 0x010 */ M706RING ring;
    /* 0x048 */ u8 unk48[0x100 - 0x48];
} M706OBSTB; /* size 0x100 */

/* Record read by the effect hook (fn_1_F890 registers it): state 1 = stop drawing. */
typedef struct M706FxRec_s {
    /* 0x00 */ s32 state;
    /* 0x04 */ f32 size;
    /* 0x08 */ Vec *pos;
} M706FXREC; /* size 0xC */

/* One member of the crowd of the scene object of desc slot 5. */
typedef struct M706Anim_s {
    /* 0x00 */ s32 model;
    /* 0x04 */ Vec pos;
    /* 0x10 */ f32 rotY;
    /* 0x14 */ M706FXREC fx;
} M706ANIM; /* size 0x20 */

/* Model and motion data numbers of a crowd member kind (table lbl_1_data_143C). */
typedef struct M706AnimKind_s {
    s32 dataNum;
    s32 motion;
    s32 shared; /* 1 = model is created once and linked (fn_1_615C) */
} M706ANIMKIND;

/* Collision actor parameters (first 0x30 bytes of a ColMap actor, copied by ColMapActorParamSet). */
typedef struct M706ColParam_s {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 unk10[0xC];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ void (*hit)(struct M706ColActor_s *actor, struct M706ColBody_s *body);
    /* 0x28 */ struct M706ColBody_s *body;
    /* 0x2C */ s32 unk2C;
} M706COLPARAM; /* size 0x30 */

/* One contact record of a collision actor. */
typedef struct M706Hit_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ u16 mesh;
    /* 0x1E */ u8 unk1E[0x28 - 0x1E];
} M706HIT; /* size 0x28 */

typedef struct M706ColActor_s {
    /* 0x00 */ M706COLPARAM param;
    /* 0x30 */ u32 flags;
    /* 0x34 */ u8 unk34[0x50 - 0x34];
    /* 0x50 */ s16 hitIdx;
    /* 0x54 */ M706HIT hit[1];
} M706COLACTOR;

/* Collision body as seen by the body table: kind 0 is a dynamic body (an actor; overlays the work past M706BODY),
 * kind 0xC is a static collision mesh. Only the fields each kind uses are named. */
typedef struct M706ColBody_s {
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
    /* 0x68 */ M706COLPARAM param;
    /* 0x98 */ u8 unk98[0xB0 - 0x98];
    /* 0xB0 */ s32 hitObj;
    /* 0xB4 */ u8 unkB4[4];
    /* 0xB8 */ u16 hitMesh;
    /* 0xBC */ Vec hitA;
    /* 0xC8 */ Vec hitB;
    /* 0xD4 */ u32 hitFlags;
} M706COLBODY;

/* Body table object work (bss_AB8): 0x14 dynamic slots then 0x12C static slots. */
typedef struct M706ColWork_s {
    M706COLBODY *dyn[0x14];
    M706COLBODY *stat[0x12C];
} M706COLWORK; /* size 0x500 */

extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M706COLACTOR *ColMapActorGetSafe(s32 id);
extern void ColMapActorParamSet(M706COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);


/* 0xA0 */ void ObjectSetup(void);
/* 0x3D4 */ void fn_1_3D4(s16 mode, s16 frame);
/* 0x410 */ void fn_1_410(s16 mode, s16 frame);
/* 0x75C */ void fn_1_75C(s16 mode, s16 frame);
/* 0x7BC */ void fn_1_7BC(s16 mode, s16 frame);
/* 0x844 */ void fn_1_844(s16 mode, s16 frame);
/* 0xC44 */ void fn_1_C44(s16 mode, s16 frame);
/* 0xD6C */ void fn_1_D6C(s16 mode, s16 frame);
/* 0x1084 */ void fn_1_1084(s16 mode, s16 frame);
/* 0x115C */ void fn_1_115C(s16 mode, s16 frame);
/* 0x1194 */ void fn_1_1194(s16 mode, s16 frame);
/* 0x11C0 */ s32 fn_1_11C0(s16 mode, s16 frame);
/* 0x11C8 */ void fn_1_11C8(void);
/* 0x1204 */ s32 fn_1_1204(void);
/* 0x1244 */ void fn_1_1244(void);
/* 0x1278 */ s32 fn_1_1278(void);
/* 0x12B0 */ void fn_1_12B0(M706CAMSTATE *a, M706CAMSTATE *b, M706CAMSTATE *out, f32 t);
/* 0x1370 */ void fn_1_1370(OMOBJ *obj, u32 mask, s32 cam);
/* 0x1AF0 */ s32 fn_1_1AF0(s32 idx);
/* 0x1B08 */ void fn_1_1B08(s32 idx);
/* 0x1B24 */ void fn_1_1B24(s32 idx);
/* 0x1B40 */ s32 fn_1_1B40(s32 idx);
/* 0x1B5C */ s32 fn_1_1B5C(s32 idx);
/* 0x1B78 */ s32 fn_1_1B78(s32 cam, Vec *pos);
/* 0x1C34 */ s32 fn_1_1C34(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz);
/* 0x1DA0 */ u32 fn_1_1DA0(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz);
/* 0x1FA4 */ void fn_1_1FA4(s32 idx, Vec *pos);
/* 0x1FD0 */ void fn_1_1FD0(s32 idx, Vec *pos);
/* 0x1FFC */ s32 fn_1_1FFC(void);
/* 0x200C */ s32 fn_1_200C(s32 idx);
/* 0x206C */ s32 fn_1_206C(void);
/* 0x2080 */ s32 fn_1_2080(s32 idx);
/* 0x2098 */ s32 fn_1_2098(u32 idx);
/* 0x2154 */ void fn_1_2154(s32 idx, s32 arg1, s32 arg2);
/* 0x2184 */ void fn_1_2184(s32 idx);
/* 0x21A4 */ s32 fn_1_21A4(void);
/* 0x21F4 */ void fn_1_21F4(HUPROCESS *objman);
/* 0x22B4 */ void fn_1_22B4(OMOBJ *obj);
/* 0x22B8 */ void fn_1_22B8(OMOBJ *obj);
/* 0x22BC */ void fn_1_22BC(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
/* 0x23C4 */ void fn_1_23C4(OMOBJ *obj);
/* 0x241C */ void fn_1_241C(void);
/* 0x2480 */ void fn_1_2480(s32 model, void *lightInfo, s32 arg2);
/* 0x2534 */ void fn_1_2534(void (*func)(OMOBJ *obj));
/* 0x255C */ void fn_1_255C(Vec *pos);
/* 0x25C4 */ void fn_1_25C4(Vec *dir);
/* 0x262C */ Vec * fn_1_262C(void);
/* 0x2654 */ void fn_1_2654(s32 r, s32 g, s32 b, s32 a);
/* 0x26D8 */ void fn_1_26D8(HUPROCESS *objman, M706FOG *table);
/* 0x27D8 */ void fn_1_27D8(OMOBJ *obj);
/* 0x2830 */ void fn_1_2830(s16 layer);
/* 0x2924 */ void fn_1_2924(void (*func)(OMOBJ *obj));
/* 0x2964 */ void fn_1_2964(f32 scale);
/* 0x29A4 */ void fn_1_29A4(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
/* 0x2D10 */ void fn_1_2D10(OMOBJ *obj);
/* 0x2F24 */ void fn_1_2F24(OMOBJ *obj, s32 mask, s32 idx);
/* 0x301C */ void fn_1_301C(OMOBJ *obj, s32 mask, s32 idx);
/* 0x3400 */ void fn_1_3400(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size);
/* 0x35AC */ s32 fn_1_35AC(u32 mask);
/* 0x35F0 */ u32 fn_1_35F0(void);
/* 0x3618 */ M706CAM * fn_1_3618(u32 mask);
/* 0x36A8 */ void fn_1_36A8(M706CAMFUNC func);
/* 0x36D0 */ void fn_1_36D0(u32 mask, f32 aspect);
/* 0x3744 */ void fn_1_3744(s32 mask, f32 x, f32 y, f32 w, f32 h);
/* 0x390C */ void fn_1_390C(u32 mask, f32 x, f32 y, f32 w, f32 h);
/* 0x398C */ void fn_1_398C(u32 mask, f32 x, f32 y, f32 w, f32 h);
/* 0x3A0C */ void fn_1_3A0C(f32 v);
/* 0x3A3C */ void fn_1_3A3C(Vec *dir);
/* 0x3A8C */ Vec * fn_1_3A8C(void);
/* 0x3ABC */ void fn_1_3ABC(u8 r, u8 g, u8 b);
/* 0x3AF4 */ void fn_1_3AF4(s32 mask, s32 model);
/* 0x3F48 */ void fn_1_3F48(s32 mask, void *data);
/* 0x4000 */ void fn_1_4000(s32 mask);
/* 0x44A0 */ s32 fn_1_44A0(u32 mask);
/* 0x4524 */ f64 fn_1_4524(u32 mask, M706FITPARAMS *params, M706FITSPHERE *spheres, s32 count, Vec *out);
/* 0x4AD0 */ void fn_1_4AD0(HUPROCESS *objman, void *data);
/* 0x4B6C */ void fn_1_4B6C(OMOBJ *obj);
/* 0x4BD4 */ void fn_1_4BD4(OMOBJ *obj);
/* 0x4C2C */ void fn_1_4C2C(OMOBJ *obj);
/* 0x4CFC */ void fn_1_4CFC(void (*func)(OMOBJ *obj));
/* 0x4D3C */ void fn_1_4D3C(f32 x);
/* 0x4D68 */ s32 fn_1_4D68(s32 mask, f32 x);
/* 0x4E84 */ s32 fn_1_4E84(Vec *pos);
/* 0x4EB0 */ s32 fn_1_4EB0(s32 mask, Vec *pos);
/* 0x50A4 */ s32 fn_1_50A4(Vec *pos);
/* 0x50D0 */ s32 fn_1_50D0(s32 mask, Vec *pos);
/* 0x5334 */ void fn_1_5334(s32 effect, Vec *pos);
/* 0x5368 */ s32 fn_1_5368(s32 mask, s32 effect, Vec *pos);
/* 0x5808 */ void fn_1_5808(s32 effect, Vec *pos);
/* 0x583C */ s32 fn_1_583C(s32 mask, s32 effect, Vec *pos);
/* 0x5A7C */ void fn_1_5A7C(s32 effect, Vec *pos, s32 panOn, s32 volOn);
/* 0x5AC0 */ s32 fn_1_5AC0(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
/* 0x5FBC */ void fn_1_5FBC(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
/* 0x6008 */ void fn_1_6008(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
/* 0x6080 */ void fn_1_6080(void);
/* 0x60D8 */ s32 fn_1_60D8(s32 key);
/* 0x615C */ s32 fn_1_615C(s32 dataNum);
/* 0x6264 */ s32 fn_1_6264(s32 model, s32 dataNum);
/* 0x6374 */ f32 fn_1_6374(f32 a, f32 b, f32 t);
/* 0x6490 */ f32 fn_1_6490(f32 a, f32 b);
/* 0x6544 */ f32 fn_1_6544(Vec *a, Vec *b);
/* 0x65E0 */ f32 fn_1_65E0(Vec *a, Vec *b);
/* 0x66DC */ f32 fn_1_66DC(Vec *a, Vec *b);
/* 0x6848 */ void fn_1_6848(Vec *a, Vec *b, f32 t, Vec *out);
/* 0x68A0 */ s32 fn_1_68A0(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
/* 0x6C0C */ s32 fn_1_6C0C(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest);
/* 0x6F40 */ void fn_1_6F40(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
/* 0x70E4 */ void fn_1_70E4(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd, Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
/* 0x75F4 */ void fn_1_75F4(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio, f32 secondRatio, Vec *firstClosest, Vec *secondClosest);
/* 0x7F40 */ void fn_1_7F40(HUPROCESS *objman);
/* 0x803C */ void fn_1_803C(void);
/* 0x8060 */ void fn_1_8060(OMOBJ *obj);
/* 0x80B0 */ void fn_1_80B0(OMOBJ *obj);
/* 0x8144 */ void fn_1_8144(M706PLAYER *p);
/* 0x8148 */ void fn_1_8148(M706PLAYER *p);
/* 0x8234 */ void fn_1_8234(OMOBJ *obj);
/* 0x87F8 */ void fn_1_87F8(OMOBJ *obj);
/* 0x89B4 */ s32 fn_1_89B4(M706PLAYER *p);
/* 0x8A6C */ s32 fn_1_8A6C(M706PLAYER *p);
/* 0x8E8C */ s32 fn_1_8E8C(M706PLAYER *p);
/* 0x9074 */ s32 fn_1_9074(M706PLAYER *p);
/* 0x918C */ void fn_1_918C(OMOBJ *obj);
/* 0x93D4 */ void fn_1_93D4(OMOBJ *obj, s32 se);
/* 0x9448 */ void fn_1_9448(OMOBJ *obj);
/* 0x95E8 */ void fn_1_95E8(M706PLAYER *p);
/* 0x9604 */ void fn_1_9604(M706PLAYER *p, s32 motion, f32 speed);
/* 0x9610 */ void fn_1_9610(M706PLAYER *p, s32 motion, f32 speed);
/* 0x965C */ void fn_1_965C(OMOBJ *obj);
/* 0x96C4 */ void fn_1_96C4(OMOBJ *obj, s32 motion);
/* 0x9868 */ s32 fn_1_9868(OMOBJ *obj);
/* 0x98F4 */ void fn_1_98F4(M706PLAYER *p);
/* 0x9E10 */ void fn_1_9E10(M706PLAYER *p);
/* 0x9FC4 */ s32 fn_1_9FC4(M706BODY *self, M706BODY *other);
/* 0xA0CC */ void fn_1_A0CC(M706PLAYER *p);
/* 0xA118 */ void fn_1_A118(M706PLAYER *p);
/* 0xA618 */ void fn_1_A618(M706PLAYER *p);
/* 0xA64C */ void fn_1_A64C(M706PLAYER *p, s32 model);
/* 0xA7BC */ void fn_1_A7BC(M706PLAYER *p);
/* 0xABA4 */ M706PLAYER * fn_1_ABA4(s32 team, M706PLAYER *exclude, Vec *from, f32 facing, f32 fov, f32 maxDist, s32 nearest);
/* 0xAEFC */ s32 fn_1_AEFC(u32 idx);
/* 0xAF7C */ void fn_1_AF7C(HUPROCESS *objman);
/* 0xB064 */ void fn_1_B064(void);
/* 0xB068 */ void fn_1_B068(OMOBJ *obj);
/* 0xB094 */ void fn_1_B094(OMOBJ *obj);
/* 0xB0A8 */ void fn_1_B0A8(HUPROCESS *objman, M706DESC *desc);
/* 0xB300 */ void fn_1_B300(OMOBJ *obj);
/* 0xB354 */ OMOBJ * fn_1_B354(s32 kind, s32 index);
/* 0xB3DC */ void fn_1_B3DC(OMOBJ *obj, s32 a2);
/* 0xB53C */ s32 fn_1_B53C(OMOBJ *obj);
/* 0xB5D0 */ void fn_1_B5D0(OMOBJ *obj);
/* 0xB6AC */ void fn_1_B6AC(s32 model, char *name, Vec *pos, Vec *rot);
/* 0xB758 */ void fn_1_B758(OMOBJ *obj);
/* 0xB75C */ void fn_1_B75C(OMOBJ *obj);
/* 0xB818 */ s32 fn_1_B818(s32 cam, Vec *pos, Vec *eye);
/* 0xB8D0 */ s32 fn_1_B8D0(s32 mask, Vec *pos, f32 offset);
/* 0xBA70 */ u32 fn_1_BA70(u32 mask, Vec *pos, f32 offset);
/* 0xBC58 */ void fn_1_BC58(OMOBJ *obj);
/* 0xC028 */ void fn_1_C028(OMOBJ *obj);
/* 0xC0A0 */ void fn_1_C0A0(OMOBJ *obj);
/* 0xC134 */ void fn_1_C134(OMOBJ *obj);
/* 0xC410 */ void fn_1_C410(OMOBJ *obj);
/* 0xC534 */ void fn_1_C534(OMOBJ *obj);
/* 0xC724 */ void fn_1_C724(OMOBJ *obj);
/* 0xC848 */ void fn_1_C848(OMOBJ *obj);
/* 0xC964 */ void fn_1_C964(OMOBJ *obj);
/* 0xC968 */ s32 fn_1_C968(void);
/* 0xC9C8 */ void fn_1_C9C8(OMOBJ *obj);
/* 0xCD3C */ void fn_1_CD3C(OMOBJ *obj);
/* 0xCE34 */ void fn_1_CE34(OMOBJ *obj);
/* 0xD020 */ void fn_1_D020(OMOBJ *obj);
/* 0xD188 */ void fn_1_D188(OMOBJ *obj);
/* 0xD350 */ f32 fn_1_D350(f32 z);
/* 0xD41C */ void fn_1_D41C(f32 z, f32 range, Vec *out);
/* 0xD6AC */ void fn_1_D6AC(HUPROCESS *objman);
/* 0xD76C */ void fn_1_D76C(OMOBJ *obj);
/* 0xD770 */ void fn_1_D770(OMOBJ *obj);
/* 0xD7A8 */ void fn_1_D7A8(OMOBJ *obj);
/* 0xD8B4 */ void fn_1_D8B4(void *model, M706PTCLSET *set);
/* 0xDA30 */ void fn_1_DA30(OMOBJ *obj);
/* 0xDB6C */ void fn_1_DB6C(HU3D_MODEL *model, Mtx *view);
/* 0xDE40 */ void fn_1_DE40(OMOBJ *obj);
/* 0xDEEC */ void fn_1_DEEC(OMOBJ *obj);
/* 0xDFC4 */ void fn_1_DFC4(HU3D_MODEL *model, Mtx *view);
/* 0xE6A8 */ void fn_1_E6A8(OMOBJ *obj);
/* 0xE90C */ void fn_1_E90C(OMOBJ *obj);
/* 0xEF38 */ void fn_1_EF38(HU3D_MODEL *model, Mtx *view);
/* 0xF4AC */ void fn_1_F4AC(Vec *pos, Vec *vel);
/* 0xF570 */ void fn_1_F570(s32 count, f32 radius, Vec *pos);
/* 0xF890 */ void fn_1_F890(M706FXREC *rec);
/* 0xF920 */ void fn_1_F920(s32 idx, Vec *pos, f32 angle, f32 scale);
/* 0xFAE4 */ void fn_1_FAE4(HUPROCESS *objman);
/* 0xFB6C */ void fn_1_FB6C(void);
/* 0xFB70 */ void fn_1_FB70(OMOBJ *obj);
/* 0xFBB4 */ void fn_1_FBB4(OMOBJ *obj);
/* 0xFBEC */ void fn_1_FBEC(OMOBJ *obj);
/* 0xFD08 */ void fn_1_FD08(OMOBJ *obj);
/* 0xFD0C */ void fn_1_FD0C(OMOBJ *obj);
/* 0xFD10 */ void fn_1_FD10(OMOBJ *obj);
/* 0xFD14 */ void fn_1_FD14(void);
/* 0xFDA4 */ void fn_1_FDA4(void);
/* 0xFE2C */ s32 fn_1_FE2C(s32 idx);
/* 0xFE94 */ s32 fn_1_FE94(s32 idx);
/* 0xFEFC */ void fn_1_FEFC(s32 idx);
/* 0xFF70 */ void fn_1_FF70(HUPROCESS *objman);
/* 0xFFF8 */ void fn_1_FFF8(void);
/* 0xFFFC */ void fn_1_FFFC(OMOBJ *obj);
/* 0x10038 */ void fn_1_10038(OMOBJ *obj);
/* 0x101F0 */ void fn_1_101F0(OMOBJ *obj);
/* 0x10A0C */ s32 fn_1_10A0C(M706BODY *a, M706BODY *b);
/* 0x10E14 */ s32 fn_1_10E14(M706BODY *body, M706RING *ring);
/* 0x110F4 */ s32 fn_1_110F4(M706BODYEXT *ext, M706WALL *wall);
/* 0x112CC */ s32 fn_1_112CC(M706BODY *body, M706PATH *path);
/* 0x11980 */ void fn_1_11980(M706PATH *path);
/* 0x11B58 */ void fn_1_11B58(M706COLACTOR *actor, M706COLBODY *arg);
/* 0x11C64 */ s32 fn_1_11C64(M706BODY *body);
/* 0x11CDC */ s32 fn_1_11CDC(M706BODY *body);
/* 0x11D54 */ void fn_1_11D54(s32 idx);
/* 0x11DB8 */ M706BODY * fn_1_11DB8(s32 idx);
/* 0x11E28 */ M706BODY * fn_1_11E28(u32 type, s32 id);

/* Data, in address order. */

OMCAMERAVIEW lbl_1_data_0[4] = {
    { { 0.0f, 1e+03f, -1.7e+04f }, { -5e+01f, 0.0f, 0.0f }, 2e+03f },
    { { 0.0f, 1e+03f, 3.4e+03f }, { -5e+01f, 0.0f, 0.0f }, 2e+03f },
    { { 0.0f, 1e+03f, 3.2e+03f }, { -5e+01f, 0.0f, 0.0f }, 1.6e+03f },
    { { 0.0f, 2.5e+02f, -2e+02f }, { -15.0f, 0.0f, 0.0f }, 1.4e+03f },
};

Vec lbl_1_data_70 = { 0.0f, 8e+02f, 0.0f };

Vec lbl_1_data_7C = { 0.0f, 0.0f, 0.0f };

M706SETUP lbl_1_data_88 = { { 0xFF, 0xFF, 0xFF, 0xFF }, { 0, 1, 0, 20.0f, 5000.0f, { 0xC0, 0xC0, 0xC0, 0x00 } }, -1, { 0 } };

s32 lbl_1_data_BC[18] = {
    65535, 48, 80, 104, 115, 127,
    0x451C4000, 0x44BB8000, 0x44960000, 0, 0, 0,
    0, 0, 0, 0, 0, 0,
};

MGSEQPARAM lbl_1_data_104 = { 0, MGTIMER_POS_BOTTOM, fn_1_3D4, fn_1_410, fn_1_75C, fn_1_844, fn_1_C44, fn_1_D6C, fn_1_1084, fn_1_115C, fn_1_1194 };

f32 lbl_1_data_148[3] = {
    0.5f, -1.0f, -0.5f,
};

s32 lbl_1_data_170[4] = {
    1, 2, 4, 8,
};

s32 lbl_1_data_180[4] = {
    1, 2, 4, 8,
};

Vec lbl_1_data_190 = { 0.0f, -1.0f, 0.0f };

GXColor lbl_1_data_19C = { 0, 0, 0, 0 };

s32 lbl_1_data_1A0[9] = {
    0xB00000, 0xAA005E, 0xAA005F,
    0xAA0060, 0xAA0061, 0xAA0084,
    0xAA0085, 0xB00006, 0xB00007,
};

M706MOTENT lbl_1_data_1C4[9] = {
    { 0, 0.2f, 0x40000001 },
    { 1, 0.2f, 0x40000001 },
    { 2, 0.2f, 0x40000001 },
    { 3, 0.2f, 0x0 },
    { 4, 0.2f, 0x0 },
    { 5, 0.2f, 0x40000001 },
    { 6, 0.2f, 0x0 },
    { 7, 0.2f, 0x0 },
    { 8, 0.2f, 0x0 },
};

Vec lbl_1_data_230[4] = {
    { -1.05e+03f, 4e+02f, 3.1e+03f },
    { -3.5e+02f, 4e+02f, 3.1e+03f },
    { 3.5e+02f, 4e+02f, 3.1e+03f },
    { 1.05e+03f, 4e+02f, 3.1e+03f },
};

f32 lbl_1_data_260[4] = {
    1.8e+02f, 1.8e+02f, 1.8e+02f, 1.8e+02f,
};

Vec lbl_1_data_270[4] = {
    { -3e+02f, 0.0f, 0.0f },
    { -1e+02f, 0.0f, 0.0f },
    { 1e+02f, 0.0f, 0.0f },
    { 3e+02f, 0.0f, 0.0f },
};

f32 lbl_1_data_2A0[7] = {
    0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
};

M706PARAMS lbl_1_data_2BC = { 5e+01f, 2e+02f, 25.0f, 33.333332f, 16.666666f, -1.3333334f, 25.0f, 6e+01f, 0, { 7, 8, 1, 2, 3, 4, 5, 6, 6 }, 0 };

s32 lbl_1_data_308[2] = {
    -1, 0,
};

s32 lbl_1_data_310[4] = {
    0x550014, 0x550015, 0x550016, 0x550017,
};

s32 lbl_1_data_320[4] = {
    1294, 1295, 1296, 1297,
};

s32 lbl_1_data_330[4] = {
    1290, 1291, 1292, 1293,
};

M706LEVEL lbl_1_data_340[4] = {
    { 0.3f, 0.1f, 0.1f },
    { 0.5f, 0.3f, 0.3f },
    { 0.7f, 0.6f, 0.6f },
    { 1.0f, 0.95f, 1.0f },
};

M706MOT lbl_1_data_370[8] = {
    { -1, 0.2f, 0x40000001 },
    { 0x55001E, 0.2f, 0x40000001 },
    { -2, 0.0f, 0x0 },
    { 0, 0.0f, 0x0 },
    { 0, 0.0f, 0x0 },
    { 0, 0.0f, 0x0 },
    { 0, 0.0f, 0x0 },
    { 0, 0.0f, 0x0 },
};

M706DESC lbl_1_data_3D0[8] = {
    { 1, 0, 4, 0, 2, 0x0, 0, -1, NULL, NULL, 0.0f, fn_1_C848 },
    { 1, 0, 2, 0, 6, 0x0, 0, 0x55000C, NULL, NULL, 0.0f, fn_1_C134 },
    { 1, 0, 3, 0, 6, 0x0, 0, -1, NULL, NULL, 0.0f, fn_1_C534 },
    { 1, 0, 0, 0, 0, 0x40000002, 0, -1, NULL, NULL, 0.0f, fn_1_B75C },
    { 1, 0, 1, 0, 1, 0x40000001, 2, 0x550012, NULL, NULL, 0.0f, fn_1_C028 },
    { 1, 1, 5, 0, 2, 0x0, 0, -1, NULL, NULL, 0.0f, fn_1_C9C8 },
    { 2, 0, 6, 0, 2, 0x0, 0, 0x55001D, lbl_1_data_370, NULL, 0.0f, fn_1_CE34 },
    { -1, 0, 0, 0, 0, 0x0, 0, 0, NULL, NULL, 0.0f, NULL },
};

s32 lbl_1_data_530[11] = {
    0x550001, 0x550002, 0x550003, 0x550004, 0x550005, 0x550006,
    0x550007, 0x550008, 0x550009, 0x55000A, 0x55000B,
};

f32 lbl_1_data_55C[12] = {
    5e+03f, 0.0f, -5e+03f, -1e+04f, -1.5e+04f, -2e+04f,
    -2.5e+04f, -3e+04f, -3.5e+04f, -4e+04f, -4.5e+04f, -5.43e+04f,
};

s32 lbl_1_data_58C[23] = {
    0, 1, 2, 1, 0, 3, 0, 1, 2, 3, 2, 3,
    2, 3, 2, 3, 2, 3, 2, 3, 2, 3, 2,
};

s32 lbl_1_data_5E8[4] = {
    0x55000D, 0x55000E, 0x55000F, 0x550010,
};

u32 lbl_1_data_5F8[60] = {
    0xC1B00000, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x41F00000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_6E8[60] = {
    0x442A0000, 0x0, 0xC3400000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x43D90000, 0x0, 0xC2B80000, 0x1, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x43CA0000, 0x0, 0xC2280000, 0x1, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x43CA0000, 0x0, 0x41000000, 0x1,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x442A0000, 0x0,
    0x43120000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_7D8[60] = {
    0xC42A0000, 0x0, 0x43120000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0xC3CA0000, 0x0, 0x41000000, 0x1, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0xC3CA0000, 0x0, 0xC2280000, 0x1, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0xC3D90000, 0x0, 0xC2B80000, 0x1,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0xC42A0000, 0x0,
    0xC3400000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_8C8[60] = {
    0xC1F00000, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x41B00000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_9B8[60] = {
    0xC1B00000, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x41F00000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_AA8[60] = {
    0x442A0000, 0x0, 0xC3400000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x43B30000, 0x0, 0xC2B80000, 0x1, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x43A40000, 0x0, 0xC2280000, 0x1, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x43A40000, 0x0, 0x41000000, 0x1,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x442A0000, 0x0,
    0x432C0000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_B98[60] = {
    0xC42A0000, 0x0, 0x432C0000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0xC39A0000, 0x0, 0x41000000, 0x1, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0xC39A0000, 0x0, 0xC2280000, 0x1, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0xC3A90000, 0x0, 0xC2B80000, 0x1,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0xC42A0000, 0x0,
    0xC3400000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_C88[60] = {
    0xC1F00000, 0x0, 0x0, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x41B00000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

void *lbl_1_data_D78[4] = { lbl_1_data_5F8, lbl_1_data_7D8, lbl_1_data_9B8, lbl_1_data_B98 };

void *lbl_1_data_D88[4] = { lbl_1_data_6E8, lbl_1_data_8C8, lbl_1_data_AA8, lbl_1_data_C88 };

char lbl_1_data_D98[4] = "%da";

Vec lbl_1_data_D9C = { 0.0f, 1e+02f, 8e+01f };

Vec lbl_1_data_DA8[3] = {
    { -1.05e+03f, 0.0f, -1.15e+04f },
    { -1.05e+03f, 0.0f, -2.05e+04f },
    { -1.05e+03f, 0.0f, -2.45e+04f },
};

Vec lbl_1_data_DCC = { 0.0f, 5e+01f, 0.0f };

u32 lbl_1_data_DD8[132] = {
    0x0, 0x43C80000, 0x45FA0000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x43C80000, 0x44FA0000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0x447A0000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0xC6A41000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x43160000, 0xC6AB8800, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0xC6ABE600, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0xC6F23000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x42AE0000, 0xC6F9F800, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x43AD8000, 0xC700C900, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0xC700E900, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x0, 0x0, 0xC808B800, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_FE8[48] = {
    0xC4390000, 0x0, 0xC7241000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xC4390000, 0x0, 0x459C4000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xC4AA0000, 0x0, 0x459C4000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xC4AA0000, 0x0, 0xC7241000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_10A8[48] = {
    0xC2200000, 0x0, 0xC7241000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xC2200000, 0x0, 0x459C4000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xC4250000, 0x0, 0x459C4000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0xC4250000, 0x0, 0xC7241000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_1168[48] = {
    0x44250000, 0x0, 0xC7241000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x44250000, 0x0, 0x459C4000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x42200000, 0x0, 0x459C4000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x42200000, 0x0, 0xC7241000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

u32 lbl_1_data_1228[48] = {
    0x44AA0000, 0x0, 0xC7241000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x44AA0000, 0x0, 0x459C4000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x44390000, 0x0, 0x459C4000, 0x1, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
    0x44390000, 0x0, 0xC7241000, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
};

void *lbl_1_data_12E8[4] = { lbl_1_data_FE8, lbl_1_data_10A8, lbl_1_data_1168, lbl_1_data_1228 };

s32 lbl_1_data_12F8[10] = {
    0, 0, 1, 0, 0, 0, 0, 1,
    0, 0,
};

s32 lbl_1_data_1320[9] = {
    0, 0, 1, 0, 0, 0, 0, 0,
    0,
};

s32 lbl_1_data_1344[8] = {
    0, 1, 0, 0, 1, 0, 1, 0,
};

s32 lbl_1_data_1364[2] = {
    0, 0,
};

s32 lbl_1_data_136C[2] = {
    1, 0,
};

s32 *lbl_1_data_1374[5] = { lbl_1_data_12F8, lbl_1_data_1320, lbl_1_data_1344, lbl_1_data_1364, lbl_1_data_136C };

s32 lbl_1_data_1388[5] = {
    10, 9, 8, 2, 2,
};

f32 lbl_1_data_139C[6] = {
    -839.0f, 438.0f, -1003.0f,
    839.0f, 438.0f, -1003.0f,
};

f32 lbl_1_data_13B4[6] = {
    -8.4e+02f, 3.6e+02f, -856.0f,
    837.0f, 3.6e+02f, -856.0f,
};

f32 lbl_1_data_13CC[6] = {
    -8.4e+02f, 275.0f, -706.0f,
    837.0f, 275.0f, -706.0f,
};

f32 lbl_1_data_13E4[6] = {
    -5.5e+02f, 0.0f, -2.5e+02f,
    -5.2e+02f, 0.0f, -5e+01f,
};

f32 lbl_1_data_13FC[6] = {
    5.5e+02f, 0.0f, -2.5e+02f,
    5.2e+02f, 0.0f, -5e+01f,
};

Vec *lbl_1_data_1414[5] = { (Vec *)lbl_1_data_139C, (Vec *)lbl_1_data_13B4, (Vec *)lbl_1_data_13CC, (Vec *)lbl_1_data_13E4,
    (Vec *)lbl_1_data_13FC };

f32 lbl_1_data_1428[5] = {
    0.0f, 0.0f, 0.0f, 3e+01f, 3.3e+02f,
};

M706ANIMKIND lbl_1_data_143C[2] = {
    { 0x550019, 0x55001A, 1 },
    { 0x55001B, 0x55001C, 0 },
};

Vec lbl_1_data_1454 = { 0.0f, 7e+01f, 0.0f };

Vec lbl_1_data_1460 = { 0.0f, 0.0f, -1e+03f };

Vec lbl_1_data_146C[5] = {
    { 0.0f, 15.0f, 0.0f },
    { 14.265855f, 4.635255f, 0.0f },
    { 8.816775f, -12.135255f, 0.0f },
    { -8.816775f, -12.135255f, 0.0f },
    { -14.265855f, 4.635255f, 0.0f },
};

Vec lbl_1_data_14A8[4] = {
    { 72.0f, 2.2e+02f, 0.0f },
    { 504.0f, 2.2e+02f, 0.0f },
    { 72.0f, 421.0f, 0.0f },
    { 504.0f, 421.0f, 0.0f },
};

s32 lbl_1_data_14D8[3] = {
    1, 0, 0,
};

s32 lbl_1_data_14E4[3] = {
    2, 2, 1,
};

/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_AB8; /* collision manager (body table at obj->data) */
OMOBJ *lbl_1_bss_AB0; /* per player timer and score box object */
HUPROCESS *lbl_1_bss_AAC; /* object manager of the effect object */
OMOBJ *lbl_1_bss_AA8; /* effect object */
OMOBJ *lbl_1_bss_AA4; /* scene loader object */
OMOBJ *lbl_1_bss_8A4[0x80];
s32 lbl_1_bss_878[0xB];
M706PATHBODY lbl_1_bss_3C8[5];
OMOBJ *lbl_1_bss_3C4;
OMOBJ *lbl_1_bss_3B4[4]; /* player objects */
M706PLAYER *lbl_1_bss_364[0x14]; /* player works, filled by fn_1_8234 */
s32 lbl_1_bss_360;
OMOBJ *lbl_1_bss_358[2]; /* [0] root object */
OMOBJ *lbl_1_bss_354; /* light manager */
OMOBJ *lbl_1_bss_350; /* fog manager */
OMOBJ *lbl_1_bss_34C; /* camera manager */
OMOBJ *lbl_1_bss_348; /* sound queue manager */
s32 lbl_1_bss_208[0x50];
s32 lbl_1_bss_C8[0x50];
s32 lbl_1_bss_C4;
HUPROCESS *lbl_1_bss_C0;
MGTIMER *lbl_1_bss_BC; /* 30 second warning timer, 0 until created */
MGTIMER *lbl_1_bss_B8; /* main timer */
s32 lbl_1_bss_B4; /* step inside the mode functions */
s32 lbl_1_bss_B0; /* frame counter inside the mode functions */
s32 lbl_1_bss_AC; /* BGM handle */
s32 lbl_1_bss_A8; /* intro sound handle */
s32 lbl_1_bss_A4;
s32 lbl_1_bss_A0; /* best record (GWMgRecordGet(1)) */
s32 lbl_1_bss_9C; /* new record set */
s32 lbl_1_bss_98; /* first player to finish */
s32 lbl_1_bss_88[4]; /* per player ready flags (fn_1_2184, fn_1_21A4) */
s32 lbl_1_bss_78[4]; /* per player result, -1 = not finished */
s32 lbl_1_bss_68[4];
s32 lbl_1_bss_58[4]; /* per player value copied to bss_78 on finish */
s32 lbl_1_bss_44[5]; /* flags, see fn_1_1AF0 */
s32 lbl_1_bss_40; /* 1 = every player has an own timer (flag 0x30002) */
s32 lbl_1_bss_3C; /* time limit in seconds (300, or 90 with own timers) */
s32 lbl_1_bss_38;
f32 lbl_1_bss_34; /* circle mask params, see fn_1_410 */
f32 lbl_1_bss_30;
Vec lbl_1_bss_0[4]; /* per player position, see fn_1_1FA4 */

void ObjectSetup(void)
{
    s32 i;

    lbl_1_bss_AC = -1;
    lbl_1_bss_A8 = -1;
    lbl_1_bss_A4 = 0;
    lbl_1_bss_9C = 0;
    lbl_1_bss_98 = -1;
    lbl_1_bss_38 = 0;
    lbl_1_bss_34 = 641.0f;
    lbl_1_bss_30 = 481.0f;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_88[i] = 0;
        lbl_1_bss_78[i] = -1;
    }
    for (i = 0; i < 5; i++) {
        lbl_1_bss_44[i] = 0;
    }
    lbl_1_bss_A0 = GWMgRecordGet(1);
    lbl_1_bss_C0 = omInitObjMan(0x50, 0x2000);
    omGameSysInit(lbl_1_bss_C0);
    lbl_1_bss_BC = NULL;
    if (_CheckFlag(0x30002) == 0) {
        lbl_1_bss_40 = 0;
        lbl_1_bss_3C = 300;
        lbl_1_bss_B8 = MgTimerCreate(1);
    } else {
        lbl_1_bss_40 = 1;
        lbl_1_bss_3C = 90;
        lbl_1_bss_B8 = MgTimerCreate(2);
    }
    MgTimerParamSet(lbl_1_bss_B8, 0, lbl_1_bss_3C * 60, lbl_1_bss_A0);
    MgSeqCreate(&lbl_1_data_104);
    MgSeqModeHookAdd(4, fn_1_7BC);
    fn_1_21F4(lbl_1_bss_C0);
    fn_1_22BC(lbl_1_bss_C0, &lbl_1_data_70, &lbl_1_data_7C, &lbl_1_data_88.color);
    fn_1_29A4(lbl_1_bss_C0, 0xF, 45.0f, 20.0f, 6000.0f, 0.0f, lbl_1_data_0);
    fn_1_36A8((M706CAMFUNC)fn_1_1370);
    fn_1_4AD0(lbl_1_bss_C0, lbl_1_data_BC);
    fn_1_FAE4(lbl_1_bss_C0);
    fn_1_FF70(lbl_1_bss_C0);
    fn_1_7F40(lbl_1_bss_C0);
    fn_1_AF7C(lbl_1_bss_C0);
    fn_1_D6AC(lbl_1_bss_C0);
}

/* Mode 0: nothing to set up, advance at once. */
void fn_1_3D4(s16 mode, s16 frame)
{
    if (fn_1_11C0(mode, frame) == 0) {
        MgSeqModeNext();
    }
}

/* Mode 3 (fadeIn): intro. Steps in bss_B4: 0 intro sound, timer record display; 1 clear flag 0; 2 wait for flag 1;
 * 3 circle mask bss_30/bss_34 shrinks from 641x481 to 320x240 (sin ease, 60 frames); 4 wait 30 frames. */
void fn_1_410(s16 mode, s16 frame)
{
    s32 end = 60;
    f32 amount;

    if (fn_1_11C0(mode, frame) == 0) {
        if (frame == 0) {
            lbl_1_bss_B4 = 0;
        }
        if (lbl_1_bss_A8 == -1) {
            lbl_1_bss_A8 = HuAudFXPlay(0x512);
        }
        switch (lbl_1_bss_B4) {
            case 0:
                lbl_1_bss_B4++;
                lbl_1_bss_B0 = 0;
                if (lbl_1_bss_40 == 0) {
                    MgTimerRecordDispOn(lbl_1_bss_B8);
                }
                MgSeqModeChangeOff();
                break;
            case 1:
                lbl_1_bss_B4++;
                lbl_1_bss_B0 = 0;
                fn_1_1B08(0);
            case 2:
                if (fn_1_1AF0(1) == 0) {
                    break;
                }
                lbl_1_bss_B4++;
                lbl_1_bss_B0 = 0;
            case 3:
                amount = (f32)lbl_1_bss_B0 * (1.0 / (f32)end);
                amount = sin(M_PI * (90.0 * amount) / 180.0);
                lbl_1_bss_34 = 641.0 - 321.0 * amount;
                lbl_1_bss_30 = 481.0 - 241.0 * amount;
                if (++lbl_1_bss_B0 <= end) {
                    break;
                }
                lbl_1_bss_B4++;
                lbl_1_bss_B0 = 0;
                lbl_1_bss_34 = 320.0f;
                lbl_1_bss_30 = 240.0f;
            case 4:
                if (++lbl_1_bss_B0 >= 30) {
                    MgSeqModeNext();
                }
                break;
        }
    }
}

/* Mode 4 (start): play the BGM once. */
void fn_1_75C(s16 mode, s16 frame)
{
    if (fn_1_11C0(mode, frame) == 0 && lbl_1_bss_AC == -1) {
        lbl_1_bss_AC = HuAudBGMPlay(0x36);
    }
}

/* Mode hook for mode 4 (start): switch the timers on at frame 0. */
void fn_1_7BC(s16 mode, s16 frame)
{
    if (fn_1_11C0(mode, frame) == 0 && frame == 0) {
        MgTimerModeOnSet(lbl_1_bss_B8, 0);
        fn_1_FD14();
        if (lbl_1_bss_40 != 0) {
            MgTimerRecordDispOff(lbl_1_bss_B8);
        }
    }
}

/* Mode 5 (main): the race. The player order is shuffled every frame so ties are broken randomly. A player whose z
 * drops below -40000 finishes: bss_78[p] = bss_58[p], its time comes from fn_1_200C. Without own timers the first
 * finisher ends the race (a human beating the record stores it); with own timers (flag 0x30002) it stops its own
 * timer and the race ends when all 4 finished or any timer is done. The shared mode also creates the 30 s warning
 * timer bss_BC, whose end finishes the race too. */
void fn_1_844(s16 mode, s16 frame)
{
    s32 order[4] = { 0, 1, 2, 3 };
    s32 j;
    s32 done = 0;
    s32 finished = 0;
    s32 time;
    s32 swap;
    s32 pick;
    s32 i;
    s32 p;

    if (fn_1_11C0(mode, frame) == 0) {
        if (lbl_1_bss_40 != 0) {
            MgTimerRecordDispOff(lbl_1_bss_B8);
        }
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 4; j++) {
                pick = (s32)(4.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF)));
                swap = order[j];
                order[j] = order[pick];
                order[pick] = swap;
            }
        }
        for (i = 0; i < 4; i++) {
            p = order[i];
            if (lbl_1_bss_78[p] >= 0) {
                finished++;
            } else if (lbl_1_bss_0[p].z < -40000.0) {
                if (lbl_1_bss_98 < 0) {
                    lbl_1_bss_98 = p;
                }
                lbl_1_bss_78[p] = lbl_1_bss_58[p];
                time = fn_1_200C(p);
                finished++;
                if (_CheckFlag(0x30002) == 0) {
                    done = 1;
                    if (fn_1_AEFC(p) != 0 && time < lbl_1_bss_A0) {
                        lbl_1_bss_A0 = time;
                        lbl_1_bss_9C = 1;
                        MgSeqRecordSet(time);
                        GWMgRecordSet(1, time);
                    }
                } else {
                    fn_1_FEFC(p);
                }
            }
            if (lbl_1_bss_40 == 0) {
                if (lbl_1_bss_BC != NULL && MgTimerDoneCheck(lbl_1_bss_BC) != 0) {
                    done = 1;
                }
            } else if (fn_1_FE94(p) != 0) {
                done = 1;
            }
            if (finished >= 4) {
                done = 1;
            }
            if (done != 0) {
                break;
            }
        }
        if (done != 0) {
            MgTimerModeOffSet(lbl_1_bss_B8);
            fn_1_FDA4();
            if (lbl_1_bss_BC != NULL) {
                MgTimerModeOffSet(lbl_1_bss_BC);
            }
            MgSeqModeNext();
        } else if (_CheckFlag(0x30002) == 0 && lbl_1_bss_BC == NULL && lbl_1_bss_3C * 60 - frame == 0x708) {
            lbl_1_bss_BC = MgTimerCreate(0);
            MgTimerParamSet(lbl_1_bss_BC, 0x708, 0, 0);
            MgTimerPosSet(lbl_1_bss_BC, 288.0f, 419.0f);
            MgTimerModeOnSet(lbl_1_bss_BC, 0);
        }
    }
}

/* Mode 6 (finish): stop the timers, store the own timer values as mgScore, fade the BGM out. */
void fn_1_C44(s16 mode, s16 frame)
{
    s32 i;
    s32 score;

    if (fn_1_11C0(mode, frame) == 0 && frame == 0) {
        MgTimerModeOffSet(lbl_1_bss_B8);
        fn_1_FDA4();
        if (lbl_1_bss_BC != NULL) {
            MgTimerModeOffSet(lbl_1_bss_BC);
            MgTimerRecordDispOff(lbl_1_bss_BC);
        }
        if (_CheckFlag(0x30002)) {
            for (i = 0; i < 4; i++) {
                score = fn_1_FE2C(i);
                GwPlayer[i].mgScore = score;
            }
        }
        if (lbl_1_bss_AC != -1) {
            HuAudSStreamFadeOut(lbl_1_bss_AC, 1000);
            lbl_1_bss_AC = -1;
        }
    }
}

/* Mode 7 (preWin). Steps in bss_B4: 0 decide by the win or lose motion state (fn_1_2098), 1 wipe out, 2 wipe in
 * (circle mask reset to 640x480), 3 start the wipe, 4 wait for it, 5 wait (120 frames when a new record was set),
 * 6 done. Frame 0 reports the results with MgSeqWinSet, frame 0x5A stores the record. */
void fn_1_D6C(s16 mode, s16 frame)
{
    s32 done = 0;
    u16 win;

    if (fn_1_11C0(mode, frame) == 0) {
        if (_CheckFlag(0x30002)) {
            MgSeqModeSet(9);
            return;
        }
        if (frame == 0) {
            lbl_1_bss_B4 = 0;
            win = MgSeqWinSet(lbl_1_bss_78[0], lbl_1_bss_78[1], lbl_1_bss_78[2], lbl_1_bss_78[3]);
        }
        switch (lbl_1_bss_B4) {
            case 0:
                if (fn_1_2098(0) == 0) {
                    lbl_1_bss_B4 = 5;
                    lbl_1_bss_B0 = 120;
                    break;
                }
                lbl_1_bss_B4++;
                lbl_1_bss_B0 = 0;
            case 1:
                lbl_1_bss_B4++;
                fn_1_11C8();
                fn_1_1B08(2);
            case 2:
                if (fn_1_1204() != 0) {
                    break;
                }
                lbl_1_bss_B4++;
                lbl_1_bss_B0 = 0;
                lbl_1_bss_34 = 640.0f;
                lbl_1_bss_30 = 480.0f;
                fn_1_1B08(3);
                break;
            case 3:
                fn_1_1244();
                lbl_1_bss_B4++;
            case 4:
                if (fn_1_1278() != 0) {
                    break;
                }
                lbl_1_bss_B4++;
                if (lbl_1_bss_9C == 0) {
                    lbl_1_bss_B0 = 0;
                } else {
                    lbl_1_bss_B0 = 120;
                }
            case 5:
                if (--lbl_1_bss_B0 > 0) {
                    break;
                }
                lbl_1_bss_B4++;
            case 6:
                done = 1;
                break;
        }
        if (frame == 0x5A && lbl_1_bss_9C != 0 && !_CheckFlag(0x10010)) {
            MgTimerRecordSet(lbl_1_bss_B8, lbl_1_bss_A0);
        }
        if (done != 0) {
            MgSeqModeNext();
        }
    }
}

/* Mode 8 (winner): each player with a result gets 10 bonus coins unless flag 0x10010 is set. */
void fn_1_1084(s16 mode, s16 frame)
{
    s32 i;
    s16 newCoin;
    s16 coin;

    if (fn_1_11C0(mode, frame) == 0 && frame == 0) {
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_78[i] >= 0) {
                coin = GwPlayer[i].mgCoinBonus;
                newCoin = coin + 10;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = newCoin;
                }
            }
        }
    }
}

/* Mode 9 (fadeOut): nothing to do. */
void fn_1_115C(s16 mode, s16 frame)
{
    if (fn_1_11C0(mode, frame) != 0) {
        return;
    }
}

/* Mode 10 (close): shut down the model, character and timer objects. */
void fn_1_1194(s16 mode, s16 frame)
{
    fn_1_B064();
    fn_1_803C();
    fn_1_FFF8();
    fn_1_FB6C();
}

/* Debug/skip stub, always 0. */
s32 fn_1_11C0(s16 mode, s16 frame)
{
    return 0;
}

void fn_1_11C8(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}

s32 fn_1_1204(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_1B08(4);
    return 0;
}

void fn_1_1244(void)
{
    WipeCreate(1, 5, 60);
    fn_1_1B24(4);
}

s32 fn_1_1278(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}

/* Interpolates two camera states (position, rotation, zoom). */
void fn_1_12B0(M706CAMSTATE *a, M706CAMSTATE *b, M706CAMSTATE *out, f32 t)
{
    fn_1_6848(&a->pos, &b->pos, t, &out->pos);
    out->rot.x = fn_1_6374(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_6374(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_6374(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}

/*
 * Camera update hook of the race screens (one call per camera): intro and end camera blend by a state machine.
 * 0 start, 1 wait for the pan to stop, 2 wait for flag 0 (intro done), 3 swing from the start pose
 * (data_0[1]) to the first pose, 4 short hold, 5 settle behind the player, 6 follow the player until the end
 * flag (3), then the shadow camera of screen 1 is set. The viewport follows the circle mask bss_30/bss_34.
 */
void fn_1_1370(OMOBJ *obj, u32 mask, s32 cam)
{
    s32 swingFrames = 150;
    s32 settleFrames = 60;
    f32 offset = -350.0f;
    M706CAMWORK *work = obj->data;
    M706CAM *c = &work->cam[cam];
    OMCAMERAVIEW *view = &c->view;
    OMCAMERAVIEW *viewEnd = &c->viewEnd;
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 w = 640.0f;
    f32 h = 480.0f;
    f32 t;
    Vec target;

    switch (c->state) {
    case 0:
        c->state++;
        c->timer = 0;
        c->unkA0 = 0.01f;
        fn_1_3A3C((Vec *)lbl_1_data_148);
    case 1:
        if (fn_1_44A0(mask) != 0) {
            break;
        }
        c->state++;
        c->timer = 0;
    case 2:
        if (fn_1_1AF0(0) == 0) {
            break;
        }
        c->state++;
        c->timer = 0;
    case 3:
        t = (f32)c->timer * (1.0 / (f32)swingFrames);
        t = sin(3.141592653589793 * (90.0 * t) / 180.0);
        fn_1_6848(&viewEnd->center, &lbl_1_data_0[1].center, t, &view->center);
        view->rot.x = fn_1_6374(viewEnd->rot.x, lbl_1_data_0[1].rot.x, t);
        view->rot.y = fn_1_6374(viewEnd->rot.y, lbl_1_data_0[1].rot.y, t);
        view->rot.z = fn_1_6374(viewEnd->rot.z, lbl_1_data_0[1].rot.z, t);
        view->zoom = viewEnd->zoom + t * (lbl_1_data_0[1].zoom - viewEnd->zoom);
        if (++c->timer < swingFrames) {
            break;
        }
        c->state++;
        c->timer = 0;
    case 4:
        if (++c->timer < 0x12) {
            break;
        }
        c->state++;
        c->timer = 0;
        fn_1_1B08(1);
    case 5:
        t = (f32)c->timer * (1.0 / (f32)settleFrames);
        target = lbl_1_bss_0[cam];
        target.z += offset;
        fn_1_6848(&lbl_1_data_0[1].center, &target, t, &view->center);
        view->zoom = lbl_1_data_0[1].zoom + t * (lbl_1_data_0[2].zoom - lbl_1_data_0[1].zoom);
        if (++c->timer < settleFrames) {
            break;
        }
        c->state++;
        c->timer = 0;
    case 6:
        if (fn_1_1AF0(3) != 0) {
            c->state++;
            c->timer = 0;
            if (mask == 1) {
                fn_1_3400(mask, (Vec *)lbl_1_data_148, &c->target, 20.0f, 800.0f);
                Hu3DShadowMultiTPLvlSet(0.8f, (s16)mask);
                Hu3DShadowMultiColSet(0x46, 0x46, 0x64, (s16)mask);
            }
        } else {
            target = lbl_1_bss_0[cam];
            target.z += offset;
            fn_1_6848(&view->center, &target, 0.1f, &view->center);
        }
        break;
    }
    switch (mask) {
    case 1:
        x = 0.0f;
        y = 0.0f;
        w = lbl_1_bss_34 - 1.0;
        h = lbl_1_bss_30 - 1.0;
        break;
    case 2:
        x = (s32)(1.0 + lbl_1_bss_34);
        y = 0.0f;
        w = 640.0 - x;
        h = lbl_1_bss_30 - 1.0;
        break;
    case 4:
        x = 0.0f;
        y = (s32)(1.0 + lbl_1_bss_30);
        w = lbl_1_bss_34 - 1.0;
        h = 480.0 - y;
        break;
    case 8:
        x = (s32)(1.0 + lbl_1_bss_34);
        y = (s32)(1.0 + lbl_1_bss_30);
        w = 640.0 - x;
        h = 480.0 - y;
        break;
    }
    fn_1_3744(mask, x, y, w, h);
}

#pragma dont_inline on
/* Flags: lbl_1_bss_1B4[idx], set by the objects and polled by the modes. */
s32 fn_1_1AF0(s32 idx)
{
    return lbl_1_bss_44[idx];
}
#pragma dont_inline reset

void fn_1_1B08(s32 idx)
{
    lbl_1_bss_44[idx] = 1;
}

void fn_1_1B24(s32 idx)
{
    lbl_1_bss_44[idx] = 0;
}

s32 fn_1_1B40(s32 idx)
{
    return lbl_1_data_170[idx & 3];
}

#pragma dont_inline on
s32 fn_1_1B5C(s32 idx)
{
    return lbl_1_data_180[idx & 3];
}
#pragma dont_inline reset

/* 1 when the screen position of pos (camera cam) is inside the 576 x 480 view. */
s32 fn_1_1B78(s32 cam, Vec *pos)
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

/* 1 when any of the four corner points of the box (half size sx, sy, sz) around pos is on screen. */
s32 fn_1_1C34(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz)
{
    static const Vec offsets[4] = {
        { -1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { -1.0f, -1.0f, -1.0f }, { 1.0f, -1.0f, -1.0f },
    };
    M706CAM *c = fn_1_3618(cam);
    const Vec *off = offsets;
    Vec p;
    s32 n = 4;
    s32 i;

    if (c != NULL) {
        for (i = 0; i < n; i++, off++) {
            p.x = pos->x + off->x * sx;
            p.y = pos->y + off->y * sy;
            p.z = pos->z + off->z * sz;
            if (fn_1_1B78(cam, &p) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

/* Cameras of mask that see a box of half size (sx, sy, sz) around pos (+ offset). */
u32 fn_1_1DA0(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz)
{
    u32 bit = 1;
    Vec p;
    s32 i;

    if (lbl_1_bss_44[3] == 0) {
        mask &= fn_1_35F0();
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
            if (fn_1_1C34(bit, &p, sx, sy, sz) == 0) {
                mask &= ~bit;
            }
        }
    }
    return mask;
}
#pragma dont_inline on
void fn_1_1FA4(s32 idx, Vec *pos)
{
    lbl_1_bss_0[idx] = *pos;
}
#pragma dont_inline reset

void fn_1_1FD0(s32 idx, Vec *pos)
{
    *pos = lbl_1_bss_0[idx];
}

/* 1 when every player has an own timer (flag 0x30002). */
#pragma dont_inline on
s32 fn_1_1FFC(void)
{
    return lbl_1_bss_40;
}
#pragma dont_inline reset

/* Timer value of player idx (own timers) or the shared timer. */
s32 fn_1_200C(s32 idx)
{
    if (lbl_1_bss_40 != 0 && idx >= 0) {
        return fn_1_FE2C(idx);
    }
    return MgTimerValueGet(lbl_1_bss_B8);
}

/* Time limit in frames. */
#pragma dont_inline on
s32 fn_1_206C(void)
{
    return lbl_1_bss_3C * 60;
}
#pragma dont_inline reset

#pragma dont_inline on
/* Flags: lbl_1_bss_1B4[idx], set by the objects and polled by the modes. */
s32 fn_1_2080(s32 idx)
{
    return lbl_1_bss_78[idx];
}
#pragma dont_inline reset

#pragma dont_inline on
/* 0 while nobody finished, else 1 if player idx finished and -1 if not. */
s32 fn_1_2098(u32 idx)
{
    s32 i;
    s32 ret;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_78[i] >= 0) {
            break;
        }
    }
    if (i >= 4) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (idx == lbl_1_bss_68[i]) {
            if (lbl_1_bss_78[i] >= 0) {
                ret = 1;
            } else {
                ret = -1;
            }
            return ret;
        }
    }
}
#pragma dont_inline reset

void fn_1_2154(s32 idx, s32 arg1, s32 arg2)
{
    idx &= 3;
    lbl_1_bss_68[idx] = arg1;
    lbl_1_bss_58[idx] = arg2;
}

#pragma dont_inline on
/* Mark player idx ready. */
void fn_1_2184(s32 idx)
{
    idx &= 3;
    lbl_1_bss_88[idx] = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
/* 1 when every player is ready. */
s32 fn_1_21A4(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_88[i] == 0) {
            return 0;
        }
    }
    return 1;
}
#pragma dont_inline reset

/* Object manager root: the first object just holds a hook slot. */
void fn_1_21F4(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_22B8);
    lbl_1_bss_358[0] = obj;
    lbl_1_bss_354 = lbl_1_bss_350 = lbl_1_bss_34C = lbl_1_bss_348 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_6080();
}

void fn_1_22B4(OMOBJ *obj)
{
}

void fn_1_22B8(OMOBJ *obj)
{
}

/* Light manager. */
void fn_1_22BC(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color)
{
    OMOBJ *obj;
    M706LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_23C4);
    lbl_1_bss_354 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706LIGHT), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M706LIGHT));
    work->pos = *pos;
    work->target = *target;
    work->color = *color;
    work->light = -1;
    PSVECSubtract(&work->target, &work->pos, &work->dir);
    PSVECNormalize(&work->dir, &work->dir);
}

void fn_1_23C4(OMOBJ *obj)
{
    M706LIGHT *work = lbl_1_bss_354->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_241C(void)
{
    M706LIGHT *work = lbl_1_bss_354->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_3A3C(&work->dir);
}

#pragma dont_inline on
/* Takes the light of the named object of a model (NULL = first) as the scene light. */
void fn_1_2480(s32 model, void *lightInfo, s32 arg2)
{
    M706LIGHT *work = lbl_1_bss_354->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_3A3C(&work->dir);
    }
}
#pragma dont_inline reset

void fn_1_2534(void (*func)(OMOBJ *obj))
{
    M706LIGHT *work = lbl_1_bss_354->data;

    work->update = func;
}

void fn_1_255C(Vec *pos)
{
    M706LIGHT *work = lbl_1_bss_354->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

void fn_1_25C4(Vec *dir)
{
    M706LIGHT *work = lbl_1_bss_354->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

Vec *fn_1_262C(void)
{
    M706LIGHT *work = lbl_1_bss_354->data;

    return &work->dir;
}

void fn_1_2654(s32 r, s32 g, s32 b, s32 a)
{
    M706LIGHT *work = lbl_1_bss_354->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}

/* Fog manager. */
void fn_1_26D8(HUPROCESS *objman, M706FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M706FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_27D8);
    lbl_1_bss_350 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M706FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    for (i = 0; table->layer != -1; i++, table++) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_2830);
    }
}

void fn_1_27D8(OMOBJ *obj)
{
    M706LIGHT *work = lbl_1_bss_350->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_2830(s16 layer)
{
    M706FOGWORK *work = lbl_1_bss_350->data;
    M706FOG *entry = work->table;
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

void fn_1_2924(void (*func)(OMOBJ *obj))
{
    M706FOGWORK *work;

    if (lbl_1_bss_350 != NULL) {
        work = lbl_1_bss_350->data;
        work->update = func;
    }
}

void fn_1_2964(f32 scale)
{
    M706FOGWORK *work;

    if (lbl_1_bss_350 != NULL) {
        work = lbl_1_bss_350->data;
        work->scale = scale;
    }
}

void fn_1_29A4(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    OMOBJ *obj;
    M706CAMWORK *work;
    M706CAM *cam;
    s32 i;
    u32 bit;
    s32 last = 0;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_2D10);
    lbl_1_bss_34C = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M706CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 20.0f;
    work->shadowColor = lbl_1_data_19C;
    if (lbl_1_bss_354 == NULL) {
        work->lightDir = lbl_1_data_190;
    } else {
        work->lightDir = *fn_1_262C();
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

void fn_1_2D10(OMOBJ *obj)
{
    M706CAMWORK *work = obj->data;
    M706CAM *cam;
    s32 i;
    s32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (work->mask & bit) {
            cam = &work->cam[i];
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            if (work->shadowScale > 0.0) {
                fn_1_3400(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_2F24(obj, bit, i);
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
void fn_1_2F24(OMOBJ *obj, s32 mask, s32 idx)
{
    M706CAMWORK *work = obj->data;
    M706CAM *cam = &work->cam[idx];

    fn_1_301C(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}

/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */
void fn_1_301C(OMOBJ *obj, s32 mask, s32 idx)
{
    M706CAMWORK *work = obj->data;
    M706CAM *cam = &work->cam[idx];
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

static const Vec lbl_1_rodata_160[2] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };
/* Shadow camera for the light direction: fov and half size of the shadowed area. */
static inline f32 m706Tanf(f32 x) { return (f32)tan((f64)x); }

void fn_1_3400(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    Vec *up = (Vec *)lbl_1_rodata_160;
    f32 half;
    f32 dist;

    half = M_PI * (fov / 2.0f) / 180.0;
    dist = size / m706Tanf(half);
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

s32 fn_1_35AC(u32 mask)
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
u32 fn_1_35F0(void)
{
    M706CAMWORK *work = lbl_1_bss_34C->data;

    return work->mask;
}
#pragma dont_inline reset

/* Camera state of the first camera in mask, NULL without a camera manager. */
#pragma dont_inline on
M706CAM *fn_1_3618(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAM *ret = NULL;
    M706CAMWORK *work;
    s32 i;
    s32 idx;
    u32 bits;

    if (obj != NULL) {
        work = obj->data;
        bits = mask;
        /* fn_1_35AC (index of the lowest set bit) written out */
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

void fn_1_36A8(M706CAMFUNC func)
{
    M706CAMWORK *work = lbl_1_bss_34C->data;

    work->update = func;
}

void fn_1_36D0(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;
    M706CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->aspect = aspect;
        }
    }
}

void fn_1_3744(s32 mask, f32 x, f32 y, f32 w, f32 h)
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
    fn_1_390C(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_398C(mask, x, y, w, h);
}

void fn_1_390C(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;
    M706CAM *cam;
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

void fn_1_398C(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;
    M706CAM *cam;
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

void fn_1_3A0C(f32 v)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;

    work->unk8 = v;
}

void fn_1_3A3C(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}

Vec *fn_1_3A8C(void)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;

    return &work->lightDir;
}

void fn_1_3ABC(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}

/* Reads the pose of the cameras in mask from the Hu3D camera of a model and stores it as camera state. */
void fn_1_3AF4(s32 mask, s32 model)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;
    M706CAM *cam;
    M706CAM *c;
    M706CAMWORK *work2;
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
            work2 = obj->data;
            c = &work2->cam[i];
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
void fn_1_3F48(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;
    M706CAM *cam;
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
void fn_1_4000(s32 mask)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;
    M706CAM *cam;
    M706CAM *c;
    M706CAMWORK *w2;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            if (cam->active != 0) {
                w2 = obj->data;
                c = &w2->cam[i];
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
s32 fn_1_44A0(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_34C;
    M706CAMWORK *work = obj->data;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if ((mask & bit) && work->cam[i].active != 0) {
            return 1;
        }
    }
    return 0;
}

/* Finds the camera position (written to out) from which all spheres selected by `mask` fit the viewport looking
 * along params->direction. Returns the camera distance. */
f64 fn_1_4524(u32 mask, M706FITPARAMS *params, M706FITSPHERE *spheres, s32 count, Vec *out)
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
    M706FITSPHERE *sphere;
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
            nearZ = M706_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M706_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M706_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M706_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M706_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M706_FIT_MAX(distanceX, distanceY);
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

void fn_1_4AD0(HUPROCESS *objman, void *data)
{
    OMOBJ *obj;
    M706SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_4B6C);
    lbl_1_bss_348 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M706SNDWORK));
    work->table = data;
    fn_1_4BD4(obj);
}

void fn_1_4B6C(OMOBJ *obj)
{
    M706SNDWORK *work = lbl_1_bss_348->data;

    fn_1_4C2C(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}

void fn_1_4BD4(OMOBJ *obj)
{
    M706SNDWORK *work = lbl_1_bss_348->data;
    M706SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->active = -1;
    }
}

void fn_1_4C2C(OMOBJ *obj)
{
    M706SNDWORK *work = lbl_1_bss_348->data;
    M706SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active != -1) {
            if (HuAudFXStatusGet(snd->active) != 2) {
                snd->active = -1;
            } else {
                if (snd->d != 0) {
                    HuAudFXPanning(snd->active, (s16)fn_1_4EB0(snd->c, (Vec *)snd->f));
                }
                if (snd->e != 0) {
                    HuAudFXVolSet(snd->active, (s16)fn_1_50D0(snd->c, (Vec *)snd->f));
                }
            }
        }
    }
}

void fn_1_4CFC(void (*func)(OMOBJ *obj))
{
    M706FOGWORK *work;

    if (lbl_1_bss_348 != NULL) {
        work = lbl_1_bss_348->data;
        work->update = func;
    }
}

void fn_1_4D3C(f32 x)
{
    fn_1_4D68(1, x);
}

/* Pan (0..127) for the camera mask from a screen X already scaled into the viewport. */
s32 fn_1_4D68(s32 mask, f32 x)
{
    M706SNDWORK *work;
    M706SNDRANGE *range;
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
s32 fn_1_4E84(Vec *pos)
{
    return fn_1_4EB0(1, pos);
}
#pragma dont_inline reset

s32 fn_1_4EB0(s32 mask, Vec *pos)
{
    M706CAMWORK *camWork = lbl_1_bss_34C->data;
    M706CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_35AC(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_4D68(mask, x);
}

s32 fn_1_50A4(Vec *pos)
{
    return fn_1_50D0(1, pos);
}

s32 fn_1_50D0(s32 mask, Vec *pos)
{
    M706SNDWORK *work;
    M706CAMWORK *camWork;
    M706CAM *cam;
    M706SNDRANGE *range;
    Mtx mtx;
    Vec local;
    f32 dist;
    f32 factor;
    s32 vol = 127;

    if (lbl_1_bss_348 != NULL) {
        work = lbl_1_bss_348->data;
        camWork = lbl_1_bss_34C->data;
        cam = &camWork->cam[fn_1_35AC(mask)];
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

void fn_1_5334(s32 effect, Vec *pos)
{
    fn_1_5368(1, effect, pos);
}

/* Play an effect per camera in mask with both pan and volume from the position; returns the last handle. */
s32 fn_1_5368(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_50D0(bit, pos), fn_1_4EB0(bit, pos));
        }
    }
    return handle;
}

void fn_1_5808(s32 effect, Vec *pos)
{
    fn_1_583C(1, effect, pos);
}

/* Plays a sound effect once per camera in the mask, panned by the position's screen X. Returns the last handle. */
s32 fn_1_583C(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayPan(effect, (s16)fn_1_4EB0(bit, pos));
        }
    }
    return handle;
}

void fn_1_5A7C(s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_5AC0(1, effect, pos, panOn, volOn);
}

/* Play an effect per camera in mask and queue it so fn_1_46D0 keeps updating its pan and volume. */
s32 fn_1_5AC0(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_4EB0(bit, pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_50D0(bit, pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_6008(bit, effect, handle, pos, panOn, volOn);
        }
    }
    return handle;
}

#pragma dont_inline on
void fn_1_5FBC(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_6008(1, effect, handle, pos, panOn, volOn);
}
#pragma dont_inline reset

void fn_1_6008(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    M706SNDWORK *work = lbl_1_bss_348->data;
    M706SND *snd = work->queue;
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

/* Model/motion data cache: lbl_1_bss_358 holds the data numbers, lbl_1_bss_218 the created models. */
#pragma dont_inline on
void fn_1_6080(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_208[i] = -1;
        lbl_1_bss_C8[i] = -1;
    }
}
#pragma dont_inline reset

/* Index of the model cache slot for a data number, claiming a free slot; -1 if the cache is full. */
s32 fn_1_60D8(s32 key)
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

/* Create the model of a data number once and link further uses to it. */
#pragma dont_inline on
s32 fn_1_615C(s32 dataNum)
{
    s32 slot;
    s32 model;
    s32 i;
    s32 cur;
    s32 found;

    /* fn_1_60D8 (slot search) written out */
    if (dataNum != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_208[i];
            if (dataNum == cur) {
                found = i;
                goto done;
            }
            if (cur == -1) {
                lbl_1_bss_208[i] = dataNum;
                found = i;
                goto done;
            }
        }
    }
    found = -1;
done:
    slot = found;
    if (slot >= 0) {
        model = lbl_1_bss_C8[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_C8[slot] = model;
            return model;
        }
        return Hu3DModelLink(model);
    }
    return -1;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_6264(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;
    s32 i;
    s32 cur;
    s32 found;

    /* fn_1_60D8 (slot search) written out */
    if (dataNum != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_208[i];
            if (dataNum == cur) {
                found = i;
                goto done;
            }
            if (cur == -1) {
                lbl_1_bss_208[i] = dataNum;
                found = i;
                goto done;
            }
        }
    }
    found = -1;
done:
    slot = found;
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
#pragma dont_inline reset

#pragma dont_inline on
/* Angle lerp from a to b along the shortest way, result in [0, 360). */
f32 fn_1_6374(f32 a, f32 b, f32 t)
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
f32 fn_1_6490(f32 a, f32 b)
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

/* Heading (degrees) from a toward b in the XZ plane. */
f32 fn_1_6544(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}

/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */
f32 fn_1_65E0(Vec *a, Vec *b)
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
f32 fn_1_66DC(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}

#pragma dont_inline on
/* Linear interpolation of two vectors. */
void fn_1_6848(Vec *a, Vec *b, f32 t, Vec *out)
{
    out->x = a->x + t * (b->x - a->x);
    out->y = a->y + t * (b->y - a->y);
    out->z = a->z + t * (b->z - a->z);
}
#pragma dont_inline reset

/*
 * Launch velocity for a jump from start to end under gravity. The vertical speed is at least
 * initialVerticalSpeed (raised when end is above start). Returns the flight time in frames.
 */
s32 fn_1_68A0(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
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

/* Closest points of two segments; returns 1 if they touch (closest points less than 0.1 apart). */
s32 fn_1_6C0C(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest)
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
        fn_1_6F40(secondStart, &secondDirection, firstStart, 0, secondClosest, &ratio);
    } else if (secondLengthSquared < 0.010000001f) {
        *secondClosest = *secondStart;
        fn_1_6F40(firstStart, &firstDirection, secondStart, 0, firstClosest, &ratio);
    } else {
        PSVECSubtract(secondStart, firstStart, &offset);
        directionDot = -PSVECDotProduct(&firstDirection, &secondDirection);
        denominator = (firstLengthSquared * secondLengthSquared) - (directionDot * directionDot);
        if (fabs(denominator) < 0.10000000149011612) {
            fn_1_70E4(firstStart, firstEnd, &firstDirection, secondStart, secondEnd, &secondDirection, firstClosest,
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
                fn_1_75F4(firstStart, &firstDirection, secondStart, &secondDirection, firstRatio, secondRatio,
                    firstClosest, secondClosest);
            }
        }
    }
    return PSVECSquareDistance(firstClosest, secondClosest) < 0.010000001f;
}


/* Projects a point onto a segment (origin, direction), optionally clamping the fraction to 0..1. */
void fn_1_6F40(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio)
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

typedef struct M706ProjRatios_s {
    f32 start;
    f32 end;
} M706PROJRATIOS;

/* Closest points of two nearly parallel segments, from the projections of the second segment's endpoints. */
void fn_1_70E4(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest)
{
    Vec secondEndProjection;
    M706PROJRATIOS ratios;
    f32 middleRatio;

    fn_1_6F40(firstStart, firstDirection, secondStart, 1, firstClosest, &ratios.start);
    fn_1_6F40(firstStart, firstDirection, secondEnd, 1, &secondEndProjection, &ratios.end);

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

        fn_1_6F40(secondStart, secondDirection, firstClosest, 1, secondClosest, &middleRatio);
    }
}

#define M706_CLAMP01(x) (0.0f > (1.0f < (x) ? 1.0f : (x)) ? 0.0f : (1.0f < (x) ? 1.0f : (x)))

/* Closest points of two segments when the unclamped solution leaves a segment: clamps the ratios one segment at a time. */
void fn_1_75F4(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest)
{
    if ((firstRatio < 0.0f || firstRatio > 1.0f) && (secondRatio < 0.0f || secondRatio > 1.0f)) {
        firstRatio = M706_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_6F40(secondStart, secondDirection, firstClosest, 1, secondClosest, &secondRatio);
        if (secondRatio < 0.0f || secondRatio > 1.0f) {
            secondRatio = M706_CLAMP01(secondRatio);
            PSVECScale(secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            fn_1_6F40(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
            fn_1_6F40(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
        }
    } else if (firstRatio < 0.0f || firstRatio > 1.0f) {
        firstRatio = M706_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_6F40(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
    } else if (secondRatio < 0.0f || secondRatio > 1.0f) {
        secondRatio = M706_CLAMP01(secondRatio);
        PSVECScale(secondDirection, secondClosest, secondRatio);
        PSVECAdd(secondClosest, secondStart, secondClosest);
        fn_1_6F40(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
    }
}

/* Scene objects and racers. */
#pragma dont_inline on
void fn_1_7F40(HUPROCESS *objman)
{
    OMOBJ *obj;
    s32 i;

    lbl_1_bss_3C4 = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_80B0);
    fn_1_8060(lbl_1_bss_3C4);
    omMakeGroupEx(objman, 0, 4);
    for (i = 0; i < 4; i++) {
        obj = lbl_1_bss_3B4[i] = omAddObjEx(objman, 0xA, 1, 9, 0, fn_1_8234);
        obj->work[0] = i;
        obj->work[1] = i;
        obj->work[2] = i;
        fn_1_2154(i, i, GwPlayerConf[i].charNo);
    }
}
#pragma dont_inline reset

void fn_1_803C(void)
{
    CharModelKill(-1);
}

void fn_1_8060(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_364[i] = NULL;
    }
    lbl_1_bss_360 = 0;
}

/* Player manager object function: count down the timers of every player work. */
void fn_1_80B0(OMOBJ *obj)
{
    M706PLAYER *p;
    s32 i;

    if (lbl_1_bss_360 == 0) {
        lbl_1_bss_360 = 1;
    }
    for (i = 0; i < 4; i++) {
        p = lbl_1_bss_364[i];
        if (p != NULL) {
            fn_1_8144(p);
            fn_1_A0CC(p);
        }
    }
}

void fn_1_8144(M706PLAYER *p)
{
}

/* Registers a player work in the first free slot of bss_364 and puts it on its start position. */
void fn_1_8148(M706PLAYER *p)
{
    s32 i;
    s32 slot;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_364[i] == NULL) {
            lbl_1_bss_364[i] = p;
            slot = p->slot;
            p->pos = lbl_1_data_230[slot];
            p->pos.y += p->body.radius;
            p->body.lastPos = p->pos;
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
            p->rot.y = lbl_1_data_260[slot];
            return;
        }
    }
}

#pragma dont_inline on
/* Player object create (work[0] = player index, work[1] = value for playerNo, work[2] = start slot): player work,
 * character model with its motions, item and effect models, the three collision bodies and the start position. */
void fn_1_8234(OMOBJ *obj)
{
    M706PLAYER *p;
    M706BODY *b;
    M706PLAYER *player;
    M706PARAMS *params;
    s32 *tbl;
    s32 idx;
    s32 charNo;
    s32 i;
    s32 j;
    s32 model;
    s32 slot;
    char *hook;
    s32 slotArg;
    s32 playerNo;
    s32 motion;

    player = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706PLAYER), HU_MEMNUM_OVL);
    obj->data = player;
    memset(player, 0, sizeof(M706PLAYER));
    obj->stat |= 0x100;
    p = player;
    idx = obj->work[0];
    player->playerIdx = idx;
    charNo = GwPlayerConf[idx].charNo;
    player->charNo = charNo;
    p->playerNo = playerNo = obj->work[1];
    p->slot = slotArg = obj->work[2];
    p->parity = slotArg & 1;
    p->active = 1;
    p->camMask = 0xFFFF;
    p->iscom = GwPlayerConf[idx].iscom;
    p->dif = GwPlayerConf[idx].dif & 3;
    p->unk344 = 0;
    model = CharModelCreate(charNo, 0x10);
    *obj->mdlId = model;
    Hu3DModelCameraSet(model, p->camMask);
    Hu3DModelLayerSet(model, 3);
    CharEffectLayerSet(4);
    for (i = 0; i < 9; i++) {
        motion = CharMotionCreate(charNo, lbl_1_data_1A0[i]);
        obj->mtnId[i] = motion;
    }
    CharMotionDataClose(charNo);
    p->itemModel = fn_1_615C(lbl_1_data_310[idx]);
    Hu3DModelCameraSet(p->itemModel, p->camMask);
    Hu3DModelLayerSet(p->itemModel, 3);
    hook = CharModelItemHookGet(charNo, 0x10, 2);
    Hu3DModelHookSet(model, hook, p->itemModel);
    p->effModel = fn_1_615C(0x550013);
    Hu3DModelCameraSet(p->effModel, 1);
    Hu3DModelLayerSet(p->effModel, 3);
    Hu3DModelAttrSet(p->effModel, 1);
    p->motion = -1;
    fn_1_96C4(obj, 1);
    params = &p->params;
    *params = lbl_1_data_2BC;
    tbl = lbl_1_data_308;
    params->height = CharModelHeightGet(charNo);
    for (; tbl[0] >= 0; tbl += 2) {
        if ((u32)tbl[0] == charNo) {
            params->unk48 = tbl[1];
            break;
        }
    }
    b = &p->body;
    b->active = 1;
    b->mask = fn_1_1B5C(playerNo) | 0x10 | 0x40 | 0x400;
    b->type = 0;
    b->id = idx;
    b->kind = 0;
    b->obj = obj;
    b->update = fn_1_9448;
    b->hit = fn_1_9FC4;
    b->pos = &p->pos;
    b->vel = &p->vel;
    b->lastPos = *b->pos;
    b->radius = 80.0f;
    b->unk4C = 0.0f;
    b->height = params->height;
    b->unk54 = 1.0f;
    fn_1_11C64(b);
    b = &p->bodyB;
    b->active = 1;
    b->mask = p->body.mask;
    b->type = 0;
    b->id = idx;
    b->kind = 0;
    b->obj = obj;
    b->ignore = obj;
    b->hit = fn_1_9FC4;
    b->pos = &p->posB;
    b->vel = &p->vel;
    b->radius = 75.0f;
    b->unk54 = 1.0f;
    fn_1_11C64(b);
    b = &p->bodyC;
    b->active = 1;
    b->mask = p->body.mask;
    b->type = 0;
    b->id = idx;
    b->kind = 0;
    b->obj = obj;
    b->ignore = obj;
    b->hit = fn_1_9FC4;
    b->pos = &p->posC;
    b->vel = NULL;
    b->radius = 75.0f;
    b->unk54 = 1.0f;
    fn_1_11C64(b);
    for (j = 0; j < 4; j++) {
        if (lbl_1_bss_364[j] == NULL) {
            lbl_1_bss_364[j] = p;
            slot = p->slot;
            p->pos = lbl_1_data_230[slot];
            p->pos.y += p->body.radius;
            p->body.lastPos = p->pos;
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
            p->rot.y = lbl_1_data_260[slot];
            break;
        }
    }
    p->body.lastPos = p->pos;
    p->posB = p->pos;
    p->bodyB.lastPos = p->pos;
    p->posC = p->pos;
    p->bodyC.lastPos = p->pos;
    player->state = 0;
    player->voiceFlag = 1;
    obj->objFunc = fn_1_87F8;
}
#pragma dont_inline reset

/* Player object function: runs the player state steps, then applies the motion request and the velocity. */
void fn_1_87F8(OMOBJ *obj)
{
    M706PLAYER *player = obj->data;
    M706PLAYER *p = player;
    M706PARAMS *params = &p->params;

    p->body.unk54 = 1.0f;
    fn_1_A618(p);
    fn_1_95E8(p);
    if ((u32)(p->body.active & 1) != 0) {
        fn_1_6848(&p->posB, &p->posC, 0.5f, &p->pos);
    }
    switch (player->state) {
        case 0:
            if (fn_1_89B4(p) != 0) {
                player->state++;
                p->step = 0;
            }
            break;
        case 1:
            if (fn_1_8A6C(p) != 0) {
                player->state++;
                p->step = 0;
            }
            break;
        case 2:
            if (fn_1_8E8C(p) != 0) {
                player->state++;
                p->step = 0;
            }
            break;
        case 3:
            if (fn_1_9074(p) != 0) {
                player->state++;
                p->step = 0;
            }
            break;
    }
    fn_1_965C(obj);
    PSVECAdd(&p->pos, &p->vel, &p->pos);
    if (p->pos.y <= -400.0 + p->body.radius) {
        p->pos.y = -400.0 + p->body.radius;
    }
    fn_1_918C(obj);
}

/* Player state 0/1: remember the start position, wait for the main mode. Returns 1 when done. */
s32 fn_1_89B4(M706PLAYER *p)
{
    M706PARAMS *params = &p->params;
    s32 done = 0;

    switch (p->step) {
        case 0:
            p->step++;
            p->timer = 0;
            p->savePos = p->pos;
            fn_1_1FA4(p->playerNo, &p->pos);
        case 1:
            if (MgSeqModeGet() != 5) {
                break;
            }
            p->step++;
            p->timer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

/* Player movement state: pad or COM AI chooses the heading and speed, then physics and jump are stepped. */
s32 fn_1_8A6C(M706PLAYER *p)
{
    M706PARAMS *params = &p->params;
    s32 done = 0;
    M706PLAYER *p2;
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
            if (MgSeqModeGet() == 6) {
                p->step++;
                p->timer = 0;
                break;
            }
            if (p->iscom != 0) {
                fn_1_A118(p);
            } else if (p->active != 0) {
                p2 = p;
                if (fn_1_2080(p2->playerIdx) < 0) {
                    pad = GwPlayerConf[p2->playerIdx].padNo;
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
    fn_1_98F4(p);
    fn_1_9E10(p);
    return done;
}

/* Player state after the race: physics runs until the finish flag, then the player is placed on the podium
 * start spot (data_270, slot) and waits for every player to be ready. Returns 1 when done. */
s32 fn_1_8E8C(M706PLAYER *p)
{
    M706PARAMS *params = &p->params;
    s32 done = 0;
    s32 slot;
    M706PLAYER *p2;

    switch (p->step) {
        case 0:
            p->step++;
            p->timer = 0;
        case 1:
            fn_1_98F4(p);
            fn_1_9E10(p);
            if (fn_1_1AF0(3) == 0) {
                break;
            }
            p->step++;
            p->timer = 0;
            p->motionSet = 0;
            slot = p->slot;
            p->pos = lbl_1_data_270[slot];
            p->pos.y += p->body.radius;
            if (fn_1_2080(p->playerNo) >= 0) {
                p->pos.y += 150.0;
            } else {
                p->pos.y += 50.0;
            }
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
            p->rot.y = lbl_1_data_2A0[slot];
            p->rot.x = p->rot.z = 0.0f;
            p->body.active = 0;
            fn_1_9604(p, params->unk20, 1.0f);
            if (p->active != 0) {
                p2 = p;
                fn_1_2184(p2->playerIdx);
            }
        case 2:
            if (MgSeqModeGet() != 8) {
                break;
            }
            if (fn_1_21A4() == 0) {
                break;
            }
            p->step++;
            p->timer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

/* Player goal state: win or lose motion, then waits 90 frames. Returns 1 when done. */
s32 fn_1_9074(M706PLAYER *p)
{
    M706PARAMS *params = &p->params;
    s32 done = 0;
    M706PLAYER *p2;

    switch (p->step) {
        case 0:
            if (fn_1_2098(p->playerNo) > 0) {
                fn_1_9604(p, params->motion[0], 1.0f);
            } else {
                fn_1_9604(p, params->motion[1], 1.0f);
            }
            if (p->active != 0) {
                p2 = p;
                p2->voiceFlag = 0;
                CharModelVoiceVolSet(p2->charNo, 0x7F);
            }
            p->step++;
            p->timer = 0;
            break;
        case 1:
            if (++p->timer < 0x5A) {
                break;
            }
            p->step++;
            p->timer = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

/* Player animation and effects each frame: motion shift end, dust, voice pan, and the positions of the two side bodies. */
void fn_1_918C(OMOBJ *obj)
{
    M706PLAYER *player = obj->data;
    M706PLAYER *p = player;
    s32 model = *obj->mdlId;
    f32 rot;
    f32 radius;

    player->animFrame++;
    if (p->attr & 0x40000001) {
        if ((s16)CharMotionShiftIDGet(player->charNo) < 0) {
            CharModelAttrSet(player->charNo, 0x40000001);
            p->attr = 0;
        }
    }
    if (p->motionSet != 0) {
        if (fn_1_9868(obj) != 0) {
            p->motionSet = 0;
        }
    }
    fn_1_A7BC(p);
    CharModelVoicePanSet(player->charNo, fn_1_4E84(&p->pos));
    rot = p->rot.y;
    radius = 80.0f;
    p->bodyB.active = p->body.active;
    p->bodyB.lastPos = p->pos;
    p->posB.x = p->pos.x + radius * sin(M_PI * rot / 180.0);
    p->posB.y = p->pos.y;
    p->posB.z = p->pos.z + radius * cos(M_PI * rot / 180.0);
    p->bodyC.active = p->body.active;
    p->bodyC.lastPos = p->pos;
    p->posC.x = p->pos.x - radius * sin(M_PI * rot / 180.0);
    p->posC.y = p->pos.y;
    p->posC.z = p->pos.z - radius * cos(M_PI * rot / 180.0);
}

/* Play a character voice effect with the pan of the player position and queue it. */
void fn_1_93D4(OMOBJ *obj, s32 se)
{
    M706PLAYER *player = obj->data;
    M706PLAYER *p = player;
    s32 handle;

    handle = CharFXPlayPan(player->charNo, se, fn_1_4E84(&p->pos));
    fn_1_5FBC(se, handle, &p->pos, 1, 0);
}

#pragma dont_inline on
/* Collision body update callback: model position, camera mask, shadow, dust. */
void fn_1_9448(OMOBJ *obj)
{
    M706PLAYER *player = obj->data;
    M706PLAYER *p = player;
    s32 model = *obj->mdlId;
    u32 mask;
    Vec v;
    f32 y;
    f32 minZ;

    fn_1_A64C(p, model);
    mask = fn_1_1DA0(p->camMask, &p->pos, NULL, 250.0f, 150.0f, 300.0f);
    Hu3DModelCameraSet(model, mask);
    v = p->pos;
    v.x = lbl_1_data_230[p->slot].x;
    minZ = -40010.0f;
    if (v.z < minZ) {
        v.z = minZ;
    }
    fn_1_1FA4(p->playerNo, &v);
    fn_1_F920(p->playerNo, &p->pos, 180.0f, 1.0f);
    if (fn_1_1AF0(3) != 0) {
        Hu3DModelShadowSet(model);
        if (fn_1_2080(p->playerNo) >= 0) {
            y = (p->pos.y - p->body.radius) - 150.0;
            Hu3DModelPosSet(p->effModel, p->pos.x, y, p->pos.z);
            Hu3DModelAttrReset(p->effModel, 1);
        }
    }
}
#pragma dont_inline reset

/* Clear the pending motion request. */
void fn_1_95E8(M706PLAYER *p)
{
    p->reqMotion = -1;
    p->reqSpeed = 1.0f;
}

#pragma dont_inline on
/* Request motion and speed. */
void fn_1_9604(M706PLAYER *p, s32 motion, f32 speed)
{
    p->reqMotion = motion;
    p->reqSpeed = speed;
}
#pragma dont_inline reset

/* Request motion with the speed clamped to 0.8 .. 2.0. */
void fn_1_9610(M706PLAYER *p, s32 motion, f32 speed)
{
    if (speed < 0.8) {
        speed = 0.8f;
    }
    if (speed > 2.0) {
        speed = 2.0f;
    }
    p->reqMotion = motion;
    p->reqSpeed = speed;
}

/* Apply the pending motion request (obj is the player object). */
void fn_1_965C(OMOBJ *obj)
{
    M706PLAYER *player = obj->data;
    M706PLAYER *p = player;

    if (p->reqMotion != -1) {
        fn_1_96C4(obj, p->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, p->reqSpeed);
    }
}

/* Start motion index (-1 clears it) of the player object: shifts from the current one. */
void fn_1_96C4(OMOBJ *obj, s32 motion)
{
    M706PLAYER *player = obj->data;
    M706PLAYER *p = player;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        p->motion = -1;
    } else if (p->motion != motion && motion < 9) {
        if (p->motion < 0 || fn_1_1AF0(4) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_1C4[motion].speed;
            CharModelAttrSet(player->charNo, 0x40000002);
        }
        p->motion = motion;
        p->motionTime = 0;
        mot = obj->mtnId[lbl_1_data_1C4[motion].index];
        if (mot == -1) {
            p->motion = -1;
        } else {
            attr = lbl_1_data_1C4[motion].attr;
            p->attr = attr;
            attr &= ~0x40000001;
            CharMotionShiftSet(player->charNo, mot, 0.0f, shift, attr);
            CharMotionSpeedSet(player->charNo, 1.0f);
            if (attr & 0x40000004) {
                Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
            }
        }
    }
}

/* True when the player motion is finished (or none is set). */
s32 fn_1_9868(OMOBJ *obj)
{
    M706PLAYER *player = obj->data;
    M706PLAYER *p = player;

    if (p->motion == -1) {
        return 1;
    }
    if (CharMotionEndCheck(player->charNo)) {
        if ((s16)CharMotionShiftIDGet(player->charNo) < 0) {
            return 1;
        }
    }
    return 0;
}

/* Player physics step: tilt and heading follow the wanted direction, velocity follows the heading, hit slowdown,
 * and the motion request from the speed. */
void fn_1_98F4(M706PLAYER *p)
{
    M706PARAMS *params = &p->params;
    f32 yawScale = 30.0f;
    f32 tiltScale = 20.0f;
    f32 wantSpeed = p->speed;
    f32 maxSpeed = params->unkC;
    s32 wasSet;
    f32 oldRot;
    f32 turn;
    f32 target;
    f32 factor;
    M706PLAYER *p2;
    s32 mA;
    s32 mB;
    s32 mC;
    s32 mD;
    s32 mE;

    if (p->pos.z < -50000.0) {
        maxSpeed = 0.0f;
    }
    wasSet = p->motionSet;
    oldRot = p->rot.y;
    turn = wantSpeed * sin(M_PI * p->dir / 180.0);
    p->rot.z = fn_1_6374(p->rot.z, turn * -tiltScale, 0.15f);
    p->rot.y = fn_1_6374(p->rot.y, 180.0 + turn * -yawScale, 0.15f);
    if (fabsf(fn_1_6490(oldRot, p->rot.y)) >= 2.5) {
        if (++p->skidCount > 2) {
            if (p->active != 0) {
                p2 = p;
                HuAudFXPlay(lbl_1_data_320[p2->playerIdx]);
            }
            p->skidCount = -2;
        }
    } else {
        p->skidCount = 0;
    }
    factor = 1.35 * maxSpeed;
    turn = factor * sin(M_PI * p->rot.y / 180.0);
    factor = 0.05f;
    p->vel.x = p->vel.x + factor * (turn - p->vel.x);
    factor = 0.98f;
    p->vel.x = p->vel.x * factor;
    target = -maxSpeed;
    target *= 1.0 - 1.2 * fabs(sin(M_PI * p->rot.y / 180.0));
    p->vel.z = p->vel.z + 0.05 * (target - p->vel.z);
    if (p->timerB > 0) {
        p->vel.x *= 0.9;
        p->vel.z *= 0.9;
        if (p->hitFlag2 != 0) {
            p->motionSet = 1;
            mA = params->motion[8];
            p->reqMotion = mA;
            p->reqSpeed = 1.0f;
        }
    } else if (p->timerA > 0) {
        p->vel.x *= 0.96;
        p->vel.z *= 0.96;
        if (p->hitFlag != 0) {
            p->motionSet = 1;
            mB = params->motion[7];
            p->reqMotion = mB;
            p->reqSpeed = 1.0f;
        }
    } else if (wasSet == 0) {
        if ((p->attr & 0x40000001) == 0) {
            factor = PSVECMag(&p->vel);
            if (factor < 3.3333333333333335) {
                mC = params->motion[2];
                p->reqMotion = mC;
                p->reqSpeed = 1.0f;
            } else if (factor < 26.666666666666668) {
                mD = params->motion[3];
                p->reqMotion = mD;
                p->reqSpeed = 1.0f;
            } else {
                mE = params->motion[6];
                p->reqMotion = mE;
                p->reqSpeed = 1.0f;
            }
        }
        p->motionSet = 0;
    }
    p->hitFlag2 = 0;
    p->hitFlag = 0;
}

/* Jump and landing of the player: starts the jump when it leaves the ground, applies gravity, lands. */
void fn_1_9E10(M706PLAYER *p)
{
    M706PARAMS *params = &p->params;
    s32 m1;
    s32 m2;
    M706PLAYER *pa;
    M706PLAYER *pb;

    if (p->landing != 0) {
        if (p->motion == params->motion[5]) {
            if (p->motionSet == 0) {
                p->landing = 0;
            }
        } else {
            p->landing = 0;
        }
    }
    if (p->airborne == 0) {
        if ((u32)(p->body.active & 1) != 0) {
            if (p->hitObj == NULL) {
                if (p->ground == NULL) {
                    return;
                }
                p->airborne = 1;
                p->vel.y = params->unk10;
                p->motionSet = 1;
                m1 = params->motion[4];
                p->reqMotion = m1;
                p->reqSpeed = 1.0f;
                if (p->active != 0) {
                    pa = p;
                    omVibrate(pa->playerIdx, 0xC, 4, 4);
                }
            } else {
                p->vel.y = -1.0896277f;
            }
        }
    } else if (p->hitObj == NULL) {
        p->vel.y -= 1.0896277777777779;
    } else {
        p->airborne = 0;
        p->vel.y = -1.0896277f;
        p->landing = 1;
        p->motionSet = 1;
        m2 = params->motion[5];
        p->reqMotion = m2;
        p->reqSpeed = 1.0f;
        if (p->active != 0) {
            pb = p;
            omVibrate(pb->playerIdx, 0x14, 4, 4);
        }
    }
}

/* Collision body hit callback: a ring or wall hit starts the hit reaction, rumble and sound. */
s32 fn_1_9FC4(M706BODY *self, M706BODY *other)
{
    OMOBJ *obj = self->obj;
    M706PLAYER *player = obj->data;
    M706PLAYER *p = player;
    s32 hit = 0;
    s32 pad = 0;
    Vec *src;

    if (p->timerC == 0) {
        if (other->kind == 0xB && other->type == 4) {
            src = &other->unk3C;
            hit = 1;
        }
        if (other->kind == 0xA) {
            src = (Vec *)&other->hit;
            hit = 1;
        }
        if (hit != 0) {
            if (p->active != 0) {
                omVibrate(player->playerIdx, 0xC, 4, 4);
                HuAudFXPlay(lbl_1_data_330[player->playerIdx]);
            }
            p->timerC = 30;
            p->timerA = 12;
            p->hitFlag = 1;
            if (p->timerC < 5) {
                p->timerC++;
            }
        }
    }
    return 1;
}

/* Count the three timers of a player work down. */
void fn_1_A0CC(M706PLAYER *p)
{
    if (p->timerC > 0) {
        p->timerC--;
    }
    if (p->timerA > 0) {
        p->timerA--;
    }
    if (p->timerB > 0) {
        p->timerB--;
    }
}

/* COM AI: look ahead for the next obstacle (fn_1_D41C) and steer around it with a wobble depending on the level. */
void fn_1_A118(M706PLAYER *p)
{
    Vec near1;
    Vec near2;
    f32 zones[8][3] = {
        { -10500.0f, -12000.0f, 100.0f },
        { -20500.0f, -20700.0f, -10.0f },
        { -21000.0f, -21200.0f, 100.0f },
        { -23400.0f, -24000.0f, -50.0f },
        { -31000.0f, -32000.0f, -120.0f },
        { -34800.0f, -35300.0f, 170.0f },
        { -37400.0f, -37600.0f, -200.0f },
        { -38200.0f, -38400.0f, 200.0f },
    };
    M706LEVEL *level = &lbl_1_data_340[p->dif];
    f32 startX = lbl_1_data_230[p->slot].x;
    f32 look;
    f32 *zone;
    s32 i;
    s32 n;
    f32 dx;
    f32 pz;
    f32 dz1;
    f32 dz2;
    f32 wobble;
    f32 wobbleMod;
    f32 wobbleMod2;
    f32 turn;

    look = 300.0 - 100.0 * (-p->vel.z / 12.5);
    fn_1_D41C(p->pos.z + look, 200.0 + 1000.0 * level->ahead, &near1);
    fn_1_D41C(near1.z - 100.0, 1000.0 + 200.0 * (1.0 - level->react), &near2);
    if (p->dif >= 3 && p->timerB == 0 && p->timerA == 0) {
        zone = &zones[0][0];
        n = 8;
        pz = p->pos.z;
        for (i = 0; i < n; i++, zone += 3) {
            if (pz < zone[0] && pz > zone[1]) {
                near1.x = near2.x = zone[2];
                near1.z = pz - 700.0;
                near2.z = pz - 1400.0;
                break;
            }
        }
    }
    dx = -near1.x + startX - p->pos.x;
    dz1 = near1.z - p->pos.z;
    dz2 = near2.z - p->pos.z;
    wobble = p->wobble + 20.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
    wobbleMod = fmod(wobble, 360.0);
    wobbleMod2 = wobbleMod;
    p->wobble = wobbleMod2;
    if (p->dif < 3 || p->pos.z > -30000.0f) {
        dx += 30.0 * (1.0 - level->wobble) * sin(M_PI * p->wobble / 180.0);
    }
    if (fabs(dz1) < 500.0 + 1000.0 * level->ahead) {
        turn = 50.0 * (fabs(dx) / 100.0);
        if (fabs(dz2) < 1000.0) {
            turn *= 1.5;
        }
        if (turn < 3.0) {
            turn = 3.0f;
        }
        if (turn > 90.0) {
            turn = 90.0f;
        }
        if (dx > 0.0) {
            p->dir = 180.0 - turn;
        } else {
            p->dir = 180.0 + turn;
        }
        p->speed = 1.0f;
    }
}

void fn_1_A618(M706PLAYER *p)
{
    p->padDown = 0;
    p->padBtn = 0;
    p->dir = 0.0f;
    p->speed = 0.0f;
}

/* Keep the rotation in [0, 360) and put the model on the player position. */
void fn_1_A64C(M706PLAYER *p, s32 model)
{
    f32 y;
    f32 rot = p->rot.y;
    f32 rotMod;
    f32 rotMod2;

    rotMod = fmod(rot, 360.0);
    rotMod2 = rotMod;
    p->rot.y = rotMod2;
    if (p->rot.y < 0.0) {
        p->rot.y += 360.0;
    }
    if (fn_1_1AF0(3) == 0) {
        if (p->pos.y < -400.0) {
            p->pos.y = -400.0f;
        }
        y = 30.0 + (p->pos.y - p->body.radius);
    } else {
        Hu3DModelAttrSet(p->itemModel, 1);
        y = p->pos.y - p->body.radius;
    }
    Hu3DModelPosSet(model, p->pos.x, y, p->pos.z);
    Hu3DModelRotSetV(model, &p->rot);
    p->motionTime++;
}

/* Footstep dust: every 200 units walked, spawn a particle behind the player (fn_1_F4AC). */
void fn_1_A7BC(M706PLAYER *p)
{
    f32 vx = p->vel.x;
    f32 vz = p->vel.z;
    f32 speed;
    f32 limit;
    f32 rot;
    f32 radius;
    f32 puffSpeed;
    Vec pos;
    Vec vel;

    speed = sqrtf(vx * vx + vz * vz);
    limit = 200.0f;
    if ((p->dust += speed) >= limit) {
        rot = p->rot.y;
        radius = 50.0f;
        puffSpeed = 8.333333f;
        if ((p->dust -= speed) >= limit) {
            p->dust = limit;
        }
        pos.x = p->pos.x - radius * sin(M_PI * rot / 180.0);
        pos.y = 10.0 + (p->pos.y - p->body.radius);
        pos.z = p->pos.z - radius * cos(M_PI * rot / 180.0);
        rot = rot + 80.0 * (3.0517578125e-05 * (f32)((s32)(frand() & 0xFFFF) - 0x8000));
        vel.x = puffSpeed * -sin(M_PI * rot / 180.0);
        vel.y = 3.3333333333333335 + 3.3333333333333335 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
        vel.z = puffSpeed * -cos(M_PI * rot / 180.0);
        fn_1_F4AC(&pos, &vel);
    }
}

/* Nearest (or farthest) player work inside a view cone (fov 180 or more = all around) and range around `from`.
 * team is a player number or -1 for every player, `exclude` is skipped. */
M706PLAYER *fn_1_ABA4(s32 team, M706PLAYER *exclude, Vec *from, f32 facing, f32 fov, f32 maxDist, s32 nearest)
{
    M706PLAYER *nearestPlayer = NULL;
    M706PLAYER *farPlayer = NULL;
    M706PLAYER *p;
    f32 minDist = 100000.0f;
    f32 maxFound = 0.0f;
    f32 dx;
    f32 dz;
    f32 ang; /* heading to the player, then reused for its distance */
    f32 ang2;
    s32 i;

    for (i = 0; i < 4; i++) {
        p = lbl_1_bss_364[i];
        if (p != NULL) {
            if (p != exclude) {
                if (team == -1 || (u32)p->playerNo == team) {
                    dx = p->pos.x - from->x;
                    dz = p->pos.z - from->z;
                    if (fov < 180.0) {
                        ang = 180.0 * (atan2(dx, dz) / M_PI);
                        ang2 = fmod(ang - facing, 360.0);
                        ang = ang2;
                        if (ang < 0.0f) {
                            ang += 360.0f;
                        }
                        if (ang > fov && ang < 360.0f - fov) {
                            continue;
                        }
                    }
                    ang = sqrtf(dx * dx + dz * dz);
                    if (ang > maxDist) {
                        continue;
                    }
                    if (ang < minDist) {
                        minDist = ang;
                        nearestPlayer = p;
                    }
                    if (ang > maxFound) {
                        maxFound = ang;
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

/* Nearest (or farthest) player work inside a view cone (fov 180 or more = all around) and range around `from`.
 * team is a player number or -1 for every player, `exclude` is skipped. */
s32 fn_1_AEFC(u32 idx)
{
    OMOBJ *obj;
    M706PLAYER *work;
    M706PLAYER *p;
    s32 i;

    for (i = 0; i < 4; i++) {
        obj = lbl_1_bss_3B4[i];
        work = obj->data;
        p = work;
        if (p->playerNo == idx && p->iscom == 0) {
            return 1;
        }
    }
    return 0;
}

/* Scene objects described by lbl_1_data_3D0. */
void fn_1_AF7C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M706DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_8A4;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_B068);
    lbl_1_bss_AA4 = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_3D0; desc->count != -1; desc++) {
        fn_1_B0A8(objman, desc);
    }
}

void fn_1_B064(void)
{
}

void fn_1_B068(OMOBJ *obj)
{
    s32 *data = obj->data;

    data[0] = 0;
    obj->objFunc = fn_1_B094;
}

void fn_1_B094(OMOBJ *obj)
{
    void *data = obj->data;
}

#pragma dont_inline on
void fn_1_B0A8(HUPROCESS *objman, M706DESC *desc)
{
    OMOBJ *obj;
    s32 model;
    M706SCENE *work;
    M706SCENE *work2;
    M706MOT *mot;
    s32 i;
    s32 j;
    s32 dataNum;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 6, 0, desc->func);
        fn_1_B300(obj);
        work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706SCENE), HU_MEMNUM_OVL);
        obj->data = work;
        memset(work, 0, sizeof(M706SCENE));
        obj->stat |= 0x100;
        work2 = work;
        work->desc = desc;
        work->index = desc->id + i;
        work2->motion = -1;
        for (j = 0; j < 1; j++) {
            obj->mdlId[j] = -1;
        }
        for (j = 0; j < 6; j++) {
            obj->mtnId[j] = -1;
        }
        if (desc->dataNum >= 0) {
            if (desc->type != 0) {
                model = fn_1_615C(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 6; mot++) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = fn_1_6264(model, dataNum);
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
void fn_1_B300(OMOBJ *obj)
{
    s32 i;
    OMOBJ **p;

    p = lbl_1_bss_8A4;
    for (i = 0; i < 0x80; i++, p++) {
        if (*p == NULL) {
            *p = obj;
            break;
        }
    }
}

/* Scene object of a kind and index, NULL if there is none. */
OMOBJ *fn_1_B354(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **p;
    M706SCENE *scene;
    s32 i;

    p = lbl_1_bss_8A4;
    for (i = 0; i < 0x80; ++i, ++p) {
        obj = *p;
        if (obj != NULL) {
            scene = obj->data;
            if (scene->desc->kind == kind && scene->index == index) {
                return obj;
            }
        }
    }
    return NULL;
}

/* Starts motion number `motion` of a scene object (from its description), -1 clears it. */
void fn_1_B3DC(OMOBJ *obj, s32 motion)
{
    M706SCENE *scene = obj->data;
    M706SCENE *self = scene;
    M706MOT *m;
    u32 attr;
    s32 model;
    s32 mot;

    if (motion == -1) {
        self->motion = -1;
    } else if (self->motion != motion && motion < 6) {
        mot = obj->mtnId[motion];
        scene->step = 0;
        self->motTime = 0;
        if (mot == -1) {
            self->motion = -1;
        } else {
            m = &scene->desc->motions[motion];
            attr = m->attr;
            model = *obj->mdlId;
            if (self->motion < 0 || 0.0 == m->speed || fn_1_1AF0(4) != 0) {
                Hu3DMotionSet(model, mot);
                if (attr != 0) {
                    Hu3DModelAttrSet(model, attr);
                }
            } else {
                Hu3DMotionShiftSet(model, mot, 0.0f, 60.0f * m->speed, attr);
            }
            if (attr & 0x40000004) {
                Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
            }
            self->motion = motion;
        }
    }
}

/* Motion done: no motion, or the motion ended and no shift is running. */
s32 fn_1_B53C(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    if (scene2->motion == -1) {
        return 1;
    }
    if (Hu3DMotionEndCheck(model)) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            return 1;
        }
    }
    return 0;
}

/* Scene object pose update: wraps the heading and applies position and rotation to the model. */
void fn_1_B5D0(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    f32 ang;
    f32 ang2;
    f32 ang3;

    ang = scene2->rot.y;
    ang2 = fmod(ang, 360.0);
    ang3 = ang2;
    scene2->rot.y = ang3;
    scene2->rot.x = scene2->rot.z = 0.0f;
    Hu3DModelPosSetV(model, &scene2->pos);
    Hu3DModelRotSetV(model, &scene2->rot);
    scene->step++;
}

/* Reads the position and rotation of a named object in a model (either output may be NULL). */
void fn_1_B6AC(s32 model, char *name, Vec *pos, Vec *rot)
{
    HSF_OBJECT *hobj = Hu3DModelObjPtrGet(model, name);

    if (hobj != NULL) {
        if (pos != NULL) {
            pos->x = hobj->mesh.base.pos.x;
            pos->y = hobj->mesh.base.pos.y;
            pos->z = hobj->mesh.base.pos.z;
        }
        if (rot != NULL) {
            rot->x = hobj->mesh.base.rot.x;
            rot->y = hobj->mesh.base.rot.y;
            rot->z = hobj->mesh.base.rot.z;
        }
    }
}

void fn_1_B758(OMOBJ *obj)
{
}

#pragma dont_inline on
/* Scene object (desc slot 3): creates the 11 course piece models of lbl_1_data_530, then runs fn_1_BC58. */
void fn_1_B75C(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706SCENE *scene2 = scene;
    s32 model;
    s32 i;

    scene2->camMask = 0xFFFF;
    for (i = 0; i < 0xB; i++) {
        model = fn_1_615C(lbl_1_data_530[i]);
        lbl_1_bss_878[i] = model;
        Hu3DModelLayerSet(model, 0);
        Hu3DModelAttrSet(model, 0x4000);
        Hu3DModelAttrSet(model, 0x40000002);
    }
    obj->objFunc = fn_1_BC58;
}
#pragma dont_inline reset

/* Where pos is on the screen of camera `cam` (eye is its position): 1 = behind the camera or below the screen
 * (y > 480), -1 = above the screen, 0 = inside the vertical range. */
s32 fn_1_B818(s32 cam, Vec *pos, Vec *eye)
{
    Vec screen;

    if (pos->z > 800.0 + eye->z) {
        return 1;
    }
    Hu3D3Dto2D(pos, cam, &screen);
    if (screen.y < 0.0) {
        return -1;
    }
    if (screen.y > 480.0f) {
        return 1;
    }
    return 0;
}

/* 1 if a box around pos (z +- offset) is at least partly seen by camera `mask`, else 0. */
s32 fn_1_B8D0(s32 mask, Vec *pos, f32 offset)
{
    M706CAM *cam = fn_1_3618(mask);
    Vec p;
    s32 a;
    s32 b;

    if (cam != NULL) {
        p.x = pos->x;
        p.y = pos->y;
        p.z = pos->z + offset;
        a = fn_1_B818(mask, &p, &cam->eye);
        p.z = pos->z - offset;
        b = fn_1_B818(mask, &p, &cam->eye);
        if (a * b <= 0) {
            return 1;
        }
    }
    return 0;
}

/* Removes the cameras of the mask that do not see the box around pos (z +- offset). */
u32 fn_1_BA70(u32 mask, Vec *pos, f32 offset)
{
    u32 bit = 1;
    s32 i;

    mask &= fn_1_35F0();
    for (i = 0; i < 16; i++, bit <<= 1) {
        if (bit & mask) {
            if (fn_1_B8D0(bit, pos, offset) == 0) {
                mask &= ~bit;
            }
        }
    }
    return mask;
}

/* Scene object per frame: the 11 course pieces (bss_878) along the course, each shown only to the cameras that see its
 * box (center z between lbl_1_data_55C entries). The start sound plays when the main mode begins; at the end flag all
 * pieces are hidden. */
void fn_1_BC58(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706SCENE *scene2 = scene;
    Vec p;
    f32 half;
    u32 mask;
    s32 i;

    switch (scene->phase) {
        case 0:
            if (MgSeqModeGet() == 5) {
                Hu3DModelAttrReset(lbl_1_bss_878[0], 0x40000002);
                HuAudFXPlay(0x509);
                scene->phase++;
            }
        case 1:
            if (fn_1_1AF0(3) == 0) {
                p.x = 0.0f;
                for (i = 0; i < 0xB; i++) {
                    half = 0.5 * (lbl_1_data_55C[i] - lbl_1_data_55C[i + 1]);
                    p.z = lbl_1_data_55C[i] - half;
                    p.y = fn_1_D350(p.z);
                    mask = fn_1_BA70(scene2->camMask, &p, 1000.0 + half);
                    Hu3DModelCameraSet(lbl_1_bss_878[i], mask);
                    if (mask == 0) {
                        Hu3DModelAttrSet(lbl_1_bss_878[i], 1);
                    } else {
                        Hu3DModelAttrReset(lbl_1_bss_878[i], 1);
                    }
                }
            } else {
                for (i = 0; i < 0xB; i++) {
                    Hu3DModelAttrSet(lbl_1_bss_878[i], 1);
                }
                scene->phase++;
            }
            break;
    }
}

/* Scene object: light-up for the first object, then switch to fn_1_C0A0. */
void fn_1_C028(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    s32 model = *obj->mdlId;

    if (scene->index == 0) {
        fn_1_2480(model, NULL, 1);
    }
    Hu3DModelAttrSet(model, 1);
    obj->objFunc = fn_1_C0A0;
}

/* Scene object per frame: once the end flag is up, show the model and update the camera info. */
void fn_1_C0A0(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    s32 model = *obj->mdlId;

    switch (scene->phase) {
        case 0:
            if (fn_1_1AF0(3) != 0) {
                Hu3DModelAttrReset(model, 1);
                if (scene->index == 0) {
                    fn_1_3AF4(1, model);
                }
                scene->phase++;
            }
            break;
    }
}

/* Scene object (desc slot 1): 23 groups of 4 hurdles placed at the nodes "1a".."23a" of the course model. Each hurdle
 * gets two path bodies (lbl_1_data_D78/D88 templates moved to the node position). */
void fn_1_C134(OMOBJ *obj)
{
    static const M706PATH init = { 1, 0x40, 4, 0, 0xB, NULL, { 0 }, 1, 0, 0, 0.5f, NULL, 0, { 0.0f, 0.0f, 0.0f },
        { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    M706SCENE *scene;
    s32 model;
    void *templ;
    s32 size;
    M706OBST *item;
    M706PATHBODY *body;
    s32 kind;
    f32 x;
    M706PATHSEG *seg;
    char name[16];
    Vec pos;
    s32 i;
    s32 j;
    s32 k;
    s32 n;
    s32 counter;
    s32 modelB;

    scene = obj->data;
    model = *obj->mdlId;
    counter = 0;
    size = 0x5C * sizeof(M706OBST);
    item = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->list = (u8 *)item;
    memset(item, 0, size);
    for (i = 0; i < 0x17; i++) {
        sprintf(name, lbl_1_data_D98, i + 1);
        fn_1_B6AC(model, name, &pos, NULL);
        x = -1050.0f;
        kind = lbl_1_data_58C[i];
        for (j = 0; j < 4; j++) {
            item->model = modelB = fn_1_615C(lbl_1_data_5E8[kind]);
            Hu3DModelLayerSet(modelB, 6);
            Hu3DModelPosSetV(modelB, &pos);
            item->pos = pos;
            item->pos.x = x;
            for (k = 0; k < 2; k++) {
                if (k == 0) {
                    body = &item->body[0];
                    seg = item->seg[0];
                    templ = lbl_1_data_D78[kind];
                } else {
                    body = &item->body[1];
                    seg = item->seg[1];
                    templ = lbl_1_data_D88[kind];
                }
                body->path = init;
                body->path.id += counter;
                body->path.mask |= fn_1_1B5C(j);
                body->path.seg = seg;
                memcpy(seg, templ, 5 * sizeof(M706PATHSEG));
                for (n = 0; n < 5; n++, seg++) {
                    PSVECAdd(&seg->pos, &pos, &seg->pos);
                    if (seg->next == 0) {
                        break;
                    }
                }
                fn_1_11CDC((M706BODY *)body);
                counter++;
            }
            pos.x += 700.0;
            x += 700.0;
            item++;
        }
    }
    obj->objFunc = fn_1_C410;
}

/* Per frame (until the end flag): hurdle models are shown to the cameras that see them, all hidden at the end. */
#pragma dont_inline on
void fn_1_C410(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706OBST *item;
    u32 mask;
    s32 i;

    switch (scene->phase) {
        case 0:
            item = (M706OBST *)scene->list;
            for (i = 0; i < 0x5C; item++) {
                mask = fn_1_1DA0(0xFFFF, &item->pos, &lbl_1_data_D9C, 500.0f, 200.0f, 200.0f);
                Hu3DModelCameraSet(item->model, mask);
                if (mask == 0) {
                    Hu3DModelAttrSet(item->model, 1);
                } else {
                    Hu3DModelAttrReset(item->model, 1);
                }
                i++;
            }
            if (fn_1_1AF0(3) != 0) {
                item = (M706OBST *)scene->list;
                for (i = 0; i < 0x5C; item++) {
                    Hu3DModelAttrSet(item->model, 1);
                    i++;
                }
                scene->phase++;
            }
            break;
    }
}
#pragma dont_inline reset

/* Scene object (desc slot 2): 3 groups of 4 pillars (model 0x550011) at lbl_1_data_DA8, each with a ring body. */
void fn_1_C534(OMOBJ *obj)
{
    static const M706RING init = { 3, 0x40, 5, 0, 0xA, { 0 }, { 0.0f, 0.0f, 0.0f }, 82.5f, 0 };
    M706OBSTB *item;
    M706RING *ring;
    s32 j;
    s32 i;
    M706SCENE *scene;
    s32 size;
    s32 counter;
    s32 model;
    Vec pos;

    scene = obj->data;
    counter = 0;
    size = 0xC00;
    item = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->list = (u8 *)item;
    memset(item, 0, size);
    for (i = 0; i < 3; i++) {
        pos = lbl_1_data_DA8[i];
        pos.y = fn_1_D350(pos.z);
        for (j = 0; j < 4; j++) {
            item->model = model = fn_1_615C(0x550011);
            Hu3DModelLayerSet(model, 2);
            Hu3DModelPosSetV(model, &pos);
            item->pos = pos;
            ring = &item->ring;
            *ring = init;
            ring->id += counter;
            ring->mask |= fn_1_1B5C(j);
            ring->center = item->pos;
            fn_1_11CDC((M706BODY *)ring);
            counter++;
            pos.x += 700.0;
            item++;
        }
    }
    obj->objFunc = fn_1_C724;
}

/* Per frame (until the end flag): pillar models are shown to the cameras that see them, all hidden at the end. */
#pragma dont_inline on
void fn_1_C724(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706OBSTB *item;
    u32 mask;
    s32 i;

    switch (scene->phase) {
        case 0:
            item = (M706OBSTB *)scene->list;
            for (i = 0; i < 0xC; item++) {
                mask = fn_1_1DA0(0xFFFF, &item->pos, &lbl_1_data_DCC, 200.0f, 150.0f, 200.0f);
                Hu3DModelCameraSet(item->model, mask);
                if (mask == 0) {
                    Hu3DModelAttrSet(item->model, 1);
                } else {
                    Hu3DModelAttrReset(item->model, 1);
                }
                i++;
            }
            if (fn_1_1AF0(3) != 0) {
                item = (M706OBSTB *)scene->list;
                for (i = 0; i < 0xC; item++) {
                    Hu3DModelAttrSet(item->model, 1);
                    i++;
                }
                scene->phase++;
            }
            break;
    }
}
#pragma dont_inline reset

/* Scene object (desc slot 0): the course boundary bodies in bss_3C8: the course profile path (data_DD8) and four
 * side paths (data_12E8), one per camera lane. */
void fn_1_C848(OMOBJ *obj)
{
    static const M706PATH initCourse = { 1, 0x4F, 3, 0, 0xB, NULL, { 0 }, 0, 0, 0, 0.0f, (M706PATHSEG *)lbl_1_data_DD8, 0,
        { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    static const M706PATH initSide = { 1, 0x40, 2, 0, 0xB, NULL, { 0 }, 1, 0, 0, 0.25f, (M706PATHSEG *)lbl_1_data_FE8, 0,
        { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, 0.0f } };
    M706PATHBODY *body = lbl_1_bss_3C8;
    s32 i;

    memset(body, 0, sizeof(lbl_1_bss_3C8));
    body->path = initCourse;
    body->path.obj = obj;
    fn_1_11CDC((M706BODY *)body++);
    for (i = 0; i < 4; i++) {
        body->path = initSide;
        body->path.mask |= fn_1_1B5C(i);
        body->path.id += i;
        body->path.seg = lbl_1_data_12E8[i];
        fn_1_11CDC((M706BODY *)body++);
    }
    obj->objFunc = fn_1_C964;
}

void fn_1_C964(OMOBJ *obj)
{
}

/* Sum of the first five entries of lbl_1_data_1388. */
s32 fn_1_C968(void)
{
    s32 *p = lbl_1_data_1388;
    s32 n = 5;
    s32 i;
    s32 sum = 0;

    for (i = 0; i < n; i++) {
        sum += *p++;
    }
    return sum;
}

/* COM AI helper: course feature near z (within range ahead): out = (x offset to steer to, 0, z of the feature). */
static const f32 lbl_1_rodata_634[4] = { 40.0f, -40.0f, 70.0f, -70.0f };
/* Scene object (desc slot 5): the animated crowd. Five rows (lbl_1_data_1388 members each) of models spread on the line
 * from lbl_1_data_1414[row] to its second point, each with a motion started at a random time, and an effect record. */
void fn_1_C9C8(OMOBJ *obj)
{
    Vec *line;
    Vec *lineEnd;
    s32 size;
    s32 count;
    M706SCENE *scene = obj->data;
    s32 rows;
    M706FXREC *fx;
    s32 i;
    M706ANIM *anim;
    s32 *kindList;
    f32 rotY;
    s32 total;
    s32 kindIdx;
    M706SCENE *scene2 = scene;
    M706ANIMKIND *kind;
    s32 motion;
    s32 j;

    rows = 5;
    scene2->camMask = 1;
    total = fn_1_C968();
    size = total * sizeof(M706ANIM);
    anim = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->list = (u8 *)anim;
    memset(anim, 0, size);
    for (i = 0; i < rows; i++) {
        count = lbl_1_data_1388[i];
        kindList = lbl_1_data_1374[i];
        line = lbl_1_data_1414[i];
        lineEnd = line + 1;
        rotY = lbl_1_data_1428[i];
        for (j = 0; j < count; j++) {
            kindIdx = *kindList++;
            kind = &lbl_1_data_143C[kindIdx];
            fn_1_6848(line, lineEnd, (f32)j / (f32)(count - 1), &anim->pos);
            anim->rotY = rotY;
            if (kind->shared != 0) {
                anim->model = fn_1_615C(kind->dataNum);
            } else {
                anim->model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(kind->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
            motion = fn_1_6264(anim->model, kind->motion);
            Hu3DMotionSet(anim->model, motion);
            Hu3DMotionTimeSet(anim->model, 1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF) * (Hu3DMotionMaxTimeGet(anim->model) - 1.0));
            Hu3DModelPosSetV(anim->model, &anim->pos);
            Hu3DModelRotSet(anim->model, 0.0f, anim->rotY, 0.0f);
            Hu3DModelAttrSet(anim->model, 0x40000002);
            Hu3DModelAttrSet(anim->model, 1);
            Hu3DModelCameraSet(anim->model, scene2->camMask);
            fx = &anim->fx;
            fx->state = 0;
            fx->size = 50.0f;
            fx->pos = &anim->pos;
            anim->pos.y += 3.0;
            fn_1_F890(fx);
            anim++;
        }
    }
    obj->objFunc = fn_1_CD3C;
}

/* Per frame: once the end flag is up, the crowd stops animating, is hidden and its effect records are cleared. */
void fn_1_CD3C(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706SCENE *unused = scene;
    M706ANIM *anim;
    s32 total;
    s32 i;

    switch (scene->phase) {
        case 0:
            if (fn_1_1AF0(3) != 0) {
                total = fn_1_C968();
                anim = (M706ANIM *)scene->list;
                for (i = 0; i < total; anim++) {
                    Hu3DModelAttrReset(anim->model, 1);
                    Hu3DModelAttrReset(anim->model, 0x40000002);
                    Hu3DModelAttrSet(anim->model, 0x40000001);
                    anim->fx.state = 1;
                    i++;
                }
                scene->phase++;
            }
            break;
    }
}

/* Scene object (desc slot 6): the runner on the course, placed by its index, with the motion list lbl_1_data_370 and a
 * shadow model (data 0x550018). */
void fn_1_CE34(OMOBJ *obj)
{
    static const Vec positions[2] = { { -1750.0f, 30.0f, -2000.0f }, { 1750.0f, 30.0f, -12000.0f } };
    M706SCENE *scene = obj->data;
    M706SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    scene2->camMask = 0xFFFF;
    scene2->pos = positions[scene->index];
    scene2->rot.y = 180.0f;
    scene2->body.radius = 40.0f;
    fn_1_B3DC(obj, 1);
    scene2->itemModel = fn_1_615C(0x550018);
    Hu3DModelLayerSet(scene2->itemModel, 2);
    Hu3DModelAttrSet(model, 1);
    Hu3DModelAttrSet(scene2->itemModel, 1);
    obj->objFunc = fn_1_D020;
}

/* Per frame: after the start the runner moves on a circle (radius 13.3 per frame step at its heading). */
void fn_1_D020(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    f32 speed = 13.333333f;
    f32 ang;

    switch (scene->phase) {
        case 0:
            if (MgSeqModeGet() != 5) {
                break;
            }
            scene->phase++;
        case 1:
            if (fn_1_1AF0(3) != 0) {
                scene->phase++;
                Hu3DModelAttrSet(model, 1);
                Hu3DModelAttrSet(scene2->itemModel, 1);
                break;
            }
            ang = scene2->rot.y;
            scene2->vel.x = speed * sin(M_PI * ang / 180.0);
            scene2->vel.z = speed * cos(M_PI * ang / 180.0);
            PSVECAdd(&scene2->pos, &scene2->vel, &scene2->pos);
            fn_1_D188(obj);
            break;
    }
}

/* Per frame: show the runner and its shadow to the cameras that see it, footstep dust, and the pose update. */
#pragma dont_inline on
void fn_1_D188(OMOBJ *obj)
{
    M706SCENE *scene = obj->data;
    M706SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    u32 mask;
    M706SCENE *sceneB;
    M706SCENE *sceneB2;
    s32 modelB;
    f32 ang;
    f32 ang2;
    f32 ang3;

    mask = fn_1_1DA0(scene2->camMask, &scene2->pos, &lbl_1_data_1454, 200.0f, 200.0f, 200.0f);
    Hu3DModelCameraSet(model, mask);
    Hu3DModelCameraSet(scene2->itemModel, mask);
    if (mask == 0) {
        Hu3DModelAttrSet(model, 1);
        Hu3DModelAttrSet(scene2->itemModel, 1);
    } else {
        Hu3DModelAttrReset(model, 1);
        Hu3DModelAttrReset(scene2->itemModel, 1);
    }
    Hu3DModelPosSetV(scene2->itemModel, &scene2->pos);
    Hu3DModelRotSetV(scene2->itemModel, &scene2->rot);
    fn_1_F920(scene->index + 4, &scene2->pos, 180.0f, 1.0f);
    fn_1_A7BC((M706PLAYER *)scene2);
    /* fn_1_B5D0 written out */
    sceneB = obj->data;
    sceneB2 = sceneB;
    modelB = *obj->mdlId;
    ang = sceneB2->rot.y;
    ang2 = fmod(ang, 360.0);
    ang3 = ang2;
    sceneB2->rot.y = ang3;
    sceneB2->rot.x = sceneB2->rot.z = 0.0f;
    Hu3DModelPosSetV(modelB, &sceneB2->pos);
    Hu3DModelRotSetV(modelB, &sceneB2->rot);
    sceneB->step++;
}
#pragma dont_inline reset

/* Course profile: linear interpolation of the height (pos.y) over z along the path lbl_1_data_DD8 (points run from
 * high to low z). */
f32 fn_1_D350(f32 z)
{
    M706PATHSEG *key = (M706PATHSEG *)lbl_1_data_DD8;
    f32 value0;
    f32 z0;
    f32 value1;
    f32 z1;

    if (key->next == 0) {
        return key->pos.y;
    }
    while (key[1].next != 0) {
        if (key[1].pos.z < z) {
            break;
        }
        key++;
    }
    value0 = key->pos.y;
    z0 = key->pos.z;
    if (z0 <= z) {
        return value0;
    }
    key++;
    value1 = key->pos.y;
    z1 = key->pos.z;
    return value0 + (value1 - value0) * ((z - z0) / (z1 - z0));
}

void fn_1_D41C(f32 z, f32 range, Vec *out)
{
    f32 x1 = 0.0f;
    f32 z1 = -40000.0f;
    f32 x2 = 0.0f;
    f32 z2 = -40000.0f;
    OMOBJ *obj;
    M706SCENE *sceneA;
    M706SCENE *sceneB;
    M706SCENEITEMA *a;
    f32 itemZ;
    s32 i;
    M706SCENEITEMB *b;
    s32 j;

    obj = fn_1_B354(2, 0);
    if (obj != NULL) {
        sceneA = obj->data;
        a = (M706SCENEITEMA *)sceneA->list;
        for (i = 0; i < 0x17; i++, a++) {
            itemZ = a->z;
            if (itemZ > z1 && itemZ < z && itemZ > z - range) {
                x1 = lbl_1_rodata_634[lbl_1_data_58C[i]];
                z1 = itemZ;
            }
        }
    }
    obj = fn_1_B354(3, 0);
    if (obj != NULL) {
        sceneB = obj->data;
        b = (M706SCENEITEMB *)sceneB->list;
        for (j = 0; j < 3; j++, b++) {
            itemZ = b->z;
            if (itemZ > z2 && itemZ < z && itemZ > z - range) {
                x2 = -200.0f;
                z2 = itemZ;
            }
        }
    }
    if (z1 >= z2) {
        out->x = x1;
        out->y = 0.0f;
        out->z = z1;
    } else {
        out->x = x2;
        out->y = 0.0f;
        out->z = z2;
    }
}

/* Effect manager: creates the particle object, the three GX hook objects and the work. */
void fn_1_D6AC(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *work;

    lbl_1_bss_AAC = objman;
    obj = omAddObjEx(lbl_1_bss_AAC, 0x10, 9, 0, -1, fn_1_D770);
    lbl_1_bss_AA8 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, 4);
    fn_1_D7A8(obj);
    fn_1_DA30(obj);
    fn_1_DE40(obj);
    fn_1_E6A8(obj);
}

void fn_1_D76C(OMOBJ *obj)
{
}

void fn_1_D770(OMOBJ *obj)
{
    fn_1_DEEC(obj);
    fn_1_E90C(obj);
}

/* Particle object init: dust particle model with the update hook fn_1_D8B4. */
void fn_1_D7A8(OMOBJ *obj)
{
    ANIMDATA *anim;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s16 model;
    s32 i;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x55001F, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0xF0);
    obj->mdlId[0] = model;
    set = Hu3DData[model].hookData;
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_D8B4);
    Hu3DModelLayerSet(model, 5);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (i = 0; i < set->maxCnt; p++) {
        p->time = -1;
        p->scale = 0.0f;
        i++;
    }
}

/* Dust particle update hook. */
void fn_1_D8B4(void *model, M706PTCLSET *set)
{
    M706PTCL *p = set->data;
    s32 alpha;
    s32 i;

    for (i = 0; i < set->count; p++) {
        switch (p->state) {
            case 0:
                p->state++;
                p->color.r = 0xFF;
                p->color.g = 0xFF;
                p->color.b = 0xFF;
                p->color.a = 0x60;
                p->scale = 100.0 + 30.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            case 1:
                PSVECAdd(&p->pos, &p->vel, &p->pos);
                PSVECScale(&p->vel, &p->vel, 0.99f);
                alpha = p->color.a;
                alpha -= 3;
                if (alpha <= 0) {
                    alpha = 0;
                    p->scale = 0.0f;
                    p->state = -1;
                }
                p->color.a = alpha;
                break;
        }
        i++;
    }
    DCStoreRangeNoSync(set->data, set->count * sizeof(M706PTCL));
    PPCSync();
}

/* Fan record of the GX effect model A: the fan is drawn at *pos with the given radius while active is set. */
typedef struct M706Fan_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ f32 radius;
    /* 0x08 */ Vec *pos;
} M706FAN;

/* Hook data of the GX effect model A (bss_AA8 object, mdlId[1]), 0x100 bytes. */
typedef struct M706FanWork_s {
    /* 0x00 */ M706FAN *fan[0x28];
    /* 0xA0 */ f32 sinTable[12]; /* 30 degree steps */
    /* 0xD0 */ f32 cosTable[12];
} M706FANWORK; /* size 0x100 */

/* GX effect object A: model with the fan draw hook fn_1_DB6C and its sine and cosine tables. */
void fn_1_DA30(OMOBJ *obj)
{
    M706FANWORK *work;
    HU3D_MODEL *modelP;
    f32 angle;
    s32 i;
    s16 model;

    model = Hu3DHookFuncCreate(fn_1_DB6C);
    obj->mdlId[1] = model;
    Hu3DModelLayerSet(model, 1);
    modelP = &Hu3DData[model];
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706FANWORK), HU_MEMNUM_OVL);
    modelP->hookData = work;
    memset(work, 0, sizeof(M706FANWORK));
    for (i = 0, angle = 0.0f; i < 12; i++, angle += 30.0f) {
        work->sinTable[i] = sin(M_PI * angle / 180.0);
        work->cosTable[i] = cos(M_PI * angle / 180.0);
    }
}

/* GX draw hook A: flat colored fans (12 segments) around the positions of the active records. */
void fn_1_DB6C(HU3D_MODEL *model, Mtx *view)
{
    M706FANWORK *work = model->hookData;
    Mtx matrix;
    M706FAN *fan;
    f32 *sinTable;
    f32 *cosTable;
    s32 i;
    s32 j;
    f32 radius;
    f32 z;
    f32 x;

    sinTable = work->sinTable;
    cosTable = work->cosTable;
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LESS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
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
    for (i = 0; i < 0x28; i++) {
        fan = work->fan[i];
        if (fan != NULL && fan->active != 0) {
            radius = fan->radius;
            PSMTXTrans(matrix, fan->pos->x, fan->pos->y, fan->pos->z);
            PSMTXConcat(*view, matrix, matrix);
            GXLoadPosMtxImm(matrix, GX_PNMTX0);
            GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 14);
            GXPosition3f32(0.0f, 0.0f, 0.0f);
            GXColor1u32(0x8080);
            for (j = 0; j < 12; j++) {
                x = cosTable[j] * radius;
                z = sinTable[j] * radius;
                GXPosition3f32(z, 0.0f, x);
                GXColor1u32(0x8008);
            }
            GXPosition3f32(sinTable[0] * radius, 0.0f, cosTable[0] * radius);
            GXColor1u32(0x8008);
        }
    }
}

/* GX effect objects B: six hook models (mdlId[2..7]) with a dust ring buffer each (see fn_1_F920). */
void fn_1_DE40(OMOBJ *obj)
{
    s32 model;
    HU3D_MODEL *modelP;
    M706DUST *dust;
    s32 i;

    for (i = 0; i < 6; i++) {
        obj->mdlId[i + 2] = model = Hu3DHookFuncCreate(fn_1_DFC4);
        Hu3DModelLayerSet(model, 1);
        modelP = &Hu3DData[model];
        dust = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706DUST), HU_MEMNUM_OVL);
        modelP->hookData = dust;
        memset(dust, 0, sizeof(M706DUST));
    }
}

/* Effect object per frame: shrink the dust entries of every player. */
void fn_1_DEEC(OMOBJ *obj)
{
    M706DUST *dust;
    HU3D_MODEL *modelP;
    s32 model;
    s32 i;
    s32 j;

    for (i = 0; i < 6; i++) {
        model = obj->mdlId[i + 2];
        modelP = &Hu3DData[model];
        dust = modelP->hookData;
        for (j = 0; j < 0x50; j++) {
            dust->scale[j] -= 0.012658227848101266;
            if (dust->scale[j] < 0.0) {
                dust->scale[j] = 0.0f;
            }
        }
    }
}

/* GX draw hook B: dust ribbon. Walks the ring buffer backwards from the newest entry, and draws every run of live
 * entries (scale > 0) as a quad strip between the left, middle and right points; alpha follows the scale. */
void fn_1_DFC4(HU3D_MODEL *model, Mtx *view)
{
    M706DUST *dust = model->hookData;
    Vec mid0;
    Vec mid1;
    Vec *pMid0 = &mid0;
    Vec *pMid1 = &mid1;
    f32 alphaMid = 10.0f;
    f32 alphaEdge = 50.0f;
    u32 colA = 0x10000 - 0x100;
    u32 colB = 0x10000 - 0x100;
    u32 colC = colA;
    u32 colD = colB;
    u8 *byteA = (u8 *)&colA;
    u8 *byteB = (u8 *)&colB;
    u8 *byteC = (u8 *)&colC;
    u8 *byteD = (u8 *)&colD;
    s32 run;
    s32 head;
    s32 cur;
    s32 k;
    s32 j;
    f32 s;
    Vec *left0;
    Vec *right0;
    Vec *left1;
    Vec *right1;

    GXLoadPosMtxImm(*view, GX_PNMTX0);
    GXSetCullMode(GX_CULL_NONE);
    GXSetZMode(GX_TRUE, GX_LESS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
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
    run = 0;
    head = dust->count - 1;
    cur = head;
    dust->scale[dust->count] = 0.0f;
    for (k = 0; k < 0x50; k++, head--) {
        if (head < 0) {
            head = 0x4F;
        }
        if (dust->scale[head] > 0.0) {
            run++;
            continue;
        }
        if (run < 2) {
            continue;
        }
        GXBegin(GX_QUADS, GX_VTXFMT0, (u16)(((run - 1) << 2) << 1));
        for (j = 0; j < run - 1; j++) {
            if (cur < 0) {
                cur = 0x4F;
            }
            s = dust->scale[cur];
            byteA[3] = s * alphaMid;
            byteB[3] = s * alphaEdge;
            left0 = &dust->posA[cur];
            right0 = &dust->posB[cur];
            pMid0->x = 0.5 * (left0->x + right0->x);
            pMid0->y = 0.5 * (left0->y + right0->y);
            pMid0->z = 0.5 * (left0->z + right0->z);
            cur--;
            if (cur < 0) {
                cur = 0x4F;
            }
            s = dust->scale[cur];
            byteC[3] = s * alphaMid;
            byteD[3] = s * alphaEdge;
            left1 = &dust->posA[cur];
            right1 = &dust->posB[cur];
            pMid1->x = 0.5 * (left1->x + right1->x);
            pMid1->y = 0.5 * (left1->y + right1->y);
            pMid1->z = 0.5 * (left1->z + right1->z);
            GXPosition3f32(left0->x, left0->y, left0->z);
            GXColor1u32(colA);
            GXPosition3f32(pMid0->x, pMid0->y, pMid0->z);
            GXColor1u32(colB);
            GXPosition3f32(pMid1->x, pMid1->y, pMid1->z);
            GXColor1u32(colD);
            GXPosition3f32(left1->x, left1->y, left1->z);
            GXColor1u32(colC);
            GXPosition3f32(pMid0->x, pMid0->y, pMid0->z);
            GXColor1u32(colB);
            GXPosition3f32(right0->x, right0->y, right0->z);
            GXColor1u32(colA);
            GXPosition3f32(right1->x, right1->y, right1->z);
            GXColor1u32(colC);
            GXPosition3f32(pMid1->x, pMid1->y, pMid1->z);
            GXColor1u32(colD);
        }
        run = 0;
        cur = head - 1;
        break;
    }
}

/* One falling star of the GX effect model C (hook fn_1_EF38), 0x20 bytes. */
typedef struct M706Star_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 life;
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec vel;
} M706STAR;

/* Hook data of the GX effect model C (bss_AA8 object, mdlId[8]), 0x508 bytes. */
typedef struct M706StarWork_s {
    /* 0x000 */ M706STAR star[0x28]; /* only the first 13 are seeded by fn_1_E6A8 */
    /* 0x500 */ f32 angle; /* rotation of the star shape in degrees */
    /* 0x504 */ f32 spin; /* angle step, starts at 0.35 */
} M706STARWORK; /* size 0x508 */

/* GX effect object C: star particle model with the hook fn_1_EF38, seeded with 13 random stars. */
void fn_1_E6A8(OMOBJ *obj)
{
    M706STARWORK *work;
    HU3D_MODEL *modelP;
    M706STAR *star;
    Vec *position;
    Vec *velocity;
    s32 i;
    s16 model;

    model = Hu3DHookFuncCreate(fn_1_EF38);
    obj->mdlId[8] = model;
    Hu3DModelLayerSet(model, 7);
    modelP = &Hu3DData[model];
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706STARWORK), HU_MEMNUM_OVL);
    modelP->hookData = work;
    memset(work, 0, sizeof(M706STARWORK));
    work->spin = 0.35f;
    star = work->star;
    for (i = 0; i < 13; i++, star++) {
        star->active = 1;
        star->life = 10;
        position = &star->pos;
        velocity = &star->vel;
        position->x = (f32)(300.0 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000))));
        position->y = (f32)(100.0 + (1000.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))));
        position->z = (f32)(300.0 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000))));
        velocity->x = 0.0f;
        velocity->y = (f32)(-(3.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))));
        velocity->z = 0.0f;
    }
}

/* Star particle update: spawns up to 3 stars per frame while few are alive, drifts them and wraps x/z at +-300. */
void fn_1_E90C(OMOBJ *obj)
{
    s16 model = obj->mdlId[8];
    HU3D_MODEL *modelP = &Hu3DData[model];
    M706STARWORK *work = modelP->hookData;
    Vec *position;
    M706STAR *star = work->star;
    Vec *velocity;
    s32 alive = 0;
    s32 spawned = 0;
    s32 moved = 0;
    f32 ratio;
    s32 i;

    if ((work->spin += 0.00025) > 1.0) {
        work->spin = 1.0f;
    }
    work->angle += 3.0;
    for (i = 0; i < 0x28; i++, star++) {
        if (star->active != 0) {
            alive++;
        }
    }
    ratio = (f32)alive / 40.0f;
    star = work->star;
    for (i = 0; i < 0x28; i++, star++) {
        position = &star->pos;
        velocity = &star->vel;
        if (star->active == 0) {
            if (spawned > 2 || ratio > work->spin) {
                continue;
            }
            star->active = 1;
            star->life = 10;
            position->x = (f32)(300.0 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000))));
            position->y = 1000.0f;
            position->z = (f32)(300.0 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000))));
            velocity->x = (f32)(5.0 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000))));
            velocity->y = (f32)(-(5.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF))) - 5.0);
            velocity->z = (f32)(5.0 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000))));
            spawned++;
        }
        if (position->y < -200.0 || position->y > 1110.0) {
            star->active = 0;
            continue;
        }
        if (--star->life == 0) {
            star->life = 4;
            if (position->y > 500.0) {
                velocity->x *= 0.99f;
                velocity->y *= 0.999f;
                velocity->z *= 0.99f;
            } else {
                velocity->x += 0.1 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000)));
                velocity->y += (0.2 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000))) - 0.1);
                velocity->z += 0.1 * (3.0517578125e-05 * (f64)(f32)((s32)((frand() & 0xFFFF) - 0x8000)));
            }
        }
        PSVECAdd(position, velocity, position);
        if (position->x > 300.0) {
            position->x -= 600.0;
        }
        if (position->x < -300.0) {
            position->x += 600.0;
        }
        if (position->z > 300.0) {
            position->z -= 600.0;
        }
        if (position->z < -300.0) {
            position->z += 600.0;
        }
        moved++;
    }
}

/* GX draw hook C: stars (5 point fans, rotated by work->angle) tiled around the camera target. */
void fn_1_EF38(HU3D_MODEL *model, Mtx *view)
{
    M706STARWORK *work = model->hookData;
    Vec shape[5];
    Mtx rot;
    Mtx inverse;
    Vec cam;
    M706STAR *star;
    Vec *pos;
    f32 tileX;
    f32 tileZ;
    f32 x;
    f32 y;
    f32 z;
    s32 i;
    s32 center = -1;
    s32 edge = -0x100;

    PSMTXInverse(*view, inverse);
    PSMTXMultVec(inverse, &lbl_1_data_1460, &cam);
    cam.x -= fmodf(cam.x, 600.0f);
    cam.z -= fmodf(cam.z, 600.0f);
    GXLoadPosMtxImm(*view, GX_PNMTX0);
    PSMTXRotRad(rot, 'z', 0.017453292f * work->angle);
    PSMTXMultVecArray(rot, lbl_1_data_146C, shape, 5);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LESS, GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0xFF, GX_AOP_OR, GX_ALWAYS, 0xFF);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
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
    for (tileZ = -500.0f; tileZ < 500.0; tileZ += 600.0) {
        for (tileX = -750.0f; tileX < 750.0; tileX += 600.0) {
            for (i = 0, star = work->star; i < 0x28; i++, star++) {
                if (star->active != 0) {
                    pos = &star->pos;
                    x = tileX + (pos->x + cam.x);
                    y = pos->y;
                    z = tileZ + (pos->z + cam.z);
                    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 7);
                    GXPosition3f32(x, y, z);
                    GXColor1u32(center);
                    GXPosition3f32(x + shape[0].x, y + shape[0].y, z + shape[0].z);
                    GXColor1u32(edge);
                    GXPosition3f32(x + shape[1].x, y + shape[1].y, z + shape[1].z);
                    GXColor1u32(edge);
                    GXPosition3f32(x + shape[2].x, y + shape[2].y, z + shape[2].z);
                    GXColor1u32(edge);
                    GXPosition3f32(x + shape[3].x, y + shape[3].y, z + shape[3].z);
                    GXColor1u32(edge);
                    GXPosition3f32(x + shape[4].x, y + shape[4].y, z + shape[4].z);
                    GXColor1u32(edge);
                    GXPosition3f32(x + shape[0].x, y + shape[0].y, z + shape[0].z);
                    GXColor1u32(edge);
                }
            }
        }
    }
}

/* Spawn a particle of the effect model at pos with velocity vel. */
void fn_1_F4AC(Vec *pos, Vec *vel)
{
    OMOBJ *obj = lbl_1_bss_AA8;
    s16 model = *obj->mdlId;
    M706PTCLSET *set = (M706PTCLSET *)Hu3DData[model].hookData;
    M706PTCL *p = set->data;
    s32 i;

    for (i = 0; i < set->count; i++, p++) {
        if (p->state < 0) {
            p->state = 0;
            p->pos = *pos;
            p->vel = *vel;
            break;
        }
    }
}

/* Spawns `count` particles around pos in a square of side `radius` (random velocity upward). */
void fn_1_F570(s32 count, f32 radius, Vec *pos)
{
    s32 index;

    for (index = 0; index < count; index++) {
        Vec start;
        Vec velocity;
        s32 slot;
        OMOBJ *manager;
        s16 modelIndex;
        M706PTCLSET *set;
        M706PTCL *particle;

        start.x = (f32)((f64)pos->x
            + radius * ((f32)((s32)(frand() & 0xFFFF) - 32768) * 3.0517578125e-05));
        start.y = (f32)((f64)pos->y + (f32)(s32)(frand() & 0xFFFF) * 1.52587890625e-05 * 20.0 + 10.0);
        start.z = (f32)((f64)pos->z
            + radius * ((f32)((s32)(frand() & 0xFFFF) - 32768) * 3.0517578125e-05));
        velocity.x = (f32)((f32)((s32)(frand() & 0xFFFF) - 32768) * 3.0517578125e-05 * 3.0);
        velocity.y = (f32)((f32)(s32)(frand() & 0xFFFF) * 1.52587890625e-05 * 3.0 + 2.0);
        velocity.z = (f32)((f32)((s32)(frand() & 0xFFFF) - 32768) * 3.0517578125e-05 * 3.0);

        manager = lbl_1_bss_AA8;
        modelIndex = manager->mdlId[0];
        set = Hu3DData[modelIndex].hookData;
        particle = set->data;
        for (slot = 0; slot < set->count; slot++, particle++) {
            if (particle->state < 0) {
                particle->state = 0;
                particle->pos = start;
                particle->vel = velocity;
                break;
            }
        }
    }
}

/* Registers an effect record in the first free slot of the effect list of the hook model (bss_AA8, second model). */
void fn_1_F890(M706FXREC *rec)
{
    OMOBJ *obj = lbl_1_bss_AA8;
    s16 model = obj->mdlId[1];
    HU3DMODEL *mdl = &Hu3DData[model];
    void *hook = mdl->hookData;
    M706FXREC **list = hook;
    s32 i;

    for (i = 0; i < 0x28; i++, list++) {
        if (*list == NULL) {
            *list = rec;
            break;
        }
    }
}

/* Dust of player idx: store two points beside pos (heading angle) in the ring buffer of the effect model. */
void fn_1_F920(s32 idx, Vec *pos, f32 angle, f32 scale)
{
    OMOBJ *obj = lbl_1_bss_AA8;
    s16 model = obj->mdlId[idx + 2];
    HU3DMODEL *mdl = &Hu3DData[model];
    M706DUST *dust = mdl->hookData;
    f32 radius = 40.0f;
    f32 dx;
    f32 dz;
    Vec *p;

    dust->scale[dust->count] = scale;
    angle += 90.0;
    dx = radius * sin(M_PI * angle / 180.0);
    dz = radius * cos(M_PI * angle / 180.0);
    p = &dust->posA[dust->count];
    p->x = pos->x + dx;
    p->y = pos->y;
    p->z = pos->z + dz;
    p = &dust->posB[dust->count];
    p->x = pos->x - dx;
    p->y = pos->y;
    p->z = pos->z - dz;
    dust->count++;
    if (dust->count >= 0x50) {
        dust->count = 0;
    }
}

/* Per player timer and score box object. */
void fn_1_FAE4(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x14, 0, 0, -1, fn_1_FB70);
    lbl_1_bss_AB0 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706TIMERWORK), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M706TIMERWORK));
}

void fn_1_FB6C(void)
{
}

void fn_1_FB70(OMOBJ *obj)
{
    fn_1_FBEC(obj);
    fn_1_FD0C(obj);
    obj->objFunc = fn_1_FBB4;
}

void fn_1_FBB4(OMOBJ *obj)
{
    fn_1_FD08(obj);
    fn_1_FD10(obj);
}

/* Create the timer and score box of every player (own timer mode only). */
void fn_1_FBEC(OMOBJ *obj)
{
    M706TIMERWORK *work;
    s32 box;
    s32 i;
    MGTIMER *timer;
    Vec *pos;

    if (fn_1_1FFC() != 0) {
        work = obj->data;
        for (i = 0; i < 4; i++) {
            pos = &lbl_1_data_14A8[i];
            timer = MgTimerCreate(2);
            work->timer[i] = timer;
            MgTimerParamSet(timer, 0, fn_1_206C(), 0);
            MgTimerPosSet(timer, 8.0f + pos->x, 8.0f + pos->y);
            MgScoreBoxDispSet(timer->boxId, 0);
            timer->boxDispF = 0;
            box = MgScoreBoxCreate(0x70, 0x30);
            work->box[i] = box;
            MgScoreBoxPosSet(box, pos->x, pos->y);
            MgScoreBoxCharColorSet(box, i);
            MgScoreBoxDispSet(box, 0);
        }
    }
}

void fn_1_FD08(OMOBJ *obj)
{
}

void fn_1_FD0C(OMOBJ *obj)
{
}

void fn_1_FD10(OMOBJ *obj)
{
}

/* Own timer mode: switch the timer of every player on and show its score box. */
void fn_1_FD14(void)
{
    OMOBJ *obj;
    M706TIMERWORK *work;
    s32 i;

    if (fn_1_1FFC() != 0) {
        obj = lbl_1_bss_AB0;
        work = obj->data;
        for (i = 0; i < 4; i++) {
            MgTimerModeOnSet(work->timer[i], 2);
            MgScoreBoxDispSet(work->box[i], 1);
        }
    }
}

/* Own timer mode: switch the timer of every player off and set its flash flag. */
void fn_1_FDA4(void)
{
    OMOBJ *obj;
    M706TIMERWORK *work;
    MGTIMER *timer;
    s32 i;

    if (fn_1_1FFC() != 0) {
        obj = lbl_1_bss_AB0;
        work = obj->data;
        for (i = 0; i < 4; i++) {
            timer = work->timer[i];
            MgTimerModeOffSet(timer);
            timer->flashFlag = 1;
        }
    }
}

s32 fn_1_FE2C(s32 idx)
{
    OMOBJ *obj;
    M706TIMERWORK *work;

    if (fn_1_1FFC() != 0) {
        obj = lbl_1_bss_AB0;
        work = obj->data;
        return MgTimerValueGet(work->timer[idx]);
    }
    return 0;
}

s32 fn_1_FE94(s32 idx)
{
    OMOBJ *obj;
    M706TIMERWORK *work;

    if (fn_1_1FFC() != 0) {
        obj = lbl_1_bss_AB0;
        work = obj->data;
        return MgTimerDoneCheck(work->timer[idx]);
    }
    return 1;
}

void fn_1_FEFC(s32 idx)
{
    OMOBJ *obj;
    M706TIMERWORK *work;
    MGTIMER *timer;

    if (fn_1_1FFC() != 0) {
        obj = lbl_1_bss_AB0;
        work = obj->data;
        timer = work->timer[idx];
        MgTimerModeOffSet(timer);
        timer->flashFlag = 1;
    }
}

/* Collision manager object. */
void fn_1_FF70(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x12, 0, 0, -1, fn_1_FFFC);
    lbl_1_bss_AB8 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M706COLWORK), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M706COLWORK));
}

void fn_1_FFF8(void)
{
}

void fn_1_FFFC(OMOBJ *obj)
{
    fn_1_10038(obj);
    obj->objFunc = fn_1_101F0;
}

void fn_1_10038(OMOBJ *obj)
{
    M706COLWORK *work = obj->data;
    s16 models[0x12C];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M706COLACTOR *actor;
    M706COLPARAM *param;
    M706COLBODY *b;

    for (i = 0; i < 0x14; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            b->colId = nDyn++;
        }
    }
    for (i = 0; i < 0x12C; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            models[nStatic] = b->model;
            b->meshId = nStatic++;
        }
    }
    ColMapInit(models, nStatic, nDyn);
    for (i = 0; i < 0x14; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            actor = ColMapActorGetSafe(b->colId);
            param = &b->param;
            param->unkC = actor->param.unkC;
            param->unk1C = actor->param.unk1C;
            param->unk20 = actor->param.unk20;
            param->hit = fn_1_11B58;
            param->body = b;
            ColMapActorParamSet(param, b->colId);
        }
    }
    for (i = 0; i < 0x12C; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            ColMapMaskSet(b->meshId, b->mask);
        }
    }
}

/* Floating point classification (NaN and infinity checks of the position). */
#define M706_HI(x) (*(int *)&(x))
#define M706_FP_NAN 1
#define M706_FP_INF 2
#define M706_FP_ZERO 3
#define M706_FP_NORMAL 4
#define M706_FP_SUBNORMAL 5

inline s32 M706FpClassify(f32 value)
{
    switch (M706_HI(value) & 0x7F800000) {
    case 0x7F800000:
        if ((M706_HI(value) & 0x007FFFFF) != 0) {
            return M706_FP_NAN;
        }
        return M706_FP_INF;
    case 0:
        if ((M706_HI(value) & 0x007FFFFF) != 0) {
            return M706_FP_SUBNORMAL;
        }
        return M706_FP_ZERO;
    }
    return M706_FP_NORMAL;
}

#define M706_ISNAN(x) (M706FpClassify(x) == M706_FP_NAN)
#define M706_ISINF(x) (M706FpClassify(x) == M706_FP_INF)

static inline s32 M706PosInvalid(Vec *pos)
{
    return M706_ISNAN(pos->x) || M706_ISINF(pos->x) || M706_ISNAN(pos->y) || M706_ISINF(pos->y)
        || M706_ISNAN(pos->z) || M706_ISINF(pos->z);
}

/* Body table as the collision world sees it (same object data as M706COLWORK). */
typedef struct M706BodySlots_s {
    M706BODYEXT *dyn[0x14];
    M706BODYEXT *stat[0x12C];
} M706BODYSLOTS;

extern void fn_800821B0(void);
extern void ColMapActorExec(void);
extern void ColMapActorPosSet(Vec *pos, s32 id);
extern void ColMapActorPosGet(Vec *pos, s32 id);

/* Collision world update, run every frame: dynamic bodies are lifted 5 units and resolved against the ColMap
 * meshes, then pushed apart against each other, against ring boundaries (kind 0xA) and walls (kind 0xB). */
void fn_1_101F0(OMOBJ *obj)
{
    M706BODYSLOTS *work;
    M706BODYEXT *first;
    M706BODYEXT *second;
    M706BODYEXT *ext;
    M706BODYEXT *hdr1;
    M706BODYEXT *hdr2;
    Vec *pos;
    u32 mask;
    s32 i;
    s32 j;

    work = obj->data;
    for (i = 0; i < 0x14; i++) {
        first = work->dyn[i];
        if (first != NULL && first->body.kind == 0) {
            first->ground = first->hitObj;
            first->hitObj = NULL;
            first->unk58 = 0;
        }
    }
    for (j = 0; j < 0x12C; j++) {
        second = work->stat[j];
        if (second != NULL) {
            hdr2 = second;
            hdr2->body.status = 0;
        }
    }
    fn_800821B0();
    for (i = 0; i < 0x14; i++) {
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
    for (i = 0; i < 0x14; i++) {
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
    for (i = 0; i < 0x14; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if ((hdr1->body.active & 1U) == 0 || hdr1->body.kind != 0) {
            continue;
        }
        for (j = i + 1; j < 0x14; j++) {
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
                fn_1_10A0C(&first->body, &second->body);
            }
        }
        if ((hdr1->body.active & 2U) != 0) {
            continue;
        }
        for (j = 0; j < 0x12C; j++) {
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
                if (fn_1_10E14(&first->body, (M706RING *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 11:
                if (fn_1_110F4(first, (M706WALL *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            }
        }
    }
    for (i = 0; i < 0x14; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if (hdr1->body.kind == 0) {
            ext = first;
            pos = ext->body.pos;
            if (M706PosInvalid(pos)) {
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

s32 fn_1_10A0C(M706BODY *a, M706BODY *b)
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
            ((M706HITFUNC)a->hit)(a, b);
        }
        if (b->hit != NULL) {
            ((M706HITFUNC)b->hit)(b, a);
        }
        return 1;
    }
    return 0;
}

s32 fn_1_10E14(M706BODY *body, M706RING *ring)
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
            ((M706HITFUNC)body->hit)(body, (M706BODY *)ring);
        }
        return 1;
    }
    return 0;
}

s32 fn_1_110F4(M706BODYEXT *ext, M706WALL *wall)
{
    s32 hit;
    f32 vy;
    Vec save;

    hit = fn_1_112CC(&ext->body, (M706PATH *)wall);
    if (hit == 0 && ext->hitObj == NULL && wall->mode != 1) {
        vy = (ext->body.vel != NULL) ? ext->body.vel->y : 0.0;
        if (vy <= 0.0 && ext->ground != NULL) {
            save = *ext->body.pos;
            ext->body.pos->y -= 10.0;
            hit = fn_1_112CC(&ext->body, (M706PATH *)wall);
            if (hit == 0) {
                *ext->body.pos = save;
            }
        }
    }
    if (hit != 0) {
        if (wall->mode != 1) {
            ext->hitObj = (void *)wall->obj;
        } else if (0.0 != wall->scale && ext->body.vel != NULL) {
            fn_1_6848(ext->body.vel, &wall->surfVel, wall->scale, ext->body.vel);
        }
        if (ext->body.hit != NULL) {
            ((M706HITFUNC)ext->body.hit)(&ext->body, (M706BODY *)wall);
        }
    }
    return hit;
}

/* Pushes a body out of every segment of a wall path (a thick line of the body's radius). Records the push,
 * the contact point and the reflected velocity in the path; returns 1 if any segment was hit. */
s32 fn_1_112CC(M706BODY *body, M706PATH *path)
{
    s32 ax1 = lbl_1_data_14D8[path->axis];
    s32 ax2 = lbl_1_data_14E4[path->axis];
    s32 i;
    s32 hit;
    f32 *pos;
    f32 *oldPos;
    f32 *vel;
    f32 *surf;
    f32 *contact;
    M706PATHSEG *seg;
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
    Vec *pushp;
    hit = 0;

    if (path->ready == 0) {
        fn_1_11980(path);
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

void fn_1_11980(M706PATH *path)
{
    s32 ax1 = lbl_1_data_14D8[path->axis];
    s32 ax2 = lbl_1_data_14E4[path->axis];
    s32 done = 0;
    s32 wrapped = 0;
    M706PATHSEG *seg;
    M706PATHSEG *next;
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

void fn_1_11B58(M706COLACTOR *actor, M706COLBODY *arg)
{
    M706COLBODY *body = arg;
    OMOBJ *obj;
    M706COLWORK *work;
    M706HIT *hit;
    M706COLBODY *st;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_AB8;
        work = obj->data;
        hit = &actor->hit[actor->hitIdx];
        for (i = 0; i < 0x12C; i++) {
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
s32 fn_1_11C64(M706BODY *body)
{
    OMOBJ *obj = lbl_1_bss_AB8;
    M706BODY **list = obj->data;
    M706BODY **p = list;
    s32 i;

    for (i = 0; i < 0x14; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i;
        }
    }
    return -1;
}

/* Add a static body to the collision table; returns its index (0x14 and up) or -1. */
s32 fn_1_11CDC(M706BODY *body)
{
    OMOBJ *obj = lbl_1_bss_AB8;
    M706BODY **list = obj->data;
    M706BODY **p = list + 0x14;
    s32 i;

    for (i = 0; i < 0x12C; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i + 0x14;
        }
    }
    return -1;
}

/* Remove the body with table index idx. */
void fn_1_11D54(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_AB8;
    M706COLWORK *work = (M706COLWORK *)obj->data;

    if (idx >= 0) {
        if (idx < 0x14) {
            work->dyn[idx] = NULL;
        }
        idx -= 0x14;
        if (idx < 0x12C) {
            work->stat[idx] = NULL;
        }
    }
}

/* Body with table index idx, or NULL. */
M706BODY *fn_1_11DB8(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_AB8;
    M706COLWORK *list = obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 0x14) {
        return (M706BODY *)list->dyn[idx];
    }
    idx -= 0x14;
    if (idx < 0x12C) {
        return (M706BODY *)list->stat[idx];
    }
    return NULL;
}

/* Finds the static body with the given type and id. */
M706BODY *fn_1_11E28(u32 type, s32 id)
{
    OMOBJ *obj;
    M706BODY **list;
    M706BODY *slot;
    M706BODY *body;
    s32 i;

    if (lbl_1_bss_AB8 != NULL) {
        obj = lbl_1_bss_AB8;
        list = obj->data;
        for (i = 0; i < 0x12C; i++) {
            slot = *(M706BODY **)((u8 *)list + i * 4 + 0x50);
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
