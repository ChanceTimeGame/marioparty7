#include "dolphin.h"
#include "math.h"
#include "game/hu3d.h"
#include "humath.h"
/*
 * m777: "CShadow", a wrapper around the multi-camera shadow (Hu3DShadowMulti*). One instance
 * owns one camera bit and two 16 entry arrays of 12 byte elements.
 */

typedef struct M739ShadowCfg_s {
    /* 0x00 */ u8 unk0[8];
    /* 0x08 */ f32 left;
    /* 0x0C */ f32 right;
    /* 0x10 */ f32 top;
    /* 0x14 */ f32 bottom;
    /* 0x18 */ f32 fov; /* radians */
} M739SHADOWCFG; /* size 0x1C */

/* vector<s32> (capacity, size, buffer): the focus ids / extra points a shadow camera has to keep in frame. */
typedef struct M739ShadowSlot_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 num;
    /* 0x8 */ s32 *buf;
} M739SHADOWSLOT; /* size 0xC */

/* Scene object base: list node, vtable, registration key (ctor fn_1_2966C, dtor fn_1_29748). */
typedef struct M739ShObj_s {
    /* 0x0 */ void *next;
    /* 0x4 */ void *prev;
    /* 0x8 */ void *vt;
    /* 0xC */ s32 key;
} M739SHOBJ;


typedef struct M739Shadow_s {
    /* 0x000 */ M739SHOBJ base;
    /* 0x010 */ M739SHADOWCFG cfg;
    /* 0x02C */ u8 pad2C[8];
    /* 0x034 */ u16 camBit;
    /* 0x036 */ u8 enable : 1;
    /* 0x036 */ u8 flags : 7;
    /* 0x038 */ Vec dir;
    /* 0x044 */ M739SHADOWSLOT slotA[16];
    /* 0x104 */ M739SHADOWSLOT slotB[16];
} M739SHADOW; /* size 0x1C4 */

extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern void fn_1_1BACC(void *ptr);
extern void *fn_1_2966C(void *obj, s32 id);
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

void *fn_1_29748(M781OBJ *this, s16 del);
extern void fn_1_1D654(void *obj);
extern void fn_1_45C8(void *obj, void *ptr, s32 n, void *ref);
extern void fn_1_5018(void);
/* overridden: extern void fn_1_365BC(void); */
extern void fn_1_63BC(void);
extern void fn_1_ED24(void);
extern u8 lbl_1_data_1718[];
extern u8 lbl_1_data_171C[];

#include "game/gamemes.h"
#define STD_NEW __nw__FUl
#define STD_DELETE fn_1_1BACC
#include "REL/std_views.h"

/* Hu3DShadowBuf entry as this module writes it (stride 0x9C): fov at +0x14, then pos / target / up. */
typedef struct M739ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M739SHBUF; /* size 0x9C */

/* Camera look solved by fn_1_1C6E4: position, up, target. */
typedef struct M739ShLook_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M739SHLOOK;

/* Iterator object of the range inserts (pointer first). */
typedef struct M739ShIt_s {
    s32 *p;
    s32 unk;
} M739SHIT;

/* ---- Score window (MgScoreBox wrapper, vtable data_1780): box id, number of character icons, size, the clamp
 * limits of its centre derived from the layout margins, and the position. ---- */
typedef struct M739Win_s {
    /* 0x00 */ void *vt;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 icons; /* character icons (0 = plain box) */
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y; -1 = unlimited */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M739WIN; /* size 0x2C */

/* Sphere: centre and radius. */
typedef struct M739Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M739SPHERE;

extern u8 lbl_1_data_1780[]; /* score window vtable */
extern f32 fn_1_1C6E4(M739SHLOOK *look, M739SHADOWCFG *cfg, M739SHADOWSLOT *list);
extern void fn_1_1E334(M739SHADOWSLOT *list, s32 id);
extern void fn_1_1BACC(void *ptr);
extern void *__nw__FUl(u32 size);
extern void fn_800F6464(void);

/* Width of the character icon row of a score window. */
static inline s32 M739_WinIconsW(s32 n)
{
    s32 w;

    if (n <= 0) {
        w = 0;
    } else {
        w = n * 0x22 + 5;
    }
    return w;
}

/* Character icon setup of a multi icon window (filled by the team panels). */
typedef struct M739WinDesc_s {
    /* 0x0 */ u8 chars[2];
    /* 0x4 */ f32 x;
} M739WINDESC;

/* MSL stderr (stream 2) and abort, as the vector templates use them. */
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);

/* Every m739 function in address order. */
Vec *fn_1_35354(const Vec *dir, Vec *up);
f32 fn_1_353F0(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
void fn_1_35494(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
M739SHADOW *fn_1_35700(M739SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg);
M781SHADOW * fn_1_35918(M781SHADOW *s, s16 del);
void fn_1_359AC(M739SHADOW *s);
void fn_1_359C0(M739SHADOW *s);
void fn_1_359D4(M739SHADOW *s, u8 lowRes);
void fn_1_35A30(M739SHADOW *s, u8 *rgba);
void fn_1_35AC0(M739SHADOW *s, u8 r, u8 g, u8 b, u8 a);
void fn_1_35B54(M739SHADOW *s, f32 tpLvl);
void fn_1_35B90(M739SHADOW *s, Vec *dir);
void fn_1_35BC4(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask);
void fn_1_35D64(M739SHADOW *s, s32 val, u16 mask);
void fn_1_35E14(M739SHADOW *s, s32 val, u16 mask);
void fn_1_35ECC(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask);
void fn_1_35F78(M739SHADOW *s, s32 val, u16 mask);
void fn_1_3603C(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask);
void fn_1_361DC(M739SHADOW *s);
void fn_1_365B8(s32 unused);
void fn_1_365BC(M739SHADOWSLOT *v);
void fn_1_365EC(M739SHADOWSLOT *v, s32 *pos, M739SHIT *first, M739SHIT *last, u8 *tag);
void fn_1_36AE4(M739SHADOWSLOT *v, s32 *pos, M739SHIT *first, M739SHIT *last, u8 *tag);
M739SHADOWSLOT *fn_1_36FDC(M739SHADOWSLOT *v, M739SHADOWSLOT *src);
void fn_1_37058(M739SHADOWSLOT *v, s32 *first, s32 *last, u8 *tag);
M739WIN *fn_1_371F4(M739WIN *w, s32 width, s32 height);
M739WIN *fn_1_372B0(M739WIN *w, s32 width, s32 unused, s32 charNo);
typedef struct M701ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 box; /* MgScoreBox group id */
    /* 0x08 */ s32 rows; /* 0 = plain box, 1 = one character, n = n characters */
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y of the centre; -1 = no limit */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M701SCOREBOX;

M701SCOREBOX * fn_1_37364(M701SCOREBOX *this, s32 n, s32 unused, u8 *charNo, s32 num);
void fn_1_37448(M739WIN *w);
M739WIN *fn_1_374E0(M739WIN *w, s16 del);
f32 fn_1_37544(M739WIN *w);
f32 fn_1_3754C(M739WIN *w);
f32 fn_1_37618(M739WIN *w);
s32 fn_1_37670(M739WIN *w);
void fn_1_376E0(M739WIN *w, f32 x, f32 y);
void fn_1_37934(M739WIN *w, s32 left, s32 right, s32 top, s32 bottom);
void fn_1_3799C(M739WIN *w, s32 x);
void fn_1_379D8(M739WIN *w, s32 x);
void fn_1_37A18(M739WIN *w, s32 y);
void fn_1_37A58(M739WIN *w, s32 y);
void fn_1_37A98(M739WIN *w, s32 color);
void fn_1_37AD8(M739WIN *w, f32 level);
s32 fn_1_37B4C(M739SPHERE *a, M739SPHERE *b);
s32 fn_1_37BF4(Vec *a, Vec *b, f32 bias, f32 k);
u8 fn_1_37DC4(f32 *tOut, Vec *a0, M739SPHERE *a1, Vec *b0, M739SPHERE *b1);

/* Picks an up vector that is not parallel to dir. */

Vec *fn_1_35354(const Vec *dir, Vec *up)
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

f32 fn_1_353F0(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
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
namespace __fn_1_35494 {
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
extern "C" void fn_1_35494(s32 camera, const Vec *direction, const Vec *target, f32 width, f32 depth, f32 fov)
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

/* CShadow constructor: a scene object (key 0x3E9) driving the shadow cameras of camBit. Every camera starts out
 * framing the default focus (data_1718) and no extra points. */
#pragma cplusplus on
namespace std {
namespace __fn_1_35700 {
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
extern "C" void fn_1_45C8(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { fn_1_45C8(this, end(), 1, value); }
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
extern "C" void fn_1_2966C(SceneShadow *self, s32 category);
extern "C" void *lbl_1_data_171C[];
extern "C" const s32 lbl_1_data_1718;
extern "C" void fn_1_1D654(CameraPerspective *self);
extern "C" void *fn_1_5018(CategoryList *self);
extern "C" void *fn_1_63BC(CategoryList *self, s16 mode);
extern "C" void *fn_1_365BC(CategoryList *self);
extern "C" void *fn_1_ED24(CategoryList *self, s16 mode);
extern "C" void __construct_array(void *array, void *(*ctor)(CategoryList *), void *(*dtor)(CategoryList *, s16), u32 size, u32 count);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
extern "C" SceneShadow *fn_1_35700(SceneShadow *self, s32 mask, const Vec *direction, f32 fov)
{
    fn_1_2966C(self, 1001);
    self->vtable = lbl_1_data_171C;
    fn_1_1D654(&self->perspective);
    self->cameraMask = (u16)mask;
    self->collectCategories = true;
    __construct_array(self->categories, fn_1_5018, fn_1_63BC, sizeof(CategoryList), 16);
    __construct_array(self->spheres, fn_1_365BC, fn_1_ED24, sizeof(CategoryList), 16);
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
            self->categories[index].push_back(lbl_1_data_1718);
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
M781SHADOW * fn_1_35918(M781SHADOW *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = (void **)lbl_1_data_171C;
        __destroy_arr(s->slotB, fn_1_ED24, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_63BC, 0xC, 0x10);
        fn_1_29748((void *)(&s->base), 0);
        if (del > 0) {
            fn_1_1BACC(s);
        }
    }
    return s;
}

void fn_1_359AC(M739SHADOW *s)
{
    s->enable = 1;
}

void fn_1_359C0(M739SHADOW *s)
{
    s->enable = 0;
}

/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */

void fn_1_359D4(M739SHADOW *s, u8 lowRes)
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

void fn_1_35A30(M739SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / 255.0, s->camBit);
}

void fn_1_35AC0(M739SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / 255.0, s->camBit);
}

void fn_1_35B54(M739SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

void fn_1_35B90(M739SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

/* Appends the points of src to the extra point list of every camera in mask. */
extern volatile u8 lbl_1_bss_CAA;
extern volatile u8 lbl_1_bss_CA9;
extern volatile u8 lbl_1_bss_CA8;
typedef struct M739It_s {
    s32 *p;
    s32 unk;
} M739IT;
void fn_1_35BC4(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M739SHADOWSLOT *v = &s->slotB[i];
                M739IT last;
                M739IT l2;
                M739IT first;
                M739IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M739IT *volatile pl;
                M739IT *volatile pf;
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
                M739IT *plast;
                M739IT *pfirst;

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
                t0 = lbl_1_bss_CA8;
                t0b = t0;
                t2 = lbl_1_bss_CAA;
                t2b = t2;
                t1 = lbl_1_bss_CA9;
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
                fn_1_365EC(v, ve, (M739SHIT *)pf, (M739SHIT *)pl, ptag);
            }
        }
    }
}

/* Appends one extra point to every camera in mask. */
void fn_1_35D64(M739SHADOW *s, s32 val, u16 mask)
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
                fn_1_45C8((void *)((M739SHADOWSLOT *)v), (void *)((s32 *)p), 1, (void *)((s32 *)&val));
            }
        }
    }
}

/* Every camera in mask now frames only the focus val. */
void fn_1_35E14(M739SHADOW *s, s32 val, u16 mask)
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
                fn_1_45C8((void *)((M739SHADOWSLOT *)v), (void *)((s32 *)p), 1, (void *)((s32 *)&val));
            }
        }
    }
}

/* Replaces the focus list of every camera in mask by a copy of src. */
void fn_1_35ECC(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M739SHADOWSLOT *v = &s->slotA[i];

                v->num = 0;
                fn_1_36FDC(v, src);
            }
        }
    }
}

/* Adds the focus val to every camera in mask. */
#pragma cplusplus on
namespace std {
namespace __fn_1_35F78 {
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
extern "C" void fn_1_45C8(CategoryList *self, s32 *position, u32 number, const s32 &value);
inline void CategoryList::push_back(const s32 &value) { fn_1_45C8(this, end(), 1, value); }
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
extern "C" void fn_1_35F78(SceneShadow *self, s32 category, u16 mask)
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

/* Appends the focus ids of src to every camera in mask. */
extern volatile u8 lbl_1_bss_CAD;
extern volatile u8 lbl_1_bss_CAC;
extern volatile u8 lbl_1_bss_CAB;
void fn_1_3603C(M739SHADOW *s, M739SHADOWSLOT *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M739SHADOWSLOT *v = &s->slotA[i];
                M739IT last;
                M739IT l2;
                M739IT first;
                M739IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M739IT *volatile pl;
                M739IT *volatile pf;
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
                M739IT *plast;
                M739IT *pfirst;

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
                t0 = lbl_1_bss_CAB;
                t0b = t0;
                t2 = lbl_1_bss_CAD;
                t2b = t2;
                t1 = lbl_1_bss_CAC;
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
                fn_1_36AE4(v, ve, (M739SHIT *)pf, (M739SHIT *)pl, ptag);
            }
        }
    }
}

/* Per frame (vtable slot): for every camera, gathers the points of its focus list (only while enabled) and its
 * extra points, lets the camera solver fn_1_1C6E4 fit a view looking along dir around them, and writes the result
 * into the shadow camera. */
extern f32 lbl_1_rodata_C64;
extern f32 lbl_1_rodata_C60;
#pragma dont_inline on
void fn_1_361DC(M739SHADOW *s)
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
            M739SHLOOK look;
            M739SHADOWSLOT list;
            M739SHIT last;
            M739SHIT l2;
            M739SHIT first;
            M739SHIT f2;
            M739SHADOWSLOT *lp1;
            M739SHADOWSLOT *lq;
            M739SHBUF *buf;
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
            M739SHIT *volatile pl;
            M739SHIT *volatile pf;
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

                    fn_1_1E334(&list, *e3);
                }
            }
            {
                s32 **pd = &bv->buf;
                s32 **pd2;
                M739SHIT *plast;
                M739SHIT *pfirst;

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
                t0 = lbl_1_bss_CA8;
                t0b = t0;
                t2 = lbl_1_bss_CAA;
                t2b = t2;
                t1 = lbl_1_bss_CA9;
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
                fn_1_365EC(&list, ve, pf, pl, ptag);
            }
            cc = list.num;
            if (cc == 0) {
                if (list.buf != 0) {
                    d1 = list.buf;
                    fn_1_1BACC(d1);
                }
                (void)0; // MATCH HACK
            } else {
                look.pos.x = lbl_1_rodata_C60;
                look.pos.y = lbl_1_rodata_C60;
                look.pos.z = lbl_1_rodata_C60;
                look.target.x = s->dir.x;
                look.target.y = s->dir.y;
                look.target.z = s->dir.z;
                if (lbl_1_rodata_C60 == s->dir.x && lbl_1_rodata_C60 == s->dir.z) {
                    look.up.x = lbl_1_rodata_C60;
                    look.up.y = lbl_1_rodata_C60;
                    look.up.z = lbl_1_rodata_C64;
                } else {
                    look.up.x = lbl_1_rodata_C60;
                    look.up.y = lbl_1_rodata_C64;
                    look.up.z = lbl_1_rodata_C60;
                }
                fov = fn_1_1C6E4(&look, (M739SHADOWCFG *)(&s->cfg), (M739SHADOWSLOT *)&list);
                buf = &((M739SHBUF *)Hu3DShadowBuf)[i];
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
                    fn_1_1BACC(d2);
                }
            }
        }
    }
}
#pragma dont_inline reset

/* Empty virtual slot. */
void fn_1_365B8(s32 unused)
{
}

/* vector<s32> constructor. */
void fn_1_365BC(M739SHADOWSLOT *v)
{
    M739SHADOWSLOT *p = v;

    p->unk0 = 0;
    p->num = 0;
    p->buf = NULL;
}

/* vector<s32>::insert(pos, first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_365EC {
extern "C" char lbl_1_data_1749[];
extern "C" char lbl_1_data_172C[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_365EC(__vector<u32, lbl_1_data_1749> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_172C);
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
namespace __fn_1_36AE4 {
extern "C" char lbl_1_data_1749[];
extern "C" char lbl_1_data_172C[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_36AE4(__vector<u32, lbl_1_data_1749> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_172C);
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
M739SHADOWSLOT *fn_1_36FDC(M739SHADOWSLOT *v, M739SHADOWSLOT *src)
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
        fn_1_37058(v, first, last, tp);
    }
    return v;
}

/* vector<s32>::assign(first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_37058 {
extern "C" char lbl_1_data_1749[];
extern "C" char lbl_1_data_1763[];
extern "C" void fn_1_37058(__vector<u32, lbl_1_data_1749> *self, const u32 *first, const u32 *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_1763);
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

/* Plain score window of the given inner size: the box is 0x10 wider, the size rounds up to 16 (minimum 0x30). */
M739WIN *fn_1_371F4(M739WIN *w, s32 width, s32 height)
{
    u32 w3;
    u32 h3;

    w->vt = lbl_1_data_1780;
    w->box = MgScoreBoxCreate((s16)(width + 0x10), (s16)height);
    w->icons = 0;
    w3 = ((u32)((width + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((width + 0x1F) & ~0xF);
    w->w = w3;
    h3 = ((u32)((height + 0xF) & ~0xF) < 0x30) ? 0x30 : ((height + 0xF) & ~0xF);
    w->h = h3;
    fn_1_37448(w);
    return w;
}

/* Score window with one character icon. */
static u32 M782Box_Clamp(u32 v)
{
    u32 r;

    if (v < 0x30) {
        r = 0x30;
    } else {
        r = v;
    }
    return r;
}
M739WIN *fn_1_372B0(M739WIN *w, s32 width, s32 unused, s32 charNo)
{
    w->vt = lbl_1_data_1780;
    w->box = MgScoreBoxCreateChar(width + 0x2F, 0x30, charNo);
    w->icons = 1;
    w->w = M782Box_Clamp((width + 0x3E) & ~0xF);
    w->h = 0x30;
    fn_1_37448(w);
    return w;
}

/* Score window with n character icons (desc->chars). */
#pragma cplusplus on
namespace std {
namespace __fn_1_37364 {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 0x22 + 5; }
inline u32 clampMin(u32 v) { return v < 0x30 ? 0x30 : v; }
inline u32 frameWidth(u32 v) { return clampMin(v); }
extern "C" M701SCOREBOX *fn_1_37364(M701SCOREBOX *self, s32 n, s32 unused, u8 *charNo, s32 num)
{
    self->vtbl = &lbl_1_data_1780;
    self->box = MgScoreBoxCreateCharMulti(n + iconWidth(num) + 8, 0x30, num, charNo);
    self->rows = num;
    self->w = frameWidth((n + iconWidth(num) + 0x17) & ~0xF);
    self->h = 0x30;
    fn_1_37448((M739WIN *)self);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Default layout: hidden, margins 0x10 / 0x230 / 0x28 / 0x1B8, at the origin. */
extern f32 lbl_1_rodata_CA0;
void fn_1_37448(M739WIN *w)
{
    fn_1_37AD8(w, lbl_1_rodata_CA0);
    fn_1_37934(w, 0x10, 0x230, 0x28, 0x1B8);
    w->x = lbl_1_rodata_CA0;
    w->y = lbl_1_rodata_CA0;
    MgScoreBoxPosSet((s16)w->box, lbl_1_rodata_CA0, lbl_1_rodata_CA0);
}

/* Score window destructor. */
M739WIN *fn_1_374E0(M739WIN *w, s16 del)
{
    if (w != 0) {
        w->vt = lbl_1_data_1780;
        MgScoreBoxKill((s16)w->box);
        if (del > 0) {
            fn_1_1BACC(w);
        }
    }
    return w;
}

f32 fn_1_37544(M739WIN *w)
{
    return w->y;
}

/* Screen x where the text area starts (after the icons). */
#pragma cplusplus on
namespace std {
namespace __fn_1_3754C {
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
extern "C" f32 fn_1_3754C(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Screen x where the text area ends. */
f32 fn_1_37618(M739WIN *w)
{
    return (w->x + (f32)(w->w / 2)) - 8.0f;
}

/* Width of the text area. */
#pragma cplusplus on
namespace std {
namespace __fn_1_37670 {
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
extern "C" s32 fn_1_37670(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Moves the window, clamped to the margins. */
void fn_1_376E0(M739WIN *w, f32 x, f32 y)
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

    if (w->lim[0] < 0) {
        a = x;
    } else {
        a = (f32)w->lim[0];
    }
    minX = a;
    if (w->lim[1] < 0) {
        b = x;
    } else {
        b = (f32)w->lim[1];
    }
    maxX = b;
    if (w->lim[2] < 0) {
        c = y;
    } else {
        c = (f32)w->lim[2];
    }
    minY = c;
    if (w->lim[3] < 0) {
        d = y;
    } else {
        d = (f32)w->lim[3];
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    w->x = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    w->y = ny;
    MgScoreBoxPosSet((s16)w->box, w->x, w->y);
}

/* Margins: left / right / top / bottom screen limits (negative = none). */
void fn_1_37934(M739WIN *w, s32 left, s32 right, s32 top, s32 bottom)
{
    fn_1_3799C(w, left);
    fn_1_379D8(w, right);
    fn_1_37A18(w, top);
    fn_1_37A58(w, bottom);
}

void fn_1_3799C(M739WIN *w, s32 x)
{
    w->lim[0] = (x < 0) ? -1 : x + w->w / 2;
}

void fn_1_379D8(M739WIN *w, s32 x)
{
    w->lim[1] = (x < 0) ? -1 : (x - w->w / 2) + 2;
}

void fn_1_37A18(M739WIN *w, s32 y)
{
    s32 r;

    if (y < 0) {
        r = -1;
    } else {
        r = w->h / 2 - 4;
        r = y + r;
    }
    w->lim[2] = r;
}

void fn_1_37A58(M739WIN *w, s32 y)
{
    w->lim[3] = (y < 0) ? -1 : (y - w->h / 2) + 5;
}

/* Icon colour (the team colour). */
void fn_1_37A98(M739WIN *w, s32 color)
{
    MgScoreBoxCharColorSet((s16)w->box, (s16)*(s32 volatile *)&color);
}

/* Opacity; hidden at 0. */
void fn_1_37AD8(M739WIN *w, f32 level)
{
    MgScoreBoxTPLvlSet((s16)w->box, level);
    MgScoreBoxDispSet((s16)w->box, (u8)(level > lbl_1_rodata_CA0));
}

/* True when the two spheres overlap. */
s32 fn_1_37B4C(M739SPHERE *a, M739SPHERE *b)
{
    Vec d;
    f32 sum;
    f32 rb;
    f32 ra;
    f32 dist;

    PSVECSubtract(&a->pos, &b->pos, &d);
    rb = b->radius;
    ra = a->radius;
    sum = ra + rb;
    dist = PSVECMag(&d);
    return dist < sum;
}

/* Pushes two overlapping spheres apart along their center line. `w` is the share of the push taken by a (b takes 1 - w),
 * `k` scales the overlap. Returns 1 when they overlapped. */
s32 fn_1_37BF4(Vec *a, Vec *b, f32 bias, f32 k)
{
    Vec dir;
    Vec tmp;
    f32 dist;
    f32 sumR;
    f32 w;
    f32 w2;
    f32 rb = ((f32 *)b)[3];
    f32 ra = ((f32 *)a)[3];
    f32 mag;
    Vec *pa;
    Vec *pb;
    Vec *ta;
    Vec *tb;

    sumR = ra + rb;
    PSVECSubtract(b, a, &dir);
    mag = PSVECMag(&dir);
    dist = mag;
    if (dist >= sumR) {
        return 0;
    }
    w = bias;
    w2 = 1.0f - bias;
    if (dist < 0.0000001f) {
        dir.x = 1.0f;
        dir.y = 0.0f;
        dir.z = 0.0f;
        dist = 1.0f;
    }
    PSVECScale(&dir, &dir, k * (sumR - dist) / dist);
    PSVECScale(&dir, &tmp, -w);
    ta = &tmp;
    pa = ta;
    PSVECAdd(pa, a, a);
    PSVECScale(&dir, &tmp, w2);
    tb = &tmp;
    pb = tb;
    PSVECAdd(pb, b, b);
    return 1;
}

/* Time of first contact of two moving spheres (a: a0 -> a1, b: b0 -> b1, unit time); returns 0 when they are
 * not approaching each other (relative speed ~ 0) or never touch, else 1 and the time in *tOut. */
u8 fn_1_37DC4(f32 *tOut, Vec *a0, M739SPHERE *a1, Vec *b0, M739SPHERE *b1)
{
    Vec da;
    Vec db;
    Vec w;
    Vec rel;
    volatile f32 sum;
    f32 disc;
    f32 a;
    f32 b;
    f32 t0;
    f32 t1;
    f32 rb;
    f32 ra;
    f32 sq;
    f32 sq2;
    f32 c;
    f32 bb;

    PSVECSubtract(&a1->pos, a0, &da);
    PSVECSubtract(&b1->pos, b0, &db);
    PSVECSubtract(&da, &db, &rel);
    t0 = PSVECDotProduct(&rel, &rel);
    a = t0;
    if (a > -0.000001f && a < 0.000001f) {
        return 0;
    }
    PSVECSubtract(a0, b0, &w);
    t1 = PSVECDotProduct(&w, &rel);
    b = t1;
    rb = b1->radius;
    ra = a1->radius;
    sum = ra + rb;
    sq = sum * sum;
    sq2 = sq;
    c = PSVECDotProduct(&w, &w);
    bb = b * b;
    disc = bb - a * (c - sq2);
    *tOut = (-b - sqrtf(disc)) / a;
    return 1;
}
