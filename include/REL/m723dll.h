#ifndef _REL_M723DLL_H
#define _REL_M723DLL_H

/* m723dll (4 players, 1 against 3): types, prototypes and shared helpers of its source files. */

#include "dolphin.h"
#include "game/mgseq.h"
#include "game/mgtimer.h"
#include "game/memory.h"
#include "math.h"
#include "game/object.h"
#include "game/hu3d.h"
#include "game/audio.h"
#include "game/frand.h"
#include "game/gamemes.h"
#include "game/sprite.h"
#include "game/gamework.h"
#include "game/charman.h"
#include "game/pad.h"
#include "game/hsfex.h"
#include "game/wipe.h"
#include "game/flag.h"
#include "game/mgactor.h"

/* Names starting with fn_1_ and lbl_1_ carry the address in the original module. */

struct M723Boat_s;
struct M723Fx_s;
struct M723House_s;
struct M723Obj34_s;
struct M723Obj38_s;
struct M723Obj3C_s;
struct M723Part_s;
struct M723Ship_s;
struct M723Stage_s;

/* Sequence mode callbacks (MGSEQFUNC): lbl_1_data_0 table and fn_1_344 hook. */
void fn_1_1D4(s16 mode, s16 frame);
void fn_1_1F4(s16 mode, s16 frame);
void fn_1_1F8(s16 mode, s16 frame);
void fn_1_1FC(s16 mode, s16 frame);
void fn_1_200(s16 mode, s16 frame);
void fn_1_204(s16 mode, s16 frame);
void fn_1_208(s16 mode, s16 frame);
void fn_1_20C(s16 mode, s16 frame);
void fn_1_210(s16 mode, s16 frame);
void fn_1_344(s16 mode, s16 frame);
typedef void (*M723VFUNC)(void *self);

/* Base object (C++ class with a vtable); the OMOBJ's work[0] points back at it. */
typedef struct M723Base_s {
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 */ M723VFUNC *vtbl; /* [2] = update */
    /* 0x08 */ s16 prio;
    /* 0x0A */ u16 mdlcnt;
    /* 0x0C */ u16 mtncnt;
} M723BASE; /* size 0x10 */

/* Hu3D hook model class (vtable at +8); hookData of the model points back at it. */
typedef struct M723Hook_s {
    /* 0x00 */ HU3DMODEL *model;
    /* 0x04 */ s16 mdl;
    /* 0x08 */ M723VFUNC *vtbl; /* [2] = draw */
} M723HOOK; /* size 0xC */

typedef struct M723Game_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ ANIMDATA *anim[1];
    /* 0x14 */ s16 unk14;
    /* 0x16 */ u8 unk16[2];
    /* 0x18 */ s32 seNo;
    /* 0x1C */ u8 unk1C;
    /* 0x1D */ u8 unk1D;
    /* 0x1E */ u8 unk1E;
    /* 0x1F */ u8 unk1F;
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 startStep;
    /* 0x28 */ s32 endStep;
    /* 0x2C */ u8 unk2C[8];
    /* 0x34 */ u8 active;
    /* 0x35 */ u8 unk35[3];
} M723GAME; /* size 0x38 */

void fn_1_12A0(M723GAME *self);
void fn_1_18DC(M723GAME *game);
void fn_1_1BAC(M723GAME *game);
void fn_1_1C20(M723GAME *game);
void fn_1_42A0(s16 idx, s32 cam);
void fn_1_43F0(s32 cam);
u8 fn_1_44B8(s32 cam);
void fn_1_2ACC(f32 *angle);
void fn_1_291C(Vec *in, Vec *out);
void fn_1_344C(Vec *pos, s32 cam);
void fn_1_36E4(s32 seId, Vec *pos, s32 vol, f32 minPan, f32 maxPan, s32 cam);
void fn_1_39B8(s16 mdl, f32 r, f32 g, f32 b);
void *fn_1_3A84(s32 size);
void fn_1_4110(s32 cam);
void fn_1_4068(void);
void fn_1_3AE4(void *ptr);
void fn_1_3B70(void);
void fn_1_3ED0(s32 idx);

#pragma cplusplus on
/* The original's C++ vector class: it has a user assignment operator, so assigning one copies field by field. */
typedef struct M723Vec {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 z;

    M723Vec &operator=(const M723Vec &o)
    {
        x = o.x;
        y = o.y;
        z = o.z;
        return *this;
    }
} M723Vec;

extern "C" M723Vec fn_1_5094(Vec eye, Vec target);
#pragma cplusplus reset

void fn_1_4C30(s32 cam);
void fn_1_5150(Vec eye, Vec target, s32 cam);
void fn_1_56D8(OMOBJ *obj);
void fn_1_5718(s32 cam);
void fn_1_8DE0(struct M723Fx_s *fx, f32 (*view)[4]);
void fn_1_82CC(struct M723Obj3C_s *self);
void fn_1_8640(struct M723Obj3C_s *self);
void fn_1_8900(struct M723Obj3C_s *self);

typedef struct M711LNode_s {
    /* 0x0 */ struct M711LNode_s *next;
    /* 0x4 */ struct M711LNode_s *prev;
} LNODE;

typedef struct M711Fx_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model;
    /* 0x0C */ s32 time;
} M711FX;

void fn_1_9390(M711FX *fx);
void fn_1_994C(struct M723Ship_s *self);
void fn_1_9AD8(struct M723Ship_s *self);
void fn_1_9B94(struct M723Ship_s *self);
void fn_1_9E1C(struct M723Ship_s *self);
void fn_1_BA10(struct M723Boat_s *self);
void fn_1_BD54(struct M723Boat_s *self);
void fn_1_BE80(struct M723Boat_s *self);
u8 fn_1_DFD0(struct M723House_s *self, Vec *dir);
u8 fn_1_E23C(u8 *obj);
void fn_1_C268(struct M723Boat_s *self);
void fn_1_C5FC(struct M723Boat_s *self);
u8 fn_1_CCB4(struct M723Boat_s *self, s32 idx);
u8 fn_1_E244(struct M723House_s *self, Vec *out);
void fn_1_E338(struct M723House_s *self);
void fn_1_E45C(struct M723House_s *self);
void fn_1_E7A0(struct M723House_s *self);
void fn_1_E9F8(struct M723House_s *self);
void fn_1_F654(struct M723Stage_s *self, Vec push);
void fn_1_F760(struct M723Stage_s *self, u8 drift, f32 rate);
void fn_1_F914(struct M723Stage_s *self);
void fn_1_FA00(struct M723Stage_s *self);
void fn_1_FADC(struct M723Stage_s *self);
void fn_1_FBC8(struct M723Stage_s *self);
void fn_1_FEBC(struct M723Stage_s *self);
void fn_1_100B0(struct M723Stage_s *self);
void fn_1_102E0(struct M723Stage_s *self);
void fn_1_10890(struct M723Stage_s *self);
void fn_1_10B74(struct M723Stage_s *self);
void fn_1_11100(struct M723Stage_s *self);
void fn_1_11404(struct M723Stage_s *self);
void fn_1_116A8(struct M723Stage_s *self);
void fn_1_117A0(struct M723Stage_s *self);
void fn_1_11AD4(struct M723Stage_s *self);
void *fn_1_11EC4(void *self, s16 del);
void fn_1_12180(struct M723Part_s *self, Vec pos, Vec dir);
void fn_1_12354(struct M723Part_s *self);
void fn_1_127BC(struct M723Part_s *self);
void fn_1_12D74(struct M723Obj34_s *self, s32 idx, f32 z);
void fn_1_132AC(struct M723Obj34_s *self);
void fn_1_13378(struct M723Obj34_s *self);
void fn_1_1348C(struct M723Obj34_s *self);
void fn_1_13618(struct M723Obj34_s *self);
void fn_1_13EF8(struct M723Obj38_s *self, s32 n, f32 x);
void fn_1_144CC(struct M723Obj38_s *self);
void fn_1_157A4(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
void ObjectSetup(void);
void *fn_1_7BD8(void *obj, s16 del);
void *fn_1_137F8(void *obj, s16 del);
void *fn_1_12B54(void *obj, s16 del);
void *fn_1_94DC(void *obj, s16 del);
void *fn_1_B2E0(void *obj, s16 del);
void *fn_1_EF70(void *obj, s16 del);
void *fn_1_DB2C(void *obj, s16 del);
void fn_1_190(void);
void fn_1_888(M723GAME *game);
struct M723List_s *fn_1_6700(struct M723List_s *self);
void *fn_1_ECC0(void *self, s16 *mdls);
void *fn_1_DA54(void *self, s16 idx, s16 *mdls, Vec pos);
struct M723Obj34_s *fn_1_12AB0(struct M723Obj34_s *self, s16 *mdls);
struct M723Obj38_s *fn_1_13754(struct M723Obj38_s *self, s16 *mdls);
void *fn_1_7B58(void *self);
void fn_1_4190(s32 dataNum);
M723GAME *fn_1_778(M723GAME *game, s16 del);
M723BASE *fn_1_458(M723BASE *self, s16 del);
void fn_1_504(OMOBJ *obj);
void fn_1_644(HU3DMODEL *model, Mtx *mtx);
M723GAME *fn_1_694(M723GAME *game);

/* Module globals (bss_0). memset clears 0x40 bytes at setup. */
typedef struct M723Glb_s {
    /* 0x00 */ OMOBJMAN *objMan;
    /* 0x04 */ MGTIMER *timer;
    /* 0x08 */ M723GAME *game;
    /* 0x0C */ void *list;
    /* 0x10 */ void *unk10;
    /* 0x14 */ void *unk14[3];
    /* 0x20 */ void *unk20;
    /* 0x24 */ void *unk24[3];
    /* 0x30 */ void *unk30;
    /* 0x34 */ void *unk34;
    /* 0x38 */ void *unk38;
    /* 0x3C */ void *unk3C;
} M723GLB; /* clear size 0x40 */

#pragma cplusplus on
/* Object callback shared by all classes: call the virtual update. */
class M723BaseV {
public:
    /* 0x00 */ OMOBJ *obj;
    /* 0x04 vtable */
    virtual void update() = 0;
};

/* M723HOOK seen from C++: the draw hook is its first virtual. */
class M723HookV {
public:
    /* 0x00 */ HU3DMODEL *model;
    /* 0x04 */ s16 mdl;
    /* 0x08 vtable */
    virtual void draw(Mtx *mtx) = 0;
};
#pragma cplusplus reset

typedef struct M723Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx; /* -1 for a direct function */
    /* 0x08 */ void *fn;
} M723DELEGATE;

#pragma cplusplus on
/* The same delegate seen from C++ (only usable in functions compiled under `#pragma cplusplus on`). */
class M723Obj;

typedef void (M723Obj::*M723STATEFN)();
#pragma cplusplus reset

#define M723_RUNSTATE(obj)                                           do {                                                                 if (*(M723STATEFN *)&(obj)->state) {                                 (((M723Obj *)(obj))->**(M723STATEFN *)&(obj)->state)();         }                                                            } while (0)

/* Assign a state function. */
#define M723_SETSTATE(obj, d)     do {         M723DELEGATE tmp = (d);         (obj)->state = tmp;     } while (0)

/* Player object header shared by the ship (0xAC bytes) and the rival boats (0xE4 bytes). */
typedef struct M723Player_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ M723DELEGATE state;
    /* 0x1C */ s16 no; /* GwPlayerConf index */
    /* 0x1E */ s16 slot;
    /* 0x20 */ s16 padNo;
    /* 0x22 */ s16 chr;
    /* 0x24 */ s16 mdl;
    /* 0x26 */ s16 mdlRef;
    /* 0x28 */ s16 mot[5];
    /* 0x32 */ s16 curMot;
    /* 0x34 */ s16 light;
    /* 0x36 */ u8 unk36[2];
    /* 0x38 */ f32 stk[2];
    /* 0x40 */ u16 btnDown;
    /* 0x42 */ u16 btn;
    /* 0x44 */ Vec pos;
} M723PLAYER; /* size 0x50 */

typedef struct M723Ship_s {
    /* 0x00 */ M723PLAYER p;
    /* 0x50 */ f32 rotY;
    /* 0x54 */ s16 unk54;
    /* 0x56 */ s16 unk56;
    /* 0x58 */ u8 isCom;
    /* 0x59 */ u8 unk59;
    /* 0x5A */ s16 dif;
    /* 0x5C */ f32 inStk[2];
    /* 0x64 */ u16 inBtnDown;
    /* 0x66 */ u16 inBtn;
    /* 0x68 */ Vec aimPos;
    /* 0x74 */ f32 unk74;
    /* 0x78 */ u8 hasTarget;
    /* 0x7C */ Vec target;
    /* 0x88 */ s32 route; /* lbl_1_data_1EC index */
    /* 0x8C */ s32 point;
    /* 0x90 */ s32 step;
    /* 0x94 */ u8 unk94; /* home set by fn_1_A258 */
    /* 0x98 */ Vec home;
    /* 0xA4 */ u8 comActive;
    /* 0xA5 */ u8 unkA5[3];
    /* 0xA8 */ f32 comTime;
} M723SHIP; /* size 0xAC */

typedef struct M723Boat_s {
    /* 0x00 */ M723PLAYER p;
    /* 0x50 */ Vec viewPos; /* start position moved back and up */
    /* 0x5C */ Vec boardPos;
    /* 0x68 */ s16 unk68;
    /* 0x6A */ s16 unk6A;
    /* 0x6C */ u8 unk6C;
    /* 0x6D */ u8 unk6D[3];
    /* 0x70 */ s16 boardMdl;
    /* 0x72 */ s16 boardStep;
    /* 0x74 */ Vec aim;
    /* 0x80 */ Vec vel;
    /* 0x8C */ u8 isCom;
    /* 0x8D */ u8 unk8D;
    /* 0x8E */ s16 dif;
    /* 0x90 */ f32 inStk[2];
    /* 0x98 */ u16 inBtnDown;
    /* 0x9A */ u16 inBtn;
    /* 0x9C */ s32 target; /* stage entry the COM goes for, -1 none */
    /* 0xA0 */ s32 unkA0;
    /* 0xA4 */ f32 wait;
    /* 0xA8 */ u8 unkA8;
    /* 0xAC */ Vec comPos;
    /* 0xB8 */ f32 pressTime;
    /* 0xBC */ f32 unkBC; /* distance to the COM goal */
    /* 0xC0 */ f32 unkC0;
    /* 0xC4 */ f32 unkC4;
    /* 0xC8 */ Vec unkC8;
    /* 0xD4 */ Vec unkD4; /* previous unkC8 */
    /* 0xE0 */ f32 unkE0;
} M723BOAT; /* size 0xE4 */

M723SHIP *fn_1_9420(M723SHIP *self, s16 no, s16 grp);
M723BOAT *fn_1_B224(M723BOAT *self, s16 no, s16 grp);
struct M723Obj30_s *fn_1_145F8(struct M723Obj30_s *self);

/* Model load table entry (rodata, 0x2C bytes). */
typedef struct M723Model_s {
    /* 0x00 */ u32 dataNum;
    /* 0x04 */ s32 layer; /* -1 for none */
    /* 0x08 */ u8 shadowMap;
    /* 0x09 */ u8 shadow;
    /* 0x0C */ u32 attr;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec rot;
    /* 0x28 */ char **shadowObjs;
} M723MODEL; /* size 0x2C */

void fn_1_1270C(struct M723Part_s *self);
void fn_1_12AAC();
void fn_1_135A4();
void fn_1_14458();
void fn_1_155C0();
void fn_1_156A0();
void fn_1_15760();
void fn_1_157A0();
void fn_1_9418();
void fn_1_6EE8(struct M723List_s *self);

/* Collision body: position at +0xC, radius or segment end at +0x18. */
typedef struct M723Body_s {
    /* 0x00 */ u8 kind;
    /* 0x02 */ u16 id;
    /* 0x04 */ s16 shape;
    /* 0x06 */ u16 mask;
    /* 0x08 */ u16 hit;
    /* 0x0A */ u16 block;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec end; /* x = radius for circles and spheres; segment end for walls */
} M723BODY;

u8 fn_1_6A44(M723BODY *a, M723BODY *b);

/* Per-camera work. Camera `i` renders with camera bit 1 << i. */
typedef struct M723Cam_s {
    /* 0x00 */ s16 mdl[16]; /* camera motion models, one per loaded motion */
    /* 0x20 */ s16 cur; /* playing motion index, -1 for none */
    /* 0x22 */ u8 playing;
    /* 0x24 */ s16 mode;
    /* 0x28 */ s32 frames;
    /* 0x2C */ f32 amp;
    /* 0x30 */ f32 step;
    /* 0x34 */ f32 t;
    /* 0x38 */ f32 angle;
    /* 0x3C */ u8 stopAtZero;
    /* 0x40 */ Vec pos;
    /* 0x4C */ Vec target;
    /* 0x58 */ Vec savedPos;
    /* 0x64 */ Vec savedTarget;
} M723CAM; /* size 0x70 */

typedef struct M723CamWork_s {
    /* 0x00 */ s16 mot[16]; /* loaded camera motions */
    /* 0x20 */ s16 motCnt;
    /* 0x22 */ u8 unk22[2];
    /* 0x24 */ M723CAM cam[1];
    /* 0x94 */ u8 unk94[4];
} M723CAMWORK; /* size 0x98 */

#define M723_CAM(i) (&lbl_1_bss_48.cam[i])

/* Pointer list with 64 slots. */
typedef struct M723List_s {
    /* 0x00 */ void *list[64];
} M723LIST; /* size 0x100 */

/* Segment of the course (XZ plane). */
typedef struct M723Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M723SEG; /* size 0x18 */

typedef struct M723SegEnt_s {
    /* 0x00 */ M723SEG *seg;
    /* 0x04 */ Vec d; /* a - b (y unused) */
    /* 0x10 */ f32 lenSq;
} M723SEGENT; /* size 0x14 */

/* Body registered with the course (walls push it back). */
typedef struct M723CBody_s {
    /* 0x00 */ u8 kind;
    /* 0x01 */ u8 unk1;
    /* 0x02 */ s16 id; /* last wall segment touched */
    /* 0x04 */ s16 prev;
    /* 0x06 */ u8 unk6[2];
    /* 0x08 */ Vec *pos;
    /* 0x0C */ Vec push; /* push direction set by the walls (y unused) */
    /* 0x18 */ f32 radius;
} M723CBODY;

/* Course (heap object, 0x1D0 bytes): wall segments plus up to 10 tracked objects. */
typedef struct M723Course_s {
    /* 0x000 */ M723SEG *segs;
    /* 0x004 */ s32 count;
    /* 0x008 */ M723SEGENT ent[20];
    /* 0x198 */ Vec center;
    /* 0x1A4 */ void *objs[10];
    /* 0x1CC */ s32 unk1CC;
} M723COURSE; /* size 0x1D0 */

void fn_1_7700(M723COURSE *self, s32 obj, s32 seg);

/* Screen effect object (texture capture and blur). */
typedef struct M723Fx_s {
    /* 0x00 */ u8 unk00[0x28];
    /* 0x28 */ GXTexObj capture;
    /* 0x48 */ GXTexObj blur;
    /* 0x68 */ void *captureBuf;
    /* 0x6C */ u8 unk6C[0x84 - 0x6C];
    /* 0x84 */ ANIMDATA *anim;
    /* 0x88 */ Mtx mtx[4];
} M723FX;

typedef struct M723Obj34Item_s {
    /* 0x0 */ s16 mdl[4];
    /* 0x8 */ u8 active;
    /* 0xC */ f32 z;
} M723OBJ34ITEM; /* size 0x10 */

/* Object at bss_0.unk34 (0x90 bytes). */
typedef struct M723Obj34_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ M723DELEGATE state;
    /* 0x1C */ s16 mdl[2];
    /* 0x20 */ s16 mdlA[8];
    /* 0x30 */ s16 mdlB[8];
    /* 0x40 */ u8 unk40;
    /* 0x44 */ M723OBJ34ITEM items[4];
    /* 0x84 */ s16 num;
    /* 0x88 */ f32 unk88;
    /* 0x8C */ s16 step;
} M723OBJ34; /* size 0x90 */

typedef struct M723Obj38Ent_s {
    /* 0x00 */ s16 mdl[3]; /* -1 for none */
    /* 0x06 */ u8 active;
    /* 0x08 */ f32 z;
    /* 0x0C */ Vec pos;
} M723OBJ38ENT; /* size 0x18 */

/* Object at bss_0.unk38 (0x434 bytes). */
typedef struct M723Obj38_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ M723DELEGATE state;
    /* 0x1C */ s16 mdl[24];
    /* 0x4C */ s16 mdlA[8][3];
    /* 0x7C */ s16 mdlB[8][3]; /* -1 for none */
    /* 0xAC */ s16 mdlC[8][3]; /* -1 for none */
    /* 0xDC */ s16 mdlD[8];
    /* 0xEC */ s16 mdlE[8];
    /* 0xFC */ s16 cnt[5]; /* next free model set per type */
    /* 0x106 */ s16 mdlF[13];
    /* 0x120 */ s16 spawnIdx;
    /* 0x124 */ f32 time;
    /* 0x128 */ f32 unk128;
    /* 0x12C */ s16 step;
    /* 0x12E */ u8 unk12E[2];
    /* 0x130 */ M723OBJ38ENT ents[32];
    /* 0x430 */ s16 entCnt;
    /* 0x432 */ u8 unk432[2];
} M723OBJ38; /* size 0x434 */

/* Object at bss_0.unk3C (0x160 bytes) with an embedded hook model. */
typedef struct M723Obj3C_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ M723HOOK hook;
    /* 0x1C */ M723DELEGATE state;
    /* 0x28 */ GXTexObj capture;
    /* 0x48 */ GXTexObj blur;
    /* 0x68 */ void *buf;
    /* 0x6C */ ANIMDATA *anim[5];
    /* 0x80 */ void *buf2;
    /* 0x84 */ ANIMDATA *anim2;
    /* 0x88 */ Mtx mtx[4];
    /* 0x148 */ f32 scrollX;
    /* 0x14C */ f32 speedX;
    /* 0x150 */ f32 scrollY;
    /* 0x154 */ f32 speedY;
    /* 0x158 */ s16 step;
    /* 0x15C */ s32 time;
} M723OBJ3C; /* size 0x160 */

void fn_1_7CB0(M723OBJ3C *self);
void fn_1_7DC4(M723OBJ3C *self);
void fn_1_12BF4(M723OBJ34 *self);
void fn_1_13934(M723OBJ38 *self);
void fn_1_12F74(M723OBJ34 *self);
void fn_1_13D44(M723OBJ38 *self);

/* Spawn schedule of object 38: flag, start, time, entry type (6 ends the list). */
typedef struct M723Spawn_s {
    /* 0x0 */ u8 flag;
    /* 0x4 */ f32 start;
    /* 0x8 */ f32 t;
    /* 0xC */ s16 type;
} M723SPAWN; /* size 0x10 */

/* Object updated by fn_1_15160..fn_1_157A4 (state function at +0x10). */
typedef struct M723Obj15_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ M723DELEGATE state;
} M723OBJ15;

void fn_1_14B38(struct M723Obj30_s *self, s32 set, s32 type);

/* Collision item registered with fn_1_6E64. */
typedef struct M723Coll_s {
    /* 0x00 */ u8 active;
    /* 0x02 */ u16 mask;
    /* 0x04 */ s16 unk4;
    /* 0x06 */ s16 unk6;
    /* 0x08 */ u16 hit; /* mask bits of the items that touched it */
    /* 0x0C */ Vec pos;
    /* 0x18 */ f32 radius;
} M723COLL; /* size 0x1C */

/* Stage (0x280 bytes); its data member at +0x1C starts with the model list. */
typedef struct M723Stage_s {
    /* 0x000 */ M723BASE base;
    /* 0x010 */ M723DELEGATE state;
    /* 0x01C */ s16 mdls[10];
    /* 0x030 */ Vec pos;
    /* 0x03C */ Vec center; /* stage centre point (mg723-null_IN2) */
    /* 0x048 */ f32 flowX;
    /* 0x04C */ f32 flowZ;
    /* 0x050 */ s32 unk50;
    /* 0x054 */ s32 step;
    /* 0x058 */ Vec target;
    /* 0x064 */ Vec start;
    /* 0x070 */ s32 time;
    /* 0x074 */ struct {
        /* 0x00 */ f32 a;
        /* 0x04 */ f32 b;
        /* 0x08 */ f32 push;
        /* 0x0C */ M723COLL coll;
        /* 0x28 */ u8 unk28[0x5C - 0x28];
        /* 0x5C */ s16 mdl; /* splash model shown when the stage sinks */
    } sub;
    /* 0x0D4 */ struct {
        /* 0x0 */ s16 mdl;
        /* 0x4 */ Vec pos;
    } objs[5];
    /* 0x124 */ struct {
        /* 0x00 */ u8 active;
        /* 0x04 */ f32 t;
        /* 0x08 */ f32 t0;
        /* 0x0C */ f32 v;
        /* 0x10 */ f32 speed;
        /* 0x14 */ Vec start;
        /* 0x20 */ M723COLL coll;
        /* 0x3C */ u8 unk3C[0x70 - 0x3C];
    } ents[3]; /* ctor fn_1_EEDC, dtor fn_1_EE84 */
    /* 0x274 */ f32 unk274;
    /* 0x278 */ f32 unk278;
    /* 0x27C */ f32 unk27C;
} M723STAGE; /* size 0x280 */

void fn_1_9554(M723SHIP *self);
void fn_1_97A8(M723SHIP *self, u32 mot, u8 force, u8 loop, f32 speed);
void fn_1_B358(M723BOAT *self);
void fn_1_B86C(M723BOAT *self, u32 mot, u8 force, u8 loop, f32 speed);

/* House (0x88 bytes): model at 0x22 and 16 parts. */
typedef struct M723House_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ M723DELEGATE state;
    /* 0x1C */ s16 mdls[3];
    /* 0x22 */ s16 mdl;
    /* 0x24 */ s16 idx;
    /* 0x28 */ Vec pos;
    /* 0x34 */ Vec rot;
    /* 0x40 */ void *parts[16];
    /* 0x80 */ s16 cur;
    /* 0x82 */ u8 active;
    /* 0x83 */ u8 unk83;
    /* 0x84 */ s16 step;
    /* 0x86 */ u8 unk86[2];
} M723HOUSE; /* size 0x88 */

void fn_1_CA84(M723BOAT *self);
void fn_1_A1F4(M723SHIP *self);
void fn_1_AD40(M723SHIP *self);
void fn_1_AD74(M723SHIP *self);
void fn_1_D8B8(M723BOAT *self);
void fn_1_D8EC(M723BOAT *self);
void fn_1_A838(M723SHIP *self);
u8 fn_1_A258(M723SHIP *self);
void fn_1_A684(M723SHIP *self);
void fn_1_A728(M723SHIP *self);
void fn_1_D51C(M723BOAT *self);
u8 fn_1_CAF0(M723BOAT *self);
void fn_1_CDD0(M723BOAT *self);
void fn_1_CF8C(M723BOAT *self);
void fn_1_D190(M723BOAT *self);
void fn_1_15160(struct M723Obj30_s *self);

/* Object at bss_0.unk30 (0x2C bytes). */
typedef struct M723Obj30_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ M723DELEGATE state;
    /* 0x1C */ ANIMDATA *anim;
    /* 0x20 */ HU3D_PARTICLE *part;
    /* 0x24 */ s16 mdl;
    /* 0x26 */ s16 idx; /* next particle to recycle */
    /* 0x28 */ s32 timer;
} M723OBJ30; /* size 0x2C */

void fn_1_146C8(M723OBJ30 *self);

/* Particle colour ramp per type: from, to, rate. */
typedef struct M723Ramp_s {
    /* 0x0 */ u8 from[4];
    /* 0x4 */ u8 to[4];
    /* 0x8 */ f32 rate;
} M723RAMP; /* size 0xC */

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
void *fn_1_EEDC(void *self);
void *fn_1_EE84(void *self, s16 del);
void fn_1_F048(struct M723Stage_s *self);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);

/* House part (0xB0 bytes). */
typedef struct M723Part_s {
    /* 0x00 */ M723BASE base;
    /* 0x10 */ M723DELEGATE state;
    /* 0x1C */ s16 mdl[3];
    /* 0x22 */ s16 a;
    /* 0x24 */ s16 b;
    /* 0x26 */ u8 show;
    /* 0x27 */ u8 unk27;
    /* 0x28 */ Vec start;
    /* 0x34 */ Vec pos;
    /* 0x40 */ Vec last; /* position before the move */
    /* 0x4C */ Vec vel;
    /* 0x58 */ f32 velY0;
    /* 0x5C */ u8 unk5C;
    /* 0x60 */ M723COLL coll;
    /* 0x7C */ u8 unk7C[0xB0 - 0x7C];
} M723PART; /* size 0xB0 */

void fn_1_11F58(M723PART *self);
void fn_1_DBC8(M723HOUSE *self);
M723BASE *fn_1_3A0(M723BASE *self, s16 prio, u16 mdlcnt, u16 mtncnt);
M723HOOK *fn_1_54C(M723HOOK *self, s16 layer);
M723HOOK *fn_1_5E4(M723HOOK *self, s16 del);
f32 fn_1_1D90(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_1DF4(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_1E70(f32 a, f32 b, s32 cur, s32 max);
f32 fn_1_1EF4(f32 p0, f32 p1, f32 p2, f32 t);
f32 fn_1_1F58(f32 pos, f32 *vel);
void fn_1_1FAC(Vec *out, const Vec *a, const Vec *b, s32 cur, s32 max);
void fn_1_21C8(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_242C(Vec *out, Vec *a, Vec *b, s32 cur, s32 max);
void fn_1_26A8(Vec *out, Vec *p0, Vec *p1, Vec *p2, f32 t);
void fn_1_2B6C(Vec *rot);
f32 fn_1_2D44(f32 x, f32 y);
void fn_1_2E78(f32 *x, f32 *y, f32 max);
void fn_1_3020(s32 *x, s32 *y, f32 max);
void fn_1_3270(f32 *x, f32 *y, f32 max, f32 scale);
void *fn_1_3AB4(u32 size);
void fn_1_3B0C(void *ptr);
void fn_1_4348(s16 idx, s32 cam);
void fn_1_445C(s32 cam);
void fn_1_455C(s32 frames, f32 amp, s32 cam);
#pragma cplusplus on
extern "C" void fn_1_466C(s32 cam);
#pragma cplusplus reset
void fn_1_490C(s32 cam);
void fn_1_49B8(s32 cam);
void fn_1_4B9C(Vec *pos, Vec *target, s32 cam);
void *fn_1_673C(void *self, s16 del);
s32 fn_1_6788(M723BODY *a, M723BODY *b);
s32 fn_1_6864(M723BODY *a, M723BODY *b);
s32 fn_1_6920(M723BODY *a, M723BODY *b);
s32 fn_1_69C8(Vec *pos, M723BODY *obj);
s16 fn_1_6E64(M723LIST *self, void *item);
void fn_1_6EB8(M723LIST *self, s16 idx);
M723COURSE *fn_1_7380(M723COURSE *self);
void *fn_1_73BC(void *self, s16 del);
void fn_1_7408(M723COURSE *self, M723SEG *seg, s32 count);
s16 fn_1_7598(M723COURSE *self, void *obj);
void fn_1_75F8(M723COURSE *self, s16 idx);
void fn_1_762C(M723COURSE *self);
void fn_1_7F7C(Vec *volatile pos, f32 *far);
void fn_1_8008(M723OBJ3C *self);
#pragma cplusplus on
extern "C" void fn_1_8284(M723OBJ3C *self);
#pragma cplusplus reset
void fn_1_8BF0(M723FX *fx, s32 volatile map, s32 volatile id, f32 (*volatile mtx)[4]);
void fn_1_8CE4(M723FX *fx, s32 volatile map, s32 volatile id);
void fn_1_8D30(M723FX *fx, s32 volatile texMap, s32 volatile id);
void fn_1_8D90(s32 unused, GXIndTexStageID stage, GXTexMapID map, GXTexCoordID coord);
void fn_1_985C(M723SHIP *self);
#pragma cplusplus on
extern "C" void fn_1_9A60(M723SHIP *self);
#pragma cplusplus reset
void fn_1_9E18(void);
void fn_1_B920(M723BOAT *self);
#pragma cplusplus on
extern "C" void fn_1_BE38(M723PLAYER *self);
#pragma cplusplus reset
void fn_1_C5F8(void);
void fn_1_DDC4(M723HOUSE *self);
void *fn_1_ED98(void *self, s16 del);
void *fn_1_EE20(void *self, s16 del);
void *fn_1_EF18(void *self, s16 del);
void *fn_1_11D80(void *self, s16 del);
void *fn_1_11DCC(void *self, s16 a, s16 b);
void *fn_1_11E6C(void *self, s16 del);
#pragma cplusplus on
extern "C" void fn_1_13444(M723OBJ34 *self);
#pragma cplusplus reset
void fn_1_13750(void);
void fn_1_14364(M723OBJ38 *self);
#pragma cplusplus on
extern "C" void fn_1_14410(M723OBJ38 *self);
#pragma cplusplus reset
void fn_1_145F4(void);
void *fn_1_1465C(void *self, s16 del);
void fn_1_14940(M723OBJ30 *self, Vec *a, Vec *vel, s32 type, f32 scale, f32 alpha);
#pragma cplusplus on
extern "C" void fn_1_15578(M723OBJ30 *self);
#pragma cplusplus reset

extern const f32 lbl_1_rodata_12C8[2];
extern const f32 lbl_1_rodata_12D0[2];
extern M723GLB lbl_1_bss_0;

static inline f32 M723Abs(f32 x)
{
    return fabsf(x);
}

static inline Vec *M723VecPtr(Vec *v)
{
    return v;
}

static inline void M723VecCopy(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

static inline u8 M723GameFlag1E(void)
{
    M723GAME *game = lbl_1_bss_0.game;

    return game->unk1E;
}

static inline u8 M723GameFlag1D(void)
{
    M723GAME *game = lbl_1_bss_0.game;

    return game->unk1D;
}

static inline Vec M723VecGet(Vec v)
{
    Vec *p = &v;

    return *p;
}

static inline Vec M723StagePosGet(M723STAGE *stage)
{
    return M723VecGet(stage->pos);
}

static inline s16 M723GameMdlGet(s32 no)
{
    M723GAME *game = lbl_1_bss_0.game;
    return game->base.obj->mdlId[no];
}

static inline f32 M723StageFlowXGet(void)
{
    M723STAGE *stage = lbl_1_bss_0.unk20;

    return stage->flowX;
}

static inline f32 M723StageFlowZGet(void)
{
    M723STAGE *stage = lbl_1_bss_0.unk20;

    return stage->flowZ;
}

static inline Vec *M723SePosGet(Vec *pos)
{
    return (Vec *)M723VecPtr(pos); // MATCH HACK
}

static inline void M723StageSePlay(s32 se, Vec pos)
{
    fn_1_36E4(se, M723SePosGet(&pos), 127, 48.0f, 80.0f, 1);
}

static inline void *M723DtorNop(void *self, s16 del)
{
    if (self) {
        if (del > 0) {
            fn_1_3AE4(self);
        }
    }
    return self;
}

#endif
