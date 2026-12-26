#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/sprite.h"

/* m772: sibling of m773/m774 (same camera/fog/light/sound/body managers). Two racers (bss_4AC[2])
 * climb. */

extern void *memset(void *dst, int val, u32 n);
extern u32 frand(void);
extern void Hu3DLayerHookSet(s16 layer, void (*func)(s16 layer));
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
typedef struct M772Light_s {
    /* 0x00 */ s16 light;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec target;
    /* 0x20 */ Vec dir;
    /* 0x2C */ GXColor color;
} M772LIGHT; /* size 0x30 */

/* One entry of the fog table passed to fn_1_217C, terminated by layer == -1. */
typedef struct M772Fog_s {
    /* 0x00 */ s32 layer;
    /* 0x04 */ s32 cam;
    /* 0x08 */ s32 type;
    /* 0x0C */ f32 start;
    /* 0x10 */ f32 end;
    /* 0x14 */ GXColor color;
} M772FOG; /* size 0x18 */

/* Fog object work (bss_4A0). */
typedef struct M772FogWork_s {
    /* 0x00 */ M772FOG *table;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ f32 scale;
} M772FOGWORK; /* size 0xC */

/* Per camera state, 0xB8 bytes each. */
typedef struct M772Cam_s {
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
} M772CAM; /* size 0xB8 */

/* Light color followed by a fog table (see fn_1_217C). */
typedef struct M772Setup_s {
    /* 0x00 */ GXColor color;
    /* 0x04 */ M772FOG fog;
    /* 0x1C */ s32 end;
    /* 0x20 */ s32 pad[5];
} M772SETUP; /* size 0x34 */

/* Collision body registered with fn_1_10F84; first member of every actor work. */
typedef struct M772Body_s {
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
    /* 0x58 */ f32 unk58;
} M772BODY; /* size 0x5C */

typedef void (*M772HITFUNC)(M772BODY *self, M772BODY *other);


/* Per character tuning, 0x48 bytes (racer +0x204). Only the win/lose motion ids are verified. */
typedef struct M772Params_s {
    /* 0x00 */ f32 radius;
    /* 0x04 */ f32 height;
    /* 0x08 */ f32 unk8f;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 climb;
    /* 0x14 */ s32 motIdle;
    /* 0x18 */ s32 motWalk;
    /* 0x1C */ f32 walkSpeed;
    /* 0x20 */ s32 motRun;
    /* 0x24 */ f32 runSpeed;
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 motSkip;
    /* 0x30 */ s32 motHit;
    /* 0x34 */ s32 motGrabIdle;
    /* 0x38 */ s32 motGrabMove;
    /* 0x3C */ s32 motWin;
    /* 0x40 */ s32 motLose;
    /* 0x44 */ f32 scale;
} M772PARAMS; /* size 0x48 */

/* Per character tuning entry: the word is copied bit for bit into params->scale. */
typedef struct M772Tune_s {
    s32 charNo;
    u32 bits;
} M772TUNE;

/* Racer work (human player and COM), 0x264 bytes, allocated by fn_1_7600. */
typedef struct M772Racer_s {
    /* 0x000 */ M772BODY body;
    /* 0x05C */ u8 unk5C[0x60 - 0x5C];
    /* 0x060 */ s32 unk60;
    /* 0x064 */ u8 unk64[0xF4 - 0x64];
    /* 0x0F4 */ s32 racerNo;
    /* 0x0F8 */ s32 side;
    /* 0x0FC */ s32 slot;
    /* 0x100 */ s32 active;
    /* 0x104 */ u32 camMask;
    /* 0x108 */ Vec pos;
    /* 0x114 */ Vec vel;
    /* 0x120 */ Vec rot;
    /* 0x12C */ Vec camPos; /* camera target */
    /* 0x138 */ u32 padDown;
    /* 0x13C */ u32 padBtn;
    /* 0x140 */ f32 dir;
    /* 0x144 */ f32 speed;
    /* 0x148 */ s32 motion;
    /* 0x14C */ s32 animTimer;
    /* 0x150 */ s32 reqMotion;
    /* 0x154 */ f32 reqSpeed;
    /* 0x158 */ s32 step;
    /* 0x15C */ s32 timer;
    /* 0x160 */ u8 unk160[0x16C - 0x160];
    /* 0x16C */ s32 iscom;
    /* 0x170 */ s32 dif;
    /* 0x174 */ s32 comState;
    /* 0x178 */ u8 unk178[4];
    /* 0x17C */ f32 wantDir; /* COM: wanted heading */
    /* 0x180 */ f32 wantSpeed; /* COM: wanted stick magnitude */
    /* 0x184 */ f32 comDir; /* COM: smoothed heading */
    /* 0x188 */ f32 comSpeed; /* COM: smoothed stick magnitude */
    /* 0x18C */ f32 jumpDist; /* COM: obstacle distance that triggers a jump */
    /* 0x190 */ f32 stopDist; /* COM: waypoint distance that triggers a jump */
    /* 0x194 */ f32 climbMargin;
    /* 0x198 */ f32 grabDist; /* COM: obstacle distance that releases a grab */
    /* 0x19C */ Vec waypoint;
    /* 0x1A8 */ s32 unk1A8;
    /* 0x1AC */ s32 unk1AC;
    /* 0x1B0 */ s32 unk1B0;
    /* 0x1B4 */ u8 unk1B4[4];
    /* 0x1B8 */ s32 motionEnd;
    /* 0x1BC */ s32 unk1BC;
    /* 0x1C0 */ s32 unk1C0;
    /* 0x1C4 */ s32 finished;
    /* 0x1C8 */ s32 unk1C8;
    /* 0x1CC */ u32 attr;
    /* 0x1D0 */ s32 timerA;
    /* 0x1D4 */ s32 stunTimer;
    /* 0x1D8 */ s32 hitTimer;
    /* 0x1DC */ f32 stepDist;
    /* 0x1E0 */ f32 dust; /* distance travelled since the last dust puff */
    /* 0x1E4 */ s32 unk1E4;
    /* 0x1E8 */ s32 timerC;
    /* 0x1EC */ Vec hitA;
    /* 0x1F8 */ Vec hitB;
    /* 0x204 */ M772PARAMS params;
    /* 0x24C */ s32 playerNo;
    /* 0x250 */ s32 charNo;
    /* 0x254 */ s32 state;
    /* 0x258 */ s32 unk258[2];
    /* 0x260 */ s32 flag260;
} M772RACER; /* size 0x264 */

/* Scene object work (allocated by fn_1_A800); layout not yet established. */

/* One motion record of a scene object description. */
typedef struct M772Mot_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M772MOT; /* size 0xC */

/* Scene object description (table lbl_1_data_304, terminated by count == -1). */
typedef struct M772Desc_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s16 id;
    /* 0x0E */ s16 layer;
    /* 0x10 */ u32 attr;
    /* 0x14 */ s32 shadow;
    /* 0x18 */ s32 dataNum;
    /* 0x1C */ M772MOT *motions;
    /* 0x20 */ Vec *pos;
    /* 0x24 */ f32 rotY;
    /* 0x28 */ OMOBJFUNC func;
} M772DESC; /* size 0x2C */


/* Dust puff slot (0x3C of them at scene->lanes of the dust object). */
typedef struct M772Dust_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 flag;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec rot;
    /* 0x24 */ Vec vel;
    /* 0x30 */ s32 model;
} M772DUST; /* size 0x34 */

/* Racer motion table entry. */
typedef struct M772MotEnt_s {
    u16 index;
    f32 speed;
    u32 attr;
} M772MOTENT;

/* Sound queue entry and manager work (bss_498). */
typedef struct M772Snd_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 b;
    /* 0x08 */ s32 c;
    /* 0x0C */ s32 d;
    /* 0x10 */ s32 e;
    /* 0x14 */ s32 f;
} M772SND; /* size 0x18 */

/* Pan and volume range for a camera mask; the table ends with mask == 0. */
typedef struct M772SndRange_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 panMin;
    /* 0x08 */ s32 panMax;
    /* 0x0C */ s32 volMin;
    /* 0x10 */ s32 volMid;
    /* 0x14 */ s32 volMax;
    /* 0x18 */ f32 distFar;
    /* 0x1C */ f32 distMid;
    /* 0x20 */ f32 distNear;
} M772SNDRANGE; /* size 0x24 */

typedef struct M772SndWork_s {
    /* 0x000 */ M772SNDRANGE *table;
    /* 0x004 */ void (*hook)(OMOBJ *obj);
    /* 0x008 */ M772SND queue[0x40];
} M772SNDWORK; /* size 0x608 */

typedef void (*M772CAMFUNC)(OMOBJ *obj, s32 mask, s32 cam);

/* Camera manager work (bss_49C). */
typedef struct M772CamWork_s {
    /* 0x000 */ u32 mask;
    /* 0x004 */ f32 shadowScale;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ Vec lightDir;
    /* 0x018 */ GXColor shadowColor;
    /* 0x01C */ M772CAMFUNC update;
    /* 0x020 */ M772CAM cam[16];
    /* 0xBA0 */ s32 initDone;
    /* 0xBA4 */ s32 unkBA4;
} M772CAMWORK; /* size 0xBA8 */

/* Camera pose: position, rotation (degrees) and zoom. */
typedef struct M772CamState_s {
    Vec pos;
    Vec rot;
    f32 zoom;
} M772CAMSTATE;

typedef struct M772Vp_s {
    s32 mask;
    f32 x, y, z, radius;
} M772VP;

/* Particle used by the effect manager (Hu3D particle layout), 0x48 bytes. */
typedef struct M772Ptcl_s {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 unk2[0x12];
    /* 0x14 */ Vec vel;
    /* 0x20 */ u8 unk20[0xC];
    /* 0x2C */ f32 scale;
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ f32 zRot;
    /* 0x38 */ Vec pos;
    /* 0x44 */ GXColor color;
} M772PTCL; /* size 0x48 */

typedef struct M772PtclSet_s {
    /* 0x00 */ u8 unk0[0x30];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M772PTCL *data;
} M772PTCLSET;

/* Per camera texture projection state: four texture matrices and the water scroll offsets. */
typedef struct M772GxCam_s {
    /* 0x00 */ Mtx mtxScale;
    /* 0x30 */ Mtx mtxNoise;
    /* 0x60 */ Mtx mtxA;
    /* 0x90 */ Mtx mtxB;
    /* 0xC0 */ f32 scrollX;
    /* 0xC4 */ f32 scrollZ;
} M772GXCAM; /* size 0xC8 */

/* Screen copy texture used by the heat haze effect (water). */
typedef struct M772FxTex_s {
    /* 0x00 */ GXTexObj obj;
    /* 0x20 */ void *img;
    /* 0x24 */ ANIMDATA *texA;
    /* 0x28 */ ANIMDATA *texB;
    /* 0x2C */ M772GXCAM cam[2];
} M772FXTEX; /* size 0x1BC */

/* One fx particle (ground quad), 0x20 bytes: half size is size * scale, scale grows by growth each frame. */
typedef struct M772FxPtcl_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ GXColor color;
    /* 0x08 */ f32 size;
    /* 0x0C */ f32 growth;
    /* 0x10 */ f32 scale;
    /* 0x14 */ Vec pos;
} M772FXPTCL;

/* Effect manager work (bss_15F8), 0xBC4 bytes. */
typedef struct M772FxWork_s {
    /* 0x000 */ ANIMDATA *anim;
    /* 0x004 */ M772FXPTCL ptcl[0x50];
    /* 0xA04 */ s32 enable;
    /* 0xA08 */ M772FXTEX tex;
} M772FXWORK; /* size 0xBC4 */


typedef struct M772GxWork_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ void *texA;
    /* 0x28 */ void *texB;
    /* 0x2C */ M772GXCAM cam[16];
} M772GXWORK;


extern void Hu3DModelShadowMapSet(s16 model);
extern s32 MgSeqTimerValueGet(void);

/* Wall, ring, path and collision body views. */
/* One segment of a wall path: the point at 0 (next != 0 if a next point follows) and its derived data. */
typedef struct M772PathSeg_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 flag; /* set: marks the path as touched */
    /* 0x10 */ s32 next;
    /* 0x14 */ Vec mid; /* midpoint to the next point */
    /* 0x20 */ f32 dist; /* projection of (pos - mid) onto the segment normal */
    /* 0x24 */ f32 sinA;
    /* 0x28 */ f32 cosA;
    /* 0x2C */ f32 sinB;
    /* 0x30 */ f32 cosB;
} M772PATHSEG; /* size 0x34 */

/* Wall path body (view): the axis pair is chosen by `axis` (tables lbl_1_data_1268/1274). */
typedef struct M772Path_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ s32 axis;
    /* 0x28 */ s32 ready; /* segments precomputed */
    /* 0x2C */ s32 loop;
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ M772PATHSEG *seg;
    /* 0x38 */ s32 count;
    /* 0x3C */ s32 touched; /* a marked segment was hit */
    /* 0x40 */ Vec contact; /* last contact point on the wall */
    /* 0x4C */ Vec push; /* total displacement applied to the body */
    /* 0x58 */ Vec surfVel; /* body velocity reflected into wall space */
} M772PATH;

/* Polyline wall body (view): `count` points, hit when within `radius` of a segment. */
typedef struct M772Poly_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ f32 radius;
    /* 0x28 */ s32 count;
    /* 0x2C */ Vec *points;
    /* 0x30 */ Vec closestA; /* closest points of the last segment test */
    /* 0x3C */ Vec closestB;
} M772POLY;

/* Wall body (view): obj at 0x14, mode at 0x24 (1 = conveyor), scale at 0x30, surface velocity at 0x58. */
typedef struct M772Wall_s {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ s32 obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 mode;
    /* 0x28 */ u8 unk28[0x30 - 0x28];
    /* 0x30 */ f32 scale;
    /* 0x34 */ u8 unk34[0x3C - 0x34];
    /* 0x3C */ s32 solid; /* nonzero: the body stands on this wall */
    /* 0x40 */ u8 unk40[0x58 - 0x40];
    /* 0x58 */ Vec surfVel;
} M772WALL;

/* Dynamic body with the contact fields at 0xB0: the object it stands on and a ground flag. */
typedef struct M772BodyExt_s {
    M772BODY body;
    s32 unk5C;
    u8 unk60[4];
    s32 colEnable; /* has a ColMap actor */
    s32 colId;
    u8 unk6C[0xB4 - 0x6C];
    void *hitObj; /* object stood on this frame */
    void *ground; /* hitObj of the previous frame */
} M772BODYEXT;

/* Collision actor parameters (first 0x30 bytes of a ColMap actor, copied by ColMapActorParamSet). */
typedef struct M772ColParam_s {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 unk10[0xC];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ void (*hit)(struct M772ColActor_s *actor, struct M772ColBody_s *body);
    /* 0x28 */ struct M772ColBody_s *body;
    /* 0x2C */ s32 unk2C;
} M772COLPARAM; /* size 0x30 */

/* One contact record of a collision actor. */
typedef struct M772Hit_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ u16 mesh;
    /* 0x1E */ u8 unk1E[0x28 - 0x1E];
} M772HIT; /* size 0x28 */

typedef struct M772ColActor_s {
    /* 0x00 */ M772COLPARAM param;
    /* 0x30 */ u32 flags;
    /* 0x34 */ u8 unk34[0x50 - 0x34];
    /* 0x50 */ s16 hitIdx;
    /* 0x54 */ M772HIT hit[1];
} M772COLACTOR;

/* Collision body as seen by the body table: kind 0 is a dynamic body (an actor; overlays the work past M772BODY),
 * kind 0xD is a static collision mesh. Only the fields each kind uses are named. */
typedef struct M772ColBody_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ s32 kind;
    /* 0x14 */ s32 obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 meshId; /* static */
    /* 0x28 */ s32 mask; /* static */
    /* 0x2C */ s32 model; /* static */
    /* 0x30 */ u8 unk30[0x64 - 0x30];
    /* 0x64 */ s32 colEnable; /* dynamic */
    /* 0x68 */ s32 colId;
    /* 0x6C */ M772COLPARAM param;
    /* 0x9C */ u8 unk9C[0xB4 - 0x9C];
    /* 0xB4 */ s32 hitObj;
    /* 0xB8 */ u8 unkB8[4];
    /* 0xBC */ u16 hitMesh;
    /* 0xC0 */ Vec hitA;
    /* 0xCC */ Vec hitB;
    /* 0xD8 */ u32 hitFlags;
} M772COLBODY;

/* Body table object work (bss_1B40): 0x5A dynamic slots then 0x50 static slots. */
typedef struct M772ColWork_s {
    M772COLBODY *dyn[0x5A];
    M772COLBODY *stat[0x50];
} M772COLWORK; /* size 0x2A8 */

extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M772COLACTOR *ColMapActorGetSafe(s32 id);
extern void ColMapActorParamSet(M772COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);

/* Circular boundary (kind 0xB body): center at 0x24, radius at 0x30, dir 0 keeps bodies outside, else inside. */
typedef struct M772Ring_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M772RING;

/* One fx disc drawn by fn_1_E5A0: a fan in the XY plane at *pos, rotated about Z by angle (degrees). */
typedef struct M772FxDisc_s {
    /* 0x00 */ s32 state;
    /* 0x04 */ s32 lane;
    /* 0x08 */ f32 alpha;
    /* 0x0C */ f32 radius;
    /* 0x10 */ f32 angle;
    /* 0x14 */ Vec *pos;
} M772FXDISC;

/* Scene object work (allocated by fn_1_A800). Kinds 7 and 8 (obstacles) have a body at 0 and 0x35C, a marker disc and
 * a second position; kind 9 is a racer (M772RACER overlay), kind 6 the spawner. */
typedef struct M772Scene_s {
    /* 0x000 */ M772BODYEXT body;
    /* 0x0BC */ u8 unkBC[0xF4 - 0xBC];
    /* 0x0F4 */ u32 lane; /* obstacle: pool/lane (desc kind - 7) */
    /* 0x0F8 */ u8 unkF8[0x108 - 0xF8];
    /* 0x108 */ Vec pos;
    /* 0x114 */ Vec vel;
    /* 0x120 */ Vec rot;
    /* 0x12C */ u8 unk12C[0x148 - 0x12C];
    /* 0x148 */ s32 motion;
    /* 0x14C */ s32 motionTime; /* cleared when a motion starts */
    /* 0x150 */ u8 unk150[0x1A8 - 0x150];
    /* 0x1A8 */ s32 motionBusy; /* set while a started motion plays */
    /* 0x1AC */ u8 unk1AC[0x1CC - 0x1AC];
    /* 0x1CC */ u32 attr; /* pending model attr bits (0x40000001) */
    /* 0x1D0 */ u8 unk1D0[0x24C - 0x1D0];
    /* 0x24C */ M772DESC *desc;
    /* 0x250 */ s32 index;
    /* 0x254 */ s32 timer;
    /* 0x258 */ Vec startPos;
    /* 0x264 */ u8 unk264[4];
    /* 0x268 */ s32 shadowOn; /* shadow map state of a kind 1 object (B314) */
    /* 0x26C */ s32 state; /* state machine of the kind 9 (extra racer), 6 (spawner) and 7/8 (obstacle) objects */
    /* 0x270 */ u8 unk270[4];
    /* 0x274 */ s32 wait; /* spawner: ticks until the next spawn */
    /* 0x278 */ u8 unk278[4];
    /* 0x27C */ s32 spawnIdx; /* spawner: next pool (0 or 1) */
    /* 0x280 */ u8 unk280[4];
    /* 0x284 */ f32 period; /* spawner: mean ticks between spawns */
    /* 0x288 */ u8 unk288[0x324 - 0x288];
    /* 0x324 */ void *lanes; /* dust slots (kind 5), or the wall body followed (kind 1) */
    /* 0x328 */ s32 sfx; /* spawner: looping sound handle */
    /* 0x32C */ s32 struck; /* obstacle: set by its body hit callback when a racer touched it */
    /* 0x330 */ f32 speed; /* obstacle: speed given by the spawner (sign = direction) */
    /* 0x334 */ void *lastHit; /* obstacle: hitObj of the previous frame */
    /* 0x338 */ Vec discPos; /* obstacle: marker disc position */
    /* 0x344 */ M772FXDISC disc; /* obstacle: marker disc, registered in the fx hook */
    /* 0x35C */ M772BODYEXT body2; /* obstacle: second body (follows the ground under the first) */
    /* 0x418 */ u8 unk418[0x450 - 0x418];
    /* 0x450 */ Vec body2Pos;
} M772SCENE; /* size 0x45C */

/* Camera fit parameters: look direction (target), up, vertical fov and viewport size with margins (pixels). */
typedef struct M772FitParams_s {
    /* 0x00 */ Vec direction;
    /* 0x0C */ Vec up;
    /* 0x18 */ f32 fov;
    /* 0x1C */ s32 width;
    /* 0x20 */ s32 height;
    /* 0x24 */ s32 marginX;
    /* 0x28 */ s32 marginY;
} M772FITPARAMS;

/* Default camera fit (rodata 0x28): looks down -Z with up +Y, fov 10, 640x480, no margins. */
static const M772FITPARAMS camFitDefault = { { 0.0f, 0.0f, -1.0f }, { 0.0f, 1.0f, 0.0f }, 10.0f, 640, 480, 0, 0 };

/* Shadow up vectors (rodata 0x150): the second is used when the light is near vertical. */
static const Vec shadowUpVecs[2] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

/* Object node inside a model (HSF_OBJECT view: position and rotation at 0x1C and 0x28). */
typedef struct M772HsfObj_s {
    /* 0x00 */ u8 unk0[0x1C];
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec rot;
} M772HSFOBJ;

typedef struct M772ProjRatios_s {
    f32 start;
    f32 end;
} M772PROJRATIOS;

/* Template of a wall (path) body: copied from rodata, then id and path are set per slot. */
typedef struct M772WallTpl_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind;
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 mode; /* 1 = conveyor */
    /* 0x28 */ u8 unk28[0x30 - 0x28];
    /* 0x30 */ f32 scale;
    /* 0x34 */ void *path;
    /* 0x38 */ u8 unk38[0x64 - 0x38];
} M772WALLTPL; /* size 0x64 */

typedef struct M772WallSlot_s {
    /* 0x00 */ M772WALLTPL tpl;
    /* 0x64 */ u8 unk64[0xF4 - 0x64];
} M772WALLSLOT; /* size 0xF4 */

/* Template of a polyline body (kind 0xC), see M772POLY. */
typedef struct M772PolyTpl_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind;
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ f32 radius;
    /* 0x28 */ s32 count;
    /* 0x2C */ void *points;
    /* 0x30 */ u8 unk30[0x48 - 0x30];
} M772POLYTPL; /* size 0x48 */

typedef struct M772PolySlot_s {
    /* 0x00 */ M772POLYTPL tpl;
    /* 0x48 */ u8 unk48[0xF4 - 0x48];
} M772POLYSLOT; /* size 0xF4 */

/* Wall body templates (rodata 0x3D0..0x4FC): copied into the wall slots by fn_1_B044. */
static const M772WALLTPL lbl_1_rodata_3D0 = { 1, 0xCF, 2, 0, 0xB, NULL, { 0 }, 2, { 0 }, 0.5f, NULL, { 0 } };
static const M772WALLTPL lbl_1_rodata_434 = { 1, 0xCF, 3, 0, 0xB, NULL, { 0 }, 2, { 0 }, 0.5f, NULL, { 0 } };
static const M772WALLTPL lbl_1_rodata_498 = { 1, 0x4F, 1, 0, 0xB, NULL, { 0 }, 2, { 0 }, 0.5f, NULL, { 0 } };
static const M772WALLTPL lbl_1_rodata_4FC = { 1, 0x42, 1, 0, 0xB, NULL, { 0 }, 2, { 0 }, 0.5f, NULL, { 0 } };
/* Polyline body template (rodata 0x578): copied into the six polyline slots by fn_1_B53C. */
static const M772POLYTPL lbl_1_rodata_578 = { 1, 0x100, 4, 0, 0xC, NULL, { 0 }, 40.0f, 2, NULL, { 0 } };
void fn_1_B75C(OMOBJ *obj);

/* One line of the obstacle spawn table (0x24 bytes): `count` obstacles for each lane in mask, evenly spaced from a to b. */
typedef struct M772Spawn_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ u32 mask;
    /* 0x08 */ f32 speed;
    /* 0x0C */ Vec a;
    /* 0x18 */ Vec b;
} M772SPAWN; /* size 0x24 */

/* Prototypes, in address order. */
void ObjectSetup(void);
void fn_1_358(s16 mode, s16 frame);
void fn_1_394(s16 mode, s16 frame);
void fn_1_4D4(s16 mode, s16 frame);
s32 fn_1_534(s16 mode, s16 frame);
void fn_1_580(s16 mode, s16 frame);
void fn_1_664(s16 mode, s16 frame);
void fn_1_6E8(s16 mode, s16 frame);
void fn_1_8BC(s16 mode, s16 frame);
void fn_1_9A8(s16 mode, s16 frame);
void fn_1_9E0(s16 mode, s16 frame);
s32 fn_1_A08(s16 mode, s16 frame);
void fn_1_A2C(void);
s32 fn_1_A68(void);
void fn_1_AA8(void);
s32 fn_1_ADC(void);
void fn_1_B14(void);
void fn_1_B28(u32 mask, f32 x, f32 y, f32 z, f32 radius);
void fn_1_BEC(M772CAMSTATE *a, M772CAMSTATE *b, M772CAMSTATE *out, f32 t);
void fn_1_CAC(OMOBJ *obj, s32 mask, s32 cam);
s32 fn_1_1218(s32 idx);
void fn_1_1230(s32 idx);
void fn_1_124C(s32 idx);
s32 fn_1_1268(s32 cam, Vec *pos);
s32 fn_1_1324(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz);
void fn_1_1490(s32 idx);
void fn_1_14AC(s32 idx, Vec *pos);
void fn_1_14D8(s32 idx, Vec *pos);
s32 fn_1_1504(void);
s32 fn_1_1524(s32 idx);
void fn_1_153C(s32 idx, s32 arg1, s32 arg2);
void fn_1_156C(HUPROCESS *objman);
void fn_1_162C(void);
void fn_1_1630(OMOBJ *obj);
void fn_1_1634(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_173C(OMOBJ *obj);
void fn_1_1794(void);
void fn_1_17F8(s32 model, void *lightInfo, s32 arg2);
void fn_1_18AC(void (*func)(OMOBJ *obj));
void fn_1_18D4(Vec *pos);
void fn_1_193C(Vec *dir);
Vec *fn_1_19A4(void);
void fn_1_19CC(s32 r, s32 g, s32 b, s32 a);
void fn_1_1A50(HUPROCESS *objman, M772FOG *table);
void fn_1_1B50(OMOBJ *obj);
void fn_1_1BA8(s16 layer);
void fn_1_1C9C(void (*func)(OMOBJ *obj));
void fn_1_1CDC(f32 scale);
void fn_1_1D1C(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
void fn_1_2088(OMOBJ *obj);
void fn_1_229C(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_2394(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_2778(s32 mask, Vec *dir, Vec *target, f32 a, f32 b);
s32 fn_1_2924(u32 mask);
u32 fn_1_2968(void);
M772CAM *fn_1_2990(u32 mask);
void fn_1_2A20(M772CAMFUNC func);
void fn_1_2A48(u32 mask, f32 aspect);
void fn_1_2ABC(s32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2C84(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2D04(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2D84(f32 v);
void fn_1_2DB4(Vec *dir);
Vec *fn_1_2E04(void);
void fn_1_2E34(u8 r, u8 g, u8 b);
void fn_1_2E6C(u32 mask, s32 model);
void fn_1_32C0(s32 mask, void *data);
void fn_1_3378(s32 mask);
s32 fn_1_3818(u32 mask);
f64 fn_1_389C(u32 mask, M772FITPARAMS *params, M772VP *spheres, s32 count, Vec *out);
void fn_1_3E48(HUPROCESS *objman, void *data);
void fn_1_3EE4(OMOBJ *obj);
void fn_1_3F4C(OMOBJ *obj);
void fn_1_3FA4(OMOBJ *obj);
void fn_1_4074(void (*hook)(OMOBJ *obj));
void fn_1_40B4(f32 x);
s32 fn_1_40E0(s32 mask, f32 x);
s32 fn_1_41FC(Vec *pos);
s32 fn_1_4228(s32 a, Vec *pos);
s32 fn_1_441C(Vec *pos);
s32 fn_1_4448(s32 a, Vec *pos);
void fn_1_46AC(s32 effect, Vec *pos);
s32 fn_1_46E0(s32 mask, s32 effect, Vec *pos);
void fn_1_4B80(s32 effect, Vec *pos);
s32 fn_1_4BB4(s32 mask, s32 effect, Vec *pos);
void fn_1_4DF4(s32 effect, Vec *pos, s32 panOn, s32 volOn);
s32 fn_1_4E38(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_5334(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_5380(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_53F8(void);
s32 fn_1_5450(s32 key);
s32 fn_1_54D4(s32 dataNum);
s32 fn_1_55DC(s32 model, s32 dataNum);
f32 fn_1_56EC(f32 a, f32 b, f32 t);
f32 fn_1_5808(f32 a, f32 b);
f32 fn_1_58BC(Vec *a, Vec *b);
f32 fn_1_5958(Vec *a, Vec *b);
f32 fn_1_5A54(Vec *a, Vec *b);
void fn_1_5BC0(Vec *a, Vec *b, f32 t, Vec *out);
s32 fn_1_5C18(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
s32 fn_1_5F84(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest);
void fn_1_62B8(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
void fn_1_645C(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
void fn_1_696C(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest);
void fn_1_72B8(HUPROCESS *objman);
void fn_1_73B4(void);
void fn_1_73D8(OMOBJ *obj);
void fn_1_7428(OMOBJ *obj);
void fn_1_74CC(M772RACER *racer);
void fn_1_7600(OMOBJ *obj);
void fn_1_79D4(OMOBJ *obj);
s32 fn_1_7B20(M772RACER *racer);
s32 fn_1_7D8C(M772RACER *racer);
s32 fn_1_81E8(M772RACER *racer);
s32 fn_1_83A8(M772RACER *racer);
void fn_1_84C0(OMOBJ *obj);
void fn_1_85AC(OMOBJ *obj, s32 se);
void fn_1_8620(OMOBJ *obj);
void fn_1_86DC(M772RACER *racer);
void fn_1_86F8(M772RACER *racer, s32 motion, f32 speed);
void fn_1_8704(M772RACER *racer, s32 motion, f32 speed);
void fn_1_8750(OMOBJ *obj);
void fn_1_87B8(OMOBJ *obj, s32 motion);
s32 fn_1_8944(OMOBJ *obj);
void fn_1_89D0(M772RACER *racer);
void fn_1_8C10(M772RACER *racer);
void fn_1_8FD0(M772RACER *racer);
s32 fn_1_95E4(M772BODY *self, M772BODY *other);
void fn_1_997C(M772RACER *racer);
void fn_1_9A0C(M772RACER *racer);
s32 fn_1_A134(M772RACER *racer, Vec *out);
s32 fn_1_A214(M772RACER *racer);
void fn_1_A25C(M772RACER *racer);
void fn_1_A290(M772RACER *racer, s32 model);
M772RACER *fn_1_A42C(u32 racerNo);
s32 fn_1_A494(u32 racerNo);
s32 fn_1_A514(u32 racerNo);
s32 fn_1_A594(u32 racerNo);
void fn_1_A634(u32 racerNo, Vec *out);
void fn_1_A6D4(HUPROCESS *objman);
void fn_1_A7BC(void);
void fn_1_A7C0(OMOBJ *obj);
void fn_1_A7EC(OMOBJ *obj);
void fn_1_A800(HUPROCESS *objman, M772DESC *desc);
void fn_1_AA58(OMOBJ *obj);
OMOBJ *fn_1_AAAC(s32 kind, s32 index);
void fn_1_AB34(OMOBJ *obj, s32 motion);
s32 fn_1_AC9C(OMOBJ *obj);
void fn_1_AD30(OMOBJ *obj);
void fn_1_AE30(OMOBJ *obj);
void fn_1_AEA4(s32 model, char *name, Vec *pos, Vec *rot);
void fn_1_AF50(OMOBJ *obj);
void fn_1_AF54(OMOBJ *obj);
void fn_1_AFD8(OMOBJ *obj);
void fn_1_B044(OMOBJ *obj);
void fn_1_B298(OMOBJ *obj);
void fn_1_B29C(OMOBJ *obj);
void fn_1_B314(OMOBJ *obj);
void fn_1_B53C(OMOBJ *obj);
void fn_1_B630(OMOBJ *obj);
void fn_1_B634(OMOBJ *obj);
void fn_1_B6E4(OMOBJ *obj, Vec *pos);
void fn_1_B75C(OMOBJ *obj);
void fn_1_BF54(OMOBJ *obj);
void fn_1_BFEC(OMOBJ *obj);
void fn_1_C484(OMOBJ *obj, s32 kind, Vec *pos, f32 speed);
void fn_1_C560(OMOBJ *obj);
void fn_1_C82C(OMOBJ *obj);
void fn_1_CD0C(OMOBJ *obj);
void fn_1_CDC0(OMOBJ *obj);
void fn_1_CF38(OMOBJ *obj);
s32 fn_1_D188(M772BODY *self, M772BODY *other);
void fn_1_D1E8(OMOBJ *obj);
void fn_1_D37C(OMOBJ *obj);
s32 fn_1_D5EC(M772RACER *racer);
void fn_1_D6F8(OMOBJ *obj);
void fn_1_D95C(OMOBJ *obj);
void fn_1_D9C4(OMOBJ *obj);
f32 fn_1_DA74(s32 kind, Vec *from, f32 facing, f32 fov, f32 maxDist, Vec *out, Vec *outVel);
void fn_1_DE54(HUPROCESS *objman);
void fn_1_DF0C(OMOBJ *obj);
void fn_1_DF10(OMOBJ *obj);
void fn_1_DF14(OMOBJ *obj);
void fn_1_E01C(HU3D_MODEL *model, HU3D_PARTICLE *set);
void fn_1_E198(OMOBJ *obj);
void fn_1_E2A0(HU3D_MODEL *model, HU3D_PARTICLE *set);
void fn_1_E500(OMOBJ *obj);
void fn_1_E5A0(HU3D_MODEL *model, Mtx *view);
void fn_1_E950(Vec *pos, Vec *accel);
void fn_1_EA10(Vec *center, f32 radius, s32 count);
void fn_1_EE74(s32 racerNo, s32 colorIdx, s32 scaleBase);
void fn_1_EF74(s32 racerNo);
void fn_1_F08C(void *entry);
void fn_1_F124(HUPROCESS *objman);
void fn_1_F1AC(void);
void fn_1_F1B0(OMOBJ *obj);
void fn_1_F1EC(OMOBJ *obj);
void fn_1_F3A4(OMOBJ *obj);
s32 fn_1_FC14(M772BODY *a, M772BODY *b);
s32 fn_1_FFE8(M772BODY *body, M772RING *ring);
s32 fn_1_102C8(M772BODYEXT *ext, M772WALL *wall);
s32 fn_1_104AC(M772BODY *body, M772PATH *path);
void fn_1_10B68(M772PATH *path);
s32 fn_1_10D40(M772BODY *body, M772POLY *poly);
void fn_1_11028(M772COLACTOR *actor, M772COLBODY *arg);
s32 fn_1_11134(M772BODY *body);
s32 fn_1_111AC(M772BODY *body);
void fn_1_11224(s32 idx);
M772BODY *fn_1_11288(s32 idx);
M772BODY *fn_1_112F8(u32 type, s32 id);

/* Data (.data) */
OMCAMERAVIEW lbl_1_data_0 = { { 0.0f, -500.0f, 0.0f }, { -10.0f, 0.0f, 0.0f }, 2000.0f };
Vec lbl_1_data_1C = { 0.0f, 800.0f, 0.0f };
Vec lbl_1_data_28 = { 0.0f, 0.0f, 0.0f };
M772SETUP lbl_1_data_34 = { { 0xFF, 0xFF, 0xFF, 0xFF }, { 0, 1, 0, 20.0f, 5000.0f, { 0xC0, 0xC0, 0xC0, 0x00 } }, -1, { 0 } };
s32 lbl_1_data_68[18] = { 0x0000FFFF, 0x00000030, 0x00000050, 0x00000040, 0x00000060, 0x0000007F, 0x44E10000, 0x44AF0000, 0x44960000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
MGSEQPARAM lbl_1_data_B0
    = { 0x12C, 0, fn_1_358, fn_1_394, fn_1_4D4, fn_1_580, fn_1_664, fn_1_6E8, fn_1_8BC, fn_1_9A8, fn_1_9E0 };
Vec lbl_1_data_F4 = { 0.5f, -1.0f, 0.0f };
Vec lbl_1_data_100 = { 0.0f, -1.0f, 0.0f };
GXColor lbl_1_data_10C = { 0, 0, 0, 0 };
s32 lbl_1_data_110[10] = { 0x00B00000, 0x00B00001, 0x00B00002, 0x00B00003, 0x00B00004, 0x00B00015, 0x00AA00A0, 0x00AA00A1, 0x00B00006, 0x00B00007 };
M772MOTENT lbl_1_data_138[10] = {
    { 0, 0.20000000298023224f, 0x40000001 },
    { 1, 0.20000000298023224f, 0x40000001 },
    { 2, 0.20000000298023224f, 0x40000001 },
    { 3, 0.20000000298023224f, 0x00000000 },
    { 4, 0.20000000298023224f, 0x00000000 },
    { 5, 0.20000000298023224f, 0x40000001 },
    { 6, 0.20000000298023224f, 0x40000001 },
    { 7, 0.20000000298023224f, 0x40000001 },
    { 8, 0.20000000298023224f, 0x00000000 },
    { 9, 0.20000000298023224f, 0x00000000 },
};
Vec lbl_1_data_1B0[2] = { { 1100.0f, -200.0f, 160.0f }, { 1100.0f, -200.0f, -110.0f } };
f32 lbl_1_data_1C8[2] = { 270.0f, 270.0f };
Vec lbl_1_data_1D0[2] = { { -180.0f, 2680.0f, -370.0f }, { 180.0f, 2680.0f, -370.0f } };
f32 lbl_1_data_1E8[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
M772PARAMS lbl_1_data_1FC = { 50.0f, 200.0f, 10.0f, 20.0f, -1.5f, 0, 1, 1.7999999523162842f, 2, 1.2000000476837158f, 3, 4, 5, 6, 7, 8, 9, 1.0f };
M772TUNE lbl_1_data_244[8] = { { 1, 0x3F666666 }, { 2, 0x3F4CCCCD }, { 3, 0x3F666666 }, { 4, 0x3F666666 }, { 5, 0x3F4CCCCD }, { 6, 0x3F400000 }, { 10, 0x3F666666 }, { -1, 0x00000000 } };
u32 lbl_1_data_284[7][2] = { { 0x3D4CCCCD, 0x3E4CCCCD }, { 0x3ECCCCCD, 0x3F000000 }, { 0x3F19999A, 0x3F19999A }, { 0x3F666666, 0x3F4CCCCD }, { 0x3E6147AE, 0x3EB33333 }, { 0x00000000, 0x00000000 }, { 0x00000000, 0x00000000 } };
M772PARAMS lbl_1_data_2BC = { 50.0f, 200.0f, 10.0f, 20.0f, -1.5f, 0, 3, 1.7999999523162842f, 4, 1.2000000476837158f, 5, 6, 7, 8, 9, 10, 11, 0.8999999761581421f };
M772MOT lbl_1_data_304[13] = {
    { 9830401, 0.20000000298023224f, 0x40000001 },
    { -1, 0.0f, 0x00000000 },
    { -1, 0.0f, 0x00000000 },
    { 9830402, 0.20000000298023224f, 0x40000001 },
    { 9830403, 0.20000000298023224f, 0x40000001 },
    { 9830404, 0.20000000298023224f, 0x00000000 },
    { 9830405, 0.20000000298023224f, 0x00000000 },
    { 9830408, 0.20000000298023224f, 0x40000001 },
    { 9830409, 0.20000000298023224f, 0x40000001 },
    { 9830410, 0.20000000298023224f, 0x40000001 },
    { 9830406, 0.20000000298023224f, 0x00000000 },
    { 9830407, 0.20000000298023224f, 0x00000000 },
    { -2, 0.0f, 0x00000000 },
};
M772DESC lbl_1_data_3A0[21] = {
    { 1, 0, 9, 0, 4, 0x00000000, 1, 0x00960000, lbl_1_data_304, NULL, 0.0f, fn_1_D1E8 },
    { 1, 0, 3, 0, 4, 0x00000000, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_B044 },
    { 1, 0, 4, 0, 4, 0x00000000, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_B53C },
    { 1, 0, 0, 0, 2, 0x40000001, 0, 0x0096000C, NULL, NULL, 0.0f, fn_1_AF54 },
    { 1, 0, 0, 1, 2, 0x40000001, 0, 0x0096000E, NULL, NULL, 0.0f, fn_1_AF54 },
    { 1, 0, 0, 2, 7, 0x40000001, 0, 0x0096000D, NULL, NULL, 0.0f, fn_1_AF54 },
    { 1, 0, 5, 0, 7, 0x00000000, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_B634 },
    { 1, 0, 1, 0, 0, 0x00000000, 0, 0x0096000F, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 1, 1, 0, 0x00000000, 0, 0x00960010, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 1, 2, 0, 0x00000000, 0, 0x00960011, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 1, 3, 0, 0x00000000, 0, 0x00960012, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 1, 4, 0, 0x00000000, 0, 0x00960013, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 2, 0, 0, 0x00000000, 0, 0x00960014, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 2, 1, 0, 0x00000000, 0, 0x00960015, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 2, 2, 0, 0x00000000, 0, 0x00960016, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 2, 3, 0, 0x00000000, 0, 0x00960017, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 2, 4, 0, 0x00000000, 0, 0x00960018, NULL, NULL, 0.0f, fn_1_B29C },
    { 1, 0, 6, 0, 4, 0x00000000, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_BF54 },
    { 20, 1, 7, 0, 4, 0x00000000, 0, 0x00960019, NULL, NULL, 0.0f, fn_1_C560 },
    { 20, 1, 8, 0, 4, 0x00000000, 0, 0x0096001A, NULL, NULL, 0.0f, fn_1_C560 },
    { -1 },
};
u32 lbl_1_data_73C[26] = { 0x43D80000, 0x45113000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x4458C000, 0x45113000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
void *lbl_1_data_7A4[1] = { lbl_1_data_73C };
u32 lbl_1_data_7A8[52] = { 0xC43B8000, 0xC2B60000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3B78000, 0xC2B60000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x441D8000, 0xC3948000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x44960000, 0xC3948000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_878[52] = { 0xC3BB8000, 0x44028000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC36A0000, 0x44028000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43B18000, 0x44240000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x44258000, 0x44240000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_948[52] = { 0xC4250000, 0x44AE2000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3B20000, 0x44AE2000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43690000, 0x449EA000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43BB8000, 0x449EA000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_A18[65] = { 0xC3BF8000, 0x44FAA000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3680000, 0x44FAA000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43CE0000, 0x45048000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x44330000, 0x45048000, 0x00000000, 0x00000001, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x44A94000, 0x450B9000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
void *lbl_1_data_B1C[4] = { lbl_1_data_7A8, lbl_1_data_878, lbl_1_data_948, lbl_1_data_A18 };
u32 lbl_1_data_B2C[26] = { 0xC4228000, 0x453B8000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC4228000, 0xC3FA0000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_B94[26] = { 0x44228000, 0xC3FA0000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x44228000, 0x453B8000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_BFC[39] = { 0x43B40000, 0x45048000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43BE0000, 0x450E8000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43D80000, 0x45113000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_C98[26] = { 0x44098000, 0x45110000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x44098000, 0x45228000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_D00[39] = { 0x44258000, 0x43A10000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3AC8000, 0x43A10000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3BB8000, 0x44028000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_D9C[65] = { 0x43BB8000, 0x449EA000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43AC8000, 0x4485A000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43690000, 0x4485A000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3B20000, 0x44952000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC4250000, 0x44952000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_EA0[65] = { 0x44480000, 0x44E10000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x43CE0000, 0x44E10000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3680000, 0x44E1A000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3B08000, 0x44E1A000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3BF8000, 0x44FAA000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
u32 lbl_1_data_FA4[39] = { 0x44098000, 0x45228000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3480000, 0x45228000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC4228000, 0x450FC000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
void *lbl_1_data_1040[8] = { lbl_1_data_B2C, lbl_1_data_B94, lbl_1_data_BFC, lbl_1_data_C98, lbl_1_data_D00, lbl_1_data_D9C, lbl_1_data_EA0, lbl_1_data_FA4 };
u32 lbl_1_data_1060[39] = { 0x00000000, 0x45228000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC3960000, 0x450CA000, 0x00000000, 0x00000000, 0x00000001, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0xC4228000, 0x45098000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000, 0x00000000 };
void *lbl_1_data_10FC[1] = { lbl_1_data_1060 };
u32 lbl_1_data_1100[6] = { 0xC4110000, 0x449C4000, 0x43200000, 0xC4110000, 0x43848000, 0x43200000 };
u32 lbl_1_data_1118[6] = { 0x44110000, 0x44F96000, 0x43200000, 0x44110000, 0x447CC000, 0x43200000 };
u32 lbl_1_data_1130[6] = { 0xC4110000, 0x451EF000, 0x43200000, 0xC4110000, 0x44DA8000, 0x43200000 };
u32 lbl_1_data_1148[6] = { 0xC4110000, 0x449C4000, 0xC2DC0000, 0xC4110000, 0x43848000, 0xC2DC0000 };
u32 lbl_1_data_1160[6] = { 0x44110000, 0x44F96000, 0xC2DC0000, 0x44110000, 0x447CC000, 0xC2DC0000 };
u32 lbl_1_data_1178[6] = { 0xC4110000, 0x451EF000, 0xC2DC0000, 0xC4110000, 0x44DA8000, 0xC2DC0000 };
void *lbl_1_data_1190[6] = { lbl_1_data_1100, lbl_1_data_1118, lbl_1_data_1130, lbl_1_data_1148, lbl_1_data_1160, lbl_1_data_1178 };
Vec lbl_1_data_11A8[2] = { { 1100.0f, 2500.0f, 160.0f }, { 1100.0f, 2500.0f, -110.0f } };
M772SPAWN lbl_1_data_11C0[3] = {
    { 1, 1, -1.0f, { -300.0f, 550.0f, 0.0f }, { -300.0f, 550.0f, 0.0f } },
    { 1, 2, -1.0f, { -250.0f, 550.0f, 0.0f }, { -250.0f, 550.0f, 0.0f } },
    { 1, 3, -1.0f, { -200.0f, 2100.0f, 0.0f }, { 0.0f, 2300.0f, 0.0f } },
};
Vec lbl_1_data_122C[2] = { { 0.0f, 16.666666f, 10.0f }, { 0.0f, 16.666666f, -10.0f } };
u32 lbl_1_data_1244[5] = { 0x63303035, 0x6D312D72, 0x6F6F745F, 0x68656164, 0x00000000 };
GXColor lbl_1_data_1258[4] = { { 0x9E, 0xF9, 0x9E, 0xFF }, { 0xFD, 0xF9, 0xC9, 0xFF }, { 0xFB, 0xC9, 0xDF, 0xFF }, { 0xC7, 0xA8, 0xE4, 0xFF } };
u32 lbl_1_data_1268[3] = { 0x00000001, 0x00000000, 0x00000000 };
u32 lbl_1_data_1274[3] = { 0x00000002, 0x00000002, 0x00000001 };

/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_1B40;
HUPROCESS *lbl_1_bss_1B3C;
OMOBJ *lbl_1_bss_1B38;
OMOBJ *lbl_1_bss_1B30[2];
OMOBJ *lbl_1_bss_1930[0x80];
M772WALLSLOT lbl_1_bss_BD8[14];
M772POLYSLOT lbl_1_bss_620[6];
s32 lbl_1_bss_580[2][0x14];
OMOBJ *lbl_1_bss_4E0[2][0x14];
OMOBJ *lbl_1_bss_4D8[2];
OMOBJ *lbl_1_bss_4D4[1];
M772RACER *lbl_1_bss_4AC[10];
s32 lbl_1_bss_4A8;
OMOBJ *lbl_1_bss_4A0[2];
OMOBJ *lbl_1_bss_49C;
OMOBJ *lbl_1_bss_498;
OMOBJ *lbl_1_bss_494;
OMOBJ *lbl_1_bss_490;
s32 lbl_1_bss_350[0x50];
s32 lbl_1_bss_210[0x50];
s32 lbl_1_bss_20C;
HUPROCESS *lbl_1_bss_208;
s32 lbl_1_bss_204;
s32 lbl_1_bss_200;
s32 lbl_1_bss_1FC;
s32 lbl_1_bss_1F8;
s32 lbl_1_bss_1E8[4];
s32 lbl_1_bss_1D8[4];
s32 lbl_1_bss_1C8[4];
s32 lbl_1_bss_1B4[5];
Vec lbl_1_bss_19C[2];
s32 lbl_1_bss_194[2];
s32 lbl_1_bss_190;
M772VP lbl_1_bss_0[20];

void ObjectSetup(void)
{
    s32 i;
    void *data;

    lbl_1_bss_1FC = -1;
    lbl_1_bss_1F8 = -1;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_1E8[i] = -1;
        lbl_1_bss_1D8[i] = 0;
        lbl_1_bss_1C8[i] = 0;
    }
    for (i = 0; i < 5; i++) {
        lbl_1_bss_1B4[i] = 0;
    }
    for (i = 0; i < 2; i++) {
        lbl_1_bss_19C[i].x = 0.0f;
        lbl_1_bss_19C[i].y = 0.0f;
        lbl_1_bss_19C[i].z = 0.0f;
        lbl_1_bss_194[i] = 0;
    }
    fn_1_B14();
    lbl_1_bss_208 = omInitObjMan(0x64, 0x2000);
    omGameSysInit(lbl_1_bss_208);
    MgSeqCreate(&lbl_1_data_B0);
    MgSeqModeHookAdd(4, (void (*)(s16, s16))fn_1_534);
    fn_1_156C(lbl_1_bss_208);
    fn_1_1634(lbl_1_bss_208, &lbl_1_data_1C, &lbl_1_data_28, &lbl_1_data_34.color);
    fn_1_1794();
    fn_1_1D1C(lbl_1_bss_208, 1, 45.0f, 20.0f, 15000.0f, 0.0f, &lbl_1_data_0);
    data = HuDataSelHeapReadNum(0x96000B, 0x10000000, 2);
    fn_1_32C0(fn_1_2968(), data);
    fn_1_2A20(fn_1_CAC);
    fn_1_3E48(lbl_1_bss_208, lbl_1_data_68);
    fn_1_F124(lbl_1_bss_208);
    fn_1_72B8(lbl_1_bss_208);
    fn_1_A6D4(lbl_1_bss_208);
    fn_1_DE54(lbl_1_bss_208);
}

void fn_1_358(s16 mode, s16 frame)
{
    if (fn_1_A08(mode, frame) == 0) {
        MgSeqModeNext();
    }
}

/* Mode 1: intro SFX, then waits for ready flag 1 (camera intro done) for 30 frames and advances. */
void fn_1_394(s16 mode, s16 frame)
{
    if (fn_1_A08(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_204 = 0;
    }
    if (lbl_1_bss_1F8 == -1) {
        lbl_1_bss_1F8 = HuAudFXPlay(0x746);
    }
    switch (lbl_1_bss_204) {
        case 0:
            lbl_1_bss_204++;
            lbl_1_bss_200 = 0;
            MgSeqModeChangeOff();
            break;
        case 1:
            if (fn_1_1218(1) != 0) {
                if (++lbl_1_bss_200 >= 0x1E) {
                    lbl_1_bss_204++;
                    lbl_1_bss_200 = 0;
                    MgSeqModeNext();
                }
            }
            break;
    }
}

void fn_1_4D4(s16 mode, s16 frame)
{
    if (fn_1_A08(mode, frame) == 0 && lbl_1_bss_1FC == -1) {
        lbl_1_bss_1FC = HuAudBGMPlay(0x44);
    }
}

s32 fn_1_534(s16 mode, s16 frame)
{
    if (fn_1_A08(mode, frame) == 0) {
        frame == 0;
    }
}

/* Mode 3: the race. Ends when a racer's finished flag is set; the check order is fixed (0, 1). */
void fn_1_580(s16 mode, s16 frame)
{
    s32 order[2] = { 0, 1 };
    s32 done = 0;
    s32 i;
    s32 racer;

    if (fn_1_A08(mode, frame) == 0) {
        for (i = 0; i < 2; i++) {
            racer = order[i];
            if (lbl_1_bss_194[racer] != 0) {
                lbl_1_bss_1E8[racer] = lbl_1_bss_1C8[racer];
                done = 1;
                break;
            }
        }
        if (done) {
            MgSeqModeNext();
        }
    }
}

/* Mode 4: fade out the BGM stream. */
void fn_1_664(s16 mode, s16 frame)
{
    if (fn_1_A08(mode, frame) == 0 && frame == 0) {
        if (lbl_1_bss_1FC != -1) {
            HuAudSStreamFadeOut(lbl_1_bss_1FC, 1000);
            lbl_1_bss_1FC = -1;
        }
    }
}

/* Mode 5: wipe out, restart the camera motion, wipe in. */
void fn_1_6E8(s16 mode, s16 frame)
{
    s32 done = 0;

    if (fn_1_A08(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_204 = 0;
    }
    switch (lbl_1_bss_204) {
        case 0:
            lbl_1_bss_204++;
            lbl_1_bss_200 = 0;
        case 1:
            fn_1_A2C();
            fn_1_1230(2);
            lbl_1_bss_204++;
        case 2:
            if (fn_1_A68() != 0) {
                break;
            }
            lbl_1_bss_204++;
            lbl_1_bss_200 = 0;
            fn_1_1230(3);
            break;
        case 3:
            if (++lbl_1_bss_200 < 0xC) {
                break;
            }
            fn_1_AA8();
            lbl_1_bss_204++;
        case 4:
            if (fn_1_ADC() != 0) {
                break;
            }
            lbl_1_bss_204++;
            lbl_1_bss_200 = 0;
        case 5:
            lbl_1_bss_204++;
        case 6:
            done = 1;
            break;
    }
    if (done) {
        MgSeqModeNext();
    }
}

/* Mode 6: result. Racer 0 (the player) winning gives +10 to GwPlayer[0].mgCoinBonus. */
void fn_1_8BC(s16 mode, s16 frame)
{
    s32 won;
    s32 i;
    s16 newCoin;
    s16 coin;

    if (fn_1_A08(mode, frame) == 0 && frame == 0) {
        won = 0;
        for (i = 0; i < 1; i++) {
            if (lbl_1_bss_1E8[i] >= 0) {
                coin = GwPlayer[i].mgCoinBonus;
                newCoin = coin + 10;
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

void fn_1_9A8(s16 mode, s16 frame)
{
    if (fn_1_A08(mode, frame) != 0) {
        return;
    }
}

void fn_1_9E0(s16 mode, s16 frame)
{
    fn_1_A7BC();
    fn_1_73B4();
    fn_1_F1AC();
}

s32 fn_1_A08(s16 mode, s16 frame)
{
    fn_1_B14();
    return 0;
}

void fn_1_A2C(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}

s32 fn_1_A68(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_1230(4);
    return 0;
}

void fn_1_AA8(void)
{
    WipeCreate(1, 5, 60);
    fn_1_124C(4);
}

s32 fn_1_ADC(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}

void fn_1_B14(void)
{
    lbl_1_bss_190 = 0;
}

#pragma dont_inline on
/* Queues a bounding sphere for camera mask (visibility test by the camera update hook). */
void fn_1_B28(u32 mask, f32 x, f32 y, f32 z, f32 radius)
{
    M772CAM *cam;
    M772VP *vp;

    if (lbl_1_bss_190 < 20) {
        cam = fn_1_2990(mask);
        if (cam != NULL) {
            vp = &lbl_1_bss_0[lbl_1_bss_190++];
            vp->mask = mask;
            vp->x = x;
            vp->y = y;
            vp->z = z;
            vp->radius = radius;
        }
    }
}
#pragma dont_inline reset

/* Interpolates two camera states (position, rotation, zoom). */
void fn_1_BEC(M772CAMSTATE *a, M772CAMSTATE *b, M772CAMSTATE *out, f32 t)
{
    fn_1_5BC0(&a->pos, &b->pos, t, &out->pos);
    out->rot.x = fn_1_56EC(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_56EC(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_56EC(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}

/* Camera manager update hook (via fn_1_2A20), run per camera. Intro: finishes the camera motion, then eases the camera
 * height onto the racer, and once ready flag 3 is set jumps to the final view (mask 1). Every frame it also places the
 * shadow camera so that the registered spheres fit. */
void fn_1_CAC(OMOBJ *obj, s32 mask, s32 cam)
{
    s32 frames = 0x78;
    f32 x = 0.0f;
    f32 y = 0.0f;
    f32 w = 640.0f;
    f32 h = 480.0f;
    f32 off = 200.0f;
    M772CAMWORK *work = obj->data;
    M772CAM *c = &work->cam[cam];
    OMCAMERAVIEW *view = &c->view;
    Vec *endCenter = &c->viewEnd.center;
    f32 t;
    f32 targetY;
    Vec rot;
    Vec pos;
    Vec tmp;
    M772FITPARAMS params;
    Mtx mxy;
    Mtx mx;
    Mtx my;
    Mtx mz;
    f32 dist;

    switch (work->initDone) {
        case 0:
            work->initDone++;
            work->unkBA4 = 0;
            fn_1_2DB4(&lbl_1_data_F4);
            fn_1_2D84(10.0f);
            Hu3DShadowMultiCreate(work->unk8, 1.0f, 50000.0f, (s16)work->mask);
            Hu3DShadowMultiSizeSet(0x1E0, (s16)work->mask);
            Hu3DShadowMultiTPLvlSet(0.6f, (s16)work->mask);
            Hu3DShadowMultiColSet(0, 0, 0, (s16)work->mask);
            break;
    }
    switch (c->state) {
        case 0:
            c->state++;
            c->timer = 0;
        case 1:
            fn_1_3378(mask);
            c->state++;
            c->timer = 0;
            view->center.y = endCenter->y = 3500.0f;
        case 2:
            c->state++;
            c->timer = 0;
        case 3:
            t = (f32)c->timer * (1.0 / (f32)frames);
            t = sin(M_PI * (90.0 * t) / 180.0);
            targetY = lbl_1_bss_19C[0].y + off;
            view->center.y = endCenter->y + t * (targetY - endCenter->y);
            if (++c->timer < frames) {
                break;
            }
            c->state++;
            c->timer = 0;
        case 4:
            if (fn_1_1218(3) != 0) {
                if ((u32)mask == 1) {
                    view->center.y = 2950.0f;
                    view->center.z = -10.86f;
                    view->zoom = 650.0f;
                }
                c->state++;
                c->timer = 0;
                break;
            }
            targetY = lbl_1_bss_19C[0].y + off;
            view->center.y = view->center.y + 0.1 * (targetY - view->center.y);
            break;
    }
    if (lbl_1_bss_190 > 0) {
        params = camFitDefault;
        rot.x = 90.0f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        params.fov = 0.017453292f * work->unk8;
        params.width = (s32)w;
        params.height = (s32)h;
        PSMTXRotRad(mx, 'x', 0.017453292f * rot.x);
        PSMTXRotRad(my, 'y', 0.017453292f * rot.y);
        PSMTXRotRad(mz, 'z', 0.017453292f * rot.z);
        PSMTXConcat(my, mx, mx);
        PSMTXConcat(mx, mz, mxy);
        PSMTXMultVecSR(mxy, &params.direction, &params.direction);
        PSMTXMultVecSR(mxy, &params.up, &params.up);
        dist = fn_1_389C(mask, &params, lbl_1_bss_0, lbl_1_bss_190, &pos);
        PSVECAdd(&pos, &params.direction, &tmp);
        Hu3DShadowMultiPosSet(&pos, &params.up, &tmp, (s16)mask);
    }
}

#pragma dont_inline on
s32 fn_1_1218(s32 idx)
{
    return lbl_1_bss_1B4[idx];
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1230(s32 idx)
{
    lbl_1_bss_1B4[idx] = 1;
}
#pragma dont_inline reset

void fn_1_124C(s32 idx)
{
    lbl_1_bss_1B4[idx] = 0;
}

/* Returns 1 if the world position projects inside the 576x480 screen. */
s32 fn_1_1268(s32 cam, Vec *pos)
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

#pragma dont_inline on
/* Returns 1 if any of 5 sample points of a box around pos is on screen for the camera. */
s32 fn_1_1324(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz)
{
    static const Vec offsets[5] = {
        { 0.0f, 0.0f, 0.0f }, { -1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { -1.0f, -1.0f, -1.0f }, { 1.0f, -1.0f, -1.0f },
    };
    M772CAM *c = fn_1_2990(cam);
    const Vec *off = offsets;
    Vec p;
    Vec scr;
    s32 ok;
    s32 n = 5;
    s32 i;

    if (c != NULL) {
        for (i = 0; i < n;) {
            p.x = pos->x + off->x * sx;
            p.y = pos->y + off->y * sy;
            p.z = pos->z + off->z * sz;
            Hu3D3Dto2D(&p, cam, &scr);
            if (scr.x < 0.0) {
                ok = 0;
            } else if (scr.x > 576.0f) {
                ok = 0;
            } else if (scr.y < 0.0) {
                ok = 0;
            } else if (scr.y > 480.0f) {
                ok = 0;
            } else {
                ok = 1;
            }
            if (ok != 0) {
                return 1;
            }
            i++;
            off++;
        }
    }
    return 0;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1490(s32 idx)
{
    lbl_1_bss_194[idx] = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_14AC(s32 idx, Vec *pos)
{
    lbl_1_bss_19C[idx] = *pos;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_14D8(s32 idx, Vec *pos)
{
    *pos = lbl_1_bss_19C[idx];
}
#pragma dont_inline reset

s32 fn_1_1504(void)
{
    return MgSeqTimerValueGet();
}

#pragma dont_inline on
s32 fn_1_1524(s32 idx)
{
    return lbl_1_bss_1E8[idx];
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_153C(s32 idx, s32 arg1, s32 arg2)
{
    idx &= 3;
    lbl_1_bss_1D8[idx] = arg1;
    lbl_1_bss_1C8[idx] = arg2;
}
#pragma dont_inline reset

/* Object manager root: the first object just holds a hook slot. */
void fn_1_156C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_1630);
    lbl_1_bss_4A0[0] = obj;
    lbl_1_bss_49C = lbl_1_bss_498 = lbl_1_bss_494 = lbl_1_bss_490 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_53F8();
}

void fn_1_162C(void)
{
    return;
}

void fn_1_1630(OMOBJ *obj)
{
    return;
}

/* Light manager. */
void fn_1_1634(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color)
{
    OMOBJ *obj;
    M772LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_173C);
    lbl_1_bss_49C = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M772LIGHT), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M772LIGHT));
    work->pos = *pos;
    work->target = *target;
    work->color = *color;
    work->light = -1;
    PSVECSubtract(&work->target, &work->pos, &work->dir);
    PSVECNormalize(&work->dir, &work->dir);
}

void fn_1_173C(OMOBJ *obj)
{
    M772LIGHT *work = lbl_1_bss_49C->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_1794(void)
{
    M772LIGHT *work = lbl_1_bss_49C->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_2DB4(&work->dir);
}

/* Model light info: copies the manager light (bss_49C) into a model. */
#pragma dont_inline on
void fn_1_17F8(s32 model, void *lightInfo, s32 arg2)
{
    M772LIGHT *work = lbl_1_bss_49C->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_2DB4(&work->dir);
    }
}
#pragma dont_inline reset

void fn_1_18AC(void (*func)(OMOBJ *obj))
{
    M772LIGHT *work = lbl_1_bss_49C->data;

    work->update = func;
}

void fn_1_18D4(Vec *pos)
{
    M772LIGHT *work = lbl_1_bss_49C->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

void fn_1_193C(Vec *dir)
{
    M772LIGHT *work = lbl_1_bss_49C->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

Vec *fn_1_19A4(void)
{
    M772LIGHT *work = lbl_1_bss_49C->data;

    return &work->dir;
}

void fn_1_19CC(s32 r, s32 g, s32 b, s32 a)
{
    M772LIGHT *work = lbl_1_bss_49C->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}

/* Fog manager. */
void fn_1_1A50(HUPROCESS *objman, M772FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M772FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_1B50);
    lbl_1_bss_498 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M772FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M772FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    for (i = 0; table->layer != -1; i++, table++) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_1BA8);
    }
}

void fn_1_1B50(OMOBJ *obj)
{
    M772FOGWORK *work = lbl_1_bss_498->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

/* Fog layer hook: applies the fog table entry of the layer. */
void fn_1_1BA8(s16 layer)
{
    M772FOGWORK *work = lbl_1_bss_498->data;
    M772FOG *entry = work->table;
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

void fn_1_1C9C(void (*func)(OMOBJ *obj))
{
    M772FOGWORK *work;

    if (lbl_1_bss_498 != NULL) {
        work = lbl_1_bss_498->data;
        work->update = func;
    }
}

void fn_1_1CDC(f32 scale)
{
    M772FOGWORK *work;

    if (lbl_1_bss_498 != NULL) {
        work = lbl_1_bss_498->data;
        work->scale = scale;
    }
}

/* Camera manager. */
void fn_1_1D1C(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    OMOBJ *obj;
    M772CAMWORK *work;
    M772CAM *cam;
    s32 i;
    u32 bit;
    s32 last = 0;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_2088);
    lbl_1_bss_494 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M772CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M772CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 20.0f;
    work->shadowColor = lbl_1_data_10C;
    if (lbl_1_bss_49C == NULL) {
        work->lightDir = lbl_1_data_100;
    } else {
        work->lightDir = *fn_1_19A4();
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

void fn_1_2088(OMOBJ *obj)
{
    M772CAMWORK *work = obj->data;
    M772CAM *cam;
    s32 i;
    s32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (work->mask & bit) {
            cam = &work->cam[i];
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            if (work->shadowScale > 0.0) {
                fn_1_2778(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_229C(obj, bit, i);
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
void fn_1_229C(OMOBJ *obj, s32 mask, s32 idx)
{
    M772CAMWORK *work = obj->data;
    M772CAM *cam = &work->cam[idx];

    fn_1_2394(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}

/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */
void fn_1_2394(OMOBJ *obj, s32 mask, s32 idx)
{
    M772CAMWORK *work = obj->data;
    M772CAM *cam = &work->cam[idx];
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
static inline f32 m772Tanf(f32 x) { return (f32)tan((f64)x); }

void fn_1_2778(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    const Vec *up = shadowUpVecs;
    f32 half;
    f32 dist;

    half = M_PI * (fov / 2.0f) / 180.0;
    dist = size / m772Tanf(half);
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

s32 fn_1_2924(u32 mask)
{
    s32 i;

    for (i = 0; i < 16; i++, mask >>= 1) {
        if (mask & 1) {
            return i;
        }
    }
    return 0;
}

u32 fn_1_2968(void)
{
    M772CAMWORK *work = lbl_1_bss_494->data;

    return work->mask;
}

M772CAM *fn_1_2990(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAM *ret = NULL;
    M772CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        ret = &work->cam[fn_1_2924(mask)];
    }
    return ret;
}

void fn_1_2A20(M772CAMFUNC func)
{
    M772CAMWORK *work = lbl_1_bss_494->data;

    work->update = func;
}

void fn_1_2A48(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;
    M772CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->aspect = aspect;
        }
    }
}

void fn_1_2ABC(s32 mask, f32 x, f32 y, f32 w, f32 h)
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
    fn_1_2C84(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_2D04(mask, x, y, w, h);
}

void fn_1_2C84(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;
    M772CAM *cam;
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

void fn_1_2D04(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;
    M772CAM *cam;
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

void fn_1_2D84(f32 v)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;

    work->unk8 = v;
}

void fn_1_2DB4(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}

Vec *fn_1_2E04(void)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;

    return &work->lightDir;
}

void fn_1_2E34(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}

/* Update the cameras in mask: read pose and projection from Hu3D, then derive the center/rot/zoom view. */
void fn_1_2E6C(u32 mask, s32 model)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;
    M772CAM *cam;
    M772CAM *c;
    M772CAMWORK *work2;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    s32 bit;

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
void fn_1_32C0(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;
    M772CAM *cam;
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

/* Sound queue manager (bss_498). */
/* Finishes the camera motion of every active camera in mask: derives the final view from eye and target, kills the motion model. */
void fn_1_3378(s32 mask)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;
    M772CAM *cam;
    M772CAM *c;
    M772CAMWORK *work2;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            if (cam->active != 0) {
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
                Hu3DModelKill(cam->model);
                cam->viewEnd.center = CenterM[i];
                cam->viewEnd.rot = CRotM[i];
                cam->viewEnd.zoom = CZoomM[i];
                cam->active = 0;
            }
        }
    }
}

#define M772_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M772_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))

/* Returns 1 if any camera in mask has an active motion. */
s32 fn_1_3818(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_494;
    M772CAMWORK *work = obj->data;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if ((mask & bit) && work->cam[i].active != 0) {
            return 1;
        }
    }
    return 0;
}

/* Finds the camera position (written to out) from which all spheres selected by mask fit the viewport looking along
 * params->direction. Returns the camera distance (0 when no sphere is selected). */
f64 fn_1_389C(u32 mask, M772FITPARAMS *params, M772VP *spheres, s32 count, Vec *out)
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
    M772VP *sphere;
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
    PSMTXMultVecSR(view, (Vec *)&sphere->x, &lower);
    upper = lower;
    nearZ = lower.z - sphere->radius;
    sphere++;
    for (i = 1; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, (Vec *)&sphere->x, &position);
            nearZ = M772_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, (Vec *)&sphere->x, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M772_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M772_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M772_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M772_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M772_FIT_MAX(distanceX, distanceY);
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

void fn_1_3E48(HUPROCESS *objman, void *data)
{
    OMOBJ *obj;
    M772SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_3EE4);
    lbl_1_bss_490 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M772SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M772SNDWORK));
    work->table = data;
    fn_1_3F4C(obj);
}

void fn_1_3EE4(OMOBJ *obj)
{
    M772SNDWORK *work = lbl_1_bss_490->data;

    fn_1_3FA4(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}

void fn_1_3F4C(OMOBJ *obj)
{
    M772SNDWORK *work = lbl_1_bss_490->data;
    M772SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->active = -1;
    }
}

/* Sound queue manager: drops finished sounds, updates pan and volume of the others. */
void fn_1_3FA4(OMOBJ *obj)
{
    M772SNDWORK *work = lbl_1_bss_490->data;
    M772SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active != -1) {
            if (HuAudFXStatusGet(snd->active) != 2) {
                snd->active = -1;
            } else {
                if (snd->d != 0) {
                    HuAudFXPanning(snd->active, (s16)fn_1_4228(snd->c, (Vec *)snd->f));
                }
                if (snd->e != 0) {
                    HuAudFXVolSet(snd->active, (s16)fn_1_4448(snd->c, (Vec *)snd->f));
                }
            }
        }
    }
}

void fn_1_4074(void (*hook)(OMOBJ *obj))
{
    M772SNDWORK *work;

    if (lbl_1_bss_490 != NULL) {
        work = lbl_1_bss_490->data;
        work->hook = hook;
    }
}

void fn_1_40B4(f32 x)
{
    fn_1_40E0(1, x);
}

/* Pan (0..127) for the camera mask from a screen X already scaled into the viewport. */
s32 fn_1_40E0(s32 mask, f32 x)
{
    M772SNDWORK *work;
    M772SNDRANGE *range;
    s32 pan = 0x40;

    if (lbl_1_bss_490 != NULL) {
        work = lbl_1_bss_490->data;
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
s32 fn_1_41FC(Vec *pos)
{
    return fn_1_4228(1, pos);
}
#pragma dont_inline reset

/* Pan (0..127) of a world position for the camera mask, from its screen X. */
s32 fn_1_4228(s32 mask, Vec *pos)
{
    M772CAMWORK *camWork = lbl_1_bss_494->data;
    M772CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_2924(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_40E0(mask, x);
}

s32 fn_1_441C(Vec *pos)
{
    return fn_1_4448(1, pos);
}

/* Volume (0..127) of a world position for the camera mask, from its distance to the camera. */
s32 fn_1_4448(s32 mask, Vec *pos)
{
    M772SNDWORK *work;
    M772CAMWORK *camWork;
    M772CAM *cam;
    M772SNDRANGE *range;
    Mtx mtx;
    Vec local;
    f32 dist;
    f32 factor;
    s32 vol = 127;

    if (lbl_1_bss_490 != NULL) {
        work = lbl_1_bss_490->data;
        camWork = lbl_1_bss_494->data;
        cam = &camWork->cam[fn_1_2924(mask)];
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

void fn_1_46AC(s32 effect, Vec *pos)
{
    fn_1_46E0(1, effect, pos);
}

/* Play an effect per camera in mask with both pan and volume from the position; returns the last handle. */
s32 fn_1_46E0(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_4448(bit, pos), fn_1_4228(bit, pos));
        }
    }
    return handle;
}

#pragma dont_inline on
void fn_1_4B80(s32 effect, Vec *pos)
{
    fn_1_4BB4(1, effect, pos);
}
#pragma dont_inline reset

/* Plays a sound effect once per camera in the mask, panned by the position's screen X. Returns the last handle. */
s32 fn_1_4BB4(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayPan(effect, fn_1_4228(bit, pos));
        }
    }
    return handle;
}

void fn_1_4DF4(s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_4E38(1, effect, pos, panOn, volOn);
}

/* Play an effect per camera in mask and queue it so the sound queue keeps updating its pan and volume. */
s32 fn_1_4E38(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_4228(bit, pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_4448(bit, pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_5380(bit, effect, handle, pos, panOn, volOn);
        }
    }
    return handle;
}

#pragma dont_inline on
void fn_1_5334(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_5380(1, effect, handle, pos, panOn, volOn);
}
#pragma dont_inline reset

void fn_1_5380(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    M772SNDWORK *work = lbl_1_bss_490->data;
    M772SND *snd = work->queue;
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

void fn_1_53F8(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_350[i] = -1;
        lbl_1_bss_210[i] = -1;
    }
}

/* Slot of a data number in the model cache (bss_350 keys, bss_210 values); claims a free slot, -1 when full. */
s32 fn_1_5450(s32 key)
{
    s32 i;
    s32 cur;

    if (key != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_350[i];
            if (key == cur) {
                return i;
            }
            if (cur == -1) {
                lbl_1_bss_350[i] = key;
                return i;
            }
        }
    }
    return -1;
}

/* Loads (or reuses) the model of a data number; models are cached by data number in bss_210. */
s32 fn_1_54D4(s32 dataNum)
{
    s32 slot;
    s32 model;

    slot = fn_1_5450(dataNum);
    if (slot >= 0) {
        model = lbl_1_bss_210[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_210[slot] = model;
            return model;
        }
        return Hu3DModelLink(model);
    }
    return -1;
}

/* Creates (or reuses) the joint motion of a data number for a model; cached in bss_210 like the models. */
s32 fn_1_55DC(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;

    slot = fn_1_5450(dataNum);
    if (slot >= 0) {
        motion = lbl_1_bss_210[slot];
        if (motion == -1) {
            motion = (s16)Hu3DJointMotion((s16)model, HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_210[slot] = motion;
            return motion;
        }
        return motion;
    }
    return -1;
}

#pragma dont_inline on
/* Interpolates angle a toward b by t along the shortest way, result in [0, 360). */
f32 fn_1_56EC(f32 a, f32 b, f32 t)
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
f32 fn_1_5808(f32 a, f32 b)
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
f32 fn_1_58BC(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}

/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */
f32 fn_1_5958(Vec *a, Vec *b)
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
f32 fn_1_5A54(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}

#pragma dont_inline on
void fn_1_5BC0(Vec *a, Vec *b, f32 t, Vec *out)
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
s32 fn_1_5C18(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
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
s32 fn_1_5F84(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest)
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
        fn_1_62B8(secondStart, &secondDirection, firstStart, 0, secondClosest, &ratio);
    } else if (secondLengthSquared < 0.010000001f) {
        *secondClosest = *secondStart;
        fn_1_62B8(firstStart, &firstDirection, secondStart, 0, firstClosest, &ratio);
    } else {
        PSVECSubtract(secondStart, firstStart, &offset);
        directionDot = -PSVECDotProduct(&firstDirection, &secondDirection);
        denominator = (firstLengthSquared * secondLengthSquared) - (directionDot * directionDot);
        if (fabs(denominator) < 0.10000000149011612) {
            fn_1_645C(firstStart, firstEnd, &firstDirection, secondStart, secondEnd, &secondDirection, firstClosest,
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
                fn_1_696C(firstStart, &firstDirection, secondStart, &secondDirection, firstRatio, secondRatio,
                    firstClosest, secondClosest);
            }
        }
    }
    return PSVECSquareDistance(firstClosest, secondClosest) < 0.010000001f;
}

/* Projects a point onto a segment (origin, direction), optionally clamping the fraction to 0..1. */
void fn_1_62B8(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio)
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

void fn_1_645C(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest)
{
    Vec secondEndProjection;
    M772PROJRATIOS ratios;
    f32 middleRatio;

    fn_1_62B8(firstStart, firstDirection, secondStart, 1, firstClosest, &ratios.start);
    fn_1_62B8(firstStart, firstDirection, secondEnd, 1, &secondEndProjection, &ratios.end);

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

        fn_1_62B8(secondStart, secondDirection, firstClosest, 1, secondClosest, &middleRatio);
    }
}

#define M772_CLAMP01(x) (0.0f > (1.0f < (x) ? 1.0f : (x)) ? 0.0f : (1.0f < (x) ? 1.0f : (x)))
/* Closest points of two segments when the unclamped solution leaves a segment: clamps the ratios one segment at a time. */
void fn_1_696C(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest)
{
    if ((firstRatio < 0.0f || firstRatio > 1.0f) && (secondRatio < 0.0f || secondRatio > 1.0f)) {
        firstRatio = M772_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_62B8(secondStart, secondDirection, firstClosest, 1, secondClosest, &secondRatio);
        if (secondRatio < 0.0f || secondRatio > 1.0f) {
            secondRatio = M772_CLAMP01(secondRatio);
            PSVECScale(secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            fn_1_62B8(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
            fn_1_62B8(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
        }
    } else if (firstRatio < 0.0f || firstRatio > 1.0f) {
        firstRatio = M772_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_62B8(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
    } else if (secondRatio < 0.0f || secondRatio > 1.0f) {
        secondRatio = M772_CLAMP01(secondRatio);
        PSVECScale(secondDirection, secondClosest, secondRatio);
        PSVECAdd(secondClosest, secondStart, secondClosest);
        fn_1_62B8(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
    }
}


/* Racer manager init: the tick object, then the racer objects. */
void fn_1_72B8(HUPROCESS *objman)
{
    OMOBJ *obj;
    s32 i;

    lbl_1_bss_4D8[0] = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_7428);
    fn_1_73D8(lbl_1_bss_4D8[0]);
    omMakeGroupEx(objman, 0, 1);
    for (i = 0; i < 1; i++) {
        obj = lbl_1_bss_4D4[i] = omAddObjEx(objman, 0xA, 1, 0xA, 0, fn_1_7600);
        obj->work[0] = i;
        obj->work[1] = i;
        obj->work[2] = i;
        fn_1_153C(i, i, GwPlayerConf[i].charNo);
    }
}

void fn_1_73B4(void)
{
    CharModelKill(-1);
}

void fn_1_73D8(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        lbl_1_bss_4AC[i] = NULL;
    }
    lbl_1_bss_4A8 = 0;
}

/* Racer manager: ticks the racer hit timers. */
void fn_1_7428(OMOBJ *obj)
{
    M772RACER *racer;
    s32 i;

    if (lbl_1_bss_4A8 == 0) {
        lbl_1_bss_4A8 = 1;
    }
    for (i = 0; i < 2; i++) {
        racer = lbl_1_bss_4AC[i];
        if (racer != NULL) {
            if (racer->timerA > 0) {
                racer->timerA--;
            }
            fn_1_997C(racer);
        }
    }
}

/* Registers a racer in the first free slot of bss_4AC and places it on its start position. */
void fn_1_74CC(M772RACER *racer)
{
    s32 i;
    s32 slot;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_4AC[i] == NULL) {
            lbl_1_bss_4AC[i] = racer;
            slot = racer->slot;
            racer->pos = lbl_1_data_1B0[slot];
            racer->pos.y += racer->body.radius;
            racer->body.lastPos = racer->pos;
            racer->pos.y -= 200.0;
            racer->vel.x = racer->vel.z = 0.0f;
            racer->vel.y = racer->params.climb;
            racer->rot.y = lbl_1_data_1C8[slot];
            fn_1_14AC(racer->racerNo, &racer->pos);
            return;
        }
    }
}

/* Racer object init: allocates the work, creates the character model and motions, fills the params and body. */
void fn_1_7600(OMOBJ *obj)
{
    M772RACER *racer;
    M772BODY *body;
    M772PARAMS *params;
    M772RACER *data;
    M772TUNE *tab;
    s32 i;
    s32 charNo;
    s32 j;
    s32 playerNo;
    s32 model;
    s32 idx;
    s32 slot;
    s32 mot;
    s32 racerNo;

    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M772RACER), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M772RACER));
    obj->stat |= 0x100;
    racer = data;
    data->playerNo = playerNo = obj->work[0];
    data->charNo = charNo = GwPlayerConf[playerNo].charNo;
    racerNo = racer->racerNo = obj->work[1]; // MATCH HACK
    racer->slot = slot = obj->work[2];
    racer->side = slot & 1;
    racer->active = 1;
    racer->camMask = 0xFFFF;
    racer->iscom = GwPlayerConf[playerNo].iscom;
    racer->dif = GwPlayerConf[playerNo].dif & 3;
    racer->comState = 0;
    *obj->mdlId = model = CharModelCreate(charNo, 2);
    Hu3DModelCameraSet(model, (u16)racer->camMask);
    Hu3DModelLayerSet(model, 3);
    Hu3DModelShadowSet(model);
    CharEffectLayerSet(6);
    for (i = 0; i < 10; i++) {
        mot = CharMotionCreate(charNo, lbl_1_data_110[i]);
        obj->mtnId[i] = mot;
    }
    CharMotionDataClose(charNo);
    racer->motion = -1;
    fn_1_87B8(obj, 0);
    params = &racer->params;
    *params = lbl_1_data_1FC;
    tab = lbl_1_data_244;
    params->height = CharModelHeightGet(charNo);
    for (; tab->charNo >= 0; tab++) {
        if ((u32)tab->charNo == (u32)charNo) {
            *(u32 *)&params->scale = tab->bits;
            break;
        }
    }
    body = &racer->body;
    body->active = 1;
    body->mask = 0x751;
    body->type = 0;
    body->id = playerNo;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_8620;
    body->hit = fn_1_95E4;
    body->pos = &racer->pos;
    body->lastPos = *body->pos;
    body->radius = params->radius;
    body->unk4C = 10.0f;
    body->height = -body->radius;
    body->unk54 = params->height * params->scale;
    body->unk58 = 1.0f;
    fn_1_11134(body);
    for (j = 0; j < 2; j++) {
        if (lbl_1_bss_4AC[j] == NULL) {
            lbl_1_bss_4AC[j] = racer;
            racer->pos = lbl_1_data_1B0[idx = racer->slot];
            racer->pos.y += racer->body.radius;
            racer->body.lastPos = racer->pos;
            racer->pos.y -= 200.0;
            racer->vel.x = racer->vel.z = 0.0f;
            racer->vel.y = racer->params.climb;
            racer->rot.y = lbl_1_data_1C8[idx];
            fn_1_14AC(racer->racerNo, &racer->pos);
            break;
        }
    }
    data->state = 0;
    data->flag260 = 1;
    obj->objFunc = fn_1_79D4;
}

/* Racer object func: runs the state handler, then movement and motion. */
void fn_1_79D4(OMOBJ *obj)
{
    M772RACER *racer;
    M772RACER *racer2;
    M772PARAMS *params;

    racer = obj->data;
    racer2 = racer;
    params = &racer2->params;
    fn_1_A25C(racer2);
    fn_1_86DC(racer2);
    racer2->motionEnd = fn_1_8944(obj);
    switch (racer->state) {
        case 0:
            if (fn_1_7B20(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 1:
            if (fn_1_7D8C(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 2:
            if (fn_1_81E8(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 3:
            if (fn_1_83A8(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
    }
    fn_1_8750(obj);
    PSVECAdd(&racer2->pos, &racer2->vel, &racer2->pos);
    fn_1_84C0(obj);
}

/* Racer state 0: start. Waits (steering to the start spot) until MgSeq reaches the MAIN mode. */
s32 fn_1_7B20(M772RACER *racer)
{
    M772PARAMS *params = &racer->params;
    s32 done = 0;
    Vec target;
    f32 dist;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->body.mask &= ~0x40;
            racer->body.mask |= 0x80;
        case 1:
            dist = fn_1_DA74(racer->racerNo, &racer->pos, 270.0f, 45.0f, 1500.0f, &target, NULL);
            if (dist > 1200.0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        case 2:
            racer->dir = 270.0f;
            racer->speed = 1.0f;
            dist = fn_1_DA74(racer->racerNo, &racer->pos, 270.0f, 45.0f, 1500.0f, &target, NULL);
            if (dist > 300.0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            racer->padBtn |= 0x100;
            racer->padDown |= 0x100;
            break;
        case 3:
            racer->dir = 270.0f;
            racer->speed = 0.7f;
            racer->padBtn |= 0x100;
            if (racer->unk1B0 != 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            racer->body.mask &= ~0x80;
            racer->body.mask |= 0x40;
        case 4:
            racer->step++;
            racer->timer = 0;
            fn_1_1230(1);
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
    fn_1_8FD0(racer);
    fn_1_8C10(racer);
    return done;
}

/* Racer state 1: the race. Reads the controller (or runs the COM) until the game ends. */
s32 fn_1_7D8C(M772RACER *racer)
{
    M772PARAMS *params = &racer->params;
    s32 done = 0;
    M772RACER *racer2;
    s32 pad;
    f32 sx;
    f32 sy;
    f32 ang;
    f32 rotMod;
    f32 rotMod2;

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
                fn_1_9A0C(racer);
            } else if (racer->active != 0) {
                racer2 = racer;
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
                rotMod = fmod(ang, 360.0);
                rotMod2 = rotMod;
                racer->dir = rotMod2;
            }
            break;
        case 2:
            if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                racer->vel.x *= 0.98;
                racer->vel.z *= 0.98;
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
    fn_1_89D0(racer);
    fn_1_8FD0(racer);
    fn_1_8C10(racer);
    return done;
}

/* Racer state 2: after the race. Steers like in the race, then resets to the finish positions. */
s32 fn_1_81E8(M772RACER *racer)
{
    M772PARAMS *params = &racer->params;
    s32 done = 0;
    s32 slot;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->timerA = 6000;
        case 1:
            fn_1_89D0(racer);
            fn_1_8FD0(racer);
            fn_1_8C10(racer);
            if (fn_1_1218(3) == 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            slot = racer->slot;
            racer->pos = lbl_1_data_1D0[slot];
            racer->pos.y += racer->body.radius;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_1E8[slot];
            racer->rot.x = racer->rot.z = 0.0f;
            racer->hitTimer = 0;
            racer->stunTimer = 0;
            racer->body.active = 0;
            fn_1_86F8(racer, params->motIdle, 1.0f);
            if (racer->active != 0) {
                M772RACER *unused = racer;
            }
        case 2:
            racer->hitTimer = 0;
            racer->stunTimer = 0;
            if (MgSeqModeGet() != 8) {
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

/* Racer state 3: win or lose motion by the race result, then done after 90 frames. */
s32 fn_1_83A8(M772RACER *racer)
{
    M772PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_1524(racer->racerNo) >= 0) {
                fn_1_86F8(racer, params->motWin, 1.0f);
            } else {
                fn_1_86F8(racer, params->motLose, 1.0f);
            }
            if (racer->active != 0) {
                M772RACER *p = racer;

                p->flag260 = 0;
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

/* Racer motion/attr update: ends the looping attr when the motion shift is over, pans the voice. */
void fn_1_84C0(OMOBJ *obj)
{
    M772RACER *racer = obj->data;
    M772RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    racer->unk258[1]++;
    if (racer2->attr & 0x40000001) {
        if ((s16)CharMotionShiftIDGet(racer->charNo) < 0) {
            CharModelAttrSet(racer->charNo, 0x40000001);
            racer2->attr &= ~0x40000001;
        }
    }
    if (racer2->unk1A8 != 0) {
        if (fn_1_8944(obj) != 0) {
            racer2->unk1A8 = 0;
        }
    }
    CharModelVoicePanSet(racer->charNo, fn_1_41FC(&racer2->pos));
}

void fn_1_85AC(OMOBJ *obj, s32 se)
{
    M772RACER *racer = obj->data;
    M772RACER *racer2 = racer;
    s32 handle;

    handle = CharFXPlayPan(racer->charNo, se, fn_1_41FC(&racer2->pos));
    fn_1_5334(se, handle, &racer2->pos, 1, 0);
}

/* Follow object update: sync the model to the racer, publish its progress and set the camera target. */
void fn_1_8620(OMOBJ *obj)
{
    M772RACER *racer = obj->data;
    M772RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    Vec pos;

    fn_1_A290(racer2, model);
    pos = racer2->pos;
    fn_1_14AC(racer2->racerNo, &pos);
    pos.y += 0.85 * racer2->params.height;
    racer2->camPos = pos;
}

#pragma dont_inline on
void fn_1_86DC(M772RACER *racer)
{
    racer->reqMotion = -1;
    racer->reqSpeed = 1.0f;
}
#pragma dont_inline reset

void fn_1_86F8(M772RACER *racer, s32 motion, f32 speed)
{
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}

void fn_1_8704(M772RACER *racer, s32 motion, f32 speed)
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

void fn_1_8750(OMOBJ *obj)
{
    M772RACER *racer = obj->data;
    M772RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_87B8(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}

/* Racer: starts motion number `motion` (from lbl_1_data_138), -1 clears it. */
void fn_1_87B8(OMOBJ *obj, s32 motion)
{
    M772RACER *racer = obj->data;
    M772RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        racer2->motion = -1;
    } else if (racer2->motion != motion && motion < 10) {
        if (racer2->motion < 0 || fn_1_1218(4) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_138[motion].speed;
        }
        racer2->motion = motion;
        racer2->animTimer = 0;
        mot = obj->mtnId[lbl_1_data_138[motion].index];
        if (mot == -1) {
            racer2->motion = -1;
        }
        attr = lbl_1_data_138[motion].attr;
        racer2->attr = attr;
        attr &= ~0x40000001;
        CharMotionShiftSet(racer->charNo, mot, 0.0f, shift, attr);
        CharMotionSpeedSet(racer->charNo, 1.0f);
        if (attr & 0x40000004) {
            Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
        }
    }
}

/* Racer: TRUE when the character motion has ended (or none is playing). */
s32 fn_1_8944(OMOBJ *obj)
{
    M772RACER *racer = obj->data;
    M772RACER *racer2 = racer;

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

/* Racer: while grabbed by a hazard (unk1E4) pulls the racer toward the grab point and picks the hang motion. */
void fn_1_89D0(M772RACER *racer)
{
    M772PARAMS *params = &racer->params;
    f32 speed = racer->speed;
    f32 t;
    s32 mot;
    s32 mot2;

    if (racer->unk1E4 != 0) {
        if (speed >= 0.1 && racer->timerA == 0) {
            t = 0.4 * (speed * params->unk8f);
            racer->vel.y = t * -cos((M_PI * racer->dir) / 180.0);
            racer->vel.x = racer->vel.z = 0.0f;
            t = (racer->vel.y >= 0.0) ? 1.0 : -1.0;
            mot = params->motGrabMove;
            racer->reqMotion = mot;
            racer->reqSpeed = t;
        } else {
            mot2 = params->motGrabIdle;
            racer->reqMotion = mot2;
            racer->reqSpeed = 1.0f;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
        }
        racer->pos.x += 0.2 * (racer->hitA.x - racer->pos.x);
        t = racer->hitA.y - (params->height - racer->body.radius);
        if (racer->pos.y > t) {
            racer->pos.y = t;
        }
        t = (racer->pos.x < 0.0) ? 150.0 : 210.0;
        racer->rot.y = fn_1_56EC(racer->rot.y, t, 0.2f);
    }
}

/* Racer movement helper: hit reaction (stun), idle/walk/run motion choice, velocity from the pad direction and footsteps. */
void fn_1_8C10(M772RACER *racer)
{
    M772PARAMS *params = &racer->params;
    f32 speed = racer->speed;
    f32 walkSpeed;
    f32 runSpeed;
    s32 motIdle;
    s32 motWalk;
    s32 motRun;
    s32 wasHit;
    s32 fast;
    f64 thr;
    f32 vel;
    s32 se;
    s32 mot;

    if (racer->hitTimer > 0) {
        racer->vel.x *= 0.8;
        racer->vel.z = 0.0f;
        if (racer->unk1B0 == 0) {
            racer->unk1A8 = 0;
            mot = params->motHit;
            racer->reqMotion = mot;
            racer->reqSpeed = 1.0f;
            if (racer->active == 0 && racer->unk1BC == 0) {
                fn_1_4B80(0x36F, &racer->pos);
                fn_1_EF74(racer->racerNo);
                racer->unk1BC = 1;
            }
        }
        return;
    } else if (racer->unk1E4 == 0) {
        if (racer->unk1B0 != 0) {
            if (speed > 0.05f && racer->unk1AC == 0) {
                racer->rot.y = fn_1_56EC(racer->rot.y, racer->dir, 0.5f);
            }
            return;
        }
        walkSpeed = params->walkSpeed;
        runSpeed = params->runSpeed;
        motIdle = params->motIdle;
        motWalk = params->motWalk;
        motRun = params->motRun;
        if (motWalk == -1) {
            if (motRun == -1) {
                motRun = motIdle;
                motWalk = motRun;
            } else {
                motWalk = motRun;
            }
        } else if (motRun == -1) {
            motRun = motWalk;
        }
        wasHit = racer->unk1A8;
        if (racer->motion == params->motSkip) {
            wasHit = 0;
        }
        if (speed >= 0.1 && racer->timerA == 0) {
            racer->unk1A8 = 0;
            vel = speed * params->unk8f;
            racer->vel.x = vel * sin((M_PI * racer->dir) / 180.0);
            if (racer->unk1AC == 0) {
                racer->rot.y = fn_1_56EC(racer->rot.y, racer->dir, 0.5f);
            }
            fast = 0;
            if (wasHit == 0) {
                if (racer->motion == motRun) {
                    thr = 0.45;
                } else {
                    thr = 0.5;
                }
                if (speed < thr) {
                    racer->reqMotion = motWalk;
                    racer->reqSpeed = speed * walkSpeed;
                } else {
                    racer->reqMotion = motRun;
                    racer->reqSpeed = speed * runSpeed;
                    fast = 1;
                }
            }
            if (racer->active == 0) {
                racer->stepDist += PSVECMag(&racer->vel);
                vel = 180.0f;
                if (racer->stepDist > vel) {
                    racer->stepDist -= vel;
                    if (racer->stepDist > vel) {
                        racer->stepDist = vel;
                    }
                    se = (fast == 0) ? 0x32B : 0x32C;
                    fn_1_4B80(se, &racer->pos);
                }
            }
        } else {
            if (wasHit == 0) {
                racer->reqMotion = motIdle;
                racer->reqSpeed = 1.0f;
            }
            racer->vel.x = racer->vel.z = 0.0f;
        }
        if (fn_1_A214(racer) != 0) {
            racer->vel.x *= 0.3;
            racer->vel.y += 2.5 * params->climb;
        }
    }
}

/* Racer movement: ground and jump physics. Turns the pad direction and speed into x velocity, starts jumps
 * (pad button 0x100), applies the variable height jump, snaps to the floor (y = -750 + radius) and lands. */
void fn_1_8FD0(M772RACER *racer)
{
    M772PARAMS *params = &racer->params;
    void *ground = ((M772BODYEXT *)racer)->hitObj;
    s32 jump = 0;
    s32 blocked = 0;
    s32 motJump;
    s32 motGround;
    s32 motSkip;
    f32 spd;
    f32 ang;
    f32 speed;
    f32 sx;
    f32 cz;
    Vec p;

    if (racer->timerA > 0) {
        blocked = 1;
    }
    spd = 0.7 * (racer->speed * params->unk8f);
    ang = racer->dir;
    if (racer->unk1B0 == 0) {
        if (blocked == 0) {
            if (racer->unk1C8 == 0 && racer->finished == 0 && fn_1_A214(racer) == 0 && racer->hitTimer == 0
                && (racer->padDown & 0x100) != 0) {
                jump = 1;
            }
            if (racer->hitTimer > 0 && racer->vel.y > 0.2 * params->unkC) {
                jump = 1;
            }
            if (jump != 0) {
                if (racer->hitTimer == 0) {
                    if (spd < 0.2) {
                        ang = racer->rot.y;
                    }
                    racer->vel.x = spd * sin(M_PI * ang / 180.0);
                    racer->vel.y = params->unkC;
                    motJump = params->unk28;
                    racer->reqMotion = motJump;
                    racer->reqSpeed = 1.0f;
                    if (racer->active == 0) {
                        fn_1_4B80(0x36C, &racer->pos);
                    }
                }
                racer->unk1B0 = 1;
                if (racer->unk1E4 != 0) {
                    racer->unk1E4 = 0;
                    racer->timerC = 0x2D;
                }
            }
        }
        if (racer->unk1B0 == 0 && racer->unk1E4 == 0) {
            racer->vel.y = -fabs(racer->vel.x);
            if (racer->pos.y <= -750.0 + racer->body.radius) {
                racer->pos.y = -750.0 + racer->body.radius;
            } else if (MgSeqModeGet() != 2 && ground == NULL) {
                racer->vel.y = 5.0 * params->climb;
                racer->unk1B0 = 1;
                motGround = params->unk28;
                racer->reqMotion = motGround;
                racer->reqSpeed = 1.0f;
            }
        }
    } else {
        if (racer->hitTimer > 0) {
            racer->hitTimer++;
            blocked = 1;
        }
        if (blocked != 0) {
            if (racer->pos.y > -750.0 + racer->body.radius) {
                racer->vel.y += params->climb;
                racer->vel.x *= 0.98;
                racer->vel.z *= 0.98;
            }
        } else {
            if (spd < 0.2) {
                ang = racer->rot.y;
            }
            sx = spd * sin(M_PI * ang / 180.0);
            cz = spd * cos(M_PI * ang / 180.0);
            speed = racer->speed;
            racer->vel.x = racer->vel.x + speed * (sx - racer->vel.x);
            racer->vel.x *= 0.98;
            if (racer->pos.y > -750.0) {
                if (racer->vel.y >= 0.0) {
                    if ((racer->padBtn & 0x100) != 0) {
                        racer->vel.y += 0.55 * params->climb;
                    } else {
                        racer->vel.y += 3.0 * params->climb;
                    }
                } else {
                    racer->vel.y += params->climb;
                }
            }
        }
        if (racer->vel.y < 0.0f) {
            if (racer->pos.y <= -750.0 + racer->body.radius || ground != NULL) {
                if (racer->pos.y < -750.0 + racer->body.radius) {
                    racer->pos.y = -750.0 + racer->body.radius;
                }
                if (racer->hitTimer == 0) {
                    racer->vel.x = 0.0f;
                }
                racer->vel.y = params->climb;
                racer->vel.z = 0.0f;
                racer->unk1B0 = 0;
                motSkip = params->motSkip;
                racer->reqMotion = motSkip;
                racer->reqSpeed = 1.0f;
                racer->unk1A8 = 1;
                if (racer->active == 0) {
                    p = racer->pos;
                    p.y += 5.0 + racer->body.height;
                    fn_1_EA10(&p, 75.0f, 20);
                }
            }
        }
    }
}

/* Racer hit callback: wall push (type 2, finish check), stun and knock back by a hitting body (mask 0x600), hazard capture (kind 0xC). */
s32 fn_1_95E4(M772BODY *self, M772BODY *other)
{
    OMOBJ *obj = self->obj;
    M772RACER *racer0 = obj->data;
    M772RACER *racer = racer0;
    M772BODY *hazard;
    M772PATH *path;
    f32 wallX;
    f32 wallY;
    f32 top;
    s32 noKnock;
    M772RACER *racer2;
    Vec v;

    if ((u32)other->type == 2) {
        wallX = ((M772PATH *)other)->seg->pos.x;
        wallY = ((M772PATH *)other)->seg->pos.y;
        top = 5.0 + (racer->pos.y - self->radius);
        racer->unk1C8 = 1;
        if (top >= wallY) {
            if (racer->vel.x < 0.0) {
                racer->vel.x = 0.0f;
            }
            racer->vel.y = racer->params.climb;
            if (racer->pos.x < wallX) {
                racer->pos.x += 3.0;
            }
            if (racer->finished == 0 && racer->pos.x >= wallX) {
                racer->finished = 1;
                fn_1_1490(racer->racerNo);
            }
        } else {
            if (racer->vel.x > 0.0) {
                racer->vel.x = 0.0f;
            }
            racer->pos.x -= 2.0;
        }
    }
    if ((u32)other->type == 3) {
        racer->unk1C0 = 1;
    }
    if (other->mask & 0x600) {
        if (racer->hitTimer == 0) {
            noKnock = 0;
            if (other->kind == 0) {
                v.x = racer->pos.x - other->pos->x;
                v.y = 50.0 + (racer->pos.y - other->pos->y);
                v.z = 0.0f;
                if (v.x != 0.0 || v.y != 0.0) {
                    PSVECNormalize(&v, &v);
                    if (racer->unk1B0 != 0 && v.y > 0.5) {
                        noKnock = 1;
                    }
                    PSVECScale(&v, &v, 25.0f);
                    fn_1_5BC0(&racer->vel, &v, 0.75f, &racer->vel);
                }
            }
            if (noKnock == 0) {
                ((M772RACER *)self)->unk60 = 1;
                if (racer->stunTimer == 0) {
                    racer->hitTimer = 0x3C;
                    racer->unk1BC = 0;
                    racer->unk1E4 = 0;
                }
                if (racer->active != 0) {
                    racer2 = racer;
                    omVibrate(racer2->playerNo, 0x14, 4, 4);
                }
            }
        } else {
            ((M772RACER *)self)->unk60 = 1;
        }
        fn_1_4B80(0x745, &racer->pos);
    }
    if (racer->timerC == 0 && racer->hitTimer == 0 && other->kind == 0xC) {
        hazard = other;
        racer->unk1E4 = 1;
        racer->hitA = *(Vec *)hazard->vel;
        racer->hitB = *(Vec *)((u8 *)hazard->vel + 0xC);
        racer->unk1B0 = 0;
    }
    return 1;
}

/* Racer: per frame countdown of the stun timers; clears the transient input state. */
void fn_1_997C(M772RACER *racer)
{
    if (racer->stunTimer > 0) {
        if (--racer->stunTimer == 0) {
            racer->body.mask |= 0x600;
        }
    }
    if (racer->hitTimer > 0) {
        if (--racer->hitTimer == 0) {
            racer->stunTimer = 0x3C;
        }
    }
    if (racer->timerC > 0) {
        racer->timerC--;
    }
    racer->unk1E4 = 0;
    racer->unk1C8 = 0;
    racer->unk1C0 = 0;
    racer->unk60 = 0;
}

static const Vec lbl_1_rodata_374[4] = {
    { -580.0f, 300.0f, 0.0f }, { 580.0f, 1100.0f, 0.0f }, { -580.0f, 1893.0f, 0.0f }, { 450.0f, 2500.0f, 0.0f },
};

/* COM controller: picks the heading and button presses a COM racer would give. State 0/1 pick random trigger
 * distances scaled by the level (table lbl_1_data_284), 2 walks toward the waypoint and jumps for obstacles,
 * 3 is the jump in the air, 4 is the hazard grab. */
void fn_1_9A0C(M772RACER *racer)
{
    f32 *level = (f32 *)lbl_1_data_284[racer->dif];
    f32 facing;
    f32 dist;
    f32 delta;
    Vec obstacle;

    facing = (sin(M_PI * racer->rot.y / 180.0) < 0.0) ? 270.0 : 90.0;
    dist = fn_1_DA74(racer->racerNo, &racer->pos, facing, 45.0f, 1200.0f, &obstacle, NULL);
    switch (racer->comState) {
    case 0:
        racer->comState++;
        racer->wantDir = racer->comDir = 270.0f;
        racer->wantSpeed = racer->comSpeed = 0.0f;
    case 1:
        racer->comState++;
        delta = 150.0f;
        racer->jumpDist = 200.0 * level[0] + delta * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
        delta = 100.0f;
        racer->stopDist = 150.0 * level[0] + delta * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
        delta = 150.0 * level[0];
        racer->climbMargin = 400.0 - delta * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
        delta = 150.0f;
        racer->grabDist = 300.0 * level[0] + delta * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
    case 2:
        if (racer->unk1E4 != 0) {
            racer->comState = 4;
            break;
        }
        if (racer->unk1B0 != 0) {
            racer->padBtn |= 0x100;
            racer->comState = 3;
            break;
        }
        if (racer->unk1C0 == 0) {
            racer->padDown |= 0x100;
            racer->padBtn |= 0x100;
        }
        if (dist < racer->jumpDist) {
            racer->padDown |= 0x100;
            racer->padBtn |= 0x100;
        }
        fn_1_A134(racer, &racer->waypoint);
        delta = racer->waypoint.x - racer->pos.x;
        racer->wantDir = (delta < 0.0) ? 270.0 : 90.0;
        racer->wantSpeed = 1.0f;
        if (racer->pos.x > 0.0 && racer->pos.y > 1900.0) {
            racer->stopDist = 300.0f;
        }
        if (fabsf(delta) < racer->stopDist) {
            racer->padDown |= 0x100;
            racer->padBtn |= 0x100;
        }
        break;
    case 3:
        if (racer->unk1B0 == 0) {
            racer->comState = 1;
            break;
        }
        delta = racer->waypoint.x - racer->pos.x;
        racer->wantSpeed = fabsf(delta) / 150.0;
        if (racer->wantSpeed < 0.5) {
            racer->wantSpeed = 0.5f;
        }
        if (racer->wantSpeed > 1.0) {
            racer->wantSpeed = 1.0f;
        }
        racer->padBtn |= 0x100;
        break;
    case 4:
        if (racer->unk1E4 == 0) {
            racer->padBtn |= 0x100;
            racer->comState = 1;
            break;
        }
        delta = racer->hitB.y + racer->climbMargin;
        if (racer->pos.y < delta) {
            racer->wantDir = 180.0f;
            racer->wantSpeed = 1.0f;
            break;
        }
        if (racer->pos.x < 0.0) {
            racer->wantDir = 90.0f;
            facing = 100.0f;
        } else {
            racer->wantDir = 270.0f;
            facing = 260.0f;
        }
        dist = fn_1_DA74(racer->racerNo, &racer->pos, facing, 30.0f, 800.0f, &obstacle, NULL);
        if (dist > racer->grabDist) {
            racer->wantSpeed = 1.0f;
            racer->padDown |= 0x100;
            racer->padBtn |= 0x100;
            fn_1_A134(racer, &racer->waypoint);
        } else {
            racer->wantSpeed = 0.0f;
        }
        break;
    }
    racer->comDir = fn_1_56EC(racer->comDir, racer->wantDir, 0.4 * level[1]);
    racer->comSpeed = racer->comSpeed + level[1] * (0.4 * (racer->wantSpeed - racer->comSpeed));
    racer->dir = racer->comDir;
    racer->speed = racer->comSpeed;
}

/* COM controller helper: picks the waypoint for the racer's height; past the last one it aims at the first point of body (2, 0). */
s32 fn_1_A134(M772RACER *racer, Vec *out) // MATCH HACK
{
    const Vec *t = lbl_1_rodata_374;
    M772PATH *path;
    s32 i;

    for (i = 0; i < 3; i++, t++) {
        if (racer->pos.y < t->y) {
            break;
        }
    }
    *out = *t;
    if (i == 3) {
        path = (M772PATH *)fn_1_112F8(2, 0);
        if (path != NULL) {
            out->x = 100.0 + path->seg->pos.x;
            out->y = 100.0 + path->seg->pos.y;
        }
    }
}

s32 fn_1_A214(M772RACER *racer)
{
    if (racer->pos.y < 2200.0) {
        return 0;
    }
    if (racer->pos.x < 0.0) {
        return 0;
    }
    return 1;
}

#pragma dont_inline on
void fn_1_A25C(M772RACER *racer)
{
    racer->padDown = 0;
    racer->padBtn = 0;
    racer->dir = 0.0f;
    racer->speed = 0.0f;
}
#pragma dont_inline reset

/* Racer model sync: pos/rot to the Hu3D model, shadow on/off, blink while stunned. */
void fn_1_A290(M772RACER *racer, s32 model)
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
    fn_1_B28(racer->camMask, racer->pos.x, racer->pos.y, racer->pos.z, 300.0f);
    if (fn_1_1324(racer->camMask, &racer->pos, 300.0f, 300.0f, 200.0f) != 0) {
        Hu3DModelShadowDispOn(model);
    } else {
        Hu3DModelShadowDispOff(model);
    }
    if ((racer->stunTimer & 1) == 0) {
        Hu3DModelAttrReset(model, 1);
    } else {
        Hu3DModelAttrSet(model, 1);
    }
    racer->animTimer++;
}

M772RACER *fn_1_A42C(u32 racerNo)
{
    M772RACER *racer;
    s32 i;

    for (i = 0; i < 2; i++) {
        racer = lbl_1_bss_4AC[i];
        if (racer != NULL && racer->racerNo == racerNo) {
            return racer;
        }
    }
    return NULL;
}

/* Racer lookup by racerNo: its finished flag. */
s32 fn_1_A494(u32 racerNo)
{
    M772RACER *racer = fn_1_A42C(racerNo);

    return racer->finished;
}

/* Racer lookup by racerNo: its grabbed flag. */
s32 fn_1_A514(u32 racerNo)
{
    M772RACER *racer = fn_1_A42C(racerNo);

    return racer->unk1E4;
}

/* 1 if the racer is in its hit state (hitTimer running). */
s32 fn_1_A594(u32 racerNo)
{
    M772RACER *racer = fn_1_A42C(racerNo);
    s32 ret = 0;

    if (racer != NULL && racer->hitTimer != 0) {
        ret = 1;
    }
    return ret;
}

/* Copies the racer's effect anchor (camPos) to out. */
void fn_1_A634(u32 racerNo, Vec *out)
{
    M772RACER *racer = fn_1_A42C(racerNo);

    if (racer != NULL) {
        *out = racer->camPos;
    }
}

/* Scene objects manager init: clears the list, creates the manager object, then every desc. */
void fn_1_A6D4(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M772DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_1930;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_A7C0);
    lbl_1_bss_1B30[0] = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_3A0; desc->count != -1; desc++) {
        fn_1_A800(objman, desc);
    }
}

void fn_1_A7BC(void)
{
    return;
}

void fn_1_A7C0(OMOBJ *obj)
{
    s32 *work = obj->data;

    *work = 0;
    obj->objFunc = fn_1_A7EC;
}

void fn_1_A7EC(OMOBJ *obj)
{
    s32 *work = obj->data;
}

/* Creates the objects of one scene description: model, layer, motions and shadow. */
#pragma dont_inline on
void fn_1_A800(HUPROCESS *objman, M772DESC *desc)
{
    OMOBJ *obj;
    M772MOT *mot;
    s32 model;
    M772SCENE *work;
    M772SCENE *work2;
    s32 dataNum;
    s32 i;
    s32 j;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 0xC, 0, desc->func);
        fn_1_AA58(obj);
        work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M772SCENE), HU_MEMNUM_OVL);
        obj->data = work;
        memset(work, 0, sizeof(M772SCENE));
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
                model = fn_1_54D4(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 12;) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = fn_1_55DC(model, dataNum);
                }
                j++;
                mot++;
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

void fn_1_AA58(OMOBJ *obj)
{
    s32 i;
    OMOBJ **p;

    p = lbl_1_bss_1930;
    for (i = 0; i < 0x80; i++, p++) {
        if (*p == NULL) {
            *p = obj;
            break;
        }
    }
}

/* Find the scene object with the given kind and index. */
OMOBJ *fn_1_AAAC(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **p;
    M772SCENE *work;
    s32 i;

    p = lbl_1_bss_1930;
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

/* Scene object: starts motion number `motion` (shifted from the current one unless it is the first). */
void fn_1_AB34(OMOBJ *obj, s32 motion)
{
    M772SCENE *scene = obj->data;
    M772SCENE *scene2 = scene;
    s32 model;
    s32 mot;
    M772MOT *m;
    u32 attr;

    if (motion == -1) {
        scene2->motion = -1;
    } else if (scene2->motion != motion && motion < 0xC) {
        mot = obj->mtnId[motion];
        scene->timer = 0;
        scene2->motionTime = 0;
        if (mot == -1) {
            scene2->motion = -1;
        } else {
            model = *obj->mdlId;
            m = &scene->desc->motions[motion];
            attr = m->attr;
            scene2->attr = attr;
            if (scene2->motion < 0 || 0.0 == m->speed || fn_1_1218(4) != 0) {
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

/* Scene object: 1 when its motion is finished (or it has none). */
s32 fn_1_AC9C(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *scene2 = scene;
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

/* Scene object motion state update. */
void fn_1_AD30(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    if (scene2->attr & 0x40000001) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            Hu3DModelAttrSet(model, 0x40000001);
            scene2->attr &= ~0x40000001;
        }
    }
    if (scene2->motionBusy != 0) {
        if (fn_1_AC9C(obj) != 0) {
            scene2->motionBusy = 0;
        }
    }
}

void fn_1_AE30(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *pos = scene;
    s32 model = *obj->mdlId;

    Hu3DModelPosSetV(model, &pos->pos);
    Hu3DModelRotSetV(model, &pos->rot);
    scene->timer++;
}

/* Reads the position and rotation of a named object in a model (either output may be NULL). */
void fn_1_AEA4(s32 model, char *name, Vec *pos, Vec *rot)
{
    M772HSFOBJ *hobj = (M772HSFOBJ *)Hu3DModelObjPtrGet(model, name);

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

void fn_1_AF50(OMOBJ *obj)
{
    return;
}

/* Scene object init (kind 0): light info for lamp 0, shadow map reset for lamp 1, then AFD8. */
void fn_1_AF54(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *unused = scene;
    s32 model = *obj->mdlId;

    if (scene->index == 0) {
        fn_1_17F8(model, NULL, 1);
    }
    if (scene->index == 1) {
        Hu3DModelShadowMapReset(model);
    }
    obj->objFunc = fn_1_AFD8;
}

void fn_1_AFD8(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *unused = scene;
    s32 model = *obj->mdlId;

    if (scene->index == 1 && fn_1_1218(3) != 0) {
        Hu3DModelShadowMapSet((s16)model);
    }
}

/* Scene object init: registers the wall (path) bodies of the course in the static slots. */
void fn_1_B044(OMOBJ *obj)
{
    M772WALLSLOT *slot = lbl_1_bss_BD8;
    s32 i;

    memset(slot, 0, sizeof(lbl_1_bss_BD8));
    for (i = 0; i < 1; i++) {
        slot->tpl = lbl_1_rodata_3D0;
        slot->tpl.obj = obj;
        slot->tpl.id += i;
        slot->tpl.path = lbl_1_data_7A4[i];
        fn_1_111AC((M772BODY *)slot++);
    }
    for (i = 0; i < 4; i++) {
        slot->tpl = lbl_1_rodata_434;
        slot->tpl.obj = obj;
        slot->tpl.id += i;
        slot->tpl.path = lbl_1_data_B1C[i];
        fn_1_111AC((M772BODY *)slot++);
    }
    for (i = 0; i < 8; i++) {
        slot->tpl = lbl_1_rodata_498;
        slot->tpl.obj = obj;
        slot->tpl.id += i + 4;
        slot->tpl.path = lbl_1_data_1040[i];
        fn_1_111AC((M772BODY *)slot++);
    }
    for (i = 0; i < 1; i++) {
        slot->tpl = lbl_1_rodata_4FC;
        slot->tpl.obj = obj;
        slot->tpl.id += i + 0xC;
        slot->tpl.path = lbl_1_data_10FC[i];
        fn_1_111AC((M772BODY *)slot++);
    }
    obj->objFunc = fn_1_B298;
}

void fn_1_B298(OMOBJ *obj)
{
    return;
}

void fn_1_B29C(OMOBJ *obj)
{
    M772SCENE *scene = *(M772SCENE **)((u8 *)obj + 0x5C);
    s32 model = *(*(s16 **)((u8 *)obj + 0x40));

    if (scene->index != 4) {
        scene->shadowOn = 0;
    } else {
        scene->shadowOn = 1;
        Hu3DModelShadowMapSet((s16)model);
    }
    *(void (**)(OMOBJ *))((u8 *)obj + 0x14) = fn_1_B314;
}

#pragma dont_inline on
/* Scene object update (kinds 1 and 2, indices 0..3): finds its wall body, then switches the shadow map on when the
 * racer's progress is on the near side of the wall's first-to-last segment and not too far below the wall top. */
void fn_1_B314(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772PATH *path;
    M772PATHSEG *seg;
    s32 model;
    s32 idx;
    s32 shadow;
    s32 ax;
    s32 ay;
    s32 i;
    f32 *mid;
    f32 *prog;
    f32 top;
    f32 dx;
    f32 dy;
    f32 side;
    f64 margin;
    Vec pos;

    if (scene->index == 4) {
        return;
    }
    if (scene->lanes == NULL) {
        scene->lanes = fn_1_112F8(3, scene->index);
    }
    if (scene->lanes == NULL) {
        return;
    }
    path = scene->lanes;
    if (path->ready == 0) {
        return;
    }
    model = *obj->mdlId;
    idx = scene->desc->kind - 1;
    shadow = 0;
    ax = 0;
    ay = 1;
    top = -10000.0f;
    seg = path->seg;
    fn_1_14D8(idx, &pos);
    prog = (f32 *)&pos;
    for (i = 0; i < path->count;) {
        if (top < seg->pos.y) {
            top = seg->pos.y;
        }
        mid = (f32 *)&seg->mid;
        dx = prog[ax] - mid[ax];
        dy = prog[ay] - mid[ay];
        side = dx * seg->cosA - dy * seg->sinA;
        if (side >= 0.0) {
            shadow = 1;
        }
        i++;
        seg++;
    }
    if (fn_1_A514(idx) != 0) {
        margin = 800.0;
    } else {
        margin = 600.0;
    }
    top = top + margin;
    if (pos.y > top) {
        shadow = 0;
    }
    if (scene->index == 3 && fn_1_A494(idx) != 0) {
        shadow = 0;
    }
    if (scene->shadowOn != shadow) {
        scene->shadowOn = shadow;
        if (shadow != 0) {
            Hu3DModelShadowMapSet(model);
        } else {
            Hu3DModelShadowMapReset(model);
        }
    }
}
#pragma dont_inline reset

/* Scene object init: registers the six polyline (static) bodies. */
void fn_1_B53C(OMOBJ *obj)
{
    M772POLYSLOT *slot = lbl_1_bss_620;
    s32 i;

    memset(slot, 0, sizeof(lbl_1_bss_620));
    for (i = 0; i < 6; i++) {
        slot->tpl = lbl_1_rodata_578;
        if (i < 3) {
            slot->tpl.mask |= 1;
        } else {
            slot->tpl.mask |= 2;
        }
        slot->tpl.obj = obj;
        slot->tpl.id += i;
        slot->tpl.points = lbl_1_data_1190[i];
        fn_1_111AC((M772BODY *)slot++);
    }
    obj->objFunc = fn_1_B630;
}

void fn_1_B630(OMOBJ *obj)
{
    return;
}

#pragma dont_inline on
/* Scene object init: creates the 0x3C small models of the dust puffs along the track. */
void fn_1_B634(OMOBJ *obj)
{
    M772DUST *dust;
    s32 i;
    M772SCENE *scene;
    s32 size;

    scene = obj->data;
    size = 0x3C * sizeof(M772DUST);
    dust = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->lanes = dust;
    memset(dust, 0, size);
    for (i = 0; i < 0x3C;) {
        s32 model;

        dust->model = model = fn_1_54D4(0x96001B);
        Hu3DModelLayerSet(model, 7);
        Hu3DModelAttrSet(model, 1);
        i++;
        dust++;
    }
    obj->objFunc = fn_1_B75C;
}
#pragma dont_inline reset

void fn_1_B6E4(OMOBJ *obj, Vec *pos)
{
    M772SCENE *scene = obj->data;
    M772DUST *dust = (M772DUST *)scene->lanes;
    s32 i;

    for (i = 0; i < 0x3C;) {
        if (dust->active == 0) {
            dust->active++;
            dust->pos = *pos;
            break;
        }
        i++;
        dust++;
    }
}

/* Effect object update: spawns puffs along the racer track and animates them. */
void fn_1_B75C(OMOBJ *obj)
{
    M772SCENE *scene;
    M772DUST *dust;
    Vec pos;
    Vec spawn;
    s32 i;

    scene = obj->data;
    fn_1_14D8(0, &pos);
    switch (scene->state) {
        case 0:
        {
            M772DUST *d;
            s32 j;
            s32 k;

            scene->state++;
            scene->wait = 30.0 + (s32)(30.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            for (j = 0; j < 20; j++) {
                spawn.x = 800.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                spawn.y = 2650.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                spawn.z = 300.0f;
                {
                    M772SCENE *s2 = obj->data;

                    d = (M772DUST *)s2->lanes;
                }
                for (k = 0; k < 0x3C; k++, d++) {
                    if (d->active == 0) {
                        d->active++;
                        d->pos = spawn;
                        break;
                    }
                }
            }
        }
        case 1:
            if (fn_1_1218(3) != 0) {
                scene->state++;
                for (i = 0, dust = (M772DUST *)scene->lanes; i < 0x3C; i++, dust++) {
                    dust->active = 0;
                    dust->flag = 0;
                    Hu3DModelAttrSet((s16)dust->model, 1);
                }
            } else {
                if (--scene->wait > 0) {
                    break;
                }
                {
                    M772DUST *d;
                    s32 m;

                    spawn.x = 800.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                    spawn.y = 1500.0 + pos.y;
                    spawn.z = 300.0f;
                    {
                        M772SCENE *s3 = obj->data;

                        d = (M772DUST *)s3->lanes;
                    }
                    for (m = 0; m < 0x3C; m++, d++) {
                        if (d->active == 0) {
                            d->active++;
                            d->pos = spawn;
                            break;
                        }
                    }
                }
                scene->wait = 30.0 + (s32)(30.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            }
            break;
    }
    for (i = 0, dust = (M772DUST *)scene->lanes; i < 0x3C; i++, dust++) {
        f32 limit;

        switch (dust->active) {
            case 0:
                break;
            case 1:
            {
                Vec *vel;

                dust->active++;
                dust->unk4 = 0;
                dust->rot.x = 360.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                dust->rot.y = 360.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                dust->rot.z = 360.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                vel = &dust->vel;
                vel->x = vel->z = 0.0f;
                vel->y = -2.5f;
                dust->flag = 1;
                Hu3DModelAttrReset((s16)dust->model, 1);
            }
            case 2:
                dust->rot.x += 3.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                dust->rot.y += 3.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                dust->rot.z += 3.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                dust->vel.x += 0.03 * sin(3.141592653589793 * dust->rot.x / 180.0);
                dust->vel.y += 0.2 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                limit = -0.8333333f;
                if (dust->vel.y > limit) {
                    dust->vel.y = limit;
                }
                if (!(dust->pos.y > -500.0)) {
                    dust->active = 0;
                    dust->flag = 0;
                    Hu3DModelAttrSet((s16)dust->model, 1);
                }
                break;
        }
        if (dust->flag != 0) {
            PSVECAdd(&dust->pos, &dust->vel, &dust->pos);
            Hu3DModelPosSetV((s16)dust->model, &dust->pos);
            Hu3DModelRotSetV((s16)dust->model, &dust->rot);
        }
    }
}

/* Scene object init (kind 6, the obstacle spawner): clears the two pools, then runs BFEC. */
void fn_1_BF54(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 0x14; j++) {
            lbl_1_bss_580[i][j] = 0;
            lbl_1_bss_4E0[i][j] = NULL;
        }
    }
    obj->objFunc = fn_1_BFEC;
}

/* Spawner update. States: 0 init, 1 initial spawn along the lines of the table, 2 timed spawn, 3 stop. */
void fn_1_BFEC(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SPAWN *tab = lbl_1_data_11C0;
    s32 kinds = 3;
    s32 i;
    s32 j;
    s32 k;
    u32 bit;
    f32 phase;
    f32 jitter;
    f32 step;
    Vec pos;

    switch (scene->state) {
        case 0:
            scene->state++;
            scene->spawnIdx = 0;
            scene->period = 48.0f;
            scene->sfx = -1;
        case 1:
            for (i = 0; i < kinds; i++, tab++) {
                if (tab->count > 0) {
                    for (j = 0, bit = 1; j < 2; j++, bit <<= 1) {
                        if ((bit & tab->mask) != 0) {
                            phase = 0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF);
                            step = 1.0 / tab->count;
                            jitter = 0.15 * step;
                            for (k = 0; k < tab->count; k++) {
                                fn_1_5BC0(&tab->a, &tab->b, phase, &pos);
                                pos.z = lbl_1_data_11A8[j].z;
                                fn_1_C484(obj, j, &pos, tab->speed);
                                phase += step + jitter * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                                phase = fmodf(phase, 1.0f);
                                if (phase < 0.0) {
                                    phase += 1.0;
                                }
                            }
                        }
                    }
                }
            }
            scene->state++;
            scene->wait = 24.0 + (s32)(24.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            scene->sfx = HuAudFXPlay(0x742);
        case 2:
            if (MgSeqModeGet() == 6) {
                scene->state++;
                break;
            }
            if (--scene->wait > 0) {
                break;
            }
            j = scene->spawnIdx;
            fn_1_C484(obj, j, &lbl_1_data_11A8[j], -1.0f);
            scene->wait = scene->period + scene->period * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            scene->spawnIdx = (scene->spawnIdx + 1) & 1;
            scene->period = scene->period - 1.5;
            step = 24.0f;
            if (scene->period < step) {
                scene->period = step;
            }
            break;
        case 3:
            if (fn_1_1218(2) != 0) {
                scene->state++;
                if (scene->sfx != -1) {
                    HuAudFXFadeOut(scene->sfx, 100);
                    scene->sfx = -1;
                }
            }
            break;
    }
}

/* Spawner helper: takes the first free object of pool `kind`, puts it at pos and starts it (state 1, speed). */
void fn_1_C484(OMOBJ *obj, s32 kind, Vec *pos, f32 speed)
{
    M772SCENE *scene = obj->data;
    OMOBJ *item;
    M772SCENE *target;
    M772SCENE *target2;
    s32 i;

    for (i = 0; i < 0x14; i++) {
        if (lbl_1_bss_580[kind][i] == 0) {
            item = lbl_1_bss_4E0[kind][i];
            target = item->data;
            target2 = target;
            target->state++;
            target->speed = speed;
            target2->pos = *pos;
            lbl_1_bss_580[kind][i] = 1;
            break;
        }
    }
}

/* Scene object init, kinds 7 and 8 (obstacles, desc kind - 7 = lane): registers the obstacle in its pool and creates
 * its two bodies and the marker disc. */
void fn_1_C560(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    M772BODY *body;

    scene2->lane = scene->desc->kind - 7;
    lbl_1_bss_4E0[scene2->lane][scene->index] = obj;
    Hu3DModelAttrSet(model, 1);
    body = &scene2->body.body;
    body->active = 0;
    if (scene2->lane == 0) {
        body->mask = 0x281;
        body->type = 5;
    } else {
        body->mask = 0x482;
        body->type = 6;
    }
    body->id = scene->index;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_CDC0;
    body->hit = fn_1_D188;
    body->pos = &scene2->pos;
    body->vel = &scene2->vel;
    body->lastPos = *body->pos;
    body->radius = 58.0f;
    body->height = -body->radius;
    body->unk54 = 2.0 * body->radius;
    body->unk58 = 0.0f;
    fn_1_11134(body);
    scene->disc.state = 0;
    scene->disc.lane = scene2->lane;
    scene->disc.alpha = 1.0f;
    scene->disc.radius = 65.0f;
    scene->disc.angle = 0.0f;
    scene->discPos = scene2->pos;
    scene->disc.pos = &scene->discPos;
    fn_1_F08C(&scene->disc);
    body = &scene->body2.body;
    body->active = 0;
    if (scene2->lane == 0) {
        body->mask = 0x884;
        body->type = 7;
    } else {
        body->mask = 0x1084;
        body->type = 8;
    }
    body->active = 0;
    body->id = scene->index;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_CF38;
    body->hit = NULL;
    scene->body2Pos = scene2->pos;
    body->pos = &scene->body2Pos;
    body->vel = NULL;
    body->lastPos = *body->pos;
    body->radius = 50.0f;
    body->height = -body->radius;
    body->unk54 = 5.0f;
    body->unk58 = 0.0f;
    fn_1_11134(body);
    obj->objFunc = fn_1_C82C;
}

/* Obstacle update. States: 1 spawned (falls), 2 waits for ground contact, 3 rolls along the ground (until struck),
 * 4 knocked away. Returns to its pool when flag 3 (fn_1_1218) is set or it falls below -1000. */
void fn_1_C82C(OMOBJ *obj)
{
    M772SCENE *scene2 = obj->data;
    M772SCENE *scene = scene2;
    s32 model = *obj->mdlId;
    Vec *v;
    s32 se;
    f32 target;

    switch (scene2->state) {
        case 0:
            break;
        case 1:
            scene2->state++;
            v = &scene->rot;
            v->x = 0.0f;
            v->y = 90.0f;
            v->z = 0.0f;
            v = &scene->vel;
            v->x = 0.0f;
            v->y = -25.0f;
            v->z = 0.0f;
            if (0.0 == scene2->speed) {
                scene2->speed = (scene->pos.x > 0.0) ? -1.0 : 1.0;
            }
            scene2->lastHit = NULL;
            scene2->disc.state = 1;
            Hu3DModelAttrReset(model, 1);
            scene->body.body.active |= 1;
            scene2->body2Pos = scene->pos;
            scene2->body2.body.lastPos = scene2->body2Pos;
            scene2->body2.body.active |= 1;
        case 2:
            if (scene->body.hitObj == NULL) {
                break;
            }
            scene2->state++;
            scene2->lastHit = scene->body.hitObj;
        case 3:
            if (scene2->struck != 0) {
                scene2->state++;
                v = &lbl_1_data_122C[scene->lane];
                scene->vel.y = v->y;
                scene->vel.z = v->z;
                scene->body.body.active &= ~1;
                break;
            }
            if (scene->body.hitObj == NULL) {
                scene->vel.y -= 0.8333333333333334;
                target = -25.0f;
                if (scene->vel.y < target) {
                    scene->vel.y = target;
                }
                scene->vel.x *= 0.7;
            } else {
                if (scene2->lastHit == NULL) {
                    scene2->speed = (scene->pos.x > 0.0) ? -1.0 : 1.0;
                    if (scene->pos.x < 0.0) {
                        se = 0x743;
                    } else {
                        se = 0x744;
                    }
                    HuAudFXPlay(se);
                }
                target = 6.666666666666667 * scene2->speed;
                scene->vel.x = scene->vel.x + 0.1 * (target - scene->vel.x);
                scene->vel.y = -3.3333333f;
            }
            break;
        case 4:
            if (scene->pos.y < scene2->body2Pos.y) {
                scene2->disc.state = 0;
                scene2->body2.body.active &= ~1;
            }
            scene->vel.y -= 1.6666666666666667;
            target = -25.0f;
            if (scene->vel.y < target) {
                scene->vel.y = target;
            }
            scene->vel.x *= 0.99;
            scene->vel.z *= 0.97;
            break;
    }
    if (scene2->state != 0) {
        if (fn_1_1218(3) != 0 || scene->pos.y < -1000.0) {
            fn_1_CD0C(obj);
        }
    }
    if (scene2->state != 0) {
        PSVECAdd(&scene->pos, &scene->vel, &scene->pos);
        scene2->lastHit = scene->body.hitObj;
        if (scene2->body2.hitObj == NULL) {
            scene2->disc.state = 0;
            scene2->body2Pos.y = scene2->body2Pos.y - 100.0;
            scene2->disc.angle = 180.0f;
        } else {
            scene2->disc.state = 1;
            scene2->body2Pos.y = scene2->body2Pos.y - 5.0;
        }
        scene2->body2Pos.x = scene->pos.x;
        scene2->body2Pos.z = scene->pos.z;
    }
}

/* Obstacle: resets it to the idle state and returns it to its pool. */
void fn_1_CD0C(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    scene->state = 0;
    scene->struck = 0;
    scene->disc.state = 0;
    Hu3DModelAttrSet(model, 1);
    scene2->body.body.active &= ~1;
    scene->body2.body.active &= ~1;
    lbl_1_bss_580[scene2->lane][scene->index] = 0;
}

/* Obstacle body update: rolls the model with the distance it moved, then sets its model pos/rot. */
void fn_1_CDC0(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *scene2 = scene;
    f32 dx;
    f32 dy;

    if (scene->state != 0) {
        dx = scene2->pos.x - scene2->body.body.lastPos.x;
        dy = scene2->pos.y - scene2->body.body.lastPos.y;
        if (0.0 != dx) {
            scene2->rot.x = scene2->rot.x + 57.295780181884766 * (dx / (2.0 * scene2->body.body.radius));
        }
        if (0.0 != dy) {
            dy = scene->speed * fabsf(dy);
            scene2->rot.x = scene2->rot.x + 57.295780181884766 * (dy / (2.0 * scene2->body.body.radius));
        }
        fn_1_AE30(obj);
    }
}

/* Obstacle second body update: points the marker disc at the obstacle and fades it with the height difference. */
void fn_1_CF38(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772SCENE *scene2 = scene;
    f32 top;
    f32 bottom;
    f32 dx;
    f32 dy;
    f32 sign;
    f32 ang;
    f32 t;
    s32 dir;

    if (scene->state != 0 && scene->disc.state != 0) {
        top = scene2->pos.y - scene2->body.body.radius;
        bottom = scene->body2Pos.y - scene->body2.body.radius;
        dx = scene->body2Pos.x - scene->body2.body.lastPos.x;
        dy = scene->body2Pos.y - scene->body2.body.lastPos.y;
        if (dx > 0.0f) {
            dir = 1;
        } else {
            dir = -1;
        }
        sign = dir;
        ang = -(180.0 * (atan2(sign * dx, sign * dy) / M_PI)) - 90.0;
        t = top - bottom;
        t = t / 500.0;
        if (t < 0.0) {
            t = 0.0f;
        }
        if (t > 1.0) {
            t = 1.0f;
        }
        scene->disc.alpha = 1.0 - t;
        scene->discPos = scene->body2Pos;
        scene->discPos.y = scene->discPos.y - (10.0 + scene->body2.body.radius);
        scene->disc.angle = fn_1_56EC(scene->disc.angle, ang, 0.3f);
    }
}

/* Obstacle body hit callback: marks the obstacle as struck when a moving racer body touches it. */
s32 fn_1_D188(M772BODY *self, M772BODY *other)
{
    OMOBJ *obj = self->obj;
    M772SCENE *work = obj->data;
    M772SCENE *unused = work;

    if (other->kind == 0 && ((M772RACER *)other)->unk60 != 0) {
        work->struck = 1;
    }
    other->kind == 0xB;
    return 1;
}

#pragma dont_inline on
/* Scene object init, kind 9: the extra (CPU) racer object. */
void fn_1_D1E8(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772RACER *racer = (M772RACER *)scene;
    M772PARAMS *params = &racer->params;
    s32 model = *obj->mdlId;
    M772BODY *body;

    obj->work[0] = 1;
    racer->racerNo = 1;
    racer->side = 0;
    racer->slot = 1;
    racer->iscom = 1;
    racer->dif = 4;
    racer->camMask = 0xFFFF;
    racer->params = lbl_1_data_2BC;
    body = &racer->body;
    body->active = 1;
    body->mask = 0x2742;
    body->type = 9;
    body->id = 0;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_D9C4;
    body->hit = fn_1_95E4;
    body->pos = &racer->pos;
    body->radius = params->radius;
    body->unk4C = 10.0f;
    body->height = -body->radius;
    body->unk54 = racer->params.height * racer->params.scale;
    body->unk58 = 1.0f;
    fn_1_11134(body);
    fn_1_74CC(racer);
    scene->startPos = racer->pos;
    fn_1_153C(obj->work[0], racer->racerNo, 0xF);
    fn_1_AB34(obj, 0);
    obj->objFunc = fn_1_D37C;
}
#pragma dont_inline reset

/* Extra (CPU) racer update: state machine (start, race, after race, finish), then motion and dust. */
void fn_1_D37C(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772RACER *racer = (M772RACER *)scene;
    s32 side = scene->index & 1;
    s32 model = *obj->mdlId;

    fn_1_A25C(racer);
    fn_1_86DC(racer);
    racer->motionEnd = fn_1_AC9C(obj);
    switch (scene->state) {
        case 0:
            if (fn_1_7B20(racer) != 0) {
                scene->state++;
                racer->step = 0;
            }
            break;
        case 1:
            if (fn_1_7D8C(racer) != 0) {
                scene->state++;
                racer->step = 0;
            }
            break;
        case 2:
            if (fn_1_81E8(racer) != 0) {
                scene->state++;
                racer->step = 0;
            }
            break;
        case 3:
            if (fn_1_D5EC(racer) != 0) {
                scene->state++;
                racer->step = 0;
            }
            break;
    }
    fn_1_D95C(obj);
    PSVECAdd(&racer->pos, &racer->vel, &racer->pos);
    fn_1_AD30(obj);
    fn_1_D6F8(obj);
}

#pragma dont_inline on
/* Extra racer finish state: win or lose motion by its result, SFX at tick 0x4E, done after 0x78 ticks. */
s32 fn_1_D5EC(M772RACER *racer)
{
    M772PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_1524(racer->racerNo) >= 0) {
                fn_1_86F8(racer, params->motWin, 1.0f);
            } else {
                fn_1_86F8(racer, params->motLose, 1.0f);
            }
            racer->step++;
            racer->timer = 0;
        case 1:
            if (fn_1_1524(racer->racerNo) >= 0 && racer->timer == 0x4E) {
                fn_1_4B80(0x32D, &racer->pos);
            }
            if (++racer->timer < 0x78) {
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
#pragma dont_inline reset

#pragma dont_inline on
/* Dust puffs behind a moving racer: every 75 units of travel adds a smoke particle behind it. */
void fn_1_D6F8(OMOBJ *obj)
{
    M772RACER *racer = obj->data;
    M772RACER *racer2 = racer;
    f32 dist = 75.0f;
    f32 ang;
    Vec pos;
    Vec vel;

    if (racer2->unk1B0 == 0 && racer2->unk1E4 == 0 && racer2->finished == 0) {
        racer2->dust += PSVECMag(&racer2->vel);
        if (racer2->dust > dist) {
            racer2->dust -= dist;
            if (racer2->dust > dist) {
                racer2->dust = dist;
            }
            dist = 75.0 + 15.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
            ang = 180.0 + racer2->rot.y + 30.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
            pos.x = racer2->pos.x + dist * sin(M_PI * ang / 180.0);
            pos.y = racer2->pos.y - 5.0;
            pos.z = racer2->pos.z + dist * cos(M_PI * ang / 180.0);
            vel.x = 0.0f;
            vel.y = 2.0f;
            vel.z = 0.0f;
            fn_1_E950(&pos, &vel);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_D95C(OMOBJ *obj)
{
    M772RACER *racer = obj->data;
    M772RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_AB34(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}
#pragma dont_inline reset

#pragma dont_inline on
/* Follow object update: syncs the racer model, publishes its progress and tracks its head position. */
void fn_1_D9C4(OMOBJ *obj)
{
    M772SCENE *scene = obj->data;
    M772RACER *racer = (M772RACER *)scene;
    s32 model = *obj->mdlId;
    Vec pos;

    fn_1_A290(racer, model);
    pos = racer->pos;
    fn_1_14AC(racer->racerNo, &pos);
    Hu3DModelObjPosGet(model, (char *)lbl_1_data_1244, &racer->camPos);
    racer->camPos.y += 100.0;
}
#pragma dont_inline reset

f32 fn_1_DA74(s32 kind, Vec *from, f32 facing, f32 fov, f32 maxDist, Vec *out, Vec *outVel)
{
    M772SCENE *nearest = NULL;
    f32 best = 100000.0f;
    M772SCENE *scene;
    M772SCENE *scene2;
    OMOBJ *obj;
    f32 dx;
    f32 dy;
    f32 ang;
    f32 rotMod;
    s32 i;

    for (i = 0; i < 0x14; i++) {
        if (lbl_1_bss_580[kind][i] != 0) {
            obj = lbl_1_bss_4E0[kind][i];
            scene = obj->data;
            scene2 = scene;
            dx = scene2->pos.x - from->x;
            dy = scene2->pos.y - from->y;
            if (fov < 180.0) {
                ang = 180.0 * (atan2(dx, dy) / M_PI);
                rotMod = fmod(ang - facing, 360.0);
                ang = rotMod;
                if (ang < 0.0f) {
                    ang += 360.0f;
                }
                if (ang > fov && ang < 360.0f - fov) {
                    continue;
                }
            }
            ang = sqrtf(dx * dx + dy * dy);
            if (ang > maxDist) {
                continue;
            }
            if (ang < best) {
                best = ang;
                nearest = scene2;
            }
        }
    }
    if (nearest != NULL) {
        if (out != NULL) {
            *out = nearest->pos;
        }
        if (outVel != NULL) {
            *outVel = nearest->vel;
        }
    } else {
        if (out != NULL) {
            *out = *from;
            out->x += best;
        }
        if (outVel != NULL) {
            outVel->x = 0.0f;
            outVel->y = 0.0f;
            outVel->z = 0.0f;
        }
    }
    return best;
}

/* Effect manager init: creates the fx object with its two particle sets and the hook model. */
void fn_1_DE54(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *work;

    lbl_1_bss_1B3C = objman;
    obj = omAddObjEx(lbl_1_bss_1B3C, 0x12, 3, 0, -1, fn_1_DF10);
    lbl_1_bss_1B38 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, 4);
    fn_1_DF14(obj);
    fn_1_E198(obj);
    fn_1_E500(obj);
}

void fn_1_DF0C(OMOBJ *obj)
{
    return;
}

void fn_1_DF10(OMOBJ *obj)
{
    return;
}

/* Smoke fx: creates the first particle set (model 0). */
void fn_1_DF14(OMOBJ *obj)
{
    ANIMDATA *anim;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 model;
    s32 j;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x96001C, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0x50);
    obj->mdlId[0] = model;
    set = Hu3DData[model].hookData;
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_E01C);
    Hu3DModelLayerSet(model, 5);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (j = 0; j < set->maxCnt; j++, p++) {
        p->time = -1;
        p->scale = 0.0f;
    }
}

/* Smoke particle hook: puffs drift, slow down and fade out. */
void fn_1_E01C(HU3D_MODEL *model, HU3D_PARTICLE *set)
{
    HU3D_PARTICLE_DATA *p = set->data;
    s32 alpha;
    s32 i;

    for (i = 0; i < set->maxCnt; i++, p++) {
        switch (p->time) {
            case 0:
                p->time++;
                p->color.r = 0xFF;
                p->color.g = 0xFF;
                p->color.b = 0xFF;
                p->color.a = 0x80;
                p->scale = 30.0 + 10.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            case 1:
                PSVECAdd(&p->pos, &p->accel, &p->pos);
                PSVECScale(&p->accel, &p->accel, 0.99f);
                alpha = p->color.a;
                alpha -= 8;
                if (alpha < 0) {
                    alpha = 0;
                    p->scale = 0.0f;
                    p->time = -1;
                }
                p->color.a = alpha;
                break;
        }
    }
    DCStoreRangeNoSync(set->data, set->maxCnt * sizeof(HU3D_PARTICLE_DATA));
    PPCSync();
}

/* Smoke fx (second set): creates the dust particle model (model 1). */
void fn_1_E198(OMOBJ *obj)
{
    ANIMDATA *anim;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 model;
    s32 j;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2B0008, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0x14);
    obj->mdlId[1] = model;
    set = Hu3DData[model].hookData;
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_E2A0);
    Hu3DModelLayerSet(model, 6);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (j = 0; j < set->maxCnt; j++, p++) {
        p->time = -1;
        p->scale = 0.0f;
    }
}

/* Dust particle hook: puffs follow their racer while it is hit, then shrink away. */
#pragma dont_inline on
void fn_1_E2A0(HU3D_MODEL *model, HU3D_PARTICLE *set)
{
    HU3D_PARTICLE_DATA *p;
    s32 i;
    s32 hit;

    p = set->data;
    for (i = 0; i < set->maxCnt;) {
        if (p->time >= 0) {
            hit = fn_1_A594(p->parManId);
            if (p->time == 0) {
                p->time++;
                p->scale = p->accel.z;
                p->vel.x = frandmod(100) - 50;
                p->vel.y = frandmod(50);
                p->vel.z = frandmod(100) - 50;
            }
            if ((p->accel.y -= 1.0) < 0.0) {
                p->time++;
            }
            if (p->time < 20 && p->scale < 50.0) {
                p->scale += 6.0;
            }
            fn_1_A634(p->parManId, &p->pos);
            PSVECAdd(&p->pos, &p->vel, &p->pos);
            if (p->time >= 15 && hit != 0) {
                p->time = 0;
                p->accel.z = 0.1f;
            }
            if (hit == 0) {
                p->scale -= 10.0;
                if (p->scale <= 0.0) {
                    p->scale = 0.0f;
                    p->time = -1;
                }
            }
        }
        i++;
        p++;
    }
    DCStoreRangeNoSync(set->data, set->maxCnt * sizeof(HU3D_PARTICLE_DATA));
    PPCSync();
}
#pragma dont_inline reset

/* Creates the hook model that draws the fx discs (model 2). */
void fn_1_E500(OMOBJ *obj)
{
    s32 model;
    HU3D_MODEL *m;
    void *data;

    model = Hu3DHookFuncCreate(fn_1_E5A0);
    obj->mdlId[2] = model;
    Hu3DModelLayerSet(model, 1);
    m = &Hu3DData[model];
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xA0, HU_MEMNUM_OVL);
    m->hookData = data;
    memset(data, 0, 0xA0);
}

/* Fx draw hook: sets the GX state, then draws every active disc as a triangle fan fading to the rim. */
void fn_1_E5A0(HU3D_MODEL *model, Mtx *view)
{
    M772FXDISC *disc;
    s32 i;
    s32 j;
    M772FXDISC **discs = model->hookData;
    f32 angle;
    f32 radius;
    f32 x;
    f32 z;
    Mtx matrix;
    Vec *pos;
    GXColor centerColor;
    GXColor rimColor;

    GXSetCullMode(GX_CULL_BACK);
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
    for (i = 0; i < 0x28; i++) {
        disc = discs[i];
        if (disc != NULL && disc->state != 0) {
            *(u32 *)&centerColor = 0;
            centerColor.a = 176.0f * disc->alpha;
            *(u32 *)&rimColor = 0;
            rimColor.a = 24.0f * disc->alpha;
            radius = disc->radius;
            pos = disc->pos;
            PSMTXRotRad(matrix, 'z', 0.017453292f * disc->angle);
            PSMTXTransApply(matrix, matrix, pos->x, pos->y, pos->z);
            PSMTXConcat(*view, matrix, matrix);
            GXLoadPosMtxImm(matrix, GX_PNMTX0);
            GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 18);
            GXPosition3f32(0.0f, 0.0f, 0.0f);
            GXColor1u32(*(u32 *)&centerColor);
            for (j = 0, angle = 0.0f; j < 16; j++, angle += 22.5) {
                z = radius * cos(3.141592653589793 * angle / 180.0);
                x = radius * sin(3.141592653589793 * angle / 180.0);
                GXPosition3f32(x, 0.0f, z);
                GXColor1u32(*(u32 *)&rimColor);
            }
            GXPosition3f32(0.0f, 0.0f, radius);
            GXColor1u32(*(u32 *)&rimColor);
            GXEnd();
        }
    }
}

/* Adds a smoke particle (set 0 of the fx object) at pos with accel in the first free slot. */
void fn_1_E950(Vec *pos, Vec *accel)
{
    OMOBJ *obj = lbl_1_bss_1B38;
    s32 model = obj->mdlId[0];
    HU3D_PARTICLE *set = Hu3DData[model].hookData;
    HU3D_PARTICLE_DATA *p = set->data;
    s32 i;

    for (i = 0; i < set->maxCnt; i++, p++) {
        if (p->time < 0) {
            p->time = 0;
            p->pos = *pos;
            p->accel = *accel;
            break;
        }
    }
}

/* Effect helper: spawns `count` dust puffs on a circle around `center`, with random jitter and launch velocity. */
void fn_1_EA10(Vec *center, f32 radius, s32 count)
{
    OMOBJ *obj;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    Vec pos;
    Vec vel;
    f32 sine;
    f32 cosine;
    f32 angle;
    f32 step;
    s32 model;
    s32 i;
    s32 j;

    angle = 360.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
    step = 360.0 / (f32)count;
    for (i = 0; i < count; i++, angle += step) {
        sine = sin((M_PI * angle) / 180.0);
        cosine = cos((M_PI * angle) / 180.0);
        pos.x = center->x + sine * radius + 30.0 * (0.000030517578125 * (f32)((s32)(frand() & 0xFFFF) - 0x8000));
        pos.y = 10.0 + (center->y + 20.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        pos.z = center->z + cosine * radius + 30.0 * (0.000030517578125 * (f32)((s32)(frand() & 0xFFFF) - 0x8000));
        vel.x = 2.0 * sine + 0.000030517578125 * (f32)((s32)(frand() & 0xFFFF) - 0x8000);
        vel.y = 0.3 + 0.3 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
        vel.z = 2.0 * cosine + 0.000030517578125 * (f32)((s32)(frand() & 0xFFFF) - 0x8000);
        obj = lbl_1_bss_1B38;
        model = obj->mdlId[0];
        set = Hu3DData[model].hookData;
        p = set->data;
        for (j = 0; j < set->maxCnt; j++, p++) {
            if (p->time < 0) {
                p->time = 0;
                p->pos = pos;
                p->accel = vel;
                break;
            }
        }
    }
}

/* Starts one dust particle (set 1) for a racer with the given color and accel.y. */
void fn_1_EE74(s32 racerNo, s32 colorIdx, s32 scaleBase)
{
    OMOBJ *obj;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 model;
    s32 j;

    obj = lbl_1_bss_1B38;
    model = obj->mdlId[1];
    set = Hu3DData[model].hookData;
    p = set->data;
    for (j = 0; j < set->maxCnt; j++, p++) {
        if (p->time < 0) {
            p->time = 0;
            p->parManId = racerNo;
            p->color = lbl_1_data_1258[colorIdx];
            p->accel.y = scaleBase;
            p->accel.z = 1.0f;
            break;
        }
    }
}

/* Start one dust puff of each of the three colors for the racer (first free particle slot each). */
void fn_1_EF74(s32 racerNo)
{
    OMOBJ *obj;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 model;
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        obj = lbl_1_bss_1B38;
        model = obj->mdlId[1];
        set = Hu3DData[model].hookData;
        p = set->data;
        for (j = 0; j < set->maxCnt; j++, p++) {
            if (p->time < 0) {
                p->time = 0;
                p->parManId = racerNo;
                p->color = lbl_1_data_1258[i];
                p->accel.y = i * 5;
                p->accel.z = 1.0f;
                break;
            }
        }
    }
}

/* Registers an entry pointer in the first free slot of the fx hook model's pointer table. */
void fn_1_F08C(void *entry)
{
    OMOBJ *obj;
    s32 model;
    HU3D_MODEL *m;
    void **list;
    void **slot;
    s32 i;

    if (entry != NULL) {
        obj = lbl_1_bss_1B38;
        model = obj->mdlId[2];
        m = &Hu3DData[model];
        list = m->hookData;
        slot = list;
        for (i = 0; i < 0x28; i++, slot++) {
            if (*slot == NULL) {
                *slot = entry;
                break;
            }
        }
    }
}

/* Collision world. */
void fn_1_F124(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x10, 0, 0, -1, fn_1_F1B0);
    lbl_1_bss_1B40 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M772COLWORK), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M772COLWORK));
}

void fn_1_F1AC(void)
{
    return;
}

void fn_1_F1B0(OMOBJ *obj)
{
    fn_1_F1EC(obj);
    obj->objFunc = fn_1_F3A4;
}

/* Builds the collision map from the registered bodies and installs fn_1_11028 as every dynamic body's hit callback. */
void fn_1_F1EC(OMOBJ *obj)
{
    M772COLWORK *work = obj->data;
    s16 models[0x50];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M772COLACTOR *actor;
    M772COLPARAM *param;
    M772COLBODY *b;

    for (i = 0; i < 0x5A; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            b->colId = nDyn++;
        }
    }
    for (i = 0; i < 0x50; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xD) {
            models[nStatic] = b->model;
            b->meshId = nStatic++;
        }
    }
    ColMapInit(models, nStatic, nDyn);
    for (i = 0; i < 0x5A; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            actor = ColMapActorGetSafe(b->colId);
            param = &b->param;
            param->unkC = actor->param.unkC;
            param->unk1C = actor->param.unk1C;
            param->unk20 = actor->param.unk20;
            param->hit = fn_1_11028;
            param->body = b;
            ColMapActorParamSet(param, b->colId);
        }
    }
    for (i = 0; i < 0x50; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xD) {
            ColMapMaskSet(b->meshId, b->mask);
        }
    }
}

/* Floating point classification (NaN and infinity checks of the position). */
#define M772_HI(x) (*(int *)&(x))
#define M772_FP_NAN 1
#define M772_FP_INF 2
#define M772_FP_ZERO 3
#define M772_FP_NORMAL 4
#define M772_FP_SUBNORMAL 5

inline s32 M772FpClassify(f32 value)
{
    switch (M772_HI(value) & 0x7F800000) {
    case 0x7F800000:
        if ((M772_HI(value) & 0x007FFFFF) != 0) {
            return M772_FP_NAN;
        }
        return M772_FP_INF;
    case 0:
        if ((M772_HI(value) & 0x007FFFFF) != 0) {
            return M772_FP_SUBNORMAL;
        }
        return M772_FP_ZERO;
    }
    return M772_FP_NORMAL;
}

#define M772_ISNAN(x) (M772FpClassify(x) == M772_FP_NAN)
#define M772_ISINF(x) (M772FpClassify(x) == M772_FP_INF)

static inline s32 M772PosInvalid(Vec *pos)
{
    return M772_ISNAN(pos->x) || M772_ISINF(pos->x) || M772_ISNAN(pos->y) || M772_ISINF(pos->y)
        || M772_ISNAN(pos->z) || M772_ISINF(pos->z);
}

typedef struct M772BodySlots_s {
    M772BODYEXT *dyn[0x5A];
    M772BODYEXT *stat[0x50];
} M772BODYSLOTS;

extern void fn_800821B0(void);
extern void ColMapActorExec(void);
extern void ColMapActorPosSet(Vec *pos, s32 id);
extern void ColMapActorPosGet(Vec *pos, s32 id);

/* Collision world update, run every frame: dynamic bodies are lifted 5 units and resolved against the ColMap
 * meshes, then pushed apart against each other, against ring boundaries (kind 0xA) and walls (kind 0xB). */
void fn_1_F3A4(OMOBJ *obj)
{
    M772BODYSLOTS *work;
    M772BODYEXT *first;
    M772BODYEXT *second;
    M772BODYEXT *hdr1;
    M772BODYEXT *ext;
    M772BODYEXT *hdr2;
    Vec *pos;
    u32 mask;
    s32 i;
    s32 j;

    work = obj->data;
    for (i = 0; i < 0x5A; i++) {
        first = work->dyn[i];
        if (first != NULL) {
            hdr1 = first;
            hdr1->body.status = 0;
            if (first->body.kind == 0) {
                ext = first;
                ext->ground = first->hitObj;
                ext->hitObj = NULL;
                ext->unk5C = 0;
            }
        }
    }
    for (j = 0; j < 0x50; j++) {
        second = work->stat[j];
        if (second != NULL) {
            hdr2 = second;
            hdr2->body.status = 0;
        }
    }
    fn_800821B0();
    for (i = 0; i < 0x5A; i++) {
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
    for (i = 0; i < 0x5A; i++) {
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
    for (i = 0; i < 0x5A; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if ((hdr1->body.active & 1U) == 0 || hdr1->body.kind != 0) {
            continue;
        }
        for (j = i + 1; j < 0x5A; j++) {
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
            if (hdr2->body.kind == 0 && fn_1_FC14(&first->body, &second->body) != 0) {
                hdr1->body.status = 1;
                hdr2->body.status = 1;
            }
        }
        if ((hdr1->body.active & 2U) != 0) {
            continue;
        }
        for (j = 0; j < 0x50; j++) {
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
                if (fn_1_FFE8(&first->body, (M772RING *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 11:
                if (fn_1_102C8(first, (M772WALL *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 12:
                if (fn_1_10D40(&first->body, (M772POLY *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            }
        }
    }
    for (i = 0; i < 0x5A; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if (hdr1->body.kind == 0) {
            pos = (ext = first)->body.pos;
            if (M772PosInvalid(pos)) {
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
/* Pushes two overlapping dynamic bodies apart along X only (spheres of radius body.radius, distance in 3D) and calls their hit callbacks. */
s32 fn_1_FC14(M772BODY *a, M772BODY *b)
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
        if (0.0 != a->unk58 || 0.0 == b->unk58) {
            a->pos->x += x - dirX * reach;
        }
        if (0.0 != b->unk58 || 0.0 == a->unk58) {
            b->pos->x += -x + dirX * reach;
        }
        if (a->vel != NULL) {
            a->unk3C = *a->vel;
        }
        if (b->vel != NULL) {
            b->unk3C = *b->vel;
        }
        if (a->hit != NULL) {
            ((M772HITFUNC)a->hit)(a, b);
        }
        if (b->hit != NULL) {
            ((M772HITFUNC)b->hit)(b, a);
        }
        return 1;
    }
    return 0;
}

/* Pushes a body back onto the ring boundary when it crosses it, and calls its hit callback. */
s32 fn_1_FFE8(M772BODY *body, M772RING *ring)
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
            ((M772HITFUNC)body->hit)(body, (M772BODY *)ring);
        }
        return 1;
    }
    return 0;
}

s32 fn_1_102C8(M772BODYEXT *ext, M772WALL *wall)
{
    s32 hit;
    f32 vy;
    Vec save;

    hit = fn_1_104AC(&ext->body, (M772PATH *)wall);
    if (hit == 0 && ext->hitObj == NULL && wall->mode != 1) {
        vy = (ext->body.vel != NULL) ? ext->body.vel->y : 0.0;
        if (vy <= 0.0 && ext->ground != NULL) {
            save = *ext->body.pos;
            ext->body.pos->y -= 10.0;
            hit = fn_1_104AC(&ext->body, (M772PATH *)wall);
            if (hit == 0) {
                *ext->body.pos = save;
            }
        }
    }
    if (hit != 0) {
        if (wall->mode != 1) {
            if (wall->solid != 0) {
                ext->hitObj = (void *)wall->obj;
            }
        } else if (0.0 != wall->scale && ext->body.vel != NULL) {
            fn_1_5BC0(ext->body.vel, &wall->surfVel, wall->scale, ext->body.vel);
        }
        if (ext->body.hit != NULL) {
            ((M772HITFUNC)ext->body.hit)(&ext->body, (M772BODY *)wall);
        }
    }
    return hit;
}

/* Pushes a body out of every segment of a wall path (a thick line of the body's radius). Records the push,
 * the contact point and the reflected velocity in the path; returns 1 if any segment was hit. */
s32 fn_1_104AC(M772BODY *body, M772PATH *path)
{
    s32 ax1 = lbl_1_data_1268[path->axis];
    s32 ax2 = lbl_1_data_1274[path->axis];
    s32 i;
    s32 hit;
    f32 *pos;
    f32 *oldPos;
    f32 *vel;
    f32 *surf;
    f32 *contact;
    M772PATHSEG *seg;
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
        fn_1_10B68(path);
        path->ready = 1;
    }
    path->touched = 0;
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
        if (seg->flag != 0) {
            path->touched = 1;
        }
        hit = 1;
    }
    return hit;
}

/* Precomputes the midpoint, heading and normal offset of every segment of a path (closing the loop if path->loop). */
void fn_1_10B68(M772PATH *path)
{
    s32 ax1 = lbl_1_data_1268[path->axis];
    s32 ax2 = lbl_1_data_1274[path->axis];
    s32 done = 0;
    s32 wrapped = 0;
    M772PATHSEG *seg;
    M772PATHSEG *next;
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

s32 fn_1_10D40(M772BODY *body, M772POLY *poly)
{
    Vec top;
    Vec base;
    Vec *p0;
    Vec *p1;
    f32 x, y, z;
    f32 radius;
    f32 dist;
    s32 count;
    s32 i;

    base = *body->pos;
    base.y += body->height;
    top = base;
    top.y += body->unk54;
    p0 = poly->points;
    p1 = p0 + 1;
    radius = body->unk4C + poly->radius;
    count = poly->count - 1;
    for (i = 0; i < count; i++, p0++, p1++) {
        fn_1_5F84(&top, &base, p0, p1, &poly->closestA, &poly->closestB);
        x = poly->closestA.x - poly->closestB.x;
        y = poly->closestA.y - poly->closestB.y;
        z = poly->closestA.z - poly->closestB.z;
        dist = sqrtf(z * z + (x * x + y * y));
        if (radius > dist) {
            if (body->hit != NULL) {
                ((M772HITFUNC)body->hit)(body, (M772BODY *)poly);
            }
            return 1;
        }
    }
    return 0;
}

/* Collision hit callback: finds the static body whose mesh was hit and records the contact in the dynamic body. */
void fn_1_11028(M772COLACTOR *actor, M772COLBODY *arg)
{
    M772COLBODY *body = arg;
    OMOBJ *obj;
    M772COLWORK *work;
    M772HIT *hit;
    M772COLBODY *st;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_1B40;
        work = obj->data;
        hit = &actor->hit[actor->hitIdx];
        for (i = 0; i < 0x50; i++) {
            st = work->stat[i];
            if (st != NULL && st->kind == 0xD && st->meshId == hit->mesh) {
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

s32 fn_1_11134(M772BODY *body)
{
    OMOBJ *obj = lbl_1_bss_1B40;
    M772BODY **list = obj->data;
    M772BODY **p = list;
    s32 i;

    for (i = 0; i < 0x5A; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i;
        }
    }
    return -1;
}

s32 fn_1_111AC(M772BODY *body)
{
    OMOBJ *obj = lbl_1_bss_1B40;
    M772BODY **list = obj->data;
    M772BODY **p = list + 0x5A;
    s32 i;

    for (i = 0; i < 0x50; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i + 0x5A;
        }
    }
    return -1;
}

void fn_1_11224(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_1B40;
    M772BODY **list = obj->data;

    if (idx >= 0) {
        if (idx < 0x5A) {
            list[idx] = NULL;
        }
        idx -= 0x5A;
        if (idx < 0x50) {
            *(M772BODY **)((u8 *)list + idx * 4 + 0x168) = NULL;
        }
    }
}

M772BODY *fn_1_11288(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_1B40;
    M772BODY **list = obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 0x5A) {
        return list[idx];
    }
    idx -= 0x5A;
    if (idx < 0x50) {
        return *(M772BODY **)((u8 *)list + idx * 4 + 0x168);
    }
    return NULL;
}


/* Finds the static body with the given type and id. */
M772BODY *fn_1_112F8(u32 type, s32 id)
{
    OMOBJ *obj;
    M772BODY **list;
    M772BODY *slot;
    M772BODY *body;
    s32 i;

    if (lbl_1_bss_1B40 != NULL) {
        obj = lbl_1_bss_1B40;
        list = obj->data;
        for (i = 0; i < 0x50; i++) {
            slot = *(M772BODY **)((u8 *)list + i * 4 + 0x168);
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