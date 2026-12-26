#include "game/m741/m741dll.h"
/* Mangled names of operator new and the shadow constructor (see main.c). */
#define OpNew __nw__FUl
#define fn_1_254EC __ct__11M741ShadowVFUsPstructf
#define STD_NEW OpNew
#define STD_DELETE OpDelete
#include "REL/std_views.h"
void * fn_1_1B13C(void *obj, s16 del);

/* Callees in main.c. */
extern void *fn_1_1B060(M741OBJ *obj, s32 type);
extern void fn_1_129E4(M741VPORT *v);
extern M741INTVEC *fn_1_21D8(M741INTVEC *thisP, s16 del);
extern void *OpNew(u32 size);
extern s16 MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo);
extern void VecInsert(M741INTVEC *vec, s32 *pos, s32 n, s32 *val);

typedef struct M741Tag_s {
    u8 b;
} M741TAG;

/* Range iterator object (pointer first, 8 bytes copied by value). */
typedef struct M741It_s {
    s32 *p;
    s32 unk;
} M741IT;

/* Prototypes, in address order. */
Vec *fn_1_25140(const Vec *dir, Vec *up);
f32 fn_1_251DC(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
void fn_1_25280(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
M741SHADOW *fn_1_254EC(M741SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg);
M741SHADOW *fn_1_25704(M741SHADOW *s, s16 del);
void fn_1_25798(M741SHADOW *s);
void fn_1_257AC(M741SHADOW *s);
void fn_1_257C0(M741SHADOW *s, u8 lowRes);
void fn_1_2581C(M741SHADOW *s, u8 *rgba);
void fn_1_258AC(M741SHADOW *s, u8 r, u8 g, u8 b, u8 a);
void fn_1_25940(M741SHADOW *s, f32 tpLvl);
void fn_1_2597C(M741SHADOW *s, Vec *dir);
void fn_1_259B0(M741SHADOW *s, M741INTVEC *src, u16 mask);
void fn_1_25B50(M741SHADOW *s, s32 val, u16 mask);
void fn_1_25C00(M741SHADOW *s, s32 val, u16 mask);
void fn_1_25CB8(M741SHADOW *s, M741INTVEC *src, u16 mask);
void fn_1_25D64(M741SHADOW *s, s32 val, u16 mask);
void fn_1_25E28(M741SHADOW *s, M741INTVEC *src, u16 mask);
void fn_1_25FC8(M741SHADOW *s);
extern void fn_1_14228(M741INTVEC *vec, s32 id);
extern f32 fn_1_11A74(M741LOOK *look, void *b, M741VEC *list);
void fn_1_263A4(s32 unused);
void fn_1_263A8(M741INTVEC *thisP);
M741INTVEC *fn_1_263D8(M741INTVEC *thisP, s16 del);
void fn_1_2646C(M741INTVEC *thisP);
M741INTVEC *fn_1_2649C(M741INTVEC *thisP, s16 del);
void fn_1_26528(M741INTVEC *v, s32 *pos, M741IT *first, M741IT *last, u8 *tag);
void fn_1_26A20(M741INTVEC *v, s32 *pos, M741IT *first, M741IT *last, u8 *tag);
M741INTVEC *fn_1_26F18(M741INTVEC *v, M741INTVEC *src);
void fn_1_26F94(M741INTVEC *v, s32 *volatile first, s32 *volatile last, u8 *tag);
M741SCOREBOX *fn_1_27130(M741SCOREBOX *thisP, s32 w, s32 h);
M741SCOREBOX *fn_1_271EC(M741SCOREBOX *thisP, s32 n, s32 unused, s32 charNo);
M741SCOREBOX *fn_1_272A0(M741SCOREBOX *thisP, s32 w, s32 unused, u8 *volatile chars, s32 n);
void fn_1_27384(M741SCOREBOX *thisP);
M741SCOREBOX *fn_1_2741C(M741SCOREBOX *thisP, s16 del);
f32 fn_1_27480(M741SCOREBOX *thisP);
f32 fn_1_27488(M741SCOREBOX *thisP);
f32 fn_1_27554(M741SCOREBOX *thisP);
s32 fn_1_275AC(M741SCOREBOX *thisP);
void fn_1_2761C(M741SCOREBOX *thisP, f32 x, f32 y);
void fn_1_27870(M741SCOREBOX *thisP, s32 a, s32 b, s32 c, s32 d);
void fn_1_278D8(M741SCOREBOX *thisP, s32 x);
void fn_1_27914(M741SCOREBOX *thisP, s32 x);
void fn_1_27954(M741SCOREBOX *thisP, s32 x);
void fn_1_27994(M741SCOREBOX *thisP, s32 x);
void fn_1_279D4(M741SCOREBOX *thisP, s32 color);
void fn_1_27A14(M741SCOREBOX *thisP, f32 level);

Vec *fn_1_25140(const Vec *dir, Vec *up)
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

f32 fn_1_251DC(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_25280 {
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
extern "C" void fn_1_25280(s32 camera, const Vec *direction, const Vec *target, f32 width, f32 depth, f32 fov)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_254EC {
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
extern "C" void fn_1_1B060(SceneShadow *self, s32 category);
extern "C" void *lbl_1_data_1234[];
extern "C" const s32 lbl_1_data_1230;
extern "C" void fn_1_129E4(CameraPerspective *self);
extern "C" void *fn_1_2646C(CategoryList *self);
extern "C" void *fn_1_263D8(CategoryList *self, s16 mode);
extern "C" void *fn_1_263A8(CategoryList *self);
extern "C" void *fn_1_21D8(CategoryList *self, s16 mode);
extern "C" void __construct_array(void *array, void *(*ctor)(CategoryList *), void *(*dtor)(CategoryList *, s16), u32 size, u32 count);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
extern "C" SceneShadow *fn_1_254EC(SceneShadow *self, s32 mask, const Vec *direction, f32 fov)
{
    fn_1_1B060(self, 1001);
    self->vtable = lbl_1_data_1234;
    fn_1_129E4(&self->perspective);
    self->cameraMask = (u16)mask;
    self->collectCategories = true;
    __construct_array(self->categories, fn_1_2646C, fn_1_263D8, sizeof(CategoryList), 16);
    __construct_array(self->spheres, fn_1_263A8, fn_1_21D8, sizeof(CategoryList), 16);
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
            self->categories[index].push_back(lbl_1_data_1230);
        }
        self->spheres[index].clear();
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Shadow wrapper destructor. */
M741SHADOW *fn_1_25704(M741SHADOW *s, s16 del)
{
    if (s != 0) {
        s->obj.vtbl = (void **)lbl_1_data_1234;
        __destroy_arr(s->slotB, fn_1_21D8, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_263D8, 0xC, 0x10);
        fn_1_1B13C(&s->obj, 0);
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

void fn_1_25798(M741SHADOW *s)
{
    s->enable = 1;
}

void fn_1_257AC(M741SHADOW *s)
{
    s->enable = 0;
}

void fn_1_257C0(M741SHADOW *s, u8 lowRes)
{
    u32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

void fn_1_2581C(M741SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / 255.0, s->camBit);
}

void fn_1_258AC(M741SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / 255.0, s->camBit);
}

void fn_1_25940(M741SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

void fn_1_2597C(M741SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}


/* Appends the range [src.begin, src.end) to the slotB array of every camera in mask. */
void fn_1_259B0(M741SHADOW *s, M741INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M741INTVEC *v = &s->slotB[i];
                M741IT s1;
                M741IT s1c;
                M741IT s2;
                M741IT s2c;
                s32 *volatile ta;
                s32 *volatile tb;
                s32 *volatile tc;
                s32 *volatile td;
                s32 *volatile te;
                s32 *volatile tf;
                u8 *volatile pt;
                M741IT *volatile pb;
                M741IT *volatile pa;
                volatile M741TAG g0a;
                volatile M741TAG g0b;
                volatile M741TAG g2a;
                volatile M741TAG g2b;
                volatile M741TAG g1a;
                volatile M741TAG g1b;
                u8 tag1;
                u8 tag2;
                s32 **pd;
                s32 **pd2;
                s32 **pd3;
                s32 *ve;
                s32 *b;
                s32 *e;
                s32 *bb;
                s32 *ee;
                M741IT *ps1;
                M741IT *ps2;

                pd = &src->data;
                ta = *pd + src->count;
                tb = ta;
                e = tb;
                pd2 = &src->data;
                tc = *pd2;
                td = tc;
                b = td;
                pd3 = &v->data;
                te = *pd3 + v->count;
                tf = te;
                ve = tf;
                g0a = *(M741TAG *)&lbl_1_bss_AF0;
                g0b = g0a;
                g2a = *(M741TAG *)&lbl_1_bss_AF2;
                g2b = g2a;
                g1a = *(M741TAG *)&lbl_1_bss_AF1;
                g1b = g1a;
                ee = e;
                bb = b;
                tag2 = tag1;
                pt = &tag2;
                s1.p = ee;
                ps1 = &s1;
                s1c = *ps1;
                pb = &s1c;
                s2.p = bb;
                ps2 = &s2;
                s2c = *ps2;
                pa = &s2c;
                fn_1_26528(v, ve, pa, pb, pt);
            }
        }
    }
}

void fn_1_25B50(M741SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M741INTVEC *v = &s->slotB[i];
                s32 **pd;
                s32 *p;

                pd = &v->data;
                p = *pd + v->count;
                VecInsert(v, p, 1, &val);
            }
        }
    }
}

void fn_1_25C00(M741SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M741INTVEC *v = &s->slotA[i];
                s32 **pd;
                s32 *p;

                v->count = 0;
                pd = &v->data;
                p = *pd + v->count;
                VecInsert(v, p, 1, &val);
            }
        }
    }
}

/* Replaces the slotA array of every camera in mask by a copy of src. */
void fn_1_25CB8(M741SHADOW *s, M741INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M741INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_26F18(v, src);
            }
        }
    }
}

#pragma cplusplus on
namespace std {
namespace __fn_1_25D64 {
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
extern "C" void fn_1_25D64(SceneShadow *self, s32 category, u16 mask)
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

/* Appends the range [src.begin, src.end) to the slotA array of every camera in mask (uses fn_1_26A20). */
void fn_1_25E28(M741SHADOW *s, M741INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M741INTVEC *v = &s->slotA[i];
                M741IT s1;
                M741IT s1c;
                M741IT s2;
                M741IT s2c;
                s32 *volatile ta;
                s32 *volatile tb;
                s32 *volatile tc;
                s32 *volatile td;
                s32 *volatile te;
                s32 *volatile tf;
                u8 *volatile pt;
                M741IT *volatile pb;
                M741IT *volatile pa;
                volatile M741TAG g0a;
                volatile M741TAG g0b;
                volatile M741TAG g2a;
                volatile M741TAG g2b;
                volatile M741TAG g1a;
                volatile M741TAG g1b;
                u8 tag1;
                u8 tag2;
                s32 **pd;
                s32 **pd2;
                s32 **pd3;
                s32 *ve;
                s32 *b;
                s32 *e;
                s32 *bb;
                s32 *ee;
                M741IT *ps1;
                M741IT *ps2;

                pd = &src->data;
                ta = *pd + src->count;
                tb = ta;
                e = tb;
                pd2 = &src->data;
                tc = *pd2;
                td = tc;
                b = td;
                pd3 = &v->data;
                te = *pd3 + v->count;
                tf = te;
                ve = tf;
                g0a = *(M741TAG *)&lbl_1_bss_AF3;
                g0b = g0a;
                g2a = *(M741TAG *)lbl_1_bss_AF5;
                g2b = g2a;
                g1a = *(M741TAG *)&lbl_1_bss_AF4;
                g1b = g1a;
                ee = e;
                bb = b;
                tag2 = tag1;
                pt = &tag2;
                s1.p = ee;
                ps1 = &s1;
                s1c = *ps1;
                pb = &s1c;
                s2.p = bb;
                ps2 = &s2;
                s2c = *ps2;
                pa = &s2c;
                fn_1_26A20(v, ve, pa, pb, pt);
            }
        }
    }
}

/* Per frame: for every camera bit, gathers the flagB focus nodes of slotA and the slotB entries into one list,
 * lets fn_1_11A74 solve the light position, and writes the result into the shadow camera (the solver's return
 * goes to the far plane, +0x14). Then empties slotB (clear) and frees the gathered list. */
void fn_1_25FC8(M741SHADOW *s)
{
    M741LOOK look;
    M741INTVEC list;
    M741IT s1;
    M741IT s1c;
    M741IT s2;
    M741IT s2c;
    s32 *volatile ve;
    s32 *volatile bg;
    s32 *volatile e;
    s32 *volatile bb;
    s32 *volatile ee;
    s32 *volatile dd1;
    s32 *volatile dd2;
    volatile s32 tcnt;
    s32 *volatile ep;
    s32 *volatile ta;
    s32 *volatile tb;
    s32 *volatile tc;
    s32 *volatile td;
    s32 *volatile te;
    s32 *volatile tf;
    u8 *volatile pt;
    M741IT *volatile pb;
    M741IT *volatile pa;
    volatile u32 tn;
    volatile M741TAG g0a;
    volatile M741TAG g0b;
    volatile M741TAG g2a;
    volatile M741TAG g2b;
    volatile M741TAG g1a;
    volatile M741TAG g1b;
    u8 tag1;
    u8 tag2;
    s32 i;

    if (s->camBit == 0) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if ((u32)(s->camBit & (1 << i)) != 0) {
            M741INTVEC *a = &s->slotA[i];
            M741INTVEC *b = &s->slotB[i];
            s32 cnt;
            M741INTVEC *thisP;
            M741INTVEC *self;
            HU3D_SHADOW *buf;
            f32 far;

            thisP = &list;
            self = thisP;
            self->unk0 = 0;
            self->count = 0;
            self->data = 0;
            if (s->enable) {
                s32 j;
                s32 **pdj;
                s32 *ev;

                tcnt = a->count;
                cnt = tcnt;
                for (j = 0; j < cnt; j++) {
                    pdj = &a->data;
                    ep = *pdj + j;
                    ev = ep;
                    fn_1_14228(&list, *ev);
                }
            }
            {
                s32 **pd;
                s32 **pd2;
                M741IT *ps1;
                M741IT *ps2;

                pd = &b->data;
                ta = *pd + b->count;
                tb = ta;
                e = tb;
                pd2 = &b->data;
                tc = *pd2;
                td = tc;
                bg = td;
                te = list.data + list.count;
                tf = te;
                ve = tf;
                g0a = *(M741TAG *)&lbl_1_bss_AF0;
                g0b = g0a;
                g2a = *(M741TAG *)&lbl_1_bss_AF2;
                g2b = g2a;
                g1a = *(M741TAG *)&lbl_1_bss_AF1;
                g1b = g1a;
                ee = e;
                bb = bg;
                tag2 = tag1;
                pt = &tag2;
                s1.p = ee;
                ps1 = &s1;
                s1c = *ps1;
                pb = &s1c;
                s2.p = bb;
                ps2 = &s2;
                s2c = *ps2;
                pa = &s2c;
                fn_1_26528(&list, ve, pa, pb, pt);
            }
            tn = list.count;
            if (tn == 0) {
                if (list.data != 0) {
                    dd1 = list.data;
                    OpDelete((void *)dd1);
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
                far = fn_1_11A74(&look, &s->cfg, (M741VEC *)&list);
                buf = &Hu3DShadowBuf[i];
                buf->far = far;
                buf->camPos.x = look.pos.x;
                buf->camPos.y = look.pos.y;
                buf->camPos.z = look.pos.z;
                buf->camTarget.x = look.target.x;
                buf->camTarget.y = look.target.y;
                buf->camTarget.z = look.target.z;
                buf->camUp.x = look.up.x;
                buf->camUp.y = look.up.y;
                buf->camUp.z = look.up.z;
                b->count = 0;
                if (list.data != 0) {
                    dd2 = list.data;
                    OpDelete((void *)dd2);
                }
            }
        }
    }
}

void fn_1_263A4(s32 unused)
{
}

void fn_1_263A8(M741INTVEC *thisP)
{
    M741INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

M741INTVEC *fn_1_263D8(M741INTVEC *thisP, s16 del)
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

void fn_1_2646C(M741INTVEC *thisP)
{
    M741INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

M741INTVEC *fn_1_2649C(M741INTVEC *thisP, s16 del)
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

/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_26528 {
extern "C" char lbl_1_data_1261[];
extern "C" char lbl_1_data_1244[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_26528(__vector<u32, lbl_1_data_1261> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_1244);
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

/* Clone of fn_1_26528. */
#pragma cplusplus on
namespace std {
namespace __fn_1_26A20 {
extern "C" char lbl_1_data_1261[];
extern "C" char lbl_1_data_1244[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_26A20(__vector<u32, lbl_1_data_1261> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_1244);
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
M741INTVEC *fn_1_26F18(M741INTVEC *v, M741INTVEC *src)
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
        fn_1_26F94(v, first, last, tp);
    }
    return v;
}

/* vector<s32>::assign(first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_26F94 {
extern "C" char lbl_1_data_1261[];
extern "C" char lbl_1_data_127B[];
extern "C" void fn_1_26F94(__vector<u32, lbl_1_data_1261> *self, const u32 *first, const u32 *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_127B);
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

/* Score box ctor: the box is 0x10 wider than asked; size is rounded up to 16 with a 0x30 minimum. */
M741SCOREBOX *fn_1_27130(M741SCOREBOX *thisP, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    thisP->vtbl = lbl_1_data_1298;
    thisP->box = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    thisP->f8 = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    thisP->w = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    thisP->h = h3;
    fn_1_27384(thisP);
    return thisP;
}

#pragma dont_inline off
static u32 M741Box_Clamp(u32 v)
{
    u32 r;

    if (v < 0x30) {
        r = 0x30;
    } else {
        r = v;
    }
    return r;
}

/* Score box ctor with one character face. */
M741SCOREBOX *fn_1_271EC(M741SCOREBOX *thisP, s32 n, s32 unused, s32 charNo)
{
    thisP->vtbl = lbl_1_data_1298;
    thisP->box = MgScoreBoxCreateChar(n + 0x2F, 0x30, charNo);
    thisP->f8 = 1;
    thisP->w = M741Box_Clamp((n + 0x3E) & ~0xF);
    thisP->h = 0x30;
    fn_1_27384(thisP);
    return thisP;
}

/* Score box ctor with several character faces (n faces of 0x22 pixels plus a 5 pixel margin). */
#pragma cplusplus on
namespace std {
namespace __fn_1_272A0 {
inline s32 faceWidth(s32 count) { return count <= 0 ? 0 : count * 0x22 + 5; }
inline u32 clampMin(u32 v) { return v < 0x30 ? 0x30 : v; }
inline u32 frameWidth(u32 v) { return clampMin(v); }
extern "C" M741SCOREBOX *fn_1_272A0(M741SCOREBOX *box, s32 w, s32 unused, u8 *volatile chars, s32 n)
{
    box->vtbl = lbl_1_data_1298;
    box->box = MgScoreBoxCreateCharMulti(w + faceWidth(n) + 8, 0x30, n, chars);
    box->f8 = n;
    box->w = frameWidth((w + faceWidth(n) + 0x17) & ~0xF);
    box->h = 0x30;
    fn_1_27384(box);
    return box;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Reset to the default layout: hidden, margins 0x10/0x230/0x28/0x1B8, at the origin. */
void fn_1_27384(M741SCOREBOX *thisP)
{
    fn_1_27A14(thisP, lbl_1_rodata_A80);
    fn_1_27870(thisP, 0x10, 0x230, 0x28, 0x1B8);
    thisP->x = lbl_1_rodata_A80;
    thisP->y = lbl_1_rodata_A80;
    MgScoreBoxPosSet((s16)thisP->box, lbl_1_rodata_A80, lbl_1_rodata_A80);
}

/* Score box dtor. */
M741SCOREBOX *fn_1_2741C(M741SCOREBOX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1298;
        MgScoreBoxKill((s16)thisP->box);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

f32 fn_1_27480(M741SCOREBOX *thisP)
{
    return thisP->y;
}

/* Y of the first row: box y minus half the height plus the header/row offset. */
#pragma cplusplus on
namespace std {
namespace __fn_1_27488 {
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
extern "C" f32 fn_1_27488(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Right end of the content: box x plus half the width minus 8. */
f32 fn_1_27554(M741SCOREBOX *thisP)
{
    return thisP->x + (thisP->w / 2) - 8.0f;
}

/* Content width: the box width minus the face column (or a 16 pixel margin without faces). */
#pragma cplusplus on
namespace std {
namespace __fn_1_275AC {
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
extern "C" s32 fn_1_275AC(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Move the box, clamped to the margins. */
void fn_1_2761C(M741SCOREBOX *thisP, f32 x, f32 y)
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

/* Margins: left/right/top/bottom screen limits for the box centre. */
void fn_1_27870(M741SCOREBOX *thisP, s32 a, s32 b, s32 c, s32 d)
{
    fn_1_278D8(thisP, *(s32 volatile *)&a);
    fn_1_27914(thisP, *(s32 volatile *)&b);
    fn_1_27954(thisP, *(s32 volatile *)&c);
    fn_1_27994(thisP, *(s32 volatile *)&d);
}

void fn_1_278D8(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = x + thisP->w / 2;
    }
    thisP->lim[0] = r;
}

void fn_1_27914(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - thisP->w / 2) + 2;
    }
    thisP->lim[1] = r;
}

void fn_1_27954(M741SCOREBOX *thisP, s32 x)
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

void fn_1_27994(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - thisP->h / 2) + 5;
    }
    thisP->lim[3] = r;
}

void fn_1_279D4(M741SCOREBOX *thisP, s32 color)
{
    MgScoreBoxCharColorSet((s16)thisP->box, (s16)*(s32 volatile *)&color);
}

void fn_1_27A14(M741SCOREBOX *thisP, f32 level)
{
    MgScoreBoxTPLvlSet((s16)thisP->box, level);
    MgScoreBoxDispSet((s16)thisP->box, (u8)(level > lbl_1_rodata_A80));
}
