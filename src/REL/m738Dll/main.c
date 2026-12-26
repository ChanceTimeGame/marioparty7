#include "dolphin.h"
#include "math.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/gamemes.h"
#include "game/gamework.h"
#include "game/wipe.h"
#include "game/hu3d.h"
#include "game/mgscore.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/object.h"
#include "game/sprite.h"

extern void *memset(void *dst, int val, u32 n);
extern u32 frand(void);
extern void Hu3DLayerHookSet(s16 layer, void (*func)(s16 layer));
extern void fn_1_5B24(void);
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
extern void Hu3D3Dto2D(Vec *pos, s16 camera, Vec *out);
extern s8 HuPadStkX[4];
extern s8 HuPadStkY[4];
extern Vec CenterM[16];
extern Vec CRotM[16];
extern f32 CZoomM[16];

/* Light object work (bss_4A4). */
typedef struct M738Light_s {
    /* 0x00 */ s16 light;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec target;
    /* 0x20 */ Vec dir;
    /* 0x2C */ GXColor color;
} M738LIGHT; /* size 0x30 */

/* One entry of the fog table passed to fn_1_217C, terminated by layer == -1. */
typedef struct M738Fog_s {
    /* 0x00 */ s32 layer;
    /* 0x04 */ s32 cam;
    /* 0x08 */ s32 type;
    /* 0x0C */ f32 start;
    /* 0x10 */ f32 end;
    /* 0x14 */ GXColor color;
} M738FOG; /* size 0x18 */

/* Fog object work (bss_4A0). */
typedef struct M738FogWork_s {
    /* 0x00 */ M738FOG *table;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ f32 scale;
} M738FOGWORK; /* size 0xC */

/* Per camera state, 0xB8 bytes each. */
typedef struct M738Cam_s {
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
    /* 0x98 */ s32 step;
    /* 0x9C */ s32 timer;
    /* 0xA0 */ f32 speed;
    /* 0xA4 */ u8 unkA4[0xB8 - 0xA4];
} M738CAM; /* size 0xB8 */

/* Sound queue entry and manager work (bss_498). */
typedef struct M738Snd_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 b;
    /* 0x08 */ s32 c;
    /* 0x0C */ s32 d;
    /* 0x10 */ s32 e;
    /* 0x14 */ s32 f;
} M738SND; /* size 0x18 */

typedef struct M738SndWork_s {
    /* 0x000 */ void *table;
    /* 0x004 */ void (*hook)(OMOBJ *obj);
    /* 0x008 */ M738SND queue[0x40];
} M738SNDWORK; /* size 0x608 */

/* Pan range table entry (table is a 0-mask terminated array). */
typedef struct M738SndRange_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 panMin;
    /* 0x08 */ s32 panMax;
    /* 0x0C */ s32 volMin;
    /* 0x10 */ s32 volMid;
    /* 0x14 */ s32 volMax;
    /* 0x18 */ f32 distFar;
    /* 0x1C */ f32 distMid;
    /* 0x20 */ f32 distNear;
} M738SNDRANGE; /* size 0x24 */

typedef void (*M738CAMFUNC)(OMOBJ *obj, s32 mask, s32 cam);

/* Camera manager work (bss_49C). */
typedef struct M738CamWork_s {
    /* 0x000 */ u32 mask;
    /* 0x004 */ f32 shadowScale;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ Vec lightDir;
    /* 0x018 */ GXColor shadowColor;
    /* 0x01C */ M738CAMFUNC update;
    /* 0x020 */ M738CAM cam[16];
    /* 0xBA0 */ s32 initDone;
    /* 0xBA4 */ s32 unkBA4;
} M738CAMWORK; /* size 0xBA8 */

/* Camera pose: position, rotation (degrees) and zoom. */
typedef struct M738CamState_s {
    Vec pos;
    Vec rot;
    f32 zoom;
} M738CAMSTATE;

/* Shared camera / light / fog / sound helper objects used by every MP7 minigame, plus a 2 team minigame. */

extern s16 MgGameNo;
extern void Hu3DShadowMultiCreate(f32 fov, f32 nearZ, f32 farZ, s16 mask);
extern void Hu3DShadowMultiPosSet(Vec *pos, const Vec *up, Vec *target, s16 mask);
extern void Hu3DShadowMultiTPLvlSet(f32 level, s16 mask);
extern void WipeColorSet(u8 r, u8 g, u8 b);

/* Light color followed by a fog table (see fn_1_15EC). */
typedef struct M738Setup_s {
    /* 0x00 */ GXColor color;
    /* 0x04 */ M738FOG fog;
    /* 0x1C */ s32 end;
    /* 0x20 */ s32 pad[5];
} M738SETUP; /* size 0x34 */

void fn_1_430(s16 mode, s16 frame);
void fn_1_46C(s16 mode, s16 frame);
void fn_1_5FC(s16 mode, s16 frame);
s32 fn_1_65C(s16 mode, s16 frame);
void fn_1_6A8(s16 mode, s16 frame);
void fn_1_714(s16 mode, s16 frame);
void fn_1_798(s16 mode, s16 frame);
void fn_1_A8C(s16 mode, s16 frame);
void fn_1_B64(s16 mode, s16 frame);
void fn_1_B9C(s16 mode, s16 frame);
s32 fn_1_BC8(s16 mode, s16 frame);
void fn_1_BD0(void);
s32 fn_1_C0C(void);
void fn_1_C4C(void);
s32 fn_1_C80(void);
void fn_1_C814(HUPROCESS *objman);
void fn_1_D318(HUPROCESS *objman);
void fn_1_DD0C(HUPROCESS *objman);
void fn_1_D78(OMOBJ *obj, s32 mask, s32 cam);
s32 fn_1_DCA8(s32 team);
s32 fn_1_DCDC(void);
void fn_1_D3A0(void);
void fn_1_DD94(void);
void fn_1_A2D4(void);
void fn_1_6BF0(void);
void fn_1_6948(HUPROCESS *objman);
void fn_1_A1D4(HUPROCESS *objman);
s32 fn_1_EFC(void);
s32 fn_1_F24(s32 idx);
void fn_1_F3C(s32 idx);
void fn_1_F58(s32 idx);
s32 fn_1_F88(void);
s32 fn_1_F98(void);
s32 fn_1_1000(u32 team);
void fn_1_1108(HUPROCESS *objman);
void fn_1_11D0(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_1330(void);
void fn_1_18B8(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
void fn_1_2950(s32 mask, void *data);
void fn_1_2504(M738CAMFUNC func);
void fn_1_34D8(HUPROCESS *objman, void *data);
void fn_1_2314(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size);

extern s8 HuPadStkX[4];
extern s8 HuPadStkY[4];
extern u16 HuPadBtn[4];
extern u16 HuPadBtnDown[4];
extern Vec CRotM[16];
extern void Hu3DModelShadowSet(s16 model);
extern void Hu3DModelShadowReset(s16 model);
extern void CharModelVoicePanSet(s16 charNo, s16 pan);
extern void CharModelVoiceVolSet(s16 charNo, s16 vol);
extern s32 CharFXPlayPan(s16 charNo, s16 se, s16 pan);

/* Collision body registered with fn_1_F9C0; first member of the player work. */
typedef struct M738Body_s {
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
} M738BODY; /* size 0x58 */

/* Per character tuning (copied from lbl_1_data_58C). */
/* Hat offset of a character (height and depth on the head). */
typedef struct M738HatOfs_s {
    /* 0x00 */ f32 y;
    /* 0x04 */ f32 z;
} M738HATOFS;

typedef struct M738HatTab_s {
    /* 0x00 */ s32 charNo;
    /* 0x04 */ M738HATOFS ofs;
} M738HATTAB;

typedef struct M738Params_s {
    /* 0x00 */ f32 radius;
    /* 0x04 */ f32 height;
    /* 0x08 */ f32 moveSpeed;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 dashSpeed;
    /* 0x14 */ s32 motIdle;
    /* 0x18 */ s32 motRun;
    /* 0x1C */ s32 motWin;
    /* 0x20 */ s32 motLose;
    /* 0x24 */ M738HATOFS hat;
} M738PARAMS; /* size 0x2C */

/* Player work, 0x208 bytes. */
typedef struct M738Player_s {
    /* 0x000 */ M738BODY body;
    /* 0x058 */ u8 unk58[0xF0 - 0x58];
    /* 0x0F0 */ u32 team;
    /* 0x0F4 */ s32 side;
    /* 0x0F8 */ s32 slot;
    /* 0x0FC */ s32 active;
    /* 0x100 */ u32 camMask;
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
    /* 0x150 */ Vec savePos;
    /* 0x15C */ s32 iscom;
    /* 0x160 */ s32 dif;
    /* 0x164 */ s32 comState; /* COM AI state (fn_1_8BAC) */
    /* 0x168 */ u8 unk168[4];
    /* 0x16C */ s32 comWait; /* frames the COM idles before reacting */
    /* 0x170 */ s32 dashWait; /* frames before the COM may dash again */
    /* 0x174 */ f32 aimJitter; /* grows with random noise; above 200 the COM pauses */
    /* 0x178 */ f32 hitBlend; /* 0..1, rises while the player is hit */
    /* 0x17C */ f32 swerve; /* angle added to the heading to dodge */
    /* 0x180 */ s32 evadeTimer; /* frames to keep the current target */
    /* 0x184 */ Vec target; /* COM target point */
    /* 0x190 */ union {
        u32 attr;
        f32 comDir; /* COM stick direction (smoothed) */
    };
    /* 0x194 */ union {
        s32 unk194;
        f32 comSpeed; /* COM stick speed (smoothed) */
    };
    /* 0x198 */ s32 shadow;
    /* 0x19C */ s32 shadowPrev;
    /* 0x1A0 */ s32 hit;
    /* 0x1A4 */ s32 hatModel;
    /* 0x1A8 */ s32 stunTimer;
    /* 0x1AC */ s32 dashTimer;
    /* 0x1B0 */ s32 coolTimer;
    /* 0x1B4 */ s32 timerB4;
    /* 0x1B8 */ s32 timerB8;
    /* 0x1BC */ s32 timerBC;
    /* 0x1C0 */ s32 timerC0;
    /* 0x1C4 */ M738PARAMS params;
    /* 0x1F0 */ s32 playerNo;
    /* 0x1F4 */ s32 charNo;
    /* 0x1F8 */ s32 state;
    /* 0x1FC */ s32 unk1FC;
    /* 0x200 */ s32 frame;
    /* 0x204 */ s32 unk204;
} M738PLAYER; /* size 0x208 */

typedef struct M738MotEnt_s {
    u16 index;
    f32 speed;
    u32 attr;
} M738MOTENT;

static Vec lbl_1_data_188[1] = { { -500.0f, 1500.0f, 0.0f } };
static Vec lbl_1_data_194[2] = { { -500.0f, 1500.0f, 300.0f }, { -500.0f, 1500.0f, -300.0f } };
static Vec lbl_1_data_1AC[3] = { { -300.0f, 1500.0f, 0.0f }, { -500.0f, 1500.0f, 350.0f }, { -500.0f, 1500.0f, -350.0f } };
static Vec lbl_1_data_1D0[4] = { { -250.0f, 1500.0f, 320.0f }, { -250.0f, 1500.0f, -320.0f }, { -550.0f, 1500.0f, 200.0f }, { -550.0f, 1500.0f, -200.0f } };
static Vec lbl_1_data_200[5] = { { -250.0f, 1500.0f, 200.0f }, { -250.0f, 1500.0f, -200.0f }, { -550.0f, 1500.0f, 0.0f }, { -550.0f, 1500.0f, 320.0f }, { -550.0f, 1500.0f, -320.0f } };
static Vec lbl_1_data_23C[6] = { { -300.0f, 1500.0f, 0.0f }, { -250.0f, 1500.0f, 350.0f }, { -250.0f, 1500.0f, -350.0f }, { -600.0f, 1500.0f, 0.0f }, { -550.0f, 1500.0f, 350.0f }, { -550.0f, 1500.0f, -350.0f } };
static Vec lbl_1_data_284[7] = { { -300.0f, 1500.0f, 0.0f }, { -250.0f, 1500.0f, 320.0f }, { -250.0f, 1500.0f, -320.0f }, { -600.0f, 1500.0f, 130.0f }, { -600.0f, 1500.0f, -130.0f }, { -550.0f, 1500.0f, 390.0f }, { -550.0f, 1500.0f, -390.0f } };

static Vec *lbl_1_data_2D8[8] = { lbl_1_data_188, lbl_1_data_188, lbl_1_data_194, lbl_1_data_1AC,
    lbl_1_data_1D0, lbl_1_data_200, lbl_1_data_23C, lbl_1_data_284 };

static Vec lbl_1_data_2F8[1] = { { -320.0f, 0.0f, 300.0f } };
static Vec lbl_1_data_304[2] = { { -450.0f, 0.0f, 300.0f }, { -230.0f, 0.0f, 300.0f } };
static Vec lbl_1_data_31C[3] = { { -500.0f, 0.0f, 300.0f }, { -350.0f, 0.0f, 300.0f }, { -200.0f, 0.0f, 300.0f } };
static Vec lbl_1_data_340[7] = { { -500.0f, 0.0f, 300.0f }, { -350.0f, 0.0f, 300.0f }, { -200.0f, 0.0f, 300.0f }, { -540.0f, 0.0f, 100.0f }, { -410.0f, 0.0f, 100.0f }, { -280.0f, 0.0f, 100.0f }, { -150.0f, 0.0f, 100.0f } };

static Vec *lbl_1_data_394[8] = { lbl_1_data_2F8, lbl_1_data_2F8, lbl_1_data_304, lbl_1_data_31C,
    lbl_1_data_340, lbl_1_data_340, lbl_1_data_340, lbl_1_data_340 };

static Vec lbl_1_data_3B4[1] = { { 320.0f, 0.0f, 300.0f } };
static Vec lbl_1_data_3C0[2] = { { 230.0f, 0.0f, 300.0f }, { 450.0f, 0.0f, 300.0f } };
static Vec lbl_1_data_3D8[3] = { { 200.0f, 0.0f, 300.0f }, { 350.0f, 0.0f, 300.0f }, { 500.0f, 0.0f, 300.0f } };
static Vec lbl_1_data_3FC[7] = { { 200.0f, 0.0f, 300.0f }, { 350.0f, 0.0f, 300.0f }, { 500.0f, 0.0f, 300.0f }, { 150.0f, 0.0f, 100.0f }, { 280.0f, 0.0f, 100.0f }, { 410.0f, 0.0f, 100.0f }, { 540.0f, 0.0f, 100.0f } };

static Vec *lbl_1_data_450[8] = { lbl_1_data_3B4, lbl_1_data_3B4, lbl_1_data_3C0, lbl_1_data_3D8,
    lbl_1_data_3FC, lbl_1_data_3FC, lbl_1_data_3FC, lbl_1_data_3FC };

static Vec **lbl_1_data_470[2] = { lbl_1_data_394, lbl_1_data_450 };

static Vec lbl_1_data_478[1] = { { -400.0f, 0.0f, -200.0f } };
static Vec lbl_1_data_484[7] = { { -580.0f, 0.0f, -200.0f }, { -270.0f, 0.0f, -200.0f }, { -2000.0f, 0.0f, 0.0f }, { -2500.0f, 0.0f, 0.0f }, { -3000.0f, 0.0f, 0.0f }, { -3500.0f, 0.0f, 0.0f }, { -4000.0f, 0.0f, 0.0f } };

static Vec *lbl_1_data_4D8[8] = { lbl_1_data_478, lbl_1_data_478, lbl_1_data_484, lbl_1_data_484,
    lbl_1_data_484, lbl_1_data_484, lbl_1_data_484, lbl_1_data_484 };

static Vec lbl_1_data_4F8[1] = { { 400.0f, 0.0f, -200.0f } };
static Vec lbl_1_data_504[7] = { { 270.0f, 0.0f, -200.0f }, { 580.0f, 0.0f, -200.0f }, { 2000.0f, 0.0f, 0.0f }, { 2500.0f, 0.0f, 0.0f }, { 3000.0f, 0.0f, 0.0f }, { 3500.0f, 0.0f, 0.0f }, { 4000.0f, 0.0f, 0.0f } };

static Vec *lbl_1_data_558[8] = { lbl_1_data_4F8, lbl_1_data_4F8, lbl_1_data_504, lbl_1_data_504,
    lbl_1_data_504, lbl_1_data_504, lbl_1_data_504, lbl_1_data_504 };

static Vec **lbl_1_data_578[5] = { lbl_1_data_4D8, lbl_1_data_558, 0, 0, 0 };

/* One motion record of a scene object description. */
typedef struct M738Mot_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M738MOT; /* size 0xC */

/* Scene object description (table lbl_1_data_6E0), 0x2C bytes. */
typedef struct M738Desc_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s16 id;
    /* 0x0E */ s16 layer;
    /* 0x10 */ u32 attr;
    /* 0x14 */ s32 shadow;
    /* 0x18 */ s32 dataNum;
    /* 0x1C */ M738MOT *motions;
    /* 0x20 */ Vec *pos;
    /* 0x24 */ f32 rotY;
    /* 0x28 */ OMOBJFUNC func;
} M738DESC; /* size 0x2C */

/* Scene object work, 0x2D0 bytes. */
typedef struct M738Scene_s {
    /* 0x000 */ M738BODY body;
    /* 0x058 */ u8 unk58[0x100 - 0x58];
    /* 0x100 */ u32 camMask;
    /* 0x104 */ Vec pos;
    /* 0x110 */ Vec vel;
    /* 0x11C */ Vec rot;
    /* 0x128 */ u8 unk128[0x138 - 0x128];
    /* 0x138 */ s32 motion;
    /* 0x13C */ s32 unk13C;
    /* 0x140 */ u8 unk140[0x14C - 0x140];
    /* 0x14C */ s32 arcTime;
    /* 0x150 */ u8 unk150[0x190 - 0x150];
    /* 0x190 */ u32 attr;
    /* 0x194 */ u8 unk194[0x1F0 - 0x194];
    /* 0x1F0 */ M738DESC *desc;
    /* 0x1F4 */ s32 index;
    /* 0x1F8 */ s32 state;
    /* 0x1FC */ Vec startPos;
    /* 0x208 */ s32 visible;
    /* 0x20C */ s32 step;
    /* 0x210 */ s32 timer;
    /* 0x214 */ u8 unk214[0x21C - 0x214];
    /* 0x21C */ s32 introDone;
    /* 0x220 */ s32 unk220;
    /* 0x224 */ f32 gauge;
    /* 0x228 */ f32 unk228;
    /* 0x22C */ f32 spinX;
    /* 0x230 */ u8 unk230[4];
    /* 0x234 */ f32 spinZ;
    /* 0x238 */ u8 unk238[0x2C8 - 0x238];
    /* 0x2C8 */ s32 se;
    /* 0x2CC */ s32 unk2CC;
} M738SCENE; /* size 0x2D0 */


/* One segment of a wall path: the point at 0 (flag at 0xC != 0 if a next point follows) and its derived data. */
typedef struct M738PathSeg_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 next;
    /* 0x10 */ Vec mid; /* midpoint to the next point */
    /* 0x1C */ f32 dist; /* projection of (pos - mid) onto the segment normal */
    /* 0x20 */ f32 sinA;
    /* 0x24 */ f32 cosA;
    /* 0x28 */ f32 sinB;
    /* 0x2C */ f32 cosB;
} M738PATHSEG; /* size 0x30 */

static M738PATHSEG lbl_1_data_8A0[16] = {
    { { -1500.0f, 0.0f, -420.0f }, 1 },
    { { -806.0f, 0.0f, -420.0f }, 1 },
    { { -790.0f, 0.0f, -463.0f }, 1 },
    { { -766.0f, 0.0f, -502.0f }, 1 },
    { { -733.0f, 0.0f, -537.0f }, 1 },
    { { -695.0f, 0.0f, -561.0f }, 1 },
    { { -654.0f, 0.0f, -573.0f }, 1 },
    { { -613.0f, 0.0f, -578.0f }, 1 },
    { { 613.0f, 0.0f, -578.0f }, 1 },
    { { 654.0f, 0.0f, -573.0f }, 1 },
    { { 695.0f, 0.0f, -561.0f }, 1 },
    { { 733.0f, 0.0f, -537.0f }, 1 },
    { { 766.0f, 0.0f, -502.0f }, 1 },
    { { 790.0f, 0.0f, -463.0f }, 1 },
    { { 806.0f, 0.0f, -420.0f }, 1 },
    { { 1500.0f, 0.0f, -420.0f }, 0 }
};
static M738PATHSEG lbl_1_data_BA0[16] = {
    { { 1500.0f, 0.0f, 420.0f }, 1 },
    { { 806.0f, 0.0f, 420.0f }, 1 },
    { { 790.0f, 0.0f, 463.0f }, 1 },
    { { 766.0f, 0.0f, 502.0f }, 1 },
    { { 733.0f, 0.0f, 537.0f }, 1 },
    { { 695.0f, 0.0f, 561.0f }, 1 },
    { { 654.0f, 0.0f, 573.0f }, 1 },
    { { 613.0f, 0.0f, 578.0f }, 1 },
    { { -613.0f, 0.0f, 578.0f }, 1 },
    { { -654.0f, 0.0f, 573.0f }, 1 },
    { { -695.0f, 0.0f, 561.0f }, 1 },
    { { -733.0f, 0.0f, 537.0f }, 1 },
    { { -766.0f, 0.0f, 502.0f }, 1 },
    { { -790.0f, 0.0f, 463.0f }, 1 },
    { { -806.0f, 0.0f, 420.0f }, 1 },
    { { -1500.0f, 0.0f, 420.0f }, 0 }
};
static M738PATHSEG lbl_1_data_EA0[2] = {
    { { -1080.0f, 0.0f, 1000.0f }, 1 },
    { { -1080.0f, 0.0f, -1000.0f }, 0 }
};
static M738PATHSEG lbl_1_data_F00[2] = {
    { { 1080.0f, 0.0f, -1000.0f }, 1 },
    { { 1080.0f, 0.0f, 1000.0f }, 0 }
};
static M738PATHSEG lbl_1_data_F60[2] = {
    { { 0.0f, 0.0f, -1000.0f }, 1 },
    { { 0.0f, 0.0f, 1000.0f }, 0 }
};
static M738PATHSEG lbl_1_data_FC0[2] = {
    { { -806.0f, 0.0f, 1000.0f }, 1 },
    { { -806.0f, 0.0f, -1000.0f }, 0 }
};
static M738PATHSEG lbl_1_data_1020[2] = {
    { { 0.0f, 0.0f, 1000.0f }, 1 },
    { { 0.0f, 0.0f, -1000.0f }, 0 }
};
static M738PATHSEG lbl_1_data_1080[2] = {
    { { 806.0f, 0.0f, -1000.0f }, 1 },
    { { 806.0f, 0.0f, 1000.0f }, 0 }
};

/* Wall (polyline) description, 0x60 bytes, copied into the collision manager. */
typedef struct M738WallDesc_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 count;
    /* 0x14 */ s32 unk14[4];
    /* 0x24 */ union {
        s32 unk24;
        f32 hatY;
    };
    /* 0x28 */ s32 unk28;
    /* 0x2C */ s32 unk2C;
    /* 0x30 */ f32 scale;
    /* 0x34 */ void *pts;
    /* 0x38 */ u8 unk38[0x60 - 0x38];
} M738WALLDESC; /* size 0x60 */

typedef struct M738Wall_s {
    /* 0x00 */ M738WALLDESC d;
    /* 0x60 */ u8 unk60[0xF0 - 0x60];
} M738WALL; /* size 0xF0 */

/* Collision manager work (bss_DF0), 0x7C bytes. */
typedef struct M738ColWork_s {
    /* 0x00 */ M738BODY *body[11];
    /* 0x2C */ M738WALL *wall[20];
} M738COLWORK;

static const M738WALLDESC lbl_1_rodata_358 = { 1, 0x4F, 2, 0, 0xB, { 0, 0, 0, 0 }, 1, 0, 0, 1.0f, lbl_1_data_8A0 };
static const M738WALLDESC lbl_1_rodata_3B8 = { 1, 0x4F, 3, 0, 0xB, { 0, 0, 0, 0 }, 1, 0, 0, 0.0f, lbl_1_data_EA0 };
static const M738WALLDESC lbl_1_rodata_418 = { 1, 0x8F, 3, 2, 0xB, { 0, 0, 0, 0 }, 1, 0, 0, 0.0f, lbl_1_data_F60 };
static const M738WALLDESC lbl_1_rodata_478 = { 1, 0x10F, 3, 4, 0xB, { 0, 0, 0, 0 }, 1, 0, 0, 0.0f, lbl_1_data_1020 };
void fn_1_B57C(OMOBJ *obj);
s32 fn_1_52A8(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
s32 fn_1_5614(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest);
void fn_1_5948(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
void fn_1_5AEC(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
void fn_1_5FFC(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest);

extern void omVibrate(s16 pad, s16 a, s16 b, s16 c);
extern void CharEffectHitCreate(s16 mask, Vec *pos, Vec *rot);
void fn_1_3634(OMOBJ *obj);
s32 fn_1_3770(s32 mask, f32 x);
s32 fn_1_38B8(s32 idx, Vec *pos);
s32 fn_1_3AD8(s32 idx, Vec *pos);
s32 fn_1_3D70(s32 mask, s32 effect, Vec *pos);
s32 fn_1_4244(s32 mask, s32 effect, Vec *pos);
s32 fn_1_44C8(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_4A10(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);

/* Team score entry, 0xC bytes. */
typedef struct M738Score_s {
    /* 0x00 */ s32 value;
    /* 0x04 */ s32 timer;
    /* 0x08 */ s16 anim[2];
} M738SCORE;

/* Score manager work (bss_DE8), 0x38 bytes. */
typedef struct M738ScoreWork_s {
    /* 0x00 */ M738SCORE team[2];
    /* 0x18 */ s32 state;
    /* 0x1C */ s32 hudState;
    /* 0x20 */ f32 alpha;
    /* 0x24 */ s32 timer;
    /* 0x28 */ s16 scoreBox;
    /* 0x2A */ s16 spriteGroup;
    /* 0x2C */ MGSCORE *hours;
    /* 0x30 */ MGSCORE *minutes;
    /* 0x34 */ MGSCORE *seconds;
} M738SCOREWORK; /* size 0x38 */

void fn_1_D5F0(OMOBJ *obj);
void fn_1_D418(OMOBJ *obj);
void fn_1_D910(OMOBJ *obj);
void fn_1_DDD4(OMOBJ *obj);
void fn_1_DF8C(OMOBJ *obj);


/* generated prototypes */
void ObjectSetup(void);
void fn_1_430(s16 mode, s16 frame);
void fn_1_46C(s16 mode, s16 frame);
void fn_1_5FC(s16 mode, s16 frame);
s32 fn_1_65C(s16 mode, s16 frame);
void fn_1_6A8(s16 mode, s16 frame);
void fn_1_714(s16 mode, s16 frame);
void fn_1_798(s16 mode, s16 frame);
void fn_1_A8C(s16 mode, s16 frame);
void fn_1_B64(s16 mode, s16 frame);
void fn_1_B9C(s16 mode, s16 frame);
s32 fn_1_BC8(s16 mode, s16 frame);
void fn_1_BD0(void);
s32 fn_1_C0C(void);
void fn_1_C4C(void);
s32 fn_1_C80(void);
void fn_1_CB8(M738CAMSTATE *a, M738CAMSTATE *b, M738CAMSTATE *out, f32 t);
s32 fn_1_EFC(void);
s32 fn_1_F0C(s32 team);
s32 fn_1_F24(s32 idx);
void fn_1_F3C(s32 idx);
void fn_1_F58(s32 idx);
s32 fn_1_F74(s32 team);
s32 fn_1_F80(s32 team);
s32 fn_1_F88(void);
s32 fn_1_F98(void);
s32 fn_1_FD4(void);
s32 fn_1_FE8(s32 idx);
s32 fn_1_1000(u32 team);
void fn_1_10DC(s32 idx, s32 team, s32 charNo);
void fn_1_1108(HUPROCESS *objman);
void fn_1_11C8(OMOBJ *obj);
void fn_1_11CC(OMOBJ *obj);
void fn_1_11D0(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_12D8(OMOBJ *obj);
void fn_1_1330(void);
void fn_1_1394(s32 model, void *lightInfo, s32 arg2);
void fn_1_1448(void (*func)(OMOBJ *obj));
void fn_1_1470(Vec *pos);
void fn_1_14D8(Vec *dir);
Vec *fn_1_1540(void);
void fn_1_1568(s32 r, s32 g, s32 b, s32 a);
void fn_1_15EC(HUPROCESS *objman, M738FOG *table);
void fn_1_16EC(OMOBJ *obj);
void fn_1_1744(s16 layer);
void fn_1_1838(void (*func)(OMOBJ *obj));
void fn_1_1878(f32 scale);
void fn_1_18B8(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
void fn_1_1C24(OMOBJ *obj);
void fn_1_1E38(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_1F30(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_2314(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size);
s32 fn_1_24C0(u32 mask);
void fn_1_2504(M738CAMFUNC func);
void fn_1_252C(u32 mask, f32 aspect);
void fn_1_25A0(s32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2768(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_27E8(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2868(f32 v);
void fn_1_2898(Vec *dir);
Vec *fn_1_28E8(void);
void fn_1_2918(u8 r, u8 g, u8 b);
void fn_1_2950(s32 mask, void *data);
void fn_1_34D8(HUPROCESS *objman, void *data);
void fn_1_3574(OMOBJ *obj);
void fn_1_35DC(OMOBJ *obj);
void fn_1_3704(void (*hook)(OMOBJ *obj));
void fn_1_3744(f32 x);
s32 fn_1_388C(Vec *pos);
void fn_1_3AAC(Vec *pos);
void fn_1_3D3C(s32 se, Vec *pos);
void fn_1_4210(s32 effect, Vec *pos);
void fn_1_4484(s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_49C4(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_4A88(void);
s32 fn_1_4AE0(s32 key);
f32 fn_1_4D7C(f32 a, f32 b, f32 t);
f32 fn_1_4E98(f32 a, f32 b);
f32 fn_1_4F4C(Vec *a, Vec *b);
f32 fn_1_4FE8(Vec *a, Vec *b);
f32 fn_1_50E4(Vec *a, Vec *b);
void fn_1_5250(Vec *a, Vec *b, f32 t, Vec *out);
void fn_1_6948(HUPROCESS *objman);
void fn_1_6BF0(void);
void fn_1_6C14(OMOBJ *obj);
void fn_1_6C64(OMOBJ *obj);
void fn_1_6D40(M738PLAYER *p);
void fn_1_6D44(M738PLAYER *p);
void fn_1_6E58(OMOBJ *obj);
void fn_1_7314(OMOBJ *obj);
s32 fn_1_750C(M738PLAYER *p);
s32 fn_1_770C(M738PLAYER *p);
s32 fn_1_7B60(M738PLAYER *p);
s32 fn_1_7CD4(M738PLAYER *p);
void fn_1_7DEC(OMOBJ *obj);
void fn_1_7EA8(OMOBJ *obj, s32 se);
void fn_1_7F1C(OMOBJ *obj);
void fn_1_7F78(M738PLAYER *p);
void fn_1_7F94(M738PLAYER *p, s32 motion, f32 speed);
void fn_1_7FA0(M738PLAYER *p, s32 motion, f32 speed);
void fn_1_7FEC(OMOBJ *obj);
void fn_1_8054(OMOBJ *obj, s32 motion);
void fn_1_825C(M738PLAYER *p);
void fn_1_8460(M738PLAYER *p);
void fn_1_8B40(M738PLAYER *p);
void fn_1_8BAC(M738PLAYER *p);
void fn_1_9BD0(M738PLAYER *p);
s32 fn_1_81D0(OMOBJ *obj);
s32 fn_1_856C(M738BODY *body, M738BODY *other);
void fn_1_9C04(M738PLAYER *p, s32 model);
M738PLAYER *fn_1_9E7C(s32 team, M738PLAYER *exclude, Vec *from, f32 facing, f32 fov, f32 maxDist, s32 nearest);
s32 fn_1_9A78(M738PLAYER *p, M738PLAYER *other, Vec *firstStart, Vec *firstEnd, Vec *firstClosest);
M738SCENE *fn_1_C4A8(M738SCENE *exclude, Vec *from, f32 facing, f32 fov, f32 maxDist, s32 nearest);
void fn_1_A1D4(HUPROCESS *objman);
void fn_1_A2D4(void);
void fn_1_A2D8(OMOBJ *obj);
void fn_1_A304(OMOBJ *obj);
void fn_1_A33C(HUPROCESS *objman, M738DESC *desc);
void fn_1_A594(OMOBJ *obj);
s32 fn_1_4B64(s32 dataNum);
s32 fn_1_4C6C(s32 model, s32 dataNum);
OMOBJ *fn_1_A5E8(s32 kind, s32 index);
s32 fn_1_A7D0(OMOBJ *obj);
void fn_1_A864(OMOBJ *obj);
void fn_1_A940(OMOBJ *obj);
void fn_1_A944(OMOBJ *obj);
void fn_1_A980(OMOBJ *obj);
void fn_1_ABF4(OMOBJ *obj);
void fn_1_A670(OMOBJ *obj, s32 motion);
void fn_1_AD44(OMOBJ *obj);
void fn_1_AF40(OMOBJ *obj);
void fn_1_B114(OMOBJ *obj);
void fn_1_B388(OMOBJ *obj);
void fn_1_B38C(OMOBJ *obj);
void fn_1_B430(OMOBJ *obj);
void fn_1_B434(OMOBJ *obj);
void fn_1_C3A8(OMOBJ *obj);
s32 fn_1_C498(void);
void fn_1_C8C4(void);
void fn_1_C8C8(OMOBJ *obj);
void fn_1_C33C(M738BODY *body, void *other);
void fn_1_C814(HUPROCESS *objman);
void fn_1_C8F0(OMOBJ *obj);
void fn_1_CA20(HU3D_MODEL *model, HU3D_PARTICLE *set, Mtx mtx);
void fn_1_CC38(OMOBJ *obj);
void fn_1_CE34(OMOBJ *obj);
void fn_1_CF40(HU3D_MODEL *model, HU3D_PARTICLE *set, Mtx mtx);
void fn_1_D164(Vec *pos, Vec *accel);
void fn_1_D254(Vec *pos, Vec *accel);
void fn_1_D224(f32 intensity);
void fn_1_D318(HUPROCESS *objman);
void fn_1_D3A0(void);
void fn_1_D3A4(OMOBJ *obj);
void fn_1_D3E0(OMOBJ *obj);
void fn_1_D418(OMOBJ *obj);
void fn_1_D78(OMOBJ *obj, s32 mask, s32 idx);
s32 fn_1_2EA8(u32 mask);
void fn_1_DC1C(s32 team, s32 points);
s32 fn_1_DCA8(s32 team);
s32 fn_1_DCDC(void);
void fn_1_DD0C(HUPROCESS *objman);
void fn_1_DD94(void);
void fn_1_DD98(OMOBJ *obj);

/* Collision actor parameters (first 0x30 bytes of a ColMap actor, copied by ColMapActorParamSet). */
typedef struct M738ColParam_s {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 unk10[0xC];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ void (*hit)(struct M738ColActor_s *actor, struct M738ColBody_s *body);
    /* 0x28 */ struct M738ColBody_s *body;
    /* 0x2C */ s32 unk2C;
} M738COLPARAM; /* size 0x30 */

/* One contact record of a collision actor. */
typedef struct M738Hit_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ u16 mesh;
    /* 0x1E */ u8 unk1E[0x28 - 0x1E];
} M738HIT; /* size 0x28 */

typedef struct M738ColActor_s {
    /* 0x00 */ M738COLPARAM param;
    /* 0x30 */ u32 flags;
    /* 0x34 */ u8 unk34[0x50 - 0x34];
    /* 0x50 */ s16 hitIdx;
    /* 0x54 */ M738HIT hit[1];
} M738COLACTOR;

/*
 * Collision body as seen by the body table: kind 0 is a dynamic body (the extension of the player work past
 * M738BODY), kind 0xC is a static ColMap mesh. Only the fields each kind uses are named.
 */
typedef struct M738ColBody_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ s32 kind;
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 meshId; /* static */
    /* 0x28 */ s32 mask; /* static */
    /* 0x2C */ s32 model; /* static */
    /* 0x30 */ u8 unk30[0x60 - 0x30];
    /* 0x60 */ s32 colEnable; /* dynamic */
    /* 0x64 */ s32 colId;
    /* 0x68 */ M738COLPARAM param;
    /* 0x98 */ u8 unk98[0xB0 - 0x98];
    /* 0xB0 */ OMOBJ *hitObj;
    /* 0xB4 */ OMOBJ *ground; /* hitObj of the previous frame */
    /* 0xB8 */ u16 hitMesh;
    /* 0xBC */ Vec hitA;
    /* 0xC8 */ Vec hitB;
    /* 0xD4 */ u32 hitFlags;
} M738COLBODY;

extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M738COLACTOR *ColMapActorGetSafe(s32 id);
extern void ColMapActorParamSet(M738COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);
void fn_1_F8B4(M738COLACTOR *actor, M738COLBODY *arg);
s32 fn_1_F9C0(M738BODY *body);
s32 fn_1_FA38(M738WALL *wall);
void fn_1_FAB0(s32 idx);
void *fn_1_FB14(s32 idx);
M738WALL *fn_1_FB84(u32 type, s32 id);

OMCAMERAVIEW lbl_1_data_0[3] = {
    { { 0.0f, 400.0f, 360.0f }, { -38.0f, 0.0f, 0.0f }, 1420.0f },
    { { 0.0f, -100.0f, -200.0f }, { -50.0f, 0.0f, 0.0f }, 2500.0f },
    { { 0.0f, 200.0f, 140.0f }, { -30.0f, 0.0f, 0.0f }, 1420.0f },
};
Vec lbl_1_data_54 = { 0.0f, 800.0f, 0.0f };
Vec lbl_1_data_60 = { 0.0f, 0.0f, 0.0f };
M738SETUP lbl_1_data_6C = { { 0xFF, 0xFF, 0xFF, 0xFF }, { 0, 1, 0, 20.0f, 10000.0f, { 0xC0, 0xC0, 0xC0, 0x00 } }, -1, { 0 } };
s32 lbl_1_data_A0[18] = { 0xFFFF, 0x30, 0x50, 0x68, 0x73, 0x7F, 0x45228000, 0x450FC000, 0x44FB4000 };
MGSEQPARAM lbl_1_data_E8
    = { 0, MGTIMER_POS_BOTTOM, fn_1_430, fn_1_46C, fn_1_5FC, fn_1_6A8, fn_1_714, fn_1_798, fn_1_A8C, fn_1_B64, fn_1_B9C };
Vec lbl_1_data_12C = { 0.0f, -1.0f, 0.0f };
Vec lbl_1_data_138 = { 0.0f, -1.0f, 0.0f };
GXColor lbl_1_data_144 = { 0, 0, 0, 0 };

/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_DF0;
OMOBJ *lbl_1_bss_DE8;
OMOBJ *lbl_1_bss_DE0;
HUPROCESS *lbl_1_bss_DE4;
OMOBJ *lbl_1_bss_DD8[2];
OMOBJ *lbl_1_bss_BD8[0x80];
s32 lbl_1_bss_BD4;
s32 lbl_1_bss_BD0;
s32 lbl_1_bss_BC4[3];
s32 lbl_1_bss_BBC[2];
s32 lbl_1_bss_BB8;
s32 lbl_1_bss_BB0[2];
u8 lbl_1_bss_430[0x780];
OMOBJ *lbl_1_bss_42C;
OMOBJ *lbl_1_bss_40C[8];
M738PLAYER *lbl_1_bss_36C[0x28];
s32 lbl_1_bss_368;
OMOBJ *lbl_1_bss_360;
OMOBJ *lbl_1_bss_35C;
OMOBJ *lbl_1_bss_358;
OMOBJ *lbl_1_bss_354;
OMOBJ *lbl_1_bss_350;
s32 lbl_1_bss_210[0x50];
s32 lbl_1_bss_D0[0x50];
HUPROCESS *lbl_1_bss_C8;
s32 lbl_1_bss_C4;
s32 lbl_1_bss_C0;
s32 lbl_1_bss_BC;
s32 lbl_1_bss_B8;
s32 lbl_1_bss_B0[2];
s32 lbl_1_bss_8C[9];
s32 lbl_1_bss_6C[8];
s32 lbl_1_bss_4C[8];
s32 lbl_1_bss_2C[8];
s32 lbl_1_bss_8[9];
s32 lbl_1_bss_4;
s32 lbl_1_bss_0;

Vec lbl_1_data_6BC[3] = { { 0.0f, 0.0f, 0.0f }, { 0.0f, 0.0f, -1500.0f }, { 1250.0f, 0.0f, 3500.0f } };
M738DESC lbl_1_data_6E0[10] = {
    { 1, 0, 4, 0, 2, 0, 0, -1, NULL, NULL, 0.0f, fn_1_B114 },
    { 1, 0, 0, 0, 1, 0x40000001, 0, 0x740001, NULL, NULL, 0.0f, fn_1_A944 },
    { 1, 0, 0, 1, 6, 0, 0, 0x740002, NULL, NULL, 0.0f, fn_1_A940 },
    { 1, 0, 1, 0, 1, 0x40000002, 0, 0x740003, NULL, NULL, 0.0f, fn_1_ABF4 },
    { 1, 0, 1, 1, 1, 0x40000002, 0, 0x740004, NULL, NULL, 0.0f, fn_1_ABF4 },
    { 1, 0, 2, 0, 1, 0x40000002, 0, 0x740006, NULL, NULL, 0.0f, fn_1_AD44 },
    { 1, 0, 2, 1, 1, 0x40000002, 0, 0x740005, NULL, NULL, 0.0f, fn_1_AD44 },
    { 1, 0, 3, 0, 2, 0, 0, -1, NULL, NULL, 0.0f, fn_1_AF40 },
    { 3, 1, 5, 0, 2, 0, 1, 0x740007, NULL, lbl_1_data_6BC, 0.0f, fn_1_B434 },
    { -1 },
};
s32 lbl_1_data_898[2] = { 1562, 1563 };
s32 lbl_1_data_148[4] = { 0xB00000, 0xAA001F, 0xB00006, 0xB00007 };
M738PARAMS lbl_1_data_58C = { 50.0f, 200.0f, 10.0f, -1.5f, 33.333332f, 0, 1, 2, 3, 0, 0 };
M738HATTAB lbl_1_data_5B8[6] = {
    { 3, { 0.0f, -5.0f } },
    { 4, { -5.0f, -15.0f } },
    { 6, { -5.0f, -15.0f } },
    { 10, { 5.0f, -10.0f } },
    { 11, { 5.0f, 5.0f } },
    { -1, { 0.0f, 0.0f } },
};
s32 lbl_1_data_600[2] = { 0x740008, 0x740009 };
s32 lbl_1_data_608[2] = { 0x74000A, 0x74000B };
s32 *lbl_1_data_610[2] = { lbl_1_data_600, lbl_1_data_608 };
s32 lbl_1_data_618[2] = { 2, 2 };
/* COM tuning per difficulty. */
typedef struct M738ComDif_s {
    /* 0x00 */ f32 turn; /* steering/speed smoothing rate, also the idle time factor */
    /* 0x04 */ f32 evade; /* dodge duration factor */
    /* 0x08 */ f32 attack; /* dash odds and delay factor */
    /* 0x0C */ f32 react; /* reaction noise factor */
} M738COMDIF;
M738COMDIF lbl_1_data_620[4] = {
    { 0.15f, 0.2f, 0.0f, 0.2f },
    { 0.2f, 0.4f, 0.15f, 0.5f },
    { 0.25f, 0.6f, 0.3f, 0.7f },
    { 0.3f, 0.8f, 0.5f, 0.9f },
};
/* Goal line of each team: three points along it. */
Vec lbl_1_data_660[2][3] = {
    { { -650.0f, 0.0f, -500.0f }, { -650.0f, 0.0f, 0.0f }, { -650.0f, 0.0f, 500.0f } },
    { { 650.0f, 0.0f, -500.0f }, { 650.0f, 0.0f, 0.0f }, { 650.0f, 0.0f, 500.0f } },
};
f32 lbl_1_data_6A8[5] = { 90.0f, 270.0f, 0.0f, 0.0f, 0.0f };
s32 lbl_1_data_10E0[2] = { 0x61E, 0x61D };
Vec lbl_1_data_10E8[2] = { { 394.0f, 75.0f, -800.0f }, { -394.0f, 75.0f, -800.0f } };
Vec lbl_1_data_1100[2] = { { 0.0f, 0.0f, 13.333333f }, { 0.0f, 0.0f, 13.333333f } };
Vec lbl_1_data_1138 = { 288.0f, 424.0f, 0.0f };
char lbl_1_data_1144[2][2][8] = { { "point_a", "point_b" }, { "point_c", "point_d" } };
s32 lbl_1_data_1168[3] = { 1, 0, 0 };
s32 lbl_1_data_1174[3] = { 2, 2, 1 };

void ObjectSetup(void)
{
    s32 i;
    s32 players;

    players = GwSystem.mgPlayers;
    if (players == 1) {
        lbl_1_bss_B0[0] = 1;
        lbl_1_bss_B0[1] = 1;
    } else {
        lbl_1_bss_B0[0] = 2;
        lbl_1_bss_B0[1] = 2;
    }
    lbl_1_bss_B8 = lbl_1_bss_B0[0] + lbl_1_bss_B0[1];
    lbl_1_bss_BC = -1;
    for (i = 0; i < 8; i++) {
        lbl_1_bss_8C[i] = 0;
        lbl_1_bss_6C[i] = -1;
    }
    for (i = 0; i < 9; i++) {
        lbl_1_bss_8[i] = 0;
    }
    if (!_CheckFlag(0x30004)) {
        lbl_1_bss_4 = 0;
        lbl_1_bss_0 = 60;
    } else {
        lbl_1_bss_4 = 1;
        switch (MgGameNo) {
            case 1:
                lbl_1_bss_0 = 60;
                break;
            case 2:
                lbl_1_bss_0 = 180;
                break;
            case 3:
                lbl_1_bss_0 = 300;
                break;
            default:
                lbl_1_bss_0 = 60;
                break;
        }
    }
    if (lbl_1_bss_4 != 0) {
        lbl_1_data_E8.maxTime = 0;
    } else {
        lbl_1_data_E8.maxTime = lbl_1_bss_0;
    }
    lbl_1_bss_C8 = omInitObjMan(0x78, 0x2000);
    omGameSysInit(lbl_1_bss_C8);
    MgSeqCreate(&lbl_1_data_E8);
    MgSeqModeHookAdd(4, (MGSEQFUNC)fn_1_65C);
    fn_1_1108(lbl_1_bss_C8);
    fn_1_11D0(lbl_1_bss_C8, &lbl_1_data_54, &lbl_1_data_60, &lbl_1_data_6C.color);
    fn_1_1330();
    fn_1_18B8(lbl_1_bss_C8, 1, 45.0f, 20.0f, 20000.0f, 1000.0f, lbl_1_data_0);
    fn_1_2950(1, HuDataSelHeapReadNum(0x740000, 0x10000000, 2));
    fn_1_2504(fn_1_D78);
    fn_1_34D8(lbl_1_bss_C8, lbl_1_data_A0);
    fn_1_D318(lbl_1_bss_C8);
    fn_1_DD0C(lbl_1_bss_C8);
    fn_1_6948(lbl_1_bss_C8);
    fn_1_A1D4(lbl_1_bss_C8);
    fn_1_C814(lbl_1_bss_C8);
}

/* Mode 0 (init): nothing to do. */
void fn_1_430(s16 mode, s16 frame)
{
    if (fn_1_BC8(mode, frame) == 0) {
        MgSeqModeNext();
    }
}

/* Mode 1 (fade in): waits for the setup flags, then advances. */
void fn_1_46C(s16 mode, s16 frame)
{
    if (fn_1_BC8(mode, frame) == 0) {
        if (frame == 0) {
            lbl_1_bss_C4 = 0;
        }
        switch (lbl_1_bss_C4) {
            case 0:
                lbl_1_bss_C4++;
                lbl_1_bss_C0 = 0;
                MgSeqModeChangeOff();
                break;
            case 1:
                if (fn_1_F24(1) == 0) {
                    break;
                }
                if (++lbl_1_bss_C0 < 60) {
                    break;
                }
                lbl_1_bss_C4++;
                lbl_1_bss_C0 = 0;
                fn_1_F3C(5);
            case 2:
                if (fn_1_F24(4) == 0) {
                    break;
                }
                lbl_1_bss_C4++;
                lbl_1_bss_C0 = 0;
            case 3:
                if (++lbl_1_bss_C0 >= 30) {
                    MgSeqModeNext();
                }
                break;
        }
    }
}

/* Mode 2 (start): starts the BGM. */
void fn_1_5FC(s16 mode, s16 frame)
{
    if (fn_1_BC8(mode, frame) == 0 && lbl_1_bss_BC == -1) {
        lbl_1_bss_BC = HuAudBGMPlay(0x48);
    }
}

/* Mode hook for START_END (4). */
s32 fn_1_65C(s16 mode, s16 frame)
{
    if (fn_1_BC8(mode, frame) == 0) {
        frame == 0;
    }
}

/* Mode 3 (main): with the own timer enabled, ends when it runs out. Otherwise the MgSeq timer ends the game. */
void fn_1_6A8(s16 mode, s16 frame)
{
    s32 done = 0;

    if (fn_1_BC8(mode, frame) == 0) {
        if (fn_1_F88() != 0 && fn_1_F98() == 0) {
            done = 1;
        }
        if (done != 0) {
            MgSeqModeNext();
        }
    }
}

/* Mode 4 (finish): fades out the BGM. */
void fn_1_714(s16 mode, s16 frame)
{
    if (fn_1_BC8(mode, frame) == 0 && frame == 0 && lbl_1_bss_BC != -1) {
        HuAudSStreamFadeOut(lbl_1_bss_BC, 1000);
        lbl_1_bss_BC = -1;
    }
}

/* Mode 5 (pre win): picks the winning team, reports it with MgSeqWinSet, then runs the wipe. */
void fn_1_798(s16 mode, s16 frame)
{
    u16 win;
    s32 done = 0;
    s32 score0;
    s32 score1;
    s32 count;
    s32 i;

    if (fn_1_BC8(mode, frame) == 0) {
        if (frame == 0) {
            lbl_1_bss_C4 = 0;
            score0 = fn_1_DCA8(0);
            score1 = fn_1_DCA8(1);
            count = fn_1_EFC();
            for (i = 0; i < count; i++) {
                if ((score0 > score1 && lbl_1_bss_4C[i] == 0) || (score0 < score1 && lbl_1_bss_4C[i] == 1)) {
                    lbl_1_bss_6C[i] = lbl_1_bss_2C[i];
                }
            }
            win = MgSeqWinSet(lbl_1_bss_6C[0], lbl_1_bss_6C[1], lbl_1_bss_6C[2], lbl_1_bss_6C[3]);
        }
        switch (lbl_1_bss_C4) {
            case 0:
                if (fn_1_1000(0) == 0) {
                    lbl_1_bss_C4 = 5;
                    lbl_1_bss_C0 = 120;
                    break;
                }
                lbl_1_bss_C4++;
                lbl_1_bss_C0 = 0;
            case 1:
                lbl_1_bss_C4++;
                fn_1_BD0();
                fn_1_F3C(6);
            case 2:
                if (fn_1_C0C() != 0) {
                    break;
                }
                lbl_1_bss_C4++;
                lbl_1_bss_C0 = 0;
                fn_1_F3C(7);
                break;
            case 3:
                fn_1_C4C();
                lbl_1_bss_C4++;
            case 4:
                if (fn_1_C80() != 0) {
                    break;
                }
                lbl_1_bss_C4++;
                lbl_1_bss_C0 = 0;
            case 5:
                if (--lbl_1_bss_C0 > 0) {
                    break;
                }
                lbl_1_bss_C4++;
            case 6:
                done = 1;
                break;
        }
        if (done != 0) {
            MgSeqModeNext();
        }
    }
}

/* Mode 6 (winner): each winning player gets 10 bonus coins unless flag 0x10010 is set. */
void fn_1_A8C(s16 mode, s16 frame)
{
    s32 i;
    s16 newCoin;
    s16 coin;

    if (fn_1_BC8(mode, frame) == 0 && frame == 0) {
        for (i = 0; i < 8; i++) {
            if (lbl_1_bss_6C[i] >= 0) {
                coin = GwPlayer[i].mgCoinBonus;
                newCoin = coin + 10;
                if (!_CheckFlag(0x10010)) {
                    GwPlayer[i].mgCoinBonus = newCoin;
                }
            }
        }
    }
}

/* Mode 7 (fade out): nothing to do. */
void fn_1_B64(s16 mode, s16 frame)
{
    if (fn_1_BC8(mode, frame) != 0) {
        return;
    }
}

/* Mode 8 (close): shuts down the sub systems. */
void fn_1_B9C(s16 mode, s16 frame)
{
    fn_1_A2D4();
    fn_1_6BF0();
    fn_1_DD94();
    fn_1_D3A0();
}

s32 fn_1_BC8(s16 mode, s16 frame)
{
    return 0;
}

void fn_1_BD0(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}

s32 fn_1_C0C(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_F3C(8);
    return 0;
}

void fn_1_C4C(void)
{
    WipeCreate(1, 5, 60);
    fn_1_F58(8);
}

s32 fn_1_C80(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}


void fn_1_CB8(M738CAMSTATE *a, M738CAMSTATE *b, M738CAMSTATE *out, f32 t)
{
    fn_1_5250(&a->pos, &b->pos, t, &out->pos);
    out->rot.x = fn_1_4D7C(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_4D7C(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_4D7C(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}


#pragma dont_inline on
s32 fn_1_EFC(void)
{
    return lbl_1_bss_B8;
}

s32 fn_1_F0C(s32 team)
{
    return lbl_1_bss_B0[team];
}

s32 fn_1_F24(s32 idx)
{
    return lbl_1_bss_8[idx];
}

void fn_1_F3C(s32 idx)
{
    lbl_1_bss_8[idx] = 1;
}

void fn_1_F58(s32 idx)
{
    lbl_1_bss_8[idx] = 0;
}

s32 fn_1_F74(s32 team)
{
    return 0xFFFF;
}

s32 fn_1_F80(s32 team)
{
    return 0xF;
}

s32 fn_1_F88(void)
{
    return lbl_1_bss_4;
}

s32 fn_1_F98(void)
{
    if (lbl_1_bss_4 != 0) {
        return fn_1_DCDC();
    }
    return MgSeqTimerValueGet();
}

s32 fn_1_FD4(void)
{
    return lbl_1_bss_0 * 60;
}

s32 fn_1_FE8(s32 idx)
{
    return lbl_1_bss_6C[idx];
}

/* Returns 0 if no player won, else 1 if the given team won and -1 if it lost. */
s32 fn_1_1000(u32 team)
{
    s32 count = lbl_1_bss_B8; // MATCH HACK
    s32 total = count;
    s32 i;
    s32 ret;

    for (i = 0; i < total; i++) {
        if (lbl_1_bss_6C[i] >= 0) {
            break;
        }
    }
    if (i >= total) {
        return 0;
    }
    for (i = 0; i < total; i++) {
        if (team == lbl_1_bss_4C[i]) {
            if (lbl_1_bss_6C[i] >= 0) {
                ret = 1;
            } else {
                ret = -1;
            }
            return ret;
        }
    }
}

void fn_1_10DC(s32 idx, s32 team, s32 charNo)
{
    lbl_1_bss_4C[idx] = team;
    lbl_1_bss_2C[idx] = charNo;
}
#pragma dont_inline reset


void fn_1_1108(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_11CC);
    lbl_1_bss_360 = obj;
    lbl_1_bss_35C = lbl_1_bss_358 = lbl_1_bss_354 = lbl_1_bss_350 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_4A88();
}


void fn_1_11C8(OMOBJ *obj)
{
}


void fn_1_11CC(OMOBJ *obj)
{
}


void fn_1_11D0(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color)
{
    OMOBJ *obj;
    M738LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_12D8);
    lbl_1_bss_35C = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M738LIGHT), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M738LIGHT));
    work->pos = *pos;
    work->target = *target;
    work->color = *color;
    work->light = -1;
    PSVECSubtract(&work->target, &work->pos, &work->dir);
    PSVECNormalize(&work->dir, &work->dir);
}


void fn_1_12D8(OMOBJ *obj)
{
    M738LIGHT *work = lbl_1_bss_35C->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}


void fn_1_1330(void)
{
    M738LIGHT *work = lbl_1_bss_35C->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_2898(&work->dir);
}


void fn_1_1394(s32 model, void *lightInfo, s32 arg2)
{
    M738LIGHT *work = lbl_1_bss_35C->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_2898(&work->dir);
    }
}


void fn_1_1448(void (*func)(OMOBJ *obj))
{
    M738LIGHT *work = lbl_1_bss_35C->data;

    work->update = func;
}


void fn_1_1470(Vec *pos)
{
    M738LIGHT *work = lbl_1_bss_35C->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}


void fn_1_14D8(Vec *dir)
{
    M738LIGHT *work = lbl_1_bss_35C->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}


Vec *fn_1_1540(void)
{
    M738LIGHT *work = lbl_1_bss_35C->data;

    return &work->dir;
}


void fn_1_1568(s32 r, s32 g, s32 b, s32 a)
{
    M738LIGHT *work = lbl_1_bss_35C->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}


void fn_1_15EC(HUPROCESS *objman, M738FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M738FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_16EC);
    lbl_1_bss_358 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M738FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M738FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    for (i = 0; table->layer != -1; i++, table++) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_1744);
    }
}


void fn_1_16EC(OMOBJ *obj)
{
    M738FOGWORK *work = lbl_1_bss_358->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}


void fn_1_1744(s16 layer)
{
    M738FOGWORK *work = lbl_1_bss_358->data;
    M738FOG *entry = work->table;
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


void fn_1_1838(void (*func)(OMOBJ *obj))
{
    M738FOGWORK *work;

    if (lbl_1_bss_358 != NULL) {
        work = lbl_1_bss_358->data;
        work->update = func;
    }
}


void fn_1_1878(f32 scale)
{
    M738FOGWORK *work;

    if (lbl_1_bss_358 != NULL) {
        work = lbl_1_bss_358->data;
        work->scale = scale;
    }
}


void fn_1_18B8(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    OMOBJ *obj;
    M738CAMWORK *work;
    M738CAM *cam;
    s32 i;
    u32 bit;
    s32 last = 0;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_1C24);
    lbl_1_bss_354 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M738CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M738CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 20.0f;
    work->shadowColor = lbl_1_data_144;
    if (lbl_1_bss_35C == NULL) {
        work->lightDir = lbl_1_data_138;
    } else {
        work->lightDir = *fn_1_1540();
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


void fn_1_1C24(OMOBJ *obj)
{
    M738CAMWORK *work = obj->data;
    M738CAM *cam;
    s32 i;
    s32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (work->mask & bit) {
            cam = &work->cam[i];
            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            if (work->shadowScale > 0.0) {
                fn_1_2314(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_1E38(obj, bit, i);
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


void fn_1_1E38(OMOBJ *obj, s32 mask, s32 idx)
{
    M738CAMWORK *work = obj->data;
    M738CAM *cam = &work->cam[idx];

    fn_1_1F30(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}


void fn_1_1F30(OMOBJ *obj, s32 mask, s32 idx)
{
    M738CAMWORK *work = obj->data;
    M738CAM *cam = &work->cam[idx];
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


static const Vec lbl_1_rodata_70[2] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

/* Creates the shadow camera for a camera mask: looks along dir at target from a distance at which a view of `size` fits. */
static inline f32 m738Tanf(f32 x) { return (f32)tan((f64)x); }

void fn_1_2314(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    const Vec *up = lbl_1_rodata_70;
    f32 half;
    f32 dist;

    half = M_PI * (fov / 2.0f) / 180.0;
    dist = size / m738Tanf(half);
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


s32 fn_1_24C0(u32 mask)
{
    s32 i;

    for (i = 0; i < 16; i++, mask >>= 1) {
        if (mask & 1) {
            return i;
        }
    }
    return 0;
}


void fn_1_2504(M738CAMFUNC func)
{
    M738CAMWORK *work = lbl_1_bss_354->data;

    work->update = func;
}


void fn_1_252C(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;
    M738CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->aspect = aspect;
        }
    }
}


void fn_1_25A0(s32 mask, f32 x, f32 y, f32 w, f32 h)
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
    fn_1_2768(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_27E8(mask, x, y, w, h);
}


void fn_1_2768(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;
    M738CAM *cam;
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


void fn_1_27E8(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;
    M738CAM *cam;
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


void fn_1_2868(f32 v)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;

    work->unk8 = v;
}


void fn_1_2898(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}


Vec *fn_1_28E8(void)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;

    return &work->lightDir;
}


void fn_1_2918(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}


void fn_1_2950(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;
    M738CAM *cam;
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
void fn_1_2A08(s32 mask)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;
    M738CAM *cam;
    M738CAM *c;
    M738CAMWORK *w2;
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

/* Camera fit parameters: look direction (target), up, vertical fov and viewport size with margins (pixels). */
typedef struct M738FitParams_s {
    /* 0x00 */ Vec direction;
    /* 0x0C */ Vec up;
    /* 0x18 */ f32 fov;
    /* 0x1C */ s32 width;
    /* 0x20 */ s32 height;
    /* 0x24 */ s32 marginX;
    /* 0x28 */ s32 marginY;
} M738FITPARAMS;

/* A sphere the camera must keep in view; `mask` selects which cameras it applies to. */
typedef struct M738FitSphere_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ Vec center;
    /* 0x10 */ f32 radius;
} M738FITSPHERE; /* size 0x14 */

#define M738_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M738_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))

f64 fn_1_2F2C(u32 mask, M738FITPARAMS *params, M738FITSPHERE *spheres, s32 count, Vec *out)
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
    M738FITSPHERE *sphere;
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
            nearZ = M738_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M738_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M738_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M738_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M738_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M738_FIT_MAX(distanceX, distanceY);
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


void fn_1_34D8(HUPROCESS *objman, void *data)
{
    OMOBJ *obj;
    M738SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_3574);
    lbl_1_bss_350 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M738SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M738SNDWORK));
    work->table = data;
    fn_1_35DC(obj);
}


void fn_1_3574(OMOBJ *obj)
{
    M738SNDWORK *work = lbl_1_bss_350->data;

    fn_1_3634(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}


void fn_1_35DC(OMOBJ *obj)
{
    M738SNDWORK *work = lbl_1_bss_350->data;
    M738SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->active = -1;
    }
}


void fn_1_3634(OMOBJ *obj)
{
    M738SNDWORK *work = lbl_1_bss_350->data;
    M738SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active != -1) {
            if (HuAudFXStatusGet(snd->active) != 2) {
                snd->active = -1;
            } else {
                if (snd->d != 0) {
                    HuAudFXPanning(snd->active, (s16)fn_1_38B8(snd->c, (Vec *)snd->f));
                }
                if (snd->e != 0) {
                    HuAudFXVolSet(snd->active, (s16)fn_1_3AD8(snd->c, (Vec *)snd->f));
                }
            }
        }
    }
}


#pragma dont_inline on
void fn_1_3704(void (*hook)(OMOBJ *obj))
{
    M738SNDWORK *work;

    if (lbl_1_bss_350 != NULL) {
        work = lbl_1_bss_350->data;
        work->hook = hook;
    }
}

void fn_1_3744(f32 x)
{
    fn_1_3770(1, x);
}
#pragma dont_inline reset

s32 fn_1_3770(s32 mask, f32 x)
{
    M738SNDWORK *work;
    M738SNDRANGE *range;
    s32 pan = 0x40;

    if (lbl_1_bss_350 != NULL) {
        work = lbl_1_bss_350->data;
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
s32 fn_1_388C(Vec *pos)
{
    return fn_1_38B8(1, pos);
}
#pragma dont_inline reset

/* Pan (0..127) of a world position for the camera mask, from its screen X. */
s32 fn_1_38B8(s32 mask, Vec *pos)
{
    M738CAMWORK *camWork = lbl_1_bss_354->data;
    M738CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_24C0(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_3770(mask, x);
}

#pragma dont_inline on
void fn_1_3AAC(Vec *pos)
{
    fn_1_3AD8(1, pos);
}

#pragma dont_inline reset
s32 fn_1_3AD8(s32 mask, Vec *pos)
{
    M738SNDWORK *work;
    M738CAMWORK *camWork;
    M738CAM *cam;
    M738SNDRANGE *range;
    Mtx mtx;
    Vec local;
    f32 dist;
    f32 factor;
    s32 vol = 127;

    if (lbl_1_bss_350 != NULL) {
        work = lbl_1_bss_350->data;
        camWork = lbl_1_bss_354->data;
        cam = &camWork->cam[fn_1_24C0(mask)];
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
#pragma dont_inline reset

void fn_1_3D3C(s32 se, Vec *pos)
{
    fn_1_3D70(1, se, pos);
}

/* Play an effect per camera in mask with both pan and volume from the position; returns the last handle. */
s32 fn_1_3D70(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_3AD8(bit, pos), fn_1_38B8(bit, pos));
        }
    }
    return handle;
}

void fn_1_4210(s32 effect, Vec *pos)
{
    fn_1_4244(1, effect, pos);
}


/* Plays a sound effect once per camera in the mask, panned by the position's screen X. Returns the last handle. */
s32 fn_1_4244(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayPan(effect, (s16)fn_1_38B8(bit, pos));
        }
    }
    return handle;
}

void fn_1_4484(s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_44C8(1, effect, pos, panOn, volOn);
}

/* Play an effect per camera in mask and queue it so fn_1_3634 keeps updating its pan and volume. */
s32 fn_1_44C8(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_38B8(bit, pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_3AD8(bit, pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_4A10(bit, effect, handle, pos, panOn, volOn);
        }
    }
    return handle;
}

void fn_1_49C4(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_4A10(1, effect, handle, pos, panOn, volOn);
}

void fn_1_4A10(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn)
{
    M738SNDWORK *work = lbl_1_bss_350->data;
    M738SND *snd = work->queue;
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
#pragma dont_inline reset


void fn_1_4A88(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_210[i] = -1;
        lbl_1_bss_D0[i] = -1;
    }
}


s32 fn_1_4AE0(s32 key)
{
    s32 i;
    s32 cur;

    if (key != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_210[i];
            if (key == cur) {
                return i;
            }
            if (cur == -1) {
                lbl_1_bss_210[i] = key;
                return i;
            }
        }
    }
    return -1;
}


#pragma dont_inline on
f32 fn_1_4D7C(f32 a, f32 b, f32 t)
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
f32 fn_1_4E98(f32 a, f32 b)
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
f32 fn_1_4F4C(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}
#pragma dont_inline reset


#pragma dont_inline on
f32 fn_1_4FE8(Vec *a, Vec *b)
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
#pragma dont_inline reset


#pragma dont_inline on
void fn_1_5250(Vec *a, Vec *b, f32 t, Vec *out)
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
s32 fn_1_52A8(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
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
s32 fn_1_5614(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest)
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
        fn_1_5948(secondStart, &secondDirection, firstStart, 0, secondClosest, &ratio);
    } else if (secondLengthSquared < 0.010000001f) {
        *secondClosest = *secondStart;
        fn_1_5948(firstStart, &firstDirection, secondStart, 0, firstClosest, &ratio);
    } else {
        PSVECSubtract(secondStart, firstStart, &offset);
        directionDot = -PSVECDotProduct(&firstDirection, &secondDirection);
        denominator = (firstLengthSquared * secondLengthSquared) - (directionDot * directionDot);
        if (fabs(denominator) < 0.10000000149011612) {
            fn_1_5AEC(firstStart, firstEnd, &firstDirection, secondStart, secondEnd, &secondDirection, firstClosest,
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
                fn_1_5FFC(firstStart, &firstDirection, secondStart, &secondDirection, firstRatio, secondRatio,
                    firstClosest, secondClosest);
            }
        }
    }
    return PSVECSquareDistance(firstClosest, secondClosest) < 0.010000001f;
}

/* Projects a point onto a segment (origin, direction), optionally clamping the fraction to 0..1. */
void fn_1_5948(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio)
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

typedef struct M738ProjRatios_s {
    f32 start;
    f32 end;
} M738PROJRATIOS;

/* Closest points of two nearly parallel segments, from the projections of the second segment's endpoints. */
void fn_1_5AEC(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest)
{
    Vec secondEndProjection;
    M738PROJRATIOS ratios;
    f32 middleRatio;

    fn_1_5948(firstStart, firstDirection, secondStart, 1, firstClosest, &ratios.start);
    fn_1_5948(firstStart, firstDirection, secondEnd, 1, &secondEndProjection, &ratios.end);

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

        fn_1_5948(secondStart, secondDirection, firstClosest, 1, secondClosest, &middleRatio);
    }
}


/* Player manager: splits the players into two teams (by GwPlayerConf group) and creates one player object each. */
void fn_1_6948(HUPROCESS *objman)
{
    s32 teamOf[8];
    s32 playerOf[8];
    s32 slotOf[8];
    s32 teamSize[2];
    s32 i;
    s32 player;
    s32 team;
    OMOBJ *obj;
    s32 count = fn_1_EFC();
    s32 filled[2] = { 0, 0 };
    s32 next[2];
    s32 unbalanced = 0;
    s32 side;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_40C[i] = NULL;
    }
    lbl_1_bss_42C = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_6C64);
    fn_1_6C14(lbl_1_bss_42C);
    teamSize[0] = fn_1_F0C(0);
    teamSize[1] = fn_1_F0C(1);
    next[0] = 0;
    next[1] = teamSize[0];
    for (i = 0; i < 8; i++) {
        teamOf[i] = team = GwPlayerConf[i].grp;
        if (team < 2 && filled[team] < teamSize[team]) {
            filled[team]++;
            player = next[team]++;
            slotOf[i] = player;
            playerOf[player] = i;
        }
    }
    if (filled[0] != teamSize[0] || filled[1] != teamSize[1]) {
        unbalanced = 1;
    }
    if (unbalanced != 0) {
        for (i = 0; i < count; i++) {
            playerOf[i] = i;
            if (i < teamSize[0]) {
                side = 0;
            } else {
                side = 1;
            }
            teamOf[i] = side;
            slotOf[i] = i;
        }
    }
    omMakeGroupEx(objman, 0, count);
    for (i = 0; i < count; i++) {
        obj = lbl_1_bss_40C[i] = omAddObjEx(objman, 0xA, 1, 4, 0, fn_1_6E58);
        player = playerOf[i];
        obj->work[0] = player;
        obj->work[1] = team = teamOf[player];
        obj->work[2] = slotOf[player];
        fn_1_10DC(i, team, GwPlayerConf[player].charNo);
    }
}


void fn_1_6BF0(void)
{
    CharModelKill(-1);
}


void fn_1_6C14(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 8; i++) {
        lbl_1_bss_36C[i] = NULL;
    }
    lbl_1_bss_368 = 0;
}

void fn_1_6C64(OMOBJ *obj)
{
    M738PLAYER *p;
    s32 i;

    if (lbl_1_bss_368 == 0) {
        lbl_1_bss_368 = 1;
    }
    for (i = 0; i < 8; i++) {
        p = lbl_1_bss_36C[i];
        if (p != NULL) {
            fn_1_6D40(p);
            if (p->stunTimer > 0) {
                p->stunTimer--;
            }
            if (p->dashTimer > 0) {
                p->dashTimer--;
            }
            if (p->coolTimer > 0) {
                p->coolTimer--;
            }
            fn_1_8B40(p);
        }
    }
}

void fn_1_6D40(M738PLAYER *p)
{
}

/* Registers the player in the player table and places it at its start position. */
void fn_1_6D44(M738PLAYER *p)
{
    s32 i;
    s32 slot;

    for (i = 0; i < 8; i++) {
        if (lbl_1_bss_36C[i] == NULL) {
            lbl_1_bss_36C[i] = p;
            slot = p->slot;
            p->pos = lbl_1_data_2D8[fn_1_F0C(p->team)][p->side];
            if (p->team != 0) {
                p->pos.x *= -1.0;
            }
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
            p->rot.y = 0.0f;
            break;
        }
    }
}


/* Player init: creates the character model, motions, hat, collision body and start position. */
void fn_1_6E58(OMOBJ *obj)
{
    M738PLAYER *p2;
    M738BODY *body;
    M738PLAYER *p;
    M738PARAMS *params;
    M738HATTAB *tab;
    s32 i;
    s32 charNo;
    u32 team;
    s32 j;
    s32 count;
    s32 playerNo;
    s32 slot;
    s32 model;
    s32 side;
    s32 mot;
    s32 slot2;

    p = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M738PLAYER), HU_MEMNUM_OVL);
    obj->data = p;
    memset(p, 0, sizeof(M738PLAYER));
    obj->stat |= 0x100;
    p2 = p;
    p->playerNo = playerNo = obj->work[0];
    p->charNo = charNo = GwPlayerConf[playerNo].charNo;
    p2->team = team = obj->work[1];
    slot = obj->work[2];
    p2->slot = slot;
    count = fn_1_F0C(0);
    if ((u32)slot < (u32)count) {
        side = slot;
    } else {
        side = slot - count;
    }
    p2->side = side;
    p2->active = 1;
    p2->camMask = fn_1_F74(team);
    p2->iscom = GwPlayerConf[playerNo].iscom;
    p2->dif = GwPlayerConf[playerNo].dif & 3;
    p2->comState = 0;
    model = CharModelCreate(charNo, 2);
    *obj->mdlId = model;
    Hu3DModelCameraSet(model, p2->camMask);
    Hu3DModelLayerSet(model, 3);
    CharEffectLayerSet(4);
    for (i = 0; i < 4; i++) {
        mot = CharMotionCreate(charNo, lbl_1_data_148[i]);
        obj->mtnId[i] = mot;
    }
    CharMotionDataClose(charNo);
    count = (u32)p2->side % (u32)lbl_1_data_618[team];
    p2->hatModel = fn_1_4B64(lbl_1_data_610[team][count]);
    Hu3DModelLayerSet((s16)p2->hatModel, 3);
    Hu3DModelAttrSet((s16)p2->hatModel, 0x40000001);
    Hu3DModelShadowSet((s16)p2->hatModel);
    p2->motion = -1;
    fn_1_8054(obj, 1);
    params = &p2->params;
    *params = lbl_1_data_58C;
    tab = lbl_1_data_5B8;
    params->height = CharModelHeightGet(charNo);
    for (; tab->charNo >= 0; tab++) {
        if ((u32)tab->charNo == (u32)charNo) {
            params->hat = tab->ofs;
            break;
        }
    }
    body = &p2->body;
    body->active = 0;
    body->mask = fn_1_F80(team) | 0x10 | 0x40 | 0x200;
    if (team == 0) {
        body->mask |= 0x80;
    } else {
        body->mask |= 0x100;
    }
    body->type = 0;
    body->id = playerNo;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_7F1C;
    body->hit = fn_1_856C;
    body->pos = &p2->pos;
    body->vel = &p2->vel;
    body->lastPos = *body->pos;
    body->radius = 110.0f;
    body->unk4C = 0.0f;
    body->height = params->height;
    body->unk54 = 1.0f;
    fn_1_F9C0(body);
    for (j = 0; j < 8; j++) {
        if (lbl_1_bss_36C[j] == NULL) {
            lbl_1_bss_36C[j] = p2;
            slot2 = p2->slot;
            p2->pos = lbl_1_data_2D8[fn_1_F0C(p2->team)][p2->side];
            if (p2->team != 0) {
                p2->pos.x *= -1.0;
            }
            p2->vel.x = p2->vel.y = p2->vel.z = 0.0f;
            p2->rot.y = 0.0f;
            break;
        }
    }
    p->state = 0;
    p->unk204 = 1;
    obj->objFunc = fn_1_7314;
}


/* Player update. */
void fn_1_7314(OMOBJ *obj)
{
    M738PLAYER *p = obj->data;
    M738PLAYER *p2 = p;

    p2->body.unk54 = 1.0f;
    fn_1_9BD0(p2);
    fn_1_7F78(p2);
    switch (p->state) {
        case 0:
            if (fn_1_750C(p2) != 0) {
                p->state++;
                p2->step = 0;
            }
            break;
        case 1:
            if (fn_1_770C(p2) != 0) {
                p->state++;
                p2->step = 0;
            }
            break;
        case 2:
            if (fn_1_7B60(p2) != 0) {
                p->state++;
                p2->step = 0;
            }
            break;
        case 3:
            if (fn_1_7CD4(p2) != 0) {
                p->state++;
                p2->step = 0;
            }
            break;
    }
    fn_1_7FEC(obj);
    if (fn_1_F24(4) != 0) {
        p2->vel.y -= 1.0896277777777779;
        PSVECAdd(&p2->pos, &p2->vel, &p2->pos);
        if (p2->pos.y < 10.0) {
            p2->pos.y = 10.0f;
            if (p2->vel.y < 0.0) {
                p2->vel.y = -0.3 * p2->vel.y;
                if (p2->vel.y < 1.6666666666666667) {
                    p2->vel.y = 0.0f;
                }
            }
        }
    }
    fn_1_7DEC(obj);
}

/* State 0: drops the player in from above (eases the height from the saved value). */
s32 fn_1_750C(M738PLAYER *p)
{
    M738PARAMS *params = &p->params;
    s32 total = 48;
    s32 done = 0;
    f32 t;

    switch (p->step) {
        case 0:
            p->step++;
            p->timer = 0;
            p->savePos = p->pos;
        case 1:
            if (fn_1_F24(3) == 0) {
                break;
            }
            p->step++;
            p->timer = 0;
        case 2:
            t = (f32)p->timer * (1.0 / (f32)total);
            t = 1.0 - sin(M_PI * (90.0 * t) / 180.0);
            p->pos.y = t * p->savePos.y;
            if (++p->timer < total) {
                break;
            }
            p->step++;
            p->timer = 0;
            p->vel.y = -16.344418f;
            fn_1_F3C(4);
        case 3:
            if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
                break;
            }
            p->step++;
            p->timer = 0;
            p->body.active |= 1;
        default:
            done = 1;
            break;
    }
    return done;
}

/* State 1: reads the controller (or runs the COM) until the game ends. */
s32 fn_1_770C(M738PLAYER *p)
{
    M738PARAMS *params = &p->params;
    s32 done = 0;
    M738PLAYER *p2;
    s32 pad;
    f32 sx;
    f32 sy;
    f32 ang;
    f32 turn;
    f32 ang2;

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
                fn_1_8BAC(p);
            } else if (p->active != 0) {
                p2 = p;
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
                turn = fmod(ang, 360.0);
                ang2 = turn;
                p->dir = ang2;
            }
            break;
        case 2:
            if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
                p->vel.x *= 0.98;
                p->vel.z *= 0.98;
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
    fn_1_825C(p);
    fn_1_8460(p);
    return done;
}

/* State 2: waits for the winner mode, then moves the player to the finish position. */
s32 fn_1_7B60(M738PLAYER *p)
{
    M738PARAMS *params = &p->params;
    s32 done = 0;

    switch (p->step) {
        case 0:
            p->step++;
            p->timer = 0;
            p->stunTimer = 6000;
        case 1:
            fn_1_825C(p);
            if (fn_1_F24(7) == 0) {
                break;
            }
            p->step++;
            p->timer = 0;
            p->pos = lbl_1_data_470[p->team][fn_1_F0C(p->team)][p->side];
            p->vel.x = p->vel.y = p->vel.z = 0.0f;
            p->rot.y = 0.0f;
            p->body.active = 0;
            fn_1_7F94(p, params->motIdle, 1.0f);
            p->shadow = 1;
        case 2:
            if (MgSeqModeGet() != MGSEQ_MODE_WINNER) {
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

/* State 3: plays the win or lose motion for 90 frames. */
s32 fn_1_7CD4(M738PLAYER *p)
{
    M738PARAMS *params = &p->params;
    s32 done = 0;
    M738PLAYER *p2;

    switch (p->step) {
        case 0:
            if (fn_1_1000(p->team) > 0) {
                fn_1_7F94(p, params->motWin, 1.0f);
            } else {
                fn_1_7F94(p, params->motLose, 1.0f);
            }
            if (p->active != 0) {
                p2 = p;
                p2->unk204 = 0;
                CharModelVoiceVolSet(p2->charNo, 0x7F);
            }
            p->step++;
            p->timer = 0;
            break;
        case 1:
            if (++p->timer < 90) {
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

void fn_1_7DEC(OMOBJ *obj)
{
    M738PLAYER *p = obj->data;
    M738PLAYER *p2 = p;
    s32 model = *obj->mdlId;

    p->frame++;
    CharModelVoicePanSet(p->charNo, fn_1_388C(&p2->pos));
    if (p2->shadow != 0 && p2->shadowPrev == 0) {
        Hu3DModelShadowSet(model);
    }
    if (p2->shadow == 0 && p2->shadowPrev != 0) {
        Hu3DModelShadowReset(model);
    }
    p2->shadowPrev = p2->shadow;
}

#pragma dont_inline on
void fn_1_7EA8(OMOBJ *obj, s32 se)
{
    M738PLAYER *p = obj->data;
    M738PLAYER *p2 = p;
    s32 handle;

    handle = CharFXPlayPan(p->charNo, se, fn_1_388C(&p2->pos));
    fn_1_49C4(se, handle, &p2->pos, 1, 0);
}
#pragma dont_inline reset

void fn_1_7F1C(OMOBJ *obj)
{
    M738PLAYER *p = obj->data;
    M738PLAYER *p2 = p;
    s32 motion = *obj->mdlId;

    fn_1_9C04(p2, motion);
}

void fn_1_7F78(M738PLAYER *p)
{
    p->reqMotion = -1;
    p->reqSpeed = 1.0f;
}

void fn_1_7F94(M738PLAYER *p, s32 motion, f32 speed)
{
    p->reqMotion = motion;
    p->reqSpeed = speed;
}

void fn_1_7FA0(M738PLAYER *p, s32 motion, f32 speed)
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

void fn_1_7FEC(OMOBJ *obj)
{
    M738PLAYER *p = obj->data;
    M738PLAYER *p2 = p;

    if (p2->reqMotion != -1) {
        fn_1_8054(obj, p2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, p2->reqSpeed);
    }
}


M738MOTENT lbl_1_data_158[4] = {
    { 0, 0.2f, 0x40000001 },
    { 1, 0.2f, 0x40000001 },
    { 2, 0.2f, 0 },
    { 3, 0.2f, 0 },
};

void fn_1_8054(OMOBJ *obj, s32 motion)
{
    M738PLAYER *p = obj->data;
    M738PLAYER *p2 = p;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        p2->motion = -1;
    } else if (p2->motion != motion && motion < 4) {
        if (p2->motion < 0 || fn_1_F24(8) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_158[motion].speed;
        }
        p2->motion = motion;
        p2->unk13C = 0;
        mot = obj->mtnId[lbl_1_data_158[motion].index];
        if (mot == -1) {
            p2->motion = -1;
        }
        attr = lbl_1_data_158[motion].attr;
        CharMotionShiftSet(p->charNo, mot, 0.0f, shift, attr);
        CharMotionSpeedSet(p->charNo, 1.0f);
        if (attr & 0x40000004) {
            Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
        }
    }
}

/* Movement: eases the velocity towards the stick direction. */
void fn_1_825C(M738PLAYER *p)
{
    M738PARAMS *params = &p->params;
    f32 speed = p->speed;
    f32 mx;
    f32 mz;
    f32 k;

    if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
        p->vel.x *= 0.9;
        p->vel.z *= 0.9;
        return;
    }
    if (speed >= 0.05f && p->stunTimer == 0) {
        p->rot.y = fn_1_4D7C(p->rot.y, p->dir, 0.3f);
        k = speed * params->moveSpeed;
        mx = k * sin(M_PI * p->dir / 180.0);
        mz = k * cos(M_PI * p->dir / 180.0);
        if (p->dashTimer == 0) {
            k = 0.15f;
        } else {
            k = 0.03f;
        }
        p->vel.x = p->vel.x + k * (mx - p->vel.x);
        p->vel.z = p->vel.z + k * (mz - p->vel.z);
    } else {
        if (p->dashTimer == 0) {
            k = 0.98f;
        } else {
            k = 0.8f;
        }
        p->vel.x *= k;
        p->vel.z *= k;
    }
}

/* Dash: pressing the button starts a 12 frame timer, at 6 the player lunges forward. */
void fn_1_8460(M738PLAYER *p)
{
    M738PARAMS *params = &p->params;
    f32 speed;
    f32 ang;

    if (p->coolTimer == 0 && p->dashTimer == 0 && (p->padDown & 0x100)) {
        p->dashTimer = 12;
    }
    if (p->dashTimer == 6) {
        speed = params->dashSpeed;
        ang = p->rot.y;
        p->vel.x = speed * sin(M_PI * ang / 180.0);
        p->vel.z = speed * cos(M_PI * ang / 180.0);
        p->coolTimer = 30;
        fn_1_3D3C(0x617, &p->pos);
    }
}

#pragma dont_inline on
void fn_1_8B40(M738PLAYER *p)
{
    p->hit = 0;
    if (p->timerB4 > 0) {
        p->timerB4--;
    }
    if (p->timerB8 > 0) {
        p->timerB8--;
    }
    if (p->timerBC > 0) {
        p->timerBC--;
    }
    if (p->timerC0 > 0) {
        p->timerC0--;
    }
}
#pragma dont_inline reset

/* COM AI: picks a target point on the field (chase/dash at the bumper, dodge, or defend a goal line) and steers
 * towards it by writing the stick direction/speed (dir, speed) and the dash button (padDown 0x100). The per level
 * tuning is lbl_1_data_620[dif]. */
void fn_1_8BAC(M738PLAYER *p)
{
    M738COMDIF *dif;
    M738PLAYER *mate;
    M738SCENE *bumper;
    Vec *goal;
    s32 go;
    M738PLAYER *foe;
    s32 team;
    s32 foeTeam;
    f32 facing;
    f32 aim;
    f32 power;
    f32 odds;
    f32 reach;
    f32 cone;
    f32 range;
    f32 scale;
    f32 limit;
    f32 ang;
    f32 distMate;
    f32 distFoe;
    f32 mateDist;
    f32 foeDist;
    Vec v;

    dif = &lbl_1_data_620[p->dif];
    team = p->team & 1;
    foeTeam = (p->team ^ 1) & 1;
    goal = (Vec *)lbl_1_data_660 + team * 3;
    facing = lbl_1_data_6A8[team];
    aim = 0.0f;
    power = 1.0f;
    mate = fn_1_9E7C(team, p, &p->pos, p->rot.y, 180.0f, 10000.0f, 1);
    bumper = fn_1_C4A8(NULL, &p->pos, p->rot.y, 180.0f, 10000.0f, 1);

    switch (p->comState) {
        case 0:
            p->comState++;
            p->comDir = 0.0f;
            p->comSpeed = 0.0f;
            p->aimJitter = 100.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            p->swerve = 0.0f;
            p->evadeTimer = 0;
            p->target = p->pos;
        case 1:
            if (p->comWait > 0) {
                power = 0.0f;
                break;
            }
            if (bumper == NULL) {
                power = 0.0f;
                break;
            }
            scale = 1.0 - dif->react;
            p->aimJitter += scale * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            if (p->aimJitter > 200.0) {
                scale = 1.0 - dif->turn;
                p->comWait = (s32)(60.0 * scale + 42.0 * (scale * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF))));
                p->aimJitter = 30.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                power = 0.0f;
                break;
            }
            go = 1;
            if (mate != NULL) {
                if (fabs(p->pos.x) >= fabs(mate->pos.x)) {
                    go = 0;
                }
            }
            if (go != 0) {
                if (p->dashWait == 0) {
                    odds = 0.5 * dif->attack;
                    reach = 50.0f;
                    cone = 30.0f;
                    range = 250.0f;
                    if (mate == NULL) {
                        odds = 0.7 * dif->attack;
                        reach = 60.0f;
                        cone = 40.0f;
                        range = 400.0f;
                    }
                    if (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF) < odds) {
                        if (fabs(fn_1_4E98(p->rot.y, facing)) < reach) {
                            if (fn_1_C4A8(NULL, &p->pos, p->rot.y, cone, range, 1) != NULL) {
                                p->padDown |= 0x100;
                                p->dashWait = (s32)(90.0 + 150.0 * (1.0 - dif->attack));
                            }
                        }
                    }
                }
                if (mate != NULL && p->evadeTimer == 0) {
                    if (PSVECMag(&mate->vel) > 5.0) {
                        if (fn_1_C4A8(NULL, &mate->pos, p->rot.y, 60.0f, 250.0f, 1) != NULL) {
                            p->target = p->pos;
                            scale = 450.0f;
                            p->target.z = mate->pos.z < 0.0 ? scale : -scale;
                            p->evadeTimer = (s32)(30.0 * (1.0 - dif->evade));
                            p->swerve = 0.0f;
                            break;
                        }
                    }
                }
            }
            if (p->evadeTimer > 0) {
                break;
            }
            PSVECScale(&bumper->vel, &v, 5.0f);
            PSVECAdd(&bumper->pos, &v, &v);
            v.y = 0.0f;
            go = 1;
            if (mate != NULL) {
                distMate = fn_1_50E4(&p->pos, &v);
                distFoe = fn_1_50E4(&mate->pos, &v);
                if (distMate >= distFoe) {
                    go = 0;
                }
            } else if (fabs(bumper->pos.x) > 100.0) {
                if (p->pos.x * v.x < 0.0) {
                    go = 0;
                }
            }
            if (go != 0) {
                limit = 150.0f;
                v.x += p->pos.x < 0.0 ? -limit : limit;
                ang = fn_1_4F4C(&p->pos, &v);
                p->swerve = 0.0f;
                if (p->pos.x * (p->pos.x - v.x) < 0.0) {
                    if (fn_1_C4A8(NULL, &p->pos, ang, 45.0f, 300.0f, 1) != NULL) {
                        if (fn_1_4E98(ang, fn_1_4F4C(&p->pos, &bumper->pos)) < 0.0) {
                            p->swerve = 60.0f;
                        } else {
                            p->swerve = -60.0f;
                        }
                    }
                }
                v.x += 200.0 * sin(M_PI * ang / 180.0);
                v.z += 200.0 * cos(M_PI * ang / 180.0);
                scale = p->hitBlend;
                if (fabs(p->pos.z) < 300.0) {
                    if (p->pos.z < 0.0) {
                        scale = -scale;
                    }
                } else if (p->pos.z > 0.0) {
                    scale = -scale;
                }
                v.z += 400.0 * scale;
                scale = p->hitBlend;
                if (p->pos.x < 0.0) {
                    scale = -scale;
                }
                v.x += 300.0 * scale;
                p->target = v;
                p->evadeTimer = (s32)(30.0 * (1.0 - dif->evade));
                break;
            }
            foe = fn_1_9E7C(foeTeam, NULL, &bumper->pos, 0.0f, 180.0f, 10000.0f, 1);
            if (foe != NULL) {
                fn_1_9A78((M738PLAYER *)bumper, foe, goal, goal + 2, &v);
                v.x = goal->x;
                v.y = goal->y;
                limit = 550.0f;
                if (v.z > limit) {
                    v.z = limit;
                }
                if (v.z < -limit) {
                    v.z = -limit;
                }
                if (mate != NULL) {
                    mateDist = fn_1_50E4(&mate->pos, &bumper->pos);
                    foeDist = fn_1_50E4(&foe->pos, &bumper->pos);
                    if (mateDist > foeDist) {
                        v.z = -1.0 * v.z;
                    }
                }
                if (fn_1_50E4(&p->target, &v) > 100.0) {
                    p->target = v;
                }
                p->evadeTimer = (s32)(30.0 * (1.0 - dif->evade));
                p->swerve = 0.0f;
            }
            break;
    }
    limit = fn_1_50E4(&p->pos, &p->target);
    if (limit < 150.0) {
        power *= 0.8;
    }
    if (limit < 100.0) {
        power *= 0.7;
    }
    if (limit > 200.0) {
        aim = p->swerve + fn_1_4F4C(&p->pos, &p->target);
    } else {
        power = 0.0f;
    }
    if (limit > 400.0 && power > 0.1) {
        if (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF) < 0.05 * dif->attack) {
            p->padDown |= 0x100;
            p->dashWait = (s32)(180.0 + 180.0 * (1.0 - dif->attack));
        }
    }
    p->comDir = fn_1_4D7C(p->comDir, aim, dif->turn);
    p->dir = p->comDir;
    p->comSpeed = p->comSpeed + dif->turn * (power - p->comSpeed);
    p->speed = p->comSpeed;
    if (p->comWait > 0) {
        p->comWait--;
    }
    if (p->dashWait > 0) {
        p->dashWait--;
    }
    if (p->evadeTimer > 0) {
        p->evadeTimer--;
    }
    if (p->hit != 0) {
        if ((p->hitBlend += 0.5) > 1.0) {
            p->hitBlend = 1.0f;
        }
    } else {
        if ((p->hitBlend -= 0.01) < 0.0) {
            p->hitBlend = 0.0f;
        }
    }
}

f32 fn_1_50E4(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}

void fn_1_9BD0(M738PLAYER *p)
{
    p->padDown = 0;
    p->padBtn = 0;
    p->dir = 0.0f;
    p->speed = 0.0f;
}


/* Returns 1 when the current character motion has finished. */
s32 fn_1_81D0(OMOBJ *obj)
{
    M738PLAYER *p = obj->data;
    M738PLAYER *p2 = p;

    if (p2->motion == -1) {
        return 1;
    }
    if (CharMotionEndCheck(p->charNo)) {
        if ((s16)CharMotionShiftIDGet(p->charNo) < 0) {
            return 1;
        }
    }
    return 0;
}


/* Body hit callback of a player: pushes players apart, bounces off walls, plays hit sounds and the hit effect. */
s32 fn_1_856C(M738BODY *body, M738BODY *other)
{
    OMOBJ *obj = body->obj;
    M738PLAYER *p = obj->data;
    M738PLAYER *p2 = p;
    s32 hitFlag = 0;
    M738BODY *b;
    M738BODY *ob;
    OMOBJ *otherObj;
    M738PLAYER *op;
    M738PLAYER *op2;
    f32 ang;
    f32 ang2;
    f32 hitAng;
    f32 mag;
    f32 k;
    f32 mx;
    f32 mz;
    f32 radius;
    Vec effPos;
    Vec effRot;

    if (other->kind == 0) {
        b = body;
        otherObj = other->obj;
        op = otherObj->data;
        op2 = op;
        if ((u32)other->type != 0) {
            p2->hit = 1;
        }
        if (0.0 != b->unk54) {
            ob = other;
            ang = 180.0 * (atan2(b->pos->x - ob->pos->x, b->pos->z - ob->pos->z) / M_PI);
            mag = PSVECMag(&ob->unk3C);
            if (mag > 0.8333333333333334) {
                k = mag / 50.0;
                if (k > 0.3) {
                    k = 0.3f;
                }
                ang2 = 180.0 * (atan2(ob->unk3C.x, ob->unk3C.z) / M_PI);
                ang = fn_1_4D7C(ang, ang2, k);
            }
            if (mag < 11.666666666666666) {
                mag = 11.666667f;
            }
            mx = mag * sin(M_PI * ang / 180.0);
            mz = mag * cos(M_PI * ang / 180.0);
            if ((u32)body->type == 0) {
                if ((u32)other->type == 0) {
                    k = 0.5f;
                } else {
                    k = 0.3f;
                }
            } else {
                if ((u32)other->type == 0) {
                    k = 1.2f;
                } else {
                    k = 0.9f;
                }
            }
            b->vel->x = b->vel->x + k * (mx - b->vel->x);
            b->vel->z += k * (mz - b->vel->z);
        }
        if (p2->timerB4 == 0) {
            if (p2->active != 0) {
                if ((u32)other->type == 0) {
                    omVibrate(p->playerNo, 12, 4, 4);
                } else {
                    omVibrate(p->playerNo, 12, 4, 4);
                }
            }
            hitFlag = 1;
            hitAng = fn_1_4F4C(&p2->pos, other->pos);
            p2->timerB4 = 6;
        }
        if (p2->timerB4 == 1) {
            p2->timerB4++;
        }
        if (p2->timerBC == 0) {
            if ((u32)body->type == 0) {
                if ((u32)other->type == 0) {
                    fn_1_3D3C(0x618, &p2->pos);
                } else {
                    fn_1_3D3C(0x619, &p2->pos);
                }
            } else if ((u32)other->type != 0) {
                fn_1_3D3C(0x619, &p2->pos);
            }
            p2->timerBC = 6;
            op2->timerBC = 6;
        }
        if (p2->timerBC == 1) {
            p2->timerBC++;
        }
    }
    if (other->kind == 11 && (u32)other->type == 2) {
        if (p2->timerB8 == 0) {
            if (p2->active != 0) {
                omVibrate(p->playerNo, 12, 4, 4);
            }
            hitFlag = 1;
            hitAng = fn_1_4F4C(&p2->pos, &other->unk3C);
            p2->timerB8 = 6;
        }
        if (p2->timerB8 == 1) {
            p2->timerB8++;
        }
        if (p2->timerC0 == 0) {
            if ((u32)body->type == 0) {
                fn_1_3D3C(0x618, &p2->pos);
            } else {
                fn_1_3D3C(0x619, &p2->pos);
            }
            p2->timerC0 = 6;
        }
        if (p2->timerC0 == 1) {
            p2->timerC0++;
        }
    }
    if (hitFlag != 0) {
        radius = body->radius;
        effPos.x = p2->pos.x + radius * sin(M_PI * hitAng / 180.0);
        effPos.y = 30.0 + p2->pos.y;
        effPos.z = p2->pos.z + radius * cos(M_PI * hitAng / 180.0);
        effRot.x = 0.0f;
        effRot.y = 0.0f;
        effRot.z = 0.0f;
        CharEffectHitCreate(p2->camMask, &effPos, &effRot);
    }
    return 1;
}


/* Applies the player state to the character model and the hat model. */
void fn_1_9C04(M738PLAYER *p, s32 model)
{
    Vec modelPos;
    Vec hatPos;
    f32 rot;
    f32 offX;
    f32 ang;
    f32 ang2;
    f32 ang3;

    ang = p->rot.y;
    ang2 = fmod(ang, 360.0);
    ang3 = ang2;
    p->rot.y = ang3;
    if (p->rot.y < 0.0) {
        p->rot.y += 360.0;
    }
    if (fn_1_F24(7) == 0) {
        if (p->pos.y < 10.0) {
            p->pos.y = 10.0f;
        }
        modelPos = p->pos;
        hatPos = modelPos;
        rot = p->rot.y;
        offX = p->params.hat.z;
        modelPos.x += offX * sin(M_PI * rot / 180.0);
        modelPos.y += p->params.hat.y;
        modelPos.z += offX * cos(M_PI * rot / 180.0);
    } else {
        modelPos = p->pos;
        hatPos = lbl_1_data_578[p->team][fn_1_F0C(p->team)][p->side];
    }
    Hu3DModelPosSetV(model, &modelPos);
    Hu3DModelRotSetV(model, &p->rot);
    Hu3DModelPosSetV(p->hatModel, &hatPos);
    Hu3DModelRotSetV(p->hatModel, &p->rot);
    p->unk13C++;
}


/* Closest points between the segment firstStart..firstEnd and a long (+-5000) line through p towards other. */
s32 fn_1_9A78(M738PLAYER *p, M738PLAYER *other, Vec *firstStart, Vec *firstEnd, Vec *firstClosest)
{
    Vec secondStart;
    Vec secondEnd;
    Vec secondClosest;
    f32 reach = 5000.0f;
    f32 ang;
    f32 offX;
    f32 offY;
    f32 offZ;

    ang = fn_1_4F4C(&p->pos, &other->pos);
    offX = reach * sin((M_PI * ang) / 180.0);
    offY = p->pos.y;
    offZ = reach * cos((M_PI * ang) / 180.0);
    secondStart.x = p->pos.x + offX;
    secondStart.y = offY;
    secondStart.z = p->pos.z + offZ;
    secondEnd.x = p->pos.x - offX;
    secondEnd.y = offY;
    secondEnd.z = p->pos.z - offZ;
    return fn_1_5614(firstStart, firstEnd, &secondStart, &secondEnd, firstClosest, &secondClosest);
}

/* Finds the nearest (or farthest) player of a team (-1 = any), other than `exclude`, within maxDist and a view cone of fov degrees around facing. */
M738PLAYER *fn_1_9E7C(s32 team, M738PLAYER *exclude, Vec *from, f32 facing, f32 fov, f32 maxDist, s32 nearest)
{
    M738PLAYER *nearestPlayer = NULL;
    M738PLAYER *farPlayer = NULL;
    M738PLAYER *p;
    f32 minDist = 100000.0f;
    f32 maxFound = 0.0f;
    f32 dx;
    f32 dz;
    f32 ang; /* heading to the player, then reused for its distance */
    f32 ang2;
    s32 i;

    for (i = 0; i < 8; i++) {
        p = lbl_1_bss_36C[i];
        if (p != NULL) {
            if (p != exclude) {
                if (team == -1 || (u32)p->team == team) {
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


/* Scene object manager: clears the object table and spawns every description. */
void fn_1_A1D4(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M738DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_BD8;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_A2D8);
    lbl_1_bss_DD8[0] = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_6E0; desc->count != -1; desc++) {
        fn_1_A33C(objman, desc);
    }
    lbl_1_bss_BD4 = -1;
    fn_1_B38C(obj);
}

void fn_1_A2D4(void)
{
}

void fn_1_A2D8(OMOBJ *obj)
{
    s32 *data = obj->data;

    data[0] = 0;
    obj->objFunc = fn_1_A304;
}

void fn_1_A304(OMOBJ *obj)
{
    void *data = obj->data;

    fn_1_B430(obj);
}

/* Creates the scene objects of one description. */
void fn_1_A33C(HUPROCESS *objman, M738DESC *desc)
{
    OMOBJ *obj;
    s32 model;
    M738SCENE *scene;
    M738SCENE *scene2;
    M738MOT *mot;
    s32 i;
    s32 j;
    s32 dataNum;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 6, 0, desc->func);
        fn_1_A594(obj);
        scene = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M738SCENE), HU_MEMNUM_OVL);
        obj->data = scene;
        memset(scene, 0, sizeof(M738SCENE));
        obj->stat |= 0x100;
        scene2 = scene;
        scene->desc = desc;
        scene->index = desc->id + i;
        scene2->motion = -1;
        for (j = 0; j < 1; j++) {
            obj->mdlId[j] = -1;
        }
        for (j = 0; j < 6; j++) {
            obj->mtnId[j] = -1;
        }
        if (desc->dataNum >= 0) {
            if (desc->type != 0) {
                model = fn_1_4B64(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 6; j++, mot++) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = fn_1_4C6C(model, dataNum);
                }
            }
        }
        if (desc->pos != NULL) {
            scene2->pos = *desc->pos;
        }
        scene->startPos = scene2->pos;
        scene2->rot.y = desc->rotY;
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

void fn_1_A594(OMOBJ *obj)
{
    OMOBJ **p = lbl_1_bss_BD8;
    s32 i;

    for (i = 0; i < 0x80; i++, p++) {
        if (*p == NULL) {
            *p = obj;
            break;
        }
    }
}


s32 fn_1_4B64(s32 dataNum)
{
    s32 slot;
    s32 model;

    slot = fn_1_4AE0(dataNum);
    if (slot >= 0) {
        model = lbl_1_bss_D0[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_D0[slot] = model;
            return model;
        }
        return Hu3DModelLink(model);
    }
    return -1;
}


s32 fn_1_4C6C(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;

    slot = fn_1_4AE0(dataNum);
    if (slot >= 0) {
        motion = lbl_1_bss_D0[slot];
        if (motion == -1) {
            motion = (s16)Hu3DJointMotion((s16)model, HuDataSelHeapReadNum(dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            lbl_1_bss_D0[slot] = motion;
            return motion;
        }
        return motion;
    }
    return -1;
}


/* Finds the scene object with the given kind and index. */
OMOBJ *fn_1_A5E8(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **p;
    M738SCENE *scene;
    s32 i;

    p = lbl_1_bss_BD8;
    for (i = 0; i < 0x80; i++, p++) {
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

/* Returns 1 when the current motion of the scene object has finished. */
typedef struct M738Trk_s {
    /* 0x00 */ s32 state;
    /* 0x04 */ s32 racerNo;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ Vec *pos;
    /* 0x14 */ void *data;
} M738TRK;
typedef struct M738Racer_s {
    /* 0x000 */ M738BODY body;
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
    /* 0x194 */ s32 unk194;
    /* 0x198 */ u8 unk198[0x1AC - 0x198];
    /* 0x1AC */ s32 motionEnd;
    /* 0x1B0 */ u8 unk1B0[0x1B4 - 0x1B0];
    /* 0x1B4 */ s32 unk1B4;
    /* 0x1B8 */ u32 attr;
    /* 0x1BC */ s32 unk1BC;
    /* 0x1C0 */ u8 unk1C0[0x1C4 - 0x1C0];
    /* 0x1C4 */ f32 unk1C4;
    /* 0x1C8 */ f32 unk1C8;
    /* 0x1CC */ s32 timerA;
    /* 0x1D0 */ s32 unk1D0;
    /* 0x1D4 */ s32 unk1D4;
    /* 0x1D8 */ Vec savePos;
    /* 0x1E4 */ M738TRK trk;
    /* 0x1FC */ M738PARAMS params;
    /* 0x234 */ s32 playerNo;
    /* 0x238 */ s32 charNo;
    /* 0x23C */ s32 state;
    /* 0x240 */ u8 unk240[0x248 - 0x240];
    /* 0x248 */ s32 flag248;
} M738RACER;
s32 fn_1_A7D0(OMOBJ *obj)
{
    M738RACER *racer = obj->data;
    M738RACER *racer2 = racer;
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

void fn_1_A864(OMOBJ *obj)
{
    M738SCENE *scene = obj->data;
    M738SCENE *scene2 = scene;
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
    scene->state++;
}

void fn_1_A940(OMOBJ *obj)
{
}

void fn_1_A944(OMOBJ *obj)
{
    volatile void *data = obj->data;
    s32 model = *obj->mdlId;

    lbl_1_bss_BD4 = model;
    obj->objFunc = fn_1_A980;
}

/* Signal object: plays its motion in sections and raises the ready flags 0, 1 and 3. */
void fn_1_A980(OMOBJ *obj)
{
    M738SCENE *scene = obj->data;
    s32 model = *obj->mdlId;
    f32 t;

    if (fn_1_F24(7) != 0) {
        Hu3DModelAttrSet(model, 0x40000002);
        Hu3DMotionTimeSet(model, 0.0f);
    } else if (scene->introDone == 0) {
        f32 limit = 240.0f;
        t = Hu3DMotionTimeGet(model);
        if (t >= limit) {
            f32 end = 357.0f;
            Hu3DMotionStartEndSet(model, limit, end);
            scene->introDone = 1;
        }
    }
    switch (scene->step) {
        case 0:
            scene->step++;
            scene->timer = 0;
            scene->se = HuAudFXPlay(0x614);
        case 1:
            if (Hu3DMotionTimeGet(model) < 180.0) {
                break;
            }
            scene->step++;
            scene->timer = 0;
            fn_1_F3C(0);
        case 2:
            if (++scene->timer < 6.0) {
                break;
            }
            scene->step++;
            scene->timer = 0;
            fn_1_F3C(1);
        case 3:
            if (++scene->timer < 18.0) {
                break;
            }
            scene->step++;
            scene->timer = 0;
            fn_1_F3C(3);
        case 4:
            if (fn_1_F24(6) != 0 && scene->se != -1) {
                HuAudFXStop(scene->se);
                scene->se = -1;
            }
            break;
    }
}

void fn_1_ABF4(OMOBJ *obj)
{
    M738SCENE *scene = obj->data;
    s32 model = *obj->mdlId;

    switch (scene->step) {
        case 0:
            scene->step++;
            Hu3DModelAttrSet(model, 0x40000002);
            Hu3DMotionTimeSet(model, 0.0f);
        case 1:
            if (lbl_1_bss_BB0[scene->index] == 0) {
                break;
            }
            scene->step++;
            Hu3DModelAttrReset(model, 0x40000002);
            HuAudFXPlay(lbl_1_data_898[scene->index]);
        case 2:
            if (Hu3DMotionEndCheck(model) == 0) {
                break;
            }
            scene->step--;
            lbl_1_bss_BB0[scene->index] = 0;
            Hu3DModelAttrSet(model, 0x40000002);
            Hu3DMotionTimeSet(model, 0.0f);
            break;
    }
}


/* Starts a motion of a scene object, shifting from the current one when possible. */
void fn_1_A670(OMOBJ *obj, s32 motion)
{
    M738SCENE *scene = obj->data;
    M738SCENE *scene2 = scene;
    M738MOT *m;
    u32 attr;
    s32 model;
    s32 mot;

    if (motion == -1) {
        scene2->motion = -1;
    } else if (scene2->motion != motion && motion < 6) {
        mot = obj->mtnId[motion];
        scene->state = 0;
        scene2->unk13C = 0;
        if (mot == -1) {
            scene2->motion = -1;
        } else {
            m = &scene->desc->motions[motion];
            attr = m->attr;
            model = *obj->mdlId;
            if (scene2->motion < 0 || 0.0 == m->speed || fn_1_F24(8) != 0) {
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
            scene2->motion = motion;
        }
    }
}


/* Lever object: waits for its team flag, runs its motion and sounds, reports through bss_BBC. */
void fn_1_AD44(OMOBJ *obj)
{
    M738SCENE *scene = obj->data;
    s32 model = *obj->mdlId;

    switch (scene->step) {
        case 0:
            scene->step++;
            Hu3DModelAttrSet(model, 0x40000002);
            Hu3DMotionTimeSet(model, 0.0f);
        case 1:
            if ((void *)lbl_1_bss_BBC[scene->index] == NULL) {
                break;
            }
            scene->step++;
            scene->timer = 0;
        case 2:
            if (++scene->timer < 48.0) {
                break;
            }
            scene->step++;
            Hu3DModelAttrReset(model, 0x40000002);
        case 3:
            if (fn_1_F24(7) == 0 && Hu3DMotionEndCheck(model) == 0) {
                break;
            }
            Hu3DModelAttrSet(model, 0x40000002);
            Hu3DMotionTimeSet(model, 0.0f);
            scene->step++;
        case 4:
            if (fn_1_F98() < 120.0) {
                break;
            }
            if (fn_1_F24(7) != 0) {
                break;
            }
            lbl_1_bss_BBC[scene->index] = 0;
            scene->step = 1;
            break;
    }
}

/* Gauge object: fills a value (scene->gauge) and reports it with fn_1_D224. */
void fn_1_AF40(OMOBJ *obj)
{
    M738SCENE *scene = obj->data;

    switch (scene->step) {
        case 0:
            scene->step++;
            scene->timer = 0;
            scene->gauge = 0.0f;
            scene->se = -1;
        case 1:
            if (fn_1_F24(0) == 0) {
                break;
            }
            scene->step++;
            scene->timer = 0;
            scene->se = HuAudFXPlay(0x615);
        case 2:
            scene->gauge += 0.1;
            if (scene->gauge > 1.0) {
                scene->gauge = 1.0f;
            }
            if (++scene->timer < 30.0) {
                break;
            }
            scene->step++;
        case 3:
            scene->gauge = scene->gauge + 0.02 * (0.5 - scene->gauge);
            if (fn_1_F24(6) == 0) {
                break;
            }
            scene->step++;
            scene->gauge = 0.0f;
            if (scene->se != -1) {
                HuAudFXStop(scene->se);
                scene->se = -1;
            }
            break;
    }
    fn_1_D224(scene->gauge);
}


/* Builds the wall segments (4 sets of paths, mirrored) and registers them with the collision manager. */
void fn_1_B114(OMOBJ *obj)
{
    M738WALL *w = (M738WALL *)lbl_1_bss_430;

    memset(w, 0, sizeof(lbl_1_bss_430));
    w->d = lbl_1_rodata_358;
    fn_1_FA38(w++);
    w->d = lbl_1_rodata_358;
    w->d.id++;
    w->d.pts = lbl_1_data_BA0;
    fn_1_FA38(w++);
    w->d = lbl_1_rodata_3B8;
    fn_1_FA38(w++);
    w->d = lbl_1_rodata_3B8;
    w->d.id++;
    w->d.pts = lbl_1_data_F00;
    fn_1_FA38(w++);
    w->d = lbl_1_rodata_418;
    fn_1_FA38(w++);
    w->d = lbl_1_rodata_418;
    w->d.id++;
    w->d.pts = lbl_1_data_FC0;
    fn_1_FA38(w++);
    w->d = lbl_1_rodata_478;
    fn_1_FA38(w++);
    w->d = lbl_1_rodata_478;
    w->d.id++;
    w->d.pts = lbl_1_data_1080;
    fn_1_FA38(w++);
    obj->objFunc = fn_1_B388;
}


void fn_1_B388(OMOBJ *obj)
{
}

void fn_1_B38C(OMOBJ *obj)
{
    s32 i;

    lbl_1_bss_BD0 = -1;
    lbl_1_bss_BB8 = 1;
    for (i = 0; i < 3; i++) {
        lbl_1_bss_BC4[i] = 0;
    }
    for (i = 0; i < 2; i++) {
        lbl_1_bss_BBC[i] = 0;
        lbl_1_bss_BB0[i] = 0;
    }
}

void fn_1_B430(OMOBJ *obj)
{
}


/* Bumper object setup: registers a collision body for it. */
void fn_1_B434(OMOBJ *obj)
{
    M738SCENE *scene = obj->data;
    M738SCENE *scene2 = scene;
    s32 model;
    M738BODY *body;

    model = *obj->mdlId;
    lbl_1_bss_BC4[scene->index] = (s32)obj;
    scene2->camMask = fn_1_F74(0);
    body = (M738BODY *)scene2;
    body->active = 0;
    body->mask = fn_1_F80(0) | 0x200 | 0x40;
    body->type = 1;
    body->id = scene->index;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_C3A8;
    body->hit = fn_1_C33C;
    body->pos = &scene2->pos;
    body->vel = &scene2->vel;
    body->lastPos = scene2->pos;
    body->radius = 80.0f;
    body->unk4C = 0.0f;
    body->height = 30.0f;
    body->unk54 = 1.0f;
    fn_1_F9C0(body);
    obj->objFunc = fn_1_B57C;
}


/* Bumper object: waits for its side. Spins its model while moving. */
static f32 M738Wrap(f32 x)
{
    return fmod(x, 360.0);
}

void fn_1_B57C(OMOBJ *obj)
{
    M738SCENE *scene = obj->data;
    M738PLAYER *scene2 = (M738PLAYER *)scene;
    s32 model = *obj->mdlId;
    s32 arcLen = 60;
    s32 jumpHeight = 250;
    f32 t;
    f32 vx;
    f32 vz;
    f32 push;
    Vec burst;

    switch (scene->step) {
        case 0:
            scene->timer = 0;
            scene->gauge = 0.0f;
            scene->unk228 = 1.0f;
            scene->spinX = 0.0f;
            scene->spinZ = 0.0f;
            scene->unk2CC = 0;
            if (scene->index == 0) {
                scene->step = 2;
                scene->visible = 1;
                scene2->body.active = 1;
                break;
            }
            scene->step++;
            Hu3DModelAttrSet(model, 1);
            scene->visible = 0;
            break;
        case 1:
            if (scene->index < lbl_1_bss_BB8) {
                if (lbl_1_bss_BD0 == -1) {
                    scene->introDone = frand() & 1;
                } else {
                    scene->introDone = (lbl_1_bss_BD0 + 1) & 1;
                }
                scene->step = 5;
            }
            break;
        case 2:
            if (fn_1_F24(1) == 0) {
                break;
            }
            scene->step++;
            scene->timer = 0;
        case 3:
            t = (f32)scene2->timer * (1.0 / (f32)arcLen);
            if (t < 0.5) {
                if (scene->gauge < 25.0) {
                    scene->gauge += 2.0;
                }
                t = sin(M_PI * (180.0 * t) / 180.0);
            } else {
                t = 2.0 * (t - 0.5);
                t = 0.5 * (1.0 + cos(M_PI * (180.0 * t) / 180.0));
            }
            scene2->pos.y = t * (f32)jumpHeight;
            if (++scene2->timer < arcLen) {
                break;
            }
            scene->step++;
            scene->timer = 0;
            scene2->vel.y = -21.792555f;
            fn_1_F3C(2);
            scene->unk2CC = 1;
        case 4:
            if (fn_1_F24(7) != 0) {
                scene2->pos.x = 0.0f;
                scene2->pos.y = 0.0f;
                scene2->pos.z = 0.0f;
                scene2->vel.x = scene2->vel.y = scene2->vel.z = 0.0f;
                scene2->body.active = 0;
                if (scene->index != 0) {
                    Hu3DModelAttrSet(model, 1);
                }
                break;
            }
            if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
                scene2->vel.x *= 0.9;
                scene2->vel.z *= 0.9;
                break;
            }
            if (fabs(scene2->pos.x) > 806.0) {
                push = 1.0f / 6.0f;
                scene2->vel.x += scene2->pos.x >= 0.0 ? push : -push;
            }
            if (fabs(scene2->pos.x) > 980.0000000000001) {
                lbl_1_bss_BD0 = scene->introDone = scene2->pos.x >= 0.0 ? 0 : 1;
                fn_1_DC1C(scene->introDone, 1);
                lbl_1_bss_BB0[lbl_1_bss_BD0] = 1;
                scene->step++;
                scene->timer = 0;
                scene->unk2CC = 0;
                scene2->body.active &= ~1;
                Hu3DModelAttrSet(model, 1);
                scene->visible = 0;
                HuAudFXPlay(0x61C);
            }
            break;
        case 5:
            if (fn_1_F98() < 120.0) {
                break;
            }
            if (fn_1_F24(7) != 0) {
                break;
            }
            if ((void *)lbl_1_bss_BBC[scene->introDone] != NULL) {
                break;
            }
            lbl_1_bss_BBC[scene->introDone] = (s32)scene;
            scene->step++;
            scene->timer = 0;
        case 6:
            if (fn_1_F24(7) != 0) {
                break;
            }
            if (++scene->timer < 90) {
                break;
            }
            scene->step++;
            scene2->pos = lbl_1_data_10E8[scene->introDone];
            scene2->vel = lbl_1_data_1100[scene->introDone];
            scene2->body.mask &= ~0x40;
            scene2->body.lastPos = scene2->pos;
            scene2->body.unk54 = 0.0f;
            scene2->body.active |= 1;
            Hu3DModelAttrReset(model, 1);
            scene->visible = 1;
            HuAudFXPlay(lbl_1_data_10E0[scene->introDone]);
            break;
        case 7:
            scene2->vel.y = 1.0896277f;
            if (scene2->pos.z - 80.0 < -578.0) {
                break;
            }
            scene->step = 4;
            scene2->body.mask |= 0x40;
            scene2->body.unk54 = 1.0f;
            scene->unk2CC = 1;
            break;
    }
    if (scene->visible != 0) {
        scene2->rot.x = scene->gauge * sin(M_PI * scene->spinX / 180.0);
        scene2->rot.z = scene->gauge * sin(M_PI * scene->spinZ / 180.0);
        scene->gauge *= 0.95;
        scene->spinX = M738Wrap(3.0 + scene->spinX);
        scene->spinZ = M738Wrap(5.0 + scene->spinZ);
        vx = scene2->vel.x;
        vz = scene2->vel.z;
        push = sqrtf(vx * vx + vz * vz);
        scene2->rot.y += 0.03 * push * scene->unk228;
        if (fn_1_F24(2) != 0) {
            scene2->vel.x *= 0.995;
            scene2->vel.y -= 1.0896277777777779;
            scene2->vel.z *= 0.995;
            if (fn_1_F24(7) == 0) {
                push = 0.05f;
                vx = push * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                vz = push * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                if (fabs(scene2->pos.x) > 80.0) {
                    push *= 0.02;
                    vx += scene2->pos.x < 0.0 ? push : -push;
                }
                scene2->vel.x += vx;
                scene2->vel.z += vz;
            }
            PSVECAdd(&scene2->pos, &scene2->vel, &scene2->pos);
            if (scene2->pos.y < 10.0) {
                scene2->pos.y = 10.0f;
                if (scene2->vel.y < 0.0) {
                    scene2->vel.y = -0.3 * scene2->vel.y;
                    if (scene2->vel.y < 1.6666666666666667) {
                        scene2->vel.y = 0.0f;
                    }
                }
            }
        }
        if (PSVECMag(&scene2->vel) > 25.0) {
            burst = scene2->pos;
            push = 56.0f;
            burst.x += push * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
            burst.z += push * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
            fn_1_D254(&burst, &scene2->vel);
        }
    }
    fn_1_8B40(scene2);
}

/* Scene object whose rotation just wraps into 0..360. */
void fn_1_C3A8(OMOBJ *obj)
{
    M738SCENE *scene = obj->data;
    M738SCENE *scene2 = scene;
    s32 model = *obj->mdlId;
    f32 ang;
    f32 ang2;
    f32 ang3;

    ang = scene2->rot.y;
    ang2 = fmod(ang, 360.0);
    ang3 = ang2;
    scene2->rot.y = ang3;
    if (scene2->rot.y < 0.0) {
        scene2->rot.y += 360.0;
    }
    Hu3DModelPosSetV(model, &scene2->pos);
    Hu3DModelRotSetV(model, &scene2->rot);
}

s32 fn_1_C498(void)
{
    return lbl_1_bss_BD4;
}

/* Finds the nearest (or farthest) active bumper other than `exclude` within maxDist and a view cone of fov degrees around facing. */
M738SCENE *fn_1_C4A8(M738SCENE *exclude, Vec *from, f32 facing, f32 fov, f32 maxDist, s32 nearest)
{
    M738SCENE *nearestScene = NULL;
    M738SCENE *farScene = NULL;
    OMOBJ *obj;
    M738SCENE *scene2;
    M738SCENE *scene;
    f32 minDist = 100000.0f;
    f32 maxFound = 0.0f;
    f32 dx;
    f32 dz;
    f32 ang;
    f32 ang2;
    s32 i;

    for (i = 0; i < 3; i++) {
        obj = (OMOBJ *)lbl_1_bss_BC4[i];
        if (obj != NULL) {
            scene = obj->data;
            if (scene != NULL && scene->unk2CC != 0) {
                scene2 = scene;
                if (scene2 != NULL && scene2 != exclude) {
                    dx = scene2->pos.x - from->x;
                    dz = scene2->pos.z - from->z;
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
                        nearestScene = scene2;
                    }
                    if (ang > maxFound) {
                        maxFound = ang;
                        farScene = scene2;
                    }
                }
            }
        }
    }
    if (nearest != 0) {
        return nearestScene;
    }
    return farScene;
}

void fn_1_C8C4(void)
{
}

void fn_1_C8C8(OMOBJ *obj)
{
    fn_1_CC38(obj);
}


/* Body hit callback: flips the direction of the scene object, then forwards. */
void fn_1_C33C(M738BODY *body, void *other)
{
    OMOBJ *obj = body->obj;
    M738SCENE *scene = obj->data;

    scene->unk228 *= -1.0;
    fn_1_856C(body, other);
}

/* Effect manager: creates the dust particle models (model 0: falling dust, model 1: puffs). */
void fn_1_C814(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    lbl_1_bss_DE4 = objman;
    obj = omAddObjEx(lbl_1_bss_DE4, 0x10, 2, 0, -1, fn_1_C8C8);
    lbl_1_bss_DE0 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_C8F0(obj);
    fn_1_CE34(obj);
}

void fn_1_C8F0(OMOBJ *obj)
{
    f32 *work = obj->data;
    ANIMDATA *anim;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 model;
    s32 i;

    *work = 0.0f;
    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x74000D, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0x400);
    obj->mdlId[0] = model;
    set = Hu3DData[model].hookData;
    Hu3DParticleColSet(model, 240, 240, 240);
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_CA20);
    Hu3DModelLayerSet(model, 5);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (i = 0; i < set->maxCnt; i++, p++) {
        p->time = -1;
        p->scale = 0.0f;
    }
}


/* Particle hook of model 0: grows and fades the falling dust. */
void fn_1_CA20(HU3D_MODEL *model, HU3D_PARTICLE *set, Mtx mtx)
{
    OMOBJ *obj = lbl_1_bss_DE0;
    f32 *work = obj->data;
    f32 intensity = *work;
    HU3D_PARTICLE_DATA *p = set->data;
    s32 alphaStart = (s32)(20.0 * intensity) + 20;
    s32 alphaStep = (s32)(4.0 * (1.0 - intensity)) + 5;
    s32 i;

    for (i = 0; i < set->maxCnt; i++, p++) {
        switch (p->time) {
            case 0:
                p->time++;
                p->scale = 40.0 + 10.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                p->zRot = 0.0f;
                p->color.a = alphaStart;
            case 1:
                p->scale += 4.0;
                p->zRot += 0.008726646192371845;
                p->color.a = p->color.a - alphaStep;
                if (p->color.a > 0xF0) {
                    p->time = -1;
                    p->scale = 0.0f;
                    break;
                }
                p->pos.y += p->accel.y;
                p->accel.y -= 1.0;
                break;
        }
    }
    DCStoreRangeNoSync(set->data, set->maxCnt * sizeof(HU3D_PARTICLE_DATA));
    PPCSync();
}

/* Spawns dust particles at random positions; the amount depends on the intensity in the work. */
void fn_1_CC38(OMOBJ *obj)
{
    f32 *work = obj->data;
    f32 intensity = *work;
    f32 rangeX = 800.0f;
    f32 rangeZ = 500.0f;
    f32 height = 10.0 + 20.0 * intensity;
    s32 count = (s32)(100.0 * intensity);
    Vec pos;
    Vec vel;
    s32 i;

    pos.x = 0.0f;
    pos.y = 0.0f;
    pos.z = 0.0f;
    vel.x = 0.0f;
    vel.y = 0.0f;
    vel.z = 0.0f;
    vel.y = height;
    for (i = 0; i < count; i++) {
        pos.x = rangeX * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
        pos.z = rangeZ * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
        fn_1_D164(&pos, &vel);
    }
}

void fn_1_CE34(OMOBJ *obj)
{
    ANIMDATA *anim;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s16 model;
    s32 i;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x74000C, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0x80);
    obj->mdlId[1] = model;
    set = Hu3DData[model].hookData;
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_CF40);
    Hu3DModelLayerSet(model, 5);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (i = 0; i < set->maxCnt; i++, p++) {
        p->time = -1;
        p->scale = 0.0f;
    }
}

/* Particle hook of model 1: puffs that drift and fade. */
void fn_1_CF40(HU3D_MODEL *model, HU3D_PARTICLE *set, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p = set->data;
    s32 alpha;
    s32 i;

    for (i = 0; i < set->maxCnt; i++, p++) {
        switch (p->time) {
            case 0:
                p->time++;
                p->vel.x = 2.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                p->vel.y = 5.0 + 2.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                p->vel.z = 2.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                p->color.r = 0xE0;
                p->color.g = 0xE0;
                p->color.b = 0x80;
                p->color.a = 0x80;
                p->scale = 150.0f;
            case 1:
                PSVECAdd(&p->vel, &p->pos, &p->pos);
                alpha = p->color.a;
                alpha -= 4;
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

/* Adds a dust particle to model 0 at pos with the given acceleration. */
void fn_1_D164(Vec *pos, Vec *accel)
{
    OMOBJ *obj = lbl_1_bss_DE0;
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

/* Same for model 1 (puffs). */
void fn_1_D254(Vec *pos, Vec *accel)
{
    OMOBJ *obj = lbl_1_bss_DE0;
    s16 model = obj->mdlId[1];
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


/* Sets the dust intensity (0..1). */
void fn_1_D224(f32 intensity)
{
    OMOBJ *obj = lbl_1_bss_DE0;
    f32 *work = obj->data;

    *work = intensity;
}


/* Score manager: one 0xC byte entry per team (score, display timer, digit sprites). */
void fn_1_D318(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x14, 0, 0, -1, fn_1_D3A4);
    lbl_1_bss_DE8 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x38, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x38);
}

void fn_1_D3A0(void)
{
}

void fn_1_D3A4(OMOBJ *obj)
{
    fn_1_D5F0(obj);
    obj->objFunc = fn_1_D3E0;
}

void fn_1_D3E0(OMOBJ *obj)
{
    fn_1_D418(obj);
    fn_1_D910(obj);
}


/* Score display: creates the digit sprites on the signal model and sets the digit banks (blinking after a change). */
#pragma dont_inline on
void fn_1_D418(OMOBJ *obj)
{
    M738SCOREWORK *work = obj->data;
    s32 model = fn_1_C498();
    M738SCORE *score;
    void *anim;
    s32 team;
    s32 digit;
    s32 flash;
    s32 value;
    s32 div;
    s32 bank;

    switch (work->state) {
        case 0:
            if (model < 0) {
                break;
            }
            work->state++;
            anim = HuDataSelHeapReadNum(0x74000E, 0x10000000, 2);
            for (team = 0; team < 2; team++) {
                score = &work->team[team];
                for (digit = 0; digit < 2; digit++) {
                    score->anim[digit] = Hu3DAnimCreate(anim, (s16)model, lbl_1_data_1144[team][digit]);
                    Hu3DAnimAttrSet(score->anim[digit], 1);
                }
            }
        case 1:
            for (team = 0; team < 2; team++) {
                score = &work->team[team];
                flash = 0;
                if (score->timer != 0) {
                    score->timer--;
                    if ((score->timer & 15) > 5) {
                        flash = 1;
                    }
                }
                value = score->value;
                div = 1;
                for (digit = 0; digit < 1; digit++) {
                    div *= 10;
                }
                for (digit = 0; digit < 2; digit++) {
                    if (digit < 1 && div > score->value) {
                        bank = 2;
                    } else {
                        bank = flash + (value / div) * 3;
                    }
                    Hu3DAnimBankSet(score->anim[digit], bank);
                    value %= div;
                    div /= 10;
                }
            }
            break;
    }
}
#pragma dont_inline reset


/* Game timer HUD setup: a score box with hours, minutes and seconds digits and two colon sprites. */
void fn_1_D5F0(OMOBJ *obj)
{
    M738SCOREWORK *work = obj->data;
    MGSCORE *score;
    ANIMDATA *digitAnim;
    s16 scoreBox;
    s16 spriteGroup;
    s32 i;

    work->timer = fn_1_FD4();
    work->scoreBox = scoreBox = MgScoreBoxCreate(0x88, 0x20);
    MgScoreBoxPosSet(scoreBox, lbl_1_data_1138.x, lbl_1_data_1138.y);
    MgScoreBoxDispSet(scoreBox, 0);
    score = MgScoreCreate(0xBA0019, -1, 1);
    work->hours = score;
    MgScoreDigitNumSet(score, 1);
    MgScoreDispOff(score);
    MgScorePosSet(score, lbl_1_data_1138.x - 48.0f, lbl_1_data_1138.y);
    MgScoreColorSet(score, 0xFF, 0xFF, 0xFF);
    MgScorePriSet(score, 0xA);
    score = MgScoreCreate(0xBA0019, -1, 1);
    work->minutes = score;
    MgScoreDigitNumSet(score, 2);
    MgScoreDispOff(score);
    MgScorePosSet(score, lbl_1_data_1138.x - 16.0f, lbl_1_data_1138.y);
    MgScoreColorSet(score, 0xFF, 0xFF, 0xFF);
    MgScorePriSet(score, 0xA);
    score = MgScoreCreate(0xBA0019, -1, 1);
    work->seconds = score;
    MgScoreDigitNumSet(score, 2);
    MgScoreDispOff(score);
    MgScorePosSet(score, 32.0f + lbl_1_data_1138.x, lbl_1_data_1138.y);
    MgScoreColorSet(score, 0xFF, 0xFF, 0xFF);
    MgScorePriSet(score, 0xA);
    spriteGroup = HuSprGrpCreate(2);
    work->spriteGroup = spriteGroup;
    HuSprGrpPosSet(spriteGroup, lbl_1_data_1138.x, lbl_1_data_1138.y);
    digitAnim = work->hours->digitAnim;
    HuSprGrpMemberSet(spriteGroup, 0, HuSprCreate(digitAnim, 0x32, 0xA));
    HuSprPosSet(spriteGroup, 0, -32.0f, 0.0f);
    HuSprColorSet(spriteGroup, 0, 0xFF, 0xFF, 0xFF);
    HuSprGrpMemberSet(spriteGroup, 1, HuSprCreate(digitAnim, 0x32, 0xB));
    HuSprPosSet(spriteGroup, 1, 16.0f, 0.0f);
    HuSprColorSet(spriteGroup, 1, 0xFF, 0xFF, 0xFF);
    for (i = 0; i < 2; i++) {
        HuSprAttrSet(spriteGroup, (s16)i, 1);
        HuSprAttrSet(spriteGroup, (s16)i, 4);
    }
}

/* Game timer HUD update: fades in at START, counts the own timer down in MAIN, fades out at 0 and shows h:mm:ss. */
void fn_1_D910(OMOBJ *obj)
{
    M738SCOREWORK *work = obj->data;
    s32 remaining;
    s16 spriteGroup;
    s32 i;
    s32 value;

    switch (work->hudState) {
        case 0:
            if (fn_1_F88() == 0) {
                break;
            }
            if (MgSeqModeGet() != MGSEQ_MODE_START) {
                break;
            }
            work->hudState++;
            work->alpha = 0.0f;
            MgScoreBoxDispSet(work->scoreBox, 1);
            MgScoreDispOn(work->hours);
            MgScoreDispOn(work->minutes);
            MgScoreDispOn(work->seconds);
            spriteGroup = work->spriteGroup;
            for (i = 0; i < 2; i++) {
                HuSprAttrReset(spriteGroup, (s16)i, 4);
            }
        case 1:
            if ((work->alpha += 0.1) < 1.0) {
                break;
            }
            work->hudState++;
            work->alpha = 1.0f;
        case 2:
            if (MgSeqModeGet() != MGSEQ_MODE_MAIN) {
                break;
            }
            work->hudState++;
        case 3:
            if (--work->timer > 0) {
                break;
            }
            work->hudState++;
        case 4:
            if ((work->alpha -= 0.1) <= 0.0) {
                work->hudState++;
                work->alpha = 0.0f;
                MgScoreBoxDispSet(work->scoreBox, 0);
                MgScoreDispOff(work->hours);
                MgScoreDispOff(work->minutes);
                MgScoreDispOff(work->seconds);
                spriteGroup = work->spriteGroup;
                for (i = 0; i < 2; i++) {
                    HuSprAttrSet(spriteGroup, (s16)i, 4);
                }
            }
            break;
        case 5:
            break;
    }
    MgScoreBoxTPLvlSet(work->scoreBox, work->alpha);
    MgScoreTPLvlSet(work->hours, work->alpha);
    MgScoreTPLvlSet(work->minutes, work->alpha);
    MgScoreTPLvlSet(work->seconds, work->alpha);
    spriteGroup = work->spriteGroup;
    for (i = 0; i < 2; i++) {
        HuSprTPLvlSet(spriteGroup, (s16)i, work->alpha);
    }
    remaining = work->timer;
    value = remaining / 3600;
    remaining -= value * 3600;
    MgScoreValueIntSet(work->hours, value);
    value = remaining / 60;
    MgScoreValueIntSet(work->minutes, value);
    value = remaining % 60;
    MgScoreValueIntSet(work->seconds, (value * 100) / 60);
}

/* Camera update hook: after the intro the camera view is replaced by the preset for the results. */
void fn_1_D78(OMOBJ *obj, s32 mask, s32 idx)
{
    s32 total = 60;
    M738CAMWORK *work = obj->data;
    M738CAM *cam = &work->cam[idx];
    OMCAMERAVIEW *view = &cam->view;
    OMCAMERAVIEW *viewEnd = &cam->viewEnd;

    switch (cam->step) {
        case 0:
            cam->step++;
            cam->timer = 0;
            cam->speed = 0.01f;
        case 1:
            if (fn_1_2EA8(mask) != 0) {
                break;
            }
            cam->step++;
            cam->timer = 0;
        case 2:
            if (fn_1_F24(5) == 0) {
                break;
            }
            cam->step++;
            cam->timer = 0;
        case 3:
            cam->step++;
            cam->timer = 0;
        case 4:
            if (fn_1_F24(7) == 0) {
                break;
            }
            cam->step++;
            cam->timer = 0;
            *view = lbl_1_data_0[2];
            break;
    }
}


s32 fn_1_2EA8(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_354;
    M738CAMWORK *work = obj->data;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if ((mask & bit) && work->cam[i].active != 0) {
            return 1;
        }
    }
    return 0;
}


/* Adds points to a team score (max 99) while the game is in the main mode. */
void fn_1_DC1C(s32 team, s32 points)
{
    OMOBJ *obj;
    M738SCORE *work;
    M738SCORE *score;

    if (MgSeqModeGet() == MGSEQ_MODE_MAIN) {
        obj = lbl_1_bss_DE8;
        work = obj->data;
        score = &work[team];
        points += score->value;
        if (points > 99) {
            points = 99;
        }
        score->value = points;
        score->timer = 90;
    }
}

s32 fn_1_DCA8(s32 team)
{
    OMOBJ *obj = lbl_1_bss_DE8;
    M738SCORE *work = obj->data;

    return work[team].value;
}

/* Returns the game timer (frames left) of the own timer. */
s32 fn_1_DCDC(void)
{
    OMOBJ *obj = lbl_1_bss_DE8;
    M738SCOREWORK *work = obj->data;

    return work->timer;
}

void fn_1_DD0C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x12, 0, 0, -1, fn_1_DD98);
    lbl_1_bss_DF0 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x7C, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x7C);
}

void fn_1_DD94(void)
{
}

void fn_1_DD98(OMOBJ *obj)
{
    fn_1_DDD4(obj);
    obj->objFunc = fn_1_DF8C;
}


/* Builds the collision map from the registered bodies and installs fn_1_F8B4 as every dynamic body's hit callback. */
void fn_1_DDD4(OMOBJ *obj)
{
    M738COLWORK *work = obj->data;
    s16 models[20];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M738COLACTOR *actor;
    M738COLPARAM *param;
    M738COLBODY *b;

    for (i = 0; i < 11; i++) {
        b = (M738COLBODY *)work->body[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            b->colId = nDyn++;
        }
    }
    for (i = 0; i < 20; i++) {
        b = (M738COLBODY *)work->wall[i];
        if (b != NULL && b->kind == 0xC) {
            models[nStatic] = b->model;
            b->meshId = nStatic++;
        }
    }
    ColMapInit(models, nStatic, nDyn);
    for (i = 0; i < 11; i++) {
        b = (M738COLBODY *)work->body[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            actor = ColMapActorGetSafe(b->colId);
            param = &b->param;
            param->unkC = actor->param.unkC;
            param->unk1C = actor->param.unk1C;
            param->unk20 = actor->param.unk20;
            param->hit = fn_1_F8B4;
            param->body = b;
            ColMapActorParamSet(param, b->colId);
        }
    }
    for (i = 0; i < 20; i++) {
        b = (M738COLBODY *)work->wall[i];
        if (b != NULL && b->kind == 0xC) {
            ColMapMaskSet(b->meshId, b->mask);
        }
    }
}


/* Dynamic body with the contact fields at 0xB0: the object it stands on and the previous frame's. */
typedef struct M738BodyExt_s {
    /* 0x00 */ M738BODY body;
    /* 0x58 */ s32 unk58;
    /* 0x5C */ u8 unk5C[4];
    /* 0x60 */ s32 colEnable; /* has a ColMap actor */
    /* 0x64 */ s32 colId;
    /* 0x68 */ u8 unk68[0xB0 - 0x68];
    /* 0xB0 */ OMOBJ *hitObj;
    /* 0xB4 */ OMOBJ *ground;
} M738BODYEXT;

/* Floating point classification (NaN and infinity checks of the position). */
#define M738_HI(x) (*(int *)&(x))

inline s32 M738FpClassify(f32 value)
{
    switch (M738_HI(value) & 0x7F800000) {
    case 0x7F800000:
        if ((M738_HI(value) & 0x007FFFFF) != 0) {
            return 1;
        }
        return 2;
    case 0:
        if ((M738_HI(value) & 0x007FFFFF) != 0) {
            return 5;
        }
        return 3;
    }
    return 4;
}

#define M738_ISNAN(x) (M738FpClassify(x) == 1)
#define M738_ISINF(x) (M738FpClassify(x) == 2)

static inline s32 M738PosInvalid(Vec *pos)
{
    return M738_ISNAN(pos->x) || M738_ISINF(pos->x) || M738_ISNAN(pos->y) || M738_ISINF(pos->y)
        || M738_ISNAN(pos->z) || M738_ISINF(pos->z);
}

typedef struct M738BodySlots_s {
    M738BODYEXT *dyn[11];
    M738BODYEXT *stat[20];
} M738BODYSLOTS;

extern void fn_800821B0(void);
extern void ColMapActorExec(void);
extern void ColMapActorPosSet(Vec *pos, s32 id);
extern void ColMapActorPosGet(Vec *pos, s32 id);
extern s32 fn_1_E7A8(M738BODY *a, M738BODY *b);
extern s32 fn_1_EB90(M738BODY *body, struct M738Ring_s *ring);
extern s32 fn_1_EE70(M738BODYEXT *ext, struct M738WallView_s *wall);

/* Collision manager update: steps ColMap actors, then tests dynamic bodies against each other, rings and walls. */
void fn_1_DF8C(OMOBJ *obj)
{
    M738BODYSLOTS *work;
    M738BODYEXT *first;
    M738BODYEXT *second;
    M738BODYEXT *ext;
    M738BODYEXT *hdr1;
    M738BODYEXT *hdr2;
    Vec *pos;
    u32 mask;
    s32 i;
    s32 j;

    work = obj->data;
    for (i = 0; i < 11; i++) {
        first = work->dyn[i];
        if (first != NULL) {
            if (first->body.kind == 0) {
                first->hitObj = NULL;
                first->unk58 = 0;
            }
        }
    }
    for (j = 0; j < 20; j++) {
        second = work->stat[j];
        if (second != NULL) {
            hdr2 = second;
            hdr2->body.status = 0;
        }
    }
    fn_800821B0();
    for (i = 0; i < 11; i++) {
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
    for (i = 0; i < 11; i++) {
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
    for (i = 0; i < 11; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if ((hdr1->body.active & 1U) == 0 || hdr1->body.kind != 0) {
            continue;
        }
        for (j = i + 1; j < 11; j++) {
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
                fn_1_E7A8(&first->body, &second->body);
            }
        }
        if ((hdr1->body.active & 2U) != 0) {
            continue;
        }
        for (j = 0; j < 20; j++) {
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
                if (fn_1_EB90(&first->body, (struct M738Ring_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 11:
                if (fn_1_EE70(first, (struct M738WallView_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            }
        }
    }
    for (i = 0; i < 11; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if (hdr1->body.kind == 0) {
            ext = first;
            pos = ext->body.pos;
            if (M738PosInvalid(pos)) {
                *ext->body.pos = ext->body.lastPos;
            }
        }
        if (hdr1->body.update != NULL) {
            ((void (*)(OMOBJ *))hdr1->body.update)(hdr1->body.obj);
        }
        if (hdr1->body.kind == 0) {
            ext = first;
            ext->body.lastPos = *ext->body.pos;
            ext->ground = ext->hitObj;
        }
    }
}

typedef void (*M738HITFUNC)(M738BODY *self, M738BODY *other);

/* Pushes two overlapping dynamic bodies apart in XZ (spheres of radius body.radius) and calls their hit callbacks. */
s32 fn_1_E7A8(M738BODY *a, M738BODY *b)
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
        a->unk3C = *a->vel;
        b->unk3C = *b->vel;
        if (a->hit != NULL) {
            ((M738HITFUNC)a->hit)(a, b);
        }
        if (b->hit != NULL) {
            ((M738HITFUNC)b->hit)(b, a);
        }
        return 1;
    }
    return 0;
}

/* Circular boundary (kind 0xB body): center at 0x24, radius at 0x30, dir 0 keeps bodies outside, else inside. */
typedef struct M738Ring_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M738RING;

/* Pushes a body back onto the ring boundary when it crosses it, and calls its hit callback. */
s32 fn_1_EB90(M738BODY *body, M738RING *ring)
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
            ((void (*)(M738BODY *, M738BODY *))body->hit)(body, (M738BODY *)ring);
        }
        return 1;
    }
    return 0;
}

/* Wall body (view): obj at 0x14, mode at 0x24 (1 = conveyor), scale at 0x30, surface velocity at 0x54. */
typedef struct M738WallView_s {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 mode;
    /* 0x28 */ u8 unk28[0x30 - 0x28];
    /* 0x30 */ f32 scale;
    /* 0x34 */ u8 unk34[0x54 - 0x34];
    /* 0x54 */ Vec surfVel;
} M738WALLVIEW;


extern s32 fn_1_F01C(M738BODY *body, struct M738Path_s *path);

/* Tests a body against a wall; if it was resting on something, retries a step lower. On a hit applies the
 * conveyor velocity and calls the body's hit callback. */
s32 fn_1_EE70(M738BODYEXT *ext, M738WALLVIEW *wall)
{
    s32 hit;
    f32 vy;
    Vec save;

    hit = fn_1_F01C(&ext->body, (struct M738Path_s *)wall);
    if (hit == 0 && ext->hitObj == NULL && wall->mode != 1) {
        vy = (ext->body.vel != NULL) ? ext->body.vel->y : 0.0;
        if (vy <= 0.0 && ext->ground != NULL) {
            save = *ext->body.pos;
            ext->body.pos->y -= 10.0;
            hit = fn_1_F01C(&ext->body, (struct M738Path_s *)wall);
            if (hit == 0) {
                *ext->body.pos = save;
            }
        }
    }
    if (hit != 0) {
        if (0.0 != wall->scale) {
            PSVECScale(&wall->surfVel, ext->body.vel, wall->scale);
        }
        if (ext->body.hit != NULL) {
            ((M738HITFUNC)ext->body.hit)(&ext->body, (M738BODY *)wall);
        }
    }
    return hit;
}


/* Wall path body (view): the axis pair is chosen by `axis` (tables lbl_1_data_1168/1174). */
typedef struct M738Path_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ s32 axis;
    /* 0x28 */ s32 ready; /* segments precomputed */
    /* 0x2C */ s32 loop;
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ M738PATHSEG *seg;
    /* 0x38 */ s32 count;
    /* 0x3C */ Vec contact; /* last contact point on the wall */
    /* 0x48 */ Vec push; /* total displacement applied to the body */
    /* 0x54 */ Vec surfVel; /* body velocity reflected into wall space */
} M738PATH;

extern void fn_1_F6DC(M738PATH *path);

/* Pushes a body out of every segment of a wall path (a thick line of the body's radius). Records the push,
 * the contact point and the reflected velocity in the path; returns 1 if any segment was hit. */
s32 fn_1_F01C(M738BODY *body, M738PATH *path)
{
    s32 ax1 = lbl_1_data_1168[path->axis];
    s32 ax2 = lbl_1_data_1174[path->axis];
    s32 i;
    s32 hit;
    f32 *pos;
    f32 *oldPos;
    f32 *vel;
    f32 *surf;
    f32 *contact;
    f32 *pushp;
    M738PATHSEG *seg;
    M738PATHSEG *next;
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
    hit = 0;

    if (path->ready == 0) {
        fn_1_F6DC(path);
        path->ready = 1;
    }
    pos = &body->pos->x;
    oldPos = &body->lastPos.x;
    prev = *body->pos;
    path->push.x = 0.0f;
    path->push.y = 0.0f;
    path->push.z = 0.0f;
    pushp = &path->push.x;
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
        if (seg->next != 0) {
            next = seg + 1;
        } else {
            next = path->seg;
        }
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
        dx = vel[ax1];
        dz = vel[ax2];
        u = dx * seg->cosA - dz * seg->sinA;
        v = dx * seg->sinA + dz * seg->cosA;
        u = -u;
        surf[ax1] = u * seg->cosB - v * seg->sinB;
        surf[ax2] = u * seg->sinB + v * seg->cosB;
        hit = 1;
    }
    return hit;
}

void fn_1_F6DC(M738PATH *path)
{
    s32 ax1 = lbl_1_data_1168[path->axis];
    s32 ax2 = lbl_1_data_1174[path->axis];
    s32 done = 0;
    s32 wrapped = 0;
    M738PATHSEG *seg;
    M738PATHSEG *next;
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
void fn_1_F8B4(M738COLACTOR *actor, M738COLBODY *arg)
{
    M738COLBODY *body = arg;
    OMOBJ *obj;
    M738COLWORK *work;
    M738HIT *hit;
    M738COLBODY *st;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_DF0;
        work = obj->data;
        hit = &actor->hit[actor->hitIdx];
        for (i = 0; i < 20; i++) {
            st = (M738COLBODY *)work->wall[i];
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

/* Collision manager (bodies 0..10 and walls 11..30). */
s32 fn_1_F9C0(M738BODY *body)
{
    OMOBJ *obj = lbl_1_bss_DF0;
    M738COLWORK *work = obj->data;
    M738BODY **slot = work->body;
    s32 i;

    for (i = 0; i < 11; i++, slot++) {
        if (*slot == NULL) {
            *slot = body;
            return i;
        }
    }
    return -1;
}

s32 fn_1_FA38(M738WALL *wall)
{
    OMOBJ *obj = lbl_1_bss_DF0;
    M738COLWORK *work = obj->data;
    M738WALL **slot = work->wall;
    s32 i;

    for (i = 0; i < 20; i++, slot++) {
        if (*slot == NULL) {
            *slot = wall;
            return i + 11;
        }
    }
    return -1;
}

void fn_1_FAB0(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_DF0;
    M738COLWORK *work = obj->data;

    if (idx >= 0) {
        if (idx < 11) {
            work->body[idx] = NULL;
        }
        idx -= 11;
        if (idx < 20) {
            work->wall[idx] = NULL;
        }
    }
}

void *fn_1_FB14(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_DF0;
    M738COLWORK *work = obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 11) {
        return work->body[idx];
    }
    idx -= 11;
    if (idx < 20) {
        return work->wall[idx];
    }
    return NULL;
}

/* Finds the wall with the given type and id. */
M738WALL *fn_1_FB84(u32 type, s32 id)
{
    OMOBJ *obj;
    M738COLWORK *work;
    M738WALL *slot;
    M738WALL *wall;
    s32 i;

    if (lbl_1_bss_DF0 != NULL) {
        obj = lbl_1_bss_DF0;
        work = obj->data;
        for (i = 0; i < 20; i++) {
            slot = work->wall[i];
            if (slot != NULL) {
                wall = slot;
                if (wall->d.type == type && wall->d.id == id) {
                    return slot;
                }
            }
        }
    }
    return NULL;
}


#define M738_CLAMP01(x) (0.0f > (1.0f < (x) ? 1.0f : (x)) ? 0.0f : (1.0f < (x) ? 1.0f : (x)))

/* Closest points of two segments when the unclamped solution leaves a segment: clamps the ratios one segment at a time. */
void fn_1_5FFC(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest)
{
    if ((firstRatio < 0.0f || firstRatio > 1.0f) && (secondRatio < 0.0f || secondRatio > 1.0f)) {
        firstRatio = M738_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_5948(secondStart, secondDirection, firstClosest, 1, secondClosest, &secondRatio);
        if (secondRatio < 0.0f || secondRatio > 1.0f) {
            secondRatio = M738_CLAMP01(secondRatio);
            PSVECScale(secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            fn_1_5948(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
            fn_1_5948(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
        }
    } else if (firstRatio < 0.0f || firstRatio > 1.0f) {
        firstRatio = M738_CLAMP01(firstRatio);
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_5948(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
    } else if (secondRatio < 0.0f || secondRatio > 1.0f) {
        secondRatio = M738_CLAMP01(secondRatio);
        PSVECScale(secondDirection, secondClosest, secondRatio);
        PSVECAdd(secondClosest, secondStart, secondClosest);
        fn_1_5948(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
    }
}
