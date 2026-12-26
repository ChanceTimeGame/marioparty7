#include "dolphin.h"
/* operator new keeps its mangled name (see main.c). */
#define OpNew __nw__FUl
#include "game/mgactor.h"

#pragma auto_inline off

/*
 * Score box helper and the "icon meter" window (n icon slots inside a score box that fill up one by one).
 * Same unit as m741DLL main2.c (score box) and m708DLL mid.c.
 */

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void fn_800F6464(void);

extern s16 MgScoreBoxCreateChar(s16 sizeX, s16 sizeY, s16 charNo);
extern void MgScoreBoxCharColorSet(s16 box, s16 charNo);

/* ---- types shared with tail.c ---- */

typedef struct M745Tween_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 frame;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 a;
    /* 0x10 */ f32 b;
} M745TWEEN; /* size 0x14 */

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
    /* 0x3C */ M745TWEEN tween;
} M745SPRQ; /* size 0x50 */

typedef struct M745Obj_s {
    /* 0x0 */ void *node[2];
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M745OBJ;

/* ---- score box ---- */

/* Score box wrapper (vtable data_BF8): box sprite group, bounds and center. */
typedef struct M745ScoreBox_s {
    /* 0x00 */ void **vtbl;
    /* 0x04 */ s16 box;
    /* 0x08 */ s32 chrNum; /* number of character faces drawn on the left */
    /* 0x0C */ s32 w;
    /* 0x10 */ s32 h;
    /* 0x14 */ s32 lim[4]; /* min x, max x, min y, max y of the center (-1 = free) */
    /* 0x24 */ f32 x;
    /* 0x28 */ f32 y;
} M745SCOREBOX; /* size 0x2C */

/* Width of the character face strip. */
#define M745_CHRW(n) ((n) <= 0 ? 0 : (n) * 0x22 + 5)

/* Icon pair: mark (fades/pops in when the slot is filled) and slot background. */
typedef struct M745Icon_s {
    /* 0x00 */ M745SPRQ mark;
    /* 0x50 */ M745SPRQ slot;
} M745ICON; /* size 0xA0 */

typedef struct M745IconVec_s {
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M745ICON *data;
} M745ICONVEC;

#define M745_ICONVEC_MAX 0x1999999 /* 0xFFFFFFFF / sizeof(M745ICON) */

/* Icon meter window (object type 0x3EC, vtables data_C08 / data_C18). */
typedef struct M745Meter_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ M745SCOREBOX sbox;
    /* 0x3C */ M745ICONVEC icons;
    /* 0x48 */ s32 num;
    /* 0x4C */ s32 filled;
} M745METER; /* size 0x50 */

extern void *lbl_1_data_19C8[];
extern void *lbl_1_data_19D8[];

extern void *OpNew(u32 size);
extern void OpDelete(void *ptr);
extern void *fn_1_261A4(void *obj, s32 type);
extern void *fn_1_26280(void *obj, s16 del);

extern M745SPRQ *fn_1_32630(M745SPRQ *self, s32 dataNum, s32 prio);
extern M745SPRQ *fn_1_327F8(M745SPRQ *self, M745SPRQ *src);
extern M745SPRQ *fn_1_32A0C(M745SPRQ *self, s16 del);
extern f32 fn_1_32B60(M745SPRQ *self);
extern void fn_1_32CD4(M745SPRQ *self, f32 x, f32 y);
extern void fn_1_32CE0(M745SPRQ *self, f32 w, f32 h);
extern void fn_1_32CEC(M745SPRQ *self, f32 scale);
extern void fn_1_32D04(M745SPRQ *self, f32 target, f32 sec);
extern void fn_1_32DBC(f32 target, f32 sec);
extern f32 fn_1_32E70(void);

M745SCOREBOX *fn_1_2FCDC(M745SCOREBOX *self, s32 w, s32 h);
M745SCOREBOX *fn_1_2FD98(M745SCOREBOX *self, s32 w, s32 h, s32 charNo);
M745SCOREBOX *fn_1_2FE4C(M745SCOREBOX *self, s32 w, s32 h, u8 *volatile chrs, s32 chrNum);
void fn_1_2FF30(M745SCOREBOX *self);
M745SCOREBOX *fn_1_2FFC8(M745SCOREBOX *self, s16 del);
f32 fn_1_3002C(M745SCOREBOX *self);
f32 fn_1_30034(M745SCOREBOX *self);
f32 fn_1_30100(M745SCOREBOX *self);
s32 fn_1_30158(M745SCOREBOX *self);
void fn_1_301C8(M745SCOREBOX *self, f32 x, f32 y);
void fn_1_3041C(M745SCOREBOX *self, s32 a, s32 b, s32 c, s32 d);
void fn_1_30484(M745SCOREBOX *self, s32 x);
void fn_1_304C0(M745SCOREBOX *self, s32 x);
void fn_1_30500(M745SCOREBOX *self, s32 x);
void fn_1_30540(M745SCOREBOX *self, s32 x);
void fn_1_30580(M745SCOREBOX *self, s32 color);
void fn_1_305C0(M745SCOREBOX *self, f32 level);
M745METER *fn_1_30634(M745METER *self, s32 num, s32 *ids);
M745ICONVEC *fn_1_306EC(M745ICONVEC *self, s16 del);
M745ICONVEC *fn_1_3074C(M745ICONVEC *self, s16 del);
M745METER *fn_1_307A4(M745METER *self, s32 num, s32 charNo, s32 *ids);
M745METER *fn_1_30864(M745METER *self, s32 num, u8 *chrs, s32 chrNum, s32 *ids);
void fn_1_3092C(M745METER *self, s32 num, s32 *ids);
M745ICON *fn_1_30A5C(M745ICON *self, s16 del);
M745METER *fn_1_30AC0(M745METER *self, s16 del);
s32 fn_1_30B64(M745METER *self);
s32 fn_1_30B6C(M745METER *self, s32 filled);
s32 fn_1_30C98(M745METER *self);
s32 fn_1_30DC8(M745METER *self);
void fn_1_30EF8(M745METER *self, f32 volatile x, f32 volatile y);
BOOL fn_1_31088(M745METER *self);
BOOL fn_1_310A4(M745METER *self);
void fn_1_310B8(void);
void fn_1_310F0(M745METER *self);
void fn_1_31128(M745METER *self);
void fn_1_31214(M745ICONVEC *v, M745ICON *pos, u32 n, M745ICON *volatile value);
void fn_1_31B54(M745ICONVEC *vec, u32 n);
void fn_1_31DA0(M745ICONVEC *vec);
M745ICONVEC *fn_1_31E20(M745ICONVEC *self, s16 del);
void fn_1_31EE4(void);

/* Plain score box of w x h. */
M745SCOREBOX *fn_1_2FCDC(M745SCOREBOX *self, s32 w, s32 h)
{
    u32 w3;
    u32 h3;

    self->vtbl = lbl_1_data_19C8;
    self->box = MgScoreBoxCreate((s16)(w + 0x10), (s16)h);
    self->chrNum = 0;
    w3 = ((u32)((w + 0x1F) & ~0xF) < 0x30) ? 0x30 : ((w + 0x1F) & ~0xF);
    self->w = w3;
    h3 = ((u32)((h + 0xF) & ~0xF) < 0x30) ? 0x30 : ((h + 0xF) & ~0xF);
    self->h = h3;
    fn_1_2FF30(self);
    return self;
}

/* Score box with one character face. */
M745SCOREBOX *fn_1_2FD98(M745SCOREBOX *self, s32 w, s32 h, s32 charNo)
{
    u32 w3;

    self->vtbl = lbl_1_data_19C8;
    self->box = MgScoreBoxCreateChar(w + 0x2F, 0x30, charNo);
    self->chrNum = 1;
    w3 = ((u32)((w + 0x3E) & ~0xF) < 0x30) ? 0x30 : ((w + 0x3E) & ~0xF);
    self->w = w3;
    self->h = 0x30;
    fn_1_2FF30(self);
    return self;
}

/* Score box with chrNum character faces. */
M745SCOREBOX *fn_1_2FE4C(M745SCOREBOX *self, s32 w, s32 h, u8 *volatile chrs, s32 chrNum) // MATCH HACK
{
    s32 f2;
    s32 f3;
    u32 bw;
    u32 bw3;
    u32 bw4;

    self->vtbl = lbl_1_data_19C8;
    f2 = M745_CHRW(chrNum);
    self->box = MgScoreBoxCreateCharMulti(w + f2 + 8, 0x30, (s16)chrNum, chrs);
    self->chrNum = chrNum;
    f3 = M745_CHRW(chrNum);
    bw = (w + f3 + 0x17) & ~0xF;
    bw3 = (bw < 0x30) ? 0x30 : bw;
    bw4 = bw3;
    self->w = bw4;
    self->h = 0x30;
    fn_1_2FF30(self);
    return self;
}

extern f32 lbl_1_rodata_11B8;
void fn_1_2FF30(M745SCOREBOX *self)
{
    fn_1_305C0(self, lbl_1_rodata_11B8);
    fn_1_3041C(self, 0x10, 0x230, 0x28, 0x1B8);
    self->x = lbl_1_rodata_11B8;
    self->y = lbl_1_rodata_11B8;
    MgScoreBoxPosSet((s16)self->box, lbl_1_rodata_11B8, lbl_1_rodata_11B8);
}

M745SCOREBOX *fn_1_2FFC8(M745SCOREBOX *self, s16 del)
{
    if (self != 0) {
        self->vtbl = lbl_1_data_19C8;
        MgScoreBoxKill((s16)self->box);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

f32 fn_1_3002C(M745SCOREBOX *self)
{
    return self->y;
}

#pragma dont_inline off
/* Width of the face strip: n faces of 0x22 pixels plus a 5 pixel margin. */
static inline s32 M745ChrW(s32 n)
{
    return (n <= 0) ? 0 : n * 0x22 + 5;
}

/* Left edge of the content area (after the face strip). */
f32 fn_1_30034(M745SCOREBOX *self)
{
    return (self->x - (f32)(self->w / 2)) + (f32)((self->chrNum <= 0) ? 8 : M745ChrW(self->chrNum));
}
#pragma dont_inline reset

/* Right edge of the content area. */
f32 fn_1_30100(M745SCOREBOX *self)
{
    return self->x + (f32)(self->w / 2) - 8.0f;
}

/* Content width. */
s32 fn_1_30158(M745SCOREBOX *self)
{
    s32 n;
    s32 left;
    s32 t;
    s32 t2;
    s32 t3;

    if (self->chrNum <= 0) {
        left = 0x10;
    } else {
        n = self->chrNum;
        if (n <= 0) {
            t = 0;
        } else {
            t = n * 0x22 + 5;
        }
        t2 = t;
        t3 = t2;
        left = t3 + 8;
    }
    return self->w - left;
}

/* Moves the box center, clamped to the bounds. */
void fn_1_301C8(M745SCOREBOX *self, f32 x, f32 y)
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

    if (self->lim[0] < 0) {
        a = x;
    } else {
        a = (f32)self->lim[0];
    }
    minX = a;
    if (self->lim[1] < 0) {
        b = x;
    } else {
        b = (f32)self->lim[1];
    }
    maxX = b;
    if (self->lim[2] < 0) {
        c = y;
    } else {
        c = (f32)self->lim[2];
    }
    minY = c;
    if (self->lim[3] < 0) {
        d = y;
    } else {
        d = (f32)self->lim[3];
    }
    maxY = d;
    if (x < minX) {
        nx = minX;
    } else if (x > maxX) {
        nx = maxX;
    } else {
        nx = x;
    }
    self->x = nx;
    if (y < minY) {
        ny = minY;
    } else if (y > maxY) {
        ny = maxY;
    } else {
        ny = y;
    }
    self->y = ny;
    MgScoreBoxPosSet((s16)self->box, self->x, self->y);
}

/* Sets the screen rectangle the box must stay inside. */
void fn_1_3041C(M745SCOREBOX *self, s32 a, s32 b, s32 c, s32 d)
{
    fn_1_30484(self, *(s32 volatile *)&a);
    fn_1_304C0(self, *(s32 volatile *)&b);
    fn_1_30500(self, *(s32 volatile *)&c);
    fn_1_30540(self, *(s32 volatile *)&d);
}

void fn_1_30484(M745SCOREBOX *self, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = x + self->w / 2;
    }
    self->lim[0] = r;
}

void fn_1_304C0(M745SCOREBOX *self, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - self->w / 2) + 2;
    }
    self->lim[1] = r;
}

void fn_1_30500(M745SCOREBOX *self, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = self->h / 2 - 4;
        r = x + r;
    }
    self->lim[2] = r;
}

void fn_1_30540(M745SCOREBOX *self, s32 x)
{
    s32 r;

    if (x < 0) {
        r = -1;
    } else {
        r = (x - self->h / 2) + 5;
    }
    self->lim[3] = r;
}

void fn_1_30580(M745SCOREBOX *self, s32 color)
{
    MgScoreBoxCharColorSet((s16)self->box, (s16)*(s32 volatile *)&color);
}

/* Transparency; the box is hidden at 0. */
void fn_1_305C0(M745SCOREBOX *self, f32 level)
{
    MgScoreBoxTPLvlSet((s16)self->box, level);
    MgScoreBoxDispSet((s16)self->box, (u8)(level > lbl_1_rodata_11B8));
}

/* ---- icon meter ---- */

static inline M745ICON *IconVec_At(M745ICONVEC *v, s32 i)
{
    M745ICON **d = &v->data;

    return *d + i;
}

/* Meter fields after both bases are built. */
#define M745Meter_InitBase(self, n)               \
    {                                             \
        M745ICONVEC *vA;                          \
        M745ICONVEC *vB;                          \
                                                  \
        (self)->base.vtbl = lbl_1_data_19D8;       \
        (self)->sbox.vtbl = lbl_1_data_19D8 + 4;   \
        vA = &(self)->icons;                      \
        vB = vA;                                  \
        vB->cap = 0;                              \
        vB->count = 0;                            \
        vB->data = 0;                          \
        (self)->num = (n);                        \
    }


/* Meter in a plain box: num slots of 24 px, icon sprites ids[0] (mark) / ids[1] (slot). */
M745METER *fn_1_30634(M745METER *self, s32 num, s32 *ids)
{
    fn_1_261A4(self, 0x3EC);
    fn_1_2FCDC(&self->sbox, num * 0x18, 0x30);
    M745Meter_InitBase(self, num);
    fn_1_3092C(self, num, ids);
    return self;
}

M745ICONVEC *fn_1_306EC(M745ICONVEC *self, s16 del)
{
    if (self != 0) {
        if (self != 0) {
            fn_1_31E20(self, 0);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

M745ICONVEC *fn_1_3074C(M745ICONVEC *self, s16 del)
{
    if (self != 0) {
        fn_1_31E20(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Meter in a box with one character face. */
M745METER *fn_1_307A4(M745METER *self, s32 num, s32 charNo, s32 *ids)
{
    fn_1_261A4(self, 0x3EC);
    fn_1_2FD98(&self->sbox, num * 0x18, 0x30, charNo);
    M745Meter_InitBase(self, num);
    fn_1_3092C(self, num, ids);
    return self;
}

/* Meter in a box with several character faces. */
M745METER *fn_1_30864(M745METER *self, s32 num, u8 *chrs, s32 chrNum, s32 *ids)
{
    fn_1_261A4(self, 0x3EC);
    fn_1_2FE4C(&self->sbox, num * 0x18, 0x30, chrs, chrNum);
    M745Meter_InitBase(self, num);
    fn_1_3092C(self, num, ids);
    return self;
}

/* Builds num icon pairs from ids[0] (mark) and ids[1] (slot), default icons when ids is 0: the mark starts
   invisible at 4x scale. */
void fn_1_3092C(M745METER *self, s32 num, s32 *ids)
{
    M745ICON proto;
    M745ICON *p;
    s32 idA;
    s32 idB;
    s32 i;

    self->filled = 0;
    p = &proto;
    if (ids == 0) {
        idA = 0xBA000E;
    } else {
        idA = ids[0];
    }
    fn_1_32630(&p->mark, idA, 0);
    if (ids == 0) {
        idB = 0xBA000F;
    } else {
        idB = ids[1];
    }
    fn_1_32630(&p->slot, idB, 1);
    fn_1_32CEC(&proto.mark, 4.0f);
    fn_1_32D04(&proto.mark, 0.0f, 0.0f);
    fn_1_31B54(&self->icons, num);
    fn_1_31DA0(&self->icons);
    for (i = 0; i < num; i++) {
        M745ICON **pd = &self->icons.data;
        M745ICON *pos = *pd + self->icons.count;

        fn_1_31214(&self->icons, pos, 1, &proto);
    }
    fn_1_32A0C(&proto.slot, -1);
    fn_1_32A0C(&proto.mark, -1);
}

M745ICON *fn_1_30A5C(M745ICON *self, s16 del)
{
    if (self != 0) {
        fn_1_32A0C(&self->slot, -1);
        fn_1_32A0C(&self->mark, -1);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

M745METER *fn_1_30AC0(M745METER *self, s16 del)
{
    if (self != 0) {
        self->base.vtbl = lbl_1_data_19D8;
        self->sbox.vtbl = lbl_1_data_19D8 + 4;
        if (&self->icons != 0 && &self->icons != 0) {
            fn_1_31E20(&self->icons, 0);
        }
        fn_1_2FFC8(&self->sbox, 0);
        fn_1_26280(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

s32 fn_1_30B64(M745METER *self)
{
    return self->filled;
}

#pragma dont_inline off
/* Sets the number of filled slots (clamped to 0..num), fading marks in or out. Returns the new count. */
s32 fn_1_30B6C(M745METER *self, s32 want)
{
    s32 max = self->num;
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
    d = v - self->filled;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_32D04(&IconVec_At(&self->icons, self->filled + i)->mark, 1.0f, 0.5f);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_32D04(&IconVec_At(&self->icons, self->filled - j)->mark, 0.0f, 0.5f);
        }
    }
    self->filled += d;
    return self->filled;
}

/* One slot more filled (fn_1_30B6C with filled + 1, spelled out). */
s32 fn_1_30C98(M745METER *self)
{
    s32 want = self->filled + 1;
    s32 max = self->num;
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
    d = v - self->filled;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_32D04(&IconVec_At(&self->icons, self->filled + i)->mark, 1.0f, 0.5f);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_32D04(&IconVec_At(&self->icons, self->filled - j)->mark, 0.0f, 0.5f);
        }
    }
    self->filled += d;
    return self->filled;
}

/* One slot less filled. */
s32 fn_1_30DC8(M745METER *self)
{
    s32 want = self->filled - 1;
    s32 max = self->num;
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
    d = v - self->filled;
    if (d > 0) {
        for (i = 0; i < d; i++) {
            fn_1_32D04(&IconVec_At(&self->icons, self->filled + i)->mark, 1.0f, 0.5f);
        }
    } else if (d < 0) {
        for (j = 1; j <= -d; j++) {
            fn_1_32D04(&IconVec_At(&self->icons, self->filled - j)->mark, 0.0f, 0.5f);
        }
    }
    self->filled += d;
    return self->filled;
}
#pragma dont_inline reset

#pragma auto_inline off

/* Moves the box and lays the icons out left to right, centered in the content area. */
void fn_1_30EF8(M745METER *self, f32 volatile x, f32 volatile y) // MATCH HACK
{
    f32 top;
    f32 half;
    f32 cur;
    M745ICON *it;
    M745ICON *end;
    M745ICON *begin;
    M745ICON *end2;
    M745ICON **pd;
    M745ICON **pd2;

    fn_1_301C8(&self->sbox, x, y);
    top = fn_1_3002C(&self->sbox);
    half = (f32)((fn_1_30158(&self->sbox) - self->num * 0x18) / 2.0);
    pd = &self->icons.data;
    begin = *pd;
    it = begin;
    pd2 = &self->icons.data;
    end2 = *pd2 + self->icons.count;
    end = end2;
    cur = 12.0f + (half + fn_1_30034(&self->sbox));
    while (it != end) {
        fn_1_32CD4(&it->mark, cur, top);
        fn_1_32CD4(&it->slot, cur, top);
        fn_1_32CE0(&it->mark, 24.0f, 24.0f);
        fn_1_32CE0(&it->slot, 24.0f, 24.0f);
        it++;
        cur += 24.0f;
    }
}

BOOL fn_1_31088(M745METER *self)
{
    return self->filled >= self->num;
}

BOOL fn_1_310A4(M745METER *self)
{
    return self->filled <= 0;
}

/* Fades the whole sprite queue in. */
void fn_1_310B8(void)
{
    /* static: takes no meter */
    fn_1_32DBC(1.0f, 0.2f);
}

/* Fades the whole sprite queue out. */
void fn_1_310F0(M745METER *self)
{
    fn_1_32DBC(0.0f, 0.2f);
}

/* Per-frame update: box follows the queue fade, marks shrink from 4x to 1x while fading in. */
extern f64 lbl_1_rodata_1200; /* 1.0 */
extern f64 lbl_1_rodata_1208; /* 4.0 */
void fn_1_31128(M745METER *self)
{
    s32 i;

    fn_1_305C0(&self->sbox, fn_1_32E70());
    for (i = 0; i < self->num; i++) {
        M745ICON *ic;
        M745SPRQ *rec;
        M745ICON **pd;
        f32 t;
        f32 sc;
        f32 sc2;

        pd = &self->icons.data;
        ic = *pd + i;
        rec = &ic->mark;
        t = fn_1_32B60(rec);
        sc = (1.0 - t) * lbl_1_rodata_1208 + t * lbl_1_rodata_1200;
        sc2 = sc;

        fn_1_32CEC(rec, sc2);
    }
}

/* Record assignment operator (plain field copy, no draw queue registration). */
#define M745SprQ_Assign(D, S) \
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
#define M745_ICON_CONSTRUCT(DST, SRC, T0, T1, T2, T3)                                                                  \
    T0 = (DST);                                                                                                        \
    if ((T1 = T0) != 0) {                                                                                              \
        T2 = T1;                                                                                                       \
        fn_1_327F8(&T2->mark, &(SRC)->mark);                                                                                 \
        fn_1_327F8(&T2->slot, &(SRC)->slot);                                                                                 \
        T3 = T2;                                                                                                       \
        T1 = T3;                                                                                                       \
    }

/* vector<pair of records>::insert(pos, n, value): shifts the tail up (or grows the buffer) and fills n copies of value. */
void fn_1_31214(M745ICONVEC *v, M745ICON *pos, u32 n, M745ICON *volatile value) // MATCH HACK
{
    M745ICONVEC tmp;
    u32 volatile after;
    M745ICON *volatile it0;
    u32 volatile nc;
    M745ICON *volatile eb8;
    u32 volatile fill;
    M745ICONVEC *volatile o1;
    void *volatile n0v;
    void *volatile dl;
    void *volatile n1v;
    M745ICON *volatile s0;
    M745ICON *volatile s1;
    M745ICON *volatile s3;
    M745ICON *volatile s2;
    M745ICON *volatile s4;
    M745ICON *volatile s5;
    M745ICON *volatile s7;
    M745ICON *volatile s6;
    M745ICON *volatile s8;
    M745ICON *volatile s9;
    M745ICON *volatile s11;
    M745ICON *volatile s10;
    M745ICON *volatile it1;
    M745ICON *volatile e30;
    M745ICON *volatile s12;
    M745ICON *volatile s13;
    M745ICON *volatile s15;
    M745ICON *volatile s14;
    M745ICON *volatile s16;
    M745ICON *volatile s17;
    M745ICON *volatile s19;
    M745ICON *volatile s18;
    M745ICON *volatile s20;
    M745ICON *volatile s21;
    M745ICON *volatile s23;
    M745ICON *volatile s22;
    M745ICON *volatile cl0;
    M745ICON *volatile bg;
    void *volatile dl2;
    void *volatile w1;
    u32 volatile w2;
    M745ICON *volatile dd;
    u32 volatile w0;
    M745ICONVEC *volatile v4c;
    u32 volatile m48;
    u32 volatile m44;
    u32 volatile m40;
    M745ICONVEC *volatile v3c;
    u32 volatile cs;
    M745ICON **volatile p34;
    M745ICON *volatile e38;
    M745ICONVEC *volatile o0;
    M745ICONVEC *volatile o2;
    M745ICONVEC *volatile v30;
    u32 volatile c2c;
    u32 *volatile pc;
    M745ICON **volatile pd0;
    M745ICON *volatile t0;
    M745ICON **volatile pd1;
    M745ICON *volatile t1;
    M745ICON *src;
    M745ICON *end;
    M745ICON *dst;
    M745ICON *p;
    M745ICON *q;
    M745ICON *q2;
    M745ICON *fp;
    M745ICON *vl;
    M745ICON *to;
    M745ICON *from;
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
        fprintf(&__files[2], "vector::insert length error\n");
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
                M745_ICON_CONSTRUCT(p, value, s0, s1, s2, s3)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                M745_ICON_CONSTRUCT(p, q, s4, s5, s6, s7)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            it0 = end;
            while (q2 < end) {
                M745_ICON_CONSTRUCT(it0, q2, s8, s9, s10, s11)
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
                M745SprQ_Assign(&to->mark, &from->mark);
                M745SprQ_Assign(&to->slot, &from->slot);
            }
        }
        fill = n;
        fp = pos;
        while (fill != 0) {
            M745SprQ_Assign(&fp->mark, &vl->mark);
            M745SprQ_Assign(&fp->slot, &vl->slot);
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
        n1v = OpNew(cap * sizeof(M745ICON));
        if (n1v == 0) {
            fprintf(&__files[2], "Memory allocation failure");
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
            M745_ICON_CONSTRUCT(dst, src, s12, s13, s14, s15)
            src++;
            dst++;
            tmp.count++;
        }
        while (n != 0) {
            M745_ICON_CONSTRUCT(dst, value, s16, s17, s18, s19)
            dst++;
            n--;
            tmp.count++;
        }
        while (src < eb8) {
            M745_ICON_CONSTRUCT(dst, src, s20, s21, s22, s23)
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
                fn_1_32A0C(&dd->slot, -1);
                fn_1_32A0C(&dd->mark, -1);
            }
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dl2 = tmp.data;
            OpDelete(dl2);
        }
    }
}

/* vector<pair of records>::reserve(n): copy-constructs into a new buffer, swaps, destroys the old one. */
void fn_1_31B54(M745ICONVEC *v, u32 n) // MATCH HACK
{
    M745ICONVEC tmp;
    M745ICONVEC *volatile o1;
    M745ICONVEC *volatile ptmp;
    M745ICON *volatile nb;
    M745ICON *volatile s0;
    M745ICON *volatile s3;
    void *volatile dl;
    M745ICON *volatile w1;
    u32 volatile w2;
    u32 volatile w0;
    u32 volatile cs;
    M745ICONVEC *volatile vs;
    u32 volatile m1c;
    u32 volatile m18;
    u32 volatile m14;
    M745ICONVEC *volatile o0;
    M745ICON *volatile t0;
    M745ICON *volatile e0;
    M745ICON *nbuf;
    M745ICON *s1;
    M745ICON *begin;
    M745ICONVEC *vc;
    u32 *pc;
    M745ICON *src;
    M745ICON **pd0;
    M745ICON **pd1;
    M745ICON *dd;
    M745ICON *dst;
    M745ICON *s2;
    M745ICON *end;
    M745ICON *it;

    vc = v;
    cs = vc->cap;
    if (n > cs) {
        vs = v;
        m1c = 0x1999999;
        m18 = m1c;
        m14 = m18;
        if (n > m14) {
            fprintf(&__files[2], "vector::reserve length error\n");
            fn_800F6464();
        }
        o0 = v;
        o1 = o0;
        tmp.cap = 0;
        tmp.count = 0;
        tmp.data = NULL;
        ptmp = &tmp;
        nbuf = OpNew(n * sizeof(M745ICON));
        if (nbuf == 0) {
            fprintf(&__files[2], "Memory allocation failure");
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
                fn_1_327F8(&s2->mark, &src->mark);
                fn_1_327F8(&s2->slot, &src->slot);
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
                fn_1_32A0C(&dd->slot, -1);
                fn_1_32A0C(&dd->mark, -1);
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
/* Icon pair destructor. */
static inline M745ICON *M745Icon_dtor(M745ICON *self, s16 del)
{
    if (self != 0) {
        fn_1_32A0C(&self->slot, -1);
        fn_1_32A0C(&self->mark, -1);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* std::vector<M745ICON>::clear(): destroys the elements back to front. */
void fn_1_31DA0(M745ICONVEC *v)
{
    M745ICON *dd;
    M745ICON *it;
    M745ICON *begin;
    M745ICON **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        dd = --it;
        M745Icon_dtor(dd, -1);
    }
    v->count = 0;
}
#pragma dont_inline reset

/* std::vector<M745ICON> destructor. */
M745ICONVEC *fn_1_31E20(M745ICONVEC *v, s16 del)
{
    if (v != 0) {
        M745ICON *e;
        M745ICON *first;
        M745ICON **pd;
        M745ICON *it;
        M745ICON **pd3;

        pd = &v->data;
        first = *pd;
        it = first + v->count;
        while (it > first) {
            e = --it;
            if (e != 0) {
                fn_1_32A0C(&e->slot, -1);
                fn_1_32A0C(&e->mark, -1);
            }
        }
        v->count = 0;
        pd3 = &v->data;
        if (*pd3 != 0) {
            M745ICON **pd2 = &v->data;
            M745ICON *d = *pd2;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

/* Score box base-subobject destructor thunk of the meter. */
asm void fn_1_31EE4(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_30AC0
}
