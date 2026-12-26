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

/*
 * m773: single-player race. The human player (racer 0) races one CPU racer along +Z.
 * The first racer whose Z reaches 10450 wins (fn_1_798). The result is lbl_1_bss_4C[racer]
 * (-1 = no win, else the racer's value from lbl_1_bss_2C). If racer 0 won, fn_1_8A4 adds 10
 * to GwPlayer[0].mgCoinBonus unless flag 0x10010 is set. MgSeqWinSet is never used.
 */

extern void *memset(void *dst, int val, u32 n);
extern u32 frand(void);
extern void Hu3DLayerHookSet(s16 layer, void (*func)(s16 layer));
extern void fn_1_4D18(void);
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
typedef struct M773Light_s {
    /* 0x00 */ s16 light;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ Vec pos;
    /* 0x14 */ Vec target;
    /* 0x20 */ Vec dir;
    /* 0x2C */ GXColor color;
} M773LIGHT; /* size 0x30 */

/* One entry of the fog table passed to fn_1_1370, terminated by layer == -1. */
typedef struct M773Fog_s {
    /* 0x00 */ s32 layer;
    /* 0x04 */ s32 cam;
    /* 0x08 */ s32 type;
    /* 0x0C */ f32 start;
    /* 0x10 */ f32 end;
    /* 0x14 */ GXColor color;
} M773FOG; /* size 0x18 */

/* Fog object work (bss_4A0). */
typedef struct M773FogWork_s {
    /* 0x00 */ M773FOG *table;
    /* 0x04 */ void (*update)(OMOBJ *obj);
    /* 0x08 */ f32 scale;
} M773FOGWORK; /* size 0xC */

/* Per camera state, 0xB8 bytes each. */
typedef struct M773Cam_s {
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
    /* 0x98 */ s32 phase;
    /* 0x9C */ s32 phaseTimer;
    /* 0xA0 */ u8 unkA0[0xB8 - 0xA0];
} M773CAM; /* size 0xB8 */

/* Light color followed by a fog table (see fn_1_1370). */
typedef struct M773Setup_s {
    /* 0x00 */ GXColor color;
    /* 0x04 */ M773FOG fog;
    /* 0x1C */ s32 end;
    /* 0x20 */ s32 pad[5];
} M773SETUP; /* size 0x34 */

/* Collision body registered with fn_1_10F84; first member of every actor work. */
typedef struct M773Body_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ u32 mask;
    /* 0x08 */ s32 type;
    /* 0x0C */ s32 id;
    /* 0x10 */ s32 kind;
    /* 0x14 */ OMOBJ *obj;
    /* 0x18 */ s32 ignore; /* obj this body does not collide with */
    /* 0x1C */ void *update;
    /* 0x20 */ s32 status; /* 1 = touched this frame */
    /* 0x24 */ void *hit;
    /* 0x28 */ Vec *pos;
    /* 0x2C */ Vec *vel;
    /* 0x30 */ Vec lastPos;
    /* 0x3C */ Vec unk3C;
    /* 0x48 */ f32 radius;
    /* 0x4C */ f32 unk4C;
    /* 0x50 */ f32 height;
    /* 0x54 */ f32 unk54;
} M773BODY; /* size 0x58 */

/* Per character tuning, copied from lbl_1_data_1BC / lbl_1_data_26C. */
typedef struct M773Params_s {
    /* 0x00 */ f32 unk0;
    /* 0x04 */ f32 height;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 unkC;
    /* 0x10 */ f32 unk10;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ f32 unk18;
    /* 0x1C */ f32 unk1C;
    /* 0x20 */ s32 motIdle;
    /* 0x24 */ s32 motWin;
    /* 0x28 */ s32 motLose;
    /* 0x2C */ s32 mot2C;
    /* 0x30 */ s32 mot30;
    /* 0x34 */ s32 mot34;
    /* 0x38 */ f32 unk38;
    /* 0x3C */ f32 unk3C;
    /* 0x40 */ f32 unk40;
    /* 0x44 */ f32 unk44;
} M773PARAMS; /* size 0x48 */

typedef struct M773Quad_s {
    u32 a;
    u32 b;
    u32 c;
    u32 d;
} M773QUAD;

/* Per character tuning entry (table lbl_1_data_204, terminated by charNo < 0). */
typedef struct M773Tune_s {
    s32 charNo;
    u32 unk38;
    u32 unk3C;
    u32 unk40;
    u32 unk44;
} M773TUNE; /* size 0x14 */

/* Racer work (human player and CPU), 0x220 bytes. */
typedef struct M773Racer_s {
    /* 0x000 */ M773BODY body;
    /* 0x058 */ u8 unk58[0xF0 - 0x58];
    /* 0x0F0 */ s32 racerNo;
    /* 0x0F4 */ s32 side;
    /* 0x0F8 */ s32 slot;
    /* 0x0FC */ s32 active;
    /* 0x100 */ s32 camMask;
    /* 0x104 */ Vec pos;
    /* 0x110 */ Vec vel;
    /* 0x11C */ Vec rot;
    /* 0x128 */ Vec unk128;
    /* 0x134 */ u32 padDown;
    /* 0x138 */ u32 padBtn;
    /* 0x13C */ f32 dir;
    /* 0x140 */ f32 speed;
    /* 0x144 */ s32 motion;
    /* 0x148 */ s32 unk13C;
    /* 0x14C */ s32 reqMotion;
    /* 0x150 */ f32 reqSpeed;
    /* 0x154 */ s32 step;
    /* 0x158 */ s32 timer;
    /* 0x15C */ Vec startPos;
    /* 0x168 */ s32 iscom;
    /* 0x16C */ s32 dif;
    /* 0x170 */ s32 unk164;
    /* 0x174 */ s32 comTimer;
    /* 0x178 */ f32 comDir;
    /* 0x17C */ s32 unk180;
    /* 0x180 */ u8 unk184[0x188 - 0x180];
    /* 0x188 */ s32 motionEnd;
    /* 0x18C */ s32 flag18C;
    /* 0x190 */ Vec savePos;
    /* 0x19C */ u32 attr;
    /* 0x1A0 */ s32 timerA;
    /* 0x1A4 */ s32 timerB;
    /* 0x1A8 */ s32 parity;
    /* 0x1AC */ s32 unk1AC;
    /* 0x1B0 */ f32 unk1B0;
    /* 0x1B4 */ f32 unk1B4;
    /* 0x1B8 */ s32 timer1B8;
    /* 0x1BC */ s32 hitTimer;
    /* 0x1C0 */ M773PARAMS params;
    /* 0x208 */ s32 playerNo;
    /* 0x20C */ s32 charNo;
    /* 0x210 */ s32 state;
    /* 0x214 */ s32 unk1E8[2];
    /* 0x21C */ s32 flag1F0;
} M773RACER; /* size 0x220 */

/* One motion record of a scene object description. */
typedef struct M773Mot_s {
    /* 0x00 */ s32 dataNum;
    /* 0x04 */ f32 speed;
    /* 0x08 */ u32 attr;
} M773MOT; /* size 0xC */

/* Scene object description (table lbl_1_data_320, terminated by count == -1). */
typedef struct M773Desc_s {
    /* 0x00 */ s32 count;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 kind;
    /* 0x0C */ s16 id;
    /* 0x0E */ s16 layer;
    /* 0x10 */ u32 attr;
    /* 0x14 */ s32 shadow;
    /* 0x18 */ s32 dataNum;
    /* 0x1C */ M773MOT *motions;
    /* 0x20 */ Vec *pos;
    /* 0x24 */ f32 rotY;
    /* 0x28 */ OMOBJFUNC func;
} M773DESC; /* size 0x2C */

/* Obstacle lane entry (type 8 scene object), 0x398 bytes. */
typedef struct M773Lane_s {
    /* 0x00 */ s32 kind;
    /* 0x04 */ u8 unk4[0x2C - 4];
    /* 0x2C */ f32 x;
    /* 0x30 */ f32 unk30;
    /* 0x34 */ f32 z;
    /* 0x38 */ u8 unk38[0x398 - 0x38];
} M773LANE;

/* Scene object work, 0x2B8 bytes. */
typedef struct M773Scene_s {
    /* 0x000 */ u8 unk0[0x100];
    /* 0x100 */ u32 camMask;
    /* 0x104 */ Vec pos;
    /* 0x110 */ u8 unk110[0x11C - 0x110];
    /* 0x11C */ Vec rot;
    /* 0x128 */ u8 unk128[0x144 - 0x128];
    /* 0x144 */ s32 motion;
    /* 0x148 */ s32 unk13C;
    /* 0x14C */ u8 unk140[0x17C - 0x14C];
    /* 0x17C */ s32 unk180;
    /* 0x180 */ u8 unk184[0x19C - 0x180];
    /* 0x19C */ u32 attr;
    /* 0x1A0 */ u8 unk194[0x208 - 0x1A0];
    /* 0x208 */ M773DESC *desc;
    /* 0x20C */ s32 index;
    /* 0x210 */ s32 unk1E4;
    /* 0x214 */ Vec startPos;
    /* 0x220 */ u8 unk1F4[0x224 - 0x220];
    /* 0x224 */ s32 cpuState;
    /* 0x228 */ u8 unk1FC[0x22C - 0x228];
    /* 0x22C */ s32 timer;
    /* 0x230 */ u8 unk204[0x244 - 0x230];
    /* 0x244 */ f32 angA;
    /* 0x248 */ f32 unk21C;
    /* 0x24C */ f32 angB;
    /* 0x250 */ u8 unk224[0x2DC - 0x250];
    /* 0x2DC */ M773LANE *lanes;
    /* 0x2E0 */ u8 unk2B4[4];
} M773SCENE; /* size 0x2E4 */

/* Sound queue entry and manager work (bss_498). */
typedef struct M773Snd_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 b;
    /* 0x08 */ s32 c;
    /* 0x0C */ s32 d;
    /* 0x10 */ s32 e;
    /* 0x14 */ s32 f;
} M773SND; /* size 0x18 */

/* Per camera pan and volume mapping, table terminated by mask == 0. */
typedef struct M773SndRange_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ s32 panMin;
    /* 0x08 */ s32 panMax;
    /* 0x0C */ s32 volMin;
    /* 0x10 */ s32 volMid;
    /* 0x14 */ s32 volMax;
    /* 0x18 */ f32 distFar;
    /* 0x1C */ f32 distMid;
    /* 0x20 */ f32 distNear;
} M773SNDRANGE; /* size 0x24 */

typedef struct M773SndWork_s {
    /* 0x000 */ M773SNDRANGE *table;
    /* 0x004 */ void (*hook)(OMOBJ *obj);
    /* 0x008 */ M773SND queue[0x40];
} M773SNDWORK; /* size 0x608 */

typedef void (*M773CAMFUNC)(OMOBJ *obj, s32 mask, s32 cam);

/* Camera manager work (bss_49C). */
typedef struct M773CamWork_s {
    /* 0x000 */ u32 mask;
    /* 0x004 */ f32 shadowScale;
    /* 0x008 */ f32 unk8;
    /* 0x00C */ Vec lightDir;
    /* 0x018 */ GXColor shadowColor;
    /* 0x01C */ M773CAMFUNC update;
    /* 0x020 */ M773CAM cam[16];
    /* 0xBA0 */ s32 initDone;
    /* 0xBA4 */ s32 unkBA4;
} M773CAMWORK; /* size 0xBA8 */

/* Camera pose: position, rotation (degrees) and zoom. */
typedef struct M773CamState_s {
    Vec pos;
    Vec rot;
    f32 zoom;
} M773CAMSTATE;

typedef struct M773Vp_s {
    s32 mask;
    f32 x, y, z, radius;
} M773VP;

/* Particle used by the effect manager (Hu3D particle layout), 0x48 bytes. */
typedef struct M773Ptcl_s {
    /* 0x00 */ s16 state;
    /* 0x02 */ u8 unk2[0x12];
    /* 0x14 */ Vec vel;
    /* 0x20 */ u8 unk20[0xC];
    /* 0x2C */ f32 scale;
    /* 0x30 */ u8 unk30[8];
    /* 0x38 */ Vec pos;
    /* 0x44 */ GXColor color;
} M773PTCL; /* size 0x48 */

typedef struct M773PtclSet_s {
    /* 0x00 */ u8 unk0[0x30];
    /* 0x30 */ s16 count;
    /* 0x32 */ u8 unk32[0x48 - 0x32];
    /* 0x48 */ M773PTCL *data;
} M773PTCLSET;

/* Screen copy texture used by the heat haze effect. */
typedef struct M773FxTex_s {
    /* 0x00 */ u8 unk0[0x20];
    /* 0x20 */ void *img;
    /* 0x24 */ u8 unk24[0x1BC - 0x24];
} M773FXTEX;

/* One fx particle (smoke puff), 0x20 bytes. */
typedef struct M773FxPtcl_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ GXColor color;
    /* 0x08 */ f32 unk8;
    /* 0x0C */ f32 vy;
    /* 0x10 */ f32 y;
    /* 0x14 */ Vec pos;
} M773FXPTCL;

/* Effect manager work (bss_15F8), 0xBC4 bytes. */
typedef struct M773FxWork_s {
    /* 0x000 */ ANIMDATA *anim;
    /* 0x004 */ M773FXPTCL ptcl[0x50];
    /* 0xA04 */ s32 enable;
    /* 0xA08 */ M773FXTEX tex;
} M773FXWORK; /* size 0xBC4 */

/* Per camera texture projection state. */
typedef struct M773GxCam_s {
    /* 0x00 */ u8 unk0[0x60];
    /* 0x60 */ Mtx mtxA;
    /* 0x90 */ Mtx mtxB;
    /* 0xC0 */ u8 unkC0[8];
} M773GXCAM; /* size 0xC8 */

typedef struct M773GxWork_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ void *texA;
    /* 0x28 */ void *texB;
    /* 0x2C */ M773GXCAM cam[16];
} M773GXWORK;


void fn_1_298(s16 mode, s16 frame);
void fn_1_3F0(s16 mode, s16 frame);
void fn_1_8A4(s16 mode, s16 frame);
void fn_1_9C8(s16 mode, s16 frame);
s32 fn_1_450(s16 mode, s16 frame);
s32 fn_1_9F0(s16 mode, s16 frame);
void fn_1_9F8(void);
s32 fn_1_A34(void);
void fn_1_A74(void);
s32 fn_1_AA8(void);
s32 fn_1_D7C(s32 idx);
s32 fn_1_E44(s32 idx);
void fn_1_7FF8(M773RACER *racer, s32 motion, f32 speed);
void fn_1_D94(s32 idx);
void fn_1_DB0(s32 idx);
void fn_1_DCC(s32 idx, Vec *pos);
void fn_1_DF8(s32 idx, Vec *pos);
s32 fn_1_E24(void);
void fn_1_E5C(s32 idx, s32 arg1, s32 arg2);
void fn_1_E8C(HUPROCESS *objman);
void fn_1_F50(OMOBJ *obj);
void fn_1_F54(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color);
void fn_1_105C(OMOBJ *obj);
void fn_1_1470(OMOBJ *obj);
void fn_1_14C8(s16 layer);
void fn_1_19A8(OMOBJ *obj);
void fn_1_1BBC(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_26D4(Vec *dir);
void fn_1_4D18(void);
void fn_1_2098(s32 mask, Vec *dir, Vec *target, f32 a, f32 b);
void fn_1_1CB4(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_25A4(u32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_2624(u32 mask, f32 x, f32 y, f32 w, f32 h);
Vec *fn_1_12C4(void);
void fn_1_163C(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view);
M773CAM *fn_1_22B0(u32 mask);
u32 fn_1_2288(void);
void fn_1_2BE0(s32 mask, void *data);
void fn_1_2340(M773CAMFUNC func);
void fn_1_23DC(s32 mask, f32 x, f32 y, f32 w, f32 h);
void fn_1_3768(HUPROCESS *objman, void *data);
void fn_1_6BD8(HUPROCESS *objman);
void fn_1_929C(HUPROCESS *objman);
void fn_1_9384(void);
void fn_1_6CD4(void);
void fn_1_D1EC(void);
void fn_1_6CF8(OMOBJ *obj);
void fn_1_3804(OMOBJ *obj);
void fn_1_386C(OMOBJ *obj);
void fn_1_38C4(OMOBJ *obj);
s32 fn_1_3A00(s32 mask, f32 x);
s32 fn_1_3B48(s32 a, Vec *pos);
s32 fn_1_3B1C(Vec *pos);
s32 fn_1_3D68(s32 a, Vec *pos);
s32 fn_1_4000(s32 mask, s32 effect, Vec *pos);
void fn_1_3FCC(s32 effect, Vec *pos);
s32 fn_1_44D4(s32 mask, s32 effect, Vec *pos);
s32 fn_1_4758(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn);
void fn_1_4CA0(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f);

void fn_1_9388(OMOBJ *obj);
void fn_1_9408(HUPROCESS *objman, M773DESC *desc);
void fn_1_9660(OMOBJ *obj);

s32 fn_1_3D3C(Vec *pos);
void fn_1_D1F0(OMOBJ *obj);
struct M773ColActor_s;
struct M773ColBody_s;
void fn_1_D22C(OMOBJ *obj);
void fn_1_ED74(struct M773ColActor_s *actor, struct M773ColBody_s *body);
void fn_1_D3E4(OMOBJ *obj);

void fn_1_6EFC(OMOBJ *obj);
s32 fn_1_4DF4(s32 dataNum);
s32 fn_1_4EFC(s32 model, s32 dataNum);

void fn_1_6D48(OMOBJ *obj);
s32 fn_1_3138(u32 mask);
void fn_1_4C54(s32 a, s32 b, s32 c, s32 d, s32 e);
extern s32 CharFXPlayPan(s16 charNo, s16 seNo, s16 pan);
f32 fn_1_5278(Vec *a, Vec *b);
f32 fn_1_5374(Vec *a, Vec *b);
void fn_1_AE0(M773CAMSTATE *a, M773CAMSTATE *b, M773CAMSTATE *out, f32 t);
f32 fn_1_500C(f32 a, f32 b, f32 t);
f32 fn_1_5128(f32 a, f32 b);
f32 fn_1_51DC(Vec *a, Vec *b);
void fn_1_54E0(Vec *a, Vec *b, f32 t, Vec *out);

void fn_1_10B4(void);
void fn_1_1118(s32 model, void *lightInfo, s32 arg2);
void fn_1_11CC(void (*func)(OMOBJ *obj));
void fn_1_11F4(Vec *pos);
void fn_1_125C(Vec *dir);
void fn_1_12EC(s32 r, s32 g, s32 b, s32 a);
void fn_1_1370(HUPROCESS *objman, M773FOG *table);
void fn_1_3994(void (*func)(OMOBJ *obj));
void fn_1_15FC(f32 scale);
s32 fn_1_2244(u32 mask);
void fn_1_2368(u32 mask, f32 aspect);
void fn_1_26A4(f32 v);
Vec *fn_1_2724(void);
void fn_1_2754(u8 r, u8 g, u8 b);
void fn_1_39D4(f32 x);
void fn_1_44A0(s32 a, Vec *b);
void fn_1_4714(s32 effect, Vec *pos, s32 panOn, s32 volOn);

s32 fn_1_4D70(s32 key);


extern void CharMotionSpeedSet(s16 charNo, f32 speed);
extern f32 Hu3DMotionMotionMaxTimeGet(s16 motion);

/* Racer motion table entry. */
typedef struct M773MotEnt_s {
    u16 index;
    f32 speed;
    u32 attr;
} M773MOTENT;


void fn_1_9B14(s32 model, char *name, Vec *pos, Vec *rot);


s32 fn_1_98A4(OMOBJ *obj);
s32 fn_1_BD18(M773RACER *racer);
void fn_1_49C(s16 mode, s16 frame);
s32 fn_1_7438(M773RACER *racer);
void fn_1_72EC(OMOBJ *obj);
s32 fn_1_7C74(M773RACER *racer);
void fn_1_7D8C(OMOBJ *obj);
void fn_1_7E78(OMOBJ *obj, s32 se);
void fn_1_7FDC(M773RACER *racer);
void fn_1_8004(M773RACER *racer, s32 motion, f32 speed);
void fn_1_BE24(OMOBJ *obj);
void fn_1_80B8(OMOBJ *obj, s32 motion);
s32 fn_1_8244(OMOBJ *obj);
void fn_1_8F78(M773RACER *racer);
void fn_1_C320(void *model, M773PTCLSET *set);
void fn_1_D164(HUPROCESS *objman);
s32 fn_1_EE80(M773BODY *body);
s32 fn_1_EEF8(M773BODY *body);
void fn_1_EF70(s32 idx);
M773BODY *fn_1_EFD4(s32 idx);
OMOBJ *fn_1_96B4(s32 kind, s32 index);
void fn_1_973C(OMOBJ *obj, s32 motion);

void fn_1_9C3C(OMOBJ *obj);
void fn_1_BA48(OMOBJ *obj);
void fn_1_990(s16 mode, s16 frame);
void fn_1_638(s16 mode, s16 frame);
void fn_1_7EEC(OMOBJ *obj);
M773BODY *fn_1_F044(u32 type, s32 id);
void fn_1_9CFC(void);
void fn_1_9CBC(void);
void fn_1_6DEC(M773RACER *racer);
s32 fn_1_7AAC(M773RACER *racer);
void fn_1_9938(OMOBJ *obj);
void fn_1_BE8C(OMOBJ *obj);
s32 fn_1_7638(M773RACER *racer);
void fn_1_9A38(OMOBJ *obj);
s32 fn_1_915C(u32 racerNo);
void fn_1_91FC(u32 racerNo, Vec *out);
void fn_1_C5A4(HU3D_MODEL *model, HU3D_PARTICLE *set);
void fn_1_CFC0(s32 racerNo);
void fn_1_D0D8(void *entry);
void fn_1_9FE0(OMOBJ *obj);
void fn_1_A844(OMOBJ *obj);
void fn_1_B0C8(OMOBJ *obj);
void fn_1_93D4(OMOBJ *obj);
void fn_1_B050(OMOBJ *obj, Vec *pos);

void fn_1_6F4(s16 mode, s16 frame);
f32 fn_1_BF5C(s32 idx, f32 y);
void fn_1_82D0(M773RACER *racer);
void fn_1_8BBC(M773RACER *racer);
void fn_1_BA0(OMOBJ *obj, s32 mask, s32 idx);
void fn_1_C210(void);
void fn_1_C214(OMOBJ *obj);
void fn_1_C8A4(HU3D_MODEL *model, Mtx *mtx);
void fn_1_C158(HUPROCESS *objman);
void fn_1_C49C(OMOBJ *obj);
void fn_1_C804(OMOBJ *obj);
void fn_1_8050(OMOBJ *obj);
void fn_1_8B4C(M773RACER *racer);
void fn_1_C218(OMOBJ *obj);
s32 fn_1_8808(M773BODY *self, M773BODY *other);

void ObjectSetup(void);

void fn_1_2D4(s16 mode, s16 frame);


void fn_1_8FAC(M773RACER *racer, s32 model);

void fn_1_9BC4(OMOBJ *obj);
void fn_1_9E00(OMOBJ *obj);
void fn_1_A67C(OMOBJ *obj);
void fn_1_AFA0(OMOBJ *obj);
void fn_1_B8C0(OMOBJ *obj);

void fn_1_8BBC(M773RACER *racer);

/* Data */
OMCAMERAVIEW lbl_1_data_0 = { { 0.0f, -400.0f, 0.0f }, { -10.0f, 0.0f, 0.0f }, 1200.0f };
Vec lbl_1_data_1C = { 0.0f, 800.0f, 0.0f };
Vec lbl_1_data_28 = { 0.0f, 0.0f, 0.0f };
M773SETUP lbl_1_data_34 = { { 0xFF, 0xFF, 0xFF, 0xFF }, { 0, 1, 0, 20.0f, 5000.0f, { 0xC0, 0xC0, 0xC0, 0x00 } }, -1, { 0 } };
s32 lbl_1_data_68[18] = { 0xFFFF, 0x28, 0x58, 0x40, 0x60, 0x7F, 0x44BB8000, 0x44960000, 0x447A0000 };
MGSEQPARAM lbl_1_data_B0
    = { 0x12C, 0, fn_1_298, fn_1_2D4, fn_1_3F0, fn_1_49C, fn_1_638, fn_1_6F4, fn_1_8A4, fn_1_990, fn_1_9C8 };
f32 lbl_1_data_F4[3] = { 0.5f, -1.0f, -0.5f };
Vec lbl_1_data_100 = { 0.0f, -1.0f, 0.0f };
GXColor lbl_1_data_10C = { 0, 0, 0, 0 };
s32 lbl_1_data_110[6] = { 0xB00000, 0xAA00A0, 0xAA00A1, 0xAA00A2, 0xB00006, 0xB00007 };
M773MOTENT lbl_1_data_128[6] = {
    { 0, 0.200000003f, 0x40000001 },
    { 1, 0.200000003f, 0x40000001 },
    { 2, 0.200000003f, 0x40000001 },
    { 3, 0.200000003f, 0x40000001 },
    { 4, 0.200000003f, 0 },
    { 5, 0.200000003f, 0 },
};
Vec lbl_1_data_170[2] = { { -250.0f, -400.0f, 0.0f }, { 250.0f, -400.0f, 0.0f } };
f32 lbl_1_data_188[2] = { 180.0f, 180.0f };
Vec lbl_1_data_190[2] = { { -180.0f, 2680.0f, -370.0f }, { 180.0f, 2680.0f, -370.0f } };
f32 lbl_1_data_1A8[5] = { 0.0f, 0.0f, 0.0f, 0.0f, 0.0f };
M773PARAMS lbl_1_data_1BC = { 50.0f, 200.0f, 25.0f, 36.6666679f, 16.666666f, -1.33333337f, 25.0f, 60.0f, 0, 4, 5, 1, 2, 3, 0.0f, 0.0f, 0.0f, 50.0f };
M773TUNE lbl_1_data_204[1] = { { -1, 0, 0, 0, 0 } };
f32 lbl_1_data_218[4] = { 130.0f, 250.0f, 110.0f, 230.0f };
f32 lbl_1_data_228[4] = { 130.0f, 250.0f, 110.0f, 230.0f };
f32 lbl_1_data_238[13] = { 0.180000007f, 0.0700000003f, 0.449999988f, 0.25f, 0.600000024f, 0.300000012f, 0.800000012f, 0.400000006f, 0.330000013f, 0.109999999f, 0.0f, 0.0f, 0.0f };
M773PARAMS lbl_1_data_26C = { 60.0f, 200.0f, 25.0f, 36.6666679f, 16.666666f, -1.33333337f, 25.0f, 60.0f, 0, 4, 5, 6, 7, 1, -50.0f, 0.0f, 25.0f, 70.0f };
M773MOT lbl_1_data_2B4[9] = {
    { 0x970001, 0.2f, 0x40000001 },
    { 0x970006, 0.2f, 0x40000001 },
    { -1, 0.0f, 0 },
    { -1, 0.0f, 0 },
    { 0x970002, 0.2f, 0 },
    { 0x970003, 0.2f, 0 },
    { 0x970004, 0.2f, 0x40000001 },
    { 0x970005, 0.2f, 0x40000001 },
    { -2, 0.0f, 0 },
};
M773DESC lbl_1_data_320[9] = {
    { 1, 0, 0, 0, 1, 0x40000001, 0, 0x970007, NULL, NULL, 0.0f, fn_1_9BC4 },
    { 1, 0, 0, 1, 2, 0x40000001, 0, 0x970008, NULL, NULL, 0.0f, fn_1_9BC4 },
    { 1, 0, 0, 2, 2, 0x40000001, 0, 0x970009, NULL, NULL, 0.0f, fn_1_9BC4 },
    { 1, 0, 0, 3, 7, 0x40000001, 0, 0x97000A, NULL, NULL, 0.0f, fn_1_9BC4 },
    { 1, 0, 2, 0, 5, 0, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_9E00 },
    { 1, 0, 3, 0, 5, 0, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_A67C },
    { 1, 0, 4, 0, 7, 0, 0, 0xFFFFFFFF, NULL, NULL, 0.0f, fn_1_AFA0 },
    { 1, 0, 5, 0, 3, 0, 0, 0x970000, lbl_1_data_2B4, NULL, 0.0f, fn_1_B8C0 },
    { -1 },
};
f32 lbl_1_data_4AC[12] = { -350.0f, 3650.0f, 20.0f, -150.0f, 3650.0f, 20.0f, 150.0f, 3650.0f, 20.0f, 350.0f, 3650.0f, 20.0f };
f32 lbl_1_data_4DC[12] = { -350.0f, 3650.0f, 20.0f, -150.0f, 3650.0f, 20.0f, 150.0f, 3650.0f, 20.0f, 350.0f, 3650.0f, 20.0f };
f32 lbl_1_data_50C[4] = { -13.333333f, 13.333333f, -13.333333f, 13.333333f };
char lbl_1_data_51C[20] = "c005m1-root_head";
GXColor lbl_1_data_530[4] = { { 0x9E, 0xF9, 0x9E, 0xFF }, { 0xFD, 0xF9, 0xC9, 0xFF }, { 0xFB, 0xC9, 0xDF, 0xFF }, { 0xC7, 0xA8, 0xE4, 0xFF } };
s32 lbl_1_data_540[3] = { 1, 0, 0 };
s32 lbl_1_data_54C[3] = { 2, 2, 1 };

/* Bss, declared in reverse so it is emitted in address order. */
OMOBJ *lbl_1_bss_560;
HUPROCESS *lbl_1_bss_55C;
OMOBJ *lbl_1_bss_558;
OMOBJ *lbl_1_bss_550[2];
OMOBJ *lbl_1_bss_350[0x80];
s32 lbl_1_bss_340[4];
OMOBJ *lbl_1_bss_338[2];
OMOBJ *lbl_1_bss_334[1];
M773RACER *lbl_1_bss_30C[10];
s32 lbl_1_bss_308;
OMOBJ *lbl_1_bss_300[2];
OMOBJ *lbl_1_bss_2FC;
OMOBJ *lbl_1_bss_2F8;
OMOBJ *lbl_1_bss_2F4;
OMOBJ *lbl_1_bss_2F0;
s32 lbl_1_bss_1B0[0x50];
s32 lbl_1_bss_70[0x50];
HUPROCESS *lbl_1_bss_6C;
s32 lbl_1_bss_68;
s32 lbl_1_bss_64;
s32 lbl_1_bss_60;
s32 lbl_1_bss_5C;
s32 lbl_1_bss_4C[4];
s32 lbl_1_bss_3C[4];
s32 lbl_1_bss_2C[4];
s32 lbl_1_bss_18[5];
Vec lbl_1_bss_0[2];


/* Matched-from-m774 section */

/* Mode 0: nothing to set up, advance at once. */
void fn_1_298(s16 mode, s16 frame)
{
    if (fn_1_9F0(mode, frame) == 0) {
        MgSeqModeNext();
    }
}

/* Mode 2: start the BGM once. */
void fn_1_3F0(s16 mode, s16 frame)
{
    if (fn_1_9F0(mode, frame) == 0 && lbl_1_bss_60 == -1) {
        lbl_1_bss_60 = HuAudBGMPlay(0x44);
    }
}

/* Mode change hook for mode 4. */
s32 fn_1_450(s16 mode, s16 frame)
{
    if (fn_1_9F0(mode, frame) == 0) {
        frame == 0;
    }
}

/* Mode 6: result. Racer 0 (the player) winning gives +10 to GwPlayer[0].mgCoinBonus. */
void fn_1_8A4(s16 mode, s16 frame)
{
    s32 won;
    s32 i;
    s16 newCoin;
    s16 coin;

    if (fn_1_9F0(mode, frame) == 0 && frame == 0) {
        won = 0;
        for (i = 0; i < 1; i++) {
            if (lbl_1_bss_4C[i] >= 0) {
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

/* Mode 8: cleanup. */
void fn_1_9C8(s16 mode, s16 frame)
{
    fn_1_9384();
    fn_1_6CD4();
    fn_1_D1EC();
}


#pragma dont_inline on
void fn_1_9F8(void)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
}


s32 fn_1_A34(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    fn_1_D94(4);
    return 0;
}


void fn_1_A74(void)
{
    WipeCreate(1, 5, 60);
    fn_1_DB0(4);
}


s32 fn_1_AA8(void)
{
    if (WipeCheckEnd()) {
        return 1;
    }
    return 0;
}

#pragma dont_inline on
/* Interpolates two camera states (position, rotation, zoom). */
void fn_1_AE0(M773CAMSTATE *a, M773CAMSTATE *b, M773CAMSTATE *out, f32 t)
{
    fn_1_54E0(&a->pos, &b->pos, t, &out->pos);
    out->rot.x = fn_1_500C(a->rot.x, b->rot.x, t);
    out->rot.y = fn_1_500C(a->rot.y, b->rot.y, t);
    out->rot.z = fn_1_500C(a->rot.z, b->rot.z, t);
    out->zoom = a->zoom + t * (b->zoom - a->zoom);
}

s32 fn_1_E44(s32 idx)
{
    return lbl_1_bss_4C[idx];
}


void fn_1_D94(s32 idx)
{
    lbl_1_bss_18[idx] = 1;
}


void fn_1_DB0(s32 idx)
{
    lbl_1_bss_18[idx] = 0;
}


void fn_1_DCC(s32 idx, Vec *pos)
{
    lbl_1_bss_0[idx] = *pos;
}


void fn_1_DF8(s32 idx, Vec *pos)
{
    *pos = lbl_1_bss_0[idx];
}


s32 fn_1_E24(void)
{
    return MgSeqTimerValueGet();
}


void fn_1_E5C(s32 idx, s32 arg1, s32 arg2)
{
    idx &= 3;
    lbl_1_bss_3C[idx] = arg1;
    lbl_1_bss_2C[idx] = arg2;
}

#pragma dont_inline reset
/* Object manager root: the first object just holds a hook slot. */
void fn_1_E8C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x16, 0, 0, -1, fn_1_F50);
    lbl_1_bss_300[0] = obj;
    lbl_1_bss_2FC = lbl_1_bss_2F8 = lbl_1_bss_2F4 = lbl_1_bss_2F0 = NULL;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    fn_1_4D18();
}


void fn_1_D1EC(void)
{
}

/* Light manager. */
void fn_1_F54(HUPROCESS *objman, Vec *pos, Vec *target, GXColor *color)
{
    OMOBJ *obj;
    M773LIGHT *work;

    obj = omAddObjEx(objman, 0x18, 0, 0, -1, fn_1_105C);
    lbl_1_bss_2FC = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M773LIGHT), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M773LIGHT));
    work->pos = *pos;
    work->target = *target;
    work->color = *color;
    work->light = -1;
    PSVECSubtract(&work->target, &work->pos, &work->dir);
    PSVECNormalize(&work->dir, &work->dir);
}


void fn_1_1470(OMOBJ *obj)
{
    M773LIGHT *work = lbl_1_bss_2F8->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}


void fn_1_10B4(void)
{
    M773LIGHT *work = lbl_1_bss_2FC->data;

    work->light = Hu3DGLightCreateV(&work->pos, &work->dir, &work->color);
    Hu3DGLightInfinitytSet(work->light);
    Hu3DGLightStaticSet(work->light, 1);
    fn_1_26D4(&work->dir);
}

#pragma dont_inline on

void fn_1_1118(s32 model, void *lightInfo, s32 arg2)
{
    M773LIGHT *work = lbl_1_bss_2FC->data;
    void *unused = Hu3DGlobalLight;

    Hu3DModelLightInfoSet(model, 1);
    if (lightInfo != NULL) {
        work->light = Hu3DModelLightIdGet(model, lightInfo);
    } else {
        work->light = 0;
    }
    if (work->light >= 0) {
        Hu3DGLightParamGet(work->light, &work->pos, &work->dir, &work->color);
        fn_1_26D4(&work->dir);
    }
}

#pragma dont_inline reset

void fn_1_11CC(void (*func)(OMOBJ *obj))
{
    M773LIGHT *work = lbl_1_bss_2FC->data;

    work->update = func;
}


void fn_1_11F4(Vec *pos)
{
    M773LIGHT *work = lbl_1_bss_2FC->data;

    work->pos = *pos;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}


void fn_1_125C(Vec *dir)
{
    M773LIGHT *work = lbl_1_bss_2FC->data;

    work->dir = *dir;
    Hu3DGLightPosSetV(work->light, &work->pos, &work->dir);
}


Vec *fn_1_12C4(void)
{
    M773LIGHT *work = lbl_1_bss_2FC->data;

    return &work->dir;
}


void fn_1_12EC(s32 r, s32 g, s32 b, s32 a)
{
    M773LIGHT *work = lbl_1_bss_2FC->data;

    work->color.r = r;
    work->color.g = g;
    work->color.b = b;
    work->color.a = a;
    Hu3DGLightColorSet(work->light, r, g, b, a);
}

/* Fog manager. */
void fn_1_1370(HUPROCESS *objman, M773FOG *table)
{
    s32 i;
    OMOBJ *obj;
    M773FOGWORK *work;

    obj = omAddObjEx(objman, 0x1A, 0, 0, -1, fn_1_1470);
    lbl_1_bss_2F8 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M773FOGWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M773FOGWORK));
    work->table = table;
    work->scale = 1.0f;
    i = 0;
    while (table->layer != -1) {
        if (i == 0) {
            Hu3DFogSet(table->start, table->end, table->color.r, table->color.g, table->color.b);
        }
        Hu3DLayerHookSet(table->layer, fn_1_14C8);
        i++;
        table++;
    }
}


void fn_1_14C8(s16 layer)
{
    M773FOGWORK *work = lbl_1_bss_2F8->data;
    M773FOG *entry = work->table;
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


void fn_1_3994(void (*func)(OMOBJ *obj))
{
    M773FOGWORK *work;

    if (lbl_1_bss_2F0 != NULL) {
        work = lbl_1_bss_2F0->data;
        work->update = func;
    }
}


void fn_1_15FC(f32 scale)
{
    M773FOGWORK *work;

    if (lbl_1_bss_2F8 != NULL) {
        work = lbl_1_bss_2F8->data;
        work->scale = scale;
    }
}

/* Camera manager. */
void fn_1_163C(HUPROCESS *objman, u32 mask, f32 fov, f32 nearZ, f32 farZ, f32 shadowScale, OMCAMERAVIEW *view)
{
    s32 last = 0;
    u32 bit;
    s32 i;
    OMOBJ *obj;
    M773CAMWORK *work;
    M773CAM *cam;
    M773LIGHT *light;
    Vec *dir;
    Vec *src;

    obj = omAddObjEx(objman, 0x1C, 0, 0, -1, fn_1_19A8);
    lbl_1_bss_2F4 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M773CAMWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M773CAMWORK));
    work->mask = mask;
    work->shadowScale = shadowScale;
    work->unk8 = 20.0f;
    work->shadowColor = lbl_1_data_10C;
    if (lbl_1_bss_2FC == NULL) {
        work->lightDir = lbl_1_data_100;
    } else {
        light = (M773LIGHT *)lbl_1_bss_2FC->data;
        dir = &light->dir;
        src = dir;
        work->lightDir = *src;
    }
    i = 0;
    bit = 1;
    for (; i < 16; bit <<= 1) { // MATCH HACK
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
        i++;
    }
    Hu3DCameraCreate(mask);
    Hu3DCameraPerspectiveSet(mask, fov, nearZ, farZ, 1.2f);
    omCameraViewSetMulti(mask, view);
    obj = omAddObjEx(objman, 0x1D, 0, 0, -1, omOutViewMulti);
    obj->work[0] = last;
    omOutViewMulti(obj);
}


void fn_1_19A8(OMOBJ *obj)
{
    M773CAMWORK *work = obj->data;
    s32 i;
    s32 bit;

    i = 0;
    bit = 1;
    for (; i < 16; bit <<= 1) { // MATCH HACK
        if (work->mask & bit) {
            M773CAM *cam = &work->cam[i];
            u32 sc1;
            u32 sc2;
            u32 sc3;

            Hu3DCameraPosGet(bit, &cam->eye, &cam->up, &cam->target);
            Hu3DCameraPerspectiveGet(bit, &cam->fov, &cam->near, &cam->far);
            if (work->shadowScale > 0.0) {
                fn_1_2098(work->mask, &work->lightDir, &cam->target, work->unk8, work->shadowScale);
                Hu3DShadowColSet(work->shadowColor.r, work->shadowColor.g, work->shadowColor.b);
            }
            if (work->cam[i].active != 0) {
                fn_1_1BBC(obj, bit, i);
            }
            if (work->update != NULL) {
                work->update(obj, bit, i);
            }
            CenterM[i] = cam->view.center;
            CRotM[i] = cam->view.rot;
            CZoomM[i] = cam->view.zoom;
            Hu3DCameraPerspectiveSet(bit, cam->fov, cam->near, cam->far, cam->aspect);
            Hu3DCameraViewportSet(bit, cam->viewport[0], cam->viewport[1], cam->viewport[2], cam->viewport[3], 0.0f, 1.0f);
            sc3 = (u32)cam->scissor[3];
            sc2 = (u32)cam->scissor[2];
            sc1 = (u32)cam->scissor[1];
            Hu3DCameraScissorSet(bit, (u32)cam->scissor[0], sc1, sc2, sc3);
        }
        i++;
    }
}

/* Camera motion in progress: derive the view from the motion's eye/target, drop it when done. */
void fn_1_1BBC(OMOBJ *obj, s32 mask, s32 idx)
{
    M773CAMWORK *work = obj->data;
    M773CAM *cam = &work->cam[idx];

    fn_1_1CB4(obj, mask, idx);
    if (Hu3DMotionEndCheck(cam->model)) {
        Hu3DModelKill(cam->model);
        cam->viewEnd.center = CenterM[idx];
        cam->viewEnd.rot = CRotM[idx];
        cam->viewEnd.zoom = CZoomM[idx];
        cam->active = 0;
    }
}

/* Convert eye/target into the center/rot/zoom view (CenterM, CRotM, CZoomM). */
#pragma dont_inline reset
void fn_1_1CB4(OMOBJ *obj, s32 mask, s32 idx)
{
    M773CAMWORK *work = obj->data;
    M773CAM *cam = &work->cam[idx];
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
#pragma dont_inline on


#pragma dont_inline reset
s32 fn_1_2244(u32 mask)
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

u32 fn_1_2288(void)
{
    M773CAMWORK *work = lbl_1_bss_2F4->data;

    return work->mask;
}

#pragma dont_inline reset

M773CAM *fn_1_22B0(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAM *ret = NULL;
    M773CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        ret = &work->cam[fn_1_2244(mask)];
    }
    return ret;
}


void fn_1_2340(M773CAMFUNC func)
{
    M773CAMWORK *work = lbl_1_bss_2F4->data;

    work->update = func;
}


void fn_1_2368(u32 mask, f32 aspect)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;
    M773CAM *cam;
    s32 i;
    u32 bit;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            cam = &work->cam[i];
            cam->aspect = aspect;
        }
    }
}


void fn_1_23DC(s32 mask, f32 x, f32 y, f32 w, f32 h)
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
    fn_1_25A4(mask, x + offX, y + offY, w + shrinkW, h + shrinkH);
    fn_1_2624(mask, x, y, w, h);
}


void fn_1_25A4(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;
    M773CAM *cam;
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


void fn_1_2624(u32 mask, f32 x, f32 y, f32 w, f32 h)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;
    M773CAM *cam;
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


void fn_1_26A4(f32 v)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;

    work->unk8 = v;
}


void fn_1_26D4(Vec *dir)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work;

    if (obj != NULL) {
        work = obj->data;
        work->lightDir = *dir;
    }
}


Vec *fn_1_2724(void)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;

    return &work->lightDir;
}


void fn_1_2754(u8 r, u8 g, u8 b)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;

    work->shadowColor.r = r;
    work->shadowColor.g = g;
    work->shadowColor.b = b;
}

/* Start the camera motion for every camera in mask. */
void fn_1_2BE0(s32 mask, void *data)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;
    M773CAM *cam;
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

/* Model/motion data cache: lbl_1_bss_1B0 holds the data numbers, lbl_1_bss_70 the created models. */
void fn_1_4D18(void)
{
    s32 i;

    for (i = 0; i < 0x50; i++) {
        lbl_1_bss_1B0[i] = -1;
        lbl_1_bss_70[i] = -1;
    }
}


s32 fn_1_4D70(s32 key)
{
    s32 i;
    s32 cur;

    if (key != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_1B0[i];
            if (key == cur) {
                return i;
            }
            if (cur == -1) {
                lbl_1_bss_1B0[i] = key;
                return i;
            }
        }
    }
    return -1;
}


s32 fn_1_4DF4(s32 dataNum)
{
    s32 slot;
    s32 model;
    s32 i;
    s32 cur;
    s32 found;

    /* fn_1_4D70 (slot search) written out */
    if (dataNum != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_1B0[i];
            if (dataNum == cur) {
                found = i;
                goto done;
            }
            if (cur == -1) {
                lbl_1_bss_1B0[i] = dataNum;
                found = i;
                goto done;
            }
        }
    }
    found = -1;
done:
    slot = found;
    if (slot >= 0) {
        model = lbl_1_bss_70[slot];
        if (model == -1) {
            model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
            lbl_1_bss_70[slot] = model;
            return model;
        }
        return Hu3DModelLink(model);
    }
    return -1;
}


s32 fn_1_4EFC(s32 model, s32 dataNum)
{
    s32 slot;
    s32 motion;
    s32 i;
    s32 cur;
    s32 found;

    /* fn_1_4D70 (slot search) written out */
    if (dataNum != -1) {
        for (i = 0; i < 0x50; i++) {
            cur = lbl_1_bss_1B0[i];
            if (dataNum == cur) {
                found = i;
                goto done;
            }
            if (cur == -1) {
                lbl_1_bss_1B0[i] = dataNum;
                found = i;
                goto done;
            }
        }
    }
    found = -1;
done:
    slot = found;
    if (slot >= 0) {
        motion = lbl_1_bss_70[slot];
        if (motion == -1) {
            motion = (s16)Hu3DJointMotion((s16)model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
            lbl_1_bss_70[slot] = motion;
            return motion;
        }
        return motion;
    }
    return -1;
}

/* Scene objects and racers. */
void fn_1_6BD8(HUPROCESS *objman)
{
    OMOBJ *obj;
    s32 i;

    lbl_1_bss_338[0] = omAddObjEx(objman, 0xE, 0, 0, -1, fn_1_6D48);
    fn_1_6CF8(lbl_1_bss_338[0]);
    omMakeGroupEx(objman, 0, 1);
    for (i = 0; i < 1; i++) {
        obj = lbl_1_bss_334[i] = omAddObjEx(objman, 0xA, 1, 6, 0, fn_1_6EFC);
        obj->work[0] = i;
        obj->work[1] = i;
        obj->work[2] = i;
        fn_1_E5C(i, i, GwPlayerConf[i].charNo);
    }
}


void fn_1_6CD4(void)
{
    CharModelKill(-1);
}


void fn_1_6CF8(OMOBJ *obj)
{
    s32 i;

    for (i = 0; i < 2; i++) {
        lbl_1_bss_30C[i] = NULL;
    }
    lbl_1_bss_308 = 0;
}


void fn_1_D1F0(OMOBJ *obj)
{
    fn_1_D22C(obj);
    obj->objFunc = fn_1_D3E4;
}

/* Scene objects described by lbl_1_data_320. */
void fn_1_929C(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;
    M773DESC *desc;
    OMOBJ **p;
    s32 i;

    p = lbl_1_bss_350;
    for (i = 0; i < 0x80; i++, p++) {
        *p = NULL;
    }
    obj = omAddObjEx(objman, 0xC, 0, 0, -1, fn_1_9388);
    lbl_1_bss_550[0] = obj;
    obj->stat |= 0x100;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 4, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 4);
    for (desc = lbl_1_data_320; desc->count != -1; desc++) {
        fn_1_9408(objman, desc);
    }
}

/* Add obj to the scene object list. */
void fn_1_9660(OMOBJ *obj)
{
    s32 i;
    OMOBJ **p;

    p = lbl_1_bss_350;
    for (i = 0; i < 0x80; i++, p++) {
        if (*p == NULL) {
            *p = obj;
            break;
        }
    }
}

/* Returns 1 if any camera in mask has an active motion. */
s32 fn_1_3138(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;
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
void fn_1_3768(HUPROCESS *objman, void *data)
{
    OMOBJ *obj;
    M773SNDWORK *work;

    obj = omAddObjEx(objman, 0x1E, 0, 0, -1, fn_1_3804);
    lbl_1_bss_2F0 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M773SNDWORK), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(M773SNDWORK));
    work->table = data;
    fn_1_386C(obj);
}


void fn_1_3804(OMOBJ *obj)
{
    M773SNDWORK *work = lbl_1_bss_2F0->data;

    fn_1_38C4(obj);
    if (work->hook != NULL) {
        work->hook(obj);
    }
}


void fn_1_386C(OMOBJ *obj)
{
    M773SNDWORK *work = lbl_1_bss_2F0->data;
    M773SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        snd->active = -1;
    }
}


void fn_1_39D4(f32 x)
{
    fn_1_3A00(1, x);
}


s32 fn_1_3D3C(Vec *pos)
{
    return fn_1_3D68(1, pos);
}


void fn_1_44A0(s32 a, Vec *b)
{
    fn_1_44D4(1, a, b);
}


void fn_1_4714(s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    fn_1_4758(1, effect, pos, panOn, volOn);
}


#pragma dont_inline on
void fn_1_4C54(s32 a, s32 b, s32 c, s32 d, s32 e)
{
    fn_1_4CA0(1, a, b, c, d, e);
}
#pragma dont_inline reset


/* Interpolates angle a toward b by t along the shortest way, result in [0, 360). */
f32 fn_1_500C(f32 a, f32 b, f32 t)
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

/* Shortest signed angle from a to b, in [-180, 180]. */
f32 fn_1_5128(f32 a, f32 b)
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
f32 fn_1_51DC(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return 180.0 * (atan2(dx, dz) / M_PI);
}

/* Heading (degrees) from a toward b in the XZ plane, in [0, 360). */
f32 fn_1_5278(Vec *a, Vec *b)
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
f32 fn_1_5374(Vec *a, Vec *b)
{
    f32 dx = b->x - a->x;
    f32 dz = b->z - a->z;

    return sqrtf(dx * dx + dz * dz);
}

/* Linear interpolation of two vectors. */
#pragma dont_inline on
void fn_1_54E0(Vec *a, Vec *b, f32 t, Vec *out)
{
    out->x = a->x + t * (b->x - a->x);
    out->y = a->y + t * (b->y - a->y);
    out->z = a->z + t * (b->z - a->z);
}
#pragma dont_inline reset

/* Reads the position and rotation of a named object in a model (either output may be NULL). */
void fn_1_9B14(s32 model, char *name, Vec *pos, Vec *rot)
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

s32 fn_1_98A4(OMOBJ *obj)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;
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

/* CPU racer finish state: plays the win or lose motion, then waits 120 frames. */
#pragma dont_inline on
s32 fn_1_BD18(M773RACER *racer)
{
    M773PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_E44(racer->racerNo) >= 0) {
                fn_1_7FF8(racer, params->motWin, 1.0f);
            } else {
                fn_1_7FF8(racer, params->motLose, 1.0f);
            }
            racer->step++;
            racer->timer = 0;
        case 1:
            if (fn_1_E44(racer->racerNo) >= 0 && racer->timer == 0x4E) {
                fn_1_44A0(0x32D, &racer->pos);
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

void fn_1_49C(s16 mode, s16 frame)
{
    s32 order[2] = { 0, 1 };
    s32 i;
    s32 j;
    s32 idx;
    s32 found = 0;
    s32 swap;
    s32 tmp;

    if (fn_1_9F0(mode, frame) == 0) {
        for (i = 0; i < 10; i++) {
            for (j = 0; j < 2; j++) {
                swap = (s32)(2 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
                tmp = order[j];
                order[j] = order[swap];
                order[swap] = tmp;
            }
        }
        for (i = 0; i < 2; i++) {
            idx = order[i];
            if (lbl_1_bss_0[idx].y >= 2650.0) {
                lbl_1_bss_4C[idx] = lbl_1_bss_2C[idx];
                found = 1;
                break;
            }
        }
        if (found) {
            MgSeqModeNext();
        }
    }
}

/* Racer manager: ticks the racer hit timers. */
void fn_1_6D48(OMOBJ *obj)
{
    M773RACER *racer;
    s32 i;

    if (lbl_1_bss_308 == 0) {
        lbl_1_bss_308 = 1;
    }
    for (i = 0; i < 2; i++) {
        racer = lbl_1_bss_30C[i];
        if (racer != NULL) {
            if (racer->timerA > 0) {
                racer->timerA--;
            }
            fn_1_8B4C(racer);
        }
    }
}

/* Per frame update of a racer: runs the state handler, applies the velocity. */
void fn_1_72EC(OMOBJ *obj)
{
    M773RACER *racer;
    M773RACER *racer2;
    M773PARAMS *params;

    racer = obj->data;
    racer2 = racer;
    params = &racer2->params;
    fn_1_8F78(racer2);
    fn_1_7FDC(racer2);
    racer2->motionEnd = fn_1_8244(obj);
    switch (racer->state) {
        case 0:
            if (fn_1_7438(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 1:
            if (fn_1_7638(racer2) != 0) {
                racer->state++;
                racer2->step = 0;
            }
            break;
        case 2:
            if (fn_1_7AAC(racer2) != 0) {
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
    fn_1_8050(obj);
    PSVECAdd(&racer2->pos, &racer2->vel, &racer2->pos);
    fn_1_7D8C(obj);
}

/* State 3: play the win or lose motion according to the race result, then finish. */
s32 fn_1_7C74(M773RACER *racer)
{
    M773PARAMS *params = &racer->params;
    s32 done = 0;

    switch (racer->step) {
        case 0:
            if (fn_1_E44(racer->racerNo) >= 0) {
                fn_1_7FF8(racer, params->motWin, 1.0f);
            } else {
                fn_1_7FF8(racer, params->motLose, 1.0f);
            }
            if (racer->active != 0) {
                M773RACER *p = racer;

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

void fn_1_7D8C(OMOBJ *obj)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;
    s32 model = *obj->mdlId;

    racer->unk1E8[1]++;
    if (racer2->attr & 0x40000001) {
        if ((s16)CharMotionShiftIDGet(racer->charNo) < 0) {
            CharModelAttrSet(racer->charNo, 0x40000001);
            racer2->attr &= ~0x40000001;
        }
    }
    if (racer2->unk180 != 0) {
        if (fn_1_8244(obj) != 0) {
            racer2->unk180 = 0;
        }
    }
    CharModelVoicePanSet(racer->charNo, fn_1_3B1C(&racer2->pos));
}

/* Plays a positional sound effect for a racer and queues it for tracking. */
void fn_1_7E78(OMOBJ *obj, s32 se)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;
    s32 handle;

    handle = CharFXPlayPan(racer->charNo, se, fn_1_3B1C(&racer2->pos));
    fn_1_4C54(se, handle, (s32)&racer2->pos, 1, 0);
}

#pragma dont_inline on
void fn_1_7FDC(M773RACER *racer)
{
    racer->reqMotion = -1;
    racer->reqSpeed = 1.0f;
}
#pragma dont_inline reset

void fn_1_8004(M773RACER *racer, s32 motion, f32 speed)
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

#pragma dont_inline on
void fn_1_BE24(OMOBJ *obj)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_973C(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}
#pragma dont_inline reset

/* Starts racer motion number `motion` (from lbl_1_data_128), -1 clears it. */
#pragma dont_inline on
void fn_1_80B8(OMOBJ *obj, s32 motion)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    s32 mot;
    u32 attr;
    f32 shift;

    if (motion == -1) {
        racer2->motion = -1;
    } else if (racer2->motion != motion && motion < 6) {
        if (racer2->motion < 0 || fn_1_D7C(4) != 0) {
            shift = 0.0f;
        } else {
            shift = 60.0f * lbl_1_data_128[motion].speed;
        }
        racer2->motion = motion;
        racer2->unk13C = 0;
        mot = obj->mtnId[lbl_1_data_128[motion].index];
        if (mot == -1) {
            racer2->motion = -1;
        }
        attr = lbl_1_data_128[motion].attr;
        racer2->attr = attr;
        attr &= ~0x40000001;
        CharMotionShiftSet(racer->charNo, mot, 0.0f, shift, attr);
        CharMotionSpeedSet(racer->charNo, 1.0f);
        if (attr & 0x40000004) {
            Hu3DMotionTimeSet(model, Hu3DMotionMotionMaxTimeGet(mot));
        }
    }
}
#pragma dont_inline reset

/* TRUE when the character motion has ended (or none is playing). */
s32 fn_1_8244(OMOBJ *obj)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;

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

#pragma dont_inline on
void fn_1_8F78(M773RACER *racer)
{
    racer->padDown = 0;
    racer->padBtn = 0;
    racer->dir = 0.0f;
    racer->speed = 0.0f;
}
#pragma dont_inline reset

/* Dust particle update hook. */
void fn_1_C320(void *model, M773PTCLSET *set)
{
    M773PTCL *p = set->data;
    s32 alpha;
    s32 i;

    for (i = 0; i < set->count; i++, p++) {
        switch (p->state) {
            case 0:
                p->state++;
                p->color.r = 0xFF;
                p->color.g = 0xFF;
                p->color.b = 0xFF;
                p->color.a = 0x40;
                p->scale = 40.0 + 20.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            case 1:
                PSVECAdd(&p->pos, &p->vel, &p->pos);
                PSVECScale(&p->vel, &p->vel, 0.99f);
                alpha = p->color.a;
                alpha -= 4;
                if (alpha < 0) {
                    alpha = 0;
                    p->scale = 0.0f;
                    p->state = -1;
                }
                p->color.a = alpha;
                break;
        }
    }
    DCStoreRangeNoSync(set->data, set->count * sizeof(M773PTCL));
    PPCSync();
}

/* Collision world. */
void fn_1_D164(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *data;

    obj = omAddObjEx(objman, 0x12, 0, 0, -1, fn_1_D1F0);
    lbl_1_bss_560 = obj;
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0x578, HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, 0x578);
}

s32 fn_1_EE80(M773BODY *body)
{
    OMOBJ *obj = lbl_1_bss_560;
    M773BODY **list = obj->data;
    M773BODY **p = list;
    s32 i;

    for (i = 0; i < 0x32; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i;
        }
    }
    return -1;
}

s32 fn_1_EEF8(M773BODY *body)
{
    OMOBJ *obj = lbl_1_bss_560;
    M773BODY **list = obj->data;
    M773BODY **p = (M773BODY **)((u8 *)list + 0xC8);
    s32 i;

    for (i = 0; i < 0x12C; i++, p++) {
        if (*p == NULL) {
            *p = body;
            return i + 0x32;
        }
    }
    return -1;
}

void fn_1_EF70(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_560;
    M773BODY **list = obj->data;

    if (idx >= 0) {
        if (idx < 0x32) {
            list[idx] = NULL;
        }
        idx -= 0x32;
        if (idx < 0x12C) {
            *(M773BODY **)((u8 *)list + idx * 4 + 0xC8) = NULL;
        }
    }
}

M773BODY *fn_1_EFD4(s32 idx)
{
    OMOBJ *obj = lbl_1_bss_560;
    M773BODY **list = obj->data;

    if (idx < 0) {
        return NULL;
    }
    if (idx < 0x32) {
        return list[idx];
    }
    idx -= 0x32;
    if (idx < 0x12C) {
        return *(M773BODY **)((u8 *)list + idx * 4 + 0xC8);
    }
    return NULL;
}

/* Find the static body slot with the given type and id; NULL if none. */
M773BODY *fn_1_F044(u32 type, s32 id)
{
    OMOBJ *obj;
    M773BODY **list;
    M773BODY *slot;
    M773BODY *body;
    s32 i;

    if (lbl_1_bss_560 != NULL) {
        obj = lbl_1_bss_560;
        list = obj->data;
        for (i = 0; i < 0x12C; i++) {
            slot = *(M773BODY **)((u8 *)list + i * 4 + 0xC8);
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

#pragma dont_inline on
void fn_1_9408(HUPROCESS *objman, M773DESC *desc)
{
    OMOBJ *obj;
    s32 model;
    M773SCENE *work;
    M773SCENE *work2;
    M773MOT *mot;
    s32 dataNum;
    s32 i;
    s32 j;

    for (i = 0; i < desc->count; i++) {
        obj = omAddObjEx(objman, 0xC, 1, 8, 0, desc->func);
        fn_1_9660(obj);
        work = HuMemDirectMallocNum(HEAP_SYSTEM, 0x2E0, HU_MEMNUM_OVL);
        obj->data = work;
        memset(work, 0, 0x2E0);
        obj->stat |= 0x100;
        work2 = work;
        work->desc = desc;
        work->index = desc->id + i;
        work2->motion = -1;
        for (j = 0; j < 1; j++) {
            obj->mdlId[j] = -1;
        }
        for (j = 0; j < 8; j++) {
            obj->mtnId[j] = -1;
        }
        if (desc->dataNum >= 0) {
            if (desc->type != 0) {
                model = fn_1_4DF4(desc->dataNum);
            } else {
                model = (s16)Hu3DModelCreate(HuDataSelHeapReadNum(desc->dataNum, HU_MEMNUM_OVL, HEAP_DATA));
            }
        } else {
            model = -1;
        }
        obj->mdlId[0] = (s16)model;
        mot = desc->motions;
        if (mot != NULL) {
            for (j = 0; j < 8; mot++) {
                dataNum = mot->dataNum;
                if (dataNum == -2) {
                    break;
                }
                if (dataNum != -1) {
                    obj->mtnId[j] = fn_1_4EFC(model, dataNum);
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
            Hu3DModelLayerSet((s16)model, desc->layer);
            Hu3DModelAttrSet((s16)model, desc->attr);
            switch (desc->shadow) {
                case 1:
                    Hu3DModelShadowSet((s16)model);
                    break;
                case 2:
                    Hu3DModelShadowMapSet((s16)model);
                    break;
            }
        }
    }
}

#pragma dont_inline reset
/* Find the scene object with the given kind and index. */
OMOBJ *fn_1_96B4(s32 kind, s32 index)
{
    OMOBJ *obj;
    OMOBJ **p;
    M773SCENE *work;
    s32 i;

    p = lbl_1_bss_350;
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

/* Starts scene object motion number `motion` (from its description), -1 clears it. */
void fn_1_973C(OMOBJ *obj, s32 motion)
{
    M773SCENE *scene = obj->data;
    M773SCENE *scene2 = scene;
    s32 model;
    s32 mot;
    M773MOT *m;
    u32 attr;

    if (motion == -1) {
        scene2->motion = -1;
    } else if (scene2->motion != motion && motion < 8) {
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
            if (scene2->motion < 0 || 0.0 == m->speed || fn_1_D7C(4) != 0) {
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

void fn_1_9C3C(OMOBJ *obj)
{
    M773RACER *racer = obj->data;
    s32 model = *obj->mdlId;

    if (racer->charNo == 1 && fn_1_D7C(3)) {
        Hu3DModelAttrSet(model, 1);
    }
}

/* CPU racer update: runs the state handler, applies velocity, then motion and camera. */

/* Mode 0: nothing to set up, advance at once. */
void fn_1_990(s16 mode, s16 frame)
{
    if (fn_1_9F0(mode, frame) != 0) {
        return;
    }
}

/* Mode 4: stop the BGM and the intro sound. */
void fn_1_638(s16 mode, s16 frame)
{
    if (fn_1_9F0(mode, frame) == 0 && frame == 0) {
        if (lbl_1_bss_60 != -1) {
            HuAudSStreamFadeOut(lbl_1_bss_60, 1000);
            lbl_1_bss_60 = -1;
        }
        if (lbl_1_bss_5C != -1) {
            HuAudFXFadeOut(lbl_1_bss_5C, 1000);
            lbl_1_bss_5C = -1;
        }
    }
}

void fn_1_9CFC(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (lbl_1_bss_340[i] > 0) {
            lbl_1_bss_340[i]--;
        }
    }
}

#pragma dont_inline on
void fn_1_9CBC(void)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        lbl_1_bss_340[i] = 0;
    }
}
#pragma dont_inline reset

/* Put a racer in the first free slot of the racer table and place it on its start position. */
void fn_1_6DEC(M773RACER *racer)
{
    s32 i;
    s32 slot;

    for (i = 0; i < 2; i++) {
        if (lbl_1_bss_30C[i] == NULL) {
            lbl_1_bss_30C[i] = racer;
            slot = racer->slot;
            racer->pos = lbl_1_data_170[slot];
            racer->pos.y += racer->body.radius;
            racer->savePos = racer->pos;
            racer->body.lastPos = racer->savePos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_188[slot];
            racer->parity = racer->racerNo & 1;
            return;
        }
    }
}

/* State 2: after the race, wait for the flag then reset to the finish positions. */
#pragma dont_inline on
s32 fn_1_7AAC(M773RACER *racer)
{
    M773PARAMS *params = &racer->params;
    s32 done = 0;
    s32 slot;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->timerA = 6000;
        case 1:
            fn_1_82D0(racer);
            if (fn_1_D7C(3) == 0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            slot = racer->slot;
            racer->pos = lbl_1_data_190[slot];
            racer->pos.y += racer->body.radius;
            racer->savePos = racer->pos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_1A8[slot];
            racer->rot.x = racer->rot.z = 0.0f;
            racer->hitTimer = 0;
            racer->timerB = 0;
            racer->body.active = 0;
            fn_1_7FF8(racer, params->motIdle, 1.0f);
            if (racer->active != 0) {
                M773RACER *unused = racer;
            }
        case 2:
            racer->hitTimer = 0;
            racer->timerB = 0;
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
#pragma dont_inline reset

void fn_1_9388(OMOBJ *obj)
{
    s32 *work = obj->data;

    work[0] = 0;
    fn_1_9CBC();
    obj->objFunc = fn_1_93D4;
}

/* State 1: the race. A human reads the pad stick; COM uses fn_1_8BBC. Ends when the FINISH phase starts. */
#pragma dont_inline reset
s32 fn_1_7638(M773RACER *racer)
{
    M773PARAMS *params = &racer->params;
    s32 done = 0;
    M773RACER *p;
    s32 pad;
    f32 stickX;
    f32 stickY;
    f32 rot;
    f32 rotMod;
    f32 rotMod2;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->unk1AC = 0;
            racer->unk1B0 = 0.0f;
            racer->unk1B4 = 1.0f;
        case 1:
            if (MgSeqModeGet() == 6) {
                racer->step++;
                racer->timer = 0;
                break;
            }
            if (racer->iscom != 0) {
                fn_1_8BBC(racer);
                break;
            }
            if (racer->active != 0) {
                p = racer;
                pad = GwPlayerConf[p->playerNo].padNo;
                stickX = HuPadStkX[pad];
                stickY = -HuPadStkY[pad];
                racer->padBtn = HuPadBtn[pad];
                racer->padDown = HuPadBtnDown[pad];
                racer->dir = 180.0 * (atan2(stickX, stickY) / M_PI);
                racer->speed = 0.017857144f * sqrtf(stickX * stickX + stickY * stickY);
                if (racer->speed > 1.0f) {
                    racer->speed = 1.0f;
                }
                rot = racer->dir + CRotM[0].y;
                rotMod = fmod(rot, 360.0);
                rotMod2 = rotMod;
                racer->dir = rotMod2;
            }
            break;
        case 2:
            if (MgSeqModeGet() == 5) {
                racer->vel.x *= 0.98;
                racer->vel.z *= 0.98;
                break;
            }
            racer->step++;
            racer->timer = 0;
            racer->timerA = 0x1770;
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
    fn_1_82D0(racer);
    return done;
}
#pragma dont_inline on

#pragma dont_inline on
void fn_1_93D4(OMOBJ *obj)
{
    void *work = obj->data;

    fn_1_9CFC();
}
#pragma dont_inline reset

/* Mode 5: wipe out, reload the camera motion, wipe in. */
void fn_1_6F4(s16 mode, s16 frame)
{
    s32 done = 0;

    if (fn_1_9F0(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_68 = 0;
    }
    switch (lbl_1_bss_68) {
        case 0:
            lbl_1_bss_68++;
            lbl_1_bss_64 = 0;
        case 1:
            fn_1_9F8();
            fn_1_D94(2);
            lbl_1_bss_68++;
        case 2:
            if (fn_1_A34() != 0) {
                break;
            }
            lbl_1_bss_68++;
            lbl_1_bss_64 = 0;
            fn_1_D94(3);
            break;
        case 3:
            fn_1_A74();
            lbl_1_bss_68++;
        case 4:
            if (fn_1_AA8() != 0) {
                break;
            }
            lbl_1_bss_68++;
            lbl_1_bss_64 = 0;
        case 5:
            lbl_1_bss_68++;
        case 6:
            done = 1;
            break;
    }
    if (done) {
        MgSeqModeNext();
    }
}

/* Effect manager: creates the particle models, hooks and work. */
void fn_1_C158(HUPROCESS *objman)
{
    OMOBJ *obj;
    void *work;

    lbl_1_bss_55C = objman;
    obj = omAddObjEx(lbl_1_bss_55C, 0x10, 3, 0, -1, fn_1_C214);
    lbl_1_bss_558 = obj;
    work = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(void *), HU_MEMNUM_OVL);
    obj->data = work;
    memset(work, 0, sizeof(void *));
    fn_1_C218(obj);
    fn_1_C49C(obj);
    fn_1_C804(obj);
}

/* Creates the smoke particle model. */
void fn_1_C49C(OMOBJ *obj)
{
    ANIMDATA *anim;
    M773PTCLSET *set;
    M773PTCL *p;
    s32 model;
    s32 j;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x2B0008, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0x14);
    obj->mdlId[1] = model;
    set = Hu3DData[model].hookData;
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_C5A4);
    Hu3DModelLayerSet(model, 4);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (j = 0; j < set->count; p++) { // MATCH HACK
        p->state = -1;
        p->scale = 0.0f;
        j++;
    }
}

void fn_1_C210(void)
{
}

void fn_1_C214(OMOBJ *obj)
{
}

#pragma dont_inline on
void ObjectSetup(void)
{
    s32 i;

    lbl_1_bss_60 = -1;
    lbl_1_bss_5C = -1;
    for (i = 0; i < 4; i++) {
        lbl_1_bss_4C[i] = -1;
        lbl_1_bss_3C[i] = 0;
        lbl_1_bss_2C[i] = 0;
    }
    for (i = 0; i < 5; i++) {
        lbl_1_bss_18[i] = 0;
    }
    lbl_1_bss_6C = omInitObjMan(0x50, 0x2000);
    omGameSysInit(lbl_1_bss_6C);
    MgSeqCreate(&lbl_1_data_B0);
    MgSeqModeHookAdd(4, (void (*)(s16, s16))fn_1_450);
    fn_1_E8C(lbl_1_bss_6C);
    fn_1_F54(lbl_1_bss_6C, &lbl_1_data_1C, &lbl_1_data_28, &lbl_1_data_34.color);
    fn_1_163C(lbl_1_bss_6C, 1, 45.0f, 20.0f, 15000.0f, 0.0f, &lbl_1_data_0);
    fn_1_2340(fn_1_BA0);
    fn_1_3768(lbl_1_bss_6C, lbl_1_data_68);
    fn_1_D164(lbl_1_bss_6C);
    fn_1_6BD8(lbl_1_bss_6C);
    fn_1_929C(lbl_1_bss_6C);
    fn_1_C158(lbl_1_bss_6C);
}
#pragma dont_inline reset

/* Mode 1: intro sound, then wait for the camera flag 1 and advance. */
void fn_1_2D4(s16 mode, s16 frame)
{
    if (fn_1_9F0(mode, frame) != 0) {
        return;
    }
    if (frame == 0) {
        lbl_1_bss_68 = 0;
    }
    if (lbl_1_bss_5C == -1) {
        lbl_1_bss_5C = HuAudFXPlay(0x74D);
    }
    switch (lbl_1_bss_68) {
        case 0:
            lbl_1_bss_68++;
            lbl_1_bss_64 = 0;
            MgSeqModeChangeOff();
            break;
        case 1:
            if (fn_1_D7C(1) != 0) {
                lbl_1_bss_68++;
                lbl_1_bss_64 = 0;
                MgSeqModeNext();
            }
            break;
    }
}

void fn_1_BA0(OMOBJ *obj, s32 mask, s32 idx)
{
    f32 minY = 250.0f;
    f32 maxY = 2650.0 + minY;
    f32 lowY = (double)minY;
    M773CAMWORK *work = obj->data;
    M773CAM *cam = &work->cam[idx];
    OMCAMERAVIEW *view = &cam->view;
    OMCAMERAVIEW *viewEnd = &cam->viewEnd;
    f32 y;

    switch (cam->phase) {
        case 0:
            cam->phase++;
            cam->phaseTimer = 0;
        case 1:
            if (fn_1_D7C(3) != 0) {
                if ((u32)mask == 1) {
                    view->center.y = 2950.0f;
                    view->zoom = 650.0f;
                    fn_1_2098(mask, &work->lightDir, &view->center, 20.0f, 600.0f);
                    Hu3DShadowMultiTPLvlSet(0.5f, mask);
                    Hu3DShadowMultiColSet(0, 0, 0, mask);
                }
                cam->phase++;
                cam->phaseTimer = 0;
            } else {
                y = lbl_1_bss_0[0].y + minY;
                if (y > maxY) {
                    y = maxY;
                }
                if (y < lowY) {
                    y = lowY;
                }
                view->center.y = view->center.y + 0.1 * (y - view->center.y);
            }
            break;
    }
}

void fn_1_6EFC(OMOBJ *obj)
{
    M773RACER *data;
    M773RACER *racer;
    M773BODY *body;
    M773PARAMS *params;
    M773TUNE *tab;
    s32 i;
    u32 charNo;
    s32 j;
    s32 playerNo;
    s32 slot;
    s32 racerNo;
    s32 model;
    s32 mot;

    data = HuMemDirectMallocNum(HEAP_SYSTEM, sizeof(M773RACER), HU_MEMNUM_OVL);
    obj->data = data;
    memset(data, 0, sizeof(M773RACER));
    obj->stat |= 0x100;
    racer = data;
    playerNo = obj->work[0];
    data->playerNo = playerNo;
    data->charNo = charNo = GwPlayerConf[playerNo].charNo;
    racerNo = racer->racerNo = obj->work[1];
    racer->slot = slot = obj->work[2];
    racer->side = slot & 1;
    racer->active = 1;
    racer->camMask = 0xFFFF;
    racer->iscom = GwPlayerConf[playerNo].iscom;
    racer->dif = GwPlayerConf[playerNo].dif & 3;
    racer->unk164 = 0;
    model = CharModelCreate(charNo, 2);
    *obj->mdlId = model;
    Hu3DModelCameraSet(model, (u16)racer->camMask);
    Hu3DModelLayerSet(model, 3);
    CharEffectLayerSet(4);
    for (i = 0; i < 6; i++) {
        mot = CharMotionCreate(charNo, lbl_1_data_110[i]);
        obj->mtnId[i] = mot;
    }
    CharMotionDataClose(charNo);
    racer->motion = -1;
    fn_1_80B8(obj, 0);
    params = &racer->params;
    *params = lbl_1_data_1BC;
    tab = lbl_1_data_204;
    params->height = CharModelHeightGet(charNo);
    for (; tab->charNo >= 0; tab++) {
        if (tab->charNo == charNo) {
            *(M773QUAD *)&params->unk38 = *(M773QUAD *)&tab->unk38;  // MATCH HACK
            break;
        }
    }
    body = &racer->body;
    body->active = 1;
    body->mask = 0x1DF;
    body->type = 0;
    body->id = playerNo;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_7EEC;
    body->hit = fn_1_8808;
    body->pos = &racer->savePos;
    body->vel = &racer->vel;
    body->lastPos = *body->pos;
    body->radius = 50.0f;
    body->unk4C = 0.0f;
    body->height = params->height;
    body->unk54 = 0.0f;
    fn_1_EE80(body);
    for (j = 0; j < 2; j++) {
        if (lbl_1_bss_30C[j] == NULL) {
            s32 s;
            lbl_1_bss_30C[j] = racer;
            s = racer->slot;
            racer->pos = lbl_1_data_170[s];
            racer->pos.y += racer->body.radius;
            racer->savePos = racer->pos;
            racer->body.lastPos = racer->savePos;
            racer->vel.x = racer->vel.y = racer->vel.z = 0.0f;
            racer->rot.y = lbl_1_data_188[s];
            racer->parity = racer->racerNo & 1;
            break;
        }
    }
    racer->body.lastPos = racer->pos;
    data->state = 0;
    data->flag1F0 = 1;
    obj->objFunc = fn_1_72EC;
}

void fn_1_8FAC(M773RACER *racer, s32 model)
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
    if (fn_1_D7C(3) == 0) {
        y += racer->params.unk38;
    }
    Hu3DModelPosSet(model, racer->pos.x, y, racer->pos.z);
    Hu3DModelRotSetV(model, &racer->rot);
    if ((racer->timerB & 1) == 0) {
        Hu3DModelAttrReset(model, 1);
    } else {
        Hu3DModelAttrSet(model, 1);
    }
    racer->unk13C++;
}

/* Racer per-frame update: model transform, climb progress for the camera, shadow. */
#pragma dont_inline on
void fn_1_7EEC(OMOBJ *obj)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;
    s32 model = *obj->mdlId;
    Vec pos;

    fn_1_8FAC(racer2, model);
    pos = lbl_1_data_170[racer2->slot];
    pos.y = racer2->pos.y;
    fn_1_DCC(racer2->racerNo, &pos);
    racer2->unk128 = racer2->pos;
    racer2->unk128.y += 0.85 * racer2->params.height;
    if (fn_1_D7C(3) != 0) {
        Hu3DModelShadowSet(model);
    }
}
#pragma dont_inline reset

/* State 0: auto-jump up from the start until the course height is reached, then wait for the race (mode 5). */
#pragma dont_inline on
s32 fn_1_7438(M773RACER *racer)
{
    M773PARAMS *params = &racer->params;
    s32 done = 0;
    s32 idx;
    f32 h;
    f64 dir;

    switch (racer->step) {
        case 0:
            racer->step++;
            racer->timer = 0;
            racer->startPos = racer->pos;
            fn_1_DCC(racer->racerNo, &racer->pos);
            fn_1_D94(0);
        case 1:
            if (racer->pos.y < 0.0) {
                if ((++racer->timer & 7) == 0) {
                    racer->padBtn |= 0x100;
                    racer->padDown |= 0x100;
                }
            }
            idx = (racer->racerNo << 1) + racer->parity;
            h = fn_1_BF5C(idx, racer->pos.y);
            if (h > 400.0) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            if (racer->parity == 0) {
                dir = 90.0;
            } else {
                dir = 270.0;
            }
            racer->dir = dir;
            racer->speed = 1.0f;
        case 2:
            if (++racer->timer < 60) {
                break;
            }
            racer->step++;
            racer->timer = 0;
            fn_1_D94(1);
        case 3:
            if (MgSeqModeGet() != 5) {
                break;
            }
            racer->step++;
            racer->timer = 0;
        default:
            done = 1;
            break;
    }
    fn_1_82D0(racer);
    return done;
}
#pragma dont_inline reset

/* Body hit callback: bump reaction (vibration, SE, hit effect) unless the race is over. */
s32 fn_1_8808(M773BODY *self, M773BODY *other)
{
    OMOBJ *obj = self->obj;
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;
    s32 hit = 0;
    f32 dx;
    f32 dy;
    f32 ang;
    f32 len;
    Vec effPos;
    Vec effRot;

    if (fn_1_D7C(3) != 0) {
        return 0;
    }
    if (other->kind == 0) {
        M773BODY *body = self; // MATCH HACK
        if (racer2->active != 0) {
            if ((u32)other->type == 3) {
                omVibrate(racer->playerNo, 0x14, 4, 4);
            }
            if ((u32)other->type == 4) {
                omVibrate(racer->playerNo, 0x14, 4, 4);
            }
        }
        hit = 1;
        dx = other->pos->x - self->pos->x;
        dy = other->pos->y - self->pos->y;
        ang = 180.0 * (atan2(dx, dy) / 3.141592653589793);
        if (racer2->hitTimer == 0) {
            racer2->flag18C = 0;
            racer2->hitTimer = 0x30;
            racer2->body.active &= ~1;
        }
        if (racer2->active != 0) {
            M773RACER *racer3 = obj->data;
            M773RACER *racer4 = racer3;
            s32 handle = CharFXPlayPan(racer3->charNo, 0x206, (s16)fn_1_3B1C(&racer4->pos));
            fn_1_4C54(0x206, handle, (s32)&racer4->pos, 1, 0);
        } else {
            fn_1_44A0(0x32F, &racer2->pos);
        }
        HuAudFXPlay(((racer2->pos.x < 0.0) ? 0x74B : 0x74C));
    }
    if (hit != 0) {
        len = 1.2 * self->radius;
        effPos.x = self->pos->x + len * sin(3.141592653589793 * ang / 180.0);
        effPos.y = self->pos->y + len * cos(3.141592653589793 * ang / 180.0);
        effPos.y = effPos.y + (30.0 + racer2->params.unk38);
        effPos.z = 80.0 + racer2->pos.z;
        effRot.x = 30.0f;
        effRot.y = lbl_1_data_228[(racer2->racerNo << 1) + racer2->parity];
        effRot.z = 0.0f;
        CharEffectHitCreate(racer2->camMask, &effPos, &effRot);
    }
    return 1;
}

/* COM input: picks a target height and presses A at random intervals (scaled by the difficulty). */
void fn_1_8BBC(M773RACER *racer)
{
    f32 *tune = (f32 *)((u8 *)lbl_1_data_238 + (racer->dif << 3));
    s32 idx = (racer->racerNo << 1) + racer->parity;
    f32 maxAim = 500.0f;
    f32 t;
    f32 h;
    f64 dir;

    switch (racer->unk164) {
        case 0:
            racer->unk164++;
            t = 3.0 + (12.0 * (1.0 - tune[1])) * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            racer->comTimer = (s32)t;
            t = 100.0 + 100.0 * tune[0];
            t = t + (300.0 * tune[0]) * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
            if (t > maxAim) {
                t = maxAim;
            }
            racer->comDir = t;
        case 1:
            h = fn_1_BF5C(idx, racer->pos.y);
            if (h < racer->comDir) {
                if (racer->parity == 0) {
                    dir = 90.0;
                } else {
                    dir = 270.0;
                }
                racer->dir = dir;
                racer->speed = 1.0f;
                t = 100.0 + 70.0 * tune[0];
                t = t + (300.0 * tune[0]) * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                if (t > maxAim) {
                    t = maxAim;
                }
                racer->comDir = t;
            }
            if ((racer->comTimer = racer->comTimer - 1) <= 0) {
                racer->padBtn |= 0x100;
                racer->padDown |= 0x100;
                t = 3.0 + 3.0 * (1.0 - tune[1]);
                t = t + (9.0 * (1.0 - tune[1])) * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                racer->comTimer = (s32)t;
            }
            break;
    }
}


#pragma dont_inline reset
#pragma dont_inline reset
#pragma dont_inline reset

/* Root object update: nothing to do. */
void fn_1_F50(OMOBJ *obj)
{
}

void fn_1_F4C(void)
{
}

void fn_1_9384(void)
{
}

s32 fn_1_9F0(s16 mode, s16 frame)
{
    return 0;
}

#pragma dont_inline on
s32 fn_1_D7C(s32 idx)
{
    return lbl_1_bss_18[idx];
}
#pragma dont_inline reset

/* Queue the next motion for the racer update to start (see fn_1_8050). */
void fn_1_7FF8(M773RACER *racer, s32 motion, f32 speed)
{
    racer->reqMotion = motion;
    racer->reqSpeed = speed;
}

void fn_1_105C(OMOBJ *obj)
{
    M773LIGHT *work = lbl_1_bss_2FC->data;

    if (work->update != NULL) {
        work->update(obj);
    }
}

void fn_1_15BC(void (*func)(OMOBJ *obj))
{
    M773FOGWORK *work;

    if (lbl_1_bss_2F8 != NULL) {
        work = lbl_1_bss_2F8->data;
        work->update = func;
    }
}

/* Set up the shadow projection for the cameras in mask from the light direction. */
static const Vec lbl_1_rodata_B0[2] = { { 0.0f, 1.0f, 0.0f }, { 0.0f, 0.0f, 1.0f } };

void fn_1_2098(s32 mask, Vec *dir, Vec *target, f32 fov, f32 size)
{
    Vec pos;
    Vec norm;
    Vec *up = (Vec *)lbl_1_rodata_B0;
    f32 half;
    f32 dist;
    f32 y;
    f32 t;
    f64 absY;
    f64 ay;

    half = M_PI * (fov / 2.0f) / 180.0;
    t = tan(half);
    dist = size / t;
    PSVECNormalize(dir, &norm);
    PSVECScale(&norm, &pos, dist);
    PSVECSubtract(target, &pos, &pos);
    y = norm.y;
    absY = __fabs(y);
    ay = absY;
    if (ay > 0.5) {
        up++;
    }
    Hu3DShadowMultiCreate(fov, dist - size, dist + size, (s16)mask);
    Hu3DShadowMultiPosSet(&pos, up, target, (s16)mask);
    Hu3DShadowMultiSizeSet(0x1E0, (s16)mask);
    Hu3DShadowMultiTPLvlSet(0.4f, (s16)mask);
}

s32 fn_1_3B1C(Vec *pos)
{
    return fn_1_3B48(1, pos);
}

/* Per frame: retire finished sounds and re-pan / re-volume the ones that follow a position. */
void fn_1_38C4(OMOBJ *obj)
{
    M773SNDWORK *work = lbl_1_bss_2F0->data;
    M773SND *snd = work->queue;
    s32 i;

    for (i = 0; i < 0x40; i++, snd++) {
        if (snd->active != -1) {
            if (HuAudFXStatusGet(snd->active) != 2) {
                snd->active = -1;
            } else {
                if (snd->d != 0) {
                    HuAudFXPanning(snd->active, (s16)fn_1_3B48(snd->c, (Vec *)snd->f));
                }
                if (snd->e != 0) {
                    HuAudFXVolSet(snd->active, (s16)fn_1_3D68(snd->c, (Vec *)snd->f));
                }
            }
        }
    }
}

/* Pan (0..127) for a sound at screen-space x, by the range table entry of `mask`. */
s32 fn_1_3A00(s32 mask, f32 x)
{
    M773SNDWORK *work;
    M773SNDRANGE *range;
    s32 pan = 0x40;

    if (lbl_1_bss_2F0 != NULL) {
        work = lbl_1_bss_2F0->data;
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

/* Stereo pan for a sound at pos, as seen by the camera in mask. */
s32 fn_1_3B48(s32 mask, Vec *pos)
{
    M773CAMWORK *camWork = lbl_1_bss_2F4->data;
    M773CAM *cam;
    Vec screen;
    f32 x;

    cam = &camWork->cam[fn_1_2244(mask)];
    Hu3D3Dto2D(pos, (s16)mask, &screen);
    x = screen.x / 576.0f;
    x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
    return fn_1_3A00(mask, x);
}


/* Play effect b on every camera in mask, panned by where pos is on each screen. Returns the last handle. */
s32 fn_1_44D4(s32 mask, s32 effect, Vec *pos)
{
    s32 handle = -1;
    M773CAMWORK *camWork;
    M773CAM *cam;
    Vec local;
    f32 x;
    s32 i;
    u32 bit;
    s32 pan;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            camWork = lbl_1_bss_2F4->data;
            cam = &camWork->cam[fn_1_2244(bit)];
            Hu3D3Dto2D(pos, (s16)bit, &local);
            x = local.x / 576.0f;
            x = 0.9f * cam->viewport[0] + x * (0.9f * cam->viewport[2]);
            pan = fn_1_3A00(bit, x);
            handle = HuAudFXPlayPan(effect, pan);
        }
    }
    return handle;
}

/* Volume for a sound at pos, falling off with distance from the camera in mask. */
s32 fn_1_3D68(s32 mask, Vec *pos)
{
    M773SNDWORK *work;
    M773CAMWORK *camWork;
    M773CAM *cam;
    M773SNDRANGE *range;
    Mtx mtx;
    Vec local;
    f32 dist;
    f32 factor;
    s32 vol = 127;

    if (lbl_1_bss_2F0 != NULL) {
        work = lbl_1_bss_2F0->data;
        camWork = lbl_1_bss_2F4->data;
        cam = &camWork->cam[fn_1_2244(mask)];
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


/* Collision actor parameters (first 0x30 bytes of a ColMap actor, copied by ColMapActorParamSet). */
typedef struct M773ColParam_s {
    /* 0x00 */ u8 unk0[0xC];
    /* 0x0C */ s32 unkC;
    /* 0x10 */ u8 unk10[0xC];
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ void (*hit)(struct M773ColActor_s *actor, struct M773ColBody_s *body);
    /* 0x28 */ struct M773ColBody_s *body;
    /* 0x2C */ s32 unk2C;
} M773COLPARAM; /* size 0x30 */

/* One contact record of a collision actor. */
typedef struct M773Hit_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
    /* 0x18 */ u8 unk18[4];
    /* 0x1C */ u16 mesh;
    /* 0x1E */ u8 unk1E[0x28 - 0x1E];
} M773HIT; /* size 0x28 */

typedef struct M773ColActor_s {
    /* 0x00 */ M773COLPARAM param;
    /* 0x30 */ u32 flags;
    /* 0x34 */ u8 unk34[0x50 - 0x34];
    /* 0x50 */ s16 hitIdx;
    /* 0x54 */ M773HIT hit[1];
} M773COLACTOR;

/* Body as seen by the body table: kind 0 is a dynamic body (a racer or scene object, overlaying the work past
 * M773BODY), kind 0xC is a static collision mesh. Only the fields each kind uses are named. */
typedef struct M773ColBody_s {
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
    /* 0x68 */ M773COLPARAM param;
    /* 0x98 */ u8 unk98[0xB0 - 0x98];
    /* 0xB0 */ s32 hitObj;
    /* 0xB4 */ u8 unkB4[4];
    /* 0xB8 */ u16 hitMesh;
    /* 0xBC */ Vec hitA;
    /* 0xC8 */ Vec hitB;
    /* 0xD4 */ u32 hitFlags;
} M773COLBODY;

/* Body table object work (bss_560): 0x32 dynamic slots then 0x12C static slots. */
typedef struct M773ColWork_s {
    M773COLBODY *dyn[0x32];
    M773COLBODY *stat[0x12C];
} M773COLWORK; /* size 0x578 */

extern void ColMapInit(s16 *models, s16 count, s32 actorNum);
extern M773COLACTOR *ColMapActorGetSafe(s32 id);
extern void ColMapActorParamSet(M773COLPARAM *param, s32 id);
extern void ColMapMaskSet(s32 id, s32 mask);

/* Body table object update (first frame): number the bodies, build the collision map, hook the hit callbacks. */
void fn_1_D22C(OMOBJ *obj)
{
    M773COLWORK *work = obj->data;
    s16 models[0x12C];
    s32 nStatic = 0;
    s32 nDyn = 0;
    s32 i;
    M773COLACTOR *actor;
    M773COLPARAM *param;
    M773COLBODY *b;

    for (i = 0; i < 0x32; i++) {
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
    for (i = 0; i < 0x32; i++) {
        b = work->dyn[i];
        if (b != NULL && b->kind == 0 && b->colEnable != 0) {
            actor = ColMapActorGetSafe(b->colId);
            param = &b->param;
            param->unkC = actor->param.unkC;
            param->unk1C = actor->param.unk1C;
            param->unk20 = actor->param.unk20;
            param->hit = fn_1_ED74;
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

/* ColMap hit callback: record on the dynamic body which static mesh object it touched. */
void fn_1_ED74(M773COLACTOR *actor, M773COLBODY *arg)
{
    M773COLBODY *body = arg;
    OMOBJ *obj;
    M773COLWORK *work;
    M773HIT *hit;
    M773COLBODY *st;
    s32 i;

    if (body != NULL && body->kind == 0 && (actor->flags & 0x407F) != 0) {
        obj = lbl_1_bss_560;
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

typedef void (*M773HITFUNC)(M773BODY *self, M773BODY *other);

/* Dynamic body with the contact fields at 0xB0: the object it stands on and a ground flag. */
typedef struct M773BodyExt_s {
    M773BODY body;
    s32 unk58;
    u8 unk5C[4];
    s32 colEnable; /* has a ColMap actor */
    s32 colId;
    u8 unk68[0xB0 - 0x68];
    void *hitObj; /* object stood on this frame */
    void *ground; /* hitObj of the previous frame */
} M773BODYEXT;

/* Floating point classification (NaN and infinity checks of the position). */
#define M773_HI(x) (*(int *)&(x))
#define M773_FP_NAN 1
#define M773_FP_INF 2
#define M773_FP_ZERO 3
#define M773_FP_NORMAL 4
#define M773_FP_SUBNORMAL 5

inline s32 M773FpClassify(f32 value)
{
    switch (M773_HI(value) & 0x7F800000) {
    case 0x7F800000:
        if ((M773_HI(value) & 0x007FFFFF) != 0) {
            return M773_FP_NAN;
        }
        return M773_FP_INF;
    case 0:
        if ((M773_HI(value) & 0x007FFFFF) != 0) {
            return M773_FP_SUBNORMAL;
        }
        return M773_FP_ZERO;
    }
    return M773_FP_NORMAL;
}

#define M773_ISNAN(x) (M773FpClassify(x) == M773_FP_NAN)
#define M773_ISINF(x) (M773FpClassify(x) == M773_FP_INF)

static inline s32 M773PosInvalid(Vec *pos)
{
    return M773_ISNAN(pos->x) || M773_ISINF(pos->x) || M773_ISNAN(pos->y) || M773_ISINF(pos->y)
        || M773_ISNAN(pos->z) || M773_ISINF(pos->z);
}

/* Body table work of the collision world (bss_560): 0x32 dynamic slots then 0x12C static slots. */
typedef struct M773BodySlots_s {
    M773BODYEXT *dyn[0x32];
    M773BODYEXT *stat[0x12C];
} M773BODYSLOTS;

extern s32 fn_1_DC28(M773BODY *a, M773BODY *b);
extern s32 fn_1_E030(M773BODY *body, struct M773Ring_s *ring);
extern s32 fn_1_E310(M773BODYEXT *ext, struct M773Wall_s *wall);
extern void fn_800821B0(void);
extern void ColMapActorExec(void);
extern void ColMapActorPosSet(Vec *pos, s32 id);
extern void ColMapActorPosGet(Vec *pos, s32 id);

/* Collision world update, run every frame: dynamic bodies are lifted 5 units and resolved against the ColMap
 * meshes, then pushed apart against each other, against ring boundaries (kind 10) and walls (kind 11). */
void fn_1_D3E4(OMOBJ *obj)
{
    M773BODYSLOTS *work;
    M773BODYEXT *first;
    M773BODYEXT *second;
    M773BODYEXT *hdr1;
    M773BODYEXT *ext;
    M773BODYEXT *hdr2;
    Vec *pos;
    u32 mask;
    s32 i;
    s32 j;

    work = obj->data;
    for (i = 0; i < 0x32; i++) {
        first = work->dyn[i];
        if (first != NULL) {
            hdr1 = first;
            hdr1->body.status = 0;
            if (first->body.kind == 0) {
                ext = first;
                ext->ground = first->hitObj;
                ext->hitObj = NULL;
                ext->unk58 = 0;
            }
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
    for (i = 0; i < 0x32; i++) {
        first = work->dyn[i];
        if (first != NULL && first->body.kind == 0) {
            if ((ext = first)->colEnable != 0) {
                ext->body.pos->y -= 5.0;
                ColMapActorPosSet(ext->body.pos, ext->colId);
            }
        }
    }
    ColMapActorExec();
    for (i = 0; i < 0x32; i++) {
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
    for (i = 0; i < 0x32; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if ((hdr1->body.active & 1U) == 0 || hdr1->body.kind != 0) {
            continue;
        }
        for (j = i + 1; j < 0x32; j++) {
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
            if ((void *)hdr1->body.ignore != NULL && (void *)hdr1->body.ignore == (void *)hdr2->body.obj) {
                continue;
            }
            if ((void *)hdr2->body.ignore != NULL && (void *)hdr2->body.ignore == (void *)hdr1->body.obj) {
                continue;
            }
            if (hdr2->body.kind == 0 && fn_1_DC28(&first->body, &second->body) != 0) {
                hdr1->body.status = 1;
                hdr2->body.status = 1;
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
            if ((void *)hdr1->body.ignore != NULL && (void *)hdr1->body.ignore == (void *)hdr2->body.obj) {
                continue;
            }
            if ((void *)hdr2->body.ignore != NULL && (void *)hdr2->body.ignore == (void *)hdr1->body.obj) {
                continue;
            }
            switch (hdr2->body.kind) {
            case 10:
                if (fn_1_E030(&first->body, (struct M773Ring_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            case 11:
                if (fn_1_E310(first, (struct M773Wall_s *)second) != 0) {
                    hdr2->body.status = 1;
                }
                break;
            }
        }
    }
    for (i = 0; i < 0x32; i++) {
        first = work->dyn[i];
        if (first == NULL) {
            continue;
        }
        hdr1 = first;
        if (hdr1->body.kind == 0) {
            ext = first;
            pos = ext->body.pos;
            if (M773PosInvalid(pos)) {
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

/* Body versus body push-apart (circles in XZ). Returns 1 on contact. */
s32 fn_1_DC28(M773BODY *a, M773BODY *b)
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
            ((M773HITFUNC)a->hit)(a, b);
        }
        if (b->hit != NULL) {
            ((M773HITFUNC)b->hit)(b, a);
        }
        return 1;
    }
    return 0;
}

/* Circular boundary (kind 0xB body): center at 0x24, radius at 0x30, dir 0 keeps bodies outside, else inside. */
typedef struct M773Ring_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec center;
    /* 0x30 */ f32 radius;
    /* 0x34 */ s32 dir;
} M773RING;

/* Pushes a body back onto the ring boundary when it crosses it, and calls its hit callback. */
s32 fn_1_E030(M773BODY *body, M773RING *ring)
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
            ((M773HITFUNC)body->hit)(body, (M773BODY *)ring);
        }
        return 1;
    }
    return 0;
}

/* One segment of a wall path: the point at 0 (flag at 0xC != 0 if a next point follows) and its derived data. */
typedef struct M773PathSeg_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ s32 next;
    /* 0x10 */ Vec mid; /* midpoint to the next point */
    /* 0x1C */ f32 dist; /* projection of (pos - mid) onto the segment normal */
    /* 0x20 */ f32 sinA;
    /* 0x24 */ f32 cosA;
    /* 0x28 */ f32 sinB;
    /* 0x2C */ f32 cosB;
} M773PATHSEG; /* size 0x30 */

/* Wall path body (view): the axis pair is chosen by `axis` (tables lbl_1_data_540 / lbl_1_data_54C). */
typedef struct M773Path_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ s32 axis;
    /* 0x28 */ s32 ready; /* segments precomputed */
    /* 0x2C */ s32 loop;
    /* 0x30 */ u8 unk30[4];
    /* 0x34 */ M773PATHSEG *seg;
    /* 0x38 */ s32 count;
    /* 0x3C */ Vec contact; /* last contact point on the wall */
    /* 0x48 */ Vec push; /* total displacement applied to the body */
    /* 0x54 */ Vec surfVel; /* body velocity reflected into wall space */
} M773PATH;

/* Wall body (view): obj at 0x14, mode at 0x24 (1 = conveyor), scale at 0x30, surface velocity at 0x54. */
typedef struct M773Wall_s {
    /* 0x00 */ u8 unk0[0x14];
    /* 0x14 */ s32 obj;
    /* 0x18 */ u8 unk18[0x24 - 0x18];
    /* 0x24 */ s32 mode;
    /* 0x28 */ u8 unk28[0x30 - 0x28];
    /* 0x30 */ f32 scale;
    /* 0x34 */ u8 unk34[0x54 - 0x34];
    /* 0x54 */ Vec surfVel;
} M773WALL;


extern s32 fn_1_E4E8(M773BODY *body, M773PATH *path);

/* Body against a wall path; when the body stands on it remember the wall as the ground. */
s32 fn_1_E310(M773BODYEXT *ext, M773WALL *wall)
{
    s32 hit;
    f32 vy;
    Vec save;

    hit = fn_1_E4E8(&ext->body, (M773PATH *)wall);
    if (hit == 0 && ext->hitObj == NULL && wall->mode != 1) {
        vy = (ext->body.vel != NULL) ? ext->body.vel->y : 0.0;
        if (vy <= 0.0 && ext->ground != NULL) {
            save = *ext->body.pos;
            ext->body.pos->y -= 10.0;
            hit = fn_1_E4E8(&ext->body, (M773PATH *)wall);
            if (hit == 0) {
                *ext->body.pos = save;
            }
        }
    }
    if (hit != 0) {
        if (wall->mode != 1) {
            ext->hitObj = (void *)wall->obj;
        } else if (0.0 != wall->scale && ext->body.vel != NULL) {
            fn_1_54E0(ext->body.vel, &wall->surfVel, wall->scale, ext->body.vel);
        }
        if (ext->body.hit != NULL) {
            ((M773HITFUNC)ext->body.hit)(&ext->body, (M773BODY *)wall);
        }
    }
    return hit;
}

/* Precompute the segments of a wall path (midpoint, angle, sin/cos, projected distance). */
void fn_1_EB9C(M773PATH *path);

s32 fn_1_E4E8(M773BODY *body, M773PATH *path)
{
    s32 ax1 = lbl_1_data_540[path->axis];
    s32 ax2 = lbl_1_data_54C[path->axis];
    s32 i;
    s32 hit;
    f32 *pos;
    f32 *oldPos;
    f32 *vel;
    f32 *surf;
    f32 *contact;
    M773PATHSEG *seg;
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
        fn_1_EB9C(path);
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

void fn_1_EB9C(M773PATH *path)
{
    s32 ax1 = lbl_1_data_540[path->axis];
    s32 ax2 = lbl_1_data_54C[path->axis];
    s32 done = 0;
    s32 wrapped = 0;
    M773PATHSEG *seg;
    M773PATHSEG *next;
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

/* Racer update (switch to the requested motion). */
void fn_1_8050(OMOBJ *obj)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;

    if (racer2->reqMotion != -1) {
        fn_1_80B8(obj, racer2->reqMotion);
        Hu3DMotionSpeedSet(*obj->mdlId, racer2->reqSpeed);
    }
}

/* Per frame countdown of the racer timers: stun (1B8), blink (1A4, revives the body at 0) and hit (1BC, restarts blink). */
void fn_1_8B4C(M773RACER *racer)
{
    if (racer->timer1B8 > 0) {
        racer->timer1B8--;
    }
    if (racer->timerB > 0) {
        if (--racer->timerB == 0) {
            racer->body.active |= 1;
        }
    }
    if (racer->hitTimer > 0) {
        if (--racer->hitTimer == 0) {
            racer->timerB = 60;
        }
    }
}

/* Smoke fx: particle set creation. */
void fn_1_C218(OMOBJ *obj)
{
    M773PTCL *p;
    s32 model;
    M773PTCLSET *set;
    s32 j;
    ANIMDATA *anim;

    anim = HuSprAnimRead(HuDataSelHeapReadNum(0x97000E, 0x10000000, 2));
    model = Hu3DParticleCreate(anim, 0x50);
    obj->mdlId[0] = model;
    set = Hu3DData[model].hookData;
    Hu3DParticleBlendModeSet(model, 0);
    Hu3DParticleHookSet(model, (HU3D_PARTICLE_HOOK)fn_1_C320);
    Hu3DModelLayerSet(model, 5);
    Hu3DModelPosSet(model, 0.0f, 0.0f, 0.0f);
    p = set->data;
    for (j = 0; j < set->count; j++, p++) {
        p->state = -1;
        p->scale = 0.0f;
    }
}

/* Dust particle hook: puffs follow their racer while it is hit, then shrink away. */
void fn_1_C5A4(HU3D_MODEL *model, HU3D_PARTICLE *set)
{
    HU3D_PARTICLE_DATA *p = set->data;
    s32 i;
    s32 hit;

    for (i = 0; i < set->maxCnt; i++, p++) {
        if (p->time >= 0) {
            hit = fn_1_915C(p->parManId);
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
            fn_1_91FC(p->parManId, &p->pos);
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
    }
    DCStoreRangeNoSync(set->data, set->maxCnt * sizeof(HU3D_PARTICLE_DATA));
    PPCSync();
}

/* Racer slot lookup by racer number (bss_30C holds the two racers). */
M773RACER *fn_1_90F4(u32 racerNo)
{
    M773RACER *racer;
    s32 i;

    for (i = 0; i < 2; i++) {
        racer = lbl_1_bss_30C[i];
        if (racer != NULL && racer->racerNo == racerNo) {
            return racer;
        }
    }
    return NULL;
}

/* 1 if the racer is currently in its hit state (hitTimer running). */
s32 fn_1_915C(u32 racerNo)
{
    M773RACER *racer = fn_1_90F4(racerNo);
    s32 ret = 0;

    if (racer != NULL && racer->hitTimer != 0) {
        ret = 1;
    }
    return ret;
}

/* Copy the racer's effect anchor (unk128) to out. */
void fn_1_91FC(u32 racerNo, Vec *out)
{
    M773RACER *racer = fn_1_90F4(racerNo);

    if (racer != NULL) {
        *out = racer->unk128;
    }
}

/* Start one dust puff of each of the three colors for the racer (first free particle slot each). */
void fn_1_CFC0(s32 racerNo)
{
    OMOBJ *obj;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 model;
    s32 i;
    s32 j;

    for (i = 0; i < 3; i++) {
        obj = lbl_1_bss_558;
        model = obj->mdlId[1];
        set = Hu3DData[model].hookData;
        p = set->data;
        for (j = 0; j < set->maxCnt; j++, p++) {
            if (p->time < 0) {
                p->time = 0;
                p->parManId = racerNo;
                p->color = lbl_1_data_530[i];
                p->accel.y = i * 5;
                p->accel.z = 1.0f;
                break;
            }
        }
    }
}

/* Hook model for the dust particles' shared state. */
void fn_1_C804(OMOBJ *obj)
{
    s32 model;
    HU3D_MODEL *m;
    void *data;

    model = Hu3DHookFuncCreate(fn_1_C8A4);
    obj->mdlId[2] = model;
    Hu3DModelLayerSet(model, 6);
    m = &Hu3DData[model];
    data = HuMemDirectMallocNum(HEAP_SYSTEM, 0xA0, HU_MEMNUM_OVL);
    m->hookData = data;
    memset(data, 0, 0xA0);
}

/* End the camera motion of every camera in mask: freeze the view at the current eye/target pose. */
void fn_1_2C98(u32 mask)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;
    M773CAM *cam;
    M773CAM *c;
    M773CAMWORK *work2;
    Vec d;
    f32 distXZ;
    f32 dist;
    s32 i;
    s32 bit;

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

/* One debug line (a start and end point), drawn by fn_1_C8A4 while active. */
typedef struct M773Line_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ Vec start;
    /* 0x10 */ Vec end;
} M773LINE;

/* Model hook: draw the active debug lines (40 slots, color 0xF0F0F0E0). */
void fn_1_C8A4(HU3D_MODEL *model, Mtx *view)
{
    M773LINE **lines = model->hookData;
    u32 color = 0xF0F0F0E0;
    M773LINE *line;
    Vec *v;
    s32 i;

    GXSetCullMode(GX_CULL_NONE);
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
    GXSetLineWidth(0x12, GX_TO_ZERO);
    GXLoadPosMtxImm(*view, GX_PNMTX0);
    for (i = 0; i < 40; i++) {
        line = lines[i];
        if (line != NULL && line->active != 0) {
            GXBegin(GX_LINES, GX_VTXFMT0, 2);
            v = &line->start;
            GXPosition3f32(v->x, v->y, v->z);
            GXColor1u32(color);
            v = &line->end;
            GXPosition3f32(v->x, v->y, v->z);
            GXColor1u32(color);
        }
    }
    GXSetLineWidth(6, GX_TO_ZERO);
}

/* Views of a scene object's lane array for kinds 2 (0x144 bytes each) and 3 (0x128 bytes each). */
typedef struct M773LaneAExt_s {
    /* 0x00 */ s32 enable;
    /* 0x04 */ Vec posCopy; /* position of the last update */
    /* 0x10 */ Vec startPos; /* spawn position, the lane retires when it climbs back to it */
} M773LANEAEXT; /* size 0x1C */

typedef struct M773LaneA_s {
    /* 0x00 */ s32 active; /* state: 0 free, 1 start, 2 fall on screen, 3 fall, 4 rise */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 id;
    /* 0x0C */ s32 flag;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ Vec vel;
    /* 0x34 */ s32 model;
    /* 0x38 */ M773BODY body;
    /* 0x90 */ u8 unk90[0x128 - 0x90];
    /* 0x128 */ M773LANEAEXT ext;
} M773LANEA; /* size 0x144 */

typedef struct M773LaneB_s {
    /* 0x00 */ s32 active; /* state: 0 free, 1 start, 2 fall on screen, 3 fall, 4 bounce away */
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 id;
    /* 0x0C */ s32 flag;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ Vec vel;
    /* 0x34 */ s32 model;
    /* 0x38 */ M773BODY body;
    /* 0x90 */ u8 unk90[0x128 - 0x90];
} M773LANEB; /* size 0x128 */

/* Height gap from y up to the next marker of group idx on the climb (kind 2 and 3 scene objects; 12650 if none). */
f32 fn_1_BF5C(s32 idx, f32 y)
{
    OMOBJ *obj;
    M773SCENE *scene;
    M773LANEA *a;
    M773LANEB *b;
    f32 best = 12650.0f;
    f32 h;
    s32 i;
    s32 i2;

    obj = fn_1_96B4(2, 0);
    if (obj != NULL) {
        scene = obj->data;
        a = (M773LANEA *)scene->lanes;
        for (i = 0; i < 0x14; i++, a++) {
            if (a->active != 0 && a->flag != 0 && a->id == idx) {
                h = a->pos.y;
                if (h > y && h < best) {
                    best = h;
                }
            }
        }
    }
    obj = fn_1_96B4(3, 0);
    if (obj != NULL) {
        M773SCENE *scene2 = obj->data;
        b = (M773LANEB *)scene2->lanes;
        for (i2 = 0; i2 < 0x14; i2++, b++) {
            if (b->active != 0 && b->flag != 0 && b->id == idx) {
                h = b->pos.y;
                if (h > y && h < best) {
                    best = h;
                }
            }
        }
    }
    return best - y;
}

#pragma dont_inline on
/* Racer physics step (state 1 and 2): turn the tap rate into climb speed, the pose on the pole and the next motion. */
void fn_1_82D0(M773RACER *racer)
{
    M773PARAMS *params = &racer->params;
    f32 speed = racer->speed;
    f32 dir = racer->dir;
    f32 v;
    f32 rs;
    double a;
    f32 climb;
    f32 cap;
    Vec *base;
    s32 side;
    s32 pressed;
    s32 moving;
    s32 idx;
    s32 rm;
    s32 rm2;
    s32 rm3;

    if (racer->timer1B8 == 0 && speed > 0.5) {
        v = sin(M_PI * racer->dir / 180.0);
        a = __fabs(v);
        if (a > 0.25) {
            side = (v < 0.0) ? 0 : 1;
            if (side != racer->parity) {
                racer->parity = side;
                racer->timer1B8 = 18;
            }
        }
    }
    pressed = (racer->padDown & 0x100) != 0;
    side = 30;
    if (racer->unk1AC > side) {
        racer->unk1AC = side;
    }
    racer->unk1AC++;
    if (pressed) {
        v = 60.0f / racer->unk1AC / 6.0;
        racer->unk1B0 = racer->unk1B0 + 0.3 * (v - racer->unk1B0);
        racer->unk1AC = 0;
    }
    v = racer->unk1B0;
    if (v < 0.7) {
        v = 0.7f;
    }
    if (v > 1.5) {
        v = 1.5f;
    }
    racer->unk1B4 = racer->unk1B4 + 0.2 * (v - racer->unk1B4);
    racer->unk1B0 *= 0.95;
    if (racer->hitTimer == 0) {
        moving = (racer->unk1B0 < 0.1) ? 0 : 1;
        if (pressed) {
            moving = 1;
        }
        if (moving == 0 && racer->motion == params->mot30 && racer->unk13C < 30) {
            moving = 1;
        }
        if (moving) {
            climb = 5.0 * racer->unk1B0;
            cap = 3.0f;
            if (climb > cap) {
                climb = cap + 0.2 * (climb - cap);
            }
            racer->pos.y += climb;
            rs = racer->unk1B4;
            rm = params->mot30; // MATCH HACK
            racer->reqMotion = rm;
            racer->reqSpeed = rs;
        } else {
            rm2 = params->mot2C;
            racer->reqMotion = rm2;
            racer->reqSpeed = 1.0f;
        }
        idx = (racer->racerNo << 1) + racer->parity;
        v = lbl_1_data_218[idx];
        racer->rot.y = fn_1_500C(racer->rot.y, v, 0.15f);
    } else {
        rm3 = params->mot34;
        racer->reqMotion = rm3;
        racer->reqSpeed = 1.0f;
        if (racer->active == 0 && racer->flag18C == 0) {
            fn_1_44A0(0x36F, &racer->pos);
            fn_1_CFC0(racer->racerNo);
            racer->flag18C = 1;
        }
    }
    v = racer->rot.y;
    idx = racer->slot;
    base = &lbl_1_data_170[idx];
    racer->pos.x = base->x - params->unk3C * sin(M_PI * v / 180.0);
    racer->pos.z = base->z - params->unk3C * cos(M_PI * v / 180.0);
    racer->savePos.x = base->x - params->unk44 * sin(M_PI * v / 180.0);
    racer->savePos.z = base->z - params->unk44 * cos(M_PI * v / 180.0);
    cap = 2655.0f;
    if (racer->pos.y >= cap) {
        racer->pos.y = cap;
    }
    racer->savePos.y = racer->pos.y + params->unk40;
}
#pragma dont_inline reset

/* Camera fit parameters: look direction, up, vertical fov, viewport size and margins (pixels). */
typedef struct M773FitParams_s {
    /* 0x00 */ Vec direction;
    /* 0x0C */ Vec up;
    /* 0x18 */ f32 fov;
    /* 0x1C */ s32 width;
    /* 0x20 */ s32 height;
    /* 0x24 */ s32 marginX;
    /* 0x28 */ s32 marginY;
} M773FITPARAMS;

/* A sphere the camera must keep in view; `mask` selects the cameras it applies to. */
typedef struct M773FitSphere_s {
    /* 0x00 */ u32 mask;
    /* 0x04 */ Vec center;
    /* 0x10 */ f32 radius;
} M773FITSPHERE; /* size 0x14 */

#define M773_FIT_MIN(a, b) ((a) < (b) ? (a) : (b))
#define M773_FIT_MAX(a, b) ((a) > (b) ? (a) : (b))

/* Finds the camera position (written to out) from which all spheres selected by `mask` fit the viewport. */
f64 fn_1_31BC(u32 mask, M773FITPARAMS *params, M773FITSPHERE *spheres, s32 count, Vec *out)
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
    M773FITSPHERE *sphere;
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
            nearZ = M773_FIT_MIN(nearZ, position.z - sphere->radius);
        }
    }
    for (sphere = spheres, i = 0; i < count; i++, sphere++) {
        Vec position;

        if ((mask & sphere->mask) != 0) {
            PSMTXMultVecSR(view, &sphere->center, &position);
            extentX = sphere->radius + slopeX * (position.z - nearZ);
            extentY = sphere->radius + slopeY * (position.z - nearZ);
            lower.x = M773_FIT_MIN(lower.x, position.x - extentX);
            lower.y = M773_FIT_MIN(lower.y, position.y - extentY);
            upper.x = M773_FIT_MAX(upper.x, position.x + extentX);
            upper.y = M773_FIT_MAX(upper.y, position.y + extentY);
        }
    }
    distanceX = ((upper.x - lower.x) / 2.0f) / slopeX;
    distanceY = ((upper.y - lower.y) / 2.0f) / slopeY;
    distance = M773_FIT_MAX(distanceX, distanceY);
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


/* Play a sound on every camera in `mask`, panned and attenuated by its position. Returns the last handle. */
s32 fn_1_4000(s32 mask, s32 effect, Vec *pos)
{
    s32 i;
    u32 bit;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            handle = HuAudFXPlayVolPan(effect, fn_1_3D68(bit, pos), fn_1_3B48(bit, pos));
        }
    }
    return handle;
}

void fn_1_3FCC(s32 effect, Vec *pos)
{
    fn_1_4000(1, effect, pos);
}

/* Play a sound on every camera in `mask` with optional pan / volume by position and queue it for updates. */
s32 fn_1_4758(s32 mask, s32 effect, Vec *pos, s32 panOn, s32 volOn)
{
    s32 i;
    u32 bit;
    s32 pan;
    s32 vol;
    s32 handle = -1;

    for (i = 0, bit = 1; i < 16; i++, bit <<= 1) {
        if (mask & bit) {
            if (panOn) {
                pan = fn_1_3B48(bit, pos);
            } else {
                pan = 0x40;
            }
            if (volOn) {
                vol = fn_1_3D68(bit, pos);
            } else {
                vol = 0x7F;
            }
            handle = HuAudFXPlayVolPan(effect, vol, pan);
            fn_1_4CA0(bit, effect, handle, (s32)pos, panOn, volOn);
        }
    }
    return handle;
}

/* Queue a sound request in the first free slot. */
void fn_1_4CA0(s32 a, s32 b, s32 c, s32 d, s32 e, s32 f)
{
    M773SNDWORK *work = lbl_1_bss_2F0->data;
    M773SND *snd = work->queue;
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

/* Projection ratios of the second segment's end points on the first segment. */
typedef struct M773ProjRatios_s {
    /* 0x0 */ f32 start;
    /* 0x4 */ f32 end;
} M773PROJRATIOS;

void fn_1_5BD8(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio);
void fn_1_5D7C(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest);
void fn_1_628C(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest);

/* Launch velocity from start to end under gravity. Returns the flight time in frames. */
s32 fn_1_5538(Vec *start, Vec *end, f32 gravity, f32 initialVerticalSpeed, Vec *velocity)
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

/* Closest points between two segments, written to the two closest outputs. Returns 1 if they touch. */
s32 fn_1_58A4(Vec *firstStart, Vec *firstEnd, Vec *secondStart, Vec *secondEnd, Vec *firstClosest, Vec *secondClosest)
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
        fn_1_5BD8(secondStart, &secondDirection, firstStart, 0, secondClosest, &ratio);
    } else if (secondLengthSquared < 0.010000001f) {
        *secondClosest = *secondStart;
        fn_1_5BD8(firstStart, &firstDirection, secondStart, 0, firstClosest, &ratio);
    } else {
        PSVECSubtract(secondStart, firstStart, &offset);
        directionDot = -PSVECDotProduct(&firstDirection, &secondDirection);
        denominator = (firstLengthSquared * secondLengthSquared) - (directionDot * directionDot);
        if (fabs(denominator) < 0.10000000149011612) {
            fn_1_5D7C(firstStart, firstEnd, &firstDirection, secondStart, secondEnd, &secondDirection, firstClosest,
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
                fn_1_628C(firstStart, &firstDirection, secondStart, &secondDirection, firstRatio, secondRatio,
                    firstClosest, secondClosest);
            }
        }
    }
    return PSVECSquareDistance(firstClosest, secondClosest) < 0.010000001f;
}

/* Closest point on the line (origin, direction) to point; ratio is the line parameter, clamped to 0..1 if clampResult == 0. */
void fn_1_5BD8(Vec *origin, Vec *direction, Vec *point, s32 clampResult, Vec *result, f32 *ratio)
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

/* Closest points of two parallel segments. */
void fn_1_5D7C(Vec *firstStart, Vec *firstEnd, Vec *firstDirection, Vec *secondStart, Vec *secondEnd,
    Vec *secondDirection, Vec *firstClosest, Vec *secondClosest)
{
    Vec secondEndProjection;
    M773PROJRATIOS ratios;
    f32 middleRatio;

    fn_1_5BD8(firstStart, firstDirection, secondStart, 1, firstClosest, &ratios.start);
    fn_1_5BD8(firstStart, firstDirection, secondEnd, 1, &secondEndProjection, &ratios.end);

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


        fn_1_5BD8(secondStart, secondDirection, firstClosest, 1, secondClosest, &middleRatio);
    }
}

/* Closest points of two segments when the unclamped solution lies outside one or both: clamp the ratio(s) to the
 * segment and re-project onto the other segment. */
void fn_1_628C(Vec *firstStart, Vec *firstDirection, Vec *secondStart, Vec *secondDirection, f32 firstRatio,
    f32 secondRatio, Vec *firstClosest, Vec *secondClosest)
{
    if ((firstRatio < 0.0f || firstRatio > 1.0f) && (secondRatio < 0.0f || secondRatio > 1.0f)) {
        firstRatio = (0.0f > (1.0f < firstRatio ? 1.0f : firstRatio) ? 0.0f : (1.0f < firstRatio ? 1.0f : firstRatio));
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_5BD8(secondStart, secondDirection, firstClosest, 1, secondClosest, &secondRatio);
        if (secondRatio < 0.0f || secondRatio > 1.0f) {
            secondRatio = (0.0f > (1.0f < secondRatio ? 1.0f : secondRatio) ? 0.0f : (1.0f < secondRatio ? 1.0f : secondRatio));
            PSVECScale(secondDirection, secondClosest, secondRatio);
            PSVECAdd(secondClosest, secondStart, secondClosest);
            fn_1_5BD8(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
            fn_1_5BD8(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
        }
    } else if (firstRatio < 0.0f || firstRatio > 1.0f) {
        firstRatio = (0.0f > (1.0f < firstRatio ? 1.0f : firstRatio) ? 0.0f : (1.0f < firstRatio ? 1.0f : firstRatio));
        PSVECScale(firstDirection, firstClosest, firstRatio);
        PSVECAdd(firstClosest, firstStart, firstClosest);
        fn_1_5BD8(secondStart, secondDirection, firstClosest, 0, secondClosest, &secondRatio);
    } else if (secondRatio < 0.0f || secondRatio > 1.0f) {
        secondRatio = (0.0f > (1.0f < secondRatio ? 1.0f : secondRatio) ? 0.0f : (1.0f < secondRatio ? 1.0f : secondRatio));
        PSVECScale(secondDirection, secondClosest, secondRatio);
        PSVECAdd(secondClosest, secondStart, secondClosest);
        fn_1_5BD8(firstStart, firstDirection, secondClosest, 0, firstClosest, &firstRatio);
    }
}

/* Scene object update: restore the idle attribute once the motion shift finished, clear the wait flag at motion end. */
void fn_1_9938(OMOBJ *obj)
{
    M773SCENE *scene = obj->data;
    M773SCENE *scene2 = scene;
    s32 model = *obj->mdlId;

    if (scene2->attr & 0x40000001) {
        if ((s16)Hu3DMotionShiftIDGet(model) < 0) {
            Hu3DModelAttrSet(model, 0x40000001);
            scene2->attr &= ~0x40000001;
        }
    }
    if (scene2->unk180 != 0) {
        s32 model2;
        M773SCENE *scene3 = obj->data;
        M773SCENE *scene4 = scene3;
        s32 done;

        model2 = *obj->mdlId;
        /* fn_1_9FE0 (motion finished check) */
        if (scene4->motion == -1) {
            done = 1;
        } else if (Hu3DMotionEndCheck(model2) && (s16)Hu3DMotionShiftIDGet(model2) < 0) {
            done = 1;
        } else {
            done = 0;
        }
        if (done != 0) {
            scene2->unk180 = 0;
        }
    }
}

void fn_1_BA48(OMOBJ *obj)
{
    M773SCENE *scene = obj->data;
    M773RACER *racer = (M773RACER *)scene;
    s32 side = scene->index & 1;
    s32 model = *obj->mdlId;
    Vec pos;
    f32 target;

    fn_1_8F78(racer);
    fn_1_7FDC(racer);
    {
        s32 m2;
        M773SCENE *s2 = obj->data;
        M773SCENE *s3 = s2;
        s32 end;

        m2 = *obj->mdlId;
        if (s3->motion == -1) {
            end = 1;
        } else if (Hu3DMotionEndCheck(m2) && (s16)Hu3DMotionShiftIDGet(m2) < 0) {
            end = 1;
        } else {
            end = 0;
        }
        racer->motionEnd = end;
    }
    switch (scene->cpuState) {
        case 0:
            if (fn_1_7438(racer) != 0) {
                scene->cpuState++;
                racer->step = 0;
            }
            break;
        case 1:
            if (fn_1_7638(racer) != 0) {
                scene->cpuState++;
                racer->step = 0;
            }
            break;
        case 2:
            if (fn_1_7AAC(racer) != 0) {
                scene->cpuState++;
                racer->step = 0;
            }
            break;
        case 3:
            if (fn_1_BD18(racer) != 0) {
                scene->cpuState++;
                racer->step = 0;
            }
            break;
    }
    fn_1_BE24(obj);
    PSVECAdd(&racer->pos, &racer->vel, &racer->pos);
    /* follow the leader: stay within 500 units below racer 0 */
    fn_1_DF8(0, &pos);
    target = pos.y - 500.0;
    if (racer->pos.y < target) {
        racer->pos.y = racer->pos.y + 0.1 * (target - racer->pos.y);
    }
    {
        s32 m;
        M773SCENE *s2 = obj->data;
        M773SCENE *s3 = s2;

        m = *obj->mdlId;
        if (s3->attr & 0x40000001) {
            if ((s16)Hu3DMotionShiftIDGet(m) < 0) {
                Hu3DModelAttrSet(m, 0x40000001);
                s3->attr &= ~0x40000001;
            }
        }
        if (s3->unk180 != 0) {
            s32 m3;
            M773SCENE *s4 = obj->data;
            M773SCENE *s5 = s4;
            s32 done;

            m3 = *obj->mdlId;
            if (s5->motion == -1) {
                done = 1;
            } else if (Hu3DMotionEndCheck(m3) && (s16)Hu3DMotionShiftIDGet(m3) < 0) {
                done = 1;
            } else {
                done = 0;
            }
            if (done != 0) {
                s3->unk180 = 0;
            }
        }
    }
}

/* Racer stand-in model setup: wrap the heading to [0, 360), place the model and advance the state. */
void fn_1_9A38(OMOBJ *obj)
{
    M773RACER *racer = obj->data;
    M773RACER *racer2 = racer;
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

void fn_1_9BC0(void)
{
}

/* Add a dust particle (pos, accel) in the first free slot of the particle hook of model bss_558. */
void fn_1_CAF4(Vec *pos, Vec *accel)
{
    OMOBJ *obj = lbl_1_bss_558;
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

/* Spawn count dust particles around pos (spread radius in x/y, 10 in z) with random upward-ish accel. */
void fn_1_CBB4(s32 count, f32 radius, Vec *pos)
{
    Vec start;
    Vec vel;
    OMOBJ *obj;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 model;
    s32 i;
    s32 j;

    for (i = 0; i < count; i++) {
        start.x = pos->x + radius * (3.0517578125e-05 * (f32)((s32)(frand() & 0xFFFF) - 0x8000));
        start.y = pos->y + radius * (3.0517578125e-05 * (f32)((s32)(frand() & 0xFFFF) - 0x8000));
        start.z = pos->z + 10.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
        vel.x = 5.0 * (3.0517578125e-05 * (f32)((s32)(frand() & 0xFFFF) - 0x8000));
        vel.y = 2.0 + 4.0 * (1.52587890625e-05 * (f32)(s32)(frand() & 0xFFFF));
        vel.z = 3.0 * (3.0517578125e-05 * (f32)((s32)(frand() & 0xFFFF) - 0x8000));
        obj = lbl_1_bss_558;
        model = obj->mdlId[0];
        set = Hu3DData[model].hookData;
        p = set->data;
        for (j = 0; j < set->maxCnt; j++, p++) {
            if (p->time < 0) {
                p->time = 0;
                p->pos = start;
                p->accel = vel;
                break;
            }
        }
    }
}

/* Start one dust particle of color index colorIdx for racerNo, with scale scaleBase (second particle set). */
void fn_1_CEC0(s32 racerNo, s32 colorIdx, s32 scaleBase)
{
    OMOBJ *obj;
    HU3D_PARTICLE *set;
    HU3D_PARTICLE_DATA *p;
    s32 model;
    s32 j;

    obj = lbl_1_bss_558;
    model = *(s16 *)((u8 *)*(void **)((u8 *)obj + 0x40) + 2);
    set = *(HU3D_PARTICLE **)((u8 *)Hu3DData + model * 0x134 + 0x120);
    p = set->data;
    for (j = 0; j < set->maxCnt; j++, p++) {
        if (p->time < 0) {
            p->time = 0;
            p->parManId = (s16)racerNo;
            p->color = lbl_1_data_530[colorIdx];
            p->accel.y = (f32)scaleBase;
            p->accel.z = 1.0f;
            break;
        }
    }
}

/* Read camera state of every camera in mask into the camera manager and the CenterM/CRotM/CZoomM globals. */
void fn_1_278C(u32 mask, s32 model)
{
    OMOBJ *obj = lbl_1_bss_2F4;
    M773CAMWORK *work = obj->data;
    M773CAM *cam;
    M773CAM *c;
    M773CAMWORK *work2;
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

/* Scene object init for the first instance: set the light, read the camera, then run fn_1_9C3C. */
void fn_1_9BC4(OMOBJ *obj)
{
    M773SCENE *scene = obj->data;
    s32 model = *obj->mdlId;

    if (scene->index == 0) {
        fn_1_1118(model, NULL, 1);
        fn_1_278C(1, model);
    }
    obj->objFunc = fn_1_9C3C;
}

void fn_1_9CB8(OMOBJ *obj)
{
}

void fn_1_9CA8(OMOBJ *obj)
{
    obj->objFunc = fn_1_9CB8;
}

/* Try to start a hit cooldown for racer `idx` (90 frames). Fails while it still runs; the other racer gets at least 45. */
s32 fn_1_9D5C(s32 idx)
{
    s32 other = idx ^ 1;
    s32 time = 0x5A;
    s32 other_min = 0x2D;

    if (lbl_1_bss_340[idx] > 0) {
        return 0;
    }
    lbl_1_bss_340[idx] = time;
    if (lbl_1_bss_340[other] < other_min) {
        lbl_1_bss_340[other] += other_min;
    }
    return 1;
}

#pragma dont_inline on
/* Pointer table in the hook data of the effect model bss_558[1] (0x28 slots). */
typedef struct M773PtrList_s {
    void *entry[0x28];
} M773PTRLIST;

/* Register an entry pointer in the first free slot of the effect model's pointer table. */
void fn_1_D0D8(void *entry)
{
    OMOBJ *obj = lbl_1_bss_558;
    s32 model = obj->mdlId[2];
    HU3D_MODEL *m = &Hu3DData[model];
    M773PTRLIST *list = m->hookData;
    void **slot = list->entry;
    s32 i = 0;

    while (i < 0x28) {
        if (*slot == NULL) {
            *slot = entry;
            break;
        }
        i++;
        slot++;
    }
}

/* Scene object init, kind 2: 20 lanes (type 3 bodies, radius 75) with model 0x97000B. */
void fn_1_9E00(OMOBJ *obj)
{
    M773SCENE *scene = obj->data;
    s32 size = 20 * sizeof(M773LANEA);
    M773LANEA *lane;
    M773BODY *body;
    s32 i;
    s32 model;

    lane = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->lanes = (M773LANE *)lane;
    memset(lane, 0, size);
    i = 0;
    while (i < 20) {
        model = fn_1_4DF4(0x97000B);
        lane->model = model;
        Hu3DModelLayerSet(model, 5);
        Hu3DModelAttrSet(model, 0x40000001);
        Hu3DModelAttrSet(model, 1);
        body = &lane->body;
        body->active = 0;
        body->mask = 0x8F;
        body->type = 3;
        body->id = i;
        body->kind = 0;
        body->obj = obj;
        body->ignore = (s32)obj;
        body->update = NULL;
        body->hit = NULL;
        body->pos = &lane->pos;
        body->vel = &lane->vel;
        body->lastPos = *body->pos;
        body->radius = 75.0f;
        body->unk4C = 0.0f;
        body->height = 50.0f;
        body->unk54 = 1.0f;
        fn_1_EE80(body);
        fn_1_D0D8(&lane->ext);
        i++;
        lane++;
    }
    obj->objFunc = fn_1_9FE0;
}

#pragma dont_inline reset
/* Mark the first free kind 2 lane as active and give it id `id`. */
void fn_1_9F7C(OMOBJ *obj, s32 id)
{
    M773SCENE *scene = obj->data;
    M773LANEA *lane = (M773LANEA *)scene->lanes;
    s32 i;

    for (i = 0; i < 20; i++, lane++) {
        if (lane->active == 0) {
            lane->active++;
            lane->id = id;
            break;
        }
    }
}
#pragma dont_inline on

#pragma dont_inline reset
/* Kind 2 scene object update: a timer picks a random column (0..3) and starts a falling object there (each column has a
 * cooldown, see fn_1_9D5C); every active lane is moved and retired once it has risen back up. */
void fn_1_9FE0(OMOBJ *obj)
{
    M773SCENE *scene = obj->data;
    M773LANEA *lane;
    Vec pos;
    Vec *vp;
    s32 i;
    s32 n;
    s32 ok;

    switch (scene->cpuState) {
    case 0:
        scene->cpuState++;
    case 1:
        scene->cpuState++;
    case 2:
        if (fn_1_D7C(1) == 0) {
            break;
        }
        scene->cpuState++;
        scene->timer = 120.0 + (s32)(60.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
    case 3:
        if (MgSeqModeGet() == 6) {
            scene->cpuState++;
            break;
        }
        if (--scene->timer > 0) {
            break;
        }
        n = (s32)(4.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        if (fn_1_9D5C(n) != 0) {
            fn_1_DF8(n >> 1, &pos);
            if (pos.y < 2350.0) {
                fn_1_9F7C(obj, n);
            }
            scene->timer = 30.0 + (s32)(120.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        }
        break;
    case 4:
        if (fn_1_D7C(3) != 0) {
            scene->cpuState++;
            for (i = 0, lane = (M773LANEA *)scene->lanes; i < 20; i++, lane++) {
                lane->active = 0;
                lane->flag = 0;
                Hu3DModelAttrSet((s16)lane->model, 1);
                lane->body.active &= ~1;
                lane->ext.enable = 0;
            }
        }
        break;
    }
    for (i = 0, lane = (M773LANEA *)scene->lanes; i < 20; i++, lane++) {
        f32 cap;
        ok = 1;
        switch (lane->active) {
        case 0:
            break;
        case 1:
            lane->active++;
            lane->unk4 = 0;
            lane->pos = ((Vec *)lbl_1_data_4AC)[lane->id];
            vp = &lane->rot;
            vp->x = vp->y = vp->z = 0.0f;
            vp = &lane->vel;
            vp->x = vp->z = 0.0f;
            vp->y = -15.833333f;
            lane->flag = 1;
            Hu3DModelAttrReset((s16)lane->model, 1);
            lane->body.active |= 1;
            lane->ext.enable = 1;
            lane->ext.startPos = lane->pos;
        case 2:
            Hu3D3Dto2D(&lane->pos, 1, &pos);
            if (pos.y < 0.0 || pos.y > 480.0f) {
                ok = 0;
            }
            if (ok != 0) {
                lane->active++;
                HuAudFXPlay(lane->pos.x < 0.0 ? 0x747 : 0x748);
            }
        case 3:
            if (lane->body.status != 0) {
                lane->body.active &= ~1;
            }
            fn_1_DF8(lane->id >> 1, &pos);
            if (!(lane->pos.y > 150.0 + pos.y)) {
                lane->active = 4;
            }
            break;
        case 4:
            if (lane->body.status != 0) {
                lane->body.active &= ~1;
            }
            lane->vel.y += 2.5;
            cap = 66.666664f;
            if (lane->vel.y > cap) {
                lane->vel.y = cap;
            }
            if (!(lane->pos.y < lane->ext.startPos.y)) {
                lane->active = 0;
                lane->flag = 0;
                Hu3DModelAttrSet((s16)lane->model, 1);
                lane->body.active &= ~1;
                lane->ext.enable = 0;
            }
            break;
        }
        if (lane->flag != 0) {
            PSVECAdd(&lane->pos, &lane->vel, &lane->pos);
            Hu3DModelPosSetV((s16)lane->model, &lane->pos);
            Hu3DModelRotSetV((s16)lane->model, &lane->rot);
            lane->ext.posCopy = lane->pos;
        }
    }
}
#pragma dont_inline on

/* Scene object init, kind 3: 20 lanes (type 4 bodies, radius 75) with model 0x97000C. */
void fn_1_A67C(OMOBJ *obj)
{
    typedef struct {
        u8 unk0[0x10];
        Vec pos;
        u8 unk1C[0xC];
        Vec vel;
        s32 model;
        M773BODY body;
        u8 unk90[0x128 - 0x90];
    } LANE;
    LANE *lane;
    s32 i;
    M773SCENE *scene;
    s32 size;
    s32 model;
    M773BODY *body;

    scene = obj->data;
    size = 20 * sizeof(LANE);
    lane = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->lanes = (M773LANE *)lane;
    memset(lane, 0, size);
    for (i = 0; i < 20;) {
        lane->model = model = fn_1_4DF4(0x97000C);
        Hu3DModelLayerSet(model, 5);
        Hu3DModelAttrSet(model, 1);
        body = &lane->body;
        body->active = 0;
        body->mask = 0x10F;
        body->type = 4;
        body->id = i;
        body->kind = 0;
        body->obj = obj;
        body->ignore = (s32)obj;
        body->update = NULL;
        body->hit = NULL;
        body->pos = &lane->pos;
        body->vel = &lane->vel;
        body->lastPos = *body->pos;
        body->radius = 75.0f;
        body->unk4C = 0.0f;
        body->height = 50.0f;
        body->unk54 = 1.0f;
        fn_1_EE80(body);
        i++;
        lane++;
    }
    obj->objFunc = fn_1_A844;
}

#pragma dont_inline reset
/* Mark the first free kind 3 lane as active and give it id `id`. */
void fn_1_A7E0(OMOBJ *obj, s32 id)
{
    M773SCENE *scene = obj->data;
    M773LANEB *lane = (M773LANEB *)scene->lanes;
    s32 i;

    for (i = 0; i < 20; i++, lane++) {
        if (lane->active == 0) {
            lane->active++;
            lane->id = id;
            break;
        }
    }
}
#pragma dont_inline on

#pragma dont_inline reset
/* Kind 3 scene object update: like kind 2 (random column, per column cooldown), but the lanes fall spinning and bounce
 * sideways when they hit something (body status), then leave through the bottom. The first start also claims lanes
 * for columns 0 and 3. */
void fn_1_A844(OMOBJ *obj)
{
    M773SCENE *scene = obj->data;
    M773LANEB *lane;
    Vec pos;
    Vec *vp;
    s32 i;
    s32 n;
    s32 ok;

    switch (scene->cpuState) {
    case 0:
        scene->cpuState++;
    case 1:
        if (fn_1_D7C(0) == 0) {
            break;
        }
        fn_1_A7E0(obj, 0);
        fn_1_A7E0(obj, 3);
        scene->cpuState++;
    case 2:
        if (fn_1_D7C(1) != 0) {
            scene->cpuState++;
            scene->timer = 180.0 + (s32)(60.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        } else {
            break;
        }
    case 3:
        if (MgSeqModeGet() == 6) {
            scene->cpuState++;
            break;
        }
        if (--scene->timer > 0) {
            break;
        }
        n = (s32)(4.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        if (fn_1_9D5C(n) != 0) {
            fn_1_DF8(n >> 1, &pos);
            if (pos.y < 2350.0) {
                fn_1_A7E0(obj, n);
            }
            scene->timer = 30.0 + (s32)(120.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
        }
        break;
    case 4:
        if (fn_1_D7C(3) != 0) {
            scene->cpuState++;
            for (i = 0, lane = (M773LANEB *)scene->lanes; i < 20; i++, lane++) {
                lane->active = 0;
                lane->flag = 0;
                Hu3DModelAttrSet((s16)lane->model, 1);
                lane->body.active &= ~1;
            }
        }
        break;
    }
    for (i = 0, lane = (M773LANEB *)scene->lanes; i < 20; i++, lane++) {
        f32 cap;
        ok = 1;
        switch (lane->active) {
        case 0:
            break;
        case 1:
            lane->active++;
            lane->unk4 = 0;
            lane->pos = ((Vec *)lbl_1_data_4DC)[lane->id];
            vp = &lane->rot;
            vp->x = 180.0f;
            vp->y = vp->z = 0.0f;
            vp = &lane->vel;
            vp->x = vp->z = 0.0f;
            vp->y = -15.833333f;
            lane->flag = 1;
            Hu3DModelAttrReset((s16)lane->model, 1);
            lane->body.active |= 1;
        case 2:
            Hu3D3Dto2D(&lane->pos, 1, &pos);
            if (pos.y < 0.0 || pos.y > 480.0f) {
                ok = 0;
            }
            if (ok != 0) {
                lane->active++;
                HuAudFXPlay(lane->pos.x < 0.0 ? 0x749 : 0x74A);
            }
        case 3:
            if (ok != 0) {
                lane->rot.x += 4.0;
            }
            if (lane->body.status == 0) {
                goto check;
            }
            lane->active = 4;
            lane->body.active &= ~1;
            lane->vel.x = lbl_1_data_50C[lane->id];
            lane->vel.y = 13.333333f;
        case 4:
            lane->vel.x *= 0.92;
            lane->vel.y = lane->vel.y - 2.0;
            cap = -25.0f;
            if (lane->vel.y < cap) {
                lane->vel.y = cap;
            }
        check:
            if (!(lane->pos.y > -500.0)) {
                lane->active = 0;
                lane->flag = 0;
                Hu3DModelAttrSet((s16)lane->model, 1);
                lane->body.active &= ~1;
            }
            break;
        }
        if (lane->flag != 0) {
            PSVECAdd(&lane->pos, &lane->vel, &lane->pos);
            Hu3DModelPosSetV((s16)lane->model, &lane->pos);
            Hu3DModelRotSetV((s16)lane->model, &lane->rot);
        }
    }
}
#pragma dont_inline on

/* One of the 0x3C small effect entries of the effect object. */
typedef struct M773Dust_s {
    /* 0x00 */ s32 active;
    /* 0x04 */ s32 unk4;
    /* 0x08 */ s32 flag;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec rot;
    /* 0x24 */ Vec vel;
    /* 0x30 */ s32 model;
} M773DUST; /* size 0x34 */

/* Scene object init, effect list: 0x3C small models (model 0x97000D, layer 7). */
void fn_1_AFA0(OMOBJ *obj)
{
    s32 *dust;
    s32 i;
    M773SCENE *scene;
    s32 size;
    s32 model;

    scene = (M773SCENE *)obj->data;
    size = 0x3C * 0x34;
    dust = HuMemDirectMallocNum(HEAP_SYSTEM, size, HU_MEMNUM_OVL);
    scene->lanes = (M773LANE *)dust;
    memset(dust, 0, size);
    for (i = 0; i < 0x3C;) {
        dust[12] = model = fn_1_4DF4(0x97000D);
        Hu3DModelLayerSet(model, 7);
        Hu3DModelAttrSet(model, 1);
        i++;
        dust += 13;
    }
    obj->objFunc = fn_1_B0C8;
}

/* Spawn an effect at pos in the first free entry. */
void fn_1_B050(OMOBJ *obj, Vec *pos)
{
    M773SCENE *scene = obj->data;
    M773DUST *dust = (M773DUST *)scene->lanes;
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
#pragma dont_inline reset

/* Effect object update: spawns puffs along the racer track and animates them. */
void fn_1_B0C8(OMOBJ *obj)
{
    struct M773Dust_s {
        s32 active;
        s32 unk4;
        s32 flag;
        Vec pos;
        Vec rot;
        Vec vel;
        s32 model;
    };
    M773SCENE *scene = obj->data;
    struct M773Dust_s *dust;
    Vec *vel;
    Vec pos;
    Vec spawn;
    f32 lim;
    s32 i;

    fn_1_DF8(0, &pos);
    switch (scene->cpuState) {
        case 0:
            scene->cpuState++;
            scene->timer = 30.0 + (s32)(30.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            {
                s32 j;
                for (j = 0; j < 20; j++) {
                    struct M773Dust_s *p;
                    M773SCENE *s4;
                    spawn.x = 800.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                    spawn.y = 2650.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                    spawn.z = 300.0f;
                    {
                        s32 k;
                        s4 = obj->data;
                        p = (struct M773Dust_s *)s4->lanes;
                        for (k = 0; k < 0x3C; k++, p++) {
                            if (p->active == 0) {
                                p->active++;
                                p->pos = spawn;
                                break;
                            }
                        }
                    }
                }
            }
        case 1:
            if (fn_1_D7C(3) != 0) {
                scene->cpuState++;
                for (i = 0, dust = (struct M773Dust_s *)scene->lanes; i < 0x3C; i++, dust++) {
                    dust->active = 0;
                    dust->flag = 0;
                    Hu3DModelAttrSet((s16)dust->model, 1);
                }
            } else {
                if (--scene->timer > 0) {
                    break;
                }
                spawn.x = 800.0 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                spawn.y = 1500.0 + pos.y;
                spawn.z = 300.0f;
                {
                    struct M773Dust_s *p;
                    M773SCENE *s5;
                    s32 k;
                    s5 = obj->data;
                    p = (struct M773Dust_s *)s5->lanes;
                    for (k = 0; k < 0x3C; k++, p++) {
                        if (p->active == 0) {
                            p->active++;
                            p->pos = spawn;
                            break;
                        }
                    }
                }
                scene->timer = 30.0 + (s32)(30.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF)));
            }
            break;
    }
    for (i = 0, dust = (struct M773Dust_s *)scene->lanes; i < 0x3C; i++, dust++) {
        switch (dust->active) {
            case 0:
                break;
            case 1:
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
            case 2:
                dust->rot.x += 3.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                dust->rot.y += 3.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                dust->rot.z += 3.0 * (0.0000152587890625 * (f32)(s32)(frand() & 0xFFFF));
                dust->vel.x += 0.03 * sin(3.141592653589793 * dust->rot.x / 180.0);
                dust->vel.y += 0.2 * (0.000030517578125 * (f32)(s32)((frand() & 0xFFFF) - 0x8000));
                lim = -0.8333333f;
                if (dust->vel.y > lim) {
                    dust->vel.y = lim;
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

#pragma dont_inline on
/* Camera follow object update (kind 5): sync the model to the racer, publish the height and track the head bone. */
void fn_1_BE8C(OMOBJ *obj)
{
    M773SCENE *scene = obj->data;
    M773RACER *racer = (M773RACER *)scene;
    s32 model = *obj->mdlId;
    Vec pos;

    fn_1_8FAC(racer, model);
    pos = racer->pos;
    pos.x = scene->startPos.x;
    fn_1_DCC(racer->racerNo, &pos);
    Hu3DModelObjPosGet(model, lbl_1_data_51C, &racer->unk128);
    racer->unk128.y += 100.0;
    if (fn_1_D7C(3) != 0) {
        Hu3DModelShadowSet(model);
    }
}

/* Scene object init, kind 5: the extra racer (racer 1, COM level 4) with a body of type 5. */
void fn_1_B8C0(OMOBJ *obj)
{
    M773SCENE *scene = obj->data;
    M773RACER *racer = (M773RACER *)scene;
    M773PARAMS *params = &racer->params;
    s32 model = *obj->mdlId;
    M773BODY *body;

    obj->work[0] = 1;
    racer->racerNo = 1;
    racer->side = 0;
    racer->slot = 1;
    racer->iscom = 1;
    racer->dif = 4;
    racer->camMask = 0xFFFF;
    racer->params = lbl_1_data_26C;
    body = &racer->body;
    body->active = 1;
    body->mask = 0x3CF;
    body->type = 5;
    body->id = 0;
    body->kind = 0;
    body->obj = obj;
    body->update = fn_1_BE8C;
    body->hit = fn_1_8808;
    body->pos = &racer->savePos;
    body->vel = &racer->vel;
    body->radius = params->unk0;
    body->unk4C = 0.0f;
    body->height = racer->params.height;
    body->unk54 = 0.0f;
    fn_1_EE80(body);
    fn_1_6DEC(racer);
    scene->startPos = racer->pos;
    fn_1_E5C(obj->work[0], racer->racerNo, 0xF);
    fn_1_973C(obj, 0);
    obj->objFunc = fn_1_BA48;
}
#pragma dont_inline reset
