#define MATH_CPLUSPLUS_INLINE
#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/pad.h"
#include "game/gamework.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"
#include "string.h"
#define STD_NEW OpNew
#define STD_DELETE OpDelete
#include "REL/std_views.h"

/* Version strings; each was its own source file in the original. */
const char SceneShadowRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: scene_shadow.cpp,v 1.24 2005/09/05 12:04:36 shino Exp $";


/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M756IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M756INTVEC;
struct M756Vec_s;
typedef struct M756Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M756DELEGATE;
struct M756Look_s;
typedef struct M756ModelRec_s {
    /* 0x00 */ s16 model;
} M756MODELREC;
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
extern FILESTUB __files[];
extern void fn_800F6464(void); /* abort */
typedef struct M756Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M756LOOK;
/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M756Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M756VEC;
/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M756Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M756VPORT;
/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M756LNode_s {
    /* 0x0 */ struct M756LNode_s *next;
    /* 0x4 */ struct M756LNode_s *prev;
} LNODE;
extern void fn_1_1EAFC(LNODE *head, void (*fn)(void *obj));
/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M777Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M777VEC;
typedef struct M781IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M781INTVEC;
typedef struct M782LNode_s {
    /* 0x0 */ struct M782LNode_s *next;
    /* 0x4 */ struct M782LNode_s *prev;
} M782LNODE;
typedef struct M741LNode_s {
    /* 0x0 */ struct M741LNode_s *next;
    /* 0x4 */ struct M741LNode_s *prev;
} LNODE_741;
typedef M756VPORT M741VPORT;
/* Second flying object kind (list lbl_1_bss_45C, size 0x4C): also carries a target slot. */
typedef struct M725Shot2_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M756DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 dead;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 target;
    /* 0x44 */ s32 sound;
    /* 0x48 */ M756MODELREC model;
} M725SHOT2;
void fn_1_11E0(LNODE *list, void (*func)(M725SHOT2 *));
typedef struct M781It_s {
    s32 *p;
    s32 unk;
} M781IT;
typedef struct M781LNode_s_725u {
    /* 0x0 */ struct M781LNode_s_725u *next;
    /* 0x4 */ struct M781LNode_s_725u *prev;
} LNODE_725u;
typedef struct M781Obj_s_725u {
    /* 0x0 */ LNODE_725u node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M781OBJ_725u;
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
    /* 0x00 */ M781OBJ_725u base;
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
typedef struct M741Obj_s {
    /* 0x0 */ LNODE_741 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M741OBJ;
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
typedef struct IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} INTVEC;
#define VEC_MAX 0x3FFFFFFF
void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
static inline u32 VecAllocMax_725u(void)
{
    return VEC_MAX;
}
static inline u32 VecMaxSize2_725u(INTVEC *vec)
{
    return VecAllocMax_725u();
}
static inline u32 VecMaxSize_725u(INTVEC *vec)
{
    return VecMaxSize2_725u(vec);
}
static inline u32 VecCapacity_725u(INTVEC *vec)
{
    return vec->unk0;
}
static inline s32 VecDist3(s32 **first, s32 **last)
{
    return *last - *first;
}
static inline s32 VecDist2(s32 **first, s32 **last)
{
    return VecDist3(first, last);
}
static inline s32 VecDist(s32 **first, s32 **last)
{
    return VecDist2(first, last);
}
static inline s32 *VecBegin(INTVEC *v)
{
    s32 **p = &v->data;

    return *p;
}
/* OS thread plus the heap stack it runs on (thread.cpp). */
typedef struct M745OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M745OSTHREAD;
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 count, u32 size);
void fn_1_11E0(LNODE *list, void (*volatile func)(M725SHOT2 *));

/* Data of this file. The .bss bytes are the empty iterator tags the list calls pass by value; nothing reads the last six. */
volatile u8 lbl_1_bss_DA0 = 0;
volatile u8 lbl_1_bss_DA1 = 0;
volatile u8 lbl_1_bss_DA2 = 0;
volatile u8 lbl_1_bss_DA3 = 0;
volatile u8 lbl_1_bss_DA4 = 0;
volatile u8 lbl_1_bss_DA5 = 0;
u8 lbl_1_bss_DA6 = 0;
u8 lbl_1_bss_DA7 = 0;
u8 lbl_1_bss_DA8 = 0;
u8 lbl_1_bss_DA9 = 0;
u8 lbl_1_bss_DAA = 0;
u8 lbl_1_bss_DAB = 0;
s32 lbl_1_data_820[1] = { 0 };
M781SHADOW *fn_1_22BCC(M781SHADOW *s, s16 del);
void fn_1_23490(M781SHADOW *s);
void *lbl_1_data_824[4] = { 0, 0, (void *)fn_1_22BCC, (void *)fn_1_23490 };
char lbl_1_data_834[] = "vector::insert length error\n";
char lbl_1_data_851[] = "Memory allocation failure";
char lbl_1_data_86B[] = "vector::assign length error\n";

M756INTVEC *fn_1_4A20(M756INTVEC *thisP, s16 del);
void OpDelete(void *ptr);
void *fn_1_1B090(void *obj, s16 del);
void *fn_1_12208(u32 size);
void VecInsert();
void fn_1_13E90(M756VPORT *v);
void *fn_1_1AFB4(void *obj, s32 type);
#define VEC_MAX 0x3FFFFFFF
Vec *fn_1_22608(const Vec *dir, Vec *up);
f32 fn_1_226A4(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
void fn_1_22748(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
M741SHADOW *fn_1_229B4(M741SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg);
M781SHADOW *fn_1_22BCC(M781SHADOW *s, s16 del);
void fn_1_22C60(M781SHADOW *s);
void fn_1_22C74(M781SHADOW *s);
void fn_1_22C88(M781SHADOW *s, u8 lowRes);
void fn_1_22CE4(M781SHADOW *s, u8 *rgba);
void fn_1_22D74(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a);
void fn_1_22E08(M781SHADOW *s, f32 tpLvl);
void fn_1_22E44(M781SHADOW *s, Vec *dir);
void fn_1_22E78(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_23018(M781SHADOW *s, s32 val, u16 mask);
void fn_1_230C8(M781SHADOW *s, s32 val, u16 mask);
void fn_1_23180(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_2322C(M781SHADOW *s, s32 val, u16 mask);
void fn_1_232F0(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_23490(M781SHADOW *s);
void fn_1_2386C(void);
void fn_1_23870(M741INTVEC *thisP);
M756INTVEC *fn_1_238A0(M756INTVEC *thisP, s16 del);
void fn_1_23934(M741INTVEC *thisP);
M756INTVEC *fn_1_23964(M756INTVEC *thisP, s16 del);
void fn_1_239F0();
void fn_1_23EE8();
INTVEC *fn_1_243E0(INTVEC *v, INTVEC *src);
void fn_1_2445C();

/* fn_1_23E78 <- m781DLL:fn_1_23B68 (100%) */
/* Picks an up vector that is not parallel to dir. */
Vec *fn_1_22608(const Vec *dir, Vec *up)
{
    if (0.0f == dir->x && 0.0f == dir->z) {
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

/* fn_1_23F14 <- m781DLL:fn_1_23C04 (100%) */
/* Distance along dir needed so a view of the given half extent subtends fov; writes the offset to out. */
f32 fn_1_226A4(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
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

/* Builds a shadow camera looking at target from along dir. */
#pragma cplusplus on
namespace std {
namespace __fn_1_22748 {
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
extern "C" void fn_1_22748(s32 camera, const Vec *direction, const Vec *target, f32 width, f32 depth, f32 fov)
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

/* fn_1_24224 <- m741DLL:fn_1_254EC (95%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_229B4 {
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
extern "C" void VecInsert(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { VecInsert(this, end(), 1, value); }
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
extern "C" void fn_1_1AFB4(SceneShadow *self, s32 category);
extern "C" void fn_1_13E90(CameraPerspective *self);
extern "C" void *fn_1_23934(CategoryList *self);
extern "C" void *fn_1_238A0(CategoryList *self, s16 mode);
extern "C" void *fn_1_23870(CategoryList *self);
extern "C" void *fn_1_4A20(CategoryList *self, s16 mode);
extern "C" void __construct_array(void *array, void *(*ctor)(CategoryList *), void *(*dtor)(CategoryList *, s16), u32 size, u32 count);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
extern "C" SceneShadow *fn_1_229B4(SceneShadow *self, s32 mask, const Vec *direction, f32 fov)
{
    fn_1_1AFB4(self, 1001);
    self->vtable = lbl_1_data_824;
    fn_1_13E90(&self->perspective);
    self->cameraMask = (u16)mask;
    self->collectCategories = true;
    __construct_array(self->categories, fn_1_23934, fn_1_238A0, sizeof(CategoryList), 16);
    __construct_array(self->spheres, fn_1_23870, fn_1_4A20, sizeof(CategoryList), 16);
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
            self->categories[index].push_back(lbl_1_data_820[0]);
        }
        self->spheres[index].clear();
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* fn_1_2443C <- m781DLL:fn_1_2412C (100%) */
/* Shadow wrapper destructor. */
M781SHADOW *fn_1_22BCC(M781SHADOW *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = (void **)lbl_1_data_824;
        __destroy_arr(s->slotB, fn_1_4A20, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_238A0, 0xC, 0x10);
        fn_1_1B090(&s->base, 0);
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

/* fn_1_244D0 <- m781DLL:fn_1_241C0 (100%) */
void fn_1_22C60(M781SHADOW *s)
{
    s->enable = 1;
}

/* fn_1_244E4 <- m781DLL:fn_1_241D4 (100%) */
void fn_1_22C74(M781SHADOW *s)
{
    s->enable = 0;
}

/* fn_1_244F8 <- m781DLL:fn_1_241E8 (97%) */
/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */
void fn_1_22C88(M781SHADOW *s, u8 lowRes)
{
    u32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

/* fn_1_24554 <- m781DLL:fn_1_24244 (100%) */
/* rgba: shadow color in rgb, opacity in alpha. */
void fn_1_22CE4(M781SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / 255.0, s->camBit);
}

/* fn_1_245E4 <- m781DLL:fn_1_242D4 (100%) */
void fn_1_22D74(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / 255.0, s->camBit);
}

/* fn_1_24678 <- m781DLL:fn_1_24368 (100%) */
void fn_1_22E08(M781SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

/* fn_1_246B4 <- m781DLL:fn_1_243A4 (100%) */
void fn_1_22E44(M781SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

/* fn_1_246E8 <- m781DLL:fn_1_243D8 (53%) */
/* Appends the range [src.begin, src.end) to the slotB array of every camera in mask. */
typedef struct M756It_s {
    s32 *p;
    s32 unk;
} M756IT;
void fn_1_22E78(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotB[i];
                M756IT last;
                M756IT l2;
                M756IT first;
                M756IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M756IT *volatile pl;
                M756IT *volatile pf;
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
                M756IT *plast;
                M756IT *pfirst;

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
                t0 = lbl_1_bss_DA0;
                t0b = t0;
                t2 = lbl_1_bss_DA2;
                t2b = t2;
                t1 = lbl_1_bss_DA1;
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
                fn_1_239F0(v, ve, pf, pl, ptag);
            }
        }
    }
}

/* fn_1_24888 <- m781DLL:fn_1_24578 (100%) */
void fn_1_23018(M781SHADOW *s, s32 val, u16 mask)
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
                VecInsert((M741INTVEC *)v, (s32 *)p, 1, (s32 *)&val);
            }
        }
    }
}

/* fn_1_24938 <- m781DLL:fn_1_24628 (100%) */
void fn_1_230C8(M781SHADOW *s, s32 val, u16 mask)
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
                VecInsert((M741INTVEC *)v, (s32 *)p, 1, (s32 *)&val);
            }
        }
    }
}

/* fn_1_249F0 <- m781DLL:fn_1_246E0 (100%) */
/* Replaces the slotA array of every camera in mask by a copy of src. */
void fn_1_23180(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_243E0((INTVEC *)v, (INTVEC *)src);
            }
        }
    }
}

/* fn_1_24A9C <- m781DLL:fn_1_2478C (96%) */
#pragma cplusplus on
namespace std {
namespace __fn_1_2322C {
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
extern "C" void VecInsert(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { VecInsert(this, end(), 1, value); }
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
extern "C" void fn_1_2322C(SceneShadow *self, s32 category, u16 mask)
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

/* fn_1_24B60 <- m781DLL:fn_1_24850 (53%) */
/* Appends the range [src.begin, src.end) to the slotA array of every camera in mask. */
void fn_1_232F0(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];
                M756IT last;
                M756IT l2;
                M756IT first;
                M756IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M756IT *volatile pl;
                M756IT *volatile pf;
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
                M756IT *plast;
                M756IT *pfirst;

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
                t0 = lbl_1_bss_DA3;
                t0b = t0;
                t2 = lbl_1_bss_DA5;
                t2b = t2;
                t1 = lbl_1_bss_DA4;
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
                fn_1_23EE8(v, ve, pf, pl, ptag);
            }
        }
    }
}

/* fn_1_24D00 <- m781DLL:fn_1_249F0 (67%) */
/* Per frame: for every camera bit, gathers the flagB focus nodes of slotA and the slotB entries into one list,
 * lets fn_1_12F20 solve the light position, writes the result into the shadow camera, then clears slotB. */
void fn_1_1531C(M777VEC *list, s32 idx);
f32 fn_1_12F20(M781LOOK *look, M781VPORT *cfg, M781GVEC *list);
void fn_1_23490(M781SHADOW *s)
{
    s32 i;

    if (s->camBit == 0) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if ((u32)(s->camBit & (1 << i)) != 0) {
            M781SHBUF *buf;
            M781INTVEC *a = &s->slotA[i];
            M781INTVEC *b = &s->slotB[i];
            M781INTVEC list;
            M781INTVEC *self;
            M781LOOK look;
            f32 fov;
            M756IT last;
            M756IT l2;
            M756IT first;
            M756IT f2;
            /* MATCH HACK */
            s32 *volatile ve;
            s32 *volatile bg;
            s32 *volatile e;
            s32 *volatile fp;
            s32 *volatile lp;
            s32 *volatile d1;
            s32 *volatile d2;
            s32 volatile n1;
            s32 *volatile ep1;
            s32 *volatile e1;
            s32 *volatile e2;
            s32 *volatile b1;
            s32 *volatile b2;
            s32 *volatile v1;
            s32 *volatile v2;
            u8 *volatile ptag;
            M756IT *volatile pl;
            M756IT *volatile pf;
            u32 volatile cnt1;
            u8 volatile t0;
            u8 volatile t0b;
            u8 volatile t2;
            u8 volatile t2b;
            u8 volatile t1;
            u8 volatile t1b;
            u8 volatile tag;
            u8 volatile tag2;
            s32 j;
            s32 **pa;
            s32 *pe;
            s32 **pd;
            s32 **pd2;
            M756IT *plast;
            M756IT *pfirst;
            s32 n;
            M781INTVEC *plist;

            plist = &list;
            self = plist;
            self->unk0 = 0;
            self->count = 0;
            self->data = 0;
            if (s->enable) {
                n1 = a->count;
                n = n1;
                for (j = 0; j < n; j++) {
                    pa = &a->data;
                    ep1 = *pa + j;
                    pe = ep1;
                    fn_1_1531C((M777VEC *)&list, *pe);
                }
            }
            pd = &b->data;
            e1 = *pd + b->count;
            e2 = e1;
            e = e2;
            pd2 = &b->data;
            b1 = *pd2;
            b2 = b1;
            bg = b2;
            v1 = list.data + list.count;
            v2 = v1;
            ve = v2;
            t0 = lbl_1_bss_DA0;
            t0b = t0;
            t2 = lbl_1_bss_DA2;
            t2b = t2;
            t1 = lbl_1_bss_DA1;
            t1b = t1;
            lp = e;
            fp = bg;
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
            fn_1_239F0(&list, ve, pf, pl, ptag);
            cnt1 = list.count;
            if (cnt1 == 0) {
                if (list.data != 0) {
                    d1 = list.data;
                    OpDelete(d1);
                }
                (void)0; // MATCH HACK
            } else {
                look.pos.x = 0.0f;
                look.pos.y = 0.0f;
                look.pos.z = 0.0f;
                look.target.x = s->dir.x;
                look.target.y = s->dir.y;
                look.target.z = s->dir.z;
                if (0.0f == s->dir.x && 0.0f == s->dir.z) {
                    look.up.x = 0.0f;
                    look.up.y = 0.0f;
                    look.up.z = 1.0f;
                } else {
                    look.up.x = 0.0f;
                    look.up.y = 1.0f;
                    look.up.z = 0.0f;
                }
                fov = fn_1_12F20(&look, &s->cfg, (M781GVEC *)&list);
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
                b->count = 0;
                if (list.data != 0) {
                    d2 = list.data;
                    OpDelete(d2);
                }
            }
        }
    }
}

void fn_1_2386C(void)
{
}

/* fn_1_250E0 <- m741DLL:fn_1_263A8 (100%) */
void fn_1_23870(M741INTVEC *thisP)
{
    M741INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M756INTVEC *fn_1_238A0(M756INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_251A4 <- m741DLL:fn_1_263A8 (100%) */
void fn_1_23934(M741INTVEC *thisP)
{
    M741INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

M756INTVEC *fn_1_23964(M756INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* fn_1_25260 <- m781DLL:fn_1_24F50 (42%) */
/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_239F0 {
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_239F0(__vector<u32, lbl_1_data_851> *self, u32 *position, __source first, __source last, __forward_tag)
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

/* fn_1_25260 <- m781DLL:fn_1_24F50 (42%) */
/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_23EE8 {
typedef __convert_iterator<u32, int *> __source;
extern "C" void fn_1_23EE8(__vector<u32, lbl_1_data_851> *self, u32 *position, __source first, __source last, __forward_tag)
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
INTVEC *fn_1_243E0(INTVEC *v, INTVEC *src)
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
        fn_1_2445C(v, first, last, tp);
    }
    return v;
}
#pragma dont_inline reset

/* fn_1_25CCC <- m716DLL:fn_1_5980 (81%) */
/* vector<s32>::assign(first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2445C {
extern "C" void fn_1_2445C(__vector<u32, lbl_1_data_851> *self, const u32 *first, const u32 *last, __forward_tag)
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

const char StartupRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: startup.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char SubThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: subthread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
const char ThreadRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: thread.cpp,v 1.22 2005/09/05 12:04:36 shino Exp $";
