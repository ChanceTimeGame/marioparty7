#ifndef M774DLL_H
#define M774DLL_H

/* MATCH HACK */
#define HuSprTexLoad HuSprTexLoad_s16MapId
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
#undef HuSprTexLoad
void HuSprTexLoad(ANIMDATA *anim, s16 bmpNo, GXTexMapID texMapId, GXTexWrapMode wrapS, GXTexWrapMode wrapT, GXTexFilter filter);

/*
 * m774: single-player race. The human player (racer 0) races one CPU racer along +Z.
 * The first racer whose Z reaches 10450 wins (fn_1_798). The result is lbl_1_bss_1E8[racer]
 * (-1 = no win, else the racer's value from lbl_1_bss_1C8). If racer 0 won, fn_1_BDC adds 10
 * to GwPlayer[0].unk32 unless flag 0x10010 is set. MgSeqWinSet is never used.
 */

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
    /* 0x98 */ s32 state; /* update hook state machine */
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

typedef void (*M774HITFUNC)(M774BODY *self, M774BODY *other);

/* Per character tuning, copied from lbl_1_data_1DC. */
typedef struct M774Params_s {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 height;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ s32 motIdle;
    /* 0x18 */ s32 motWalk;
    /* 0x1C */ f32 walkSpeed;
    /* 0x20 */ s32 motRun;
    /* 0x24 */ f32 runSpeed;
    /* 0x28 */ s32 motHit;
    /* 0x2C */ s32 motWin;
    /* 0x30 */ s32 motLose;
    /* 0x34 */ s32 unk34;
} M774PARAMS; /* size 0x38 */

/* Racer work (human player and CPU), 0x1F4 bytes. */
typedef struct M774Racer_s {
    /* 0x000 */ M774BODY body;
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
    /* 0x150 */ Vec savePos;
    /* 0x15C */ s32 iscom;
    /* 0x160 */ s32 dif;
    /* 0x164 */ s32 unk164;
    /* 0x168 */ s32 comTimer;
    /* 0x16C */ f32 comDir;
    /* 0x170 */ f32 comSpeed;
    /* 0x174 */ Vec aim;

    /* 0x180 */ s32 unk180;
    /* 0x184 */ u8 unk184[0x18C - 0x184];
    /* 0x18C */ s32 motionEnd;
    /* 0x190 */ u32 attr;
    /* 0x194 */ s32 timerA;
    /* 0x198 */ s32 timerB;
    /* 0x19C */ f32 stepDist;
    /* 0x1A0 */ f32 dust;
    /* 0x1A4 */ M774PARAMS params;
    /* 0x1DC */ s32 playerNo;
    /* 0x1E0 */ s32 charNo;
    /* 0x1E4 */ s32 state;
    /* 0x1E8 */ s32 unk1E8[2];
    /* 0x1F0 */ s32 flag1F0;
} M774RACER; /* size 0x1F4 */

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

typedef struct M774Lane_s M774LANE;

/* Scene object work, 0x2B8 bytes. */
typedef struct M774Scene_s {
    /* 0x000 */ u8 unk0[0x100];
    /* 0x100 */ u32 camMask;
    /* 0x104 */ Vec pos;
    /* 0x110 */ u8 unk110[0x11C - 0x110];
    /* 0x11C */ Vec rot;
    /* 0x128 */ u8 unk128[0x138 - 0x128];
    /* 0x138 */ s32 motion;
    /* 0x13C */ s32 unk13C;
    /* 0x140 */ u8 unk140[0x180 - 0x140];
    /* 0x180 */ s32 unk180;
    /* 0x184 */ u8 unk184[0x190 - 0x184];
    /* 0x190 */ u32 attr;
    /* 0x194 */ u8 unk194[0x1DC - 0x194];
    /* 0x1DC */ M774DESC *desc;
    /* 0x1E0 */ s32 index;
    /* 0x1E4 */ s32 unk1E4;
    /* 0x1E8 */ Vec startPos;
    /* 0x1F4 */ u8 unk1F4[0x1F8 - 0x1F4];
    /* 0x1F8 */ s32 cpuState;
    /* 0x1FC */ u8 unk1FC[0x200 - 0x1FC];
    /* 0x200 */ s32 timer;
    /* 0x204 */ u8 unk204[0x218 - 0x204];
    /* 0x218 */ f32 angA;
    /* 0x21C */ f32 unk21C;
    /* 0x220 */ f32 angB;
    /* 0x224 */ u8 unk224[0x2B0 - 0x224];
    /* 0x2B0 */ M774LANE *lanes;
    /* 0x2B4 */ s32 shadowOn;
} M774SCENE; /* size 0x2B8 */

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
    /* 0x34 */ f32 zRot;
    /* 0x38 */ Vec pos;
    /* 0x44 */ GXColor color;
} M774PTCL; /* size 0x48 */

typedef struct M774PtclSet_s {
    /* 0x00 */ u8 unk0[0x30];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M774PTCL *data;
} M774PTCLSET;

/* Per camera texture projection state: four texture matrices and the water scroll offsets. */
typedef struct M774GxCam_s {
    /* 0x00 */ Mtx mtxScale;
    /* 0x30 */ Mtx mtxNoise;
    /* 0x60 */ Mtx mtxA;
    /* 0x90 */ Mtx mtxB;
    /* 0xC0 */ f32 scrollX;
    /* 0xC4 */ f32 scrollZ;
} M774GXCAM; /* size 0xC8 */

/* Screen copy texture used by the heat haze effect (water). */
typedef struct M774FxTex_s {
    /* 0x00 */ GXTexObj obj;
    /* 0x20 */ void *img;
    /* 0x24 */ ANIMDATA *texA;
    /* 0x28 */ ANIMDATA *texB;
    /* 0x2C */ M774GXCAM cam[2];
} M774FXTEX; /* size 0x1BC */

/* One fx particle (ground quad), 0x20 bytes: half size is size * scale, scale grows by growth each frame. */
typedef struct M774FxPtcl_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ GXColor color;
    /* 0x08 */ f32 size;
    /* 0x0C */ f32 growth;
    /* 0x10 */ f32 scale;
    /* 0x14 */ Vec pos;
} M774FXPTCL;

/* Effect manager work (bss_15F8), 0xBC4 bytes. */
typedef struct M774FxWork_s {
    /* 0x000 */ ANIMDATA *anim;
    /* 0x004 */ M774FXPTCL ptcl[0x50];
    /* 0xA04 */ s32 enable;
    /* 0xA08 */ M774FXTEX tex;
} M774FXWORK; /* size 0xBC4 */

void fn_1_390(s16 mode, s16 frame);
void fn_1_3CC(s16 mode, s16 frame);
void fn_1_6EC(s16 mode, s16 frame);
void fn_1_798(s16 mode, s16 frame);
void fn_1_934(s16 mode, s16 frame);
void fn_1_9EC(s16 mode, s16 frame);
void fn_1_BDC(s16 mode, s16 frame);
void fn_1_CC8(s16 mode, s16 frame);
void fn_1_D38(s16 mode, s16 frame);
s32 fn_1_74C(s16 mode, s16 frame);
s32 fn_1_D60(s16 mode, s16 frame);
void fn_1_D84(void);
s32 fn_1_DC0(void);
void fn_1_E00(void);
s32 fn_1_E34(void);
void fn_1_E6C(void);
s32 fn_1_1724(s32 idx);
void fn_1_173C(s32 idx);
void fn_1_1758(s32 idx);
s32 fn_1_1774(s32 idx);
s32 fn_1_1790(s32 idx);
void fn_1_1BD8(s32 idx, Vec *pos);
void fn_1_1C04(s32 idx, Vec *pos);
s32 fn_1_1C30(void);
s32 fn_1_1C50(s32 idx);
void fn_1_1C68(s32 idx, s32 arg1, s32 arg2);
void fn_1_1C98(HUPROCESS *objman);
void fn_1_1D5C(OMOBJ *obj);
void fn_1_1D60(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_1E68(OMOBJ *obj);
void fn_1_227C(OMOBJ *obj);
void fn_1_22D4(s16 layer);
void fn_1_27B4(OMOBJ *obj);
void fn_1_29C8(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_34E0(Vec *dir);
void fn_1_5B24(void);
void fn_1_2EA4(s32 mask, Vec *dir, Vec *target, f32 a, f32 b);
void fn_1_2AC0(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_33B0(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_3430(u32 mask, f32 x, f32 y, f32 w, f32 h);
Vec *fn_1_20D0(void);
void fn_1_2448(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
M774CAM *fn_1_30BC(u32 mask);
u32 fn_1_3094(void);
void fn_1_39EC(s32 mask, void *data);
void fn_1_314C(M774CAMFUNC func);
void fn_1_31E8(s32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_1004(OMOBJ *obj, s32 mask, s32 cam);
extern const f32 lbl_1_rodata_88[11];
extern Vec lbl_1_data_F4;
void fn_1_4574(HUPROCESS *objman, void *data);
void fn_1_F268(HUPROCESS *objman);
void fn_1_79E4(HUPROCESS *objman);
void fn_1_9A1C(HUPROCESS *objman);
void fn_1_D100(HUPROCESS *objman);
void fn_1_9B04(void);
void fn_1_7AE0(void);
void fn_1_F2F0(void);
void fn_1_7B04(OMOBJ *obj);
void fn_1_80F4(OMOBJ *obj);
void fn_1_4610(OMOBJ *obj);
void fn_1_4678(OMOBJ *obj);
void fn_1_46D0(OMOBJ *obj);
s32 fn_1_480C(s32 mask, f32 x);
void fn_1_3598(s32 mask, s32 model);
void fn_1_3AA4(s32 mask);
s32 fn_1_4954(s32 a, Vec *pos);
s32 fn_1_4B74(s32 a, Vec *pos);
s32 fn_1_4E0C(s32 mask, s32 effect, Vec *pos);
s32 fn_1_52E0(s32 mask, s32 effect, Vec *pos);
s32 fn_1_5564(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_5AAC(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_9E7C(OMOBJ *obj, s32 motion);

void fn_1_9B08(OMOBJ *obj);
void fn_1_9B48(HUPROCESS *objman, M774DESC *desc);
void fn_1_9DA0(OMOBJ *obj);
void fn_1_A658(OMOBJ *obj);
void fn_1_AAB4(OMOBJ *obj);
void fn_1_ABD8(OMOBJ *obj);
void fn_1_B260(OMOBJ *obj);
void fn_1_B9D0(OMOBJ *obj);
void fn_1_BB24(OMOBJ *obj);
void fn_1_C030(OMOBJ *obj);
void fn_1_C520(OMOBJ *obj);

s32 fn_1_8240(M774RACER *racer);
s32 fn_1_8360(M774RACER *racer);
s32 fn_1_8714(M774RACER *racer);
s32 fn_1_88AC(M774RACER *racer);
void fn_1_89C4(OMOBJ *obj);
void fn_1_8BA4(M774RACER *racer);
void fn_1_8BC0(M774RACER *racer, s32 motion, f32 speed);
void fn_1_8C18(OMOBJ *obj);
s32 fn_1_8E0C(OMOBJ *obj);
void fn_1_8E98(M774RACER *racer);
void fn_1_9218(M774RACER *racer);
void fn_1_9820(M774RACER *racer);
void fn_1_9854(M774RACER *racer, s32 model);
void fn_1_9B34(OMOBJ *obj);
s32 fn_1_4928(Vec *pos);
void fn_1_F2F4(OMOBJ *obj);
void fn_1_F330(OMOBJ *obj);
void fn_1_F4E8(OMOBJ *obj);

void fn_1_7CE4(OMOBJ *obj);
void fn_1_8B24(OMOBJ *obj);
s32 fn_1_91D0(M774BODY *body);
void fn_1_91FC(M774RACER *racer);
void fn_1_8C80(OMOBJ *obj, s32 motion);
s32 fn_1_10F84(M774BODY *body);
s32 fn_1_5C00(s32 dataNum);
s32 fn_1_5D08(s32 model, s32 dataNum);

void fn_1_7B54(OMOBJ *obj);
s32 fn_1_3F44(u32 mask);
s32 fn_1_17AC(s32 cam, Vec *pos);
void fn_1_8AB0(OMOBJ *obj, s32 se);
void fn_1_5A60(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
f32 fn_1_9978(u32 racerNo);
void fn_1_A394(OMOBJ *obj);
s32 fn_1_A398(s32 cam, Vec *pos);
void fn_1_AB80(OMOBJ *obj);
s32 fn_1_AB84(void);
void fn_1_D1C0(OMOBJ *obj);
void fn_1_D1C4(OMOBJ *obj);
void fn_1_D79C(OMOBJ *obj);
void fn_1_DC80(OMOBJ *obj);
extern s32 CharFXPlayPan(s16 charNo, s16 seNo, s16 pan);
f32 fn_1_6084(Vec *a, Vec *b);
f32 fn_1_6180(Vec *a, Vec *b);
void fn_1_E80(u32 mask, f32 x, f32 y, f32 z, f32 radius);
void fn_1_F44(M774CAMSTATE *a, M774CAMSTATE *b, M774CAMSTATE *out, f32 t);
f32 fn_1_5E18(f32 a, f32 b, f32 t);
f32 fn_1_5F34(f32 a, f32 b);
f32 fn_1_5FE8(Vec *a, Vec *b);
void fn_1_62EC(Vec *a, Vec *b, f32 t, Vec *out);
s32 fn_1_6344(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
typedef struct M774ProjRatios_s {
    f32 start;
    f32 end;
} M774PROJRATIOS;

void fn_1_69E4(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
void fn_1_6B88(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
void fn_1_7098(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest);
s32 fn_1_66B0(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest);

void fn_1_1D58(OMOBJ *obj);
void fn_1_1EC0(void);
void fn_1_1F24(s32 model, void *lightInfo, s32 arg2);
void fn_1_1FD8(void (*func)(OMOBJ *obj));
void fn_1_2000(Vec *pos);
void fn_1_2068(Vec *dir);
void fn_1_20F8(s32 r, s32 g, s32 b, s32 a);
void fn_1_217C(HUPROCESS *objman, M774FOG *table);
void fn_1_23C8(void (*func)(OMOBJ *obj));
void fn_1_2408(f32 scale);
s32 fn_1_3050(u32 mask);
void fn_1_3174(u32 mask, f32 aspect);
void fn_1_34B0(f32 v);
Vec *fn_1_3530(void);
void fn_1_3560(u8 r, u8 g, u8 b);
void fn_1_7BF8(M774RACER *racer);
void fn_1_8BCC(M774RACER *racer, s32 motion, f32 speed);
void fn_1_D334(void *model, M774PTCLSET *set);
void fn_1_D5C0(void *model, M774PTCLSET *set);
void fn_1_DCF8(void *model, s32 arg);
void fn_1_DD28(void *model, s32 arg);
void fn_1_E3BC(u32 mask, M774FXTEX *tex, s32 texMap, u32 mtxId);
void fn_1_E464(u32 mask, M774FXTEX *tex, s32 texMap, u32 mtxId);
void fn_1_E50C(GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord);
s32 fn_1_10FFC(M774BODY *body);
void fn_1_11074(s32 idx);
M774BODY *fn_1_110D8(s32 idx);
M774BODY *fn_1_11148(u32 type, s32 id);
OMOBJ *fn_1_9DF4(s32 kind, s32 index);
void fn_1_47A0(void (*hook)(OMOBJ *obj));
void fn_1_47E0(f32 x);
void fn_1_4B48(Vec *pos);
void fn_1_4DD8(s32 effect, Vec *pos);
void fn_1_52AC(s32 effect, Vec *pos);
void fn_1_5520(s32 effect, Vec *pos, s32 panOn, s32 volOn);
s32 fn_1_D0E8(s32 idx);
s32 fn_1_9FE4(OMOBJ *obj);
void fn_1_CCCC(OMOBJ *obj);
void fn_1_CD34(OMOBJ *obj);

s32 fn_1_5B7C(s32 key);
void fn_1_D1FC(OMOBJ *obj);
void fn_1_D4B0(OMOBJ *obj);
void fn_1_D720(OMOBJ *obj);
s32 fn_1_DB78(u32 mask);
void fn_1_DBBC(OMOBJ *obj);
void fn_1_E1C0(M774FXTEX *tex);
void fn_1_E55C(void *model, s32 arg);

void fn_1_A728(OMOBJ *obj);
void fn_1_BC34(OMOBJ *obj);
void fn_1_C134(OMOBJ *obj);
void fn_1_F1C4(Vec *pos, f32 a, f32 b, f32 c, s32 d);
s32 fn_1_C97C(M774RACER *racer);
void fn_1_CA88(OMOBJ *obj);
void fn_1_EDB0(s32 racerNo, Vec *pos, Vec *vel);
void fn_1_D82C(void *model, s32 arg);
void fn_1_DD58(OMOBJ *obj, M774FXTEX *tex);
void fn_1_DF10(u32 mask, M774FXTEX *tex);
void fn_1_E5DC(void *model, s32 arg);
void fn_1_ED28(void);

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

void fn_1_A078(OMOBJ *obj);
void fn_1_A178(OMOBJ *obj);
void fn_1_A2E8(s32 model, char *name, Vec *pos, Vec *rot);

s32 fn_1_A414(s32 cam, Vec *pos, f32 sy, f32 sz);
u32 fn_1_A518(u32 mask, Vec *pos, f32 sy, f32 sz);

s32 fn_1_1868(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz);
u32 fn_1_19D4(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz);

extern Vec *lbl_1_data_106C[4];
extern M774PARAMS lbl_1_data_26C;
extern f32 lbl_1_data_10C4[5];

void fn_1_BA60(OMOBJ *obj);

void fn_1_C70C(OMOBJ *obj);

f32 fn_1_9678(M774RACER *racer);

void fn_1_CDDC(Vec *pos, f32 x, s32 right, Vec *out);

s32 fn_1_CF10(Vec *pos, f32 radius);

/* Wall body template (kind 0xB, copied from lbl_1_rodata_380): the path pointer is at 0x34. */
typedef struct M774WallTpl_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind;
    /* 0x14 */ u8 unk14[0x34 - 0x14];
    /* 0x34 */ void *path;
    /* 0x38 */ u8 unk38[0x60 - 0x38];
} M774WALLTPL; /* size 0x60 */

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

/* One visibility zone: scene object (kind, index) is drawn while a racer's Z is inside [zMin - 200, zMax + 200]. */
typedef struct M774Zone_s {
    /* 0x00 */ s32 kind;
    /* 0x04 */ s32 index;
    /* 0x08 */ f32 xMax;
    /* 0x0C */ f32 xMin;
    /* 0x10 */ f32 zMin;
    /* 0x14 */ f32 zMax;
} M774ZONE; /* size 0x18, table lbl_1_data_5C4 ends with kind < 0 */

/* Data */
extern OMCAMERAVIEW lbl_1_data_0;
extern Vec lbl_1_data_1C;
extern Vec lbl_1_data_28;
extern M774SETUP lbl_1_data_34;
extern s32 lbl_1_data_68[];
extern MGSEQPARAM lbl_1_data_B0;

/* Bss, declared in reverse so it is emitted in address order. */
extern OMOBJ *lbl_1_bss_1600;
extern HUPROCESS *lbl_1_bss_15FC;
extern OMOBJ *lbl_1_bss_15F8;
extern OMOBJ *lbl_1_bss_15F0;
extern OMOBJ *lbl_1_bss_13F0[0x80];
extern s32 lbl_1_bss_4E8[2];
extern OMOBJ *lbl_1_bss_4E0;
extern OMOBJ *lbl_1_bss_4DC[1];
extern M774RACER *lbl_1_bss_4B4[10];
extern s32 lbl_1_bss_4B0;
extern OMOBJ *lbl_1_bss_4A8;
extern OMOBJ *lbl_1_bss_4A4;
extern OMOBJ *lbl_1_bss_4A0;
extern OMOBJ *lbl_1_bss_49C;
extern OMOBJ *lbl_1_bss_498;
extern s32 lbl_1_bss_358[0x50];
extern s32 lbl_1_bss_218[0x50];
extern HUPROCESS *lbl_1_bss_210;
extern s32 lbl_1_bss_20C;
extern s32 lbl_1_bss_208;
extern s32 lbl_1_bss_204;
extern s32 lbl_1_bss_200;
extern s32 lbl_1_bss_1FC;
extern s32 lbl_1_bss_1F8;
extern s32 lbl_1_bss_1E8[4];
extern s32 lbl_1_bss_1D8[4];
extern s32 lbl_1_bss_1C8[4];
extern s32 lbl_1_bss_1B4[5];
extern void *lbl_1_bss_1B0;
extern f32 lbl_1_bss_1AC;
extern Vec lbl_1_bss_194[2];
extern s32 lbl_1_bss_190;
extern M774VP lbl_1_bss_0[20];

extern Vec lbl_1_data_F4;

extern s32 lbl_1_data_100[];

extern s32 lbl_1_data_110[];

extern Vec lbl_1_data_120;

extern u8 lbl_1_data_12C[];

extern s32 lbl_1_data_130[];

extern M774MOTENT lbl_1_data_148[];

extern Vec lbl_1_data_190[];

extern f32 lbl_1_data_1A8[];

extern Vec lbl_1_data_1B0[];

extern f32 lbl_1_data_1C8[];

extern M774PARAMS lbl_1_data_1DC;

extern s32 lbl_1_data_214[];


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

f64 fn_1_3FC8(u32 mask, M774FITPARAMS *params, M774FITSPHERE *spheres, s32 count, Vec *out);


/* COM steering tuning per difficulty: blend rate of dir/speed and the wait scale. */
typedef struct M774ComTune_s {
    f32 rate;
    f32 wait;
} M774COMTUNE;

extern M774COMTUNE lbl_1_data_21C[];

extern M774PARAMS lbl_1_data_26C;

extern M774MOT lbl_1_data_2A4[];

extern M774DESC lbl_1_data_304[];


extern M774ZONE lbl_1_data_5C4[];


extern void *lbl_1_data_FFC[];


extern s32 *lbl_1_data_105C[];

extern Vec *lbl_1_data_106C[];


extern M774PATHSEG **lbl_1_data_109C[];

extern s32 *lbl_1_data_10AC[];

extern s32 lbl_1_data_10BC[];

extern f32 lbl_1_data_10C4[];

extern u8 lbl_1_data_10D8[];

extern s32 lbl_1_data_10E0[];

extern s32 lbl_1_data_10EC[];


extern const GXColor lbl_1_rodata_C24;
extern const f32 lbl_1_rodata_C78[3][2][3];


extern u8 lbl_1_data_10D8[8];

typedef struct M774WallSlot_s {
    /* 0x00 */ M774WALLTPL tpl;
    /* 0x60 */ u8 unk60[0xF0 - 0x60];
} M774WALLSLOT; /* size 0xF0 */

/* Per camera state and models of one lane obstacle (0x14 bytes). */
typedef struct M774LaneView_s {
    /* 0x00 */ s32 done;
    /* 0x04 */ s32 playing;
    /* 0x08 */ s32 shadow;
    /* 0x0C */ s32 modelA;
    /* 0x10 */ s32 modelB;
} M774LANEVIEW;

/* Obstacle lane entry (type 8 scene object), 0x398 bytes: kind (0 none), two camera views, position, two wall bodies and their points. */
struct M774Lane_s {
    /* 0x000 */ s32 kind;
    /* 0x004 */ M774LANEVIEW views[2];
    /* 0x02C */ Vec pos;
    /* 0x038 */ M774WALLSLOT walls[2];
    /* 0x218 */ M774PATHSEG segs[8];
};

extern const M774WALLTPL lbl_1_rodata_380;
extern void *lbl_1_data_FFC[16];
extern M774WALLSLOT lbl_1_bss_4F0[16];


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

extern s32 fn_1_105EC(M774BODY *body, M774PATH *path);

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
    M774BODYEXT *dyn[0x14];
    M774BODYEXT *stat[0x50];
} M774BODYSLOTS;

struct M774Ring_s;
struct M774Wall_s;
extern s32 fn_1_FD2C(M774BODY *a, M774BODY *b);
extern s32 fn_1_10134(M774BODY *body, struct M774Ring_s *ring);
extern s32 fn_1_10414(M774BODYEXT *ext, struct M774Wall_s *wall);
extern void fn_800821B0(void);
extern void ColMapActorExec(void);
extern void ColMapActorPosSet(Vec *pos, s32 id);
extern void ColMapActorPosGet(Vec *pos, s32 id);

#define M774_CLAMP01(x) (0.0f > (1.0f < (x) ? 1.0f : (x)) ? 0.0f : (1.0f < (x) ? 1.0f : (x)))


extern M774ZONE lbl_1_data_5C4[];
extern void Hu3DModelShadowMapReset(s16 model);
extern void Hu3DMotionStartEndSet(s16 model, f32 start, f32 end);

extern s32 *lbl_1_data_105C[4];
extern M774PATHSEG **lbl_1_data_109C[4];
extern s32 *lbl_1_data_10AC[4];
extern s32 lbl_1_data_10BC[2];
extern const M774WALLTPL lbl_1_rodata_9F0;


static inline f32 m774Tanf(f32 x) { return (f32)tan((f64)x); }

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

extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M774COLACTOR *ColMapActorGetSafe(s32 id);
extern void ColMapActorParamSet(M774COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);

/* Circular boundary (kind 0xB body): center at 0x24, radius at 0x30, dir 0 keeps bodies outside, else inside. */
typedef struct M774Ring_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M774RING;

extern void fn_1_10CA0(M774PATH *path);

extern const GXVtxDescList lbl_1_rodata_CC0[];
extern const GXVtxAttrFmtList lbl_1_rodata_CE0[];
extern const u8 lbl_1_rodata_D20[];
extern const u8 lbl_1_rodata_C20[];
extern const u8 lbl_1_rodata_DE0[];
extern const u8 lbl_1_rodata_E60[];

/* data the original object defined (needed to link our object) */
extern M774WALLSLOT lbl_1_bss_4F0[16];
extern const M774WALLTPL lbl_1_rodata_380;
extern const f32 lbl_1_rodata_400[];
extern const f32 lbl_1_rodata_88[];
extern const M774WALLTPL lbl_1_rodata_9F0;
extern const u8 lbl_1_rodata_C20[];
extern const GXColor lbl_1_rodata_C24;
extern const f32 lbl_1_rodata_C78[][2][3];
extern const GXVtxDescList lbl_1_rodata_CC0[];
extern const GXVtxAttrFmtList lbl_1_rodata_CE0[];
extern const u8 lbl_1_rodata_D20[];
extern const u8 lbl_1_rodata_DE0[];
extern const u8 lbl_1_rodata_E60[];

#define M774_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M774_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))

void ObjectSetup(void);
void fn_1_390(s16 mode, s16 frame);
void fn_1_3CC(s16 mode, s16 frame);
void fn_1_6EC(s16 mode, s16 frame);
s32 fn_1_74C(s16 mode, s16 frame);
void fn_1_798(s16 mode, s16 frame);
void fn_1_934(s16 mode, s16 frame);
void fn_1_9EC(s16 mode, s16 frame);
void fn_1_BDC(s16 mode, s16 frame);
void fn_1_CC8(s16 mode, s16 frame);
void fn_1_D38(s16 mode, s16 frame);
s32 fn_1_D60(s16, s16);
void fn_1_D84(void);
s32 fn_1_DC0(void);
void fn_1_E00(void);
s32 fn_1_E34(void);
void fn_1_E6C(void);
void fn_1_E80(u32 mask, f32 x, f32 y, f32 z, f32 radius);
void fn_1_F44(M774CAMSTATE *a, M774CAMSTATE *b, M774CAMSTATE *out, f32 t);
void fn_1_1004(OMOBJ *obj, s32 mask, s32 cam);
s32 fn_1_1724(s32 idx);
void fn_1_173C(s32 idx);
void fn_1_1758(s32 idx);
s32 fn_1_1774(s32 idx);
s32 fn_1_1790(s32 idx);
s32 fn_1_17AC(s32 cam, Vec *pos);
s32 fn_1_1868(s32 cam, Vec *pos, f32 sx, f32 sy, f32 sz);
u32 fn_1_19D4(u32 mask, Vec *pos, Vec *offset, f32 sx, f32 sy, f32 sz);
void fn_1_1BD8(s32 idx, Vec *pos);
void fn_1_1C04(s32 idx, Vec *pos);
s32 fn_1_1C30(void);
s32 fn_1_1C50(s32 idx);
void fn_1_1C68(s32 idx, s32 arg1, s32 arg2);
void fn_1_1C98(HUPROCESS *objman);
void fn_1_1D58(OMOBJ *obj);
void fn_1_1D5C(OMOBJ *obj);
void fn_1_1D60(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_1E68(OMOBJ *obj);
void fn_1_1EC0(void);
void fn_1_1F24(s32 model, void *lightInfo, s32 arg2);
void fn_1_1FD8(void (*func)(OMOBJ *obj));
void fn_1_2000(Vec *pos);
void fn_1_2068(Vec *dir);
Vec *fn_1_20D0(void);
void fn_1_20F8(s32 r, s32 g, s32 b, s32 a);
void fn_1_217C(HUPROCESS *objman, M774FOG *table);
void fn_1_227C(OMOBJ *obj);
void fn_1_22D4(s16 layer);
void fn_1_23C8(void (*func)(OMOBJ *obj));
void fn_1_2408(f32 scale);
void fn_1_2448(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
void fn_1_27B4(OMOBJ *obj);
void fn_1_29C8(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_2AC0(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_2EA4(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size);
s32 fn_1_3050(u32 mask);
u32 fn_1_3094(void);
M774CAM *fn_1_30BC(u32 mask);
void fn_1_314C(M774CAMFUNC func);
void fn_1_3174(u32 mask, f32 aspect);
void fn_1_31E8(s32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_33B0(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_3430(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_34B0(f32 v);
void fn_1_34E0(Vec *dir);
Vec *fn_1_3530(void);
void fn_1_3560(u8 r, u8 g, u8 b);
void fn_1_3598(s32 mask, s32 model);
void fn_1_39EC(s32 mask, void *data);
void fn_1_3AA4(s32 mask);
s32 fn_1_3F44(u32 mask);
f64 fn_1_3FC8(u32 mask, M774FITPARAMS *params, M774FITSPHERE *spheres, s32 count, Vec *out);
void fn_1_4574(HUPROCESS *objman, void *data);
void fn_1_4610(OMOBJ *obj);
void fn_1_4678(OMOBJ *obj);
void fn_1_46D0(OMOBJ *obj);
void fn_1_47A0(void (*hook)(OMOBJ *obj));
void fn_1_47E0(f32 x);
s32 fn_1_480C(s32 mask, f32 x);
s32 fn_1_4928(Vec *pos);
s32 fn_1_4954(s32 mask, Vec *pos);
void fn_1_4B48(Vec *pos);
s32 fn_1_4B74(s32 mask, Vec *pos);
void fn_1_4DD8(s32 effect, Vec *pos);
s32 fn_1_4E0C(s32 mask, s32 effect, Vec *pos);
void fn_1_52AC(s32 effect, Vec *pos);
s32 fn_1_52E0(s32 mask, s32 effect, Vec *pos);
void fn_1_5520(s32 effect, Vec *pos, s32 panOn, s32 volOn);
s32 fn_1_5564(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_5A60(s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_5AAC(s32 mask, s32 effect, s32 handle, Vec *pos, s32 panOn, s32 volOn);
void fn_1_5B24(void);
s32 fn_1_5B7C(s32 key);
s32 fn_1_5C00(s32 dataNum);
s32 fn_1_5D08(s32 model, s32 dataNum);
f32 fn_1_5E18(f32 a, f32 b, f32 t);
f32 fn_1_5F34(f32 a, f32 b);
f32 fn_1_5FE8(Vec *a, Vec *b);
f32 fn_1_6084(Vec *a, Vec *b);
f32 fn_1_6180(Vec *a, Vec *b);
void fn_1_62EC(Vec *a, Vec *b, f32 t, Vec *out);
s32 fn_1_6344(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity);
s32 fn_1_66B0(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest);
void fn_1_69E4(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
void fn_1_6B88(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd, Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
void fn_1_7098(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio, f32 secondRatio, Vec *firstClosest, Vec *secondClosest);
void fn_1_79E4(HUPROCESS *objman);
void fn_1_7AE0(void);
void fn_1_7B04(OMOBJ *obj);
void fn_1_7B54(OMOBJ *obj);
void fn_1_7BF8(M774RACER *racer);
void fn_1_7CE4(OMOBJ *obj);
void fn_1_80F4(OMOBJ *obj);
s32 fn_1_8240(M774RACER *racer);
s32 fn_1_8360(M774RACER *racer);
s32 fn_1_8714(M774RACER *racer);
s32 fn_1_88AC(M774RACER *racer);
void fn_1_89C4(OMOBJ *obj);
void fn_1_8AB0(OMOBJ *obj, s32 se);
void fn_1_8B24(OMOBJ *obj);
void fn_1_8BA4(M774RACER *racer);
void fn_1_8BC0(M774RACER *racer, s32 motion, f32 speed);
void fn_1_8BCC(M774RACER *racer, s32 motion, f32 speed);
void fn_1_8C18(OMOBJ *obj);
void fn_1_8C80(OMOBJ *obj, s32 motion);
s32 fn_1_8E0C(OMOBJ *obj);
void fn_1_8E98(M774RACER *racer);
s32 fn_1_91D0(M774BODY *body);
void fn_1_91FC(M774RACER *racer);
void fn_1_9218(M774RACER *racer);
f32 fn_1_9678(M774RACER *racer);
void fn_1_9820(M774RACER *racer);
void fn_1_9854(M774RACER *racer, s32 model);
f32 fn_1_9978(u32 racerNo);
void fn_1_9A1C(HUPROCESS *objman);
void fn_1_9B04(void);
void fn_1_9B08(OMOBJ *obj);
void fn_1_9B34(OMOBJ *obj);
void fn_1_9B48(HUPROCESS *objman, M774DESC *desc);
void fn_1_9DA0(OMOBJ *obj);
OMOBJ *fn_1_9DF4(s32 kind, s32 index);
void fn_1_9E7C(OMOBJ *obj, s32 motion);
s32 fn_1_9FE4(OMOBJ *obj);
void fn_1_A078(OMOBJ *obj);
void fn_1_A178(OMOBJ *obj);
void fn_1_A2E8(s32 model, char *name, Vec *pos, Vec *rot);
void fn_1_A394(OMOBJ *obj);
s32 fn_1_A398(s32 cam, Vec *pos);
s32 fn_1_A414(s32 cam, Vec *pos, f32 sy, f32 sz);
u32 fn_1_A518(u32 mask, Vec *pos, f32 sy, f32 sz);
void fn_1_A658(OMOBJ *obj);
void fn_1_A728(OMOBJ *obj);
void fn_1_AAB4(OMOBJ *obj);
void fn_1_AB80(OMOBJ *obj);
s32 fn_1_AB84(void);
void fn_1_ABD8(OMOBJ *obj);
void fn_1_B260(OMOBJ *obj);
void fn_1_B9D0(OMOBJ *obj);
void fn_1_BA60(OMOBJ *obj);
void fn_1_BB24(OMOBJ *obj);
void fn_1_BC34(OMOBJ *obj);
void fn_1_C030(OMOBJ *obj);
void fn_1_C134(OMOBJ *obj);
void fn_1_C520(OMOBJ *obj);
void fn_1_C70C(OMOBJ *obj);
s32 fn_1_C97C(M774RACER *racer);
void fn_1_CA88(OMOBJ *obj);
void fn_1_CCCC(OMOBJ *obj);
void fn_1_CD34(OMOBJ *obj);
void fn_1_CDDC(Vec *pos, f32 x, s32 right, Vec *out);
s32 fn_1_CF10(Vec *pos, f32 radius);
s32 fn_1_D0E8(s32 idx);
void fn_1_D100(HUPROCESS *objman);
void fn_1_D1C0(OMOBJ *obj);
void fn_1_D1C4(OMOBJ *obj);
void fn_1_D1FC(OMOBJ *obj);
void fn_1_D334(void *model, M774PTCLSET *set);
void fn_1_D4B0(OMOBJ *obj);
void fn_1_D5C0(void *model, M774PTCLSET *set);
void fn_1_D720(OMOBJ *obj);
void fn_1_D79C(OMOBJ *obj);
void fn_1_D82C(void *model, s32 arg);
s32 fn_1_DB78(u32 mask);
void fn_1_DBBC(OMOBJ *obj);
void fn_1_DC80(OMOBJ *obj);
void fn_1_DCF8(void *model, s32 arg);
void fn_1_DD28(void *model, s32 arg);
void fn_1_DD58(OMOBJ *obj, M774FXTEX *tex);
void fn_1_DE94(s32 cam, Vec *position, f32 *farPlane);
void fn_1_DF10(u32 mask, M774FXTEX *tex);
void fn_1_E1C0(M774FXTEX *tex);
void fn_1_E220(u32 mask, GXTexObj *texObj, GXTexMapID texMap, u32 mtxId, Mtx base);
void fn_1_E3BC(u32 mask, M774FXTEX *tex, s32 texMap, u32 mtxId);
void fn_1_E464(u32 mask, M774FXTEX *tex, s32 texMap, u32 mtxId);
void fn_1_E50C(GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord);
void fn_1_E55C(void *model, s32 arg);
void fn_1_E5DC(void *model, s32 arg);
void fn_1_ED28(void);
void fn_1_EDB0(s32 racerNo, Vec *pos, Vec *vel);
void fn_1_EE74(Vec *origin);
void fn_1_F1C4(Vec *pos, f32 a, f32 b, f32 c, s32 d);
void fn_1_F268(HUPROCESS *objman);
void fn_1_F2F0(void);
void fn_1_F2F4(OMOBJ *obj);
void fn_1_F330(OMOBJ *obj);
void fn_1_F4E8(OMOBJ *obj);
s32 fn_1_FD2C(M774BODY *a, M774BODY *b);
s32 fn_1_10134(M774BODY *body, M774RING *ring);
s32 fn_1_10414(M774BODYEXT *ext, M774WALL *wall);
s32 fn_1_105EC(M774BODY *body, M774PATH *path);
void fn_1_10CA0(M774PATH *path);
void fn_1_10E78(M774COLACTOR *actor, M774COLBODY *arg);
s32 fn_1_10F84(M774BODY *body);
s32 fn_1_10FFC(M774BODY *body);
void fn_1_11074(s32 idx);
M774BODY *fn_1_110D8(s32 idx);
M774BODY *fn_1_11148(u32 type, s32 id);

#endif
