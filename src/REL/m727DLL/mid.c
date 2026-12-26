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
#include "game/hu3d.h"

extern void OpDelete(void *ptr);

/* defined after M727DELEGATE */
/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M727IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M727INTVEC;

extern void OpDelete(void *obj);

/* vector of 12 byte elements (Vec): capacity, size, buffer. */
typedef struct M727Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M727VEC;

/* Vector buffer owners: free the buffer, then the object itself. */
M727INTVEC *fn_1_2343C(M727INTVEC *this, s16 del)
{
    if (this != 0) {
        if (this != 0) {
            if (this != 0) {
                s32 *const *p = &this->data;

                if (*p != 0) {
                    s32 **q = &this->data;
                    s32 *d = *q;

                    OpDelete(d);
                }
            }
        }
        if (del > 0) {
            OpDelete(this);
        }
    }
    return this;
}

M727INTVEC *fn_1_23500(M727INTVEC *this, s16 del)
{
    if (this != 0) {
        if (this != 0) {
            s32 *const *p = &this->data;

            if (*p != 0) {
                s32 **q = &this->data;
                s32 *d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(this);
        }
    }
    return this;
}

#pragma dont_inline off
void fn_1_2340C(M727VEC *this)
{
    M727VEC *s = this;

    s->unk0 = 0;
    s->count = 0;
    s->data = 0;
}

void fn_1_234D0(M727VEC *this)
{
    M727VEC *s = this;

    s->unk0 = 0;
    s->count = 0;
    s->data = 0;
}

#pragma dont_inline reset
extern f32 lbl_1_rodata_838;
extern f32 lbl_1_rodata_83C;

/* Up vector for a shadow camera looking along dir: +z when dir is vertical, else +y. */
Vec *fn_1_221A4(const Vec *dir, Vec *up)
{
    if (lbl_1_rodata_838 == dir->x && lbl_1_rodata_838 == dir->z) {
        up->x = lbl_1_rodata_838;
        up->y = lbl_1_rodata_838;
        up->z = lbl_1_rodata_83C;
    } else {
        up->x = lbl_1_rodata_838;
        up->y = lbl_1_rodata_83C;
        up->z = lbl_1_rodata_838;
    }
    return up;
}

/* Distance along dir needed so a view of the given half extent subtends fov; writes the offset to out. */
f32 fn_1_22240(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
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
}typedef struct M781It_s {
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

typedef struct M725It_s {
    s32 *p;
    s32 unk;
} M727IT;

typedef struct M741IntVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ s32 *data;
} M741INTVEC;


extern volatile u8 lbl_1_bss_AC2;
extern volatile u8 lbl_1_bss_AC1;
extern volatile u8 lbl_1_bss_AC0;
typedef struct M708IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M708INTVEC;

typedef struct M708It_s {
    s32 *p;
    s32 unk;
} M708IT;

typedef struct M708ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M727SHBUF;

struct M727Look_s;

typedef struct M727Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M727LOOK;

typedef struct M708Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M708VEC;

typedef struct M708Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M727VPORT;

struct M708Vec_s;

typedef struct M708Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M727OBJ;

typedef struct M708Shadow_s {
    /* 0x00 */ M727OBJ base;
    /* 0x10 */ M727VPORT cfg;
    /* 0x34 */ u16 camBit;
    /* 0x36 */ u8 enable : 1;
    u8 flags : 7;
    /* 0x38 */ Vec dir;
    /* 0x44 */ M708INTVEC slotA[16];
    /* 0x104 */ M708INTVEC slotB[16];
} M727SHADOW;

extern f64 lbl_1_rodata_840;
extern f32 lbl_1_rodata_848;
extern f64 lbl_1_rodata_850;
extern f32 lbl_1_rodata_858;
extern f32 lbl_1_rodata_85C;
extern f32 lbl_1_rodata_860;

/* out = out - target, returning out. */
static inline Vec *M727VecSubSelf(Vec *target, Vec *out)
{
    PSVECSubtract(target, out, out);
    return out;
}

static inline void M727VecSubSelf2(Vec *target, Vec *out)
{
    Vec *r = M727VecSubSelf(target, out);

    (void)r; // MATCH HACK
}

/* MATCH HACK */
static inline f32 M727ShadowDist(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
{
    f32 dist;

    dist = extent / tan(fov);
    PSVECScale(dir, out, dist);
    M727VecSubSelf2(target, out);
    return dist;
}

/* Creates shadow camera camBit looking along dir at target, sized to cover extent, depth range +-range. */
void fn_1_222E4(s32 camBit, const Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg)
{
    Vec pos;
    Vec n;
    Vec up;
    f32 fov;
    f32 dist;
    f32 near;
    f32 far;

    fov = lbl_1_rodata_840 * (fovDeg * lbl_1_rodata_848) / lbl_1_rodata_850;
    extent *= lbl_1_rodata_848;
    range *= lbl_1_rodata_848;
    PSVECNormalize(dir, &n);
    fn_1_221A4(dir, &up);
    dist = M727ShadowDist(&pos, &n, target, extent, fov);
    near = dist - range;
    far = dist + range;
    Hu3DShadowMultiCreate(fovDeg, near, far, camBit);
    Hu3DShadowMultiPosSet(&pos, &up, target, camBit);
    Hu3DShadowMultiSizeSet(0x1E0, camBit);
    Hu3DShadowMultiTPLvlSet(lbl_1_rodata_858, camBit);
}

extern void *fn_1_183C4(void *obj, s32 type);
extern void fn_1_1009C(void *p);
extern void __construct_array(void *array, void *ctor, void *dtor, u32 size, u32 count);
extern u8 lbl_1_data_13EC[16];
extern s32 lbl_1_data_13E8;
M741INTVEC *fn_1_F400(M741INTVEC *this, s16 del);
void VecInsert(M741INTVEC *vec, s32 *pos, s32 n, s32 *val);

static inline void M727IntVecClear(M781INTVEC *v)
{
    v->count = 0;
}

/* Reference to the buffer pointer. */
static inline s32 **M727IntVecData(M781INTVEC *v)
{
    return &v->data;
}

static inline s32 *M727IntVecEnd(M781INTVEC *v)
{
    return *M727IntVecData(v) + v->count;
}

/* Shadow object constructor: camera mask, view direction and fov; every camera's slot A starts with the default id. */
M781SHADOW *fn_1_22550(M781SHADOW *s, s32 mask, const Vec *dir, f32 fov)
{
    M781VPORT *vp;
    s32 i;

    fn_1_183C4(s, 0x3E9);
    s->base.vtbl = (void **)lbl_1_data_13EC;
    fn_1_1009C(&s->cfg);
    s->camBit = (u16)mask;
    s->enable = 1;
    __construct_array(s->slotA, fn_1_234D0, fn_1_2343C, 0xC, 0x10);
    __construct_array(s->slotB, fn_1_2340C, fn_1_F400, 0xC, 0x10);
    vp = &s->cfg;
    vp->mLeft = vp->mRight = vp->mTop = vp->mBottom = lbl_1_rodata_85C;
    vp->fov = lbl_1_rodata_840 * fov / lbl_1_rodata_850;
    PSVECNormalize(dir, &s->dir);
    Hu3DShadowMultiCreate(lbl_1_rodata_850 * (vp->fov / lbl_1_rodata_840), lbl_1_rodata_860, lbl_1_rodata_83C, mask);
    Hu3DShadowMultiSizeSet(0x1E0, mask);
    Hu3DShadowMultiTPLvlSet(lbl_1_rodata_858, mask);
    for (i = 0; i < 16; i++) {
        M727IntVecClear(&s->slotA[i]);
        if ((u32)((u16)mask & (1 << i)) != 0) {
            VecInsert((M741INTVEC *)&s->slotA[i], M727IntVecEnd(&s->slotA[i]), 1, &lbl_1_data_13E8);
        }
        M727IntVecClear(&s->slotB[i]);
    }
    return s;
}

void fn_1_2358C(M708INTVEC *v, s32 *volatile pos, M708IT *first, M708IT *last, u8 *tag);
void fn_1_22A14(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotB[i];
                M727IT last;
                M727IT l2;
                M727IT first;
                M727IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M727IT *volatile pl;
                M727IT *volatile pf;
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
                M727IT *plast;
                M727IT *pfirst;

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
                t0 = lbl_1_bss_AC0;
                t0b = t0;
                t2 = lbl_1_bss_AC2;
                t2b = t2;
                t1 = lbl_1_bss_AC1;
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
                fn_1_2358C(v, ve, (M781IT *)pf, (M781IT *)pl, ptag);
            }
        }
    }
}

extern volatile u8 lbl_1_bss_AC5;
extern volatile u8 lbl_1_bss_AC4;
extern volatile u8 lbl_1_bss_AC3;
void fn_1_23A84(M708INTVEC *v, s32 *volatile pos, M708IT *first, M708IT *last, u8 *tag);
void fn_1_22E8C(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];
                M727IT last;
                M727IT l2;
                M727IT first;
                M727IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M727IT *volatile pl;
                M727IT *volatile pf;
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
                M727IT *plast;
                M727IT *pfirst;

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
                t0 = lbl_1_bss_AC3;
                t0b = t0;
                t2 = lbl_1_bss_AC5;
                t2b = t2;
                t1 = lbl_1_bss_AC4;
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
                fn_1_23A84(v, ve, (M781IT *)pf, (M781IT *)pl, ptag);
            }
        }
    }
}

extern f32 lbl_1_rodata_83C;
extern f32 lbl_1_rodata_838;
void fn_1_11964(M708INTVEC *vec, s32 id);
f32 fn_1_F00C(M727LOOK *look, void *b, M708VEC *list);
#pragma dont_inline on
/* Plain vector<s32>::iterator object (a wrapped pointer, kept in memory). */
typedef struct M727PIt_s {
    /* 0x0 */ s32 *p;
} M727PIT;

/* Per frame: for every camera bit, gathers the slot A entries and the slot B entries into one list,
 * lets fn_1_F00C solve the light position, and writes the result into the shadow camera. */
void fn_1_2302C(M727SHADOW *s)
{
    s32 i;

    if (s->camBit == 0) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if ((u32)(s->camBit & (1 << i)) != 0) {
            M708INTVEC *a = &s->slotA[i];
            M708INTVEC *bv = &s->slotB[i];
            M727LOOK look;
            M708INTVEC list;
            M708IT last;
            M708IT l2;
            M708IT first;
            M708IT f2;
            s32 cnt;
            M708INTVEC *lp1;
            M708INTVEC *lq;
            M727SHBUF *buf;
            f32 fov;
            M727PIT ve;
            M727PIT b;
            M727PIT e;
            M727PIT fp;
            M727PIT lp;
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
            M708IT *volatile pl;
            M708IT *volatile pf;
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

                    fn_1_11964(&list, *e3);
                }
            }
            {
                s32 **pd = &bv->data;
                s32 **pd2;
                s32 **pd3;
                M708IT *plast;
                M708IT *pfirst;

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
                t0 = lbl_1_bss_AC0;
                t0b = t0;
                t2 = lbl_1_bss_AC2;
                t2b = t2;
                t1 = lbl_1_bss_AC1;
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
                fn_1_2358C(&list, ve.p, pf, pl, ptag);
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
            look.pos.x = lbl_1_rodata_838;
            look.pos.y = lbl_1_rodata_838;
            look.pos.z = lbl_1_rodata_838;
            look.target.x = s->dir.x;
            look.target.y = s->dir.y;
            look.target.z = s->dir.z;
            if (lbl_1_rodata_838 == s->dir.x && lbl_1_rodata_838 == s->dir.z) {
                look.up.x = lbl_1_rodata_838;
                look.up.y = lbl_1_rodata_838;
                look.up.z = lbl_1_rodata_83C;
            } else {
                look.up.x = lbl_1_rodata_838;
                look.up.y = lbl_1_rodata_83C;
                look.up.z = lbl_1_rodata_838;
            }
            fov = fn_1_F00C(&look, &s->cfg, (M708VEC *)&list);
            buf = &((M727SHBUF *)Hu3DShadowBuf)[i];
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

void VecInsert(M741INTVEC *vec, s32 *pos, s32 n, s32 *val);
void fn_1_22C64(M781SHADOW *s, s32 val, u16 mask)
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

void fn_1_22BB4(M781SHADOW *s, s32 val, u16 mask)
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

M727INTVEC *fn_1_23F7C(M727INTVEC *v, M727INTVEC *src);

/* Replaces slot A of every camera in mask with a copy of src. */
void fn_1_22D1C(M781SHADOW *s, M781INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M781INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_23F7C((M727INTVEC *)v, (M727INTVEC *)src);
            }
        }
    }
}

/* Appends val to slot A of every camera in mask. */
void fn_1_22DC8(M781SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                VecInsert((M741INTVEC *)&s->slotA[i], M727IntVecEnd(&s->slotA[i]), 1, &val);
            }
        }
    }
}

extern u8 lbl_1_data_13EC[16];
M741INTVEC *fn_1_F400(M741INTVEC *this, s16 del);
void *fn_1_184A0(M781OBJ *this, s16 del);
void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
M781SHADOW * fn_1_22768(M781SHADOW *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = (void **)lbl_1_data_13EC;
        __destroy_arr(s->slotB, fn_1_F400, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_2343C, 0xC, 0x10);
        fn_1_184A0(&s->base, 0);
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

extern f64 lbl_1_rodata_868;
void fn_1_22910(M781SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / lbl_1_rodata_868, s->camBit);
}

void fn_1_22880(M781SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / lbl_1_rodata_868, s->camBit);
}

void fn_1_22824(M781SHADOW *s, u8 lowRes)
{
    u32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

void fn_1_229A4(M781SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

void fn_1_229E0(M781SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

void fn_1_227FC(M781SHADOW *s)
{
    s->enable = 1;
}

void fn_1_22810(M781SHADOW *s)
{
    s->enable = 0;
}

void fn_1_23FF8(M727INTVEC *v, s32 *volatile first, s32 *volatile last, u8 *tag);

/* Empty virtual slot of the shadow object. */
void fn_1_23408(void)
{
}

/* vector<s32>::operator=(src). */
M727INTVEC *fn_1_23F7C(M727INTVEC *v, M727INTVEC *src)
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
        fn_1_23FF8(v, first, last, tp);
    }
    return v;
}

extern volatile u8 lbl_1_bss_ACC;
extern volatile u8 lbl_1_bss_ACD;
extern void *OpNew(u32 size);
typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;
extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void);
extern u8 lbl_1_data_13FC[];
extern u8 lbl_1_data_1419[];
extern u8 lbl_1_data_1433[];

/* vector<s32>::insert(pos, first, last) (two copies, each with its own iterator tag byte). */
#pragma cplusplus on
extern "C" void fn_1_2358C(M708INTVEC *v, s32 *volatile pos, M708IT *first, M708IT *last, u8 *tag)
{
    M708IT fc;
    M708IT lc;
    M708IT f1;
    M708IT l1;
    M708IT f2;
    M708IT l2;
    M708IT l3;
    M708IT f3;
    u32 volatile tailv;
    u32 volatile newc;
    s32 **volatile pdb4;
    M708INTVEC *volatile vb0;
    s32 *volatile nb2;
    s32 *volatile nbv;
    s32 *volatile ta4;
    s32 *volatile lim;
    s32 *volatile d9c;
    s32 *volatile s98;
    s32 *volatile d94;
    M708IT *volatile pfc;
    M708IT *volatile p8c;
    M708IT *volatile p88;
    u32 volatile q84;
    u32 volatile q80;
    u32 volatile q7c;
    u32 volatile q78;
    M708INTVEC *volatile vv74;
    u32 volatile m70;
    u32 volatile m6c;
    u32 volatile m68;
    M708INTVEC *volatile vc64;
    u32 volatile cap60;
    s32 **volatile pd5c;
    s32 *volatile end58;
    s32 volatile e54;
    s32 volatile e50;
    s32 volatile e4c;
    s32 **volatile pd48;
    s32 *volatile old44;
    s32 **volatile pd40;
    M708INTVEC *volatile vc3c;
    M708INTVEC *volatile vc38;
    u32 volatile ct34;
    M708INTVEC *volatile v30;
    s32 **volatile pd2c;
    s32 **volatile pd28;
    s32 **volatile pd24;
    s32 volatile g20;
    s32 volatile g1c;
    s32 volatile g18;
    M708INTVEC *volatile vc14;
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
    s32 *old;
    u32 cap;
    s32 *s2;
    s32 *dstb;
    s32 *d2;
    s32 *s2b;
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
            fprintf(&__files[2], (char *)lbl_1_data_13FC);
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
                b11 = lbl_1_bss_ACC;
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
            nbv = (s32 *)OpNew(cap * 4);
            if (nbv == 0) {
                fprintf(&__files[2], (char *)lbl_1_data_1419);
                fn_800F6464();
            }
            nb2 = nbv;
            *pdb4 = nb2;
            if (old != 0) {
                pd2c = &v->data;
                ta4 = *pd2c;
                d2 = ta4;
                s2 = old;
                while (s2 < old + head) {
                    *d2 = *s2;
                    s2++;
                    d2++;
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
                OpDelete(old);
            }
            pd24 = &v->data;
            dstb = *pd24 + head;
            l2 = *last;
            f2 = *first;
            goto cond2;
            while (1) {
                bf = lbl_1_bss_ACC;
                be = bf;
                g20 = *f2.p;
                g1c = g20;
                g18 = g1c;
                *dstb = g18;
                f2.p++;
                dstb++;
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

extern "C" void fn_1_23A84(M708INTVEC *v, s32 *volatile pos, M708IT *first, M708IT *last, u8 *tag)
{
    M708IT fc;
    M708IT lc;
    M708IT f1;
    M708IT l1;
    M708IT f2;
    M708IT l2;
    M708IT l3;
    M708IT f3;
    u32 volatile tailv;
    u32 volatile newc;
    s32 **volatile pdb4;
    M708INTVEC *volatile vb0;
    s32 *volatile nb2;
    s32 *volatile nbv;
    s32 *volatile ta4;
    s32 *volatile lim;
    s32 *volatile d9c;
    s32 *volatile s98;
    s32 *volatile d94;
    M708IT *volatile pfc;
    M708IT *volatile p8c;
    M708IT *volatile p88;
    u32 volatile q84;
    u32 volatile q80;
    u32 volatile q7c;
    u32 volatile q78;
    M708INTVEC *volatile vv74;
    u32 volatile m70;
    u32 volatile m6c;
    u32 volatile m68;
    M708INTVEC *volatile vc64;
    u32 volatile cap60;
    s32 **volatile pd5c;
    s32 *volatile end58;
    s32 volatile e54;
    s32 volatile e50;
    s32 volatile e4c;
    s32 **volatile pd48;
    s32 *volatile old44;
    s32 **volatile pd40;
    M708INTVEC *volatile vc3c;
    M708INTVEC *volatile vc38;
    u32 volatile ct34;
    M708INTVEC *volatile v30;
    s32 **volatile pd2c;
    s32 **volatile pd28;
    s32 **volatile pd24;
    s32 volatile g20;
    s32 volatile g1c;
    s32 volatile g18;
    M708INTVEC *volatile vc14;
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
    s32 *old;
    u32 cap;
    s32 *s2;
    s32 *dstb;
    s32 *d2;
    s32 *s2b;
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
            fprintf(&__files[2], (char *)lbl_1_data_13FC);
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
                b11 = lbl_1_bss_ACD;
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
            nbv = (s32 *)OpNew(cap * 4);
            if (nbv == 0) {
                fprintf(&__files[2], (char *)lbl_1_data_1419);
                fn_800F6464();
            }
            nb2 = nbv;
            *pdb4 = nb2;
            if (old != 0) {
                pd2c = &v->data;
                ta4 = *pd2c;
                d2 = ta4;
                s2 = old;
                while (s2 < old + head) {
                    *d2 = *s2;
                    s2++;
                    d2++;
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
                OpDelete(old);
            }
            pd24 = &v->data;
            dstb = *pd24 + head;
            l2 = *last;
            f2 = *first;
            goto cond2;
            while (1) {
                bf = lbl_1_bss_ACD;
                be = bf;
                g20 = *f2.p;
                g1c = g20;
                g18 = g1c;
                *dstb = g18;
                f2.p++;
                dstb++;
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

/* vector<s32>::assign(first, last). */
void fn_1_23FF8(M727INTVEC *v, s32 *volatile first, s32 *volatile last, u8 *tag)
{
    M727INTVEC *volatile vc;
    s32 *volatile t38;
    u32 volatile n1;
    u32 volatile n2;
    u32 volatile n3;
    u32 volatile ct;
    M727INTVEC *volatile vv;
    u32 volatile m1;
    u32 volatile m2;
    u32 volatile m3;
    M727INTVEC *volatile vp;
    u8 volatile junk;
    u8 volatile junk2;
    u32 n;
    void *d;
    s32 *src;
    s32 **pd4;
    s32 *nbuf;
    M727INTVEC *pv;
    s32 **pd;
    s32 **pd2;
    s32 **pd3;
    M727INTVEC *pv2;
    M727INTVEC *pv3;
    s32 **pd5;
    s32 *p17;
    s32 *dst;

    junk2 = junk;
    n1 = last - first;
    n2 = n1;
    n3 = n2;
    n = n3;
    pv = v;
    ct = pv->unk0;
    if (n > ct) {
        vv = v;
        m1 = 0x3FFFFFFF;
        m2 = m1;
        m3 = m2;
        if (n > m3) {
            fprintf(&__files[2], (char *)lbl_1_data_1433);
            fn_800F6464();
        }
        v->count = 0;
        pd = &v->data;
        if (*pd != 0) {
            pd2 = &v->data;
            d = *pd2;
            OpDelete(d);
            pd3 = &v->data;
            *pd3 = 0;
            pv2 = v;
            pv2->unk0 = 0;
        }
        pd4 = &v->data;
        vp = v;
        vc = vp;
        nbuf = OpNew(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_1419);
            fn_800F6464();
        }
        p17 = nbuf;
        *pd4 = p17;
        pv3 = v;
        pv3->unk0 = n;
    }
    pd5 = &v->data;
    t38 = *pd5;
    dst = t38;
    src = first;
    while (src < last) {
        *dst = *src;
        src++;
        dst++;
    }
    v->count = n;
}


/* ===== Score box wrapper ===== */

extern u8 lbl_1_data_1450[];

/* Wraps an MgScoreBox: id, size and the four edge coordinates derived from the requested centre. */
typedef struct M727ScoreBox_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ s16 id;
    /* 0x08 */ s32 num; /* number of characters of a multi-character box */
    /* 0x0C */ s32 width;
    /* 0x10 */ s32 height;
    /* 0x14 */ s32 left;
    /* 0x18 */ s32 right;
    /* 0x1C */ s32 top;
    /* 0x20 */ s32 bottom;
    /* 0x24 */ f32 posX;
    /* 0x28 */ f32 posY;
} M727SCOREBOX;

#pragma dont_inline on
void fn_1_2493C(M727SCOREBOX *b, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v + b->width / 2;
    }
    b->left = r;
}

void fn_1_24978(M727SCOREBOX *b, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v - b->width / 2 + 2;
    }
    b->right = r;
}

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

#pragma dont_inline off
void fn_1_249B8(M741SCOREBOX *this, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = this->h / 2 - 4;
        r = x + r;
    }
    this->lim[2] = r;
}
#pragma dont_inline on

void fn_1_249F8(M727SCOREBOX *b, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v - b->height / 2 + 5;
    }
    b->bottom = r;
}

void fn_1_248D4(M727SCOREBOX *b, s32 volatile left, s32 volatile right, s32 volatile top, s32 volatile bottom)
{
    fn_1_2493C(b, left);
    fn_1_24978(b, right);
    fn_1_249B8(b, top);
    fn_1_249F8(b, bottom);
}

void fn_1_24A38(M727SCOREBOX *b, s32 volatile unused)
{
    MgScoreBoxCharColorSet((s16)b->id, (s16)*(s32 volatile *)&unused);
}

extern f32 lbl_1_rodata_878;
void fn_1_24A78(M727SCOREBOX *b, f32 tp)
{
    MgScoreBoxTPLvlSet((s16)b->id, tp);
    MgScoreBoxDispSet((s16)b->id, (u8)(tp > lbl_1_rodata_878));
}

/* Resets the transparency, edges and position of a freshly created box. */
void fn_1_243E8(M727SCOREBOX *b)
{
    fn_1_24A78(b, lbl_1_rodata_878);
    fn_1_248D4(b, 0x10, 0x230, 0x28, 0x1B8);
    b->posX = lbl_1_rodata_878;
    b->posY = lbl_1_rodata_878;
    MgScoreBoxPosSet((s16)b->id, lbl_1_rodata_878, lbl_1_rodata_878);
}

#pragma dont_inline reset
M727SCOREBOX *fn_1_24194(M727SCOREBOX *b, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    b->vtbl = lbl_1_data_1450;
    b->id = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    b->num = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    b->width = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    b->height = h3;
    fn_1_243E8(b);
    return b;
}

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
M727SCOREBOX *fn_1_24250(M727SCOREBOX *b, s32 w, s32 volatile unused, s32 volatile charNo)
{
    b->vtbl = lbl_1_data_1450;
    b->id = MgScoreBoxCreateChar(w + 0x2F, 0x30, charNo);
    b->num = 1;
    b->width = M782Box_Clamp((w + 0x3E) & ~0xF);
    b->height = 0x30;
    fn_1_243E8(b);
    return b;
}

M741SCOREBOX *fn_1_24304(M741SCOREBOX *this, s32 w, s32 unused, u8 *volatile chars, s32 n)
{
    s32 f2;
    s32 f3;
    u32 bw;
    u32 bw3;
    u32 bw4;

    this->vtbl = lbl_1_data_1450;
    f2 = (n <= 0) ? 0 : n * 0x22 + 5;
    this->box = MgScoreBoxCreateCharMulti(w + f2 + 8, 0x30, (s16)n, chars);
    this->f8 = n;
    f3 = (n <= 0) ? 0 : n * 0x22 + 5;
    bw = (w + f3 + 0x17) & ~0xF;
    bw3 = (bw < 0x30) ? 0x30 : bw;
    bw4 = bw3;
    this->w = bw4;
    this->h = 0x30;
    fn_1_243E8((M727SCOREBOX *)this);
    return this;
}

M727SCOREBOX *fn_1_24480(M727SCOREBOX *b, s16 volatile del)
{
    if (b != 0) {
        b->vtbl = lbl_1_data_1450;
        MgScoreBoxKill((s16)b->id);
        if (del > 0) {
            OpDelete(b);
        }
    }
    return b;
}

f32 fn_1_244E4(M727SCOREBOX *b)
{
    return b->posY;
}struct ScoreBox {
    void *vtable;
    s16 window;
    s32 count;
    s32 width;
    s32 height;
    u8 pad14[0x10];
    f32 x;
};


inline s32 iconWidth(s32 count) { return count <= 0 ? 0 : count * 34 + 5; }
inline s32 iconsOf(s32 count) { return iconWidth(count); }
#pragma cplusplus on
extern "C" f32 fn_1_244EC(ScoreBox *self)
{
    return self->x - (f32)(self->width / 2) + (f32)(self->count <= 0 ? 8 : iconsOf(self->count));
}

/* Width left for the text after the face icons. */
extern "C" s32 fn_1_24610(ScoreBox *self)
{
    return self->width - (self->count <= 0 ? 16 : iconsOf(self->count) + 8);
}
#pragma cplusplus reset

f32 fn_1_245B8(M741SCOREBOX *this)
{
    return this->x + (this->w / 2) - 8.0f;
}typedef struct M727SBox_s M727SBOX;

struct M727SBox_s {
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


void fn_1_24680(M727SBOX *this, f32 x, f32 y)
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

    if (this->ax < 0) {
        a = x;
    } else {
        a = (f32)this->ax;
    }
    minX = a;
    if (this->bx < 0) {
        b = x;
    } else {
        b = (f32)this->bx;
    }
    maxX = b;
    if (this->ay < 0) {
        c = y;
    } else {
        c = (f32)this->ay;
    }
    minY = c;
    if (this->by < 0) {
        d = y;
    } else {
        d = (f32)this->by;
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    this->posX = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    this->posY = ny;
    MgScoreBoxPosSet((s16)this->gid, this->posX, this->posY);
}
