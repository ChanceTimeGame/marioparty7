#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#include "game/pad.h"
#include "humath.h"
#include "string.h"
#include "game/memory.h"
#include "game/mic.h"
#include "game/animdata.h"
#define STD_NEW fn_1_1B910
#define STD_DELETE fn_1_1BA10
#include "REL/std_views.h"

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
typedef struct M781It_s {
    s32 *p;
    s32 unk;
} M781IT;
typedef struct M781IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M781INTVEC;
typedef struct M781LNode_s {
    /* 0x0 */ struct M781LNode_s *next;
    /* 0x4 */ struct M781LNode_s *prev;
} LNODE;
typedef struct M781Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M781OBJ;
typedef struct M781Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M781VPORT;
typedef struct M781GVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M781GVEC;
typedef struct M781Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M781LOOK;
typedef struct M781Shadow_s {
    /* 0x00 */ M781OBJ base;
    /* 0x10 */ M781VPORT cfg;
    /* 0x34 */ u16 camBit;
    /* 0x36 */ u8 enable : 1;
    u8 flags : 7;
    /* 0x38 */ Vec dir;
    /* 0x44 */ M781INTVEC slotA[16];
    /* 0x104 */ M781INTVEC slotB[16];
} M781SHADOW;
typedef struct M781ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M781SHBUF;
typedef struct M741LNode_s {
    /* 0x0 */ struct M741LNode_s *next;
    /* 0x4 */ struct M741LNode_s *prev;
} LNODE_741;
typedef struct M741Obj_s {
    /* 0x0 */ LNODE_741 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M741OBJ;
typedef struct M741Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M741VPORT;
typedef struct M741IntVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ s32 *data;
} M741INTVEC;
typedef struct M741Shadow_s {
    /* 0x000 */ M741OBJ obj;
    /* 0x010 */ M741VPORT cfg; /* mLeft..mBottom are the shadow extents; fov in radians */
    /* 0x034 */ u16 camBit;
    /* 0x036 */ u8 enable : 1;
    /* 0x036 */ u8 flags : 7;
    /* 0x038 */ Vec dir;
    /* 0x044 */ M741INTVEC slotA[16];
    /* 0x104 */ M741INTVEC slotB[16];
} M741SHADOW;
typedef struct M741ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 f8;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y; -1 = unlimited */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M741SCOREBOX;
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;
typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;
typedef struct M784Spot_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ M784MODELREC sub10;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ s32 index;
    /* 0x28 */ ANIMDATA *anim;
} M784SPOT;
typedef struct M784Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M784VEC;
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE_784;
typedef struct IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} INTVEC;
#define VEC_MAX 0x3FFFFFFF
typedef struct M708SBox_s M708SBOX;
struct M708SBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 gid;
    /* 0x08 */ s32 visible;
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 ax;
    /* 0x18 */ s32 bx;
    /* 0x1C */ s32 ay;
    /* 0x20 */ s32 by;
    /* 0x24 */ f32 posX;
    /* 0x28 */ f32 posY;
};
typedef struct M777Model_s {
    /* 0x0 */ s16 id;
} M777MODEL;
typedef struct M777VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M777VECV;
typedef struct M777Model2_s {
    /* 0x00 */ M777MODEL m;
    /* 0x04 */ M777VECV motions;
    /* 0x10 */ f32 unk10;
} M777MODEL2;
typedef struct M777Wrap_s {
    /* 0x0 */ f32 lo;
    /* 0x4 */ f32 hi;
    /* 0x8 */ f32 range;
    /* 0xC */ f32 cur;
} M777WRAP;
typedef struct M777Splash_s {
    /* 0x00 */ u8 base[4];
    /* 0x04 */ M777MODEL m; /* motion/model wrapper */
    /* 0x06 */ u8 pad6[0x12];
    /* 0x18 */ M777MODEL2 mdl;
    /* 0x2C */ M777WRAP ctl; /* wrapping phase, fn_1_7194 */
    /* 0x3C */ s32 life;
} M777SPLASH;

Vec *fn_1_2BD10(const Vec *dir, Vec *up);
f32 fn_1_2BDAC(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
void fn_1_2BE50(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
M741SHADOW *fn_1_2C0BC(M741SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg);
M781SHADOW *fn_1_2C2D4(M781SHADOW *s, s16 del);
void fn_1_2C368(M781SHADOW *s);
void fn_1_2C37C(M781SHADOW *s);
void fn_1_2C390(M781SHADOW *s, u8 lowRes);
void fn_1_2C3EC(M781SHADOW *s, u8 *rgba);
void fn_1_2C47C(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a);
void fn_1_2C510(M781SHADOW *s, f32 tpLvl);
void fn_1_2C54C(M781SHADOW *s, Vec *dir);
void fn_1_2C580(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_2C720(M781SHADOW *s, s32 val, u16 mask);
void fn_1_2C7D0(M781SHADOW *s, s32 val, u16 mask);
void fn_1_2C888(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_2C934(M781SHADOW *s, s32 val, u16 mask);
void fn_1_2C9F8(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_2CB98(M781SHADOW *s);
void fn_1_2CF74(void);
void fn_1_2CF78(M741INTVEC *thisP);
M781INTVEC *fn_1_2CFA8(M781INTVEC *thisP, s16 del);
void fn_1_2D03C(M741INTVEC *thisP);
M784INTVEC *fn_1_2D06C(M784INTVEC *thisP, s16 del);
void fn_1_2D0F8(M781INTVEC *v, s32 *pos, M781IT *first, M781IT *last, u8 *tag);
void fn_1_2D5F0(M781INTVEC *v, s32 *pos, M781IT *first, M781IT *last, u8 *tag);
INTVEC *fn_1_2DAE8(INTVEC *v, INTVEC *src);
void fn_1_2DB64(INTVEC *v, s32 *first, s32 *last, u8 *tag);
M741SCOREBOX *fn_1_2DD00(M741SCOREBOX *thisP, s32 w, s32 h);
M708SBOX *fn_1_2DDBC(M708SBOX *thisP, s32 n, s32 unused, s32 charNo);
void fn_1_2DF54(M741SCOREBOX *thisP);
f32 fn_1_2E050(M741SCOREBOX *thisP);
f32 fn_1_2E058(M741SCOREBOX *thisP);
void fn_1_2E1EC(M741SCOREBOX *thisP, f32 x, f32 y);
void fn_1_2E440(M741SCOREBOX *thisP, s32 a, s32 b, s32 c, s32 d);
void fn_1_2E4A8(M741SCOREBOX *thisP, s32 x);
void fn_1_2E4E4(M741SCOREBOX *thisP, s32 x);
void fn_1_2E524(M741SCOREBOX *thisP, s32 x);
void fn_1_2E564(M741SCOREBOX *thisP, s32 x);
void fn_1_2E5A4(M741SCOREBOX *thisP, s32 color);
void fn_1_2E5E4(M741SCOREBOX *thisP, f32 level);
void *fn_1_2E710(void *p, s16 del);
void *fn_1_2E770(void *obj, s16 del);
void fn_1_2FF08(void);
/* unknown prototype: Hu3DShadowBuf <- m781DLL:Hu3DShadowBuf */
/* unknown prototype: Hu3DShadowMultiColSet <- m781DLL:Hu3DShadowMultiColSet */
/* unknown prototype: Hu3DShadowMultiCreate <- m781DLL:Hu3DShadowMultiCreate */
/* unknown prototype: Hu3DShadowMultiPosSet <- m781DLL:Hu3DShadowMultiPosSet */
/* unknown prototype: Hu3DShadowMultiSizeSet <- m781DLL:Hu3DShadowMultiSizeSet */
/* unknown prototype: Hu3DShadowMultiTPLvlSet <- m781DLL:Hu3DShadowMultiTPLvlSet */
/* unknown prototype: MgScoreBoxCharColorSet <- m741DLL:MgScoreBoxCharColorSet */
/* unknown prototype: MgScoreBoxCreate <- m741DLL:MgScoreBoxCreate */
s16 MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo);
/* unknown prototype: MgScoreBoxDispSet <- m741DLL:MgScoreBoxDispSet */
/* unknown prototype: MgScoreBoxPosSet <- m741DLL:MgScoreBoxPosSet */
/* unknown prototype: MgScoreBoxTPLvlSet <- m741DLL:MgScoreBoxTPLvlSet */
/* unknown prototype: PSVECNormalize <- m781DLL:PSVECNormalize */
/* unknown prototype: PSVECScale <- m781DLL:PSVECScale */
/* unknown prototype: PSVECSubtract <- m781DLL:PSVECSubtract */
void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
void *fn_1_1B910(u32 size);
void fn_1_1BA10(void *obj);
f32 fn_1_1C628(M781LOOK *look, void *b, M781GVEC *list);
void fn_1_1D598(M741VPORT *v);
void fn_1_1EA24(M781INTVEC *vec, s32 id);
void *fn_1_246BC(M741OBJ *obj, s32 type);
void *fn_1_24798(M781OBJ *thisP, s16 del);
M741INTVEC *fn_1_2E28(M741INTVEC *thisP, s16 del);
void *fn_1_30A30(void *p, s16 del);
void fn_1_353C(M741INTVEC *vec, s32 *pos, s32 n, s32 *val);
void fn_800F6464(void);
int fprintf(FILESTUB *file, const char *fmt, ...);
/* unknown prototype: tan <- m781DLL:tan */
extern FILESTUB __files[];
extern u8 lbl_1_data_820[];
extern u8 lbl_1_data_824[16];
extern u8 lbl_1_data_834[0x1D];
extern u8 lbl_1_data_851[0x1A];
extern char lbl_1_data_86B[];
extern u8 lbl_1_data_888[16];
extern f32 lbl_1_rodata_CC8;
extern f32 lbl_1_rodata_CCC;
extern f64 lbl_1_rodata_CD0;
extern f32 lbl_1_rodata_CD8;
extern f64 lbl_1_rodata_CE0;
extern f32 lbl_1_rodata_CE8;
extern f32 lbl_1_rodata_CEC;
extern f32 lbl_1_rodata_CF0;
extern f64 lbl_1_rodata_CF8;
extern f32 lbl_1_rodata_D08;

/* ---- hand-written functions and data ---- */
/* One life icon: two sprite records (sprite.c M708SPRQ, 0x50 bytes each). The lit heart pops in (scale 4 -> 1)
   and fades in/out; the frame is always shown. */
typedef struct M745Ramp_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M725RAMP;

typedef struct M745SprQ_s {
    /* 0x00 */ s32 id;
    /* 0x04 */ s32 f4;
    /* 0x08 */ s32 bmpNum;
    /* 0x0C */ s32 f0C;
    /* 0x10 */ f32 u0;
    /* 0x14 */ f32 u1;
    /* 0x18 */ f32 v0;
    /* 0x1C */ f32 v1;
    /* 0x20 */ f32 w;
    /* 0x24 */ f32 h;
    /* 0x28 */ f32 f28;
    /* 0x2C */ f32 f2C;
    /* 0x30 */ f32 sx;
    /* 0x34 */ f32 sy;
    /* 0x38 */ GXColor color;
    /* 0x3C */ M725RAMP tween;
} M725SPRQ;
typedef M725SPRQ M725SPRREC;
typedef struct M725Icon_s {
    /* 0x00 */ M725SPRREC lit;
    /* 0x50 */ M725SPRREC frame;
} M725ICON; /* size 0xA0 */
typedef struct M725IconVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M725ICON *data;
} M725ICONVEC;
/* Life box: a score box with one icon per life (M725PLAYER::scoreBox). */
typedef struct M725LifeBox_s {
    /* 0x00 */ M741OBJ base; /* vtbl lbl_1_data_898 */
    /* 0x10 */ M741SCOREBOX box; /* vtbl lbl_1_data_898 + 0x10 */
    /* 0x3C */ M725ICONVEC icons;
    /* 0x48 */ s32 max;
    /* 0x4C */ s32 count; /* lit icons */
} M725LIFEBOX; /* size 0x50 */
#define M725_ICON_MAX (0xFFFFFFFF / sizeof(M725ICON))
extern u8 lbl_1_data_898[];
extern char lbl_1_data_8B4[];
extern char lbl_1_data_8D1[];
extern char lbl_1_data_8EB[];
void *fn_1_30654(void *rec, s32 dataNum, s32 layer);
void *fn_1_3081C(void *dst, void *src);
void fn_1_30CF8(void *rec, f32 x, f32 y);
void fn_1_30D04(void *rec, f32 w, f32 h);
void fn_1_30D10(void *rec, f32 scale);
void fn_1_30D28(void *rec, f32 target, f32 sec);
void fn_1_30DE0(f32 target, f32 sec);
f32 fn_1_30E94(void);
f32 fn_1_30B84(void *rec);
M741SCOREBOX *fn_1_2DE70(M741SCOREBOX *thisP, s32 w, s32 unused, u8 *volatile chars, s32 n);
M741SCOREBOX *fn_1_2DFEC(M741SCOREBOX *thisP, s16 del);
f32 fn_1_2E124(M741SCOREBOX *thisP);
s32 fn_1_2E17C(M741SCOREBOX *thisP);
M725LIFEBOX *fn_1_2E658(M725LIFEBOX *thisP, s32 n, const u32 *volatile ids);
M725LIFEBOX *fn_1_2E7C8(M725LIFEBOX *thisP, s32 n, s32 volatile charNo, const u32 *volatile ids);
M725LIFEBOX *fn_1_2E888(M725LIFEBOX *thisP, s32 n, s32 volatile unused, u8 *volatile chars, const u32 *volatile ids);
void fn_1_2E950(M725LIFEBOX *thisP, s32 n, const u32 *ids);
M725LIFEBOX *fn_1_2EAE4(M725LIFEBOX *thisP, s16 del);
s32 fn_1_2EB90(M725LIFEBOX *thisP, s32 n);
s32 fn_1_2ECBC(M725LIFEBOX *thisP);
s32 fn_1_2EDEC(M725LIFEBOX *thisP);
void fn_1_2EF1C(M725LIFEBOX *thisP, f32 volatile x, f32 volatile y);
BOOL fn_1_2F0AC(M725LIFEBOX *thisP);
BOOL fn_1_2F0C8(M725LIFEBOX *thisP);
void fn_1_2F0DC(void);
void fn_1_2F114(void);
void fn_1_2F14C(M725LIFEBOX *thisP);
void fn_1_2F238(M725ICONVEC *v, M725ICON *pos, u32 n, M725ICON *volatile value);
void fn_1_2FB78(M725ICONVEC *v, u32 n);
void fn_1_2FDC4(M725ICONVEC *v);
M725ICONVEC *fn_1_2FE44(M725ICONVEC *v, s16 del);
/* ---- end hand-written ---- */

static u32 VecAllocMax(void)
{
    return VEC_MAX;
}
static u32 VecMaxSize2(INTVEC *vec)
{
    return VecAllocMax();
}
static u32 VecMaxSize(INTVEC *vec)
{
    return VecMaxSize2(vec);
}
static u32 VecCapacity(INTVEC *vec)
{
    return vec->unk0;
}
static s32 VecDist3(s32 **first, s32 **last)
{
    return *last - *first;
}
static s32 VecDist2(s32 **first, s32 **last)
{
    return VecDist3(first, last);
}
static s32 VecDist(s32 **first, s32 **last)
{
    return VecDist2(first, last);
}
static s32 *VecBegin(INTVEC *v)
{
    s32 **p = &v->data;

    return *p;
}
static s32 *VecAlloc(INTVEC *v, u32 n)
{
    INTVEC *w = v;

    return fn_1_1B910(n * 4);
}

/* fn_1_2BD10 <- m781DLL:fn_1_23B68 (100%) */
/* Picks an up vector that is not parallel to dir. */
Vec *fn_1_2BD10(const Vec *dir, Vec *up)
{
    if (lbl_1_rodata_CC8 == dir->x && lbl_1_rodata_CC8 == dir->z) {
        up->x = lbl_1_rodata_CC8;
        up->y = lbl_1_rodata_CC8;
        up->z = lbl_1_rodata_CCC;
    } else {
        up->x = lbl_1_rodata_CC8;
        up->y = lbl_1_rodata_CCC;
        up->z = lbl_1_rodata_CC8;
    }
    return up;
}

/* fn_1_2BDAC <- m781DLL:fn_1_23C04 (100%) */
/* Distance along dir needed so a view of the given half extent subtends fov; writes the offset to out. */
f32 fn_1_2BDAC(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
{
    f32 dist;
    Vec *o1;
    Vec *o2;
    Vec *o3;

    dist = extent / tan(fov);
    PSVECScale(dir, out, dist);
    o1 = out;
    o2 = o1;
    o3 = o2;
    PSVECSubtract(target, o3, o3);
    return dist;
}

/* fn_1_2BE50 <- m781DLL:fn_1_23CA8 (92%) */
/* Builds a shadow camera looking at target from along dir. */
#pragma cplusplus on
namespace std {
namespace __fn_1_2BE50 {
struct Vec {
    f32 x, y, z;
};
extern "C" double tan(double x);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void PSVECScale(const Vec *in, Vec *out, f32 factor);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiPosSet(const Vec *position, const Vec *up, const Vec *target, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
inline Vec *selectShadowCameraUp(const Vec *direction, Vec *up)
{
    if (0.0f == direction->x && 0.0f == direction->z) {
        up->x = 0.0f;
        up->y = 0.0f;
        up->z = 1.0f;
    } else {
        up->x = 0.0f;
        up->y = 1.0f;
        up->z = 0.0f;
    }
    return up;
}
inline Vec &scaleVector(const Vec *source, Vec *result, const f32 &factor)
{
    PSVECScale(source, result, factor);
    return *result;
}
inline Vec &subtractFrom(const Vec *target, Vec &value)
{
    PSVECSubtract(target, &value, &value);
    return value;
}
inline f32 shadowCameraPosition(Vec *position, const Vec *direction, const Vec *target, f32 extent, f32 angle)
{
    f32 distance = extent / tan(angle);
    subtractFrom(target, scaleVector(direction, position, distance));
    return distance;
}
extern "C" void fn_1_2BE50(s32 camera, const Vec *direction, const Vec *target, f32 width, f32 depth, f32 fov)
{
    f32 angle = 3.141592653589793 * (fov / 2.0f) / 180.0;
    width *= 0.5f;
    depth *= 0.5f;
    Vec position;
    Vec normal;
    Vec up;
    PSVECNormalize(direction, &normal);
    selectShadowCameraUp(direction, &up);
    f32 distance = shadowCameraPosition(&position, &normal, target, width, angle);
    f32 nearPlane = distance - depth;
    f32 farPlane = distance + depth;
    Hu3DShadowMultiCreate(fov, nearPlane, farPlane, camera);
    Hu3DShadowMultiPosSet(&position, &up, target, camera);
    Hu3DShadowMultiSizeSet(480, camera);
    Hu3DShadowMultiTPLvlSet(0.4f, camera);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_2C0BC <- m741DLL:fn_1_254EC (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_2C0BC {
struct Vec {
    f32 x, y, z;
};
struct CategoryList {
    u32 capacity;
    u32 count;
    s32 *data;
    s32 *&storage_ref() { return data; }
    s32 *end() { return storage_ref() + count; }
    void clear() { count = 0; }
    void push_back(const s32 &value);
};
extern "C" void fn_1_353C(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { fn_1_353C(this, end(), 1, value); }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
    f32 clip[2];
};
struct SceneShadow {
    void *link[2];
    void *vtable;
    s32 category;
    CameraPerspective perspective;
    u16 cameraMask;
    u8 collectCategories : 1;
    Vec direction;
    CategoryList categories[16];
    CategoryList spheres[16];
};
extern "C" void fn_1_246BC(SceneShadow *self, s32 category);
extern "C" void *lbl_1_data_824[];
extern "C" const s32 lbl_1_data_820;
extern "C" void fn_1_1D598(CameraPerspective *self);
extern "C" void *fn_1_2D03C(CategoryList *self);
extern "C" void *fn_1_2CFA8(CategoryList *self, s16 mode);
extern "C" void *fn_1_2CF78(CategoryList *self);
extern "C" void *fn_1_2E28(CategoryList *self, s16 mode);
extern "C" void __construct_array(void *array, void *(*ctor)(CategoryList *), void *(*dtor)(CategoryList *, s16), u32 size, u32 count);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
extern "C" SceneShadow *fn_1_2C0BC(SceneShadow *self, s32 mask, const Vec *direction, f32 fov)
{
    fn_1_246BC(self, 1001);
    self->vtable = lbl_1_data_824;
    fn_1_1D598(&self->perspective);
    self->cameraMask = (u16)mask;
    self->collectCategories = true;
    __construct_array(self->categories, fn_1_2D03C, fn_1_2CFA8, sizeof(CategoryList), 16);
    __construct_array(self->spheres, fn_1_2CF78, fn_1_2E28, sizeof(CategoryList), 16);
    CameraPerspective &camera = self->perspective;
    camera.marginLeft = camera.marginRight = camera.marginTop = camera.marginBottom = 8.0f;
    camera.fovRadians = 3.141592653589793 * fov / 180.0;
    PSVECNormalize(direction, &self->direction);
    Hu3DShadowMultiCreate(180.0 * (camera.fovRadians / 3.141592653589793), 0.1f, 1.0f, mask);
    Hu3DShadowMultiSizeSet(480, mask);
    Hu3DShadowMultiTPLvlSet(0.4f, mask);
    for (s32 index = 0; index < 16; ++index) {
        self->categories[index].clear();
        if (u16(mask) & (1U << index)) {
            self->categories[index].push_back(lbl_1_data_820);
        }
        self->spheres[index].clear();
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_2C2D4 <- m781DLL:fn_1_2412C (100%) */
/* Shadow wrapper destructor. */
M781SHADOW *fn_1_2C2D4(M781SHADOW *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = (void **)lbl_1_data_824;
        __destroy_arr(s->slotB, fn_1_2E28, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_2CFA8, 0xC, 0x10);
        fn_1_24798(&s->base, 0);
        if (del > 0) {
            fn_1_1BA10(s);
        }
    }
    return s;
}

/* fn_1_2C368 <- m781DLL:fn_1_241C0 (100%) */
void fn_1_2C368(M781SHADOW *s)
{
    s->enable = 1;
}

/* fn_1_2C37C <- m781DLL:fn_1_241D4 (100%) */
void fn_1_2C37C(M781SHADOW *s)
{
    s->enable = 0;
}

/* fn_1_2C390 <- m781DLL:fn_1_241E8 (97%) */
/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */
void fn_1_2C390(M781SHADOW *s, u8 lowRes)
{
    u32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

/* fn_1_2C3EC <- m781DLL:fn_1_24244 (100%) */
/* rgba: shadow color in rgb, opacity in alpha. */
void fn_1_2C3EC(M781SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / lbl_1_rodata_CF8, s->camBit);
}

/* fn_1_2C47C <- m781DLL:fn_1_242D4 (100%) */
void fn_1_2C47C(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / lbl_1_rodata_CF8, s->camBit);
}

/* fn_1_2C510 <- m781DLL:fn_1_24368 (100%) */
void fn_1_2C510(M781SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

/* fn_1_2C54C <- m781DLL:fn_1_243A4 (100%) */
void fn_1_2C54C(M781SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

/* fn_1_2C580 <- m781DLL:fn_1_243D8 (53%) */
/* Appends the range [src.begin, src.end) to the slotB array of every camera in mask. */
extern volatile u8 lbl_1_bss_BEA;
extern volatile u8 lbl_1_bss_BE9;
extern volatile u8 lbl_1_bss_BE8;
typedef struct M725It_s {
    s32 *p;
    s32 unk;
} M725IT;
void fn_1_2C580(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotB[i];
                M725IT last;
                M725IT l2;
                M725IT first;
                M725IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M725IT *volatile pl;
                M725IT *volatile pf;
                u8 volatile t0;
                u8 volatile t0b;
                u8 volatile t2;
                u8 volatile t2b;
                u8 volatile t1;
                u8 volatile t1b;
                u8 volatile tag;
                u8 volatile tag2;
                s32 **pd;
                s32 **pd2;
                s32 **pd3;
                s32 *ve;
                s32 *b;
                s32 *e;
                s32 *fp;
                s32 *lp;
                M725IT *plast;
                M725IT *pfirst;

                pd = &src->data;
                e1 = *pd + src->count;
                e2 = e1;
                e = e2;
                pd2 = &src->data;
                b1 = *pd2;
                b2 = b1;
                b = b2;
                pd3 = &v->data;
                v1 = *pd3 + v->count;
                v2 = v1;
                ve = v2;
                t0 = lbl_1_bss_BE8;
                t0b = t0;
                t2 = lbl_1_bss_BEA;
                t2b = t2;
                t1 = lbl_1_bss_BE9;
                t1b = t1;
                lp = e;
                fp = b;
                tag2 = tag;
                ptag = (u8 *)&tag2;
                last.p = lp;
                plast = &last;
                l2 = *plast;
                pl = &l2;
                first.p = fp;
                pfirst = &first;
                f2 = *pfirst;
                pf = &f2;
                fn_1_2D0F8(v, ve, (M781IT *)pf, (M781IT *)pl, ptag);
            }
        }
    }
}

/* fn_1_2C720 <- m781DLL:fn_1_24578 (100%) */
void fn_1_2C720(M781SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotB[i];
                s32 **pd;
                s32 *p;

                pd = &v->data;
                p = *pd + v->count;
                fn_1_353C((M741INTVEC *)v, (s32 *)p, 1, (s32 *)&val);
            }
        }
    }
}

/* fn_1_2C7D0 <- m781DLL:fn_1_24628 (100%) */
void fn_1_2C7D0(M781SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];
                s32 **pd;
                s32 *p;

                v->count = 0;
                pd = &v->data;
                p = *pd + v->count;
                fn_1_353C((M741INTVEC *)v, (s32 *)p, 1, (s32 *)&val);
            }
        }
    }
}

/* fn_1_2C888 <- m781DLL:fn_1_246E0 (100%) */
/* Replaces the slotA array of every camera in mask by a copy of src. */
void fn_1_2C888(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_2DAE8((INTVEC *)v, (INTVEC *)src);
            }
        }
    }
}

/* fn_1_2C934 <- m781DLL:fn_1_2478C (96%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_2C934 {
struct Vec {
    f32 x, y, z;
};
struct CategoryList {
    u32 capacity;
    u32 count;
    s32 *data;
    s32 *&storage_ref() { return data; }
    s32 *end() { return storage_ref() + count; }
    void clear() { count = 0; }
    void push_back(const s32 &value);
};
extern "C" void fn_1_353C(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { fn_1_353C(this, end(), 1, value); }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
    f32 clip[2];
};
struct SceneShadow {
    void *link[2];
    void *vtable;
    s32 category;
    CameraPerspective perspective;
    u16 cameraMask;
    u8 collectCategories : 1;
    Vec direction;
    CategoryList categories[16];
    CategoryList spheres[16];
};
extern "C" void fn_1_2C934(SceneShadow *self, s32 category, u16 mask)
{
    u16 active = self->cameraMask & mask;
    if (active != 0) {
        for (s32 camera = 0; camera < 16; ++camera) {
            if (active & (1U << camera)) {
                self->categories[camera].push_back(category);
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_2C9F8 <- m781DLL:fn_1_24850 (53%) */
/* Appends the range [src.begin, src.end) to the slotA array of every camera in mask. */
extern volatile u8 lbl_1_bss_BED;
extern volatile u8 lbl_1_bss_BEC;
extern volatile u8 lbl_1_bss_BEB;
void fn_1_2C9F8(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];
                M725IT last;
                M725IT l2;
                M725IT first;
                M725IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M725IT *volatile pl;
                M725IT *volatile pf;
                u8 volatile t0;
                u8 volatile t0b;
                u8 volatile t2;
                u8 volatile t2b;
                u8 volatile t1;
                u8 volatile t1b;
                u8 volatile tag;
                u8 volatile tag2;
                s32 **pd;
                s32 **pd2;
                s32 **pd3;
                s32 *ve;
                s32 *b;
                s32 *e;
                s32 *fp;
                s32 *lp;
                M725IT *plast;
                M725IT *pfirst;

                pd = &src->data;
                e1 = *pd + src->count;
                e2 = e1;
                e = e2;
                pd2 = &src->data;
                b1 = *pd2;
                b2 = b1;
                b = b2;
                pd3 = &v->data;
                v1 = *pd3 + v->count;
                v2 = v1;
                ve = v2;
                t0 = lbl_1_bss_BEB;
                t0b = t0;
                t2 = lbl_1_bss_BED;
                t2b = t2;
                t1 = lbl_1_bss_BEC;
                t1b = t1;
                lp = e;
                fp = b;
                tag2 = tag;
                ptag = (u8 *)&tag2;
                last.p = lp;
                plast = &last;
                l2 = *plast;
                pl = &l2;
                first.p = fp;
                pfirst = &first;
                f2 = *pfirst;
                pf = &f2;
                fn_1_2D5F0(v, ve, (M781IT *)pf, (M781IT *)pl, ptag);
            }
        }
    }
}

/* Plain vector<s32>::iterator object (a wrapped pointer, kept in memory). */
typedef struct M725PIt_s {
    /* 0x0 */ s32 *p;
} M725PIT;
/* fn_1_2CB98 <- m781DLL:fn_1_249F0 (67%) */
/* Per frame: for every camera bit, gathers the flagB focus nodes of slotA and the slotB entries into one list,
 * lets fn_1_1C628 solve the light position, and writes the result into the shadow camera. */
void fn_1_2CB98(M781SHADOW *s)
{
    // MATCH HACK
    s32 i;

    if (s->camBit == 0) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if ((u32)(s->camBit & (1 << i)) != 0) {
            M781INTVEC *a = &s->slotA[i];
            M781INTVEC *bv = &s->slotB[i];
            M781LOOK look;
            M781INTVEC list;
            M781IT last;
            M781IT l2;
            M781IT first;
            M781IT f2;
            s32 cnt;
            M781INTVEC *lp1;
            M781INTVEC *lq;
            M781SHBUF *buf;
            f32 fov;
            M725PIT ve;
            M725PIT b;
            M725PIT e;
            M725PIT fp;
            M725PIT lp;
            void *volatile d1;
            void *volatile d2;
            s32 volatile c1;
            s32 *volatile ee;
            s32 *volatile e1;
            s32 *volatile e2;
            s32 *volatile b1;
            s32 *volatile b2;
            s32 *volatile v1;
            s32 *volatile v2;
            u8 *volatile ptag;
            M781IT *volatile pl;
            M781IT *volatile pf;
            u32 volatile cc;
            u8 volatile t0;
            u8 volatile t0b;
            u8 volatile t2;
            u8 volatile t2b;
            u8 volatile t1;
            u8 volatile t1b;
            u8 volatile tag;
            u8 volatile tag2;

            lp1 = &list;
            lq = lp1;
            lq->unk0 = 0;
            lq->count = 0;
            lq->data = 0;
            if (s->enable) {
                s32 j;

                c1 = a->count;
                cnt = c1;

                for (j = 0; j < cnt; j++) {
                    s32 **pd = &a->data;
                    s32 *e3;

                    ee = *pd + j;
                    e3 = ee;

                    fn_1_1EA24(&list, *e3);
                }
            }
            {
                s32 **pd = &bv->data;
                s32 **pd2;
                s32 **pd3;
                M781IT *plast;
                M781IT *pfirst;

                e1 = *pd + bv->count;
                e2 = e1;
                e.p = e2;
                pd2 = &bv->data;
                b1 = *pd2;
                b2 = b1;
                b.p = b2;
                v1 = list.data + list.count;
                v2 = v1;
                ve.p = v2;
                t0 = lbl_1_bss_BE8;
                t0b = t0;
                t2 = lbl_1_bss_BEA;
                t2b = t2;
                t1 = lbl_1_bss_BE9;
                t1b = t1;
                lp = e;
                fp = b;
                tag2 = tag;
                ptag = (u8 *)&tag2;
                last.p = lp.p;
                plast = &last;
                l2 = *plast;
                pl = &l2;
                first.p = fp.p;
                pfirst = &first;
                f2 = *pfirst;
                pf = &f2;
                fn_1_2D0F8(&list, ve.p, pf, pl, ptag);
            }
            cc = list.count;
            if (cc == 0) {
                if (list.data != 0) {
                    d1 = list.data;
                    fn_1_1BA10(d1);
                }
                (void)0; // MATCH HACK
                continue;
            }
            look.pos.x = lbl_1_rodata_CC8;
            look.pos.y = lbl_1_rodata_CC8;
            look.pos.z = lbl_1_rodata_CC8;
            look.target.x = s->dir.x;
            look.target.y = s->dir.y;
            look.target.z = s->dir.z;
            if (lbl_1_rodata_CC8 == s->dir.x && lbl_1_rodata_CC8 == s->dir.z) {
                look.up.x = lbl_1_rodata_CC8;
                look.up.y = lbl_1_rodata_CC8;
                look.up.z = lbl_1_rodata_CCC;
            } else {
                look.up.x = lbl_1_rodata_CC8;
                look.up.y = lbl_1_rodata_CCC;
                look.up.z = lbl_1_rodata_CC8;
            }
            fov = fn_1_1C628(&look, &s->cfg, (M781GVEC *)&list);
            buf = &((M781SHBUF *)Hu3DShadowBuf)[i];
            buf->fov = fov;
            buf->pos.x = look.pos.x;
            buf->pos.y = look.pos.y;
            buf->pos.z = look.pos.z;
            buf->target.x = look.target.x;
            buf->target.y = look.target.y;
            buf->target.z = look.target.z;
            buf->up.x = look.up.x;
            buf->up.y = look.up.y;
            buf->up.z = look.up.z;
            bv->count = 0;
            if (list.data != 0) {
                d2 = list.data;
                fn_1_1BA10(d2);
            }
        }
    }
}

/* fn_1_2CF74 <- m784DLL:ThreadBaseNop (100%) */
void fn_1_2CF74(void)
{
}

/* fn_1_2CF78 <- m741DLL:fn_1_263A8 (100%) */
void fn_1_2CF78(M741INTVEC *thisP)
{
    M741INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

/* fn_1_2CFA8 <- m781DLL:fn_1_24E00 (100%) */
M781INTVEC *fn_1_2CFA8(M781INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1BA10(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_2D03C <- m741DLL:fn_1_2646C (100%) */
void fn_1_2D03C(M741INTVEC *thisP)
{
    M741INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

/* fn_1_2D06C <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_2D06C(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1BA10(d);
            }
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_2D0F8 <- m781DLL:fn_1_24F50 (42%) */
/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2D0F8 {
extern "C" char lbl_1_data_851[];
extern "C" char lbl_1_data_834[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_2D0F8(__vector<u32, lbl_1_data_851> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_834);
    }
    if (self->size_ + count <= self->capacity()) {
        u32 *finish = self->end();
        u32 tail = finish - position;
        if (tail != 0) {
            copy_backward(position, finish, finish + count);
        }
        copy(first, last, position);
        self->size_ += count;
    } else {
        u32 index = position - self->begin();
        u32 *old = self->storage_ref();
        u32 newSize = self->size_ + count;
        u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
        while (newSize > newCapacity) {
            if (newCapacity < limit / 2) {
                newCapacity *= 2;
            } else {
                newCapacity = limit;
            }
        }
        self->storage_ref() = self->allocator_ref().allocate(newCapacity);
        if (old) {
            copy(old, old + index, self->storage_ref());
            copy(old + index, old + self->size_, self->storage_ref() + index + count);
            self->allocator_ref().deallocate(old, self->capacity_ref());
        }
        copy(first, last, self->storage_ref() + index);
        self->size_ = newSize;
        self->capacity_ref() = newCapacity;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_2D5F0 <- m781DLL:fn_1_25448 (42%) */
/* vector<s32>::insert(pos, first, last), clone of fn_1_2D0F8, with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2D5F0 {
extern "C" char lbl_1_data_851[];
extern "C" char lbl_1_data_834[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_2D5F0(__vector<u32, lbl_1_data_851> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_834);
    }
    if (self->size_ + count <= self->capacity()) {
        u32 *finish = self->end();
        u32 tail = finish - position;
        if (tail != 0) {
            copy_backward(position, finish, finish + count);
        }
        copy(first, last, position);
        self->size_ += count;
    } else {
        u32 index = position - self->begin();
        u32 *old = self->storage_ref();
        u32 newSize = self->size_ + count;
        u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
        while (newSize > newCapacity) {
            if (newCapacity < limit / 2) {
                newCapacity *= 2;
            } else {
                newCapacity = limit;
            }
        }
        self->storage_ref() = self->allocator_ref().allocate(newCapacity);
        if (old) {
            copy(old, old + index, self->storage_ref());
            copy(old + index, old + self->size_, self->storage_ref() + index + count);
            self->allocator_ref().deallocate(old, self->capacity_ref());
        }
        copy(first, last, self->storage_ref() + index);
        self->size_ = newSize;
        self->capacity_ref() = newCapacity;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_2DAE8 <- m716DLL:fn_1_5898 (100%) */
/* vector<s32>::operator=(src). */
INTVEC *fn_1_2DAE8(INTVEC *v, INTVEC *src)
{
    if (v != src) {
        u8 tag2;
        u8 tag;
        u8 *tp;
        s32 **pe;
        s32 *last;
        s32 **pb;
        s32 *first;

        tag2 = tag;
        tp = &tag2;
        pe = &src->data;
        last = *pe + src->count;
        pb = &src->data;
        first = *pb;
        fn_1_2DB64(v, first, last, tp);
    }
    return v;
}

#pragma dont_inline off
/* fn_1_2DB64 <- m716DLL:fn_1_5980 (81%) */
/* vector<s32>::assign(first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2DB64 {
extern "C" char lbl_1_data_851[];
extern "C" char lbl_1_data_86B[];
extern "C" void fn_1_2DB64(__vector<u32, lbl_1_data_851> *self, const u32 *first, const u32 *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_86B);
        }
        self->size_ = 0;
        if (self->storage_ref()) {
            self->allocator_ref().deallocate(self->storage_ref(), self->capacity_ref());
            self->storage_ref() = 0;
            self->capacity_ref() = 0;
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = count;
    }
    copy(first, last, self->storage_ref());
    self->size_ = count;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
/* fn_1_2DD00 <- m741DLL:fn_1_27130 (100%) */
/* Score box ctor: the box is 0x10 wider than asked; size is rounded up to 16 with a 0x30 minimum. */
M741SCOREBOX *fn_1_2DD00(M741SCOREBOX *thisP, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    thisP->vtbl = lbl_1_data_888;
    thisP->box = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    thisP->f8 = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    thisP->w = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    thisP->h = h3;
    fn_1_2DF54(thisP);
    return thisP;
}

#pragma dont_inline on
/* fn_1_2DDBC <- m708DLL:fn_1_218D0 (93%) */
M708SBOX *fn_1_2DDBC(M708SBOX *thisP, s32 n, s32 unused, s32 charNo)
{
    u32 w;

    thisP->vtbl = lbl_1_data_888;
    thisP->gid = MgScoreBoxCreateChar(n + 0x2F, 0x30, charNo);
    thisP->visible = 1;
    w = ((u32)((n + 0x3E) & ~0xF) < 0x30) ? 0x30 : ((n + 0x3E) & ~0xF);
    thisP->w = w;
    thisP->h = 0x30;
    fn_1_2DF54((M741SCOREBOX *)thisP);
    return thisP;
}

/* Score box ctor with several character faces (n faces of 0x22 pixels plus a 5 pixel margin before the content). */
M741SCOREBOX *fn_1_2DE70(M741SCOREBOX *thisP, s32 w, s32 unused, u8 *volatile chars, s32 n)
{
    s32 f2;
    s32 f3;
    u32 bw;
    u32 bw3;
    u32 bw4;

    thisP->vtbl = lbl_1_data_888;
    f2 = (n <= 0) ? 0 : n * 0x22 + 5;
    thisP->box = MgScoreBoxCreateCharMulti(w + f2 + 8, 0x30, (s16)n, chars);
    thisP->f8 = n;
    f3 = (n <= 0) ? 0 : n * 0x22 + 5;
    bw = (w + f3 + 0x17) & ~0xF;
    bw3 = (bw < 0x30) ? 0x30 : bw;
    bw4 = bw3;
    thisP->w = bw4;
    thisP->h = 0x30;
    fn_1_2DF54(thisP);
    return thisP;
}

#pragma dont_inline reset
/* fn_1_2DF54 <- m741DLL:fn_1_27384 (100%) */
/* Reset to the default layout: hidden, margins 0x10/0x230/0x28/0x1B8, at the origin. */
void fn_1_2DF54(M741SCOREBOX *thisP)
{
    fn_1_2E5E4(thisP, lbl_1_rodata_D08);
    fn_1_2E440(thisP, 0x10, 0x230, 0x28, 0x1B8);
    thisP->x = lbl_1_rodata_D08;
    thisP->y = lbl_1_rodata_D08;
    MgScoreBoxPosSet((s16)thisP->box, lbl_1_rodata_D08, lbl_1_rodata_D08);
}

/* Score box dtor. */
M741SCOREBOX *fn_1_2DFEC(M741SCOREBOX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_888;
        MgScoreBoxKill((s16)thisP->box);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* fn_1_2E050 <- m741DLL:fn_1_27480 (100%) */
f32 fn_1_2E050(M741SCOREBOX *thisP)
{
    return thisP->y;
}

/* fn_1_2E058 <- m741DLL:fn_1_27488 (64%) */
/* Y of the first row: box y minus half the height plus the header/row offset. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2E058 {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
struct ScoreBox {
    void *vtable;
    s16 window;
    s32 count;
    s32 width;
    s32 height;
    u8 pad14[0x10];
    f32 x;
};
inline s32 iconsOf(s32 count) { return iconWidth(count); }
extern "C" f32 fn_1_2E058(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Right end of the content: box x plus half the width minus 8. */
f32 fn_1_2E124(M741SCOREBOX *thisP)
{
    return thisP->x + (thisP->w / 2) - 8.0f;
}

/* Content width: the box width minus the face column (or a 16 pixel margin without faces). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2E17C {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
struct ScoreBox {
    void *vtable;
    s16 window;
    s32 count;
    s32 width;
    s32 height;
    u8 pad14[0x10];
    f32 x;
};
inline s32 iconsOf(s32 count) { return iconWidth(count); }
extern "C" s32 fn_1_2E17C(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_2E1EC <- m741DLL:fn_1_2761C (100%) */
/* Move the box, clamped to the margins. */
void fn_1_2E1EC(M741SCOREBOX *thisP, f32 x, f32 y)
{
    f32 minX;
    f32 maxX;
    f32 minY;
    f32 maxY;
    f32 a;
    f32 b;
    f32 c;
    f32 d;
    f32 nx;
    f32 ny;

    if (thisP->lim[0] < 0) {
        a = x;
    } else {
        a = (f32)thisP->lim[0];
    }
    minX = a;
    if (thisP->lim[1] < 0) {
        b = x;
    } else {
        b = (f32)thisP->lim[1];
    }
    maxX = b;
    if (thisP->lim[2] < 0) {
        c = y;
    } else {
        c = (f32)thisP->lim[2];
    }
    minY = c;
    if (thisP->lim[3] < 0) {
        d = y;
    } else {
        d = (f32)thisP->lim[3];
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    thisP->x = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    thisP->y = ny;
    MgScoreBoxPosSet((s16)thisP->box, thisP->x, thisP->y);
}

/* fn_1_2E440 <- m741DLL:fn_1_27870 (100%) */
/* Margins: left/right/top/bottom screen limits for the box centre. */
void fn_1_2E440(M741SCOREBOX *thisP, s32 a, s32 b, s32 c, s32 d)
{
    fn_1_2E4A8(thisP, *(s32 volatile *)&a);
    fn_1_2E4E4(thisP, *(s32 volatile *)&b);
    fn_1_2E524(thisP, *(s32 volatile *)&c);
    fn_1_2E564(thisP, *(s32 volatile *)&d);
}

/* fn_1_2E4A8 <- m741DLL:fn_1_278D8 (100%) */
void fn_1_2E4A8(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = x + thisP->w / 2;
    }
    thisP->lim[0] = r;
}

/* fn_1_2E4E4 <- m741DLL:fn_1_27914 (100%) */
void fn_1_2E4E4(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - thisP->w / 2) + 2;
    }
    thisP->lim[1] = r;
}

/* fn_1_2E524 <- m741DLL:fn_1_27954 (100%) */
void fn_1_2E524(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = thisP->h / 2 - 4;
        r = x + r;
    }
    thisP->lim[2] = r;
}

/* fn_1_2E564 <- m741DLL:fn_1_27994 (100%) */
void fn_1_2E564(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - thisP->h / 2) + 5;
    }
    thisP->lim[3] = r;
}

/* fn_1_2E5A4 <- m741DLL:fn_1_279D4 (100%) */
void fn_1_2E5A4(M741SCOREBOX *thisP, s32 color)
{
    MgScoreBoxCharColorSet((s16)thisP->box, (s16)*(s32 volatile *)&color);
}

/* fn_1_2E5E4 <- m741DLL:fn_1_27A14 (100%) */
void fn_1_2E5E4(M741SCOREBOX *thisP, f32 level)
{
    MgScoreBoxTPLvlSet((s16)thisP->box, level);
    MgScoreBoxDispSet((s16)thisP->box, (u8)(level > lbl_1_rodata_D08));
}


/* Life box ctor (plain box): n icons of 0x18 pixels; ids are the lit/frame sprite data (default 0xBA000E/F). */
#pragma dont_inline on
M725LIFEBOX *fn_1_2E658(M725LIFEBOX *thisP, s32 n, const u32 *volatile ids)
{
    M725ICONVEC *v;
    M725ICONVEC *v2;

    fn_1_246BC((M741OBJ *)(&thisP->base), 0x3EC);
    (M708SBOX *)fn_1_2DD00((M741SCOREBOX *)(&thisP->box), n * 0x18, 0x30);
    thisP->base.vtbl = (void **)lbl_1_data_898;
    thisP->box.vtbl = lbl_1_data_898 + 0x10;
    v = &thisP->icons;
    v2 = v;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    thisP->max = n;
    fn_1_2E950((M725LIFEBOX *)thisP, n, (u32 *)ids);
    return thisP;
}
#pragma dont_inline off

#pragma dont_inline off
/* fn_1_2E710 <- m784DLL:fn_1_15908 (100%) */
void *fn_1_2E710(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_2FE44(p, 0);
        }
        if (del > 0) {
            fn_1_1BA10(p);
        }
    }
    return p;
}

/* fn_1_2E770 <- m784DLL:fn_1_1D330 (100%) */
void *fn_1_2E770(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2FE44((M725ICONVEC *)obj, 0);
        if (del > 0) {
            fn_1_1BA10(obj);
        }
    }
    return obj;
}

/* Life box ctor with the character face of charNo (used for the player life boxes). */
#pragma dont_inline on
M725LIFEBOX *fn_1_2E7C8(M725LIFEBOX *thisP, s32 n, s32 volatile charNo, const u32 *volatile ids)
{
    M725ICONVEC *pv;
    M725ICONVEC *pv2;

    fn_1_246BC((M741OBJ *)(&thisP->base), 0x3EC);
    fn_1_2DDBC((M708SBOX *)(&thisP->box), n * 0x18, 0x30, charNo);
    thisP->base.vtbl = (void **)lbl_1_data_898;
    thisP->box.vtbl = lbl_1_data_898 + 0x10;
    pv2 = &thisP->icons;
    pv = pv2;
    pv->cap = 0;
    pv->count = 0;
    pv->data = NULL;
    thisP->max = n;
    fn_1_2E950((M725LIFEBOX *)thisP, n, (u32 *)ids);
    return thisP;
}
#pragma dont_inline off

/* Life box ctor with several character faces. */
#pragma dont_inline on
M725LIFEBOX *fn_1_2E888(M725LIFEBOX *thisP, s32 n, s32 volatile unused, u8 *volatile chars, const u32 *volatile ids)
{
    M725ICONVEC *v;
    M725ICONVEC *v2;

    fn_1_246BC((M741OBJ *)(&thisP->base), 0x3EC);
    (M708SBOX *)fn_1_2DE70((M741SCOREBOX *)(&thisP->box), n * 0x18, 0x30, (u8 *)unused, (s32)chars);
    thisP->base.vtbl = (void **)lbl_1_data_898;
    thisP->box.vtbl = lbl_1_data_898 + 0x10;
    v = &thisP->icons;
    v2 = v;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    thisP->max = n;
    fn_1_2E950((M725LIFEBOX *)thisP, n, (u32 *)ids);
    return thisP;
}
#pragma dont_inline off

/* Builds n icons, all unlit (the lit heart at scale 4 and faded out). */

extern f32 lbl_1_rodata_D24;
extern f32 lbl_1_rodata_D20;
#pragma dont_inline on
void fn_1_2E950(M725LIFEBOX *thisP, s32 n, const u32 *ids)
{
    M725ICON proto;
    M725ICON *p;
    s32 idA;
    s32 idB;
    s32 i;

    thisP->count = 0;
    p = &proto;
    if (ids == 0) {
        idA = 0xBA000E;
    } else {
        idA = ids[0];
    }
    fn_1_30654((void *)((M725SPRQ *)(&p->lit)), idA, 0);
    if (ids == 0) {
        idB = 0xBA000F;
    } else {
        idB = ids[1];
    }
    fn_1_30654((void *)((M725SPRQ *)(&p->frame)), idB, 1);
    fn_1_30D10((void *)((M725SPRQ *)(&proto.lit)), lbl_1_rodata_D20);
    fn_1_30D28((void *)((M725SPRQ *)(&proto.lit)), lbl_1_rodata_D24, lbl_1_rodata_D24);
    fn_1_2FB78((M725ICONVEC *)(&thisP->icons), n);
    fn_1_2FDC4((M725ICONVEC *)(&thisP->icons));
    for (i = 0; i < n; i++) {
        M725ICON **pd = &thisP->icons.data;
        M725ICON *pos = *pd + thisP->icons.count;

        fn_1_2F238((M725ICONVEC *)(&thisP->icons), (M725ICON *)pos, 1, (M725ICON *)(&proto));
    }
    fn_1_30A30((void *)((M725SPRQ *)(&proto.frame)), -1);
    fn_1_30A30((void *)((M725SPRQ *)(&proto.lit)), -1);
}
#pragma dont_inline off

#pragma dont_inline on
/* Life icon dtor: its two sprite records (the frame is destroyed first). */
M725ICON *fn_1_2EA80(M725ICON *p, s16 del)
{
    if (p != 0) {
        fn_1_30A30(&p->frame, -1);
        fn_1_30A30(&p->lit, -1);
        if (del > 0) {
            fn_1_1BA10(p);
        }
    }
    return p;
}

/* Life box dtor. */
M725LIFEBOX *fn_1_2EAE4(M725LIFEBOX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_898;
        thisP->box.vtbl = lbl_1_data_898 + 0x10;
        if (&thisP->icons != 0) {
            if (&thisP->icons != 0) {
                fn_1_2FE44((M725ICONVEC *)(&thisP->icons), 0);
            }
        }
        fn_1_2DFEC((M741SCOREBOX *)(&thisP->box), 0);
        fn_1_24798((M781OBJ *)(&thisP->base), 0);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* Lit icons of a life box. */
s32 fn_1_2EB88(M725LIFEBOX *thisP)
{
    return thisP->count;
}

#pragma dont_inline off
/* vector<M725ICON>::operator[] */
static inline M725ICON *M725IconAt(M725ICONVEC *v, s32 n)
{
    M725ICON **pd = &v->data;

    return *pd + n;
}
/* Sets the lit count (clamped to 0..max): newly lit hearts fade in, removed ones fade out, over half a second.
   Returns the new count. */
s32 fn_1_2EB90(M725LIFEBOX *thisP, s32 n)
{
    s32 max = thisP->max;
    s32 v;
    s32 d;
    s32 i;
    s32 j;

    if (n < 0) {
        v = 0;
    } else if (n > max) {
        v = max;
    } else {
        v = n;
    }
    d = v - thisP->count;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_30D28(&M725IconAt(&thisP->icons, thisP->count + i)->lit, 1.0f, 0.5f);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_30D28(&M725IconAt(&thisP->icons, thisP->count - j)->lit, 0.0f, 0.5f);
        }
    }
    thisP->count += d;
    return thisP->count;
}

/* One more lit heart. */
s32 fn_1_2ECBC(M725LIFEBOX *thisP)
{
    s32 want = thisP->count + 1;
    s32 max = thisP->max;
    s32 v;
    s32 d;
    s32 j;
    s32 i;

    if (want < 0) {
        v = 0;
    } else if (want > max) {
        v = max;
    } else {
        v = want;
    }
    d = v - thisP->count;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_30D28(&M725IconAt(&thisP->icons, thisP->count + i)->lit, 1.0f, 0.5f);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_30D28(&M725IconAt(&thisP->icons, thisP->count - j)->lit, 0.0f, 0.5f);
        }
    }
    thisP->count += d;
    return thisP->count;
}

/* One heart less, a lost life. */
s32 fn_1_2EDEC(M725LIFEBOX *thisP)
{
    s32 want = thisP->count - 1;
    s32 max = thisP->max;
    s32 v;
    s32 d;
    s32 j;
    s32 i;

    if (want < 0) {
        v = 0;
    } else if (want > max) {
        v = max;
    } else {
        v = want;
    }
    d = v - thisP->count;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_30D28(&M725IconAt(&thisP->icons, thisP->count + i)->lit, 1.0f, 0.5f);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_30D28(&M725IconAt(&thisP->icons, thisP->count - j)->lit, 0.0f, 0.5f);
        }
    }
    thisP->count += d;
    return thisP->count;
}
#pragma dont_inline reset

/* Moves the box and lays the icons out in a row (24 pixels apart, centred in the content area). */
void fn_1_2EF1C(M725LIFEBOX *thisP, f32 volatile x, f32 volatile y)
{
    f32 top;
    f32 half;
    f32 cur;
    M725ICON *it;
    M725ICON *end;
    M725ICON *begin;
    M725ICON *end2;
    M725ICON **pd;
    M725ICON **pd2;

    fn_1_2E1EC(&thisP->box, x, y);
    top = fn_1_2E050(&thisP->box);
    half = (f32)((fn_1_2E17C(&thisP->box) - thisP->max * 0x18) / 2.0);
    pd = &thisP->icons.data;
    begin = *pd;
    it = begin;
    pd2 = &thisP->icons.data;
    end2 = *pd2 + thisP->icons.count;
    end = end2;
    cur = 12.0f + (half + fn_1_2E058(&thisP->box));
    while (it != end) {
        fn_1_30CF8(&it->lit, cur, top);
        fn_1_30CF8(&it->frame, cur, top);
        fn_1_30D04(&it->lit, 24.0f, 24.0f);
        fn_1_30D04(&it->frame, 24.0f, 24.0f);
        it++;
        cur += 24.0f;
    }
}

/* All hearts lit. */
#pragma auto_inline off
BOOL fn_1_2F0AC(M725LIFEBOX *thisP)
{
    return thisP->count >= thisP->max;
}
#pragma auto_inline reset

/* No heart lit. */
#pragma auto_inline off
BOOL fn_1_2F0C8(M725LIFEBOX *thisP)
{
    return thisP->count <= 0;
}
#pragma auto_inline reset

/* Fades every sprite record in (0.2 s). */
void fn_1_2F0DC(void)
{
    fn_1_30DE0(1.0f, 0.2f);
}

/* Fades every sprite record out (0.2 s). */
void fn_1_2F114(void)
{
    fn_1_30DE0(0.0f, 0.2f);
}

/* Life box update (vtable): box opacity follows the global sprite fade; each lit heart shrinks from scale 4 to 1
   as it fades in. */
extern f64 lbl_1_rodata_D50; /* 1.0 */
extern f64 lbl_1_rodata_D58; /* 4.0 */
void fn_1_2F14C(M725LIFEBOX *thisP)
{
    s32 i;

    fn_1_2E5E4(&thisP->box, fn_1_30E94());
    for (i = 0; i < thisP->max; i++) {
        M725ICON *icon;
        M725SPRQ *rec;
        M725ICON **pd;
        f32 t;
        f32 sc;
        f32 sc2;

        pd = &thisP->icons.data;
        icon = *pd + i;
        rec = &icon->lit;
        t = fn_1_30B84(rec);
        sc = (1.0 - t) * lbl_1_rodata_D58 + t * lbl_1_rodata_D50;
        sc2 = sc;

        fn_1_30D10(rec, sc2);
    }
}

/* Record assignment operator (plain field copy, no draw queue registration). */
#define M725SprQ_Assign(D, S) \
    (D)->id = (S)->id; \
    (D)->f4 = (S)->f4; \
    (D)->bmpNum = (S)->bmpNum; \
    (D)->f0C = (S)->f0C; \
    (D)->u0 = (S)->u0; \
    (D)->u1 = (S)->u1; \
    (D)->v0 = (S)->v0; \
    (D)->v1 = (S)->v1; \
    (D)->w = (S)->w; \
    (D)->h = (S)->h; \
    (D)->f28 = (S)->f28; \
    (D)->f2C = (S)->f2C; \
    (D)->sx = (S)->sx; \
    (D)->sy = (S)->sy; \
    (D)->color = (S)->color; \
    (D)->tween = (S)->tween;
/* Construct-in-place of a record pair at DST copied from SRC. */
#define M725_ICON_CONSTRUCT(DST, SRC, T0, T1, T2, T3)                                                                  \
    T0 = (DST);                                                                                                        \
    if ((T1 = T0) != 0) {                                                                                              \
        T2 = T1;                                                                                                       \
        fn_1_3081C(&T2->lit, &(SRC)->lit);                                                                                 \
        fn_1_3081C(&T2->frame, &(SRC)->frame);                                                                                 \
        T3 = T2;                                                                                                       \
        T1 = T3;                                                                                                       \
    }

/* vector<pair of records>::insert(pos, n, value): shifts the tail up (or grows the buffer) and fills n copies of value. */
void fn_1_2F238(M725ICONVEC *v, M725ICON *pos, u32 n, M725ICON *volatile value)
{
    // MATCH HACK
    M725ICONVEC tmp;
    u32 volatile after;
    M725ICON *volatile it0;
    u32 volatile nc;
    M725ICON *volatile eb8;
    u32 volatile fill;
    M725ICONVEC *volatile o1;
    void *volatile n0v;
    void *volatile dl;
    void *volatile n1v;
    M725ICON *volatile s0;
    M725ICON *volatile s1;
    M725ICON *volatile s3;
    M725ICON *volatile s2;
    M725ICON *volatile s4;
    M725ICON *volatile s5;
    M725ICON *volatile s7;
    M725ICON *volatile s6;
    M725ICON *volatile s8;
    M725ICON *volatile s9;
    M725ICON *volatile s11;
    M725ICON *volatile s10;
    M725ICON *volatile it1;
    M725ICON *volatile e30;
    M725ICON *volatile s12;
    M725ICON *volatile s13;
    M725ICON *volatile s15;
    M725ICON *volatile s14;
    M725ICON *volatile s16;
    M725ICON *volatile s17;
    M725ICON *volatile s19;
    M725ICON *volatile s18;
    M725ICON *volatile s20;
    M725ICON *volatile s21;
    M725ICON *volatile s23;
    M725ICON *volatile s22;
    M725ICON *volatile cl0;
    M725ICON *volatile bg;
    void *volatile dl2;
    void *volatile w1;
    s32 volatile w2;
    M725ICON *volatile dd;
    s32 volatile w0;
    M725ICONVEC *volatile v4c;
    u32 volatile m48;
    u32 volatile m44;
    u32 volatile m40;
    M725ICONVEC *volatile v3c;
    u32 volatile cs;
    M725ICON **volatile p34;
    M725ICON *volatile e38;
    M725ICONVEC *volatile o0;
    M725ICONVEC *volatile o2;
    M725ICONVEC *volatile v30;
    u32 volatile c2c;
    u32 *volatile pc;
    M725ICON **volatile pd0;
    M725ICON *volatile t0;
    M725ICON **volatile pd1;
    M725ICON *volatile t1;
    M725ICON *src;
    M725ICON *end;
    M725ICON *dst;
    M725ICON *p;
    M725ICON *q;
    M725ICON *q2;
    M725ICON *fp;
    M725ICON *vl;
    M725ICON *to;
    M725ICON *from;
    u32 cap;
    u32 maxn;

    if (n == 0) {
        return;
    }
    v4c = v;
    m48 = 0x1999999;
    m44 = m48;
    m40 = m44;
    maxn = m40;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_8B4);
        fn_800F6464();
    }
    v3c = v;
    cs = v3c->cap;
    if (v->count + n <= cs) {
        p34 = &v->data;
        e38 = *p34 + v->count;
        end = e38;
        after = end - pos;
        vl = value;
        if (n > after) {
            p = end;
            while (n > after) {
                M725_ICON_CONSTRUCT(p, value, s0, s1, s2, s3)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                M725_ICON_CONSTRUCT(p, q, s4, s5, s6, s7)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            it0 = end;
            while (q2 < end) {
                M725_ICON_CONSTRUCT(it0, q2, s8, s9, s10, s11)
                q2++;
                it0++;
                v->count++;
            }
            if (end - (after - n) <= vl && vl < end) {
                vl += n;
            }
            e30 = end;
            it1 = pos + (after - n);
            while (it1 > pos) {
                from = it1 - 1;
                it1 = from;
                to = e30 - 1;
                e30 = to;
                M725SprQ_Assign(&to->lit, &from->lit);
                M725SprQ_Assign(&to->frame, &from->frame);
            }
        }
        fill = n;
        fp = pos;
        while (fill != 0) {
            M725SprQ_Assign(&fp->lit, &vl->lit);
            M725SprQ_Assign(&fp->frame, &vl->frame);
            fp++;
            fill--;
        }
    } else {
        o0 = v;
        o1 = o0;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        nc = v->count + n;
        o2 = v;
        if (o2->cap != 0) {
            v30 = v;
            c2c = v30->cap;
        } else {
            c2c = 1;
        }
        cap = c2c;
        while (nc > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        n0v = &tmp;
        n1v = fn_1_1B910(cap * sizeof(M725ICON));
        if (n1v == 0) {
            fprintf(&__files[2], lbl_1_data_8D1);
            fn_800F6464();
        }
        dl = n1v;
        tmp.data = dl;
        pc = &tmp.cap;
        *pc = cap;
        dst = tmp.data;
        pd0 = &v->data;
        t0 = *pd0;
        src = t0;
        pd1 = &v->data;
        t1 = *pd1 + v->count;
        eb8 = t1;
        while (src < pos) {
            M725_ICON_CONSTRUCT(dst, src, s12, s13, s14, s15)
            src++;
            dst++;
            tmp.count++;
        }
        while (n != 0) {
            M725_ICON_CONSTRUCT(dst, value, s16, s17, s18, s19)
            dst++;
            n--;
            tmp.count++;
        }
        while (src < eb8) {
            M725_ICON_CONSTRUCT(dst, src, s20, s21, s22, s23)
            src++;
            dst++;
            tmp.count++;
        }
        if (&tmp != v) {
            w0 = tmp.cap;
            tmp.cap = v->cap;
            v->cap = w0;
            w1 = tmp.data;
            tmp.data = v->data;
            v->data = w1;
            w2 = tmp.count;
            tmp.count = v->count;
            v->count = w2;
        }
        bg = tmp.data;
        cl0 = bg + tmp.count;
        while (cl0 > bg) {
            dd = (cl0 = cl0 - 1);
            if (dd != 0) {
                fn_1_30A30(&dd->frame, -1);
                fn_1_30A30(&dd->lit, -1);
            }
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dl2 = tmp.data;
            fn_1_1BA10(dl2);
        }
    }
}
/* vector<M725ICON>::reserve(n): copy-constructs into a new buffer, swaps, destroys the old one. */
void fn_1_2FB78(M725ICONVEC *v, u32 n)
{
    // MATCH HACK
    M725ICONVEC tmp;
    M725ICONVEC *volatile o1;
    M725ICONVEC *volatile ptmp;
    M725ICON *volatile nb;
    M725ICON *volatile s0;
    M725ICON *volatile s3;
    void *volatile dl;
    M725ICON *volatile w1;
    s32 volatile w2;
    s32 volatile w0;
    u32 volatile cs;
    M725ICONVEC *volatile vs;
    u32 volatile m1c;
    u32 volatile m18;
    u32 volatile m14;
    M725ICONVEC *volatile o0;
    M725ICON *volatile t0;
    M725ICON *volatile e0;
    M725ICON *nbuf;
    M725ICON *s1;
    M725ICON *begin;
    M725ICONVEC *vc;
    u32 *pc;
    M725ICON *src;
    M725ICON **pd0;
    M725ICON **pd1;
    M725ICON *dd;
    M725ICON *dst;
    M725ICON *s2;
    M725ICON *end;
    M725ICON *it;

    vc = v;
    cs = vc->cap;
    if (n > cs) {
        vs = v;
        m1c = 0x1999999;
        m18 = m1c;
        m14 = m18;
        if (n > m14) {
            fprintf(&__files[2], lbl_1_data_8EB);
            fn_800F6464();
        }
        o0 = v;
        o1 = o0;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        ptmp = &tmp;
        nbuf = fn_1_1B910(n * sizeof(M725ICON));
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_8D1);
            fn_800F6464();
        }
        nb = nbuf;
        tmp.data = nb;
        pc = &tmp.cap;
        *pc = n;
        dst = tmp.data;
        pd0 = &v->data;
        t0 = *pd0;
        src = t0;
        pd1 = &v->data;
        e0 = *pd1 + v->count;
        end = e0;
        while (src < end) {
            s0 = dst;
            if ((s1 = s0) != 0) {
                s2 = s1;
                fn_1_3081C(&s2->lit, &src->lit);
                fn_1_3081C(&s2->frame, &src->frame);
                s3 = s2;
                s1 = s3;
            }
            src++;
            dst++;
            tmp.count++;
        }
        if (&tmp != v) {
            w0 = tmp.cap;
            tmp.cap = v->cap;
            v->cap = w0;
            w1 = tmp.data;
            tmp.data = v->data;
            v->data = w1;
            w2 = tmp.count;
            tmp.count = v->count;
            v->count = w2;
        }
        begin = tmp.data;
        it = begin + tmp.count;
        while (it > begin) {
            dd = --it;
            if (dd != 0) {
                fn_1_30A30(&dd->frame, -1);
                fn_1_30A30(&dd->lit, -1);
            }
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dl = tmp.data;
            fn_1_1BA10(dl);
        }
    }
}
#pragma dont_inline off
static inline M725ICON *M725Icon_dtor(M725ICON *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_30A30(&thisP->frame, -1);
        fn_1_30A30(&thisP->lit, -1);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}
/* vector<M725ICON>::clear(): destroys the icons, last first. */
void fn_1_2FDC4(M725ICONVEC *v)
{
    M725ICON *dd;
    M725ICON *it;
    M725ICON *begin;
    M725ICON **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M725Icon_dtor(dd, -1);
    }
    v->count = 0;
}
#pragma dont_inline reset

/* vector<M725ICON> dtor. */
M725ICONVEC *fn_1_2FE44(M725ICONVEC *v, s16 del)
{
    if (v != 0) {
        M725ICON *e;
        M725ICON *first;
        M725ICON **pd;
        M725ICON *it;
        M725ICON **pd3;

        pd = &v->data;
        first = *pd;
        it = first + v->count;
        while (it > first) {
            e = --it;
            if (e != 0) {
                fn_1_30A30(&e->frame, -1);
                fn_1_30A30(&e->lit, -1);
            }
        }
        v->count = 0;
        pd3 = &v->data;
        if (*pd3 != 0) {
            M725ICON **pd2 = &v->data;
            M725ICON *d = *pd2;

            fn_1_1BA10(d);
        }
        if (del > 0) {
            fn_1_1BA10(v);
        }
    }
    return v;
}

/* fn_1_2FF08 <- m784DLL:fn_1_A84C (100%) */
asm void fn_1_2FF08(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_2EAE4
}
