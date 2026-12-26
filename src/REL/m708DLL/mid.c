#include "REL/m708dll.h"

extern f32 lbl_1_rodata_838;
extern f64 lbl_1_rodata_8C0;
extern volatile u8 lbl_1_bss_AB0;
extern volatile u8 lbl_1_bss_AB1;
extern volatile u8 lbl_1_bss_AB2;
extern volatile u8 lbl_1_bss_AB3;
extern volatile u8 lbl_1_bss_AB4;
extern volatile u8 lbl_1_bss_AB5;
extern volatile u8 lbl_1_bss_ABC;
extern volatile u8 lbl_1_bss_ABD;
extern f64 lbl_1_rodata_8C8;

#pragma dont_inline off
/* Picks an up vector that is not parallel to dir. */
Vec *fn_1_1F944(const Vec *dir, Vec *up)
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
f32 fn_1_1F9E0(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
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
#pragma dont_inline reset
M708SBOX *fn_1_21B00(M708SBOX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1450;
        MgScoreBoxKill((s16)thisP->gid);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
f32 fn_1_21B64(M708SBOX *thisP)
{
    return thisP->posY;
}
#pragma dont_inline off
/* Width of the face column: n faces of 0x22 pixels plus a 5 pixel margin. */
static inline s32 M708SBoxFaceW(s32 n)
{
    return (n <= 0) ? 0 : n * 0x22 + 5;
}
f32 fn_1_21B6C(M708SBOX *thisP)
{
    return (thisP->posX - (f32)(thisP->w / 2)) + (f32)((thisP->visible <= 0) ? 8 : M708SBoxFaceW(thisP->visible));
}
#pragma dont_inline reset
/* Right end of the content: box x plus half the width minus 8. */
f32 fn_1_21C38(M708SBOX *thisP)
{
    return thisP->posX + (thisP->w / 2) - lbl_1_rodata_888;
}
/* Width left for rows after the header: w minus (16 if no rows, else 8 + 34 per row + 5). */
s32 fn_1_21C90(M708SBOX *thisP)
{
    s32 n;
    s32 off;
    s32 t;
    s32 t2;
    s32 t3;

    if (thisP->visible <= 0) {
        off = 0x10;
    } else {
        n = thisP->visible;
        if (n <= 0) {
            t = 0;
        } else {
            t = n * 0x22 + 5;
        }
        t2 = t;
        t3 = t2;
        off = t3 + 8;
    }
    return thisP->w - off;
}
/* Moves the box to (x, y), clamped to the four pixel limits (a limit < 0 means unbounded). */
void fn_1_21D00(M708SBOX *thisP, f32 x, f32 y)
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

    if (thisP->ax < 0) {
        a = x;
    } else {
        a = (f32)thisP->ax;
    }
    minX = a;
    if (thisP->bx < 0) {
        b = x;
    } else {
        b = (f32)thisP->bx;
    }
    maxX = b;
    if (thisP->ay < 0) {
        c = y;
    } else {
        c = (f32)thisP->ay;
    }
    minY = c;
    if (thisP->by < 0) {
        d = y;
    } else {
        d = (f32)thisP->by;
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    thisP->posX = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    thisP->posY = ny;
    MgScoreBoxPosSet((s16)thisP->gid, thisP->posX, thisP->posY);
}
void fn_1_220B8(M708SBOX *thisP, s32 color)
{
    MgScoreBoxCharColorSet((s16)thisP->gid, (s16)*(s32 volatile *)&color);
}
#pragma dont_inline on
void fn_1_220F8(M708SBOX *thisP, f32 level)
{
    MgScoreBoxTPLvlSet((s16)(s32)thisP->gid, level);
    MgScoreBoxDispSet((s16)(s32)thisP->gid, (u8)(level > lbl_1_rodata_878));
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_21FBC(M708SBOX *thisP, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v + thisP->w / 2;
    }
    thisP->ax = r;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_21FF8(M708SBOX *thisP, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v - thisP->w / 2 + 2;
    }
    thisP->bx = r;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_22038(M708SBOX *thisP, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = thisP->h / 2 - 4;
        r = v + r;
    }
    thisP->ay = r;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_22078(M708SBOX *thisP, s32 v)
{
    s32 r;

    if (v < 0) {
        r = -1;
    } else {
        r = v - thisP->h / 2 + 5;
    }
    thisP->by = r;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_21F54(M708SBOX *thisP, s32 a, s32 b, s32 c, s32 d)
{
    fn_1_21FBC(thisP, a);
    fn_1_21FF8(thisP, b);
    fn_1_22038(thisP, c);
    fn_1_22078(thisP, d);
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_21A68(M708SBOX *thisP)
{
    fn_1_220F8(thisP, lbl_1_rodata_878);
    fn_1_21F54(thisP, 0x10, 0x230, 0x28, 0x1B8);
    thisP->posX = lbl_1_rodata_878;
    thisP->posY = lbl_1_rodata_878;
    MgScoreBoxPosSet((s16)(s32)thisP->gid, lbl_1_rodata_878, lbl_1_rodata_878);
}
#pragma dont_inline reset
#pragma dont_inline on
/* Score box ctor: the box is 0x10 wider than asked; size is rounded up to 16 with a 0x30 minimum. */
M708SBOX *fn_1_21814(M708SBOX *thisP, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    thisP->vtbl = lbl_1_data_1450;
    thisP->gid = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    thisP->visible = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    thisP->w = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    thisP->h = h3;
    fn_1_21A68(thisP);
    return thisP;
}
M708SBOX *fn_1_218D0(M708SBOX *thisP, s32 n, s32 unused, s32 charNo)
{
    u32 w;

    thisP->vtbl = lbl_1_data_1450;
    thisP->gid = MgScoreBoxCreateChar(n + 0x2F, 0x30, charNo);
    thisP->visible = 1;
    w = ((u32)((n + 0x3E) & ~0xF) < 0x30) ? 0x30 : ((n + 0x3E) & ~0xF);
    thisP->w = w;
    thisP->h = 0x30;
    fn_1_21A68(thisP);
    return thisP;
}
/* Score box ctor with several character faces (n faces of 0x22 pixels plus a 5 pixel margin before the content). */
M708SBOX *fn_1_21984(M708SBOX *thisP, s32 w, s32 unused, u8 *volatile chars, s32 n)
{
    s32 f2;
    s32 f3;
    u32 bw;
    u32 bw3;
    u32 bw4;

    thisP->vtbl = lbl_1_data_1450;
    f2 = (n <= 0) ? 0 : n * 0x22 + 5;
    thisP->gid = MgScoreBoxCreateCharMulti(w + f2 + 8, 0x30, (s16)n, chars);
    thisP->visible = n;
    f3 = (n <= 0) ? 0 : n * 0x22 + 5;
    bw = (w + f3 + 0x17) & ~0xF;
    bw3 = (bw < 0x30) ? 0x30 : bw;
    bw4 = bw3;
    thisP->w = bw4;
    thisP->h = 0x30;
    fn_1_21A68(thisP);
    return thisP;
}
M708SBROW *fn_1_222DC(M708SBROW *thisP, s32 n, s32 charNo, s32 *ids)
{
    M708PAIRVEC *pv;
    M708PAIRVEC *pv2;

    fn_1_1619C(&thisP->base, 0x3EC);
    fn_1_218D0(&thisP->box, n * 0x18, 0x30, charNo);
    thisP->base.vtbl = (void **)lbl_1_data_1460;
    thisP->box.vtbl = lbl_1_data_1460 + 0x10;
    pv2 = &thisP->pairs;
    pv = pv2;
    pv->cap = 0;
    pv->count = 0;
    pv->data = NULL;
    thisP->n = n;
    fn_1_22464(thisP, n, ids);
    return thisP;
}
/* Builds the row: two prototype records (ids from the table or 0xBA000E/F), reserve, clear, then n copies. */
void fn_1_22464(M708SBROW *thisP, s32 n, s32 *ids)
{
    M708SPRPAIR proto;
    M708SPRPAIR *p;
    s32 idA;
    s32 idB;
    s32 i;

    thisP->f4C = 0;
    p = &proto;
    if (ids == 0) {
        idA = 0xBA000E;
    } else {
        idA = ids[0];
    }
    fn_1_24168(&p->a, idA, 0);
    if (ids == 0) {
        idB = 0xBA000F;
    } else {
        idB = ids[1];
    }
    fn_1_24168(&p->b, idB, 1);
    fn_1_24824(&proto.a, lbl_1_rodata_890);
    fn_1_2483C(&proto.a, lbl_1_rodata_894, lbl_1_rodata_894);
    fn_1_2368C(&thisP->pairs, n);
    fn_1_238D8(&thisP->pairs);
    for (i = 0; i < n; i++) {
        M708SPRPAIR **pd = &thisP->pairs.data;
        M708SPRPAIR *pos = *pd + thisP->pairs.count;

        fn_1_22D4C(&thisP->pairs, pos, 1, &proto);
    }
    fn_1_24544(&proto.b, -1);
    fn_1_24544(&proto.a, -1);
}
/* Lays the row out at (x, y): moves the box, then spaces the record pairs along it. */
void fn_1_22A30(M708SBROW *thisP, f32 volatile x, f32 volatile y)
{
    f32 top;
    f32 half;
    f32 cur;
    M708SPRPAIR *it;
    M708SPRPAIR *end;
    M708SPRPAIR *begin;
    M708SPRPAIR *end2;
    M708SPRPAIR **pd;
    M708SPRPAIR **pd2;

    fn_1_21D00(&thisP->box, x, y);
    top = fn_1_21B64(&thisP->box);
    half = (f32)((fn_1_21C90(&thisP->box) - thisP->n * 0x18) / 2.0);
    pd = &thisP->pairs.data;
    begin = *pd;
    it = begin;
    pd2 = &thisP->pairs.data;
    end2 = *pd2 + thisP->pairs.count;
    end = end2;
    cur = lbl_1_rodata_8A8 + (half + fn_1_21B6C(&thisP->box));
    while (it != end) {
        fn_1_2480C(&it->a, cur, top);
        fn_1_2480C(&it->b, cur, top);
        fn_1_24818(&it->a, lbl_1_rodata_8AC, lbl_1_rodata_8AC);
        fn_1_24818(&it->b, lbl_1_rodata_8AC, lbl_1_rodata_8AC);
        it++;
        cur += lbl_1_rodata_8AC;
    }
}
/* vector<pair of records>::reserve(n): copy-constructs into a new buffer, swaps, destroys the old one. */
void fn_1_2368C(M708PAIRVEC *v, u32 n)
{
    M708PAIRVEC tmp;
    M708PAIRVEC *volatile o1;
    M708PAIRVEC *volatile ptmp;
    M708SPRPAIR *volatile nb;
    M708SPRPAIR *volatile s0;
    M708SPRPAIR *volatile s3;
    void *volatile dl;
    M708SPRPAIR *volatile w1;
    s32 volatile w2;
    s32 volatile w0;
    u32 volatile cs;
    M708PAIRVEC *volatile vs;
    u32 volatile m1c;
    u32 volatile m18;
    u32 volatile m14;
    M708PAIRVEC *volatile o0;
    M708SPRPAIR *volatile t0;
    M708SPRPAIR *volatile e0;
    M708SPRPAIR *nbuf;
    M708SPRPAIR *s1;
    M708SPRPAIR *begin;
    M708PAIRVEC *vc;
    s32 *pc;
    M708SPRPAIR *src;
    M708SPRPAIR **pd0;
    M708SPRPAIR **pd1;
    M708SPRPAIR *dd;
    M708SPRPAIR *dst;
    M708SPRPAIR *s2;
    M708SPRPAIR *end;
    M708SPRPAIR *it;

    vc = v;
    cs = vc->cap;
    if (n > cs) {
        vs = v;
        m1c = 0x1999999;
        m18 = m1c;
        m14 = m18;
        if (n > m14) {
            fprintf(&__files[2], lbl_1_data_14B3);
            fn_800F6464();
        }
        o0 = v;
        o1 = o0;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        ptmp = &tmp;
        nbuf = OpNew(n * sizeof(M708SPRPAIR));
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_1499);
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
                fn_1_24330(&s2->a, &src->a);
                fn_1_24330(&s2->b, &src->b);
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
                fn_1_24544(&dd->b, -1);
                fn_1_24544(&dd->a, -1);
            }
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}
#pragma dont_inline off
static inline M708SPRPAIR *M708SprPair_dtor(M708SPRPAIR *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_24544(&thisP->b, -1);
        fn_1_24544(&thisP->a, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
/* vector<pair of records>::clear: destroys the elements back to front. */
void fn_1_238D8(M708PAIRVEC *v)
{
    M708SPRPAIR *dd;
    M708SPRPAIR *it;
    M708SPRPAIR *begin;
    M708SPRPAIR **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M708SprPair_dtor(dd, -1);
    }
    v->count = 0;
}
#pragma dont_inline reset
/* Record assignment operator (plain field copy, no draw queue registration). */
#define M708SprQ_Assign(D, S) \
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
#define M708_PAIR_CONSTRUCT(DST, SRC, T0, T1, T2, T3)                                                                  \
    T0 = (DST);                                                                                                        \
    if ((T1 = T0) != 0) {                                                                                              \
        T2 = T1;                                                                                                       \
        fn_1_24330(&T2->a, &(SRC)->a);                                                                                 \
        fn_1_24330(&T2->b, &(SRC)->b);                                                                                 \
        T3 = T2;                                                                                                       \
        T1 = T3;                                                                                                       \
    }

/* vector<pair of records>::insert(pos, n, value): shifts the tail up (or grows the buffer) and fills n copies of value. */
void fn_1_22D4C(M708PAIRVEC *v, M708SPRPAIR *pos, u32 n, M708SPRPAIR *volatile value)
{
    M708PAIRVEC tmp;
    u32 volatile after;
    M708SPRPAIR *volatile it0;
    u32 volatile nc;
    M708SPRPAIR *volatile eb8;
    u32 volatile fill;
    M708PAIRVEC *volatile o1;
    void *volatile n0v;
    void *volatile dl;
    void *volatile n1v;
    M708SPRPAIR *volatile s0;
    M708SPRPAIR *volatile s1;
    M708SPRPAIR *volatile s3;
    M708SPRPAIR *volatile s2;
    M708SPRPAIR *volatile s4;
    M708SPRPAIR *volatile s5;
    M708SPRPAIR *volatile s7;
    M708SPRPAIR *volatile s6;
    M708SPRPAIR *volatile s8;
    M708SPRPAIR *volatile s9;
    M708SPRPAIR *volatile s11;
    M708SPRPAIR *volatile s10;
    M708SPRPAIR *volatile it1;
    M708SPRPAIR *volatile e30;
    M708SPRPAIR *volatile s12;
    M708SPRPAIR *volatile s13;
    M708SPRPAIR *volatile s15;
    M708SPRPAIR *volatile s14;
    M708SPRPAIR *volatile s16;
    M708SPRPAIR *volatile s17;
    M708SPRPAIR *volatile s19;
    M708SPRPAIR *volatile s18;
    M708SPRPAIR *volatile s20;
    M708SPRPAIR *volatile s21;
    M708SPRPAIR *volatile s23;
    M708SPRPAIR *volatile s22;
    M708SPRPAIR *volatile cl0;
    M708SPRPAIR *volatile bg;
    void *volatile dl2;
    void *volatile w1;
    s32 volatile w2;
    M708SPRPAIR *volatile dd;
    s32 volatile w0;
    M708PAIRVEC *volatile v4c;
    u32 volatile m48;
    u32 volatile m44;
    u32 volatile m40;
    M708PAIRVEC *volatile v3c;
    u32 volatile cs;
    M708SPRPAIR **volatile p34;
    M708SPRPAIR *volatile e38;
    M708PAIRVEC *volatile o0;
    M708PAIRVEC *volatile o2;
    M708PAIRVEC *volatile v30;
    u32 volatile c2c;
    s32 *volatile pc;
    M708SPRPAIR **volatile pd0;
    M708SPRPAIR *volatile t0;
    M708SPRPAIR **volatile pd1;
    M708SPRPAIR *volatile t1;
    M708SPRPAIR *src;
    M708SPRPAIR *end;
    M708SPRPAIR *dst;
    M708SPRPAIR *p;
    M708SPRPAIR *q;
    M708SPRPAIR *q2;
    M708SPRPAIR *fp;
    M708SPRPAIR *vl;
    M708SPRPAIR *to;
    M708SPRPAIR *from;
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
    if (n > maxn || (u32)v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_147C);
        fn_800F6464();
    }
    v3c = v;
    cs = v3c->cap;
    if ((u32)v->count + n <= cs) {
        p34 = &v->data;
        e38 = *p34 + v->count;
        end = e38;
        after = end - pos;
        vl = value;
        if (n > after) {
            p = end;
            while (n > after) {
                M708_PAIR_CONSTRUCT(p, value, s0, s1, s2, s3)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                M708_PAIR_CONSTRUCT(p, q, s4, s5, s6, s7)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            it0 = end;
            while (q2 < end) {
                M708_PAIR_CONSTRUCT(it0, q2, s8, s9, s10, s11)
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
                M708SprQ_Assign(&to->a, &from->a);
                M708SprQ_Assign(&to->b, &from->b);
            }
        }
        fill = n;
        fp = pos;
        while (fill != 0) {
            M708SprQ_Assign(&fp->a, &vl->a);
            M708SprQ_Assign(&fp->b, &vl->b);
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
        if ((u32)o2->cap != 0) {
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
        n1v = OpNew(cap * sizeof(M708SPRPAIR));
        if (n1v == 0) {
            fprintf(&__files[2], lbl_1_data_1499);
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
            M708_PAIR_CONSTRUCT(dst, src, s12, s13, s14, s15)
            src++;
            dst++;
            tmp.count++;
        }
        while (n != 0) {
            M708_PAIR_CONSTRUCT(dst, value, s16, s17, s18, s19)
            dst++;
            n--;
            tmp.count++;
        }
        while (src < eb8) {
            M708_PAIR_CONSTRUCT(dst, src, s20, s21, s22, s23)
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
                fn_1_24544(&dd->b, -1);
                fn_1_24544(&dd->a, -1);
            }
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dl2 = tmp.data;
            OpDelete(dl2);
        }
    }
}
/* Job r1p5: shadow wrapper. */
void fn_1_20BAC(M708INTVEC *self)
{
    M708INTVEC *s = self;

    s->unk0 = 0;
    s->count = 0;
    s->data = 0;
}
void fn_1_20BDC(M708INTVEC *self)
{
    M708INTVEC *s = self;

    s->unk0 = 0;
    s->count = 0;
    s->data = 0;
}
#pragma dont_inline off
/* out -= target style helpers: PSVECSubtract(target, out, out) returning out. */
static inline Vec *M708VecSubSelf(Vec *target, Vec *out)
{
    PSVECSubtract(target, out, out);
    return out;
}
static inline void M708VecSubSelf2(Vec *target, Vec *out)
{
    Vec *r = M708VecSubSelf(target, out);

    (void)r; // MATCH HACK
}
/* MATCH HACK */
static inline f32 M708ShadowDist(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov)
{
    f32 dist;

    dist = extent / tan(fov);
    PSVECScale(dir, out, dist);
    M708VecSubSelf2(target, out);
    return dist;
}
/* Builds a shadow camera looking at target from along dir. */
void fn_1_1FA84(s32 camBit, const Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg)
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
    fn_1_1F944(dir, &up);
    dist = M708ShadowDist(&pos, &n, target, extent, fov);
    near = dist - range;
    far = dist + range;
    Hu3DShadowMultiCreate(fovDeg, near, far, camBit);
    Hu3DShadowMultiPosSet(&pos, &up, target, camBit);
    Hu3DShadowMultiSizeSet(0x1E0, camBit);
    Hu3DShadowMultiTPLvlSet(lbl_1_rodata_858, camBit);
}
#pragma dont_inline reset
/* Shadow wrapper constructor: viewport defaults, one shadow camera for the camera bit, a value list per camera. */
#pragma dont_inline off
/* vector<s32>::clear (trivial element type). */
static inline void M708IntVecClear(M708INTVEC *v)
{
    v->count = 0;
}
/* Reference to the buffer pointer. */
static inline s32 **M708IntVecData(M708INTVEC *v)
{
    return &v->data;
}
/* vector<s32>::end */
static inline s32 *M708IntVecEnd(M708INTVEC *v)
{
    return *M708IntVecData(v) + v->count;
}
void *Shadow_ctor(M708SHADOW *s, s32 camBit, Vec *dir, f32 fovDeg)
{
    M708VPORT *cfg;
    s32 i;

    fn_1_1619C(&s->base, 0x3E9);
    s->base.vtbl = (void **)lbl_1_data_13EC;
    Vport_Default(&s->cfg);
    s->camBit = camBit;
    s->enable = 1;
    __construct_array(s->slotA, fn_1_20BDC, fn_1_6414, 0xC, 0x10);
    __construct_array(s->slotB, fn_1_20BAC, fn_1_D450, 0xC, 0x10);
    cfg = &s->cfg;
    cfg->mLeft = cfg->mRight = cfg->mTop = cfg->mBottom = lbl_1_rodata_85C;
    cfg->fov = lbl_1_rodata_840 * fovDeg / lbl_1_rodata_850;
    PSVECNormalize(dir, &s->dir);
    Hu3DShadowMultiCreate(lbl_1_rodata_850 * (cfg->fov / lbl_1_rodata_840), lbl_1_rodata_860, lbl_1_rodata_83C, camBit);
    Hu3DShadowMultiSizeSet(0x1E0, camBit);
    Hu3DShadowMultiTPLvlSet(lbl_1_rodata_858, camBit);
    for (i = 0; i < 16; i++) {
        M708IntVecClear(&s->slotA[i]);
        if ((u32)((u16)camBit & (1 << i)) != 0) {
            VecInsert(&s->slotA[i], M708IntVecEnd(&s->slotA[i]), 1, &lbl_1_data_13E8);
        }
        M708IntVecClear(&s->slotB[i]);
    }
    return s;
}
#pragma dont_inline reset
/* Appends val to the list of every camera selected by mask. */
void Shadow_AddCaster(M708SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M708INTVEC *v = &s->slotB[i];
                s32 **pd;
                s32 *p;

                pd = &v->data;
                p = *pd + v->count;
                VecInsert(v, p, 1, &val);
            }
        }
    }
}
/* Shadow wrapper destructor. */
void *Shadow_dtor(M708SHADOW *s, s16 del)
{
    if (s != 0) {
        s->base.vtbl = (void **)lbl_1_data_13EC;
        __destroy_arr(s->slotB, fn_1_D450, 0xC, 0x10);
        __destroy_arr(s->slotA, fn_1_6414, 0xC, 0x10);
        fn_1_16278(&s->base, 0);
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}
void fn_1_1FF9C(M708SHADOW *s)
{
    s->enable = 1;
}

void fn_1_1FFB0(M708SHADOW *s)
{
    s->enable = 0;
}

/* Low resolution (0xF0) when lowRes is set, else 0x1E0. */
void fn_1_1FFC4(M708SHADOW *s, u8 lowRes)
{
    s32 size;

    if (lowRes) {
        size = 0xF0;
    } else {
        size = 0x1E0;
    }
    Hu3DShadowMultiSizeSet(size, s->camBit);
}

/* rgba: shadow color in rgb, opacity in alpha. */
void fn_1_20020(M708SHADOW *s, u8 *rgba)
{
    Hu3DShadowMultiColSet(rgba[0], rgba[1], rgba[2], s->camBit);
    Hu3DShadowMultiTPLvlSet(rgba[3] / lbl_1_rodata_868, s->camBit);
}

void fn_1_200B0(M708SHADOW *s, u8 r, u8 g, u8 b, u8 a)
{
    Hu3DShadowMultiColSet(r, g, b, s->camBit);
    Hu3DShadowMultiTPLvlSet(a / lbl_1_rodata_868, s->camBit);
}

void fn_1_20144(M708SHADOW *s, f32 tpLvl)
{
    Hu3DShadowMultiTPLvlSet(tpLvl, s->camBit);
}

void fn_1_20180(M708SHADOW *s, Vec *dir)
{
    PSVECNormalize(dir, &s->dir);
}

/* Appends the range [src.begin, src.end) to the slotB array of every camera in mask. */
void fn_1_201B4(M708SHADOW *s, M708INTVEC *src, u16 volatile mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M708INTVEC *v = &s->slotB[i];
                M708IT last;
                M708IT l2;
                M708IT first;
                M708IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M708IT *volatile pl;
                M708IT *volatile pf;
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
                M708IT *plast;
                M708IT *pfirst;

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
                t0 = lbl_1_bss_AB0;
                t0b = t0;
                t2 = lbl_1_bss_AB2;
                t2b = t2;
                t1 = lbl_1_bss_AB1;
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
                fn_1_20C0C(v, ve, pf, pl, ptag);
            }
        }
    }
}
void fn_1_20404(M708SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M708INTVEC *v = &s->slotA[i];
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
void fn_1_204BC(M708SHADOW *s, M708INTVEC *src, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M708INTVEC *v = &s->slotA[i];

                v->count = 0;
                fn_1_215FC(v, src);
            }
        }
    }
}
#pragma dont_inline off
void fn_1_20568(M708SHADOW *s, s32 val, u16 mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                VecInsert(&s->slotA[i], M708IntVecEnd(&s->slotA[i]), 1, &val);
            }
        }
    }
}
#pragma dont_inline reset
/* Appends the range [src.begin, src.end) to the slotA array of every camera in mask. */
void fn_1_2062C(M708SHADOW *s, M708INTVEC *src, u16 volatile mask)
{
    u16 bits = s->camBit & mask;
    s32 i;

    if (bits != 0) {
        for (i = 0; i < 16; i++) {
            if ((u32)(bits & (1 << i)) != 0) {
                M708INTVEC *v = &s->slotA[i];
                M708IT last;
                M708IT l2;
                M708IT first;
                M708IT f2;
                s32 *volatile e1;
                s32 *volatile e2;
                s32 *volatile b1;
                s32 *volatile b2;
                s32 *volatile v1;
                s32 *volatile v2;
                u8 *volatile ptag;
                M708IT *volatile pl;
                M708IT *volatile pf;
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
                M708IT *plast;
                M708IT *pfirst;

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
                t0 = lbl_1_bss_AB3;
                t0b = t0;
                t2 = lbl_1_bss_AB5;
                t2b = t2;
                t1 = lbl_1_bss_AB4;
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
                fn_1_21104(v, ve, pf, pl, ptag);
            }
        }
    }
}

/* Per frame: for every camera bit, gathers the flagB focus nodes of slotA and the slotB entries into one list,
 * lets fn_1_D05C solve the light position, and writes the result into the shadow camera. */
/* Plain vector<s32>::iterator object (a wrapped pointer, kept in memory). */
typedef struct M708PIt_s {
    /* 0x0 */ s32 *p;
} M708PIT;

void fn_1_207CC(M708SHADOW *s)
{
    s32 i;

    if (s->camBit == 0) {
        return;
    }
    for (i = 0; i < 16; i++) {
        if ((u32)(s->camBit & (1 << i)) != 0) {
            M708INTVEC *a = &s->slotA[i];
            M708INTVEC *bv = &s->slotB[i];
            M708LOOK look;
            M708INTVEC list;
            M708IT last;
            M708IT l2;
            M708IT first;
            M708IT f2;
            s32 cnt;
            M708INTVEC *lp1;
            M708INTVEC *lq;
            M708SHBUF *buf;
            f32 fov;
            M708PIT ve;
            M708PIT b;
            M708PIT e;
            M708PIT fp;
            M708PIT lp;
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

                    fn_1_F34C(&list, *e3);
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
                t0 = lbl_1_bss_AB0;
                t0b = t0;
                t2 = lbl_1_bss_AB2;
                t2b = t2;
                t1 = lbl_1_bss_AB1;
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
                fn_1_20C0C(&list, ve.p, pf, pl, ptag);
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
            fov = fn_1_D05C(&look, &s->cfg, (M708VEC *)&list);
            buf = &((M708SHBUF *)Hu3DShadowBuf)[i];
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
void fn_1_20BA8(void)
{
}
/* vector<s32>::insert(pos, first, last) with iterator objects (pointer first). */
#pragma cplusplus on
extern "C" void fn_1_20C0C(M708INTVEC *v, s32 *volatile pos, M708IT *first, M708IT *last, u8 *tag)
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
                b11 = lbl_1_bss_ABC;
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
                bf = lbl_1_bss_ABC;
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

/* vector<s32>::insert(pos, first, last), clone of fn_1_20C0C, with iterator objects (pointer first). */
#pragma cplusplus on
extern "C" void fn_1_21104(M708INTVEC *v, s32 *volatile pos, M708IT *first, M708IT *last, u8 *tag)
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
                b11 = lbl_1_bss_ABD;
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
                bf = lbl_1_bss_ABD;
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
#pragma dont_inline on
void fn_1_21678(M708INTVEC *v, s32 *volatile first, s32 *volatile last, u8 *tag)
{
    M708INTVEC *volatile vc;
    s32 *volatile t38;
    u32 volatile n1;
    u32 volatile n2;
    u32 volatile n3;
    u32 volatile ct;
    M708INTVEC *volatile vv;
    u32 volatile m1;
    u32 volatile m2;
    u32 volatile m3;
    M708INTVEC *volatile vp;
    u8 volatile junk;
    u8 volatile junk2;
    u32 n;
    void *d;
    s32 *src;
    s32 **pd4;
    s32 *nbuf;
    M708INTVEC *pv;
    s32 **pd;
    s32 **pd2;
    s32 **pd3;
    M708INTVEC *pv2;
    M708INTVEC *pv3;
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
#pragma dont_inline reset

/* vector<s32>::operator=(src). */
M708INTVEC *fn_1_215FC(M708INTVEC *v, M708INTVEC *src)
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
        fn_1_21678(v, first, last, tp);
    }
    return v;
}
/* Score row accessors. */
s32 ScoreRow_Count(M708SBROW *row)
{
    return row->f4C;
}
s32 ScoreRow_Done(M708SBROW *row)
{
    return row->f4C >= row->n;
}
#pragma dont_inline off
/* vector<pair of records>::operator[] */
static inline M708SPRPAIR *M708PairAt(M708PAIRVEC *v, s32 n)
{
    M708SPRPAIR **pd = &v->data;

    return *pd + n;
}
#pragma dont_inline reset
/* Score row: advance the lit count by one (clamped to n), toggling the pair sprites in between. */
#pragma dont_inline off
s32 fn_1_227D0(M708SBROW *row)
{
    s32 want = row->f4C + 1;
    s32 n = row->n;
    s32 target;
    s32 delta;
    s32 j;
    s32 i;

    if (want < 0) {
        target = 0;
    } else if (want > n) {
        target = n;
    } else {
        target = want;
    }
    delta = target - row->f4C;
    if (delta > 0) {
        for (i = 0; i < delta; i++) {
            fn_1_2483C(&M708PairAt(&row->pairs, row->f4C + i)->a, lbl_1_rodata_898, lbl_1_rodata_89C);
        }
    } else if (delta < 0) {
        for (j = 1; j <= -delta; j++) {
            fn_1_2483C(&M708PairAt(&row->pairs, row->f4C - j)->a, lbl_1_rodata_894, lbl_1_rodata_89C);
        }
    }
    row->f4C += delta;
    return row->f4C;
}
#pragma dont_inline reset
#pragma dont_inline on
M708SBROW *fn_1_2216C(M708SBROW *thisP, s32 n, s32 *volatile ids)
{
    M708PAIRVEC *v;
    M708PAIRVEC *v2;

    fn_1_1619C(&thisP->base, 0x3EC);
    fn_1_21814(&thisP->box, n * 0x18, 0x30);
    thisP->base.vtbl = (void **)lbl_1_data_1460;
    thisP->box.vtbl = lbl_1_data_1460 + 0x10;
    v = &thisP->pairs;
    v2 = v;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    thisP->n = n;
    fn_1_22464(thisP, n, ids);
    return thisP;
}
/* Score row ctor with several character faces. */
M708SBROW *fn_1_2239C(M708SBROW *thisP, s32 n, s32 volatile unused, u8 *volatile chars, s32 *volatile ids)
{
    M708PAIRVEC *v;
    M708PAIRVEC *v2;

    fn_1_1619C(&thisP->base, 0x3EC);
    fn_1_21984(&thisP->box, n * 0x18, 0x30, (u8 *)unused, (s32)chars);
    thisP->base.vtbl = (void **)lbl_1_data_1460;
    thisP->box.vtbl = lbl_1_data_1460 + 0x10;
    v = &thisP->pairs;
    v2 = v;
    v2->cap = 0;
    v2->count = 0;
    v2->data = NULL;
    thisP->n = n;
    fn_1_22464(thisP, n, ids);
    return thisP;
}
/* Pair dtor: its two sprite records (b is destroyed first). */
M708SPRPAIR *fn_1_22594(M708SPRPAIR *p, s16 del)
{
    if (p != 0) {
        fn_1_24544(&p->b, -1);
        fn_1_24544(&p->a, -1);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
/* Score row dtor. */
M708SBROW *fn_1_225F8(M708SBROW *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->base.vtbl = (void **)lbl_1_data_1460;
        thisP->box.vtbl = lbl_1_data_1460 + 0x10;
        if (&thisP->pairs != 0) {
            if (&thisP->pairs != 0) {
                fn_1_23958(&thisP->pairs, 0);
            }
        }
        fn_1_21B00(&thisP->box, 0);
        fn_1_16278(&thisP->base, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline off
/* Sets the lit count (clamped to 0..n): newly lit pairs fade in, removed ones fade out, over half a second. Returns the new count. */
s32 fn_1_226A4(M708SBROW *thisP, s32 want)
{
    s32 max = thisP->n;
    s32 v;
    s32 d;
    s32 i;
    s32 j;

    if (want < 0) {
        v = 0;
    } else if (want > max) {
        v = max;
    } else {
        v = want;
    }
    d = v - thisP->f4C;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_2483C(&M708PairAt(&thisP->pairs, thisP->f4C + i)->a, lbl_1_rodata_898, lbl_1_rodata_89C);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_2483C(&M708PairAt(&thisP->pairs, thisP->f4C - j)->a, lbl_1_rodata_894, lbl_1_rodata_89C);
        }
    }
    thisP->f4C += d;
    return thisP->f4C;
}
/* One pair less lit (fn_1_226A4 with f4C - 1, spelled out). */
s32 fn_1_22900(M708SBROW *thisP)
{
    s32 want = thisP->f4C - 1;
    s32 max = thisP->n;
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
    d = v - thisP->f4C;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_2483C(&M708PairAt(&thisP->pairs, thisP->f4C + i)->a, lbl_1_rodata_898, lbl_1_rodata_89C);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_2483C(&M708PairAt(&thisP->pairs, thisP->f4C - j)->a, lbl_1_rodata_894, lbl_1_rodata_89C);
        }
    }
    thisP->f4C += d;
    return thisP->f4C;
}
#pragma dont_inline reset
s32 fn_1_22BDC(M708SBROW *thisP)
{
    return thisP->f4C <= 0;
}
void fn_1_22BF0(void)
{
    fn_1_248F4(lbl_1_rodata_898, lbl_1_rodata_8B8);
}
void fn_1_22C28(void)
{
    fn_1_248F4(lbl_1_rodata_894, lbl_1_rodata_8B8);
}
#pragma dont_inline reset
/* Score row update (vtable): box opacity follows the global sprite fade; each lit pair shrinks from scale 4 to 1 as it fades in. */
void fn_1_22C60(M708SBROW *thisP)
{
    s32 i;

    fn_1_220F8(&thisP->box, fn_1_249A8());
    for (i = 0; i < thisP->n; i++) {
        M708SPRPAIR *pair;
        M708SPRQ *rec;
        M708SPRPAIR **pd;
        f32 t;
        f32 sc;
        f32 sc2;

        pd = &thisP->pairs.data;
        pair = *pd + i;
        rec = &pair->a;
        t = fn_1_24698(rec);
        sc = (1.0 - t) * lbl_1_rodata_8C8 + t * lbl_1_rodata_8C0;
        sc2 = sc;

        fn_1_24824(rec, sc2);
    }
}
#pragma dont_inline off
void *fn_1_22224(M708PAIRVEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_23958(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
void *fn_1_22284(M708PAIRVEC *v, s16 del)
{
    if (v != 0) {
        fn_1_23958(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma dont_inline reset
/* vector<pair of records> dtor. */
M708PAIRVEC *fn_1_23958(M708PAIRVEC *v, s16 del)
{
    if (v != 0) {
        M708SPRPAIR *e;
        M708SPRPAIR *first;
        M708SPRPAIR **pd;
        M708SPRPAIR *it;
        M708SPRPAIR **pd3;

        pd = &v->data;
        first = *pd;
        it = first + v->count;
        while (it > first) {
            e = --it;
            if (e != 0) {
                fn_1_24544(&e->b, -1);
                fn_1_24544(&e->a, -1);
            }
        }
        v->count = 0;
        pd3 = &v->data;
        if (*pd3 != 0) {
            M708SPRPAIR **pd2 = &v->data;
            M708SPRPAIR *d = *pd2;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
/* Adjustor thunk: secondary-base entry point that rewinds this and tail calls the primary. */
asm void fn_1_23A1C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_225F8
}
