#include "game/m779/m779dll.h"
#define STD_NEW fn_1_1396C
#define STD_DELETE fn_1_13A6C
#include "REL/std_views.h"

/* fn_1_23E78 <- m781DLL:fn_1_23B68 (100%) */
/* Picks an up vector that is not parallel to dir. */
Vec *fn_1_23E78(const Vec *dir, Vec *up)
{
    if (lbl_1_rodata_B80 == dir->x && lbl_1_rodata_B80 == dir->z) {
        up->x = lbl_1_rodata_B80;
        up->y = lbl_1_rodata_B80;
        up->z = lbl_1_rodata_B84;
    } else {
        up->x = lbl_1_rodata_B80;
        up->y = lbl_1_rodata_B84;
        up->z = lbl_1_rodata_B80;
    }
    return up;
}

/* fn_1_23F14 <- m781DLL:fn_1_23C04 (100%) */
/* Distance along dir needed so a view of the given half extent subtends fov; writes the offset to out. */
f32 fn_1_23F14(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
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

/* fn_1_23FB8 <- m781DLL:fn_1_23CA8 (92%) */
/* Builds a shadow camera looking at target from along dir. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_23FB8 {
inline Vec &VSub(Vec *a, Vec *b, Vec *out)
{
    PSVECSubtract(a, b, out);
    return *out;
}

inline Vec *UpVec(const Vec &dir, Vec *up)
{
    if (lbl_1_rodata_B80 == dir.x && lbl_1_rodata_B80 == dir.z) {
        up->x = lbl_1_rodata_B80;
        up->y = lbl_1_rodata_B80;
        up->z = lbl_1_rodata_B84;
    } else {
        up->x = lbl_1_rodata_B80;
        up->y = lbl_1_rodata_B84;
        up->z = lbl_1_rodata_B80;
    }
    return up;
}

inline f32 EyeOffset(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
{
    f32 dist = extent / tan(fov);

    PSVECScale(dir, out, dist);
    VSub(target, out, out);
    return dist;
}

extern "C" void fn_1_23FB8(s32 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg)
{
    Vec pos;
    Vec n;
    Vec up;
    f32 fov;
    f32 dist;
    f32 near;
    f32 far;

    fov = lbl_1_rodata_B88 * (fovDeg * lbl_1_rodata_B90) / lbl_1_rodata_B98;
    extent *= lbl_1_rodata_B90;
    range *= lbl_1_rodata_B90;
    PSVECNormalize(dir, &n);
    UpVec(*dir, &up);
    dist = EyeOffset(&pos, &n, target, extent, fov);
    near = dist - range;
    far = dist + range;
    Hu3DShadowMultiCreate(fovDeg, near, far, camBit);
    Hu3DShadowMultiPosSet(&pos, &up, target, camBit);
    Hu3DShadowMultiSizeSet(0x1E0, camBit);
    Hu3DShadowMultiTPLvlSet(lbl_1_rodata_BA0, camBit);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_24224 <- m741DLL:fn_1_254EC (95%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __m781shadow {
extern "C" char lbl_1_data_8D1[];

/* vector<s32>: clear() only resets the size (no destructors). */
struct IntVec : __vector<s32, lbl_1_data_8D1> {
    void clear() { size_ = 0; }
};

/* M741SHADOW / M781SHADOW with the per-camera vectors as classes. */
struct Shadow {
    /* 0x000 */ M741OBJ obj;
    /* 0x010 */ M741VPORT cfg;
    /* 0x034 */ u16 camBit;
    /* 0x036 */ u8 enable : 1;
    /* 0x036 */ u8 flags : 7;
    /* 0x038 */ Vec dir;
    /* 0x044 */ IntVec slotA[16];
    /* 0x104 */ IntVec slotB[16];
};

/* Shadow ctor: one shadow per camera in camBit, every slotA vector starts with the default entry. */
extern "C" Shadow *fn_1_24224(Shadow *s, s32 camBit, Vec *dir, f32 fovDeg)
{
    M741VPORT *cfg;
    s32 i;

    fn_1_1C718((struct M784Obj_s *)&s->obj, 0x3E9);
    s->obj.vtbl = (void **)lbl_1_data_8A4;
    fn_1_155F4((struct M784Vport_s *)&s->cfg);
    s->camBit = camBit;
    s->enable = 1;
    __construct_array(s->slotA, fn_1_251A4, fn_1_25110, 0xC, 0x10);
    __construct_array(s->slotB, fn_1_250E0, fn_1_7844, 0xC, 0x10);
    cfg = &s->cfg;
    cfg->mLeft = cfg->mRight = cfg->mTop = cfg->mBottom = lbl_1_rodata_BA4;
    cfg->fov = lbl_1_rodata_B88 * fovDeg / lbl_1_rodata_B98;
    PSVECNormalize(dir, &s->dir);
    Hu3DShadowMultiCreate(lbl_1_rodata_B98 * (cfg->fov / lbl_1_rodata_B88), lbl_1_rodata_BA8, lbl_1_rodata_B84, camBit);
    Hu3DShadowMultiSizeSet(0x1E0, camBit);
    Hu3DShadowMultiTPLvlSet(lbl_1_rodata_BA0, camBit);
    for (i = 0; i < 16; i++) {
        s->slotA[i].clear();
        if ((u32)((u16)camBit & (1 << i)) != 0) {
            VecInsert((M784INTVEC *)&s->slotA[i], s->slotA[i].end(), 1, (s32 *)lbl_1_data_8A0);
        }
        s->slotB[i].clear();
    }
    return s;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_2443C <- m781DLL:fn_1_2412C (100%) */
/* Shadow wrapper destructor. */
M781SHADOW *fn_1_2443C(M781SHADOW *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = (void **)lbl_1_data_8A4;
        __destroy_arr(s->slotB, fn_1_7844, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_25110, 0xC, 0x10);
        fn_1_1C7F4(&s->base, 0);
        if (del > 0) {
            fn_1_13A6C(s);
        }
    }
    return s;
}

/* fn_1_244D0 <- m781DLL:fn_1_241C0 (100%) */
void fn_1_244D0(M781SHADOW *s)
{
    s->enable = 1;
}

/* fn_1_244E4 <- m781DLL:fn_1_241D4 (100%) */
void fn_1_244E4(M781SHADOW *s)
{
    s->enable = 0;
}

/* fn_1_244F8 <- m781DLL:fn_1_241E8 (97%) */
/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */
void fn_1_244F8(M781SHADOW *s, u8 lowRes)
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
void fn_1_24554(M781SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / lbl_1_rodata_BB0, s->camBit);
}

/* fn_1_245E4 <- m781DLL:fn_1_242D4 (100%) */
void fn_1_245E4(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / lbl_1_rodata_BB0, s->camBit);
}

/* fn_1_24678 <- m781DLL:fn_1_24368 (100%) */
void fn_1_24678(M781SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

/* fn_1_246B4 <- m781DLL:fn_1_243A4 (100%) */
void fn_1_246B4(M781SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

/* fn_1_246E8 <- m781DLL:fn_1_243D8 (53%) */
/* Appends the range [src.begin, src.end) to the slotB array of every camera in mask. */
extern volatile u8 lbl_1_bss_ECA;
extern volatile u8 lbl_1_bss_EC9;
extern volatile u8 lbl_1_bss_EC8;
typedef struct M779It_s {
    s32 *p;
    s32 unk;
} M779IT;
void fn_1_246E8(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotB[i];
                M779IT last;
                M779IT l2;
                M779IT first;
                M779IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M779IT *volatile pl;
                M779IT *volatile pf;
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
                M779IT *plast;
                M779IT *pfirst;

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
                t0 = lbl_1_bss_EC8;
                t0b = t0;
                t2 = lbl_1_bss_ECA;
                t2b = t2;
                t1 = lbl_1_bss_EC9;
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
                fn_1_25260(v, ve, pf, pl, ptag);
            }
        }
    }
}

/* fn_1_24888 <- m781DLL:fn_1_24578 (100%) */
void fn_1_24888(M781SHADOW *s, s32 val, u16 mask)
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
void fn_1_24938(M781SHADOW *s, s32 val, u16 mask)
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
void fn_1_249F0(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_25C50((INTVEC *)v, (INTVEC *)src);
            }
        }
    }
}

/* fn_1_24A9C <- m781DLL:fn_1_2478C (96%) */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __m781shadow {
/* Appends val to the slotA vector of every camera in mask. */
extern "C" void fn_1_24A9C(Shadow *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                VecInsert((M784INTVEC *)&s->slotA[i], s->slotA[i].end(), 1, &val);
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_24B60 <- m781DLL:fn_1_24850 (53%) */
/* Appends the range [src.begin, src.end) to the slotA array of every camera in mask. */
extern volatile u8 lbl_1_bss_ECD;
extern volatile u8 lbl_1_bss_ECC;
extern volatile u8 lbl_1_bss_ECB;
void fn_1_24B60(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];
                M779IT last;
                M779IT l2;
                M779IT first;
                M779IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M779IT *volatile pl;
                M779IT *volatile pf;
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
                M779IT *plast;
                M779IT *pfirst;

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
                t0 = lbl_1_bss_ECB;
                t0b = t0;
                t2 = lbl_1_bss_ECD;
                t2b = t2;
                t1 = lbl_1_bss_ECC;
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
                fn_1_25758(v, ve, pf, pl, ptag);
            }
        }
    }
}

/* fn_1_24D00 <- m781DLL:fn_1_249F0 (67%) */
/* Per frame: for every camera bit, gathers the flagB focus nodes of slotA and the slotB entries into one list,
 * lets fn_1_14684 solve the light position, and writes the result into the shadow camera. */
typedef struct M708IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M779INTVEC;

typedef struct M708ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M779SHBUF;

struct M779Look_s;

typedef struct M779Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M779LOOK;

typedef struct M779Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M779VEC;

struct M779Vec_s;

/* A vector<s32> iterator object (a plain pointer); being an object it lives on the stack. */
typedef struct M779PtrIt_s {
    /* 0x0 */ s32 *p;
} M779PTRIT;

#pragma dont_inline on
void fn_1_24D00(M781SHADOW *s)
{
    s32 i;
    s32 cnt;
    s32 **pd;
    s32 *e3;
    s32 **pdb;
    s32 **pd2;
    M779IT *plast;
    M779IT *pfirst;

    if (s->camBit == 0) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if ((u32)(s->camBit & (1 << i)) != 0) {
            M779INTVEC *a = &s->slotA[i];
            M779INTVEC *bv = &s->slotB[i];
            M779LOOK look;
            M779INTVEC list;
            M779IT last;
            M779IT l2;
            M779IT first;
            M779IT f2;
            M779INTVEC *lp1;
            M779INTVEC *lq;
            M779SHBUF *buf;
            f32 fov;
            M779PTRIT ve;
            M779PTRIT b;
            M779PTRIT e;
            M779PTRIT fp;
            M779PTRIT lp;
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
            M779IT *volatile pl;
            M779IT *volatile pf;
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
                    pd = &a->data;
                    ee = *pd + j;
                    e3 = ee;

                    fn_1_16A80(&list, *e3);
                }
            }
            {
                pdb = &bv->data;
                e1 = *pdb + bv->count;
                e2 = e1;
                e.p = e2;
                pd2 = &bv->data;
                b1 = *pd2;
                b2 = b1;
                b.p = b2;
                v1 = list.data + list.count;
                v2 = v1;
                ve.p = v2;
                t0 = lbl_1_bss_EC8;
                t0b = t0;
                t2 = lbl_1_bss_ECA;
                t2b = t2;
                t1 = lbl_1_bss_EC9;
                t1b = t1;
                lp.p = e.p;
                fp.p = b.p;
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
                fn_1_25260((M781INTVEC *)(&list), ve.p, (M781IT *)pf, (M781IT *)pl, ptag);
            }
            cc = list.count;
            if (cc == 0) {
                if (list.data != 0) {
                    d1 = list.data;
                    fn_1_13A6C(d1);
                }
                (void)0; // MATCH HACK
                continue;
            }
            look.pos.x = lbl_1_rodata_B80;
            look.pos.y = lbl_1_rodata_B80;
            look.pos.z = lbl_1_rodata_B80;
            look.target.x = s->dir.x;
            look.target.y = s->dir.y;
            look.target.z = s->dir.z;
            if (lbl_1_rodata_B80 == s->dir.x && lbl_1_rodata_B80 == s->dir.z) {
                look.up.x = lbl_1_rodata_B80;
                look.up.y = lbl_1_rodata_B80;
                look.up.z = lbl_1_rodata_B84;
            } else {
                look.up.x = lbl_1_rodata_B80;
                look.up.y = lbl_1_rodata_B84;
                look.up.z = lbl_1_rodata_B80;
            }
            fov = fn_1_14684(&look, &s->cfg, (M779VEC *)&list);
            buf = &((M779SHBUF *)Hu3DShadowBuf)[i];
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
                fn_1_13A6C(d2);
            }
        }
    }
}
#pragma dont_inline reset

void fn_1_250DC(void)
{
}

/* fn_1_250E0 <- m741DLL:fn_1_263A8 (100%) */
void fn_1_250E0(M741INTVEC *thisP)
{
    M741INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M784INTVEC *fn_1_25110(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_13A6C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* fn_1_251A4 <- m741DLL:fn_1_263A8 (100%) */
void fn_1_251A4(M741INTVEC *thisP)
{
    M741INTVEC *self = thisP;

    self->unk0 = 0;
    self->count = 0;
    self->data = NULL;
}

M784INTVEC *fn_1_251D4(M784INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_13A6C(d);
            }
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* fn_1_25260 <- m781DLL:fn_1_24F50 (42%) */
/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
extern volatile u8 lbl_1_bss_ED4;
#pragma dont_inline on
#pragma cplusplus on
extern "C" void fn_1_25260(M781INTVEC *v, s32 *volatile pos, M781IT *first, M781IT *last, u8 *tag)
{
    M781IT fc;
    M781IT lc;
    M781IT f1;
    M781IT l1;
    M781IT f2;
    M781IT l2;
    M781IT l3;
    M781IT f3;
    u32 volatile tailv;
    u32 volatile newc;
    s32 **volatile pdb4;
    M781INTVEC *volatile vb0;
    s32 *volatile nb2;
    s32 *volatile nbv;
    s32 *volatile ta4;
    s32 *volatile lim;
    s32 *volatile d9c;
    s32 *volatile s98;
    s32 *volatile d94;
    M781IT *volatile pfc;
    M781IT *volatile p8c;
    M781IT *volatile p88;
    u32 volatile q84;
    u32 volatile q80;
    u32 volatile q7c;
    u32 volatile q78;
    M781INTVEC *volatile vv74;
    u32 volatile m70;
    u32 volatile m6c;
    u32 volatile m68;
    M781INTVEC *volatile vc64;
    u32 volatile cap60;
    s32 **volatile pd5c;
    s32 *volatile end58;
    s32 volatile e54;
    s32 volatile e50;
    s32 volatile e4c;
    s32 **volatile pd48;
    s32 *volatile old44;
    s32 **volatile pd40;
    M781INTVEC *volatile vc3c;
    M781INTVEC *volatile vc38;
    u32 volatile ct34;
    M781INTVEC *volatile v30;
    s32 **volatile pd2c;
    s32 **volatile pd28;
    s32 **volatile pd24;
    s32 volatile g20;
    s32 volatile g1c;
    s32 volatile g18;
    M781INTVEC *volatile vc14;
    u8 volatile junk;
    u8 volatile junk2;
    u8 volatile b11;
    u8 volatile b10;
    u8 volatile bf;
    u8 volatile be;
    bool volatile eq1;
    bool volatile eq2;
    s32 tq;
    u32 n;
    u32 maxn;
    s32 *end;
    u32 head;
    s32 *dst;
    s32 *dst2;
    s32 *old;
    u32 cap;
    s32 *s2a;
    s32 *s2b;
    s32 *d2a;
    s32 *d2b;

    lc = *last;
    fc = *first;
    pfc = &fc;
    junk2 = junk;
    l3 = lc;
    f3 = fc;
    p8c = &f3;
    p88 = p8c;
    q84 = l3.p - f3.p;
    q80 = q84;
    q7c = q80;
    q78 = q7c;
    n = q78;
    if (n != 0) {
        vv74 = v;
        m70 = 0x3FFFFFFF;
        m6c = m70;
        m68 = m6c;
        maxn = m68;
        if (n > maxn || (u32)v->count > maxn - n) {
            fprintf(&__files[2], (const char *)lbl_1_data_8B4);
            fn_800F6464();
        }
        vc64 = v;
        cap60 = vc64->unk0;
        if (v->count + n <= cap60) {
            pd5c = &v->data;
            end58 = *pd5c + v->count;
            end = end58;
            tailv = end - pos;
            if (tailv != 0) {
                d94 = end + n;
                s98 = end;
                while (s98 > pos) {
                    *--d94 = *--s98;
                }
            }
            dst = pos;
            l1 = *last;
            f1 = *first;
            goto cond1;
            while (1) {
                b11 = lbl_1_bss_ED4;
                b10 = b11;
                e54 = *f1.p;
                e50 = e54;
                e4c = e50;
                *dst = e4c;
                f1.p++;
                dst++;
            cond1:
                eq1 = (f1.p == l1.p);
                if (eq1 != 0) {
                    break;
                }
            }
            v->count += n;
        } else {
            pd48 = &v->data;
            old44 = *pd48;
            head = pos - old44;
            pd40 = &v->data;
            old = *pd40;
            newc = v->count + n;
            vc3c = v;
            if ((u32)vc3c->unk0 != 0) {
                vc38 = v;
                ct34 = vc38->unk0;
            } else {
                ct34 = 1;
            }
            cap = ct34;
            while (newc > cap) {
                if (cap < maxn / 2) {
                    cap = cap * 2;
                } else {
                    cap = maxn;
                }
            }
            pdb4 = &v->data;
            v30 = v;
            vb0 = v30;
            nbv = (s32 *)fn_1_1396C(cap * 4);
            if (nbv == 0) {
                fprintf(&__files[2], (const char *)lbl_1_data_8D1);
                fn_800F6464();
            }
            nb2 = nbv;
            *pdb4 = nb2;
            if (old != 0) {
                pd2c = &v->data;
                ta4 = *pd2c;
                d2a = ta4;
                s2a = old;
                while (s2a < old + head) {
                    *d2a = *s2a;
                    s2a++;
                    d2a++;
                }
                pd28 = &v->data;
                d9c = *pd28 + head + n;
                lim = old + v->count;
                d2b = d9c;
                s2b = old + head;
                while (s2b < lim) {
                    *d2b = *s2b;
                    s2b++;
                    d2b++;
                }
                fn_1_13A6C(old);
            }
            pd24 = &v->data;
            dst2 = *pd24 + head;
            l2 = *last;
            f2 = *first;
            goto cond2;
            while (1) {
                bf = lbl_1_bss_ED4;
                be = bf;
                g20 = *f2.p;
                g1c = g20;
                g18 = g1c;
                *dst2 = g18;
                f2.p++;
                dst2++;
            cond2:
                eq2 = (f2.p == l2.p);
                if (eq2 != 0) {
                    break;
                }
            }
            v->count = newc;
            vc14 = v;
            vc14->unk0 = cap;
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_25758 <- m781DLL:fn_1_24F50 (42%) */
/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
extern volatile u8 lbl_1_bss_ED5;
#pragma dont_inline on
#pragma cplusplus on
extern "C" void fn_1_25758(M781INTVEC *v, s32 *volatile pos, M781IT *first, M781IT *last, u8 *tag)
{
    M781IT fc;
    M781IT lc;
    M781IT f1;
    M781IT l1;
    M781IT f2;
    M781IT l2;
    M781IT l3;
    M781IT f3;
    u32 volatile tailv;
    u32 volatile newc;
    s32 **volatile pdb4;
    M781INTVEC *volatile vb0;
    s32 *volatile nb2;
    s32 *volatile nbv;
    s32 *volatile ta4;
    s32 *volatile lim;
    s32 *volatile d9c;
    s32 *volatile s98;
    s32 *volatile d94;
    M781IT *volatile pfc;
    M781IT *volatile p8c;
    M781IT *volatile p88;
    u32 volatile q84;
    u32 volatile q80;
    u32 volatile q7c;
    u32 volatile q78;
    M781INTVEC *volatile vv74;
    u32 volatile m70;
    u32 volatile m6c;
    u32 volatile m68;
    M781INTVEC *volatile vc64;
    u32 volatile cap60;
    s32 **volatile pd5c;
    s32 *volatile end58;
    s32 volatile e54;
    s32 volatile e50;
    s32 volatile e4c;
    s32 **volatile pd48;
    s32 *volatile old44;
    s32 **volatile pd40;
    M781INTVEC *volatile vc3c;
    M781INTVEC *volatile vc38;
    u32 volatile ct34;
    M781INTVEC *volatile v30;
    s32 **volatile pd2c;
    s32 **volatile pd28;
    s32 **volatile pd24;
    s32 volatile g20;
    s32 volatile g1c;
    s32 volatile g18;
    M781INTVEC *volatile vc14;
    u8 volatile junk;
    u8 volatile junk2;
    u8 volatile b11;
    u8 volatile b10;
    u8 volatile bf;
    u8 volatile be;
    bool volatile eq1;
    bool volatile eq2;
    s32 tq;
    u32 n;
    u32 maxn;
    s32 *end;
    u32 head;
    s32 *dst;
    s32 *dst2;
    s32 *old;
    u32 cap;
    s32 *s2a;
    s32 *s2b;
    s32 *d2a;
    s32 *d2b;

    lc = *last;
    fc = *first;
    pfc = &fc;
    junk2 = junk;
    l3 = lc;
    f3 = fc;
    p8c = &f3;
    p88 = p8c;
    q84 = l3.p - f3.p;
    q80 = q84;
    q7c = q80;
    q78 = q7c;
    n = q78;
    if (n != 0) {
        vv74 = v;
        m70 = 0x3FFFFFFF;
        m6c = m70;
        m68 = m6c;
        maxn = m68;
        if (n > maxn || (u32)v->count > maxn - n) {
            fprintf(&__files[2], (const char *)lbl_1_data_8B4);
            fn_800F6464();
        }
        vc64 = v;
        cap60 = vc64->unk0;
        if (v->count + n <= cap60) {
            pd5c = &v->data;
            end58 = *pd5c + v->count;
            end = end58;
            tailv = end - pos;
            if (tailv != 0) {
                d94 = end + n;
                s98 = end;
                while (s98 > pos) {
                    *--d94 = *--s98;
                }
            }
            dst = pos;
            l1 = *last;
            f1 = *first;
            goto cond1;
            while (1) {
                b11 = lbl_1_bss_ED5;
                b10 = b11;
                e54 = *f1.p;
                e50 = e54;
                e4c = e50;
                *dst = e4c;
                f1.p++;
                dst++;
            cond1:
                eq1 = (f1.p == l1.p);
                if (eq1 != 0) {
                    break;
                }
            }
            v->count += n;
        } else {
            pd48 = &v->data;
            old44 = *pd48;
            head = pos - old44;
            pd40 = &v->data;
            old = *pd40;
            newc = v->count + n;
            vc3c = v;
            if ((u32)vc3c->unk0 != 0) {
                vc38 = v;
                ct34 = vc38->unk0;
            } else {
                ct34 = 1;
            }
            cap = ct34;
            while (newc > cap) {
                if (cap < maxn / 2) {
                    cap = cap * 2;
                } else {
                    cap = maxn;
                }
            }
            pdb4 = &v->data;
            v30 = v;
            vb0 = v30;
            nbv = (s32 *)fn_1_1396C(cap * 4);
            if (nbv == 0) {
                fprintf(&__files[2], (const char *)lbl_1_data_8D1);
                fn_800F6464();
            }
            nb2 = nbv;
            *pdb4 = nb2;
            if (old != 0) {
                pd2c = &v->data;
                ta4 = *pd2c;
                d2a = ta4;
                s2a = old;
                while (s2a < old + head) {
                    *d2a = *s2a;
                    s2a++;
                    d2a++;
                }
                pd28 = &v->data;
                d9c = *pd28 + head + n;
                lim = old + v->count;
                d2b = d9c;
                s2b = old + head;
                while (s2b < lim) {
                    *d2b = *s2b;
                    s2b++;
                    d2b++;
                }
                fn_1_13A6C(old);
            }
            pd24 = &v->data;
            dst2 = *pd24 + head;
            l2 = *last;
            f2 = *first;
            goto cond2;
            while (1) {
                bf = lbl_1_bss_ED5;
                be = bf;
                g20 = *f2.p;
                g1c = g20;
                g18 = g1c;
                *dst2 = g18;
                f2.p++;
                dst2++;
            cond2:
                eq2 = (f2.p == l2.p);
                if (eq2 != 0) {
                    break;
                }
            }
            v->count = newc;
            vc14 = v;
            vc14->unk0 = cap;
        }
    }
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_25C50 <- m716DLL:fn_1_5898 (100%) */
/* vector<s32>::operator=(src). */
#pragma dont_inline on
INTVEC *fn_1_25C50(INTVEC *v, INTVEC *src)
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
        fn_1_25CCC(v, first, last, tp);
    }
    return v;
}
#pragma dont_inline off

/* fn_1_25CCC <- m716DLL:fn_1_5980 (81%) */
/* vector<s32>::assign(first, last). */
#pragma cplusplus on
namespace std {
namespace __fn_1_25CCC {
extern "C" char lbl_1_data_8D1[];
extern "C" char lbl_1_data_8EB[];
extern "C" void fn_1_25CCC(__vector<u32, lbl_1_data_8D1> *self, const u32 *first, const u32 *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_8EB);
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

/* fn_1_25E68 <- m741DLL:fn_1_27130 (100%) */
/* Score box ctor: the box is 0x10 wider than asked; size is rounded up to 16 with a 0x30 minimum. */
M741SCOREBOX *fn_1_25E68(M741SCOREBOX *thisP, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    thisP->vtbl = lbl_1_data_908;
    thisP->box = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    thisP->f8 = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    thisP->w = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    thisP->h = h3;
    fn_1_260BC(thisP);
    return thisP;
}

/* fn_1_25F24 <- m708DLL:fn_1_218D0 (93%) */
#pragma dont_inline on
M708SBOX *fn_1_25F24(M708SBOX *thisP, s32 n, s32 unused, s32 charNo)
{
    s32 w;

    thisP->vtbl = lbl_1_data_908;
    thisP->gid = MgScoreBoxCreateChar(n + 0x2F, 0x30, charNo);
    thisP->visible = 1;
    w = ((u32)((n + 0x3E) & ~0xF) < 0x30) ? 0x30 : ((n + 0x3E) & ~0xF);
    thisP->w = w;
    thisP->h = 0x30;
    fn_1_260BC((M741SCOREBOX *)thisP);
    return thisP;
}

#pragma dont_inline reset

/* Score box ctor with several character faces (n faces of 0x22 pixels plus a 5 pixel margin before the content). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_25FD8 {
inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
inline u32 maxSize(u32 a, u32 b) { return a < b ? b : a; }
inline s32 boxSize(u32 size) { return maxSize(size, 0x30); }
extern "C" M741SCOREBOX *fn_1_25FD8(M741SCOREBOX *self, s32 w, s32 unused, u8 *chars, s32 n)
{
    u32 bw;

    self->vtbl = lbl_1_data_908;
    self->box = MgScoreBoxCreateCharMulti(w + iconWidth(n) + 8, 0x30, n, chars);
    self->f8 = n;
    bw = (w + iconWidth(n) + 0x17) & ~0xF;
    self->w = boxSize(bw);
    self->h = 0x30;
    fn_1_260BC(self);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_260BC <- m741DLL:fn_1_27384 (100%) */
/* Reset to the default layout: hidden, margins 0x10/0x230/0x28/0x1B8, at the origin. */
void fn_1_260BC(M741SCOREBOX *thisP)
{
    fn_1_2674C(thisP, lbl_1_rodata_BC0);
    fn_1_265A8(thisP, 0x10, 0x230, 0x28, 0x1B8);
    thisP->x = lbl_1_rodata_BC0;
    thisP->y = lbl_1_rodata_BC0;
    MgScoreBoxPosSet((s16)thisP->box, lbl_1_rodata_BC0, lbl_1_rodata_BC0);
}

/* Score box dtor. */
M741SCOREBOX *fn_1_26154(M741SCOREBOX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_908;
        MgScoreBoxKill((s16)thisP->box);
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* fn_1_261B8 <- m741DLL:fn_1_27480 (100%) */
f32 fn_1_261B8(M741SCOREBOX *thisP)
{
    return thisP->y;
}

/* fn_1_261C0 <- m741DLL:fn_1_27488 (64%) */
/* Y of the first row: box y minus half the height plus the header/row offset. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_261C0 {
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
extern "C" f32 fn_1_261C0(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Right end of the content: box x plus half the width minus 8. */
f32 fn_1_2628C(M741SCOREBOX *thisP)
{
    return thisP->x + (thisP->w / 2) - 8.0f;
}

/* Content width: the box width minus the face column (or a 16 pixel margin without faces). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_262E4 {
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
extern "C" s32 fn_1_262E4(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* fn_1_26354 <- m741DLL:fn_1_2761C (100%) */
/* Move the box, clamped to the margins. */
void fn_1_26354(M741SCOREBOX *thisP, f32 x, f32 y)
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

/* fn_1_265A8 <- m741DLL:fn_1_27870 (100%) */
/* Margins: left/right/top/bottom screen limits for the box centre. */
void fn_1_265A8(M741SCOREBOX *thisP, s32 a, s32 b, s32 c, s32 d)
{
    fn_1_26610(thisP, *(s32 volatile *)&a);
    fn_1_2664C(thisP, *(s32 volatile *)&b);
    fn_1_2668C(thisP, *(s32 volatile *)&c);
    fn_1_266CC(thisP, *(s32 volatile *)&d);
}

/* fn_1_26610 <- m741DLL:fn_1_278D8 (100%) */
void fn_1_26610(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = x + thisP->w / 2;
    }
    thisP->lim[0] = r;
}

/* fn_1_2664C <- m741DLL:fn_1_27914 (100%) */
void fn_1_2664C(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - thisP->w / 2) + 2;
    }
    thisP->lim[1] = r;
}

/* fn_1_2668C <- m741DLL:fn_1_27954 (100%) */
void fn_1_2668C(M741SCOREBOX *thisP, s32 x)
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

/* fn_1_266CC <- m741DLL:fn_1_27994 (100%) */
void fn_1_266CC(M741SCOREBOX *thisP, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - thisP->h / 2) + 5;
    }
    thisP->lim[3] = r;
}

/* fn_1_2670C <- m741DLL:fn_1_279D4 (100%) */
void fn_1_2670C(M741SCOREBOX *thisP, s32 color)
{
    MgScoreBoxCharColorSet((s16)thisP->box, (s16)*(s32 volatile *)&color);
}

/* fn_1_2674C <- m741DLL:fn_1_27A14 (100%) */
void fn_1_2674C(M741SCOREBOX *thisP, f32 level)
{
    MgScoreBoxTPLvlSet((s16)thisP->box, level);
    MgScoreBoxDispSet((s16)thisP->box, (u8)(level > lbl_1_rodata_BC0));
}

#pragma cplusplus on
/* The sprite record as a class; its constructor (0x287BC), copy constructor (0x28984) and destructor (0x28B98)
   are the out-of-line functions of unit3.c, which carry the mangled names. */
struct M745Sprite {
    /* 0x00 */ M745SPRQ rec;
    M745Sprite(s32 dataNum, s32 arg);
    M745Sprite(const M745Sprite &other);
    ~M745Sprite();
};

namespace std {
namespace __m725icon {
extern "C" char lbl_1_data_951[];

/* One life icon. Copying copies both sprite records (the implicit memberwise copy constructor),
   the destructor frees them (frame first). */
struct Icon {
    /* 0x00 */ M745Sprite lit;
    /* 0x50 */ M745Sprite frame;
    Icon(const u32 *ids) : lit(ids == 0 ? 0xBA000E : ids[0], 0), frame(ids == 0 ? 0xBA000F : ids[1], 1) {}
    Icon &operator=(const Icon &other)
    {
        assign(lit.rec, other.lit.rec);
        assign(frame.rec, other.frame.rec);
        return *this;
    }
    static void assign(M745SPRQ &dst, const M745SPRQ &src)
    {
        dst.id = src.id;
        dst.f4 = src.f4;
        dst.bmpNum = src.bmpNum;
        dst.f0C = src.f0C;
        dst.u0 = src.u0;
        dst.u1 = src.u1;
        dst.v0 = src.v0;
        dst.v1 = src.v1;
        dst.w = src.w;
        dst.h = src.h;
        dst.f28 = src.f28;
        dst.f2C = src.f2C;
        dst.sx = src.sx;
        dst.sy = src.sy;
        dst.color = src.color;
        dst.tween = src.tween;
    }
};

struct IconVec : __vector<Icon, lbl_1_data_951> {
    /* The empty vector of the constructor. */
    void init()
    {
        allocation_count.second_ = 0;
        size_ = 0;
        data_ = 0;
    }
    Icon &operator[](u32 n) { return storage_ref()[n]; }
};

/* M725LIFEBOX as a class. */
struct LifeBox {
    /* 0x00 */ M741OBJ base;
    /* 0x10 */ M741SCOREBOX box;
    /* 0x3C */ IconVec icons;
    /* 0x48 */ s32 max;
    /* 0x4C */ s32 count;
};

class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __m725icon {
extern "C" void fn_1_26AB8(LifeBox *self, s32 n, const u32 *ids);
extern "C" void fn_1_273A0(__vector<Icon, lbl_1_data_951> *self, Icon *position, u32 count, const Icon &value);
extern "C" void fn_1_27CE0(__vector<Icon, lbl_1_data_951> *self, u32 count);
extern "C" void fn_1_27F2C(__vector<Icon, lbl_1_data_951> *self);

/* Life box ctor (plain box): n icons of 0x18 pixels; ids are the lit/frame sprite data (default 0xBA000E/F). */
extern "C" LifeBox *fn_1_267C0(LifeBox *self, s32 n, const u32 *ids)
{
    fn_1_1C718((struct M784Obj_s *)&self->base, 0x3EC);
    fn_1_25E68(&self->box, n * 0x18, 0x30);
    self->base.vtbl = (void **)lbl_1_data_918;
    self->box.vtbl = lbl_1_data_918 + 0x10;
    IconVec *p = &self->icons;
    IconVec *v = p; // MATCH HACK
    v->init();
    self->max = n;
    fn_1_26AB8(self, n, ids);
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline off

void *fn_1_26878(M784VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_27FAC(v, 0);
        }
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

void *fn_1_268D8(M784VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_27FAC(v, 0);
        if (del > 0) {
            fn_1_13A6C(v);
        }
    }
    return v;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __m725icon {
/* Life box ctor with the character face of charNo (used for the player life boxes). */
extern "C" LifeBox *fn_1_26930(LifeBox *self, s32 n, s32 charNo, const u32 *ids)
{
    fn_1_1C718((struct M784Obj_s *)&self->base, 0x3EC);
    fn_1_25F24((M708SBOX *)&self->box, n * 0x18, 0x30, charNo);
    self->base.vtbl = (void **)lbl_1_data_918;
    self->box.vtbl = lbl_1_data_918 + 0x10;
    IconVec *p = &self->icons;
    IconVec *v = p; // MATCH HACK
    v->init();
    self->max = n;
    fn_1_26AB8(self, n, ids);
    return self;
}

/* Life box ctor with several character faces. */
extern "C" LifeBox *fn_1_269F0(LifeBox *self, s32 n, s32 unused, u8 *chars, const u32 *ids)
{
    fn_1_1C718((struct M784Obj_s *)&self->base, 0x3EC);
    fn_1_25FD8(&self->box, n * 0x18, 0x30, (u8 *)unused, (s32)chars);
    self->base.vtbl = (void **)lbl_1_data_918;
    self->box.vtbl = lbl_1_data_918 + 0x10;
    IconVec *p = &self->icons;
    IconVec *v = p; // MATCH HACK
    v->init();
    self->max = n;
    fn_1_26AB8(self, n, ids);
    return self;
}

/* Builds n icons, all unlit (the lit heart at scale 4 and faded out). */
extern "C" void fn_1_26AB8(LifeBox *self, s32 n, const u32 *ids)
{
    s32 i;

    self->count = 0;
    Icon tmp(ids);
    fn_1_28E78(&tmp.lit.rec, 4.0f);
    fn_1_28E90(&tmp.lit.rec, 0.0f, 0.0f);
    fn_1_27CE0(&self->icons, n);
    fn_1_27F2C(&self->icons);
    for (i = 0; i < n; i++) {
        fn_1_273A0(&self->icons, self->icons.end(), 1, tmp);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Life icon dtor: its two sprite records (the frame is destroyed first). */
#pragma dont_inline on
M725ICON *fn_1_26BE8(M725ICON *p, s16 del)
{
    if (p != 0) {
        __dt__10M745SpriteFv(&p->frame, -1);
        __dt__10M745SpriteFv(&p->lit, -1);
        if (del > 0) {
            fn_1_13A6C(p);
        }
    }
    return p;
}

#pragma cplusplus on
namespace std {
namespace __m725icon {
extern "C" __vector<Icon, lbl_1_data_951> *fn_1_27FAC(__vector<Icon, lbl_1_data_951> *self, s16 flags);

/* Life box dtor. */
extern "C" LifeBox *fn_1_26C4C(LifeBox *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = (void **)lbl_1_data_918;
        self->box.vtbl = lbl_1_data_918 + 0x10;
        if (&self->icons != 0) {
            if (&self->icons != 0) {
                fn_1_27FAC(&self->icons, 0);
            }
        }
        fn_1_26154(&self->box, 0);
        fn_1_1C7F4(&self->base, 0);
        if (del > 0) {
            fn_1_13A6C(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Lit icons of a life box. */
s32 fn_1_26CF0(M725LIFEBOX *thisP)
{
    return thisP->count;
}
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __m725icon {

/* Sets the lit count (clamped to 0..max): newly lit hearts fade in, removed ones fade out, over half a second.
   Returns the new count. */
extern "C" s32 fn_1_26CF8(LifeBox *self, s32 n)
{
    s32 max = self->max;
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
    d = v - self->count;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_28E90(&self->icons[self->count + i].lit.rec, 1.0f, 0.5f);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_28E90(&self->icons[self->count - j].lit.rec, 0.0f, 0.5f);
        }
    }
    self->count += d;
    return self->count;
}

/* One more lit heart. */
extern "C" s32 fn_1_26E24(LifeBox *self)
{
    s32 n = self->count + 1;
    return fn_1_26CF8(self, n);
}

/* One heart less (a lost life). */
extern "C" s32 fn_1_26F54(LifeBox *self)
{
    s32 n = self->count - 1;
    return fn_1_26CF8(self, n);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Moves the box and lays the icons out in a row (24 pixels apart, centred in the content area). */
#pragma cplusplus on
namespace std {
namespace __m725icon {
extern "C" void fn_1_27084(LifeBox *self, f32 x, f32 y)
{
    f32 iy;
    f32 off;
    f32 ix;
    Icon *it;
    Icon *end;

    fn_1_26354(&self->box, x, y);
    iy = fn_1_261B8(&self->box);
    off = (fn_1_262E4(&self->box) - self->max * 0x18) / 2.0;
    it = self->icons.begin();
    end = self->icons.end();
    ix = 12.0f + (off + fn_1_261C0(&self->box));
    for (; it != end; it++, ix += 24.0f) {
        fn_1_28E60(&it->lit.rec, ix, iy);
        fn_1_28E60(&it->frame.rec, ix, iy);
        fn_1_28E6C(&it->lit.rec, 24.0f, 24.0f);
        fn_1_28E6C(&it->frame.rec, 24.0f, 24.0f);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
/* All hearts lit. */
extern "C" bool fn_1_27214(M725LIFEBOX *self)
{
    return self->count >= self->max;
}

/* No heart lit. */
extern "C" bool fn_1_27230(M725LIFEBOX *self)
{
    return self->count <= 0;
}
#pragma cplusplus reset

/* Fades every sprite record in (0.2 s). */
void fn_1_27244(void)
{
    fn_1_28F48(1.0f, 0.2f);
}

/* Fades every sprite record in (0.2 s). */
void fn_1_2727C(void)
{
    fn_1_28F48(0.0f, 0.2f);
}

/* Life box update (vtable): box opacity follows the global sprite fade; each lit heart shrinks from scale 4 to 1
   as it fades in. */
#pragma cplusplus on
namespace std {
namespace __m725icon {
extern "C" void fn_1_272B4(LifeBox *self)
{
    s32 i;

    fn_1_2674C(&self->box, fn_1_28FFC());
    for (i = 0; i < self->max; i++) {
        M745SPRQ *rec = &self->icons[i].lit.rec;

        fn_1_28E78(rec, fn_1_Lerp(4.0, 1.0, fn_1_28CEC(rec)));
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<Icon> members. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __m725icon {
extern "C" char lbl_1_data_934[];
extern "C" char lbl_1_data_96B[];

/* insert(position, count, value). */
extern "C" void fn_1_273A0(__vector<Icon, lbl_1_data_951> *self, Icon *position, u32 count, const Icon &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_934);
        }
        if (self->size_ + count <= self->capacity()) {
            Icon *last = self->end();
            u32 tail = last - position;
            const Icon *source = &value;
            if (count > tail) {
                Icon *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                Icon *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                Icon *in = last - count;
                Icon *out = last;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
                if (last - (tail - count) <= source && source < last) {
                    source += count;
                }
                copy_backward(position, position + (tail - count), last);
            }
            fill_n(position, count, *source);
        } else {
            __vector<Icon, lbl_1_data_951> temporary(self->allocator_ref());
            u32 newSize = self->size_ + count;
            u32 newCapacity = self->capacity_ref() != 0 ? self->capacity_ref() : 1;
            while (newSize > newCapacity) {
                if (newCapacity < limit / 2) {
                    newCapacity *= 2;
                } else {
                    newCapacity = limit;
                }
            }
            temporary.storage_ref() = temporary.allocator_ref().allocate(newCapacity);
            temporary.capacity_ref() = newCapacity;
            Icon *out = temporary.storage_ref();
            Icon *in = self->begin();
            Icon *last = self->end();
            while (in < position) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            while (count != 0) {
                temporary.allocator_ref().construct(out, value);
                ++out;
                --count;
                ++temporary.size_;
            }
            while (in < last) {
                temporary.allocator_ref().construct(out, *in);
                ++in;
                ++out;
                ++temporary.size_;
            }
            temporary.swap(*self);
        }
    }
}

/* reserve(count). */
extern "C" void fn_1_27CE0(__vector<Icon, lbl_1_data_951> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_96B);
        }
        __vector<Icon, lbl_1_data_951> temporary(self->allocator_ref());
        temporary.data_ = temporary.allocator_ref().allocate(count);
        temporary.capacity_ref() = count;
        Icon *out = temporary.storage_ref();
        Icon *first = self->begin();
        Icon *last = self->end();
        while (first < last) {
            temporary.allocator_ref().construct(out, *first);
            ++first;
            ++out;
            ++temporary.size_;
        }
        temporary.swap(*self);
    }
}

extern "C" void fn_1_27F2C(__vector<Icon, lbl_1_data_951> *self)
{
    self->clear();
}

extern "C" __vector<Icon, lbl_1_data_951> *fn_1_27FAC(__vector<Icon, lbl_1_data_951> *self, s16 flags)
{
    if (self) {
        self->clear();
        if (self->storage_ref()) {
            self->allocator_ref().deallocate(self->storage_ref(), self->capacity_ref());
        }
        if (flags > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Adjustor thunks: secondary-base entry points that rewind this and tail call the primary. */
asm void fn_1_28070(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_26C4C
}

