#define MATH_CPLUSPLUS_INLINE
#include "dolphin.h"
#include "REL/m777dll.h"
#include "math.h"
#include "game/hu3d.h"
#include "humath.h"
#define STD_NEW fn_1_E6E0
#define STD_DELETE fn_1_E7E0
#include "REL/std_views.h"

/* Version strings; each was its own source file in the original. */
const char SceneShadowRcsId[] ATTRIBUTE_ALIGN(8) = "$Id: scene_shadow.cpp,v 1.24 2005/09/05 12:04:36 shino Exp $";


/*
 * m777: "CShadow", a wrapper around the multi-camera shadow (Hu3DShadowMulti*). One instance
 * owns one camera bit and two 16 entry arrays of 12 byte elements.
 */

typedef struct M777ShadowCfg_s {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ f32 left;
    /* 0x0C */ f32 right;
    /* 0x10 */ f32 top;
    /* 0x14 */ f32 bottom;
    /* 0x18 */ f32 fov; /* radians */
} M777SHADOWCFG; /* size 0x1C */

/* Element of both arrays; first word counts used entries, second is a heap pointer. */
typedef struct M777ShadowSlot_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 num;
    /* 0x8 */ f32 *buf;
} M777SHADOWSLOT; /* size 0xC */

typedef struct M777Shadow_s {
    /* 0x000 */ void *next;
    /* 0x004 */ void *prev;
    /* 0x008 */ void *vt;
    /* 0x00C */ s32 key;
    /* 0x010 */ M777SHADOWCFG cfg;
    /* 0x02C */ u8 pad2C[8];
    /* 0x034 */ u16 camBit;
    /* 0x036 */ u8 enable : 1;
    /* 0x036 */ u8 flags : 7;
    /* 0x038 */ Vec dir;
    /* 0x044 */ M777SHADOWSLOT slotA[16];
    /* 0x104 */ M777SHADOWSLOT slotB[16];
} M777SHADOW; /* size 0x1C4 */

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern void fn_1_E7E0(void *ptr);
extern void *fn_1_1854C(void *obj, s32 id);
extern void *fn_1_18628(void *obj, s32 del);
extern void fn_1_10368(void *obj);
extern void fn_1_2D58(void *obj, void *ptr, s32 n, void *ref);
extern void fn_1_6544(void);
extern void fn_1_C30(void);

/* Data of this file. The .bss bytes are the empty iterator tags the list calls pass by value; nothing reads the last six. */
volatile u8 lbl_1_bss_B70 = 0;
volatile u8 lbl_1_bss_B71 = 0;
volatile u8 lbl_1_bss_B72 = 0;
volatile u8 lbl_1_bss_B73 = 0;
volatile u8 lbl_1_bss_B74 = 0;
volatile u8 lbl_1_bss_B75 = 0;
u8 lbl_1_bss_B76 = 0;
u8 lbl_1_bss_B77 = 0;
u8 lbl_1_bss_B78 = 0;
u8 lbl_1_bss_B79 = 0;
u8 lbl_1_bss_B7A = 0;
u8 lbl_1_bss_B7B = 0;
s32 lbl_1_data_13F0[1] = { 0 };
M777SHADOW *fn_1_22DF0(M777SHADOW *s, s16 del);
extern void fn_1_236B4();
void *lbl_1_data_13F4[4] = { 0, 0, (void *)fn_1_22DF0, (void *)fn_1_236B4 };
char lbl_1_data_1404[] = "vector::insert length error\n";
char lbl_1_data_1421[] = "Memory allocation failure";
char lbl_1_data_143B[] = "vector::assign length error\n";

/* Picks an up vector that is not parallel to dir. */
Vec *fn_1_2282C(const Vec *dir, Vec *up)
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

/* Distance along dir needed so a view of the given half extent subtends fov; writes the offset to out. */
f32 fn_1_228C8(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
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
namespace __fn_1_2296C {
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
extern "C" void fn_1_2296C(s32 camera, const Vec *direction, const Vec *target, f32 width, f32 depth, f32 fov)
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

/* CShadow constructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_22BD8 {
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
extern "C" void fn_1_2D58(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { fn_1_2D58(this, end(), 1, value); }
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
extern "C" void fn_1_1854C(SceneShadow *self, s32 category);
extern "C" void fn_1_10368(CameraPerspective *self);
extern "C" void *fn_1_23AC4(CategoryList *self);
extern "C" void *fn_1_6544(CategoryList *self, s16 mode);
extern "C" void *fn_1_23A94(CategoryList *self);
extern "C" void *fn_1_C30(CategoryList *self, s16 mode);
extern "C" void __construct_array(void *array, void *(*ctor)(CategoryList *), void *(*dtor)(CategoryList *, s16), u32 size, u32 count);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
extern "C" SceneShadow *fn_1_22BD8(SceneShadow *self, s32 mask, const Vec *direction, f32 fov)
{
    fn_1_1854C(self, 1001);
    self->vtable = lbl_1_data_13F4;
    fn_1_10368(&self->perspective);
    self->cameraMask = (u16)mask;
    self->collectCategories = true;
    __construct_array(self->categories, fn_1_23AC4, fn_1_6544, sizeof(CategoryList), 16);
    __construct_array(self->spheres, fn_1_23A94, fn_1_C30, sizeof(CategoryList), 16);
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
            self->categories[index].push_back(lbl_1_data_13F0[0]);
        }
        self->spheres[index].clear();
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* CShadow destructor. */
M777SHADOW *fn_1_22DF0(M777SHADOW *s, s16 del)
{
    if (s != 0) {
        s->vt = lbl_1_data_13F4;
        __destroy_arr(s->slotB, fn_1_C30, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_6544, 0xC, 0x10);
        fn_1_18628(s, 0);
        if (del > 0) {
            fn_1_E7E0(s);
        }
    }
    return s;
}

void fn_1_22E84(M777SHADOW *s)
{
    s->enable = 1;
}

void fn_1_22E98(M777SHADOW *s)
{
    s->enable = 0;
}

/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */
void fn_1_22EAC(M777SHADOW *s, u8 lowRes)
{
    u32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

/* rgba: shadow color in rgb, opacity in alpha. */
void fn_1_22F08(M777SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / 255.0, s->camBit);
}

void fn_1_22F98(M777SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / 255.0, s->camBit);
}

void fn_1_2302C(M777SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

void fn_1_23068(M777SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}typedef struct M739ShadowCfg_s {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ f32 left;
    /* 0x0C */ f32 right;
    /* 0x10 */ f32 top;
    /* 0x14 */ f32 bottom;
    /* 0x18 */ f32 fov; /* radians */
} M739SHADOWCFG;

typedef struct M739ShadowSlot_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 num;
    /* 0x8 */ s32 *buf;
} M739SHADOWSLOT;

typedef struct M739ShObj_s {
    /* 0x0 */ void *next;
    /* 0x4 */ void *prev;
    /* 0x8 */ void *vt;
    /* 0xC */ s32 key;
} M777SHOBJ;

typedef struct M739Shadow_s {
    /* 0x000 */ M777SHOBJ base;
    /* 0x010 */ M739SHADOWCFG cfg;
    /* 0x02C */ u8 pad2C[8];
    /* 0x034 */ u16 camBit;
    /* 0x036 */ u8 enable : 1;
    /* 0x036 */ u8 flags : 7;
    /* 0x038 */ Vec dir;
    /* 0x044 */ M739SHADOWSLOT slotA[16];
    /* 0x104 */ M739SHADOWSLOT slotB[16];
} M739SHADOW;

typedef struct M739ShIt_s {
    s32 *p;
    s32 unk;
} M777SHIT;

typedef struct M739It_s {
    s32 *p;
    s32 unk;
} M777IT;


void fn_1_23AF4(M739SHADOWSLOT *v, s32 *pos, M777SHIT *first, M777SHIT *last, u8 *tag);
void fn_1_2309C(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M739SHADOWSLOT *v = &s->slotB[i];
                M777IT last;
                M777IT l2;
                M777IT first;
                M777IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M777IT *volatile pl;
                M777IT *volatile pf;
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
                M777IT *plast;
                M777IT *pfirst;

                pd = &src->buf;
                e1 = *pd + src->num;
                e2 = e1;
                e = e2;
                pd2 = &src->buf;
                b1 = *pd2;
                b2 = b1;
                b = b2;
                pd3 = &v->buf;
                v1 = *pd3 + v->num;
                v2 = v1;
                ve = v2;
                t0 = lbl_1_bss_B70;
                t0b = t0;
                t2 = lbl_1_bss_B72;
                t2b = t2;
                t1 = lbl_1_bss_B71;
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
                fn_1_23AF4(v, ve, (M777SHIT *)pf, (M777SHIT *)pl, ptag);
            }
        }
    }
}

/* Appends one extra point to every camera in mask. */
void fn_1_2323C(M739SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M739SHADOWSLOT *v = &s->slotB[i];
                s32 **pd;
                s32 *p;

                pd = &v->buf;
                p = *pd + v->num;
                fn_1_2D58((void *)((M739SHADOWSLOT *)v), (void *)((s32 *)p), 1, (void *)((s32 *)&val));
            }
        }
    }
}

/* Every camera in mask now frames only the focus val. */
void fn_1_232EC(M739SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M739SHADOWSLOT *v = &s->slotA[i];
                s32 **pd;
                s32 *p;

                v->num = 0;
                pd = &v->buf;
                p = *pd + v->num;
                fn_1_2D58((void *)((M739SHADOWSLOT *)v), (void *)((s32 *)p), 1, (void *)((s32 *)&val));
            }
        }
    }
}

M739SHADOWSLOT *fn_1_244E4(M739SHADOWSLOT *v, M739SHADOWSLOT *src);
void fn_1_233A4(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M739SHADOWSLOT *v = &s->slotA[i];

                v->num = 0;
                fn_1_244E4(v, src);
            }
        }
    }
}

/* Adds the focus val to every camera in mask. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23450 {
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
extern "C" void fn_1_2D58(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { fn_1_2D58(this, end(), 1, value); }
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
extern "C" void fn_1_23450(SceneShadow *self, s32 category, u16 mask)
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

void fn_1_23FEC(M739SHADOWSLOT *v, s32 *pos, M777SHIT *first, M777SHIT *last, u8 *tag);
void fn_1_23514(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M739SHADOWSLOT *v = &s->slotA[i];
                M777IT last;
                M777IT l2;
                M777IT first;
                M777IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M777IT *volatile pl;
                M777IT *volatile pf;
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
                M777IT *plast;
                M777IT *pfirst;

                pd = &src->buf;
                e1 = *pd + src->num;
                e2 = e1;
                e = e2;
                pd2 = &src->buf;
                b1 = *pd2;
                b2 = b1;
                b = b2;
                pd3 = &v->buf;
                v1 = *pd3 + v->num;
                v2 = v1;
                ve = v2;
                t0 = lbl_1_bss_B73;
                t0b = t0;
                t2 = lbl_1_bss_B75;
                t2b = t2;
                t1 = lbl_1_bss_B74;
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
                fn_1_23FEC(v, ve, (M777SHIT *)pf, (M777SHIT *)pl, ptag);
            }
        }
    }
}


/* Hu3DShadowBuf entry as this module writes it (stride 0x9C): fov at +0x14, then pos / target / up. */
typedef struct M777ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M777SHBUF; /* size 0x9C */

/* Camera look solved by fn_1_F3F8: position, up, target. */
typedef struct M777ShLook_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M777SHLOOK;

/* Per frame (vtable slot): for every camera, gathers the points of its focus list (only while enabled) and its
 * extra points, lets the camera solver fn_1_F3F8 fit a view looking along dir around them, and writes the result
 * into the shadow camera. */
extern f32 fn_1_F3F8(M777SHLOOK *look, M739SHADOWCFG *cfg, M739SHADOWSLOT *list);
extern void fn_1_116FC(M739SHADOWSLOT *list, s32 id);
#pragma dont_inline on
void fn_1_236B4(M739SHADOW *s)
{
    s32 i;
    s32 cnt;

    if (s->camBit == 0) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if ((u32)(s->camBit & (1 << i)) != 0) {
            M739SHADOWSLOT *a = &s->slotA[i];
            M739SHADOWSLOT *bv = &s->slotB[i];
            M777SHLOOK look;
            M739SHADOWSLOT list;
            M777SHIT last;
            M777SHIT l2;
            M777SHIT first;
            M777SHIT f2;
            M739SHADOWSLOT *lp1;
            M739SHADOWSLOT *lq;
            M777SHBUF *buf;
            f32 fov;
            s32 *ve;
            s32 *b;
            s32 *e;
            s32 *fp;
            s32 *lp;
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
            M777SHIT *volatile pl;
            M777SHIT *volatile pf;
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
            lq->num = 0;
            lq->buf = 0;
            if (s->enable) {
                s32 j;

                c1 = a->num;
                cnt = c1;

                for (j = 0; j < cnt; j++) {
                    s32 **pd = &a->buf;
                    s32 *e3;

                    ee = *pd + j;
                    e3 = ee;

                    fn_1_116FC(&list, *e3);
                }
            }
            {
                s32 **pd = &bv->buf;
                s32 **pd2;
                s32 **pd3;
                M777SHIT *plast;
                M777SHIT *pfirst;

                e1 = *pd + bv->num;
                e2 = e1;
                e = e2;
                pd2 = &bv->buf;
                b1 = *pd2;
                b2 = b1;
                b = b2;
                v1 = list.buf + list.num;
                v2 = v1;
                ve = v2;
                t0 = lbl_1_bss_B70;
                t0b = t0;
                t2 = lbl_1_bss_B72;
                t2b = t2;
                t1 = lbl_1_bss_B71;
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
                fn_1_23AF4(&list, ve, pf, pl, ptag);
            }
            cc = list.num;
            if (cc == 0) {
                if (list.buf != 0) {
                    d1 = list.buf;
                    fn_1_E7E0(d1);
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
                fov = fn_1_F3F8(&look, (M739SHADOWCFG *)(&s->cfg), (M739SHADOWSLOT *)&list);
                buf = &((M777SHBUF *)Hu3DShadowBuf)[i];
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
                bv->num = 0;
                if (list.buf != 0) {
                    d2 = list.buf;
                    fn_1_E7E0(d2);
                }
            }
        }
    }
}
#pragma dont_inline reset

/* Empty virtual slot. */
void fn_1_23A90(s32 unused)
{
}

/* vector<s32> constructor (spheres). */
void fn_1_23A94(M739SHADOWSLOT *v)
{
    M739SHADOWSLOT *p = v;

    p->unk0 = 0;
    p->num = 0;
    p->buf = NULL;
}

/* vector<s32> constructor (categories). */
void fn_1_23AC4(M739SHADOWSLOT *v)
{
    M739SHADOWSLOT *p = v;

    p->unk0 = 0;
    p->num = 0;
    p->buf = NULL;
}

/* vector<s32>::insert(pos, first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_23AF4 {
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_23AF4(__vector<u32, lbl_1_data_1421> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_1404);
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

/* vector<s32>::insert(pos, first, last), second instantiation. */
#pragma cplusplus on
namespace std {
namespace __fn_1_23FEC {
typedef __convert_iterator<u32, int *> __source;
extern "C" void fn_1_23FEC(__vector<u32, lbl_1_data_1421> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_1404);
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

/* vector<s32>::operator=(src). */
void fn_1_24560(M739SHADOWSLOT *v, s32 *first, s32 *last, u8 *tag);
M739SHADOWSLOT *fn_1_244E4(M739SHADOWSLOT *v, M739SHADOWSLOT *src)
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
        pe = &src->buf;
        last = *pe + src->num;
        pb = &src->buf;
        first = *pb;
        fn_1_24560(v, first, last, tp);
    }
    return v;
}

/* vector<s32>::assign(first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_24560 {
extern "C" void fn_1_24560(__vector<u32, lbl_1_data_1421> *self, const u32 *first, const u32 *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_143B);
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
