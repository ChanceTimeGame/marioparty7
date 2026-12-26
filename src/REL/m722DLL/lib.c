#include "game/mg/m722dll.h"
#define STD_NEW OpNew
#define STD_DELETE OpDelete
#include "REL/std_views.h"

#pragma mpwc_relax on

#pragma dont_inline reset
Vec *fn_1_2B38C(const Vec *dir, Vec *up)
{
    if (lbl_1_rodata_DA0 == dir->x && lbl_1_rodata_DA0 == dir->z) {
        up->x = lbl_1_rodata_DA0;
        up->y = lbl_1_rodata_DA0;
        up->z = lbl_1_rodata_DA4;
    } else {
        up->x = lbl_1_rodata_DA0;
        up->y = lbl_1_rodata_DA4;
        up->z = lbl_1_rodata_DA0;
    }
    return up;
}

f32 fn_1_2B428(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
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
namespace __fn_1_2B4CC {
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
extern "C" void fn_1_2B4CC(s32 camera, const Vec *direction, const Vec *target, f32 width, f32 depth, f32 fov)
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

void fn_1_2B9E4(M781SHADOW *s)
{
    s->enable = 1;
}

void fn_1_2B9F8(M781SHADOW *s)
{
    s->enable = 0;
}

void fn_1_2BA0C(M781SHADOW *s, u8 lowRes)
{
    s32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

void fn_1_2BA68(M781SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / lbl_1_rodata_DD0, s->camBit);
}

void fn_1_2BAF8(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / lbl_1_rodata_DD0, s->camBit);
}

void fn_1_2BB8C(M781SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

void fn_1_2BBC8(M781SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

extern volatile u8 lbl_1_bss_B2A;
extern volatile u8 lbl_1_bss_B29;
extern volatile u8 lbl_1_bss_B28;
typedef struct M722It_s {
    s32 *p;
    s32 unk;
} M722IT;
void fn_1_2BBFC(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotB[i];
                M722IT last;
                M722IT l2;
                M722IT first;
                M722IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M722IT *volatile pl;
                M722IT *volatile pf;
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
                M722IT *plast;
                M722IT *pfirst;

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
                t0 = lbl_1_bss_B28;
                t0b = t0;
                t2 = lbl_1_bss_B2A;
                t2b = t2;
                t1 = lbl_1_bss_B29;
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
                fn_1_2C774(v, ve, pf, pl, ptag);
            }
        }
    }
}

void fn_1_2BD9C(M781SHADOW *s, s32 val, u16 mask)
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
                VecInsert(v, p, 1, &val);
            }
        }
    }
}

void fn_1_2BE4C(M781SHADOW *s, s32 val, u16 mask)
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
                VecInsert(v, p, 1, &val);
            }
        }
    }
}

void fn_1_2BF04(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_2D164(v, src);
            }
        }
    }
}

#pragma cplusplus on
namespace std {
namespace __fn_1_2BFB0 {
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
extern "C" void fn_1_2BFB0(SceneShadow *self, s32 category, u16 mask)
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

extern volatile u8 lbl_1_bss_B2D;
extern volatile u8 lbl_1_bss_B2C;
extern volatile u8 lbl_1_bss_B2B;
void fn_1_2C074(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];
                M722IT last;
                M722IT l2;
                M722IT first;
                M722IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M722IT *volatile pl;
                M722IT *volatile pf;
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
                M722IT *plast;
                M722IT *pfirst;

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
                t0 = lbl_1_bss_B2B;
                t0b = t0;
                t2 = lbl_1_bss_B2D;
                t2b = t2;
                t1 = lbl_1_bss_B2C;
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
                fn_1_2CC6C(v, ve, pf, pl, ptag);
            }
        }
    }
}

typedef struct M708IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M722INTVEC;

typedef struct M708ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M722SHBUF;

struct M722Look_s;

typedef struct M722Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M722LOOK;

typedef struct M722Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M722VEC;

struct M722Vec_s;

#pragma dont_inline on
void fn_1_2C214(M781SHADOW *s)
{
    s32 i;

    if (s->camBit == 0) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if ((u32)(s->camBit & (1 << i)) != 0) {
            M722INTVEC *a = &s->slotA[i];
            M722INTVEC *bv = &s->slotB[i];
            M722LOOK look;
            M722INTVEC list;
            M722IT last;
            M722IT l2;
            M722IT first;
            M722IT f2;
            s32 cnt;
            M722INTVEC *lp1;
            M722INTVEC *lq;
            M722SHBUF *buf;
            f32 fov;
            s32 *volatile ve;
            s32 *volatile b;
            s32 *volatile e;
            s32 *volatile fp;
            s32 *volatile lp;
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
            M722IT *volatile pl;
            M722IT *volatile pf;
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

                    fn_1_1654C(&list, *e3);
                }
            }
            {
                s32 **pd = &bv->data;
                s32 **pd2;
                s32 **pd3;
                M722IT *plast;
                M722IT *pfirst;

                e1 = *pd + bv->count;
                e2 = e1;
                e = e2;
                pd2 = &bv->data;
                b1 = *pd2;
                b2 = b1;
                b = b2;
                v1 = list.data + list.count;
                v2 = v1;
                ve = v2;
                t0 = lbl_1_bss_B28;
                t0b = t0;
                t2 = lbl_1_bss_B2A;
                t2b = t2;
                t1 = lbl_1_bss_B29;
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
                fn_1_2C774(&list, ve, pf, pl, ptag);
            }
            cc = list.count;
            if (cc == 0) {
                if (list.data != 0) {
                    d1 = list.data;
                    OpDelete(d1);
                }
                (void)0; // MATCH HACK
                continue;
            }
            look.pos.x = lbl_1_rodata_DA0;
            look.pos.y = lbl_1_rodata_DA0;
            look.pos.z = lbl_1_rodata_DA0;
            look.target.x = s->dir.x;
            look.target.y = s->dir.y;
            look.target.z = s->dir.z;
            if (lbl_1_rodata_DA0 == s->dir.x && lbl_1_rodata_DA0 == s->dir.z) {
                look.up.x = lbl_1_rodata_DA0;
                look.up.y = lbl_1_rodata_DA0;
                look.up.z = lbl_1_rodata_DA4;
            } else {
                look.up.x = lbl_1_rodata_DA0;
                look.up.y = lbl_1_rodata_DA4;
                look.up.z = lbl_1_rodata_DA0;
            }
            fov = fn_1_143B4(&look, &s->cfg, (M722VEC *)&list);
            buf = &((M722SHBUF *)Hu3DShadowBuf)[i];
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
                OpDelete(d2);
            }
        }
    }
}
#pragma dont_inline reset

void fn_1_2C5F0(void)
{
}

void fn_1_2C5F4(M781PTR3 *thisP)
{
    M781PTR3 *self = thisP;

    self->a = 0;
    self->b = 0;
    self->c = 0;
}

M781INTVEC *fn_1_2C624(M781INTVEC *thisP, s16 del)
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

void fn_1_2C6B8(M781PTR3 *thisP)
{
    M781PTR3 *self = thisP;

    self->a = 0;
    self->b = 0;
    self->c = 0;
}

M784INTVEC *fn_1_2C6E8(M784INTVEC *thisP, s16 del)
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

#pragma cplusplus on
namespace std {
namespace __fn_1_2C774 {
extern "C" char lbl_1_data_14A1[];
extern "C" char lbl_1_data_1484[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_2C774(__vector<u32, lbl_1_data_14A1> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_1484);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_2CC6C {
extern "C" char lbl_1_data_14A1[];
extern "C" char lbl_1_data_1484[];
typedef __convert_iterator<u32, s32 *> __source;
extern "C" void fn_1_2CC6C(__vector<u32, lbl_1_data_14A1> *self, u32 *position, __source first, __source last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count == 0) {
        return;
    }
    u32 limit = self->max_size();
    if (count > limit || self->size_ > limit - count) {
        __msl_error(lbl_1_data_1484);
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

M781INTVEC *fn_1_2D164(M781INTVEC *v, M781INTVEC *src)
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
        fn_1_2D1E0(v, first, last, tp);
    }
    return v;
}

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2D1E0 {
extern "C" char lbl_1_data_14A1[];
extern "C" char lbl_1_data_14BB[];
extern "C" void fn_1_2D1E0(__vector<u32, lbl_1_data_14A1> *self, const u32 *first, const u32 *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_14BB);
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

#pragma dont_inline reset
s32 fn_1_2D37C(M783SPHERE2 *a, M783SPHERE2 *b)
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

s32 fn_1_2D424(M783SPHERE2 *a, M783SPHERE2 *b, f32 w, f32 k)
{
    Vec d;
    Vec t;
    f32 dist;
    f32 sum;
    f32 wa;
    f32 wb;
    f32 rb;
    f32 ra;
    f32 mag;
    Vec *p;
    Vec *q;
    Vec *tp;
    Vec *tq;

    rb = b->radius;
    ra = a->radius;
    sum = ra + rb;
    PSVECSubtract(&b->pos, &a->pos, &d);
    mag = PSVECMag(&d);
    dist = mag;
    if (dist >= sum) {
        return 0;
    }
    wa = w;
    wb = lbl_1_rodata_E18 - w;
    if (dist < lbl_1_rodata_E1C) {
        d.x = lbl_1_rodata_E18;
        d.y = lbl_1_rodata_E20;
        d.z = lbl_1_rodata_E20;
        dist = lbl_1_rodata_E18;
    }
    PSVECScale(&d, &d, k * (sum - dist) / dist);
    PSVECScale(&d, &t, -wa);
    tp = &t;
    p = tp;
    PSVECAdd(p, &a->pos, &a->pos);
    PSVECScale(&d, &t, wb);
    tq = &t;
    q = tq;
    PSVECAdd(q, &b->pos, &b->pos);
    return 1;
}

s32 fn_1_2D5F4(f32 *tOut, Vec *a0, M783SPHERE2 *a1, Vec *b0, M783SPHERE2 *b1)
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
    if (a > lbl_1_rodata_E24 && a < lbl_1_rodata_E28) {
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

#pragma cplusplus on
namespace std {
namespace __fn_1_2B738 {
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
extern "C" void fn_1_1D32C(SceneShadow *self, s32 category);
extern "C" void *lbl_1_data_1474[];
extern "C" const s32 lbl_1_data_1470;
extern "C" void fn_1_15444(CameraPerspective *self);
extern "C" void *fn_1_2C6B8(CategoryList *self);
extern "C" void *fn_1_2C624(CategoryList *self, s16 mode);
extern "C" void *fn_1_2C5F4(CategoryList *self);
extern "C" void *fn_1_147A8(CategoryList *self, s16 mode);
extern "C" void __construct_array(void *array, void *(*ctor)(CategoryList *), void *(*dtor)(CategoryList *, s16), u32 size, u32 count);
extern "C" void PSVECNormalize(const Vec *in, Vec *out);
extern "C" void Hu3DShadowMultiCreate(f32 fov, f32 nnear, f32 ffar, s16 camera);
extern "C" void Hu3DShadowMultiSizeSet(u16 size, s16 camera);
extern "C" void Hu3DShadowMultiTPLvlSet(f32 level, s16 camera);
extern "C" SceneShadow *fn_1_2B738(SceneShadow *self, s32 mask, const Vec *direction, f32 fov)
{
    fn_1_1D32C(self, 1001);
    self->vtable = lbl_1_data_1474;
    fn_1_15444(&self->perspective);
    self->cameraMask = (u16)mask;
    self->collectCategories = true;
    __construct_array(self->categories, fn_1_2C6B8, fn_1_2C624, sizeof(CategoryList), 16);
    __construct_array(self->spheres, fn_1_2C5F4, fn_1_147A8, sizeof(CategoryList), 16);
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
            self->categories[index].push_back(lbl_1_data_1470);
        }
        self->spheres[index].clear();
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

u8 *fn_1_2B950(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_1474;
        __destroy_arr(thisP + 0x104, fn_1_147A8, 0xC, 0x10);
        __destroy_arr(thisP + 0x44, fn_1_2C624, 0xC, 0x10);
        fn_1_1D408(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
