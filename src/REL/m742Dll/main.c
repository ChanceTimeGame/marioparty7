#include "dolphin.h"
#include "game/frand.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/wipe.h"

/* m742Dll: 4-player (3 camera views, mask 3) 3D minigame built on the same engine library as
 * m774Dll (camera manager, light, fog, sound queue, effect, ColMap collision, character objects). */


/* Light object work (bss_634), created by fn_1_2838. */
typedef struct M742Light_s {
    /* 0x00 */ s16 light;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec target;
    /* 0x20 */ Vec dir;
    /* 0x2C */ GXColor color;
} M742LIGHT; /* size 0x30 */

/* One entry of the fog table passed to fn_1_2C54, terminated by layer == -1. */
typedef struct M742Fog_s {
    /* 0x00 */ s32 layer;
    /* 0x04 */ s32 cam;
    /* 0x08 */ s32 type;
    /* 0x0C */ f32 start;
    /* 0x10 */ f32 end;
    /* 0x14 */ GXColor color;
} M742FOG; /* size 0x18 */

/* Fog object work (bss_630). */
typedef struct M742FogWork_s {
    /* 0x00 */ M742FOG *table;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ f32 scale;
} M742FOGWORK; /* size 0xC */

/* Per camera state, 0xB8 bytes each (same layout as m774). */
typedef struct M742Cam_s {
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
    /* 0xA4 */ u8 unkA4[4];
    /* 0xA8 */ f32 fade; /* split screen opening, 0 to 1 (fn_1_1494) */
    /* 0xAC */ u8 unkAC[0xB8 - 0xAC];
} M742CAM; /* size 0xB8 */

typedef void (*M742CAMFUNC)(OMOBJ *obj, s32 mask, s32 cam);

/* Camera manager work (bss_62C, created by fn_1_2F20). */
typedef struct M742CamWork_s {
    /* 0x000 */ u32 mask;
    /* 0x004 */ f32 shadowScale;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ Vec lightDir;
    /* 0x018 */ GXColor shadowColor;
    /* 0x01C */ M742CAMFUNC update;
    /* 0x020 */ M742CAM cam[16];
    /* 0xBA0 */ s32 initDone;
    /* 0xBA4 */ s32 unkBA4;
} M742CAMWORK; /* size 0xBA8 */

/* Sound queue entry; fn_1_60FC fills one. */
typedef struct M742Snd_s {
    /* 0x00 */ s32 handle; /* -1 = free slot */
    /* 0x04 */ s32 effect;
    /* 0x08 */ s32 mask;
    /* 0x0C */ s32 panOn;
    /* 0x10 */ s32 volOn;
    /* 0x14 */ Vec *pos;
} M742SND; /* size 0x18 */

/* Pan and volume range for a camera mask; the table (data_A0) ends with mask == 0. */
typedef struct M742SndRange_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 panMin;
    /* 0x08 */ s32 panMax;
    /* 0x0C */ s32 volMin;
    /* 0x10 */ s32 volMid;
    /* 0x14 */ s32 volMax;
    /* 0x18 */ f32 distFar;
    /* 0x1C */ f32 distMid;
    /* 0x20 */ f32 distNear;
} M742SNDRANGE; /* size 0x24 */

/* Sound manager work (bss_628, created by fn_1_4BC4). */
typedef struct M742SndWork_s {
    /* 0x000 */ M742SNDRANGE *table;
    /* 0x004 */ void (*hook)(OMOBJ *obj);
    /* 0x008 */ M742SND queue[0x40];
} M742SNDWORK; /* size 0x608 */

/* Camera focus point registered with fn_1_E38 (bss_190 list). */
typedef struct M742Vp_s {
    /* 0x00 */ s32 mask;
    /* 0x04 */ f32 x;
    /* 0x08 */ f32 y;
    /* 0x0C */ f32 z;
    /* 0x10 */ f32 radius;
} M742VP; /* size 0x14 */

/* Camera fit parameters: look direction (target), up, vertical fov and viewport size with margins (pixels). */
typedef struct M742FitParams_s {
    /* 0x00 */ Vec direction;
    /* 0x0C */ Vec up;
    /* 0x18 */ f32 fov;
    /* 0x1C */ s32 width;
    /* 0x20 */ s32 height;
    /* 0x24 */ s32 marginX;
    /* 0x28 */ s32 marginY;
} M742FITPARAMS;

#define M742_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M742_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))

/* Collision body (first member of every actor work; same layout as m774). */
typedef struct M742Body_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ u32 type; /* 1 = bodies that get pushed by a rammer */
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind; /* 0 dynamic body, 0xC static mesh */
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ OMOBJ *ignore;
    /* 0x1C */ void *update;
    /* 0x20 */ s32 status;
    /* 0x24 */ void *hit;
    /* 0x28 */ Vec *pos;
    /* 0x2C */ Vec *vel;
    /* 0x30 */ Vec lastPos;
    /* 0x3C */ f32 radius;
    /* 0x40 */ f32 unk40;
    /* 0x44 */ f32 unk44;
    /* 0x48 */ f32 unk48; /* 0 = fixed in place, else movable (fn_1_10AC4 pushes the other body) */
} M742BODY; /* size 0x4C, the actor work continues after it */

/* Character object work (fn_1_7224, 0x410 bytes); only the fields seen so far. */
struct M742ColActor_s;
struct M742ColBody_s;

typedef struct M742ColParam_s {
    /* 0x00 */ f32 height;
    /* 0x04 */ f32 radius;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ s32 unkC;
    /* 0x10 */ s32 unk10;
    /* 0x14 */ s32 unk14;
    /* 0x18 */ s32 unk18;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ void (*hit)(struct M742ColActor_s *actor, struct M742ColBody_s *body);
    /* 0x28 */ struct M742ColBody_s *body;
    /* 0x2C */ s32 unk2C;
} M742COLPARAM; /* size 0x30 */

/* Side body placement of a character (per character table lbl_1_data_2FC). */
typedef struct M742CharSide_s {
    /* 0x00 */ f32 offsetY; /* height of the side points above pos */
    /* 0x04 */ f32 radius; /* side body radius */
} M742CHARSIDE;

typedef struct M742CharSideEntry_s {
    /* 0x00 */ s32 charNo; /* -1 ends the table */
    /* 0x04 */ M742CHARSIDE side;
} M742CHARSIDEENTRY;

/* Movement parameters of a character (copied into the work at 0x394). */
typedef struct M742CharParam_s {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ f32 height; /* CharModelHeightGet */
    /* 0x08 */ f32 gain; /* top speed scale */
    /* 0x0C */ u8 unkC[4];
    /* 0x10 */ f32 gravity; /* vertical acceleration (negative) */
    /* 0x14 */ u8 unk14[0x24 - 0x14];
    /* 0x24 */ s32 idleMotion; /* single player set: idle, walk (speed scale at 0x2C), run (speed scale at 0x34) */
    /* 0x28 */ s32 walkMotion;
    /* 0x2C */ f32 walkScale;
    /* 0x30 */ s32 runMotion;
    /* 0x34 */ f32 runScale;
    /* 0x38 */ s32 idleMotionB; /* same set used while paired up (fn_1_8BBC reads this one when unk388 != 0) */
    /* 0x3C */ s32 walkMotionB;
    /* 0x40 */ f32 walkScaleB;
    /* 0x44 */ s32 runMotionB;
    /* 0x48 */ f32 runScaleB;
    /* 0x4C */ s32 fallMotion;
    /* 0x50 */ s32 landMotion;
    /* 0x54 */ s32 winMotion; /* end of game motions (fn_1_808C) */
    /* 0x58 */ s32 loseMotion;
    /* 0x5C */ M742CHARSIDE side;
} M742CHARPARAM; /* size 0x64 */

typedef struct M742Char_s {
    /* 0x000 */ M742BODY body;
    /* 0x04C */ u8 unk4C[0x54 - 0x4C];
    /* 0x054 */ s32 colEnable; /* ColMap actor enable (m742COLBODY.colEnable) */
    /* 0x058 */ s32 nearCenter; /* set by fn_1_81A4: |x| < 250 */
    /* 0x05C */ u8 unk5C[4];
    /* 0x060 */ M742COLPARAM colParam; /* ColMap actor parameters (fn_1_7224) */
    /* 0x090 */ u8 unk90[0xE8 - 0x90];
    /* 0x0E8 */ M742BODY sideA; /* side bodies at pathA / pathB (fn_1_81A4) */
    /* 0x134 */ u8 unk134[0x1D0 - 0x134];
    /* 0x1D0 */ M742BODY sideB;
    /* 0x21C */ u8 unk21C[0x2B8 - 0x21C];
    /* 0x2B8 */ u32 playerNo; /* bit 0 = team number (2 teams of 2), see fn_1_700C */
    /* 0x2BC */ u32 teamSlot; /* 0 or 1 inside the team, >= 2 = no team */
    /* 0x2C0 */ s32 slot; /* start position slot */
    /* 0x2C4 */ s32 active; /* nonzero: a real character is attached */
    /* 0x2C8 */ u32 camMask; /* cameras that may show this character */
    /* 0x2CC */ Vec pos;
    /* 0x2D8 */ Vec vel;
    /* 0x2E4 */ Vec modelRot; /* model rotation in degrees, y is the heading */
    /* 0x2F0 */ s32 unk2F0;
    /* 0x2F4 */ u32 flags; /* bit 0x100: jump button held */
    /* 0x2F8 */ f32 inputAngle; /* wanted heading in degrees */
    /* 0x2FC */ f32 inputMag; /* stick magnitude, also used as the steering response */
    /* 0x300 */ s32 curMotion; /* motion index being played, -1 = none (fn_1_8994) */
    /* 0x304 */ s32 unk304;
    /* 0x308 */ s32 motion; /* requested motion, -1 = none */
    /* 0x30C */ f32 speed;
    /* 0x310 */ s32 state; /* character state machine step (fn_1_799C and friends) */
    /* 0x314 */ s32 step; /* sub step, reset on every state change */
    /* 0x318 */ s32 computer; /* nonzero: COM controlled (fn_1_96B4) */
    /* 0x31C */ s32 level; /* COM difficulty 0..3 */
    /* 0x320 */ u32 aiState; /* COM steering state (fn_1_96B4) */
    /* 0x324 */ s32 aiTimer;
    /* 0x328 */ s32 aiWait; /* frames before the COM may pause again */
    /* 0x32C */ f32 aiCount; /* grows each frame, the COM pauses past 300 */
    /* 0x330 */ f32 aiAngle; /* smoothed COM heading */
    /* 0x334 */ s32 landing; /* set when a landing motion was requested, cleared once it plays (fn_1_8BBC) */
    /* 0x338 */ s32 noTurn; /* nonzero: the heading is not turned toward the input */
    /* 0x33C */ s32 frozen; /* nonzero: no movement update at all */
    /* 0x340 */ s32 airborne;
    /* 0x344 */ s32 hitChar; /* set by fn_1_958C when bumping a character head on */
    /* 0x348 */ s32 hitProp;
    /* 0x34C */ s32 shadowOnly; /* model hidden, only the shadow model shown */
    /* 0x350 */ u32 attr; /* motion attribute flags of the current motion */
    /* 0x354 */ struct M742Char_s *partner; /* team mate, set by fn_1_700C */
    /* 0x358 */ s32 unk358;
    /* 0x35C */ Vec pathA; /* two path points, fn_1_A5C0 aims at their midpoint */
    /* 0x368 */ Vec pathB;
    /* 0x374 */ f32 angleA; /* heading offsets of the two path points (fn_1_81A4) */
    /* 0x378 */ f32 angleB;
    /* 0x37C */ s32 timer; /* counted down by fn_1_6F5C, movement locked while > 0 */
    /* 0x380 */ f32 speedScale; /* 0 = cannot move */
    /* 0x384 */ s32 idleFrames; /* frames spent standing still (fn_1_8BBC) */
    /* 0x388 */ s32 unk388;
    /* 0x38C */ s32 hitWall; /* 1 static mesh, 2 prop of type 5 */
    /* 0x390 */ s32 lastHitWall;
    /* 0x394 */ M742CHARPARAM param;
    /* 0x3F8 */ s32 player; /* index into GwPlayerConf */
    /* 0x3FC */ s32 charNo;
    /* 0x400 */ s32 phase; /* update phase of fn_1_7854: 0 start wait, 1 play, 2 finish, 3 result */
    /* 0x404 */ u8 unk404[4];
    /* 0x408 */ s32 frames;
    /* 0x40C */ s32 voiceFlag;
} M742CHAR; /* size 0x410 */

/* COM tuning per difficulty (lbl_1_data_32C, indexed by M742CHAR.level). */
typedef struct M742ComLevel_s {
    /* 0x00 */ f32 slow; /* speed kept when behind the partner */
    /* 0x04 */ f32 wobble; /* heading noise */
    /* 0x08 */ f32 wait; /* pause lengths */
    /* 0x0C */ f32 countRate; /* how fast the pause counter grows */
} M742COMLEVEL;

/* Character motion table entry (data_188): index into obj->mtnId, speed scale, CharMotion attribute flags. */
typedef struct M742Motion_s {
    /* 0x00 */ u16 index;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M742MOTION; /* size 0xC */

/* One motion record of a prop description. */
typedef struct M742DescMot_s {
    /* 0x00 */ s32 dataNum; /* -1 = none, -2 = end of the list */
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M742DESCMOT; /* size 0xC */

/* Prop object description (table lbl_1_data_6AC, terminated by count == -1). */
typedef struct M742Desc_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 type; /* nonzero: model shared through fn_1_6250 */
    /* 0x08 */ s32 kind;
    /* 0x0C */ s16 id;
    /* 0x0E */ s16 layer;
    /* 0x10 */ u32 attr;
    /* 0x14 */ s32 shadow; /* 1 shadow, 2 shadow map */
    /* 0x18 */ s32 dataNum;
    /* 0x1C */ M742DESCMOT *motions;
    /* 0x20 */ Vec *pos;
    /* 0x24 */ f32 rotY;
    /* 0x28 */ OMOBJFUNC func;
} M742DESC; /* size 0x2C */

/* Object work of fn_1_B0C4 (0x508 bytes); only the fields seen so far. Body fields follow M742BODY. */
typedef struct M742Prop_s {
    /* 0x000 */ s32 unk000; /* zeroed at spawn (fn_1_BE3C) */
    /* 0x004 */ u8 unk004[0x030 - 0x004];
    /* 0x030 */ Vec lastPos; /* copy of pos taken at spawn */
    /* 0x03C */ f32 radius; /* spawn height; pos.y is capped at -1000 + radius */
    /* 0x040 */ u8 unk040[0x054 - 0x040];
    /* 0x054 */ s32 unk054; /* zeroed at spawn */
    /* 0x058 */ s32 inside; /* 1 while fabs(pos.x) < 200 */
    /* 0x05C */ u8 unk05C[0x08C - 0x05C];
    /* 0x08C */ s32 unk08C; /* zeroed at spawn */
    /* 0x090 */ u8 unk090[0x0A8 - 0x090];
    /* 0x0A8 */ void *hitObj; /* object stood on; NULL = falling */
    /* 0x0AC */ u8 unk0AC[0x2B8 - 0x0AC];
    /* 0x2B8 */ u32 playerNo; /* team of a kind 2 prop */
    /* 0x2BC */ u8 unk2BC[0x2C8 - 0x2BC];
    /* 0x2C8 */ u32 camMask; /* cameras the prop is drawn in, input of fn_1_23F4 */
    /* 0x2CC */ Vec pos;
    /* 0x2D8 */ Vec vel;
    /* 0x2E4 */ Vec modelRot; /* model rotation, y = rotY, wrapped to 0..360 */
    /* 0x2F0 */ u8 unk2F0[0x300 - 0x2F0];
    /* 0x300 */ s32 curMotion; /* -1 = none */
    /* 0x304 */ u8 unk304[0x334 - 0x304];
    /* 0x334 */ s32 motionPending; /* set with a motion change, cleared once the current motion ended (fn_1_E130) */
    /* 0x338 */ u8 unk338[0x3F8 - 0x338];
    /* 0x3F8 */ M742DESC *desc;
    /* 0x3FC */ s32 index; /* charNo of a kind 2 prop (fn_1_ED18) */
    /* 0x400 */ s32 frameCount;
    /* 0x404 */ Vec startPos;
    /* 0x410 */ u8 unk410[4];
    /* 0x414 */ s32 counter; /* 0 -> 1 on the first step, 2 once spawned (fn_1_BBF0, fn_1_BE3C) */
    /* 0x418 */ u8 unk418[0x424 - 0x418];
    /* 0x424 */ s32 waypoint; /* index into lbl_1_data_1278 the prop steers to (fn_1_E450) */
    /* 0x428 */ u8 unk428[0x434 - 0x428];
    /* 0x434 */ Vec headPos; /* point 50 * 3 ahead of pos along rotY, the shadow model sits there */
    /* 0x440 */ Vec prevHead; /* headPos of the previous frame */
    /* 0x44C */ Mtx mtx; /* orientation matrix of the quaternion */
    /* 0x47C */ u8 unk47C[0x4AC - 0x47C];
    /* 0x4AC */ Quaternion quat; /* orientation, identity at spawn */
    /* 0x4BC */ u8 unk4BC[0x4D0 - 0x4BC];
    /* 0x4D0 */ s32 shadowMdl[2]; /* shadow models, positioned under the prop */
    /* 0x4D8 */ u8 unk4D8[0x4DC - 0x4D8];
    /* 0x4DC */ u32 visMask; /* camera mask after fn_1_23F4 */
    /* 0x4E0 */ u8 unk4E0[0x508 - 0x4E0];
} M742PROP; /* size 0x508 */

/* Patrol and jumping prop work (fn_1_D728 / fn_1_D8A0, fn_1_C324 / fn_1_C9C0): the M742PROP header, then the walk state behind startPos. */
typedef struct M742Patrol_s {
    /* 0x000 */ u8 unk000[0x3FC];
    /* 0x3FC */ s32 index; /* bit 0 = team side, index >> 1 = slot */
    /* 0x400 */ s32 frameCount;
    /* 0x404 */ Vec startPos;
    /* 0x410 */ s32 started; /* set once the game reached MgSeq mode 6 */
    /* 0x414 */ u32 state;
    /* 0x418 */ u8 unk418[4];
    /* 0x41C */ s32 count; /* walk frames */
    /* 0x420 */ s32 timer;
    /* 0x424 */ s32 laps; /* odd laps walk back from the far point */
    /* 0x428 */ u8 unk428[4];
    /* 0x42C */ f32 angle; /* heading to turn to */
    /* 0x430 */ f32 baseAngle;
    /* 0x434 */ Vec target; /* walk target; target.y is the jump height of fn_1_C9C0 */
    /* 0x440 */ u8 unk440[0x4D0 - 0x440];
    /* 0x4D0 */ s32 model[2]; /* splash models of fn_1_C9C0 */
    /* 0x4D8 */ s32 sePlayed;
    /* 0x4DC */ u32 visMask;
} M742PATROL;

/* Floor marker record drawn by fn_1_F2DC (a translucent disc around a position). */
typedef struct M742FxRec_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u8 unk4[4];
    /* 0x08 */ f32 radius;
    /* 0x0C */ Vec *position;
    /* 0x10 */ Vec *offset;
} M742FxRec;

/* Hook data of the disc models (one record pointer per slot). */
typedef struct M742FxSlots_s {
    /* 0x00 */ M742FxRec *rec[4];
} M742FxSlots; /* size 0x10 */

/* Hud sprite object work (bss_FB8, created by fn_1_FB30, 0x38 bytes). */
typedef struct M742Hud_s {
    /* 0x00 */ u8 unk0[0x8];
    /* 0x08 */ f32 scale;
    /* 0x0C */ s32 group; /* sprite group id */
    /* 0x10 */ s32 height; /* sprite height, fn_1_FEFC scales it */
    /* 0x14 */ Vec pos[3]; /* x, y of each of the three sprites */
} M742HUD; /* size 0x38 */

/* ColMap actor slot table (bss_FC0, created by fn_1_10010, 0xC8 bytes): 30 body slots then 20 effect slots. */
typedef struct M742ColWork_s {
    /* 0x00 */ void *body[30];
    /* 0x78 */ void *extra[20];
} M742COLWORK; /* size 0xC8 */

/* Light color and fog table passed to fn_1_2838 (data_6C). */
typedef struct M742Setup_s {
    /* 0x00 */ GXColor color;
    /* 0x04 */ M742FOG fog;
    /* 0x1C */ s32 end;
    /* 0x20 */ s32 pad[5];
} M742SETUP; /* size 0x34 */

/* Camera pose: position, rotation (degrees) and zoom (fn_1_13D4 interpolates two of them). */
typedef struct M742CamState_s {
    Vec pos;
    Vec rot;
    f32 zoom;
} M742CAMSTATE;

typedef void (*M742HITFUNC)(M742BODY *self, M742BODY *other);

/* Circular boundary (body view): center at 0x24, radius at 0x30, dir 0 keeps bodies outside, else inside. */
typedef struct M742Ring_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M742RING;

/* One segment of a wall path: the point at 0 (next != 0 if a next point follows) and its derived data. */
typedef struct M742PathSeg_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 next;
    /* 0x10 */ f32 scale; /* how much of the push is added to the body velocity (fn_1_111F4) */
    /* 0x14 */ Vec mid; /* midpoint to the next point */
    /* 0x20 */ f32 dist; /* projection of (pos - mid) onto the segment normal */
    /* 0x24 */ f32 sinA;
    /* 0x28 */ f32 cosA;
    /* 0x2C */ f32 sinB;
    /* 0x30 */ f32 cosB;
} M742PATHSEG; /* size 0x34 */

/* Wall path body (view): the axis pair is chosen by axis (tables data_12D8 and data_12E4). */
typedef struct M742Path_s {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ OMOBJ *obj; /* owner of the wall */
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 axis;
    /* 0x28 */ s32 ready; /* segments precomputed */
    /* 0x2C */ s32 loop;
    /* 0x30 */ M742PATHSEG *seg;
    /* 0x34 */ M742PATHSEG *hitSeg; /* last segment that pushed the body */
    /* 0x38 */ s32 count;
    /* 0x3C */ Vec push; /* total displacement applied to the body */
} M742PATH;

/* Collision body with the ColMap hit record behind it (m742 bodies are 0x4C bytes, hit info at 0xA8). */
typedef struct M742BodyExt_s {
    /* 0x00 */ M742BODY body;
    /* 0x4C */ s32 unk4C;
    /* 0x50 */ u8 unk50[4];
    /* 0x54 */ s32 colEnable;
    /* 0x58 */ s32 snap; /* nonzero: lowered 5 units for the ColMap step */
    /* 0x5C */ s32 colId;
    /* 0x60 */ M742COLPARAM param;
    /* 0x90 */ u8 unk90[0xA8 - 0x90];
    /* 0xA8 */ void *hitObj; /* object stood on this frame */
    /* 0xAC */ void *grounded; /* nonzero while resting on something */
} M742BODYEXT;

/* Static stage collision body (fn_1_B8B0 table, 8 of them in lbl_1_bss_668). */
typedef struct M742StageBody_s {
    /* 0x00 */ M742BODYEXT ext;
    /* 0xB0 */ u8 unkB0[0xE8 - 0xB0];
} M742STAGEBODY;

/* Floating point classification (NaN and infinity checks of a push vector). */
#define M742_HI(x) (*(int *)&(x))

static inline s32 M742FpClassify(f32 value)
{
    switch (M742_HI(value) & 0x7F800000) {
        case 0x7F800000:
            if ((M742_HI(value) & 0x007FFFFF) != 0) {
                return 1;
            }
            return 2;
        case 0:
            if ((M742_HI(value) & 0x007FFFFF) != 0) {
                return 5;
            }
            return 3;
    }
    return 4;
}

#define M742_ISNAN(x) (M742FpClassify(x) == 1)
#define M742_ISINF(x) (M742FpClassify(x) == 2)

static inline s32 M742VecInvalid(Vec *v)
{
    return M742_ISNAN(v->x) || M742_ISINF(v->x) || M742_ISNAN(v->y) || M742_ISINF(v->y) || M742_ISNAN(v->z)
        || M742_ISINF(v->z);
}


/* One contact record of a collision actor. */
typedef struct M742Hit_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ u16 mesh;
    /* 0x1E */ u8 unk1E[0x28 - 0x1E];
} M742HIT; /* size 0x28 */

typedef struct M742ColActor_s {
    /* 0x00 */ M742COLPARAM param;
    /* 0x30 */ u32 flags;
    /* 0x34 */ u8 unk34[0x50 - 0x34];
    /* 0x50 */ s16 hitIdx;
    /* 0x54 */ M742HIT hit[1];
} M742COLACTOR;

/* ColMap body as seen by the body table: kind 0 is a dynamic body that has a ColMap actor (overlays the actor work
 * past M742BODY), kind 0xC is a static collision mesh (meshId, mask and model). */
typedef struct M742ColBody_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ s32 kind;
    /* 0x14 */ s32 obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ union {
        s32 meshId; /* static */
        void (*hit)(struct M742ColBody_s *self, struct M742ColBody_s *other); /* dynamic */
    } u;
    /* 0x28 */ s32 mask; /* static */
    /* 0x2C */ s32 model; /* static */
    /* 0x30 */ u8 unk30[0x54 - 0x30];
    /* 0x54 */ s32 colEnable; /* dynamic */
    /* 0x58 */ u8 unk58[4];
    /* 0x5C */ s32 colId;
    /* 0x60 */ M742COLPARAM param;
    /* 0x90 */ u8 unk90[0xA8 - 0x90];
    /* 0xA8 */ s32 hitObj;
    /* 0xAC */ u8 unkAC[4];
    /* 0xB0 */ u16 hitMesh;
    /* 0xB4 */ Vec hitA;
    /* 0xC0 */ Vec hitB;
    /* 0xCC */ u32 hitFlags;
} M742COLBODY;

/* ColMap body table (bss_FC0 work): 30 dynamic slots then 20 static slots. */
typedef struct M742ColTable_s {
    M742COLBODY *dyn[30];
    M742COLBODY *stat[20];
} M742COLTABLE; /* size 0xC8 */

extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M742COLACTOR *ColMapActorGetSafe(s32 id);
extern void fn_800821B0(void);
extern void ColMapActorExec(void);
extern void ColMapActorPosSet(Vec *pos, s32 id);
extern void ColMapActorPosGet(Vec *pos, s32 id);
extern void ColMapActorParamSet(M742COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);
extern void Hu3DLayerHookSet(s16 layerNo, void (*hook)(s16 layer));
extern void GXSetFog(GXFogType type, f32 startz, f32 endz, f32 nearz, f32 farz, GXColor color);

/* Data and rodata objects, in address order (types still unknown for most). */
extern u8 lbl_1_rodata_48[0x2C];
extern u8 lbl_1_rodata_74[0x2C];
extern u8 lbl_1_rodata_130[0x40];
extern u8 lbl_1_rodata_1B8[0x18];
extern u8 lbl_1_rodata_200[0x10];
extern u8 lbl_1_rodata_498[0x30];
extern u8 lbl_1_rodata_4C8[0x38];
extern u8 lbl_1_rodata_500[0x38];
extern u8 lbl_1_rodata_538[0x48];
extern u8 lbl_1_rodata_580[0x48];
extern u8 lbl_1_rodata_5C8[0x48];
extern OMCAMERAVIEW lbl_1_data_0[3];
extern Vec lbl_1_data_54;
extern Vec lbl_1_data_60;
extern M742SETUP lbl_1_data_6C;
extern s32 lbl_1_data_A0[18];
extern MGSEQPARAM lbl_1_data_E8;
extern u8 lbl_1_data_12C[0xC];
extern s32 lbl_1_data_138[4];
extern s32 lbl_1_data_148[4];
extern Vec lbl_1_data_158;
extern GXColor lbl_1_data_164;
extern u8 lbl_1_data_168[0x20];
extern M742MOTION lbl_1_data_188[8];
extern u8 lbl_1_data_1E8[0x30];
extern u8 lbl_1_data_218[0x10];
extern Vec lbl_1_data_228[4]; /* start positions when fn_1_2614 says the team won */
extern Vec lbl_1_data_258[4];
extern f32 lbl_1_data_288[4]; /* start headings */
extern u8 lbl_1_data_298[0x64];
extern u8 lbl_1_data_2FC[0x24];
extern u8 lbl_1_data_320[0xC];
extern u8 lbl_1_data_32C[0x40];
extern u8 lbl_1_data_38C[0x90];
extern u8 lbl_1_data_41C[0x6C];
extern u8 lbl_1_data_488[0x6C];
extern u8 lbl_1_data_4F4[0x6C];
extern Vec *lbl_1_data_560[4];
extern s32 lbl_1_data_570[4];
extern u8 lbl_1_data_580[0x54];
extern u8 lbl_1_data_5D4[0x54];
extern u8 lbl_1_data_628[0x60];
extern u8 lbl_1_data_688[0xC];
extern u8 lbl_1_data_694[0xC];
extern u8 lbl_1_data_6A0[0xC];
extern M742DESC lbl_1_data_6AC[9];
extern u8 lbl_1_data_838[0x270];
extern u8 lbl_1_data_AA8[0x30C];
extern u8 lbl_1_data_DB4[0xD0];
extern u8 lbl_1_data_E84[0xD0];
extern u8 lbl_1_data_F54[0xD0];
extern u8 lbl_1_data_1024[0xC];
extern u8 lbl_1_data_1030[0x30];
extern u8 lbl_1_data_1060[0x30];
extern u8 lbl_1_data_1090[0x10];
extern u8 lbl_1_data_10D8[0xC];
extern u8 lbl_1_data_10E4[0xD0];
extern u8 lbl_1_data_11B4[0x24];
extern u8 lbl_1_data_11D8[0xC];
extern u8 lbl_1_data_11E4[0x24];
extern u8 lbl_1_data_1208[0x24];
extern u8 lbl_1_data_122C[0xC];
extern u8 lbl_1_data_1254[0xC];
extern u8 lbl_1_data_1260[0xC];
extern u8 lbl_1_data_126C[0xC];
extern u8 lbl_1_data_1278[0x54];
extern u8 lbl_1_data_12CC[0xC];
extern u32 lbl_1_data_12D8[3];
extern u32 lbl_1_data_12E4[3];

/* Prototypes, in address order. */
void ObjectSetup(void);
void fn_1_370(s16 mode, s16 frame);
void fn_1_3AC(s16 mode, s16 frame);
void fn_1_570(s16 mode, s16 frame);
void fn_1_5D0(s16 mode, s16 frame);
void fn_1_630(s16 mode, s16 frame);
void fn_1_85C(s16 mode, s16 frame);
void fn_1_928(s16 mode, s16 frame);
void fn_1_BF0(s16 mode, s16 frame);
void fn_1_CC8(s16 mode, s16 frame);
void fn_1_D00(void);
s32 fn_1_D2C(s16, s16);
void fn_1_D50(void);
s32 fn_1_D8C(void);
void fn_1_DCC(void);
s32 fn_1_E00(void);
void fn_1_E38(u32 mask, f32 x, f32 y, f32 z, f32 radius);
s32 fn_1_EA0(s32 a0, s32 a1, Vec *a2);
void fn_1_F5C(u32 mask, f32 x, f32 y, f32 z, f32 radius);
void fn_1_13B0(void);
void fn_1_13D4(M742CAMSTATE *a, M742CAMSTATE *b, M742CAMSTATE *out, f32 t);
void fn_1_1494(OMOBJ *obj, s32 mask, s32 cam);
s32 fn_1_2134(s32 idx);
void fn_1_214C(s32 idx);
void fn_1_2168(s32 idx);
s32 fn_1_2184(void);
s32 fn_1_2194(s32 idx);
s32 fn_1_21B0(s32 idx);
s32 fn_1_21CC(s32 cam, Vec *pos);
s32 fn_1_2288(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz);
u32 fn_1_23F4(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz);
s32 fn_1_25DC(void);
s32 fn_1_25FC(s32 idx);
s32 fn_1_2614(u32 idx);
void fn_1_26D0(s32 idx, s32 arg1, s32 arg2);
void fn_1_2700(s32 idx);
s32 fn_1_2720(void);
void fn_1_2770(HUPROCESS *objman);
void fn_1_2830(void);
void fn_1_2834(OMOBJ *obj);
void fn_1_2838(HUPROCESS *objman, Vec *pos, Vec *target, M742SETUP *setup);
void fn_1_2940(OMOBJ *obj);
void fn_1_2998(void);
void fn_1_29FC(s32 model, void *lightInfo, s32 arg);
void fn_1_2AB0(void (*func)(OMOBJ *obj));
void fn_1_2AD8(Vec *pos);
void fn_1_2B40(Vec *dir);
Vec *fn_1_2BA8(void);
void fn_1_2BD0(s32 r, s32 g, s32 b, s32 a);
void fn_1_2C54(HUPROCESS *objman, M742FOG *table);
void fn_1_2D54(OMOBJ *obj);
void fn_1_2DAC(s16 layer);
void fn_1_2EA0(void (*func)(OMOBJ *obj));
void fn_1_2EE0(f32 scale);
void fn_1_2F20(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
void fn_1_328C(OMOBJ *obj);
void fn_1_34A0(OMOBJ *obj, s32 a1, s32 a2);
void fn_1_3598(OMOBJ *obj, s32 a1, s32 a2);
void fn_1_397C(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size);
s32 fn_1_3B28(u32 mask);
u32 fn_1_3B6C(void);
M742CAM *fn_1_3B94(u32 mask);
void fn_1_3C24(M742CAMFUNC func);
void fn_1_3C4C(u32 mask, f32 aspect);
void fn_1_3CC0(s32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_3E88(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_3F08(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_3F88(f32 v);
void fn_1_3FB8(Vec *dir);
Vec *fn_1_4008(void);
void fn_1_4038(u8 r, u8 g, u8 b);
void fn_1_4070(s32 mask, void *data);
void fn_1_4128(s32 mask);
s32 fn_1_45C8(u32 mask);
f64 fn_1_464C(u32 mask, M742FITPARAMS *params, M742VP *spheres, s32 count, Vec *out);
void fn_1_4BC4(HUPROCESS *objman, void *table);
void fn_1_4C60(OMOBJ *obj);
void fn_1_4CC8(OMOBJ *obj);
void fn_1_4D20(OMOBJ *obj);
void fn_1_4DF0(void (*hook)(OMOBJ *obj));
void fn_1_4E30(f32 x);
s32 fn_1_4E5C(s32 mask, f32 x);
s32 fn_1_4F78(Vec *pos);
s32 fn_1_4FA4(s32 mask, Vec *pos);
s32 fn_1_5198(Vec *pos);
s32 fn_1_51C4(s32 mask, Vec *pos);
void fn_1_5428(s32 effect, Vec *pos);
s32 fn_1_545C(s32 mask, s32 effect, Vec *pos);
void fn_1_58FC(s32 effect, Vec *pos);
s32 fn_1_5930(s32 mask, s32 effect, Vec *pos);
void fn_1_5B70(s32 effect, Vec *pos, s32 panOn, s32 volOn);
s32 fn_1_5BB4(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_60B0(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_60FC(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_6174(void);
s32 fn_1_61CC(s32 key);
s32 fn_1_6250(s32 dataNum);
s32 fn_1_6358(s32 model, s32 dataNum);
f32 fn_1_6468(f32 a, f32 b, f32 t);
f32 fn_1_6584(f32 a, f32 b);
f32 fn_1_6638(Vec *a, Vec *b);
f32 fn_1_66D4(Vec *a, Vec *b);
f32 fn_1_67D0(Vec *a, Vec *b);
void fn_1_693C(Vec *a, Vec *b, f32 t, Vec *out);
s32 fn_1_6994(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
void fn_1_6D00(HUPROCESS *objman);
void fn_1_6EE8(void);
void fn_1_6F0C(OMOBJ *obj);
void fn_1_6F5C(OMOBJ *obj);
void fn_1_700C(OMOBJ *obj);
void fn_1_713C(OMOBJ *obj);
void fn_1_7140(M742CHAR *work);
void fn_1_7224(OMOBJ *obj);
void fn_1_7854(OMOBJ *obj);
s32 fn_1_799C(M742CHAR *work);
s32 fn_1_7A34(M742CHAR *work);
s32 fn_1_7E94(M742CHAR *work);
s32 fn_1_808C(M742CHAR *work);
void fn_1_81A4(OMOBJ *obj);
void fn_1_875C(OMOBJ *obj, s32 effect);
void fn_1_87D0(OMOBJ *obj);
void fn_1_88B8(M742CHAR *work);
void fn_1_88D4(M742CHAR *work, s32 motion, f32 speed);
void fn_1_88E0(M742CHAR *work, s32 motion, f32 speed);
void fn_1_892C(OMOBJ *obj);
void fn_1_8994(OMOBJ *obj, s32 motion);
s32 fn_1_8B30(OMOBJ *obj);
void fn_1_8BBC(M742CHAR *work);
void fn_1_9148(M742CHAR *work);
s32 fn_1_958C(M742BODY *self, M742BODY *other);
void fn_1_96B4(M742CHAR *work);
s32 fn_1_A26C(Vec *pos);
s32 fn_1_A2B4(Vec *pos);
void fn_1_A2DC(Vec *pos, Vec *out, s32 dir, s32 idx);
void fn_1_A3B0(Vec *pos, Vec *out, s32 dir, s32 idx);
s32 fn_1_A520(M742CHAR *work);
f32 fn_1_A5C0(M742CHAR *work, Vec *target);
s32 fn_1_A660(M742CHAR *work);
s32 fn_1_A804(M742CHAR *work);
void fn_1_A9D8(M742CHAR *work);
void fn_1_AA0C(M742CHAR *work, s32 model);
void *fn_1_ABC4(u32 searchKey, void *excludedWork, Vec *targetPosition,
                f32 heading, f32 angleLimit, f32 distanceLimit, s32 returnNearest);
s32 fn_1_AF18(s32 a0);
void fn_1_AF98(HUPROCESS *objman);
void fn_1_B080(void);
void fn_1_B084(OMOBJ *obj);
void fn_1_B0B0(OMOBJ *obj);
void fn_1_B0C4(HUPROCESS *objman, M742DESC *desc);
void fn_1_B31C(OMOBJ *obj);
OMOBJ *fn_1_B370(s32 a0, s32 a1);
void fn_1_B3F8(OMOBJ *obj, s32 a1);
s32 fn_1_B570(OMOBJ *obj);
void fn_1_B604(OMOBJ *obj);
void fn_1_B704(OMOBJ *obj);
void fn_1_B840(OMOBJ *obj);
void fn_1_B844(OMOBJ *obj);
void fn_1_B8AC(OMOBJ *obj);
void fn_1_B8B0(OMOBJ *obj);
void fn_1_BBF0(OMOBJ *obj);
void fn_1_BC28(OMOBJ *obj);
void fn_1_BE3C(OMOBJ *obj);
void fn_1_C320(OMOBJ *obj);
void fn_1_C324(OMOBJ *obj);
void fn_1_C770(OMOBJ *obj);
void fn_1_C9C0(OMOBJ *obj);
void fn_1_D5C4(OMOBJ *obj);
void fn_1_D728(OMOBJ *obj);
void fn_1_D8A0(OMOBJ *obj);
void fn_1_DFE8(OMOBJ *obj);
void fn_1_E130(OMOBJ *obj);
void fn_1_E2E4(OMOBJ *obj);
void fn_1_E450(OMOBJ *obj);
void fn_1_E7DC(OMOBJ *obj);
void fn_1_ED18(s32 charNo, Vec *pos, Vec *rot);
void fn_1_EE00(HUPROCESS *objman);
void fn_1_EEB0(void);
void fn_1_EEB4(OMOBJ *obj);
void fn_1_EEB8(OMOBJ *obj);
void fn_1_F004(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix);
void fn_1_F218(OMOBJ *obj);
void fn_1_F2DC(HU3D_MODEL *model, Mtx *view);
void fn_1_F5EC(s32 idx, Vec *pos, Vec *vel);
void fn_1_F6B0(s32 idx, Vec *pos, f32 spreadRange, f32 spreadMin, f32 heightRange, s32 count);
void fn_1_FA88(void *a0);
void fn_1_FB30(HUPROCESS *objman);
void fn_1_FBB8(void);
void fn_1_FBBC(OMOBJ *obj);
void fn_1_FBF8(OMOBJ *obj);
void fn_1_FC20(OMOBJ *obj);
void fn_1_FDDC(OMOBJ *obj);
s32 fn_1_FEA4(void);
f32 fn_1_FEFC(f32 scale);
void fn_1_FF64(s32 a0, Vec *pos);
void fn_1_10010(HUPROCESS *objman);
void fn_1_10098(void);
void fn_1_1009C(OMOBJ *obj);
void fn_1_100D8(OMOBJ *obj);
void fn_1_10290(OMOBJ *obj);
s32 fn_1_10AC4(M742BODY *a, M742BODY *b);
s32 fn_1_10F14(M742BODY *body, M742RING *ring);
s32 fn_1_111F4(M742BODYEXT *body, M742PATH *path);
s32 fn_1_11728(M742BODY *body, M742PATH *path);
void fn_1_11CBC(M742PATH *path);
void fn_1_11E94(M742COLACTOR *actor, M742COLBODY *body);
s32 fn_1_11FCC(void *body);
s32 fn_1_12044(void *body);
void fn_1_120BC(s32 idx);
void *fn_1_12120(s32 idx);
void *fn_1_12190(s32 a0, s32 a1);

/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_FC0;
OMOBJ *lbl_1_bss_FB8;
HUPROCESS *lbl_1_bss_FB4;
OMOBJ *lbl_1_bss_FB0;
OMOBJ *lbl_1_bss_FA8[2];
OMOBJ *lbl_1_bss_DA8[0x80];
u8 lbl_1_bss_668[0x740];
OMOBJ *lbl_1_bss_664;
OMOBJ *lbl_1_bss_654[4];
M742CHAR *lbl_1_bss_644[4];
s32 lbl_1_bss_640;
OMOBJ *lbl_1_bss_638[2];
OMOBJ *lbl_1_bss_634;
OMOBJ *lbl_1_bss_630;
OMOBJ *lbl_1_bss_62C;
OMOBJ *lbl_1_bss_628;
s32 lbl_1_bss_4E8[0x50];
s32 lbl_1_bss_3A8[0x50];
HUPROCESS *lbl_1_bss_3A4;
s32 lbl_1_bss_3A0;
MGTIMER *lbl_1_bss_39C;
s32 lbl_1_bss_398;
s32 lbl_1_bss_394;
s32 lbl_1_bss_390;
s32 lbl_1_bss_38C;
s32 lbl_1_bss_388;
s32 lbl_1_bss_384;
s32 lbl_1_bss_380;
s32 lbl_1_bss_37C;
s32 lbl_1_bss_36C[4];
s32 lbl_1_bss_35C[4];
s32 lbl_1_bss_34C[4];
s32 lbl_1_bss_33C[4];
s32 lbl_1_bss_338[1];
s32 lbl_1_bss_334;
s32 lbl_1_bss_330;
f32 lbl_1_bss_32C;
f32 lbl_1_bss_328;
s32 lbl_1_bss_324;
s32 lbl_1_bss_320;
M742VP lbl_1_bss_190[20];
M742VP lbl_1_bss_0[20];

/* Minigame sequence parameters (data_E8). */
MGSEQPARAM lbl_1_data_E8
    = { 0, 1, fn_1_370, fn_1_3AC, fn_1_570, fn_1_630, fn_1_85C, fn_1_928, fn_1_BF0, fn_1_CC8, (MGSEQFUNC)fn_1_D00 };

void ObjectSetup(void)
{
    s32 i;

    for (i = 0; i < 1; i++) {
        lbl_1_bss_338[i] = 0;
    }
    lbl_1_bss_380 = 0;
    lbl_1_bss_37C = -1;
    lbl_1_bss_390 = 0;
    lbl_1_bss_38C = -1;
    lbl_1_bss_388 = -1;
    lbl_1_bss_334 = 0;
    lbl_1_bss_330 = 0;
    lbl_1_bss_32C = 640.0f;
    lbl_1_bss_328 = 640.0f;
    fn_1_13B0();
    for (i = 0; i < 4; i++) {
        lbl_1_bss_36C[i] = 0;
        lbl_1_bss_35C[i] = -1;
    }
    lbl_1_bss_3A4 = omInitObjMan(0x78, 0x2000);
    omGameSysInit(lbl_1_bss_3A4);
    MgSeqCreate(&lbl_1_data_E8);
    MgSeqModeHookAdd(4, fn_1_5D0);
    lbl_1_bss_3A0 = 0;
    lbl_1_bss_39C = MgTimerCreate(1);
    lbl_1_bss_384 = GWMgRecordGet(8);
    MgTimerParamSet(lbl_1_bss_39C, 0, 0x4650, lbl_1_bss_384);
    fn_1_2770(lbl_1_bss_3A4);
    fn_1_2838(lbl_1_bss_3A4, &lbl_1_data_54, &lbl_1_data_60, &lbl_1_data_6C);
    fn_1_2F20(lbl_1_bss_3A4, 3, 45.0f, 20.0f, 20000.0f, 0.0f, lbl_1_data_0);
    fn_1_3C24(fn_1_1494);
    fn_1_4BC4(lbl_1_bss_3A4, lbl_1_data_A0);
    fn_1_FB30(lbl_1_bss_3A4);
    fn_1_10010(lbl_1_bss_3A4);
    fn_1_6D00(lbl_1_bss_3A4);
    fn_1_AF98(lbl_1_bss_3A4);
    fn_1_EE00(lbl_1_bss_3A4);
}

void fn_1_370(s16 mode, s16 frame)
{
    if (fn_1_D2C(mode, frame) == 0) {
        MgSeqModeNext();
    }
}

void fn_1_3AC(s16 mode, s16 frame)
{
    if (fn_1_D2C(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_398 = 0;
    }
    switch (lbl_1_bss_398) {
    case 0:
        lbl_1_bss_398++;
        lbl_1_bss_394 = 0;
        MgTimerRecordDispOn(lbl_1_bss_39C);
        MgSeqModeChangeOff();
        break;
    case 1:
        if (++lbl_1_bss_394 < 60) {
            break;
        }
        lbl_1_bss_398++;
        lbl_1_bss_394 = 0;
        lbl_1_bss_334 = 1;
        if (lbl_1_bss_388 == -1) {
            lbl_1_bss_388 = HuAudFXPlay(0x643);
        }
        /* fallthrough */
    case 2:
        if (lbl_1_bss_330 == 0) {
            break;
        }
        lbl_1_bss_398++;
        lbl_1_bss_394 = 0;
        /* fallthrough */
    case 3:
        if (++lbl_1_bss_394 >= 30) {
            MgSeqModeNext();
        }
        break;
    }
}

void fn_1_570(s16 mode, s16 frame)
{
    if (fn_1_D2C(mode, frame) == 0 && lbl_1_bss_38C == -1) {
        lbl_1_bss_38C = HuAudBGMPlay(0x3C);
    }
}

void fn_1_5D0(s16 mode, s16 frame)
{
    if (fn_1_D2C(mode, frame) == 0 && frame == 0) {
        MgTimerModeOnSet(lbl_1_bss_39C, 0);
    }
}

void fn_1_CC8(s16 mode, s16 frame)
{
    if (fn_1_D2C(mode, frame) != 0) {
        return;
    }
}

/* Mode 6 (winner): each winning player gets 10 bonus coins unless flag 0x10010 is set. */
void fn_1_630(s16 mode, s16 frame)
{
    s32 flag = 0;
    s32 i;
    Vec pos;

    if (fn_1_D2C(mode, frame) != 0) {
        return;
    }

    for (i = 0; i < 2; i++) {
        fn_1_ED18(i, &pos, 0);
        if (pos.z < -5400.0) {
            flag = 1;
            lbl_1_bss_37C = i;
            MgTimerModeOffSet(lbl_1_bss_39C);
            if (fn_1_AF18(lbl_1_bss_37C) != 0) {
                s32 t = MgTimerValueGet(lbl_1_bss_39C);
                if (t < lbl_1_bss_384) {
                    lbl_1_bss_384 = t;
                    lbl_1_bss_380 = 1;
                    MgSeqRecordSet(t);
                    GWMgRecordSet(8, t);
                }
            }
            break;
        }
    }

    if ((MGTIMER *)lbl_1_bss_3A0 != NULL && MgTimerDoneCheck((MGTIMER *)lbl_1_bss_3A0) != 0) {
        flag = 1;
    }

    if (flag != 0) {
        if ((MGTIMER *)lbl_1_bss_3A0 != NULL) {
            MgTimerModeOffSet((MGTIMER *)lbl_1_bss_3A0);
        }
        MgSeqModeNext();
    } else if ((MGTIMER *)lbl_1_bss_3A0 == NULL && (0x4650 - frame) == 0x708) {
        lbl_1_bss_3A0 = (s32)MgTimerCreate(0);
        MgTimerParamSet((MGTIMER *)lbl_1_bss_3A0, 0x708, 0, 0);
        MgTimerPosSet((MGTIMER *)lbl_1_bss_3A0, 288.0f, 419.0f);
        MgTimerModeOnSet((MGTIMER *)lbl_1_bss_3A0, 0);
    }
}

void fn_1_85C(s16 mode, s16 frame)
{
    if (fn_1_D2C(mode, frame) == 0 && frame == 0) {
        MgTimerModeOffSet(lbl_1_bss_39C);
        if ((MGTIMER *)lbl_1_bss_3A0 != NULL) {
            MgTimerModeOffSet((MGTIMER *)lbl_1_bss_3A0);
            MgTimerRecordDispOff((MGTIMER *)lbl_1_bss_3A0);
        }
        if (lbl_1_bss_38C != -1) {
            HuAudSStreamFadeOut(lbl_1_bss_38C, 1000);
            lbl_1_bss_38C = -1;
        }
    }
}

void fn_1_928(s16 mode, s16 frame)
{
    s16 win;
    s32 i;
    s32 next;
    extern s16 MgSeqWinSet(s16, s16, s16, s16);

    next = 0;
    if (fn_1_D2C(mode, frame) == 0) {
        if (frame == 0) {
            lbl_1_bss_398 = 0;
            for (i = 0; i < 4; i++) {
                if (lbl_1_bss_37C == lbl_1_bss_34C[i]) {
                    lbl_1_bss_35C[i] = lbl_1_bss_33C[i];
                }
            }
            win = MgSeqWinSet((s16)lbl_1_bss_35C[0], (s16)lbl_1_bss_35C[1], (s16)lbl_1_bss_35C[2],
                              (s16)lbl_1_bss_35C[3]);
        }

        switch (lbl_1_bss_398) {
        case 0:
            lbl_1_bss_398++;
            lbl_1_bss_394 = 0;
            /* fall through */
        case 1:
            lbl_1_bss_398++;
            fn_1_D50();
            /* fall through */
        case 2:
            if (fn_1_D8C() != 0) {
                break;
            }
            lbl_1_bss_398++;
            lbl_1_bss_394 = 0;
            lbl_1_bss_390 = 1;
            break;
        case 3:
            fn_1_DCC();
            lbl_1_bss_398++;
            /* fall through */
        case 4:
            if (fn_1_E00() != 0) {
                break;
            }
            lbl_1_bss_398++;
            lbl_1_bss_394 = 0;
            /* fall through */
        case 5:
            if (lbl_1_bss_380 != 0) {
                break;
            }
            lbl_1_bss_398++;
            next = 1;
            break;
        case 6:
            break;
        }

        if (frame == 0x5A) {
            if (lbl_1_bss_380 != 0) {
                if (_CheckFlag(0x10010) == 0) {
                    MgTimerRecordSet(lbl_1_bss_39C, lbl_1_bss_384);
                }
            }
        }

        if (next != 0) {
            MgSeqModeNext();
        }
    }
}

void fn_1_BF0(s16 mode, s16 frame)
{
    s32 i;
    s16 newCoin;
    s16 coin;

    if (fn_1_D2C(mode, frame) == 0 && frame == 0) {
        for (i = 0; i < 4; i++) {
            if (lbl_1_bss_35C[i] >= 0) {
                coin = GwPlayer[i].mgCoinBonus;
                newCoin = coin + 10;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = newCoin;
                }
            }
        }
    }
}

void fn_1_D00(void)
{
    fn_1_B080();
    fn_1_6EE8();
    fn_1_10098();
    fn_1_FBB8();
}

s32 fn_1_D2C(s16, s16)
{
    fn_1_13B0();
    return 0;
}

void fn_1_D50(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}

s32 fn_1_D8C(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_214C(0);
    return 0;
}

void fn_1_DCC(void)
{
    WipeCreate(1, 5, 60);
    fn_1_2168(0);
}

s32 fn_1_E00(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}

#pragma auto_inline off
void fn_1_E38(u32 mask, f32 x, f32 y, f32 z, f32 radius)
{
    M742VP *vp;

    if (lbl_1_bss_324 < 20) {
        vp = &lbl_1_bss_190[lbl_1_bss_324++];
        vp->mask = mask;
        vp->x = x;
        vp->y = y;
        vp->z = z;
        vp->radius = radius;
    }
}
#pragma auto_inline reset

static inline s32 fn_1_F5C_onscreen(s32 cam, Vec *pos)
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

/* Registers a camera focus point (bss_0 list) when the circle around it is on screen for the camera. */
s32 fn_1_EA0(s32 a0, s32 a1, Vec *a2)
{
    Vec out;

    Hu3D3Dto2D(a2, (s16)a0, &out);
    if (out.x < 0.0) {
        return 0;
    }
    if (out.x > 576.0f) {
        return 0;
    }
    if (out.y < 0.0) {
        return 0;
    }
    if (out.y > 480.0f) {
        return 0;
    }
    return 1;
}

void fn_1_F5C(u32 mask, f32 x, f32 y, f32 z, f32 radius)
{
    M742CAM *cam;
    M742VP *vp;
    Vec p;
    s32 visible;

    if (lbl_1_bss_320 < 20) {
        cam = fn_1_3B94(mask);
        if (cam != NULL) {
            visible = 1;
            p.y = y;
            p.x = x;
            p.z = z;
            if (fn_1_F5C_onscreen(mask, &p) == 0) {
                p.x = x - radius;
                p.z = z - radius;
                if (fn_1_F5C_onscreen(mask, &p) == 0) {
                    p.x = x + radius;
                    p.z = z - radius;
                    if (fn_1_F5C_onscreen(mask, &p) == 0) {
                        p.x = x - radius;
                        p.z = z + radius;
                        if (fn_1_F5C_onscreen(mask, &p) == 0) {
                            p.x = x + radius;
                            p.z = z + radius;
                            if (fn_1_F5C_onscreen(mask, &p) == 0) {
                                visible = 0;
                            }
                        }
                    }
                }
            }
            if (visible != 0) {
                vp = &lbl_1_bss_0[lbl_1_bss_320++];
                vp->mask = mask;
                vp->x = x;
                vp->y = y;
                vp->z = z;
                vp->radius = radius;
            }
        }
    }
}

void fn_1_13B0(void)
{
    lbl_1_bss_324 = 0;
    lbl_1_bss_320 = 0;
}

/* Interpolates two camera poses (position, rotation, zoom). */
void fn_1_13D4(M742CAMSTATE *a, M742CAMSTATE *b, M742CAMSTATE *out, f32 t)
{
    fn_1_693C(&a->pos, &b->pos, t, &out->pos);
    out->rot.x = fn_1_6468(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_6468(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_6468(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}

/* Per camera update (camera manager hook): shadow setup once, the intro camera move from viewEnd to data_0[1]
 * and the split screen opening (bss_32C / bss_328 are the split x positions), then viewport, aspect, the camera fit
 * on the focus points and the shadow camera. */
void fn_1_1494(OMOBJ *obj, s32 mask, s32 cam)
{
    f32 sw;
    f32 w;
    f32 t;
    f32 h;
    f32 d;
    f32 x;
    f32 aw;
    f32 ah;
    f32 dist;
    f32 sh;
    f32 y;
    f32 cw;
    M742CAM *c;
    OMCAMERAVIEW *view;
    M742CAMWORK *work;
    OMCAMERAVIEW *start;
    s32 fit;
    s32 frames;
    M742FITPARAMS params;
    Mtx m;
    Mtx mx;
    Mtx my;
    Mtx mz;
    M742FITPARAMS shadowParams;
    Mtx m2;
    Mtx mx2;
    Mtx my2;
    Mtx mz2;
    Vec pos;
    Vec off;
    Vec rot;
    Vec shadowPos;
    Vec tmp;
    f32 shadowDist;

    fit = 0;
    sw = 640.0f;
    sh = 480.0f;
    frames = 240;
    work = obj->data;
    c = &work->cam[cam];
    view = &c->view;
    start = &c->viewEnd;
    x = 0.0f;
    y = 0.0f;
    w = sw;
    h = sh;
    switch (work->initDone) {
        case 0:
            work->initDone++;
            work->unkBA4 = 0;
            fn_1_3FB8((Vec *)lbl_1_data_12C);
            fn_1_3F88(5.0f);
            Hu3DShadowMultiCreate(work->unk8, 1.0f, 150000.0f, (s16)work->mask);
            Hu3DShadowMultiSizeSet(0x1E0, (s16)work->mask);
            Hu3DShadowMultiTPLvlSet(0.5f, (s16)work->mask);
            Hu3DShadowMultiColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b, (s16)work->mask);
    }
    switch (c->state) {
        case 0:
            c->state++;
            c->timer = 0;
            c->unkA0 = 0.01f;
        case 1:
            if (lbl_1_bss_334 == 0) {
                break;
            }
            c->state++;
            c->timer = 0;
        case 2:
            t = (f32)c->timer * (1.0 / (f32)frames);
            t = 0.5 + -0.5 * cos(M_PI * (180.0 * t) / 180.0);
            fn_1_693C(&start->center, &lbl_1_data_0[1].center, t, &view->center);
            view->rot.x = fn_1_6468(start->rot.x, lbl_1_data_0[1].rot.x, t);
            view->rot.y = fn_1_6468(start->rot.y, lbl_1_data_0[1].rot.y, t);
            view->rot.z = fn_1_6468(start->rot.z, lbl_1_data_0[1].rot.z, t);
            view->zoom = start->zoom + t * (lbl_1_data_0[1].zoom - start->zoom);
            if (++c->timer < frames) {
                break;
            }
            c->state++;
            c->timer = 0;
        case 3:
            lbl_1_bss_32C -= 4.0;
            lbl_1_bss_328 -= 4.0;
            if (lbl_1_bss_32C > 0.5 * sw) {
                break;
            }
            lbl_1_bss_32C = 0.5 * sw;
            lbl_1_bss_328 = 0.5 * sw;
            c->state++;
            c->timer = 0;
            c->fade = 0.0f;
        case 4:
            if ((c->fade += 0.05) >= 1.0) {
                c->fade = 1.0f;
                c->state++;
                c->timer = 0;
                lbl_1_bss_330 = 1;
            }
            d = 0.5 * fn_1_FEFC(c->fade);
            d -= 0.5;
            lbl_1_bss_32C = 0.5 * sw - d;
            lbl_1_bss_328 = 0.5 * sw + d;
            break;
        case 5:
            if (lbl_1_bss_390 == 0) {
                fit = 1;
                break;
            }
            c->state++;
            c->timer = 0;
            *view = lbl_1_data_0[2];
            switch (lbl_1_bss_37C) {
                case 0:
                    lbl_1_bss_32C = lbl_1_bss_328 = sw;
                    fn_1_FEFC(0.0f);
                    break;
                case 1:
                    lbl_1_bss_32C = lbl_1_bss_328 = 0.0f;
                    fn_1_FEFC(0.0f);
                    break;
            }
            break;
    }
    switch (mask) {
        case 1:
            w = lbl_1_bss_32C;
            break;
        case 2:
            x = (s32)lbl_1_bss_328;
            w = sw - x;
            break;
    }
    fn_1_3CC0(mask, x, y, w, h);
    if (w > 0.0) {
        if ((u32)mask == 1 || lbl_1_bss_390 != 0) {
            aw = 0.9f * w;
            ah = h;
        } else {
            cw = 640.0 - (f32)(s32)(320.0 + 0.5 * fn_1_FEA4());
            aw = 0.9f * cw;
            ah = 480.0f;
        }
        fn_1_3C4C(mask, aw / ah);
        if (fit != 0 && lbl_1_bss_324 > 0) {
            params = *(M742FITPARAMS *)lbl_1_rodata_48;
            params.fov = 0.017453292f * c->fov;
            params.width = w;
            params.height = h;
            PSMTXRotRad(mx, 'x', 0.017453292f * view->rot.x);
            PSMTXRotRad(my, 'y', 0.017453292f * view->rot.y);
            PSMTXRotRad(mz, 'z', 0.017453292f * view->rot.z);
            PSMTXConcat(my, mx, mx);
            PSMTXConcat(mx, mz, m);
            PSMTXMultVecSR(m, &params.direction, &params.direction);
            PSMTXMultVecSR(m, &params.up, &params.up);
            dist = fn_1_464C(mask, &params, lbl_1_bss_190, lbl_1_bss_324, &pos);
            PSVECScale(&params.direction, &off, dist);
            PSVECAdd(&pos, &off, &pos);
            view->center.x += 0.2 * c->unkA0 * (pos.x - view->center.x);
            view->center.y += 0.2 * c->unkA0 * (pos.y - view->center.y);
            view->center.z += 0.2 * c->unkA0 * (pos.z - view->center.z);
            view->zoom += 0.2 * c->unkA0 * (dist - view->zoom);
            if ((c->unkA0 += 0.01) > 1.0) {
                c->unkA0 = 1.0f;
            }
        }
        if (lbl_1_bss_320 > 0) {
            shadowParams = *(M742FITPARAMS *)lbl_1_rodata_74;
            rot.x = 90.0f;
            rot.y = 0.0f;
            rot.z = 0.0f;
            shadowParams.fov = 0.017453292f * work->unk8;
            shadowParams.width = w;
            shadowParams.height = h;
            PSMTXRotRad(mx2, 'x', 0.017453292f * rot.x);
            PSMTXRotRad(my2, 'y', 0.017453292f * rot.y);
            PSMTXRotRad(mz2, 'z', 0.017453292f * rot.z);
            PSMTXConcat(my2, mx2, mx2);
            PSMTXConcat(mx2, mz2, m2);
            PSMTXMultVecSR(m2, &shadowParams.direction, &shadowParams.direction);
            PSMTXMultVecSR(m2, &shadowParams.up, &shadowParams.up);
            shadowDist = fn_1_464C(mask, &shadowParams, lbl_1_bss_0, lbl_1_bss_320, &shadowPos);
            PSVECAdd(&shadowPos, &shadowParams.direction, &tmp);
            Hu3DShadowMultiPosSet(&shadowPos, &shadowParams.up, &tmp, (s16)mask);
        }
    }
}

#pragma push
#pragma dont_inline on
s32 fn_1_2134(s32 idx)
{
    return lbl_1_bss_338[idx];
}
#pragma pop
#pragma dont_inline reset

void fn_1_214C(s32 idx)
{
    lbl_1_bss_338[idx] = 1;
}

void fn_1_2168(s32 idx)
{
    lbl_1_bss_338[idx] = 0;
}

#pragma dont_inline on
s32 fn_1_2184(void)
{
    return lbl_1_bss_390;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_2194(s32 idx)
{
    return lbl_1_data_138[idx & 3];
}
#pragma dont_inline reset

#pragma auto_inline off
s32 fn_1_21B0(s32 idx)
{
    return lbl_1_data_148[idx & 3];
}
#pragma auto_inline reset

s32 fn_1_21CC(s32 cam, Vec *pos)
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

/* Returns 1 if any of 5 sample points of a box around pos is on screen for the camera. */
s32 fn_1_2288(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz)
{
    static const Vec offsets[5] = {
        { 0.0f, 0.0f, 0.0f }, { -1.0f, 1.0f, 1.0f }, { 1.0f, 1.0f, 1.0f }, { -1.0f, -1.0f, -1.0f }, { 1.0f, -1.0f, -1.0f },
    };
    M742CAM *c = fn_1_3B94(cam);
    const Vec *off = offsets;
    Vec p;
    s32 n = 5;
    s32 i;

    if (c != NULL) {
        for (i = 0; i < n; i++, off++) {
            p.x = pos->x + off->x * sx;
            p.y = pos->y + off->y * sy;
            p.z = pos->z + off->z * sz;
            if (fn_1_21CC(cam, &p) != 0) {
                return 1;
            }
        }
    }
    return 0;
}

#pragma auto_inline off
u32 fn_1_23F4(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz)
{
    u32 bit = 1;
    Vec p;
    s32 i;

    mask &= fn_1_3B6C();
    if (offset == NULL) {
        p = *pos;
    } else {
        PSVECAdd(pos, offset, &p);
    }
    for (i = 0; i < 16; i++, bit <<= 1) {
        if (bit & mask) {
            if (fn_1_2288(bit, &p, sx, sy, sz) == 0) {
                mask &= ~bit;
            }
        }
    }
    return mask;
}
#pragma auto_inline reset

s32 fn_1_25DC(void)
{
    return MgSeqTimerValueGet();
}

s32 fn_1_25FC(s32 idx)
{
    return lbl_1_bss_35C[idx];
}

#pragma dont_inline on
s32 fn_1_2614(u32 idx)
{
    s32 i;
    s32 ret;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_35C[i] >= 0) {
            break;
        }
    }
    if (i >= 4) {
        return 0;
    }
    for (i = 0; i < 4; i++) {
        if (idx == lbl_1_bss_34C[i]) {
            if (lbl_1_bss_35C[i] >= 0) {
                ret = 1;
            } else {
                ret = -1;
            }
            return ret;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_26D0(s32 idx, s32 arg1, s32 arg2)
{
    idx &= 3;
    lbl_1_bss_34C[idx] = arg1;
    lbl_1_bss_33C[idx] = arg2;
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_2700(s32 idx)
{
    idx &= 3;
    lbl_1_bss_36C[idx] = 1;
}
#pragma dont_inline reset

#pragma dont_inline on
s32 fn_1_2720(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_36C[i] == 0) {
            return 0;
        }
    }
    return 1;
}
#pragma dont_inline reset

void fn_1_2770(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_2834);
    lbl_1_bss_638[0] = obj;
    lbl_1_bss_634 = lbl_1_bss_630 = lbl_1_bss_62C = lbl_1_bss_628 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_6174();
}

void fn_1_2830(void)
{
}

void fn_1_2834(OMOBJ *obj)
{
}

/* Light manager. */
void fn_1_2838(HUPROCESS *objman, Vec *pos, Vec *target, M742SETUP *setup)
{
    OMOBJ *obj;
    M742LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_2940);
    lbl_1_bss_634 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M742LIGHT), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M742LIGHT));
    work->pos = *pos;
    work->target = *target;
    work->color = setup->color;
    work->light = -1;
    PSVECSubtract(&work->target, &work->pos, &work->dir);
    PSVECNormalize(&work->dir, &work->dir);
}

void fn_1_2940(OMOBJ *obj)
{
    M742LIGHT *work = lbl_1_bss_634->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_2998(void)
{
    M742LIGHT *work = lbl_1_bss_634->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_3FB8(&work->dir);
}

#pragma dont_inline on
void fn_1_29FC(s32 model, void *lightInfo, s32 arg)
{
    M742LIGHT *work = lbl_1_bss_634->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_3FB8(&work->dir);
    }
}
#pragma dont_inline reset

void fn_1_2AB0(void (*func)(OMOBJ *obj))
{
    M742LIGHT *work = lbl_1_bss_634->data;

    work->update = func;
}

void fn_1_2AD8(Vec *pos)
{
    M742LIGHT *work = lbl_1_bss_634->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

void fn_1_2B40(Vec *dir)
{
    M742LIGHT *work = lbl_1_bss_634->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}

Vec *fn_1_2BA8(void)
{
    M742LIGHT *work = lbl_1_bss_634->data;

    return &work->dir;
}

void fn_1_2BD0(s32 r, s32 g, s32 b, s32 a)
{
    M742LIGHT *work = lbl_1_bss_634->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}

void fn_1_2C54(HUPROCESS *objman, M742FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M742FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_2D54);
    lbl_1_bss_630 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M742FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M742FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    for (i = 0; table->layer != -1; i++, table++) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_2DAC);
    }
}

void fn_1_2D54(OMOBJ *obj)
{
    M742FOGWORK *work = lbl_1_bss_630->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_2DAC(s16 layer)
{
    M742FOGWORK *work = lbl_1_bss_630->data;
    M742FOG *entry = work->table;
    f32 fov;
    f32 nearZ;
    f32 farZ;
    f32 end;

    for (; entry->layer != -1; entry++) {
        if (entry->layer == layer) {
            Hu3DCameraPerspectiveGet(entry->cam, &fov, &nearZ, &farZ);
            end = entry->start + work->scale * (entry->end - entry->start);
            GXSetFog(entry->type, entry->start, end, nearZ, farZ, entry->color);
            break;
        }
    }
}

void fn_1_2EA0(void (*func)(OMOBJ *obj))
{
    M742FOGWORK *work;

    if (lbl_1_bss_630 != NULL) {
        work = lbl_1_bss_630->data;
        work->update = func;
    }
}

void fn_1_2EE0(f32 scale)
{
    M742FOGWORK *work;

    if (lbl_1_bss_630 != NULL) {
        work = lbl_1_bss_630->data;
        work->scale = scale;
    }
}

/* Camera manager. */
void fn_1_2F20(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    OMOBJ *obj;
    M742CAMWORK *work;
    M742CAM *cam;
    s32 i;
    u32 bit;
    s32 last = 0;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_328C);
    lbl_1_bss_62C = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M742CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M742CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 10.0f;
    work->shadowColor = lbl_1_data_164;
    if (lbl_1_bss_634 == NULL) {
        work->lightDir = lbl_1_data_158;
    } else {
        work->lightDir = *fn_1_2BA8();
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

void fn_1_328C(OMOBJ *obj)
{
    M742CAMWORK *work = obj->data;
    M742CAM *cam;
    s32 i;
    s32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (work->mask & bit) {
            cam = &work->cam[i];
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            if (work->shadowScale > 0.0) {
                fn_1_397C(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_34A0(obj, bit, i);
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

/* Camera motion in progress: derive the view from the motion eye/target, drop it when done. */
void fn_1_34A0(OMOBJ *obj, s32 mask, s32 idx)
{
    M742CAMWORK *work = obj->data;
    M742CAM *cam = &work->cam[idx];

    fn_1_3598(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}

/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */
void fn_1_3598(OMOBJ *obj, s32 mask, s32 idx)
{
    M742CAMWORK *work = obj->data;
    M742CAM *cam = &work->cam[idx];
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

/* Shadow camera for the camera mask: looks along dir at target from a distance that fits size into the fov. */
static inline f32 m769Tanf(f32 x) { return (f32)tan((f64)x); }

/* Shadow camera for the camera mask: looks along dir at target from a distance that fits size into the fov. */
static inline f32 M742Tanf(f32 x)
{
    return (f32)tan((f64)x);
}

void fn_1_397C(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    Vec *up = (Vec *)lbl_1_rodata_1B8;
    f32 half;
    f32 dist;

    half = M_PI * (fov / 2.0f) / 180.0;
    dist = size / M742Tanf(half);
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

s32 fn_1_3B28(u32 mask)
{
    s32 i;

    for (i = 0; i < 16; i++, mask >>= 1) {
        if (mask & 1) {
            return i;
        }
    }
    return 0;
}

u32 fn_1_3B6C(void)
{
    M742CAMWORK *work = lbl_1_bss_62C->data;

    return work->mask;
}

M742CAM *fn_1_3B94(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAM *ret = NULL;
    M742CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        ret = &work->cam[fn_1_3B28(mask)];
    }
    return ret;
}

void fn_1_3C24(M742CAMFUNC func)
{
    M742CAMWORK *work = lbl_1_bss_62C->data;

    work->update = func;
}

void fn_1_3C4C(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;
    M742CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->aspect = aspect;
        }
    }
}

void fn_1_3CC0(s32 mask, f32 x, f32 y, f32 w, f32 h)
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
    fn_1_3E88(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_3F08(mask, x, y, w, h);
}

void fn_1_3E88(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;
    M742CAM *cam;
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

void fn_1_3F08(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;
    M742CAM *cam;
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

void fn_1_3F88(f32 v)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;

    work->unk8 = v;
}

void fn_1_3FB8(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}

Vec *fn_1_4008(void)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;

    return &work->lightDir;
}

void fn_1_4038(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}

/* Camera motion start. */
void fn_1_4070(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;
    M742CAM *cam;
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

void fn_1_4128(s32 mask)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;
    M742CAM *cam;
    M742CAM *c;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            if (cam->active != 0) {
                M742CAMWORK *w = (M742CAMWORK *)obj->data;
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

f64 fn_1_464C(u32 mask, M742FITPARAMS *params, M742VP *spheres, s32 count, Vec *out)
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
    f64 tangent;
    f64 distanceX;
    f64 distanceY;
    f64 distance;
    M742VP *sphere;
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
            nearZ = M742_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, (Vec *)&sphere->x, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M742_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M742_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M742_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M742_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M742_FIT_MAX(distanceX, distanceY);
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

void fn_1_4BC4(HUPROCESS *objman, void *table)
{
    OMOBJ *obj;
    M742SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_4C60);
    lbl_1_bss_628 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M742SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M742SNDWORK));
    work->table = table;
    fn_1_4CC8(obj);
}

void fn_1_4C60(OMOBJ *obj)
{
    M742SNDWORK *work = lbl_1_bss_628->data;

    fn_1_4D20(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}

void fn_1_4CC8(OMOBJ *obj)
{
    M742SNDWORK *work = lbl_1_bss_628->data;
    M742SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->handle = -1;
    }
}

/* Sound queue manager: drops finished sounds, updates pan and volume of the others. */
void fn_1_4D20(OMOBJ *obj)
{
    M742SNDWORK *work = lbl_1_bss_628->data;
    M742SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->handle != -1) {
            if (HuAudFXStatusGet(snd->handle) != 2) {
                snd->handle = -1;
            } else {
                if (snd->panOn != 0) {
                    HuAudFXPanning(snd->handle, (s16)fn_1_4FA4(snd->mask, snd->pos));
                }
                if (snd->volOn != 0) {
                    HuAudFXVolSet(snd->handle, (s16)fn_1_51C4(snd->mask, snd->pos));
                }
            }
        }
    }
}

void fn_1_4DF0(void (*hook)(OMOBJ *obj))
{
    M742SNDWORK *work;

    if (lbl_1_bss_628 != NULL) {
        work = lbl_1_bss_628->data;
        work->hook = hook;
    }
}

void fn_1_4E30(f32 x)
{
    fn_1_4E5C(1, x);
}

s32 fn_1_4E5C(s32 mask, f32 x)
{
    M742SNDWORK *work;
    M742SNDRANGE *range;
    s32 pan = 0x40;

    if (lbl_1_bss_628 != NULL) {
        work = lbl_1_bss_628->data;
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
s32 fn_1_4F78(Vec *pos)
{
    return fn_1_4FA4(1, pos);
}
#pragma dont_inline reset

/* Pan (0..127) of a world position for the camera mask, from its screen X. */
s32 fn_1_4FA4(s32 mask, Vec *pos)
{
    M742CAMWORK *camWork = lbl_1_bss_62C->data;
    M742CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_3B28(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_4E5C(mask, x);
}

#pragma dont_inline on
s32 fn_1_5198(Vec *pos)
{
    return fn_1_51C4(1, pos);
}
#pragma dont_inline reset

/* Volume (0..127) of a world position for the camera mask, from its distance to the camera. */
s32 fn_1_51C4(s32 mask, Vec *pos)
{
    M742SNDWORK *work;
    M742CAMWORK *camWork;
    M742CAM *cam;
    M742SNDRANGE *range;
    Mtx mtx;
    Vec local;
    f32 dist;
    f32 factor;
    s32 vol = 127;

    if (lbl_1_bss_628 != NULL) {
        work = lbl_1_bss_628->data;
        camWork = lbl_1_bss_62C->data;
        cam = &camWork->cam[fn_1_3B28(mask)];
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

void fn_1_5428(s32 effect, Vec *pos)
{
    fn_1_545C(1, effect, pos);
}

void fn_1_58FC(s32 effect, Vec *pos)
{
    fn_1_5930(1, effect, pos);
}

void fn_1_5B70(s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_5BB4(1, effect, pos, panOn, volOn);
}

void fn_1_60B0(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_60FC(1, effect, handle, pos, panOn, volOn);
}

#pragma auto_inline off
void fn_1_60FC(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    M742SNDWORK *work = lbl_1_bss_628->data;
    M742SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->handle == -1) {
            snd->handle = handle;
            snd->effect = effect;
            snd->mask = mask;
            snd->panOn = panOn;
            snd->volOn = volOn;
            snd->pos = pos;
            break;
        }
    }
}
#pragma auto_inline reset

/* Play an effect per camera in mask and queue it so fn_1_4D20 keeps updating its pan and volume. */
s32 fn_1_5BB4(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_4FA4(bit, pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_51C4(bit, pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_60FC(bit, effect, handle, pos, panOn, volOn);
        }
    }
    return handle;
}

/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */
f32 fn_1_66D4(Vec *a, Vec *b)
{
    f32 dz;
    f32 dx;
    f32 ang;
    f32 mid;
    f32 res;

    dx = b->x - a->x;
    dz = b->z - a->z;
    ang = 180.0 * (atan2(dx, dz) / 3.141592653589793);
    mid = ang;
    res = mid;

    if (res < 0.0f) {
        res += 360.0f;
    }
    return res;
}

/*
 * Launch velocity for a jump from start to end under gravity. The vertical speed is at least
 * initialVerticalSpeed (raised when end is above start). Returns the flight time in frames.
 */
s32 fn_1_6994(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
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

    flightValue = (f32)(2.0 * (distance - verticalDelta));
    if (flightValue <= 0.0) {
        return 1;
    }

    verticalSpeed = (f32)sqrt((f64)((gravity * (distance * distance)) / flightValue));
    PSVECScale(velocity, velocity, verticalSpeed / distance);
    velocity->y = verticalSpeed;
    return (s32)(distance / verticalSpeed);
}

/* Find nearest or farthest character within angle and distance limits. */
void *fn_1_ABC4(u32 searchKey, void *excludedWork, Vec *targetPosition,
                f32 heading, f32 angleLimit, f32 distanceLimit, s32 returnNearest)
{
    M742CHAR *nearestWork;
    M742CHAR *farthestWork;
    M742CHAR *candidate;
    f32 nearestDistance;
    f32 farthestDistance;
    f32 deltaX;
    f32 deltaZ;
    f32 angle;
    f32 wrappedAngle;
    s32 index;

    nearestWork = NULL;
    farthestWork = NULL;
    nearestDistance = 100000.0f;
    farthestDistance = 0.0f;

    for (index = 0; index < 4; index++) {
        candidate = lbl_1_bss_644[index];
        if (candidate != NULL && candidate != excludedWork && candidate->playerNo == searchKey) {
            deltaX = candidate->pos.x - targetPosition->x;
            deltaZ = candidate->pos.z - targetPosition->z;
            if (angleLimit < 180.0) {
                angle = (f32)(180.0 * (atan2(deltaX, deltaZ) / M_PI));
                wrappedAngle = (f32)fmod((angle - heading), 360.0);
                angle = wrappedAngle;
                if (angle < 0.0f) {
                    angle += 360.0f;
                }
                if (angle > angleLimit && angle < 360.0f - angleLimit) {
                    continue;
                }
            }
            angle = sqrtf((deltaX * deltaX) + (deltaZ * deltaZ));
            if (angle > distanceLimit) {
                continue;
            }
            if (angle < nearestDistance) {
                nearestDistance = angle;
                nearestWork = candidate;
            }
            if (angle > farthestDistance) {
                farthestDistance = angle;
                farthestWork = candidate;
            }
        }
    }
    if (returnNearest != 0) {
        return nearestWork;
    }
    return farthestWork;
}

s32 fn_1_45C8(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_62C;
    M742CAMWORK *work = obj->data;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if ((mask & bit) && work->cam[i].active != 0) {
            return 1;
        }
    }
    return 0;
}

s32 fn_1_545C(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_51C4(bit, pos), fn_1_4FA4(bit, pos));
        }
    }
    return handle;
}

s32 fn_1_5930(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayPan(effect, (s16)fn_1_4FA4(bit, pos));
        }
    }
    return handle;
}

void fn_1_6174(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_4E8[i] = -1;
        lbl_1_bss_3A8[i] = -1;
    }
}

s32 fn_1_61CC(s32 key)
{
    s32 i;
    s32 cur;

    if (key != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_4E8[i];
            if (key == cur) {
                return i;
            }
            if (cur == -1) {
                lbl_1_bss_4E8[i] = key;
                return i;
            }
        }
    }
    return -1;
}

#pragma auto_inline off
s32 fn_1_6250(s32 dataNum)
{
    s32 slot;
    s32 model;

    slot = fn_1_61CC(dataNum);
    if (slot >= 0) {
        model = lbl_1_bss_3A8[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_3A8[slot] = model;
            return model;
        }
        return Hu3DModelLink(model);
    }
    return -1;
}
#pragma auto_inline reset

s32 fn_1_6358(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;

    slot = fn_1_61CC(dataNum);
    if (slot >= 0) {
        motion = lbl_1_bss_3A8[slot];
        if (motion == -1) {
            motion = (s16)Hu3DJointMotion((s16)model, HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_3A8[slot] = motion;
            return motion;
        }
        return motion;
    }
    return -1;
}

#pragma dont_inline on
f32 fn_1_6468(f32 a, f32 b, f32 t)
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
#pragma dont_inline on
f32 fn_1_6584(f32 a, f32 b)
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
#pragma dont_inline on
f32 fn_1_6638(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}
#pragma dont_inline reset

/* Distance between a and b in the XZ plane. */
#pragma auto_inline off
f32 fn_1_67D0(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}
#pragma auto_inline reset

#pragma dont_inline on
void fn_1_693C(Vec *a, Vec *b, f32 t, Vec *out)
{
    out->x = a->x + t * (b->x - a->x);
    out->y = a->y + t * (b->y - a->y);
    out->z = a->z + t * (b->z - a->z);
}
#pragma dont_inline reset

void fn_1_6D00(HUPROCESS *objman)
{
    s32 playerGroups[4];
    s32 teamCounts[2] = { 0, 0 };
    s32 playerCounts[2] = { 0, 2 };
    s32 invalidGroup;
    s32 playerNo;
    OMOBJ *obj;
    s32 group;

    invalidGroup = 0;
    lbl_1_bss_664 = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_6F5C);
    fn_1_6F0C(lbl_1_bss_664);

    for (playerNo = 0; playerNo < 4; playerNo++) {
        playerGroups[playerNo] = group = GwPlayerConf[playerNo].grp;
        if (group >= 2) {
            invalidGroup = 1;
        } else {
            teamCounts[group] += 1;
        }
    }

    if (teamCounts[0] != 2 || teamCounts[1] != 2) {
        invalidGroup = 1;
    }
    if (invalidGroup != 0) {
        for (playerNo = 0; playerNo < 4; playerNo++) {
            playerGroups[playerNo] = playerNo >> 1;
        }
    }

    omMakeGroupEx(objman, 0, 4);
    for (playerNo = 0; playerNo < 4; playerNo++) {
        obj = lbl_1_bss_654[playerNo] = omAddObjEx(objman, 0xA, 2, 8, 0, fn_1_7224);
        obj->work[0] = playerNo;
        group = playerGroups[playerNo];
        obj->work[1] = group;
        obj->work[2] = playerCounts[group]++;
        fn_1_26D0(playerNo, group, GwPlayerConf[playerNo].charNo);
    }
}

void fn_1_6EE8(void)
{
    CharModelKill(-1);
}

void fn_1_6F0C(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_644[i] = 0;
    }
    lbl_1_bss_640 = 0;
}

void fn_1_6F5C(OMOBJ *obj)
{
    M742CHAR *chr;
    s32 i;

    if (lbl_1_bss_640 == 0) {
        fn_1_700C(obj);
        lbl_1_bss_640 = 1;
    }
    for (i = 0; i < 4; i++) {
        chr = lbl_1_bss_644[i];
        if (chr != NULL) {
            fn_1_713C((OMOBJ *)chr);
            if (chr->timer > 0) {
                chr->timer--;
            }
        }
    }
}

/* Links the characters of each team of two as partners (called once, by the player group object). */
void fn_1_700C(OMOBJ *obj)
{
    M742CHAR *teams[2][2];
    M742CHAR *chr;
    s32 i;
    s32 j;

    for (i = 0; i < 2; i++) {
        for (j = 0; j < 2; j++) {
            teams[i][j] = NULL;
        }
    }
    for (i = 0; i < 4; i++) {
        chr = lbl_1_bss_644[i];
        if (chr != NULL && chr->teamSlot < 2) {
            teams[chr->playerNo & 1][chr->teamSlot] = chr;
        }
    }
    for (i = 0; i < 2; i++) {
        chr = teams[i][0];
        if (chr != NULL) {
            chr->partner = teams[i][1];
        }
        chr = teams[i][1];
        if (chr != NULL) {
            chr->partner = teams[i][0];
        }
    }
}

void fn_1_713C(OMOBJ *obj)
{
}

void fn_1_7140(M742CHAR *work)
{
    s32 i;
    s32 slot;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_644[i] == NULL) {
            lbl_1_bss_644[i] = work;
            slot = work->slot;
            work->pos = *(Vec *)&lbl_1_data_1E8[slot * 12];
            work->pos.y += work->body.radius;
            work->vel.x = work->vel.y = work->vel.z = 0.0f;
            work->modelRot.y = *(f32 *)&lbl_1_data_218[slot * 4];
            work->speedScale = 1.0f;
            break;
        }
    }
}

/* Character object setup: model, motions, shadow, movement parameters, the main body with its ColMap actor and the
 * two side bodies, then the start slot. */
void fn_1_7224(OMOBJ *obj)
{
    M742BODYEXT *body;
    M742CHAR *ch;
    M742COLPARAM *cp;
    M742CHAR *work;
    M742CHARPARAM *param;
    M742CHARSIDEENTRY *entry;
    s32 player;
    s32 model2;
    s32 i;
    s32 charNo;
    s32 model;
    s32 team;
    s32 slot;
    s32 motion;

    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M742CHAR), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M742CHAR));
    obj->stat |= 0x100;
    ch = work;
    player = obj->work[0];
    work->player = player;
    work->charNo = charNo = GwPlayerConf[player].charNo;
    ch->playerNo = team = obj->work[1];
    slot = ch->slot = obj->work[2];
    ch->teamSlot = slot & 1;
    ch->active = 1;
    ch->camMask = fn_1_2194(team);
    ch->computer = GwPlayerConf[player].iscom;
    ch->level = GwPlayerConf[player].dif & 3;
    ch->aiState = 0;
    model = CharModelCreate(charNo, 4);
    obj->mdlId[0] = model;
    Hu3DModelCameraSet(model, ch->camMask);
    Hu3DModelLayerSet(model, 4);
    Hu3DModelShadowSet(model);
    Hu3DModelShadowDispOff(model);
    CharEffectLayerSet(5);
    for (i = 0; i < 8; i++) {
        motion = CharMotionCreate(charNo, ((u32 *)lbl_1_data_168)[i]);
        obj->mtnId[i] = motion;
    }
    CharMotionDataClose(charNo);
    ch->curMotion = -1;
    fn_1_8994(obj, 0);
    model2 = fn_1_6250(0x780004);
    obj->mdlId[1] = model2;
    Hu3DModelCameraSet(model2, ch->camMask);
    Hu3DModelLayerSet(model2, 4);
    Hu3DModelShadowSet(model2);
    Hu3DModelAttrSet(model2, 8);
    Hu3DModelScaleSet(model2, 0.9f, 0.1f, 0.9f);
    Hu3DModelTPLvlSet(model2, 0.9f);
    ch->shadowOnly = 1;
    param = &ch->param;
    *param = *(M742CHARPARAM *)lbl_1_data_298;
    entry = (M742CHARSIDEENTRY *)lbl_1_data_2FC;
    param->height = CharModelHeightGet(charNo);
    for (; entry->charNo >= 0; entry++) {
        if (entry->charNo == (u32)charNo) {
            param->side = entry->side;
            break;
        }
    }

    body = (M742BODYEXT *)ch;
    body->body.active = 0;
    body->body.mask = fn_1_21B0(team) | 0x10 | 0x40 | 0x100;
    body->body.type = 0;
    body->body.id = player;
    body->body.kind = 0;
    body->body.obj = obj;
    body->body.ignore = obj;
    body->body.update = fn_1_87D0;
    body->body.hit = fn_1_958C;
    body->body.pos = &ch->pos;
    body->body.vel = &ch->vel;
    body->body.radius = 60.0f;
    body->body.unk40 = 0.0f;
    body->body.unk44 = param->height;
    body->body.unk48 = 1.0f;
    body->colEnable = 1;
    body->snap = 1;
    cp = &body->param;
    cp->height = body->body.unk44;
    cp->radius = body->body.radius;
    cp->unk10 = 0;
    cp->unk14 = player;
    cp->unk18 = -1;
    cp->unk8 = 0.2f;
    cp->unk2C = 0x1000005;
    fn_1_11FCC(body);

    ch->angleA = 60.0f;
    body = (M742BODYEXT *)&ch->sideA;
    body->body.active = 0;
    body->body.mask = fn_1_21B0(team) | 0x100;
    body->body.type = 0;
    body->body.id = player;
    body->body.kind = 0;
    body->body.obj = obj;
    body->body.ignore = obj;
    body->body.hit = fn_1_958C;
    body->body.pos = &ch->pathA;
    body->body.vel = NULL;
    body->body.radius = ch->param.side.radius;
    body->body.unk48 = 1.0f;
    fn_1_11FCC(body);

    ch->angleB = -60.0f;
    body = (M742BODYEXT *)&ch->sideB;
    body->body.active = 0;
    body->body.mask = fn_1_21B0(team) | 0x100;
    body->body.type = 0;
    body->body.id = player;
    body->body.kind = 0;
    body->body.obj = obj;
    body->body.ignore = obj;
    body->body.hit = fn_1_958C;
    body->body.pos = &ch->pathB;
    body->body.vel = NULL;
    body->body.radius = ch->param.side.radius;
    body->body.unk48 = 1.0f;
    fn_1_11FCC(body);

    fn_1_7140(ch);
    ch->body.lastPos = ch->pos;
    ch->pathA = ch->pos;
    ch->sideA.lastPos = ch->pos;
    ch->pathB = ch->pos;
    ch->sideB.lastPos = ch->pos;
    work->phase = 0;
    work->voiceFlag = 1;
    ch->hitWall = ch->lastHitWall = -1;
    obj->objFunc = fn_1_7854;
}

void fn_1_7854(OMOBJ *obj)
{
    M742CHAR *work;
    M742CHAR *data = obj->data;

    work = data;
    work->body.unk48 = 1.0f;
    fn_1_A9D8(work);
    fn_1_88B8(work);
    switch (data->phase) {
        case 0:
            if (fn_1_799C(work)) {
                data->phase++;
                work->state = 0;
            }
            break;
        case 1:
            if (fn_1_7A34(work)) {
                data->phase++;
                work->state = 0;
            }
            break;
        case 2:
            if (fn_1_7E94(work)) {
                data->phase++;
                work->state = 0;
            }
            break;
        case 3:
            if (fn_1_808C(work)) {
                data->phase++;
                work->state = 0;
            }
            break;
    }
    fn_1_892C(obj);
    PSVECAdd(&work->pos, &work->vel, &work->pos);
    fn_1_81A4(obj);
}

s32 fn_1_799C(M742CHAR *work)
{
    s32 ret = 0;

    switch (work->state) {
        case 0:
            work->state++;
            work->step = 0;
        case 1:
            if (MgSeqModeGet() != 5) {
                break;
            }
            work->state++;
            work->step = 0;
            work->body.active |= 1;
        default:
            ret = 1;
            break;
    }
    return ret;
}

s32 fn_1_7A34(M742CHAR *work)
{
    M742CHARPARAM *params = &work->param;
    s32 done = 0;

    switch (work->state) {
        case 0:
            work->state++;
            work->step = 0;
        case 1:
            if (MgSeqModeGet() == 6) {
                work->state++;
                work->step = 0;
                break;
            }
            if (work->computer != 0) {
                fn_1_96B4(work);
                break;
            }
            if (work->active == 0) {
                break;
            }
            {
                M742CHAR *work2 = work;
                s32 pad = GwPlayerConf[work2->player].padNo;
                f32 stickX = HuPadStkX[pad];
                f32 stickY = -HuPadStkY[pad];
                f32 angle;
                f32 wrappedAngle;
                f32 finalAngle;

                work->flags = HuPadBtn[pad];
                work->unk2F0 = HuPadBtnDown[pad];
                work->inputAngle = 180.0 * (atan2(stickX, stickY) / 3.141592653589793);
                work->inputMag = 0.017857144f * sqrtf(stickX * stickX + stickY * stickY);
                if (work->inputMag > 1.0f) {
                    work->inputMag = 1.0f;
                }
                angle = work->inputAngle + CRotM[0].y;
                wrappedAngle = fmod(angle, 360.0);
                finalAngle = wrappedAngle;
                work->inputAngle = finalAngle;
            }
            break;
        case 2:
            if (MgSeqModeGet() == 5) {
                work->vel.x *= 0.98;
                work->vel.z *= 0.98;
                break;
            }
            work->state++;
            work->step = 0;
            work->timer = 6000;
        case 3:
            if (++work->step < 10) {
                break;
            }
            work->state++;
            work->step = 0;
            fn_1_88D4(work, params->idleMotion, 1.0f);
        default:
            work->frozen = 0;
            done = 1;
            break;
    }
    fn_1_8BBC(work);
    fn_1_9148(work);
    return done;
}

s32 fn_1_7E94(M742CHAR *work)
{
    M742CHARPARAM *params = &work->param;
    s32 done = 0;
    s32 slot;
    M742CHAR *work2;

    switch (work->state) {
        case 0:
            work->state++;
            work->step = 0;
            work->timer = 6000;
        case 1:
            fn_1_8BBC(work);
            fn_1_9148(work);
            if (fn_1_2184() == 0) {
                break;
            }
            work->state++;
            work->step = 0;
            slot = work->slot;
            if (fn_1_2614(0) != 0) {
                work->pos = lbl_1_data_228[slot];
            } else {
                work->pos = lbl_1_data_258[slot];
            }
            work->pos.y += work->body.radius;
            work->vel.x = work->vel.y = work->vel.z = 0.0f;
            work->modelRot.y = lbl_1_data_288[slot];
            work->body.active = 0;
            work->colEnable = 0;
            work->colParam.unk2C = 0;
            work->frozen = 0;
            work->landing = 0;
            fn_1_88D4(work, params->idleMotion, 1.0f);
            work->shadowOnly = 0;
            work->hitWall = 2;
            if (work->active != 0) {
                work2 = work;
                fn_1_2700(work2->player);
            }
        case 2:
            if (MgSeqModeGet() != 8) {
                break;
            }
            if (fn_1_2720() == 0) {
                break;
            }
            work->state++;
            work->step = 0;
            work->frozen = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

s32 fn_1_808C(M742CHAR *work)
{
    M742CHARPARAM *params = &work->param;
    s32 done = 0;
    M742CHAR *work2;

    switch (work->state) {
        case 0:
            if (fn_1_2614(work->playerNo) > 0) {
                fn_1_88D4(work, params->winMotion, 1.0f);
            } else {
                fn_1_88D4(work, params->loseMotion, 1.0f);
            }
            if (work->active != 0) {
                work2 = work;
                work2->voiceFlag = 0;
                CharModelVoiceVolSet(work2->charNo, 0x7F);
            }
            work->state++;
            work->step = 0;
            break;
        case 1:
            if (++work->step < 0x5A) {
                break;
            }
            work->state++;
            work->step = 0;
        default:
            done = 1;
            break;
    }
    return done;
}

void fn_1_81A4(OMOBJ *obj)
{
    M742CHAR *work2 = obj->data;
    M742CHAR *work = work2;
    M742CHAR *partner = work->partner;
    s32 model = obj->mdlId[0];
    Vec point;
    Vec other;
    f32 angA;
    f32 angB;
    f32 dist;
    f32 headingA;
    f32 headingB;
    f32 rot;
    f32 x;
    f32 wrapped;
    f32 final;
    f64 ax;
    f64 ax2;
    s32 ok;

    work2->frames++;
    if (work->attr & 0x40000001) {
        if ((s16)CharMotionShiftIDGet(work2->charNo) < 0) {
            CharModelAttrSet(work2->charNo, 0x40000001);
            work->attr &= ~0x40000001;
        }
    }
    if (work->landing != 0) {
        if (fn_1_8B30(obj) != 0) {
            work->landing = 0;
        }
    }
    CharModelVoicePanSet(work2->charNo, fn_1_4F78(&work->pos));
    if (work2->voiceFlag != 0) {
        CharModelVoiceVolSet(work2->charNo, fn_1_5198(&work->pos));
    }
    if (work->hitWall != work->lastHitWall) {
        CharModelStepSet(work2->charNo, work->hitWall);
        work->lastHitWall = work->hitWall;
    }
    dist = 40.0f;
    angA = 60.0f;
    angB = -60.0f;
    if (partner->unk388 > 0) {
        fn_1_ED18(work->playerNo, &other, NULL);
        headingA = fn_1_6638(&other, &work->pos);
        headingB = fn_1_6638(&other, &partner->pos);
        if (fn_1_6584(headingA, headingB) < 0.0) {
            angA += 40.0;
            angB += 20.0;
        } else {
            angA -= 20.0;
            angB -= 40.0;
        }
    }
    work->angleA = fn_1_6468(work->angleA, angA, 0.1f);
    work->angleB = fn_1_6468(work->angleB, angB, 0.1f);
    ok = fn_1_A804(work);
    if (ok != 0) {
        rot = work->modelRot.y;
        wrapped = fmod(rot, 360.0);
        final = wrapped;
        work->modelRot.y = final;
        if (work->modelRot.y < 0.0) {
            work->modelRot.y += 360.0;
        }
        if (work->modelRot.y < 90.0) {
            ok = 0;
        }
        if (work->modelRot.y > 270.0) {
            ok = 0;
        }
    }
    if (ok != 0) {
        work->sideA.active = work->body.active | 2;
        work->sideB.active = work->body.active | 2;
        angA = work->modelRot.y + work->angleA;
        point.x = work->pos.x + dist * sin(3.141592653589793 * angA / 180.0);
        point.y = work->pos.y + work->param.side.offsetY;
        point.z = work->pos.z + dist * cos(3.141592653589793 * angA / 180.0);
        fn_1_693C(&work->pathA, &point, 0.25f, &work->pathA);
        angB = work->modelRot.y + work->angleB;
        point.x = work->pos.x + dist * sin(3.141592653589793 * angB / 180.0);
        point.y = work->pos.y + work->param.side.offsetY;
        point.z = work->pos.z + dist * cos(3.141592653589793 * angB / 180.0);
        fn_1_693C(&work->pathB, &point, 0.25f, &work->pathB);
    } else {
        work->sideA.active = 0;
        work->sideB.active = 0;
        work->pathA = work->pos;
        work->pathB = work->pos;
    }
    if (work->hitChar != 0) {
        work->unk388 = 4;
    }
    if (work->unk388 > 0) {
        work->unk388--;
    }
    x = work->pos.x;
    ax = __fabs(x);
    ax2 = ax;
    work->nearCenter = ax2 < 250.0;
    work->unk358 = 0;
    work->hitChar = 0;
    work->hitProp = 0;
}

#pragma dont_inline on
void fn_1_875C(OMOBJ *obj, s32 effect)
{
    M742CHAR *work = obj->data;
    M742CHAR *copy = work;
    s32 handle;

    handle = CharFXPlayPan(work->charNo, effect, fn_1_4F78(&copy->pos));
    fn_1_60B0(effect, handle, &copy->pos, 1, 0);
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_87D0(OMOBJ *obj)
{
    M742CHAR *work = obj->data;
    M742CHAR *work2 = work;
    s32 model = obj->mdlId[0];
    s32 shadow = obj->mdlId[1];
    u32 mask;

    mask = fn_1_23F4(work2->camMask, &work2->pos, (Vec *)lbl_1_data_320, 200.0f, 200.0f, 200.0f);
    Hu3DModelCameraSet(model, mask);
    fn_1_AA0C(work2, model);
    Hu3DModelPosSet(shadow, work2->pos.x, work2->pos.y - work2->body.radius, work2->pos.z);
    if (work2->shadowOnly != 0) {
        Hu3DModelShadowDispOff(model);
        Hu3DModelShadowDispOn(shadow);
    } else {
        Hu3DModelShadowDispOn(model);
        Hu3DModelShadowDispOff(shadow);
    }
}
#pragma dont_inline reset

void fn_1_88B8(M742CHAR *work)
{
    work->motion = -1;
    work->speed = 1.0f;
}

void fn_1_88D4(M742CHAR *work, s32 motion, f32 speed)
{
    work->motion = motion;
    work->speed = speed;
}

void fn_1_88E0(M742CHAR *work, s32 motion, f32 speed)
{
    if (speed < 0.8) {
        speed = 0.8f;
    }
    if (speed > 2.0) {
        speed = 2.0f;
    }
    work->motion = motion;
    work->speed = speed;
}

void fn_1_892C(OMOBJ *obj)
{
    void *data = obj->data;
    M742CHAR *work = data;

    if (work->motion != -1) {
        fn_1_8994(obj, work->motion);
        Hu3DMotionSpeedSet(obj->mdlId[0], work->speed);
    }
}

#pragma dont_inline on
void fn_1_8994(OMOBJ *obj, s32 motion)
{
    M742CHAR *work = obj->data;
    M742CHAR *work2 = work;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        work2->curMotion = -1;
        work2->landing = 0;
    } else if (work2->curMotion != motion && motion < 8) {
        if (work2->curMotion < 0 || fn_1_2134(0) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_188[motion].speed;
        }
        work2->curMotion = motion;
        work2->unk304 = 0;
        mot = obj->mtnId[lbl_1_data_188[motion].index];
        if (mot == -1) {
            work2->curMotion = -1;
            work2->landing = 0;
        }
        attr = lbl_1_data_188[motion].attr;
        work2->attr = attr;
        attr &= ~0x40000001;
        CharMotionShiftSet(work->charNo, mot, 0.0f, shift, attr);
        CharMotionSpeedSet(work->charNo, 1.0f);
        if (attr & 0x40000004) {
            Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
        }
    }
}
#pragma dont_inline reset

s32 fn_1_8B30(OMOBJ *obj)
{
    M742CHAR *work = obj->data;
    M742CHAR *work2 = work;

    if (work2->curMotion == -1) {
        return 1;
    }
    if (CharMotionEndCheck(work->charNo)) {
        if ((s16)CharMotionShiftIDGet(work->charNo) < 0) {
            return 1;
        }
    }
    return 0;
}

/* Ground movement step: steers the velocity toward the input and picks the idle, walk or run motion. */
#pragma dont_inline on
void fn_1_8BBC(M742CHAR *work)
{
    M742CHARPARAM *p = &work->param;
    Vec other;
    f32 spd;
    f32 s1;
    f32 s2;
    f32 amp;
    f32 walkScale;
    f32 runScale;
    f64 limit;
    f32 sx;
    f32 cz;
    f32 dist;
    f32 ang;
    f32 diff;
    f64 ad;
    f64 ad2;
    s32 idleMotion;
    s32 walkMotion;
    s32 runMotion;
    s32 landing;

    spd = work->inputMag * work->speedScale;
    if (work->frozen != 0) {
        return;
    }
    if (work->airborne != 0) {
        if (spd > 0.05f && work->noTurn == 0) {
            work->modelRot.y = fn_1_6468(work->modelRot.y, work->inputAngle, 0.5f);
        }
        return;
    }
    if (spd < 0.05 && work->unk388 > 0) {
        work->idleFrames++;
    } else {
        work->idleFrames = 0;
    }
    if (work->idleFrames < 60.0 && work->unk388 > 0) {
        fn_1_ED18(work->playerNo, &other, NULL);
        ang = fn_1_6638(&work->pos, &other);
        dist = fn_1_67D0(&work->pos, &other);
        if (dist < 20.0 + (150.0 + work->body.radius)) {
            diff = fn_1_6584(work->modelRot.y, ang);
            ad = __fabs(diff);
            ad2 = ad;
            if (ad2 < 70.0 && fn_1_A804(work) != 0) {
                work->hitChar = 1;
            }
        }
    }
    if (work->unk388 == 0) {
        walkScale = p->walkScale;
        runScale = p->runScale;
        idleMotion = p->idleMotion;
        walkMotion = p->walkMotion;
        runMotion = p->runMotion;
    } else {
        if (work->partner->unk388 == 0) {
            spd *= 0.25;
        } else {
            spd *= 0.5;
        }
        if (fn_1_A520(work) != 0) {
            spd *= 0.5;
        }
        walkScale = p->walkScaleB;
        runScale = p->runScaleB;
        idleMotion = p->idleMotionB;
        walkMotion = p->walkMotionB;
        runMotion = p->runMotionB;
    }
    if (walkMotion == -1) {
        if (runMotion == -1) {
            runMotion = idleMotion;
            walkMotion = runMotion;
        } else {
            walkMotion = runMotion;
        }
    } else if (runMotion == -1) {
        runMotion = walkMotion;
    }
    landing = work->landing;
    if (work->curMotion == p->landMotion) {
        landing = 0;
    }
    if (spd >= 0.05 && work->timer == 0) {
        work->landing = 0;
        amp = spd * p->gain;
        sx = amp * sin(M_PI * work->inputAngle / 180.0);
        cz = amp * cos(M_PI * work->inputAngle / 180.0);
        work->vel.x = work->vel.x + 0.5 * (sx - work->vel.x);
        work->vel.z = work->vel.z + 0.5 * (cz - work->vel.z);
        if (work->noTurn == 0) {
            work->modelRot.y = fn_1_6468(work->modelRot.y, work->inputAngle, 0.5f);
        }
        if (landing == 0) {
            if (work->curMotion == runMotion) {
                limit = 0.45;
            } else {
                limit = 0.5;
            }
            if (spd < limit) {
                s1 = spd * walkScale;
                if (s1 < 0.8) {
                    s1 = 0.8f;
                }
                if (s1 > 2.0) {
                    s1 = 2.0f;
                }
                work->motion = walkMotion;
                work->speed = s1;
            } else {
                s2 = spd * runScale;
                if (s2 < 0.8) {
                    s2 = 0.8f;
                }
                if (s2 > 2.0) {
                    s2 = 2.0f;
                }
                work->motion = runMotion;
                work->speed = s2;
            }
        }
    } else {
        if (landing == 0) {
            work->motion = idleMotion;
            work->speed = 1.0f;
        }
        work->vel.x = work->vel.z = 0.0f;
    }
}
#pragma dont_inline reset

/* Vertical movement step: gravity, floor at -1000 and the fall and landing motions; steers the air velocity. */
void fn_1_9148(M742CHAR *work)
{
    M742CHARPARAM *p = &work->param;
    void *hitObj = ((M742BODYEXT *)work)->hitObj;
    s32 lock = 0;
    f32 spd;
    f32 heading;
    f32 sx;
    f32 cz;
    f32 resp;
    s32 fall;
    s32 land;

    if (MgSeqModeGet() != 5) {
        lock = 1;
    }
    if (work->frozen != 0) {
        lock = 1;
    }
    if (work->timer > 0) {
        lock = 1;
    }
    spd = 0.7 * (work->inputMag * p->gain);
    spd *= work->speedScale;
    heading = work->inputAngle;
    if (work->airborne == 0) {
        if (work->airborne == 0) {
            work->vel.y = p->gravity;
            if (work->pos.y <= -1000.0 + work->body.radius) {
                work->pos.y = -1000.0 + work->body.radius;
            } else if (hitObj == NULL) {
                work->vel.y = 5.0 * p->gravity;
                work->airborne = 1;
                fall = p->fallMotion;
                work->motion = fall;
                work->speed = 1.0f;
            }
        }
    } else {
        if (lock != 0) {
            if (work->pos.y > -1000.0 + work->body.radius) {
                work->vel.y += p->gravity;
                work->vel.x *= 0.98;
                work->vel.z *= 0.98;
            }
        } else {
            if (spd < 0.2) {
                heading = work->modelRot.y;
            }
            sx = spd * sin(M_PI * heading / 180.0);
            cz = spd * cos(M_PI * heading / 180.0);
            resp = work->inputMag;
            work->vel.x = work->vel.x + resp * (sx - work->vel.x);
            work->vel.z = work->vel.z + resp * (cz - work->vel.z);
            work->vel.x *= 0.98;
            work->vel.z *= 0.98;
            if (work->pos.y > -1000.0) {
                if ((work->flags & 0x100) && work->vel.y >= 0.0f) {
                    work->vel.y += 0.55 * p->gravity;
                } else {
                    work->vel.y += p->gravity;
                }
            }
        }
        if (work->vel.y < 0.0f) {
            if (work->pos.y <= -1000.0 + work->body.radius || hitObj != NULL) {
                if (work->pos.y < -1000.0 + work->body.radius) {
                    work->pos.y = -1000.0 + work->body.radius;
                }
                work->vel.x = work->vel.z = 0.0f;
                work->vel.y = p->gravity;
                work->airborne = 0;
                if (0.0f != work->speedScale) {
                    land = p->landMotion;
                    work->motion = land;
                    work->speed = 1.0f;
                    work->landing = 1;
                }
            }
        }
    }
}

/* Body hit callback of a character: records what it bumped into. */
#pragma dont_inline on
s32 fn_1_958C(M742BODY *self, M742BODY *other)
{
    OMOBJ *obj = self->obj;
    void *data = obj->data;
    M742CHAR *work = data;
    f32 ang;
    f32 diff;
    f64 ad;
    f64 ad2;

    if (other->kind == 0 && other->type == 1) {
        ang = fn_1_6638(&work->pos, other->pos);
        diff = fn_1_6584(work->modelRot.y, ang);
        ad = __fabs(diff);
        ad2 = ad;
        if (ad2 < 60.0) {
            work->hitChar = 1;
        }
    }
    if (other->kind == 0xB) {
        if (other->type == 6) {
            work->hitProp = 1;
        }
        if (other->type == 5) {
            work->hitWall = 2;
        }
    }
    if (other->kind == 0xC) {
        work->hitWall = 1;
    }
    return 1;
}
#pragma dont_inline reset

s32 fn_1_A26C(Vec *pos)
{
    if (pos->z > -2800.0) {
        return 0;
    }
    if (pos->z < -4400.0) {
        return 0;
    }
    return 1;
}

/* COM steering: picks the wanted heading and stick magnitude for a computer character. aiState 0/1 run toward the
 * goal beside the partner, 2 and 3 are pauses, 4 to 7 walk back around the course; level scales the waits and the
 * heading wobble. */
void fn_1_96B4(M742CHAR *work)
{
    M742COMLEVEL *level = &((M742COMLEVEL *)lbl_1_data_32C)[work->level];
    M742CHAR *partner = work->partner;
    s32 far = 0;
    f32 heading = 0.0f;
    f32 mag = 1.0f;
    f32 f;
    f32 toAngle;
    f32 angle;
    f32 dist;
    f32 diff;
    f32 limit;
    f32 partnerAngle;
    Vec charPos;
    Vec goal;
    Vec point;
    Vec rot;

    if (partner->computer == 0 && work->pos.z < -3500.0) {
        far = 1;
    }
    fn_1_ED18(work->playerNo, &charPos, &rot);
    charPos.y -= 145.0;
    switch (work->aiState) {
        case 0:
            work->aiState++;
            work->aiAngle = 180.0f;
            work->aiCount = 100.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
        case 1:
            if (work->hitProp != 0) {
                f = work->pos.z - charPos.z;
                if (fabs(f) > 250.0) {
                    work->aiState = 7;
                    break;
                }
            }
            if (fn_1_A520(work) == 0 && far == 0) {
                f = 1.0 - level->countRate;
                work->aiCount += f * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
                if (work->aiCount > 300.0) {
                    work->aiState++;
                    f = 1.0 - level->wait;
                    work->aiTimer = 72.0 * f + 30.0 * (f * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF)));
                    work->aiCount = 30.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
                    mag = 0.0f;
                    break;
                }
            }
            fn_1_A3B0(&charPos, &goal, 1, work->level);
            toAngle = fn_1_6638(&charPos, &goal);
            dist = 100.0f;
            point.x = charPos.x - dist * sin(M_PI * toAngle / 180.0);
            point.y = charPos.y;
            point.z = charPos.z - dist * cos(M_PI * toAngle / 180.0);
            angle = fn_1_6638(&work->pos, &point);
            if ((far != 0 || fn_1_A520(work) != 0) && work->unk388 > 0 && partner->unk388 > 0) {
                f = 60.0f;
                if (work->pos.x < partner->pos.x) {
                    f = -f;
                }
                point.x = charPos.x + f;
                point.z = 100.0 + charPos.z;
                if (0.2 * work->param.side.offsetY + fn_1_A5C0(work, &point) > 50.0) {
                    angle = fn_1_6638(&work->pos, &point);
                } else {
                    angle = 180.0f;
                }
            } else {
                if (partner->unk388 > 0 && fn_1_67D0(&work->pos, &point) < 200.0) {
                    partnerAngle = fn_1_6638(&partner->pos, &point);
                    if (work->unk388 > 1) {
                        if (fn_1_A5C0(work, &goal) < fn_1_A5C0(partner, &goal)) {
                            mag *= 0.85 + 0.15 * (1.0 - level->slow);
                        }
                    }
                    if (fn_1_6584(angle, partnerAngle) > 0.0) {
                        angle += 15.0;
                    } else {
                        angle -= 15.0;
                    }
                }
                if (fn_1_A520(work) != 0) {
                    limit = 120.0f;
                } else {
                    limit = 80.0f;
                }
                diff = fn_1_6584(angle, toAngle);
                if (fabs(diff) > limit) {
                    if (work->aiWait == 0 && fn_1_A520(work) == 0) {
                        work->aiState++;
                        f = 1.0 - level->wait;
                        work->aiTimer = 90.0 * f + 18.0 * (f * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF)));
                        mag = 0.0f;
                        break;
                    }
                    f = 50.0f;
                    angle += (diff <= 0.0) ? f : -f;
                }
            }
            heading = angle;
            if (fn_1_A660(work) != 0) {
                work->aiState = 3;
                f = 1.0 - level->wait;
                work->aiTimer = 120.0 * f + 30.0 * (f * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF)));
            }
            break;
        case 2:
            mag = 0.0f;
            if (--work->aiTimer <= 0) {
                work->aiState--;
                work->aiWait = 180;
            }
            break;
        case 3:
            mag = 0.0f;
            if (--work->aiTimer > 0) {
                break;
            }
            work->aiState++;
        case 4:
            if (work->pos.x > 0.0) {
                heading = 5.0f;
            } else {
                heading = 355.0f;
            }
            if (fn_1_A2B4(&charPos) == 0 && fn_1_A660(work) == 0) {
                work->aiState = 1;
                break;
            }
            if (work->pos.z < -2500.0) {
                break;
            }
            work->aiState++;
            break;
        case 5:
            f = work->pos.x - charPos.x;
            heading = (f < 0.0) ? 70.0 : 290.0;
            if (fabs(f) > 30.0) {
                break;
            }
            if (charPos.y > 0.0) {
                work->aiState++;
            } else {
                work->aiState = 1;
            }
            break;
        case 6:
            f = work->pos.z - charPos.z;
            if (f > 200.0) {
                fn_1_A2DC(&work->pos, &goal, 1, 3);
                heading = fn_1_6638(&work->pos, &goal);
            } else {
                work->aiState = 1;
            }
            break;
        case 7:
            f = work->pos.z - charPos.z;
            if (fabs(f) > 200.0) {
                if (f > 0.0) {
                    fn_1_A2DC(&work->pos, &goal, 1, work->level);
                } else {
                    fn_1_A2DC(&work->pos, &goal, 0, work->level);
                }
                heading = fn_1_6638(&work->pos, &goal);
            } else {
                work->aiState = 1;
            }
            break;
    }
    if (work->aiWait > 0) {
        work->aiWait--;
    }
    if (far == 0) {
        f = 1.0 - level->wobble;
        heading += 5.0 * (f * (3.0517578125e-05 * (f32)(s32)((frand() & 0xFFFF) - 0x8000)));
        work->aiAngle = fn_1_6468(work->aiAngle, heading, 0.2f);
    } else {
        work->aiAngle = fn_1_6468(work->aiAngle, heading, 0.3f);
    }
    work->inputAngle = work->aiAngle;
    work->inputMag = mag;
}

s32 fn_1_A2B4(Vec *pos)
{
    if (pos->y < 0.0) {
        return 0;
    }
    return 1;
}

/* Picks the waypoint of course idx next to pos along z (dir != 0: walking toward +z). */
void fn_1_A2DC(Vec *pos, Vec *out, s32 dir, s32 idx)
{
    s32 count = lbl_1_data_570[idx & 3];
    Vec *wp = lbl_1_data_560[idx & 3];
    s32 i;

    if (dir != 0) {
        for (i = 0; i < count; wp++, i++) {
            if (pos->z > wp->z) {
                break;
            }
        }
    } else {
        wp += count - 1;
        for (i = 0; i < count; wp--, i++) {
            if (pos->z < wp->z) {
                break;
            }
        }
    }
    *out = *wp;
}

/* Like fn_1_A2DC, then keeps the target x inside the lane when pos is off the track. */
void fn_1_A3B0(Vec *pos, Vec *out, s32 dir, s32 idx)
{
    s32 count = lbl_1_data_570[idx & 3];
    Vec *wp = lbl_1_data_560[idx & 3];
    s32 i;

    if (dir != 0) {
        for (i = 0; i < count; wp++, i++) {
            if (pos->z > wp->z) {
                break;
            }
        }
    } else {
        wp += count - 1;
        for (i = 0; i < count; wp--, i++) {
            if (pos->z < wp->z) {
                break;
            }
        }
    }
    *out = *wp;
    if (fn_1_A2B4(pos) == 0 || out->z < -4000.0) {
        if (pos->x > 200.0) {
            out->x = 550.0f;
        }
        if (pos->x < -200.0) {
            out->x = -550.0f;
        }
    }
}

s32 fn_1_A520(M742CHAR *work)
{
    Vec pos;
    f32 y;
    f32 limit;

    fn_1_ED18(work->playerNo, &pos, NULL);
    y = work->pos.y - work->body.radius;
    limit = pos.y - 150.0;
    if (y < limit - 5.0) {
        return 1;
    }
    return 0;
}

#pragma dont_inline on
f32 fn_1_A5C0(M742CHAR *work, Vec *target)
{
    Vec mid;
    f32 diff;
    f64 ad;

    fn_1_693C(&work->pathA, &work->pathB, 0.5f, &mid);
    diff = fn_1_67D0(&mid, target) - work->param.side.radius - 0.1 * work->param.side.offsetY;
    ad = __fabs(diff);
    return ad;
}
#pragma dont_inline reset

s32 fn_1_A660(M742CHAR *work)
{
    Vec self;
    Vec other;
    s32 selfAbove;
    s32 otherAbove;

    fn_1_ED18(work->playerNo, &other, NULL);
    other.y -= 145.0;
    if (work->unk388 != 0) {
        return 0;
    }
    if (fn_1_A26C(&other) == 0) {
        return 0;
    }
    self = work->pos;
    self.y -= work->body.radius - 5.0;
    selfAbove = fn_1_A2B4(&self);
    otherAbove = fn_1_A2B4(&other);
    if (selfAbove != 0 && otherAbove != 0) {
        return 0;
    }
    if (otherAbove != 0) {
        return 1;
    }
    if (self.x * other.x < 0.0f) {
        return 2;
    }
    return 0;
}

s32 fn_1_A804(M742CHAR *work)
{
    Vec self;
    Vec other;

    self = work->pos;
    self.y -= work->body.radius - 5.0;
    if (fn_1_A26C(&self) == 0) {
        return 1;
    }
    if (fn_1_A2B4(&self) != 0) {
        return 1;
    }
    fn_1_ED18(work->playerNo, &other, NULL);
    other.y -= 145.0;
    if (fn_1_A26C(&other) == 0) {
        return 1;
    }
    if (fn_1_A2B4(&other) == 0) {
        return 1;
    }
    if (self.y > other.y - 80.0) {
        return 1;
    }
    return 0;
}

void fn_1_A9D8(M742CHAR *work)
{
    work->unk2F0 = 0;
    work->flags = 0;
    work->inputAngle = 0.0f;
    work->inputMag = 0.0f;
}

/* Applies the character state to its model: position, heading, and registers a camera focus point. */
#pragma dont_inline on
void fn_1_AA0C(M742CHAR *work, s32 model)
{
    M742CHARPARAM *unused = &work->param;
    f32 x;
    f32 limit;
    f32 y;
    f32 z;
    f32 cur;
    f32 ang;
    f32 ang2;

    cur = work->modelRot.y;
    ang = fmod(cur, 360.0);
    ang2 = ang;
    work->modelRot.y = ang2;
    if (work->modelRot.y < 0.0) {
        work->modelRot.y += 360.0;
    }
    y = work->pos.y - work->body.radius;
    Hu3DModelPosSet(model, work->pos.x, y, work->pos.z);
    Hu3DModelRotSetV(model, &work->modelRot);
    work->unk304++;
    x = work->pos.x;
    y = 250.0f;
    z = work->pos.z;
    limit = 1100.0f;
    if (x < -limit) {
        x = -limit;
    }
    if (x > limit) {
        x = limit;
    }
    fn_1_E38(work->camMask, x, y, z, 250.0f);
    fn_1_F5C(work->camMask, work->pos.x, work->pos.y, work->pos.z, 200.0f);
}
#pragma dont_inline reset

s32 fn_1_AF18(s32 a0)
{
    M742CHAR *work;
    s32 i;
    OMOBJ *obj;
    M742CHAR *tmp;

    for (i = 0; i < 4; i++) {
        obj = lbl_1_bss_654[i];
        tmp = *(M742CHAR **)((u8 *)obj + 0x5c);
        work = tmp;
        if (work->playerNo == a0 && work->computer == 0) {
            return 1;
        }
    }
    return 0;
}

void fn_1_AF98(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M742DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_DA8;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_B084);
    lbl_1_bss_FA8[0] = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_6AC; desc->count != -1; desc++) {
        fn_1_B0C4(objman, desc);
    }
}

void fn_1_B080(void)
{
}

void fn_1_B084(OMOBJ *obj)
{
    s32 *data = obj->data;

    data[0] = 0;
    obj->objFunc = fn_1_B0B0;
}

void fn_1_B0B0(OMOBJ *obj)
{
    void *data = obj->data;
}

#pragma dont_inline on
void fn_1_B0C4(HUPROCESS *objman, M742DESC *desc)
{
    OMOBJ *obj;
    M742PROP *work2;
    M742DESCMOT *mot;
    s32 i;
    s32 j;
    s32 model;
    M742PROP *work;
    s32 dataNum;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 6, 0, desc->func);
        fn_1_B31C(obj);
        work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M742PROP), HU_MEMNUM_OVL);
        obj->data = work;
        memset(work, 0, sizeof(M742PROP));
        obj->stat |= 0x100;
        work2 = work;
        work->desc = desc;
        work->index = desc->id + i;
        work2->curMotion = -1;
        for (j = 0; j < 1; j++) {
            obj->mdlId[j] = -1;
        }
        for (j = 0; j < 6; j++) {
            obj->mtnId[j] = -1;
        }
        if (desc->dataNum >= 0) {
            if (desc->type != 0) {
                model = fn_1_6250(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 6;) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = fn_1_6358(model, dataNum);
                }
                j++;
                mot++;
            }
        }
        if (desc->pos != NULL) {
            work2->pos = *desc->pos;
        }
        work->startPos = work2->pos;
        work2->modelRot.y = desc->rotY;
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

void fn_1_B31C(OMOBJ *obj)
{
    OMOBJ **slot = lbl_1_bss_DA8;
    s32 i;

    for (i = 0; i < 0x80; i++, slot++) {
        if (*slot == NULL) {
            *slot = obj;
            break;
        }
    }
}

OMOBJ *fn_1_B370(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **slot;
    M742PROP *work;
    s32 i;

    slot = lbl_1_bss_DA8;
    for (i = 0; i < 0x80; i++, slot++) {
        obj = *slot;
        if (obj != NULL) {
            work = obj->data;
            if (work->desc->kind == kind && work->index == index) {
                return obj;
            }
        }
    }
    return NULL;
}

void fn_1_B3F8(OMOBJ *obj, s32 a1)
{
    extern f64 lbl_1_rodata_480;
    extern f32 lbl_1_rodata_488;
    extern f32 lbl_1_rodata_48C;
    M742PROP *base;
    M742CHAR *work;
    M742DESCMOT *mot;
    s32 model;
    s32 motion;
    u32 attr;

    base = (M742PROP *)obj->data;
    work = (M742CHAR *)base;
    if (a1 == -1) {
        work->curMotion = -1;
        work->landing = 0;
        return;
    }
    if (work->curMotion == a1) {
        return;
    }
    if (a1 >= 6) {
        return;
    }
    motion = obj->mtnId[a1];
    base->frameCount = 0;
    work->unk304 = 0;
    if (motion == -1) {
        work->curMotion = -1;
        work->landing = 0;
        return;
    }
    model = *obj->mdlId;
    mot = &base->desc->motions[a1];
    attr = mot->attr;
    work->attr = attr;
    if (work->curMotion < 0 || lbl_1_rodata_480 == mot->speed || fn_1_2134(0) != 0) {
        Hu3DMotionSet(model, motion);
        Hu3DModelAttrSet(model, attr);
    } else {
        attr &= 0xBFFFFFFE;
        Hu3DMotionShiftSet(model, motion, lbl_1_rodata_488, lbl_1_rodata_48C * mot->speed, attr);
    }
    if (attr & 0x40000004) {
        Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(motion));
    }
    work->curMotion = a1;
}

s32 fn_1_B570(OMOBJ *obj)
{
    M742CHAR *work = obj->data;
    M742CHAR *work2 = work;
    s32 model = *obj->mdlId;

    if (work2->curMotion == -1) {
        return 1;
    }
    if (Hu3DMotionEndCheck(model)) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            return 1;
        }
    }
    return 0;
}

void fn_1_B604(OMOBJ *obj)
{
    M742CHAR *work = obj->data;
    M742CHAR *work2 = work;
    s32 model = *obj->mdlId;

    if (work2->attr & 0x40000001) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            Hu3DModelAttrSet(model, 0x40000001);
            work2->attr &= ~0x40000001;
        }
    }
    if (work2->landing != 0) {
        if (fn_1_B570(obj) != 0) {
            work2->landing = 0;
        }
    }
}

/* Wraps an angle into (-360, 360). */
static inline f32 M742AngleWrap(f32 angle)
{
    return fmod(angle, 360.0);
}

void fn_1_B704(OMOBJ *obj)
{
    M742CHAR *work = obj->data;
    M742CHAR *p = work;
    s32 model = *obj->mdlId;

    p->modelRot.y = M742AngleWrap(p->modelRot.y);
    p->modelRot.x = p->modelRot.z = 0.0f;

    Hu3DModelPosSetV(model, &p->pos);
    Hu3DModelRotSetV(model, &p->modelRot);

    if (p->landing != 0 && fn_1_B570(obj) != 0) {
        p->landing = 0;
    }

    work->phase += 1;
}

void fn_1_B840(OMOBJ *obj)
{
}

void fn_1_B844(OMOBJ *obj)
{
    void *data = obj->data;
    s32 model = obj->mdlId[0];

    fn_1_29FC(model, 0, 1);
    Hu3DModelAttrSet(model, 0x4000);
    obj->objFunc = fn_1_B8AC;
}

void fn_1_B8AC(OMOBJ *obj)
{
}

void fn_1_B8B0(OMOBJ *obj)
{
    struct B30 { s32 w[12]; };
    struct B38 { s32 w[14]; };
    struct B48 { s32 w[18]; };
    M742STAGEBODY *blk;

    blk = (M742STAGEBODY *)lbl_1_bss_668;
    memset(blk, 0, 0x740);

    *(struct B30 *)blk = *(struct B30 *)lbl_1_rodata_498;
    blk->ext.body.obj = obj;
    *(s32 *)((u8 *)blk + 0x2C) = fn_1_6250(0x780002);
    Hu3DModelAttrSet((s16)*(s32 *)((u8 *)blk + 0x2C), 1);

    fn_1_12044(blk++);
    *(struct B38 *)blk = *(struct B38 *)lbl_1_rodata_4C8;

    fn_1_12044(blk++);
    *(struct B38 *)blk = *(struct B38 *)lbl_1_rodata_500;

    fn_1_12044(blk++);
    *(struct B48 *)blk = *(struct B48 *)lbl_1_rodata_538;

    fn_1_12044(blk++);
    *(struct B48 *)blk = *(struct B48 *)lbl_1_rodata_580;
    blk->ext.body.obj = obj;

    fn_1_12044(blk++);
    *(struct B48 *)blk = *(struct B48 *)lbl_1_rodata_5C8;

    fn_1_12044(blk++);
    *(struct B48 *)blk = *(struct B48 *)lbl_1_rodata_5C8;
    blk->ext.body.id += 1;
    *(void **)((u8 *)blk + 0x30) = lbl_1_data_E84;

    fn_1_12044(blk++);
    *(struct B48 *)blk = *(struct B48 *)lbl_1_rodata_5C8;
    blk->ext.body.id += 2;
    *(void **)((u8 *)blk + 0x30) = lbl_1_data_F54;

    fn_1_12044(blk++);
    *(void (**)(OMOBJ *))((u8 *)obj + 0x14) = fn_1_BBF0;
}

void fn_1_BBF0(OMOBJ *obj)
{
    M742PROP *work = obj->data;
    void *data = work;

    switch (work->counter) {
        case 0:
            work->counter++;
            break;
    }
}

void fn_1_BC28(OMOBJ *obj)
{
    extern f32 lbl_1_rodata_488;
    extern f32 lbl_1_rodata_610;
    extern f32 lbl_1_rodata_614;
    extern f32 lbl_1_rodata_618;
    extern f32 lbl_1_rodata_61C;
    M742CHAR *c;
    u8 *w;
    u8 *b;
    s16 model;
    s32 link;
    u8 *d;

    c = obj->data;
    w = (u8 *)c;
    model = obj->mdlId[0];

    *(s32 *)(w + 0x2C8) = fn_1_2194(c->charNo);
    Hu3DModelCameraSet((s32)model, (u16)*(s32 *)(w + 0x2C8));
    link = Hu3DModelLink((s32)model);
    *(s32 *)((u8 *)c + 0x4D0) = link;
    Hu3DModelCameraSet(link, (u16)*(s32 *)(w + 0x2C8));
    Hu3DModelAttrSet(link, 0x00800000);
    Hu3DModelLayerSet(link, 5);
    Hu3DModelShadowReset(link);

    *(f32 *)((u8 *)c + 0x4AC) = lbl_1_rodata_488;
    *(f32 *)((u8 *)c + 0x4B0) = lbl_1_rodata_488;
    *(f32 *)((u8 *)c + 0x4B4) = lbl_1_rodata_488;
    *(f32 *)((u8 *)c + 0x4B8) = lbl_1_rodata_610;

    b = w;
    *(s32 *)(b + 0x00) = 1;
    *(s32 *)(b + 0x04) = fn_1_21B0(c->charNo) | 0x100 | 0x40;
    *(s32 *)(b + 0x08) = 1;
    *(s32 *)(b + 0x0C) = c->charNo;
    *(s32 *)(b + 0x10) = 0;
    *(OMOBJ **)(b + 0x14) = obj;
    *(void (**)(OMOBJ *))(b + 0x1C) = fn_1_C324;
    *(void (**)(OMOBJ *))(b + 0x24) = fn_1_C320;
    *(u8 **)(b + 0x28) = w + 0x2CC;
    *(u8 **)(b + 0x2C) = w + 0x2D8;
    *(Vec *)(b + 0x30) = *(Vec *)(w + 0x2CC);
    *(f32 *)(b + 0x3C) = lbl_1_rodata_614;
    *(f32 *)(b + 0x40) = lbl_1_rodata_618;
    *(f32 *)(b + 0x44) = lbl_1_rodata_614;
    *(f32 *)(b + 0x48) = lbl_1_rodata_610;

    *(f32 *)(w + 0x2D0) = *(f32 *)(w + 0x2D0) + *(f32 *)(w + 0x3C);

    *(s32 *)(b + 0x54) = 1;
    *(s32 *)(b + 0x58) = 1;

    d = b + 0x60;
    *(f32 *)(d + 0x00) = *(f32 *)(b + 0x44);
    *(f32 *)(d + 0x04) = *(f32 *)(b + 0x3C);
    *(s32 *)(d + 0x10) = 1;
    *(s32 *)(d + 0x14) = c->charNo;
    *(s32 *)(d + 0x18) = -1;
    *(f32 *)(d + 0x08) = lbl_1_rodata_61C;
    *(s32 *)(d + 0x2C) = 0x01000005;

    fn_1_11FCC(b);

    obj->objFunc = fn_1_BE3C;
}

/* Prop step: spawns once fn_1_2184 is set (one shot), before that it falls, steers and clamps its height. */
void fn_1_BE3C(OMOBJ *obj)
{
    M742PROP *data = obj->data;
    M742PROP *prop = data;
    s32 model = obj->mdlId[0];

    switch (data->counter) {
        case 0:
            data->counter++;
        case 1:
            if (fn_1_2184() != 0) {
                data->counter++;
                prop->pos.x = 0.0f;
                prop->pos.y = prop->radius;
                prop->pos.z = -5400.0f;
                prop->vel.x = prop->vel.y = prop->vel.z = 0.0f;
                prop->unk000 = 0;
                prop->unk054 = 0;
                prop->unk08C = 0;
                prop->lastPos = prop->pos;
                data->quat.x = 0.0f;
                data->quat.y = 0.0f;
                data->quat.z = 0.0f;
                data->quat.w = 1.0f;
                break;
            }
            prop->vel.x *= 0.98;
            prop->vel.z *= 0.98;
            if (prop->hitObj == NULL) {
                prop->vel.y -= 1.0896277777777779;
            } else {
                prop->vel.y = -5.44813871383667f;
            }
            if (prop->pos.y > 75.0) {
                f32 vx = prop->vel.x;
                f32 vz = prop->vel.z;
                f32 speed = sqrtf(vx * vx + vz * vz);
                f32 maxSpeed = 20.0f;

                if (speed > maxSpeed) {
                    f32 ang = 180.0 * (atan2(vx, vz) / M_PI);

                    vx = maxSpeed * sin(M_PI * ang / 180.0);
                    vz = maxSpeed * cos(M_PI * ang / 180.0);
                    prop->vel.x = prop->vel.x + 0.2 * (vx - prop->vel.x);
                    prop->vel.z = prop->vel.z + 0.2 * (vz - prop->vel.z);
                }
            }
            PSVECAdd(&prop->pos, &prop->vel, &prop->pos);
            if (prop->pos.y <= -1000.0 + prop->radius) {
                prop->pos.y = -1000.0 + prop->radius;
            }
            prop->inside = fabs(prop->pos.x) < 200.0;
            break;
    }
}

void fn_1_C320(OMOBJ *obj)
{
}

static inline OMOBJ *fn_1_ED18_find(s32 charNo)
{
    OMOBJ *obj;
    OMOBJ **slot;
    M742PROP *work;
    s32 i;

    slot = lbl_1_bss_DA8;
    for (i = 0; i < 0x80; i++, slot++) {
        obj = *slot;
        if (obj != NULL) {
            work = obj->data;
            if (work->desc->kind == 2 && work->index == charNo) {
                return obj;
            }
        }
    }
    return NULL;
}

void fn_1_C324(OMOBJ *obj)
{
    extern f32 lbl_1_rodata_488;
    extern f64 lbl_1_rodata_480;
    extern f32 lbl_1_rodata_610;
    extern f64 lbl_1_rodata_690;
    extern f32 lbl_1_rodata_688;
    extern f32 lbl_1_rodata_68C;
    extern f32 lbl_1_rodata_698;
    extern f32 lbl_1_rodata_614;
    extern f32 lbl_1_rodata_69C;
    extern f32 lbl_1_rodata_6A0;
    extern f32 lbl_1_rodata_6A4;
    extern void fn_800A7FB0(void *a, void *b);

    M742PROP *data = obj->data;
    M742PROP *prop = data;
    s32 model = obj->mdlId[0];
    s32 shadow0 = data->shadowMdl[0];
    u32 vis;
    f32 dx;
    f32 dz;
    f32 len;
    Quaternion rot;
    Vec c;
    Vec b;
    Vec a;

    vis = fn_1_23F4(prop->camMask, &prop->pos, (Vec *)lbl_1_data_1024, lbl_1_rodata_688, lbl_1_rodata_68C,
                    lbl_1_rodata_68C);
    Hu3DModelCameraSet(model, (u16)vis);
    Hu3DModelCameraSet(shadow0, (u16)vis);

    dx = prop->pos.x - prop->lastPos.x;
    dz = prop->pos.z - prop->lastPos.z;
    len = sqrtf(dx * dx + dz * dz);

    if (len > lbl_1_rodata_480) {
        b.x = lbl_1_rodata_488;
        b.y = lbl_1_rodata_610;
        b.z = lbl_1_rodata_488;
        a.x = dx;
        a.y = lbl_1_rodata_488;
        a.z = dz;
        PSVECNormalize(&a, &a);
        PSVECCrossProduct(&b, &a, &c);
        C_QUATRotAxisRad(&rot, &c, (f32)(len / lbl_1_rodata_690));
        PSQUATMultiply(&rot, &data->quat, &data->quat);
        fn_800A7FB0(&data->quat, &data->quat);
    }

    PSMTXQuat(data->mtx, &data->quat);
    PSMTXCopy(data->mtx, (f32 (*)[4])((u8 *)Hu3DData + model * 0x134 + 0xF0));
    PSMTXCopy(data->mtx, (f32 (*)[4])((u8 *)Hu3DData + shadow0 * 0x134 + 0xF0));

    Hu3DModelPosSetV(model, &prop->pos);
    Hu3DModelScaleSet(model, lbl_1_rodata_698, lbl_1_rodata_698, lbl_1_rodata_698);
    Hu3DModelPosSetV(shadow0, &prop->pos);
    Hu3DModelScaleSet(shadow0, lbl_1_rodata_698, lbl_1_rodata_698, lbl_1_rodata_698);

    fn_1_FF64(data->index, &prop->pos);

    if (MgSeqModeGet() == 5) {
        f32 x = prop->pos.x;
        f32 y = lbl_1_rodata_614;
        f32 z = prop->pos.z;
        f32 lim = lbl_1_rodata_69C;

        if (x < -lim) {
            x = -lim;
        }
        if (x > lim) {
            x = lim;
        }
        fn_1_E38(prop->camMask, x, y, z, lbl_1_rodata_6A0);
    }

    fn_1_F5C(prop->camMask, prop->pos.x, prop->pos.y, prop->pos.z, lbl_1_rodata_6A4);
}

void fn_1_C770(OMOBJ *obj)
{
    M742BODY *body;
    M742CHAR *ch;
    M742PROP *work;
    s32 model1;
    s32 model2;
    s32 model;
    s32 layer;

    work = obj->data;
    ch = (M742CHAR *)work;
    model = obj->mdlId[0];
    layer = work->desc->layer;

    ch->playerNo = work->index & 1;
    ch->camMask = fn_1_2194(ch->playerNo);
    Hu3DModelCameraSet(model, (u16)ch->camMask);
    fn_1_B3F8(obj, 0);
    Hu3DModelAttrSet(model, 1);
    ch->pos.y = -350.0f;
    ch->pos.z = ch->pos.z - 250.0 * (f32)(work->index >> 1);

    model1 = Hu3DModelCreate(HuDataSelHeapReadNum(0x78000C, 0x10000000, 2));
    work->shadowMdl[0] = model1;
    Hu3DModelCameraSet(model1, (u16)ch->camMask);
    Hu3DModelLayerSet(model1, layer);
    Hu3DModelAttrSet(model1, 1);
    Hu3DModelShadowMapSet(model1);

    model2 = Hu3DModelCreate(HuDataSelHeapReadNum(0x78000D, 0x10000000, 2));
    work->shadowMdl[1] = model2;
    Hu3DModelCameraSet(model2, (u16)ch->camMask);
    Hu3DModelLayerSet(model2, layer);
    Hu3DModelAttrSet(model2, 1);
    Hu3DModelShadowMapSet(model2);

    body = (M742BODY *)ch;
    body->active = 1;
    body->mask = fn_1_21B0(work->index & 1) | 0x100;
    body->type = 2;
    body->id = work->index;
    body->kind = 0;
    body->obj = obj;
    body->update = (void *)fn_1_D5C4;
    body->hit = NULL;
    body->pos = &ch->pos;
    body->vel = &ch->vel;
    body->lastPos = ch->pos;
    body->radius = 80.0f;
    body->unk40 = -100.0f;
    body->unk44 = 100.0f;
    body->unk48 = 0.0f;

    fn_1_11FCC(body);
    obj->objFunc = fn_1_C9C0;
}

/* Jumping prop (fn_1_C324): waits, picks a spot near its character, leaps out of the floor (models A and B play the
 * splash), drops back below the floor; parks at a slot when the game ends. */
void fn_1_C9C0(OMOBJ *obj)
{
    M742PATROL *work = obj->data;
    M742PROP *prop = (M742PROP *)work;
    s32 model = *obj->mdlId;
    s32 modelA = work->model[0];
    s32 modelB = work->model[1];
    Vec pos;
    f32 dz;
    s32 idx;
    s32 won;

    switch (work->state) {
        case 0:
            work->state++;
            work->timer = 90.0 + 6.0 * work->index;
            break;
        case 1:
            if (--work->timer > 0) {
                break;
            }
            work->state = 3;
            work->count = 10;
            prop->pos.x = 800.0 * (3.0517578125e-05 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
            break;
        case 2:
            if (work->started == 0 && MgSeqModeGet() == 6) {
                work->started = 1;
                work->state = 12;
                prop->vel.x = 0.0f;
                prop->vel.y = 0.0f;
                prop->vel.z = 0.0f;
                fn_1_B3F8(obj, 0);
            }
            fn_1_ED18(prop->playerNo, &pos, NULL);
            dz = pos.z - prop->pos.z;
            if (dz > 1200.0 || dz < -400.0) {
                break;
            }
            if (--work->timer > 0) {
                break;
            }
            work->state++;
            work->count = 10;
            prop->pos.x = 600.0 * (3.0517578125e-05 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
        case 3:
            if ((work->count & 1) == 0) {
                pos = prop->pos;
                pos.y = 0.0f;
                fn_1_F6B0(prop->playerNo, &pos, 40.0f, 20.0f, 5.0f, 1);
            }
            if (--work->count > 0) {
                break;
            }
            work->state++;
            prop->pos.y = -480.0f;
            work->target.y = 20.0f;
            prop->vel.y = 5.0f;
            work->count = (work->target.y - prop->pos.y) / prop->vel.y;
            fn_1_B3F8(obj, 1);
            Hu3DModelAttrReset(model, 1);
            Hu3DModelAttrReset(model, 0x40000001);
            Hu3DModelAttrReset(model, 0x40000004);
            Hu3DModelAttrSet(model, 0x40000002);
            Hu3DMotionTimeSet(model, 0.0f);
            Hu3DModelAttrReset(modelA, 1);
            Hu3DModelAttrReset(modelA, 0x40000002);
            Hu3DMotionTimeSet(modelA, 0.0f);
            break;
        case 4:
            if ((work->count & 3) == 0) {
                pos = prop->pos;
                pos.y = 0.0f;
                fn_1_F6B0(prop->playerNo, &pos, 40.0f, 20.0f, 5.0f, 1);
            }
            if (--work->count <= 9) {
                Hu3DModelAttrReset(model, 0x40000002);
            }
            if ((prop->pos.y += prop->vel.y) >= work->target.y) {
                prop->vel.y = 0.0f;
            }
            if (Hu3DMotionEndCheck(modelA)) {
                Hu3DModelAttrSet(modelA, 1);
                Hu3DModelAttrReset(modelB, 1);
                Hu3DModelAttrSet(modelB, 0x40000002);
                Hu3DMotionTimeSet(modelB, 0.0f);
                work->state++;
                work->sePlayed = 0;
            }
            break;
        case 5:
            if ((work->count & 1) == 0) {
                pos = prop->pos;
                pos.y = 0.0f;
                fn_1_F6B0(prop->playerNo, &pos, 40.0f, 20.0f, 5.0f, 1);
            }
            if (--work->count <= 9) {
                Hu3DModelAttrReset(model, 0x40000002);
                if (work->sePlayed == 0 && MgSeqModeGet() != 2 && (prop->camMask & work->visMask) != 0) {
                    fn_1_545C(prop->camMask, 0x641, &prop->pos);
                    work->sePlayed = 1;
                }
            }
            if ((prop->pos.y += prop->vel.y) < work->target.y) {
                break;
            }
            Hu3DModelAttrReset(model, 0x40000002);
            work->state++;
            break;
        case 6:
            if (fn_1_B570(obj) != 0) {
                fn_1_B3F8(obj, 0);
                work->state++;
                work->timer = (s32)(60.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF))) + 60;
            case 7:
                if (work->started == 0) {
                    if (MgSeqModeGet() == 6 && work->timer > 15) {
                        work->timer = 15;
                    }
                    if (--work->timer <= 0) {
                        work->state++;
                        work->count = 15;
                        fn_1_B3F8(obj, 2);
                        Hu3DModelAttrReset(model, 0x40000001);
                    }
                }
            }
            break;
        case 8:
            if ((work->count & 1) == 0) {
                pos = prop->pos;
                pos.y = 0.0f;
                fn_1_F6B0(prop->playerNo, &pos, 30.0f, 10.0f, 10.0f, 1);
            }
            if (--work->count > 0) {
                break;
            }
            work->state++;
            work->count = 0;
        case 9:
            if ((work->count & 1) == 0) {
                pos = prop->pos;
                pos.y = 0.0f;
                fn_1_F6B0(prop->playerNo, &pos, 40.0f, 20.0f, 5.0f, 1);
            }
            if (++work->count < 9) {
                break;
            }
            work->state++;
            work->count = 0;
            if (MgSeqModeGet() != 2 && (prop->camMask & work->visMask) != 0) {
                fn_1_545C(prop->camMask, 0x642, &prop->pos);
            }
        case 10:
            if ((work->count & 1) == 0) {
                pos = prop->pos;
                pos.y = 0.0f;
                fn_1_F6B0(prop->playerNo, &pos, 40.0f, 20.0f, 5.0f, 1);
            }
            if ((prop->pos.y -= 5.0) > -40.0) {
                break;
            }
            work->state++;
            work->count = 0;
            Hu3DModelAttrReset(modelB, 0x40000002);
            break;
        case 11:
            if ((prop->pos.y -= 5.0) > -200.0) {
                break;
            }
            work->state = 2;
            work->timer = (s32)(30.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF))) + 30;
            Hu3DModelAttrSet(model, 1);
            Hu3DModelAttrSet(modelB, 1);
            break;
        case 12:
            if (fn_1_2184() == 0) {
                break;
            }
            prop->unk000 = 0;
            won = fn_1_2614(0);
            if (won == 0) {
                break;
            }
            idx = work->index >> 1;
            work->timer = ((s32 *)lbl_1_data_1090)[idx];
            if (won != 0) {
                prop->pos = ((Vec *)lbl_1_data_1030)[idx];
            } else {
                prop->pos = ((Vec *)lbl_1_data_1060)[idx];
            }
            work->state++;
        case 13:
            if (--work->timer <= 0) {
                work->state = 3;
                work->count = 2;
            }
            break;
    }
    fn_1_B604(obj);
}

/* Prop model update: camera mask, wrapped Y rotation, then the prop model and its two shadow models. */
void fn_1_D5C4(OMOBJ *obj)
{
    M742PROP *data = obj->data;
    M742PROP *prop = data;
    s32 model = obj->mdlId[0];
    s32 shadow0 = data->shadowMdl[0];
    s32 shadow1 = data->shadowMdl[1];
    f32 angle;
    f32 r;
    f32 wrapped;

    data->visMask = fn_1_23F4(prop->camMask, &prop->pos, (Vec *)lbl_1_data_10D8, 300.0f, 300.0f, 300.0f);
    Hu3DModelCameraSet(model, (u16)data->visMask);
    angle = prop->modelRot.y;
    r = fmod(angle, 360.0);
    wrapped = r;
    prop->modelRot.y = wrapped;
    prop->modelRot.x = prop->modelRot.z = 0.0f;
    Hu3DModelPosSetV(model, &prop->pos);
    Hu3DModelRotSetV(model, &prop->modelRot);
    Hu3DModelPosSet(shadow0, prop->pos.x, 0.0f, prop->pos.z);
    Hu3DModelRotSetV(shadow0, &prop->modelRot);
    Hu3DModelPosSet(shadow1, prop->pos.x, 0.0f, prop->pos.z);
    Hu3DModelRotSetV(shadow1, &prop->modelRot);
}

void fn_1_D728(OMOBJ *obj)
{
    M742BODY *body;
    M742CHAR *ch;
    M742PROP *work;
    void *buf;
    s32 idx;
    s16 model;

    work = *(M742PROP **)((u8 *)obj + 0x5C);
    ch = (M742CHAR *)work;
    model = *(s16 *)*(void **)((u8 *)obj + 0x40);

    ch->playerNo = work->index & 1;
    ch->camMask = fn_1_2194(ch->playerNo);
    Hu3DModelCameraSet((s32)model, (u16)ch->camMask);

    idx = work->index >> 1;
    ch->pos = ((Vec *)lbl_1_data_11B4)[idx];
    work->startPos = ch->pos;
    ch->modelRot.y = ((f32 *)lbl_1_data_11D8)[idx];
    *(f32 *)&work->unk418[0x430 - 0x418] = ch->modelRot.y;

    fn_1_B3F8(obj, 0);
    body = (M742BODY *)ch;

    body->active = 1;
    body->mask = fn_1_21B0(work->index & 1) | 0x100;
    body->type = 3;
    body->id = work->index;
    body->kind = 0xB;
    body->obj = obj;
    body->hit = (void *)1;
    body->pos = NULL;
    body->vel = (Vec *)1;

    buf = HuMemDirectMallocNum(0, 0xD0, 0x10000000);
    *(void **)&body->lastPos = buf;
    memcpy(buf, lbl_1_data_10E4, 0xD0);

    fn_1_DFE8(obj);
    fn_1_12044(body);
    *(void (**)(OMOBJ *))((u8 *)obj + 0x14) = fn_1_D8A0;
}

/* Wraps an angle into (-360, 360). */
static inline f32 fn_1_D8A0_wrap(f32 angle)
{
    return fmod(angle, 360.0);
}

/* Patrol prop: turns toward its walk angle, waits, walks 500 units, waits, then turns around; parks at a slot when the game ends. */
void fn_1_D8A0(OMOBJ *obj)
{
    M742PATROL *work = obj->data;
    M742PROP *prop = (M742PROP *)work;
    s32 model = *obj->mdlId;
    f32 speed = 2.5f;
    f32 dist = 500.0f;
    s32 frames = dist / speed;
    f32 angle;
    s32 idx;

    if (work->started == 0 && MgSeqModeGet() == 6) {
        work->started = 1;
        work->state = 6;
        prop->vel.x = 0.0f;
        prop->vel.y = 0.0f;
        prop->vel.z = 0.0f;
        fn_1_B3F8(obj, 4);
    }
    switch (work->state) {
        case 0:
            work->state++;
            work->laps = 0;
            work->angle = work->baseAngle;
            work->target = work->startPos;
            break;
        case 1:
            prop->pos.x += 0.01 * (work->target.x - prop->pos.x);
            prop->pos.z += 0.01 * (work->target.z - prop->pos.z);
            prop->modelRot.y = fn_1_6468(prop->modelRot.y, work->angle, 0.02f);
            if (fabs(fn_1_6584(prop->modelRot.y, work->angle)) > 3.0) {
                break;
            }
            prop->modelRot.y = work->angle;
            work->state++;
            work->timer = (s32)(30.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF))) + 30;
            fn_1_B3F8(obj, 0);
        case 2:
            if (--work->timer > 0) {
                break;
            }
            work->state++;
            work->count = 0;
            fn_1_B3F8(obj, 4);
            angle = prop->modelRot.y;
            prop->vel.x = speed * sin(M_PI * angle / 180.0);
            prop->vel.z = speed * cos(M_PI * angle / 180.0);
            break;
        case 3:
            if (++work->count < frames) {
                break;
            }
            work->state++;
            work->timer = (s32)(30.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF))) + 60;
            fn_1_B3F8(obj, 0);
            prop->vel.x = prop->vel.z = 0.0f;
        case 4:
            if (--work->timer > 0) {
                break;
            }
            work->state++;
            work->timer = 12;
            fn_1_B3F8(obj, 4);
        case 5:
            if (--work->timer > 0) {
                break;
            }
            work->state = 1;
            work->timer = (s32)(30.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF))) + 30;
            work->laps++;
            work->angle = work->baseAngle;
            work->target = work->startPos;
            if (work->laps & 1) {
                angle = fn_1_D8A0_wrap(180.0 + work->angle);
                work->angle = angle;
                work->target.x -= dist * sin(M_PI * angle / 180.0);
                work->target.z -= dist * cos(M_PI * angle / 180.0);
            }
            break;
        case 6:
            if (fn_1_2184() != 0) {
                work->state++;
                prop->unk000 = 0;
                idx = work->index >> 1;
                prop->modelRot.y = ((f32 *)lbl_1_data_122C)[idx];
                if (fn_1_2614(0) != 0) {
                    prop->pos = ((Vec *)lbl_1_data_11E4)[idx];
                } else {
                    prop->pos = ((Vec *)lbl_1_data_1208)[idx];
                }
            }
            break;
    }
    PSVECAdd(&prop->pos, &prop->vel, &prop->pos);
    fn_1_B604(obj);
    fn_1_DFE8(obj);
    fn_1_E130(obj);
}

void fn_1_DFE8(OMOBJ *obj)
{
    M742PROP *work = obj->data;
    M742PROP *prop = work;
    M742PATH *path = (M742PATH *)prop;
    M742PATHSEG *seg = path->seg;
    M742PATHSEG *src = (M742PATHSEG *)lbl_1_data_10E4;
    f32 angle;
    f32 s;
    f32 c;
    f32 x;
    f32 z;

    path->ready = 0;
    angle = -prop->modelRot.y;
    s = (f32)sin(3.14159265358979323846 * angle / 180.0);
    c = (f32)cos(3.14159265358979323846 * angle / 180.0);
    for (;;) {
        x = src->pos.x;
        z = src->pos.z;
        seg->pos.x = prop->pos.x + x * c - z * s;
        seg->pos.z = prop->pos.z + x * s + z * c;
        if (src->next == 0) {
            break;
        }
        src++;
        seg++;
    }
}

/* Prop update: camera mask and focus point, wrapped Y rotation and pose, then a pending motion change is cleared once its motion ended. */
void fn_1_E130(OMOBJ *obj)
{
    M742PROP *data = obj->data;
    M742PROP *prop = data;
    s32 model = obj->mdlId[0];
    u32 mask;

    mask = fn_1_23F4(prop->camMask, &prop->pos, (Vec *)lbl_1_data_1254, 300.0f, 300.0f, 300.0f);
    Hu3DModelCameraSet(model, (u16)mask);
    fn_1_F5C(prop->camMask, prop->pos.x, prop->pos.y, prop->pos.z, 300.0f);

    fn_1_B704(obj);
}

void fn_1_E2E4(OMOBJ *obj)
{
    extern u8 lbl_1_rodata_488[];
    extern u8 lbl_1_rodata_48C[];
    extern u8 lbl_1_rodata_610[];
    extern u8 lbl_1_rodata_614[];
    M742CHAR *data;
    M742CHAR *work;
    M742FxRec *fx;

    data = obj->data;
    work = data;
    work->camMask = 0xFFFF;
    fn_1_B3F8(obj, 1);
    ((M742PROP *)data)->shadowMdl[0] = fn_1_6250(0x780006);
    Hu3DModelLayerSet((s16)((M742PROP *)data)->shadowMdl[0], 4);
    ((M742PROP *)data)->quat.x = *(f32 *)lbl_1_rodata_488;
    ((M742PROP *)data)->quat.y = *(f32 *)lbl_1_rodata_488;
    ((M742PROP *)data)->quat.z = *(f32 *)lbl_1_rodata_488;
    ((M742PROP *)data)->quat.w = *(f32 *)lbl_1_rodata_610;

    fx = (M742FxRec *)((M742PROP *)data)->unk4E0;
    fx->active = 1;
    fx->radius = *(f32 *)lbl_1_rodata_48C;
    fx->position = &work->pos;
    fx->offset = (Vec *)lbl_1_data_1260;
    *(s32 *)fx->unk4 = 0;
    fn_1_FA88(fx);
    *(s32 *)fx->unk4 = 1;
    fn_1_FA88(fx);

    fx = (M742FxRec *)((u8 *)data + 0x4F4);
    fx->active = 1;
    fx->radius = *(f32 *)lbl_1_rodata_614;
    fx->position = (Vec *)((u8 *)data + 0x434);
    fx->offset = (Vec *)lbl_1_data_126C;
    *(s32 *)fx->unk4 = 0;
    fn_1_FA88(fx);
    *(s32 *)fx->unk4 = 1;
    fn_1_FA88(fx);

    obj->objFunc = fn_1_E450;
}

void fn_1_E450(OMOBJ *obj)
{
    extern f32 lbl_1_rodata_488;
    extern f32 lbl_1_rodata_760;
    extern f32 lbl_1_rodata_764;
    extern f32 lbl_1_rodata_768;
    extern f64 lbl_1_rodata_648;
    extern f64 lbl_1_rodata_660;
    extern f64 lbl_1_rodata_668;
    extern f64 lbl_1_rodata_770;
    extern f64 lbl_1_rodata_778;

    M742PROP *data = obj->data;
    M742PROP *work = data;
    s32 model0 = obj->mdlId[0];
    s32 model1 = data->shadowMdl[0];
    s32 limit = 7;
    f32 f31 = lbl_1_rodata_764;
    f32 f30;
    f32 f29;
    f32 f28;
    f64 ax;
    f64 ax2;

    switch (data->counter) {
    case 0:
        data->counter++;
        work->modelRot.y = lbl_1_rodata_768;
        data->waypoint = 1;
        data->headPos = work->pos;
        data->prevHead = data->headPos;
        /* fallthrough */
    case 1:
        if (fn_1_2184() != 0) {
            Hu3DModelAttrSet(model0, 1);
            Hu3DModelAttrSet(model1, 1);
            data->counter++;
            f31 = lbl_1_rodata_488;
        } else {
            Vec *p = (Vec *)(lbl_1_data_1278 + data->waypoint * 12);
            f30 = fn_1_6638(&work->pos, p);
            f29 = fn_1_67D0(&work->pos, p);
            f28 = fn_1_6584(work->modelRot.y, f30);
            ax = __fabs(f28);
            ax2 = ax;
            if (ax2 > lbl_1_rodata_770) {
                f31 = (f32)(f31 * lbl_1_rodata_648);
            }
            work->modelRot.y = fn_1_6468(work->modelRot.y, f30, lbl_1_rodata_760);
            if (f29 < lbl_1_rodata_778) {
                if (++data->waypoint >= limit) {
                    data->waypoint = 0;
                }
            }
        }
        break;
    case 2:
        f31 = lbl_1_rodata_488;
        break;
    default:
        break;
    }

    f30 = work->modelRot.y;
    work->vel.x = (f32)(f31 * sin(lbl_1_rodata_668 * f30 / lbl_1_rodata_660));
    work->vel.z = (f32)(f31 * cos(lbl_1_rodata_668 * f30 / lbl_1_rodata_660));
    PSVECAdd(&work->pos, &work->vel, &work->pos);

    fn_1_B604(obj);
    fn_1_E7DC(obj);
}

/* Prop orientation: a point ahead of the prop follows its heading, the quaternion turns with its movement, then the fn_1_E130 tail. */
void fn_1_E7DC(OMOBJ *obj)
{
    extern f64 lbl_1_rodata_780;
    extern f64 lbl_1_rodata_788;
    extern f64 lbl_1_rodata_480;
    extern f32 lbl_1_rodata_698;
    extern f32 lbl_1_rodata_488;
    extern f32 lbl_1_rodata_610;
    extern void fn_800A7FB0(void *a, void *b);

    M742PROP *data = obj->data;
    M742PROP *prop = data;
    s32 m1 = obj->mdlId[0];
    s32 m2 = data->shadowMdl[0];
    f32 scale = lbl_1_rodata_698;
    f32 radius = (f32)(lbl_1_rodata_780 * scale);
    f32 heading = prop->modelRot.y;
    f32 dx;
    f32 dz;
    f32 len;
    u32 mask;
    Quaternion rot;
    Vec c;
    Vec b;
    Vec a;

    data->headPos.x = prop->pos.x + radius * sin(M_PI * heading / 180.0);
    data->headPos.y = prop->pos.y + radius;
    data->headPos.z = prop->pos.z + radius * cos(M_PI * heading / 180.0);
    Hu3DModelPosSetV(m2, &data->headPos);
    Hu3DModelScaleSet(m2, scale, scale, scale);

    dx = data->headPos.x - data->prevHead.x;
    dz = data->headPos.z - data->prevHead.z;
    data->prevHead = data->headPos;

    len = sqrtf(dx * dx + dz * dz);
    if (len > lbl_1_rodata_480) {
        b.x = lbl_1_rodata_488;
        b.y = lbl_1_rodata_610;
        b.z = lbl_1_rodata_488;
        a.x = dx;
        a.y = lbl_1_rodata_488;
        a.z = dz;
        PSVECNormalize(&a, &a);
        PSVECCrossProduct(&b, &a, &c);
        C_QUATRotAxisRad(&rot, &c, (f32)(len / (lbl_1_rodata_788 * radius)));
        PSQUATMultiply(&rot, &data->quat, &data->quat);
        fn_800A7FB0(&data->quat, &data->quat);
        PSMTXQuat(data->mtx, &data->quat);
        PSMTXCopy(data->mtx, (f32 (*)[4])((u8 *)Hu3DData + m2 * 0x134 + 0xF0));
    }

    mask = fn_1_23F4(prop->camMask, &prop->pos, (Vec *)lbl_1_data_12CC, 300.0f, 300.0f, 300.0f);
    Hu3DModelCameraSet(m1, (u16)mask);
    mask = fn_1_23F4(prop->camMask, &data->headPos, (Vec *)lbl_1_data_12CC, 300.0f, 300.0f, 300.0f);
    Hu3DModelCameraSet(m2, (u16)mask);

    {
        M742PROP *data2 = obj->data;
        M742PROP *prop2 = data2;
        s32 m3 = obj->mdlId[0];
        f32 angle = prop2->modelRot.y;
        f32 r;
        f32 wrapped;
        s32 done;

        r = fmod(angle, 360.0);
        wrapped = r;
        prop2->modelRot.y = wrapped;
        prop2->modelRot.x = prop2->modelRot.z = 0.0f;
        Hu3DModelPosSetV(m3, &prop2->pos);
        Hu3DModelRotSetV(m3, &prop2->modelRot);

        if (prop2->motionPending != 0) {
            M742PROP *work;
            s32 m;
            M742PROP *w;

            work = obj->data;
            w = work;
            m = obj->mdlId[0];

            if (w->curMotion == -1) {
                done = 1;
            } else if (Hu3DMotionEndCheck(m) && Hu3DMotionShiftIDGet(m) < 0) {
                done = 1;
            } else {
                done = 0;
            }
            if (done != 0) {
                prop2->motionPending = 0;
            }
        }
        data2->frameCount++;
    }
}

void fn_1_ED18(s32 charNo, Vec *pos, Vec *rot)
{
    OMOBJ *obj = fn_1_ED18_find(charNo);
    M742PROP *work;
    M742PROP *work2;

    if (obj != NULL) {
        work = obj->data;
        work2 = work;
        if (pos != NULL) {
            *pos = work2->pos;
        }
        if (rot != NULL) {
            *rot = work2->vel;
        }
    }
}

void fn_1_EE00(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    lbl_1_bss_FB4 = objman;
    obj = omAddObjEx(lbl_1_bss_FB4, 0x10, 4, 0, -1, fn_1_EEB4);
    lbl_1_bss_FB0 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_EEB8(obj);
    fn_1_F218(obj);
}

void fn_1_EEB0(void)
{
}

void fn_1_EEB4(OMOBJ *obj)
{
}

void fn_1_EEB8(OMOBJ *obj)
{
    s32 i;
    s32 model;
    ANIMDATA *anim;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 j;
    u32 camMask;

    for (i = 0; i < 2; i++) {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(0x780014, HU_MEMNUM_OVL, HEAP_DATA));
        model = Hu3DParticleCreate(anim, 0x80);
        obj->mdlId[i] = model;
        set = Hu3DData[model].hookData;
        Hu3DParticleColSet(model, 0xDA, 0xCB, 0x9E);
        Hu3DParticleBlendModeSet(model, 0);
        Hu3DParticleHookSet(model, fn_1_F004);
        camMask = fn_1_2194(i);
        Hu3DModelCameraSet(model, camMask);
        Hu3DModelLayerSet(model, 5);
        Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
        p = set->data;
        for (j = 0; j < set->maxCnt; j++, p++) {
            p->time = -1;
            p->scale = 0.0f;
        }
    }
}

void fn_1_F004(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx matrix)
{
    HU3D_PARTICLE_DATA *entry = particle->data;
    s32 index;

    for (index = 0; index < particle->maxCnt; index++, entry++) {
        switch (entry->time) {
            case 0:
                entry->time++;
                entry->scale = (f32)(10.0 + 5.0 * (1.52587890625e-05 * (f64)(f32)(s32)(frand() & 0xFFFF)));
                entry->zRot = 0.0f;
                entry->color.a = 180;
            case 1:
                entry->scale += 4.0;
                entry->zRot += 0.008726646192371845;
                entry->color.a -= 4;
                if (entry->pos.y < -100.0 || entry->scale <= 0.0f || entry->color.a > 240) {
                    entry->time = -1;
                    entry->scale = 0.0f;
                } else {
                    PSVECAdd((Vec *)&entry->pos, (Vec *)&entry->accel, (Vec *)&entry->pos);
                    entry->accel.x *= 0.95;
                    entry->accel.y -= 0.1;
                    entry->accel.z *= 0.95;
                }
                break;
        }
    }
    DCStoreRangeNoSync(particle->data, particle->maxCnt * sizeof(HU3D_PARTICLE_DATA));
    PPCSync();
}

void fn_1_F218(OMOBJ *obj)
{
    s32 i;
    s16 modelId;
    HU3D_MODEL *model;
    M742FxSlots *work;

    for (i = 0; i < 2; i++) {
        modelId = Hu3DHookFuncCreate(fn_1_F2DC);
        obj->mdlId[i + 2] = modelId;
        Hu3DModelCameraSet(modelId, fn_1_2194(i));
        Hu3DModelLayerSet(modelId, 3);
        model = &Hu3DData[modelId];
        work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(*work), HU_MEMNUM_OVL);
        model->hookData = work;
        memset(work, 0, sizeof(*work));
    }
}

void fn_1_F2DC(HU3D_MODEL *model, Mtx *view)
{
    M742FxRec *record;
    s32 i;
    s32 j;
    M742FxRec **records = model->hookData;
    f32 angle;
    f32 radius;
    f32 x;
    f32 z;
    Mtx matrix;
    Vec position;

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
    for (i = 0; i < 4; i++) {
        record = records[i];
        if (record != NULL && record->active) {
            radius = record->radius;
            PSVECAdd(record->position, record->offset, &position);
            PSMTXTrans(matrix, position.x, position.y, position.z);
            PSMTXConcat(*view, matrix, matrix);
            GXLoadPosMtxImm(matrix, GX_PNMTX0);
            GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 22);
            GXPosition3f32(0.0f, 0.0f, 0.0f);
            GXColor1u32(0x80);
            for (j = 0, angle = 0.0f; j < 20; j++, angle += 18.0) {
                z = radius * cos(3.141592653589793 * angle / 180.0);
                x = radius * sin(3.141592653589793 * angle / 180.0);
                GXPosition3f32(x, 0.0f, z);
                GXColor1u32(0x50);
            }
            GXPosition3f32(0.0f, 0.0f, radius);
            GXColor1u32(0x50);
            GXEnd();
        }
    }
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
} M742Ptcl;

typedef struct M769PtclSet_s {
    /* 0x00 */ u8 unk00[0x30];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M742Ptcl *data;
} M742PtclSet;

#pragma dont_inline on

#pragma dont_inline off
/* Spawns a particle of effect model `idx` at pos with velocity vel. */
void fn_1_F5EC(s32 idx, Vec *pos, Vec *vel)
{
    OMOBJ *obj = lbl_1_bss_FB0;
    s32 model = obj->mdlId[idx];
    HU3D_PARTICLE *set = Hu3DData[model].hookData;
    HU3D_PARTICLE_DATA *p = set->data;
    s32 i;

    for (i = 0; i < set->maxCnt; i++, p++) {
        if (p->time < 0) {
            p->time = 0;
            p->pos = *pos;
            p->accel = *vel; /* the effect hook moves particles by accel */
            break;
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off

void fn_1_F6B0(s32 idx, Vec *pos, f32 spreadRange, f32 spreadMin, f32 heightRange, s32 count)
{
    s32 i;
    f32 sinA;
    f32 cosA;
    f32 angle;
    f32 radius;
    Vec start;
    Vec vel;

    for (i = 0; i < count; i++) {
        angle = (f32)(360.0 * (1.52587890625e-5 * (f32)((s32)(u16)frand())));
        radius = (f32)(spreadMin + spreadRange * (1.52587890625e-5 * (f32)((s32)(u16)frand())));
        sinA = (f32)(radius * sin(3.1415926535897931 * angle / 180.0));
        cosA = (f32)(radius * cos(3.1415926535897931 * angle / 180.0));
        start.x = pos->x + sinA;
        start.y = pos->y + heightRange * (1.52587890625e-5 * (f32)((s32)(u16)frand()));
        start.z = pos->z + cosA;
        vel.x = 0.1 * sinA + 0.1 * (0.000030517578125 * (f32)((s32)(u16)frand() - 0x8000));
        vel.y = 2.0 + 2.0 * (1.52587890625e-5 * (f32)((s32)(u16)frand()));
        vel.z = 0.1 * cosA + 0.1 * (0.000030517578125 * (f32)((s32)(u16)frand() - 0x8000));
        fn_1_F5EC(idx, &start, &vel);
    }
}

void fn_1_FA88(void *a0)
{
    OMOBJ *obj;
    u8 *model;
    s16 idx;
    void **slot;
    void **p;
    s32 i;

    if (a0 == NULL) {
        return;
    }
    obj = lbl_1_bss_FB0;
    idx = ((s16 *)*(u32 *)((u8 *)obj + 0x40))[*(s32 *)((u8 *)a0 + 0x4) + 2];
    model = (u8 *)Hu3DData + idx * 0x134;
    slot = *(void ***)(model + 0x120);
    p = slot;
    for (i = 0; i < 4; i++, p++) {
        if (*p == NULL) {
            *p = a0;
            break;
        }
    }
}

#pragma push
#pragma dont_inline reset
void fn_1_FB30(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x14, 0, 0, -1, fn_1_FBBC);
    lbl_1_bss_FB8 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M742HUD), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M742HUD));
}
#pragma pop

#pragma push
#pragma dont_inline reset
void fn_1_FBB8(void)
{
}
#pragma pop

#pragma push
#pragma dont_inline reset
void fn_1_FBBC(OMOBJ *obj)
{
    fn_1_FC20(obj);
    obj->objFunc = fn_1_FBF8;
}
#pragma pop

#pragma push
#pragma dont_inline reset
void fn_1_FBF8(OMOBJ *obj)
{
    fn_1_FDDC(obj);
}
#pragma pop

/* Creates the three HUD sprites (data 0x780015..17) in one group. */
#pragma push
#pragma dont_inline reset
void fn_1_FC20(OMOBJ *obj)
{
    void *data = obj->data;
    M742HUD *work = data;
    s32 grp;
    ANIMDATA *anim;
    Vec *p;
    s32 prio;
    s32 bank;

    work->scale = 0.0f;
    grp = HuSprGrpCreate(3);
    work->group = grp;
    HuSprGrpPosSet(grp, 288.0f, 0.0f);
    prio = 200;
    bank = 0;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x780015, HU_MEMNUM_OVL, HEAP_DATA));
    work->height = anim->pat->sizeX;
    HuSprGrpMemberSet(grp, 0, HuSprCreate(anim, prio + 1, bank));
    p = &work->pos[0];
    p->x = 0.0f;
    p->y = 240.0f;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x780016, HU_MEMNUM_OVL, HEAP_DATA));
    HuSprGrpMemberSet(grp, 1, HuSprCreate(anim, prio, bank));
    p = &work->pos[1];
    p->x = -8.0f;
    p->y = 360.0f;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x780017, HU_MEMNUM_OVL, HEAP_DATA));
    HuSprGrpMemberSet(grp, 2, HuSprCreate(anim, prio, bank));
    p = &work->pos[2];
    p->x = 8.0f;
    p->y = 360.0f;
    obj->objFunc = fn_1_FDDC;
}
#pragma pop

#pragma push
#pragma dont_inline reset
void fn_1_FDDC(OMOBJ *obj)
{
    void *data = obj->data;
    M742HUD *work = data;
    s32 i;
    Vec *p;
    s32 grp = work->group;

    for (i = 0; i < 3; i++) {
        if (work->scale == 0.0) {
            HuSprAttrSet(grp, i, HUSPR_ATTR_DISPOFF);
        } else {
            HuSprAttrReset(grp, i, HUSPR_ATTR_DISPOFF);
            p = &work->pos[i];
            HuSprPosSet(grp, i, p->x, p->y);
            HuSprScaleSet(grp, i, work->scale, 1.0f);
        }
    }
}
#pragma pop

#pragma push
#pragma dont_inline reset
s32 fn_1_FEA4(void)
{
    OMOBJ *obj;
    s32 ret;
    M742HUD *work;
    void *data;

    ret = 0;
    obj = lbl_1_bss_FB8;
    if (obj != NULL) {
        data = obj->data;
        work = data;
        ret = work->height;
    }
    return ret;
}
#pragma pop

#pragma push
#pragma dont_inline reset
f32 fn_1_FEFC(f32 scale)
{
    M742HUD *work;
    OMOBJ *obj;
    void *data;

    obj = lbl_1_bss_FB8;
    data = obj->data;
    work = data;
    work->scale = scale;
    return work->height * scale;
}
#pragma pop

void fn_1_FF64(s32 a0, Vec *pos)
{
    OMOBJ *obj = lbl_1_bss_FB8;
    M742HUD *hud = obj->data;
    M742HUD *base = hud;
    Vec *dst = &base->pos[a0 + 1];
    f32 t;

    t = (pos->z - 2500.0) / -7900.0;

    dst->y = 360.0f + -240.0f * t;
}

#pragma push
#pragma dont_inline reset
void fn_1_10010(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x12, 0, 0, -1, fn_1_1009C);
    lbl_1_bss_FC0 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M742COLWORK), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M742COLWORK));
}
#pragma pop

#pragma push
#pragma dont_inline reset
void fn_1_10098(void)
{
}
#pragma pop

#pragma push
#pragma dont_inline reset
void fn_1_1009C(OMOBJ *obj)
{
    fn_1_100D8(obj);
    obj->objFunc = fn_1_10290;
}
#pragma pop

/* Builds the collision map from the registered bodies and installs fn_1_11E94 as every dynamic body's hit callback. */
#pragma push
#pragma dont_inline reset
void fn_1_100D8(OMOBJ *obj)
{
    M742COLTABLE *work = obj->data;
    s16 models[0x14];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M742COLACTOR *actor;
    M742COLPARAM *param;
    M742COLBODY *b;
    
    for (i = 0; i < 30; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            b->colId = nDyn++;
        }
    }
    for (i = 0; i < 20; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            models[nStatic] = b->model;
            b->u.meshId = nStatic++;
        }
    }
    ColMapInit(models, nStatic, nDyn);
    for (i = 0; i < 30; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            actor = ColMapActorGetSafe(b->colId);
            param = &b->param;
            param->unkC = actor->param.unkC;
            param->unk1C = actor->param.unk1C;
            param->unk20 = actor->param.unk20;
            param->hit = fn_1_11E94;
            param->body = b;
            ColMapActorParamSet(param, b->colId);
        }
    }
    for (i = 0; i < 20; i++) {
        b = work->stat[i];
        if (b != NULL && b->kind == 0xC) {
            ColMapMaskSet(b->u.meshId, b->mask);
        }
    }
}
#pragma pop

/* Collision world step: ColMap actors, body vs body, body vs ring/wall, then body update callbacks. */
#pragma push
#pragma dont_inline reset
void fn_1_10290(OMOBJ *obj)
{
    M742COLTABLE *work;
    M742BODYEXT *first;
    M742BODYEXT *second;
    M742BODYEXT *ext;
    M742BODYEXT *hdr1;
    M742BODYEXT *hdr2;
    Vec *pos;
    u32 mask;
    s32 i;
    s32 j;

    work = obj->data;
    for (i = 0; i < 30; i++) {
        first = (M742BODYEXT *)work->dyn[i];
        if (first != NULL && first->body.kind == 0) {
            first->hitObj = NULL;
            first->unk4C = 0;
        }
    }
    for (j = 0; j < 20; j++) {
        second = (M742BODYEXT *)work->stat[j];
        if (second != NULL) {
            hdr2 = second;
            hdr2->body.status = 0;
        }
    }
    fn_800821B0();
    for (i = 0; i < 30; i++) {
        first = (M742BODYEXT *)work->dyn[i];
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
    for (i = 0; i < 30; i++) {
        first = (M742BODYEXT *)work->dyn[i];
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
    for (i = 0; i < 30; i++) {
        first = (M742BODYEXT *)work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if ((hdr1->body.active & 1U) == 0 || hdr1->body.kind != 0) {
            continue;
        }
        for (j = i + 1; j < 30; j++) {
            second = (M742BODYEXT *)work->dyn[j];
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
                fn_1_10AC4(&first->body, &second->body);
            }
        }
        if ((hdr1->body.active & 2U) != 0) {
            continue;
        }
        for (j = 0; j < 20; j++) {
            second = (M742BODYEXT *)work->stat[j];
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
                    if (fn_1_10F14(&first->body, (M742RING *)second) != 0) {
                        hdr2->body.status = 1;
                    }
                    break;
                case 11:
                    if (fn_1_111F4(first, (M742PATH *)second) != 0) {
                        hdr2->body.status = 1;
                    }
                    break;
            }
        }
    }
    for (i = 0; i < 30; i++) {
        first = (M742BODYEXT *)work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if (hdr1->body.kind == 0) {
            ext = first;
            pos = ext->body.pos;
            if (M742VecInvalid(pos)) {
                *ext->body.pos = ext->body.lastPos;
            }
        }
        if (hdr1->body.update != NULL) {
            ((void (*)(OMOBJ *))hdr1->body.update)(hdr1->body.obj);
        }
        if (hdr1->body.kind == 0) {
            ext = first;
            ext->body.lastPos = *ext->body.pos;
            ext->grounded = ext->hitObj;
        }
    }
}
#pragma pop

/* Pushes two overlapping dynamic bodies apart in XZ (spheres of radius body.radius) and calls their hit callbacks. */
s32 fn_1_10AC4(M742BODY *a, M742BODY *b)
{
    Vec *posA = a->pos;
    Vec *posB = b->pos;
    f32 x;
    f32 y;
    f32 z;
    f32 reach;
    f32 dirX;
    f32 dirZ;
    f32 dist;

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
        if (0.0 != a->unk48 || 0.0 == b->unk48) {
            a->pos->x += x - dirX * reach;
            a->pos->z += z - dirZ * reach;
        }
        if (0.0 != b->unk48 || 0.0 == a->unk48) {
            b->pos->x += -x + dirX * reach;
            b->pos->z += -z + dirZ * reach;
            if (b->type == 1) {
                if (a->vel != NULL) {
                    a->vel->x = 0.0f;
                    a->vel->z = 0.0f;
                }
                if (b->vel != NULL) {
                    b->vel->x += 0.5 * dirX;
                    b->vel->z += 0.5 * dirZ;
                }
            }
        }
        if (a->hit != NULL) {
            ((M742HITFUNC)a->hit)(a, b);
        }
        if (b->hit != NULL) {
            ((M742HITFUNC)b->hit)(b, a);
        }
        return 1;
    }
    return 0;
}

/* Pushes a body back onto the ring boundary when it crosses it, and calls its hit callback. */
#pragma push
#pragma dont_inline reset
s32 fn_1_10F14(M742BODY *body, M742RING *ring)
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
            ((M742HITFUNC)body->hit)(body, (M742BODY *)ring);
        }
        return 1;
    }
    return 0;
}
#pragma pop

/* Pushes a body out of a wall path; when nothing was hit while it rests on something, probes below it for ground and
 * feeds the push into its velocity. */
#pragma push
#pragma dont_inline reset
s32 fn_1_111F4(M742BODYEXT *body, M742PATH *path)
{
    s32 moved;
    Vec saved;
    Vec delta;
    f64 vy;
    f32 vyf;

    moved = fn_1_11728(&body->body, path);
    if (moved == 0 && body->hitObj == NULL && path->axis != 1) {
        if (body->body.vel != NULL) {
            vy = body->body.vel->y;
        } else {
            vy = 0.0;
        }
        vyf = vy;
        if (vyf <= 0.0 && body->grounded != NULL) {
            saved = *body->body.pos;
            body->body.pos->y -= 10.0;
            moved = fn_1_11728(&body->body, path);
            if (moved == 0) {
                *body->body.pos = saved;
            }
        }
    }
    if (moved != 0) {
        if (path->axis != 1) {
            body->hitObj = path->obj;
            if (body->body.vel != NULL) {
                if (!M742VecInvalid(&path->push)) {
                    PSVECScale(&path->push, &delta, path->hitSeg->scale);
                    delta.y = 0.0f;
                    PSVECAdd(body->body.vel, &delta, body->body.vel);
                }
            }
        }
        if (body->body.hit != NULL) {
            ((M742HITFUNC)body->body.hit)(&body->body, (M742BODY *)path);
        }
    }
    return moved;
}
#pragma pop

/* Pushes a body out of every segment of a wall path (a thick line of the body's radius). Records the total push
 * and the last segment hit in the path; returns 1 if any segment was hit. */
#pragma push
#pragma dont_inline reset
s32 fn_1_11728(M742BODY *body, M742PATH *path)
{
    s32 ax1 = lbl_1_data_12D8[path->axis];
    s32 ax2 = lbl_1_data_12E4[path->axis];
    s32 i;
    s32 hit;
    f32 *pos;
    f32 *oldPos;
    f32 *push;
    M742PATHSEG *seg;
    f32 *mid;
    f32 u;
    f32 q;
    f32 dz;
    f32 v;
    f32 dx;
    f32 angc;
    f32 edge;
    f32 len;
    f64 vAbs;
    f64 vAbs2;
    f32 ang;
    Vec prev;
    Vec delta;
    hit = 0;

    if (path->ready == 0) {
        fn_1_11CBC(path);
        path->ready = 1;
    }
    pos = &body->pos->x;
    oldPos = &body->lastPos.x;
    prev = *body->pos;
    path->push.x = 0.0f;
    path->push.y = 0.0f;
    path->push.z = 0.0f;
    push = &path->push.x;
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
        v = dx * seg->sinA + dz * seg->cosA;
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
        PSVECSubtract(body->pos, &prev, &delta);
        PSVECAdd(&path->push, &delta, &path->push);
        prev = *body->pos;
        path->hitSeg = seg;
        hit = 1;
    }
    return hit;
}
#pragma pop

/* Precomputes the midpoint, heading and normal offset of every segment of a path (closing the loop if path->loop). */
#pragma push
#pragma dont_inline reset
void fn_1_11CBC(M742PATH *path)
{
    s32 ax1 = lbl_1_data_12D8[path->axis];
    s32 ax2 = lbl_1_data_12E4[path->axis];
    s32 done = 0;
    s32 wrapped = 0;
    M742PATHSEG *seg;
    M742PATHSEG *next;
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
#pragma pop

/* Collision hit callback: finds the static body whose mesh was hit and records the contact in the dynamic body. */
#pragma push
#pragma dont_inline reset
void fn_1_11E94(M742COLACTOR *actor, M742COLBODY *arg)
{
    M742COLBODY *body = arg;
    OMOBJ *obj;
    M742COLTABLE *work;
    M742COLBODY *st;
    M742HIT *hit;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_FC0;
        work = obj->data;
        hit = &actor->hit[actor->hitIdx];
        for (i = 0; i < 20; i++) {
            st = work->stat[i];
            if (st != NULL && st->kind == 0xC && st->u.meshId == hit->mesh) {
                body->hitObj = st->obj;
                body->hitFlags = actor->flags;
                body->hitB = hit->b;
                body->hitMesh = hit->mesh;
                body->hitA = hit->a;
                if (body->u.hit != NULL) {
                    body->u.hit(body, st);
                }
                break;
            }
        }
    }
}
#pragma pop

#pragma push
#pragma dont_inline reset
s32 fn_1_11FCC(void *body)
{
    void **slot;
    s32 i;
    OMOBJ *obj;
    M742COLWORK *data;

    obj = lbl_1_bss_FC0;
    data = obj->data;
    slot = data->body;
    for (i = 0; i < 30; i++, slot++) {
        if (*slot == NULL) {
            *slot = body;
            return i;
        }
    }
    return -1;
}
#pragma pop

#pragma push
#pragma dont_inline reset
s32 fn_1_12044(void *body)
{
    void **slot;
    s32 i;
    OMOBJ *obj;
    M742COLWORK *data;

    obj = lbl_1_bss_FC0;
    data = obj->data;
    slot = data->extra;
    for (i = 0; i < 20; i++, slot++) {
        if (*slot == NULL) {
            *slot = body;
            return i + 30;
        }
    }
    return -1;
}
#pragma pop

#pragma push
#pragma dont_inline reset
void fn_1_120BC(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_FC0;
    M742COLWORK *work = obj->data;

    if (idx >= 0) {
        if (idx < 30) {
            work->body[idx] = NULL;
        }
        idx -= 30;
        if (idx < 20) {
            work->extra[idx] = NULL;
        }
    }
}
#pragma pop

#pragma push
#pragma dont_inline reset
void *fn_1_12120(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_FC0;
    M742COLWORK *work = obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 30) {
        return work->body[idx];
    }
    idx -= 30;
    if (idx < 20) {
        return work->extra[idx];
    }
    return NULL;
}
#pragma pop

#pragma push
#pragma dont_inline reset
void *fn_1_12190(s32 a0, s32 a1)
{
    M742COLWORK *work;
    M742COLTABLE *tbl;
    M742BODY *body;
    M742BODY *elem;
    s32 i;

    if (lbl_1_bss_FC0 != NULL) {
        work = (M742COLWORK *)lbl_1_bss_FC0;
        tbl = (M742COLTABLE *)work->body[23];
        for (i = 0; i < 20; i++) {
            elem = (M742BODY *)tbl->stat[i];
            if (elem != NULL) {
                body = elem;
                if (body->type == a0 && body->id == a1) {
                    return elem;
                }
            }
        }
    }
    return NULL;
}
#pragma pop


static void fn_1_5AAC(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    M742SNDWORK *work = lbl_1_bss_628->data;
    M742SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->handle == -1) {
            snd->handle = handle;
            snd->effect = effect;
            snd->mask = mask;
            snd->panOn = panOn;
            snd->volOn = volOn;
            snd->pos = pos;
            return;
        }
    }
}
