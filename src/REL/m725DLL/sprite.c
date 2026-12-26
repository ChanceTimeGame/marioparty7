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
#include "game/memory.h"
#include "game/mgseq.h"
#include "game/misc.h"
#include "game/process.h"
#include "game/sprite.h"

struct M708Tween_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 frame;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 a;
    /* 0x10 */ f32 b;
};
typedef struct M708Tween_s M708TWEEN;
typedef struct M708SprQ_s M708SPRQ;
typedef struct M708SprQVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M708SPRQ **data;
} M708SPRQVEC;
typedef u8 (*M708SPRCMP)(M708SPRQ *, M708SPRQ *);
typedef struct M708IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M708INTVEC;
typedef struct M708Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M708DELEGATE;
typedef struct M708LNode_s {
    /* 0x0 */ struct M708LNode_s *next;
    /* 0x4 */ struct M708LNode_s *prev;
} LNODE;
typedef struct M708Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M708OBJ;
struct M708SprQ_s {
    /* 0x00 */ s32 id; /* sprite data number */
    /* 0x04 */ s32 f4;
    /* 0x08 */ s32 bmpNum;
    /* 0x0C */ s32 f0C;
    /* 0x10 */ f32 u0;
    /* 0x14 */ f32 u1;
    /* 0x18 */ f32 v0;
    /* 0x1C */ f32 v1;
    /* 0x20 */ f32 w;
    /* 0x24 */ f32 h;
    /* 0x28 */ f32 x; /* quad centre */
    /* 0x2C */ f32 y;
    /* 0x30 */ f32 sx;
    /* 0x34 */ f32 sy;
    /* 0x38 */ GXColor color;
    /* 0x3C */ M708TWEEN tween;
};
typedef struct M708Ovl_s {
    /* 0x00 */ M708OBJ base;
    /* 0x10 */ s16 grp;
} M708OVL;
#define M708_SWAP(a, b)         \
    {                           \
        M708SPRQ *swapTmp = *(a); \
        *(a) = *(b);            \
        *(b) = swapTmp;         \
    }
typedef struct M783IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M783INTVEC;
typedef struct M783Ramp_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M783RAMP;
typedef struct M783ModelRec_s {
    /* 0x00 */ s16 model;
} M783MODELREC;
typedef struct M783Hold_s {
    /* 0x00 */ M783MODELREC model;
    /* 0x04 */ M783INTVEC vec;
} M783HOLD;
typedef struct M784Timer_s M784TIMER;
typedef struct M784IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M784INTVEC;
typedef struct M784Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M784DELEGATE;
struct M784Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M784DELEGATE cb;
};
typedef struct M784Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M784VEC;
typedef struct M784Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M784VEC motions;
} M784CHAR;
typedef struct M784CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M784CHAR ch;
} M784CHROBJ;
typedef struct M713Big_s {
    /* 0x000 */ u8 unk0[0x41C];
    /* 0x41C */ Vec pos;
    /* 0x428 */ u8 unk428[0x434 - 0x428];
    /* 0x434 */ f32 scale;
    /* 0x438 */ u8 unk438[0x45C - 0x438];
    /* 0x45C */ u8 flags[4];
} M713BIG;

void fn_1_304A8(void);
M708SPRQ *fn_1_30654(M708SPRQ *thisP, s32 dataNum, s32 arg);
M708SPRQ *fn_1_3081C(M708SPRQ *thisP, M708SPRQ *src);
void fn_1_30914(M708SPRQ *item);
f32 fn_1_30B84(M708SPRQ *thisP);
s32 fn_1_30B8C(M708SPRQ *thisP);
void fn_1_30B94(M708SPRQ *thisP, s32 dataNum, u8 flag);
void fn_1_30CA4(M708SPRQ *thisP, s32 bmp);
void fn_1_30CC0(M708SPRQ *thisP, GXColor *color);
void fn_1_30CF8(M708SPRQ *thisP, f32 x, f32 y);
void fn_1_30D04(M708SPRQ *thisP, f32 w, f32 h);
void fn_1_30D10(M708SPRQ *thisP, f32 scale);
void fn_1_30D1C(M708SPRQ *thisP, f32 sx, f32 sy);
void fn_1_30D28(M708SPRQ *thisP, f32 target, f32 sec);
void fn_1_30DE0(f32 target, f32 sec);
f32 fn_1_30E94(void);
void fn_1_30EA4(M708SPRQ *volatile thisP);
s32 fn_1_30ED0(M708SPRQ *a, M708SPRQ *b);
void fn_1_30EF0(void);
M784TIMER *fn_1_31404(M784TIMER *thisP, s16 del);
void fn_1_31460(M708TWEEN *t, f32 end, s32 total);
void fn_1_314A4(M708TWEEN *t, f32 start, f32 end, s32 total);
f32 fn_1_314D8(M783RAMP *r);
M708SPRQ **fn_1_317BC(M708SPRQ **first, M708SPRQ **last, M708SPRQ **out, M708SPRQ **val);
void fn_1_31834(M708SPRQ **first, M708SPRQ **last, M708SPRCMP cmp);
void fn_1_31C14(M708SPRQ **a, M708SPRQ **b, M708SPRQ **c, M708SPRCMP cmp);
void fn_1_31D34(M708SPRQ **first, M708SPRQ **last, M708SPRCMP cmp);
M784INTVEC *fn_1_31EE8(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_31F7C(M784INTVEC *thisP, s16 del);
s32 *fn_1_32008(M783INTVEC *v, s32 *first, s32 *last);
/* unknown prototype: GXClearVtxDesc <- m708DLL:GXClearVtxDesc */
/* unknown prototype: GXLoadPosMtxImm <- m708DLL:GXLoadPosMtxImm */
/* unknown prototype: GXSetAlphaCompare <- m708DLL:GXSetAlphaCompare */
/* unknown prototype: GXSetAlphaUpdate <- m708DLL:GXSetAlphaUpdate */
/* unknown prototype: GXSetBlendMode <- m708DLL:GXSetBlendMode */
/* unknown prototype: GXSetColorUpdate <- m708DLL:GXSetColorUpdate */
/* unknown prototype: GXSetCullMode <- m708DLL:GXSetCullMode */
/* unknown prototype: GXSetNumChans <- m708DLL:GXSetNumChans */
/* unknown prototype: GXSetNumTevStages <- m708DLL:GXSetNumTevStages */
/* unknown prototype: GXSetNumTexGens <- m708DLL:GXSetNumTexGens */
/* unknown prototype: GXSetTevAlphaOp <- m708DLL:GXSetTevAlphaOp */
/* unknown prototype: GXSetTevColorOp <- m708DLL:GXSetTevColorOp */
/* unknown prototype: GXSetTevOrder <- m708DLL:GXSetTevOrder */
/* unknown prototype: GXSetTexCoordGen2 <- m708DLL:GXSetTexCoordGen2 */
/* unknown prototype: GXSetVtxAttrFmtv <- m708DLL:GXSetVtxAttrFmtv */
/* unknown prototype: GXSetVtxDescv <- m708DLL:GXSetVtxDescv */
/* unknown prototype: GXSetZMode <- m708DLL:GXSetZMode */
/* unknown prototype: HuSprFuncCreate <- m708DLL:HuSprFuncCreate */
/* unknown prototype: HuSprGrpCreate <- m708DLL:HuSprGrpCreate */
/* unknown prototype: HuSprGrpMemberSet <- m708DLL:HuSprGrpMemberSet */
/* unknown prototype: PSMTXIdentity <- m708DLL:PSMTXIdentity */
f32 fn_1_111C(f32 sec);
void fn_1_1A29C(void);
ANIMDATA *fn_1_1A4A8(s32 id);
void __ptmf_scall(void);
void *fn_1_1B910(u32 size);
void fn_1_1BA10(void *ptr);
void *fn_1_246BC(M708OBJ *thisP, s32 type);
void fn_1_353C(M708INTVEC *vec, s32 *pos, u32 n, s32 *val);
extern M708TWEEN lbl_1_bss_BF8;
extern M708SPRQVEC lbl_1_bss_C18;
extern M708OVL *lbl_1_bss_C24;
extern s32 lbl_1_bss_C28;
extern s8 lbl_1_bss_C2C;
extern M708DELEGATE lbl_1_data_92C;
extern u8 lbl_1_data_938[];
extern f32 lbl_1_rodata_DD8;
extern GXColor lbl_1_rodata_DDC;
extern GXColor lbl_1_rodata_E38;
extern f32 lbl_1_rodata_DE0;
extern GXVtxDescList lbl_1_rodata_DF0[];
extern GXVtxAttrFmtList lbl_1_rodata_E08[];
/* ---- hand-written functions and data ---- */
extern M708DELEGATE lbl_1_data_920;
extern s32 lbl_1_bss_C0C[3];
void HuSprGrpKill(s16 group);
void fn_1_1A31C(void);
void fn_1_1A584(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
void fn_1_1B740(void *object, void *dtor, void *regmem);
void *fn_1_24798(M708OBJ *thisP, s16 del);
M708OVL *fn_1_30244(M708OVL *thisP);
M708OVL *fn_1_302F0(M708OVL *thisP, s16 del);
void fn_1_30390(M708OVL *thisP);
M708SPRQ *fn_1_30708(M708SPRQ *thisP, GXColor *color, f32 w, f32 volatile h, s32 volatile layer);
M708SPRQ *fn_1_30A30(M708SPRQ *thisP, s16 del);
f32 fn_1_30B64(M708SPRQ *thisP);
f32 fn_1_30B74(M708SPRQ *thisP);
void fn_1_30CAC(M708SPRQ *thisP, f32 u0, f32 u1, f32 v0, f32 v1);
void fn_1_30CE4(M708SPRQ *thisP, u8 r, u8 g, u8 b, u8 a);
void fn_1_31020(M708SPRQ *thisP);
void fn_1_315B8(M708SPRQVEC *v);
M708SPRQ **fn_1_317F0(M708SPRQ **first, M708SPRQ **last, M708SPRQ **out);
void fn_1_31DF0(void);
/* ---- end hand-written ---- */

/* Current value of a tween. */
inline f32 Tween_Get(M708TWEEN *t)
{
    return t->cur;
}

#pragma dont_inline off
/* vector::begin / end of the draw queue. */
static M708SPRQ **SprqBegin(M708SPRQVEC *v)
{
    M708SPRQ ***p = &v->data;

    return *p;
}

static M708SPRQ **SprqEnd(M708SPRQVEC *v)
{
    M708SPRQ ***p = &v->data;

    return *p + v->count;
}
#pragma dont_inline reset


/* Overlay ctor: the singleton sprite group whose draw func (fn_1_304A8) draws every queued record. */
M708OVL *fn_1_30244(M708OVL *thisP)
{
    lbl_1_bss_C24 = thisP;
    fn_1_246BC(&thisP->base, 0x3EB);
    thisP->base.vtbl = (void **)lbl_1_data_938;
    thisP->grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(thisP->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_304A8, 0x63));
    fn_1_1A29C();
    lbl_1_bss_C18.count = 0;
    fn_1_30DE0(0.0f, 0.0f);
    return thisP;
}

/* Overlay dtor: deletes the queued records, kills the sprite group, clears the singleton. */
M708OVL *fn_1_302F0(M708OVL *thisP, s16 del)
{
    if (thisP != 0) {
        M708SPRQVEC *q;

        thisP->base.vtbl = (void **)lbl_1_data_938;
        q = &lbl_1_bss_C18;
        fn_1_315B8(q);
        HuSprGrpKill(thisP->grp);
        fn_1_1A31C();
        fn_1_24798(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_C24 = NULL;
        }
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Overlay update: advances the global fade and every queued record's fade (delegate lbl_1_data_920). */
#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M708PtmfObj {};
typedef void (M708PtmfObj::*M708PTMFN0)();
extern "C" void fn_1_30390(M708OVL *self)
{
    M708SPRQ **end;
    M708SPRQVEC *q;
    M708DELEGATE ret;
    M708DELEGATE fn;
    M708DELEGATE c;
    M708DELEGATE a;
    M708DELEGATE b;
    M708DELEGATE *p2;
    M708SPRQ **it;
    M708SPRQ *obj;
    M708DELEGATE *p1;

    fn_1_314D8((M783RAMP *)&lbl_1_bss_BF8);
    q = &lbl_1_bss_C18;
    a = lbl_1_data_920;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    (void)p1; // MATCH HACK
    end = SprqEnd(q);
    for (it = SprqBegin(q); it != end; it++) {
        obj = *it;
        (((M708PtmfObj *)obj)->*(*(M708PTMFN0 *)&fn))();
    }
    ret = fn;
}
#pragma cplusplus reset

/* fn_1_304A8 <- m708DLL:fn_1_23FBC (100%) */
/* Draw callback of the overlay: sorts the queued records, sets GX state and calls each record's draw delegate. */

#pragma cplusplus on
extern "C" void fn_1_304A8(void)
{
    M708SPRQ **end;
    M708SPRQ *obj;
    f32 fade;
    f32 *fp;
    f32 *fp2;
    M708SPRQVEC *q;
    M708DELEGATE ret;
    M708DELEGATE fn;
    M708DELEGATE c;
    M708DELEGATE a;
    M708DELEGATE b;
    M708DELEGATE *p1;
    M708SPRQ ***pe1;
    M708SPRQ ***pb1;
    M708DELEGATE *p2;
    M708SPRQ **it;
    M708SPRQ **e1;
    M708SPRQ **e1b;
    M708SPRQ **b1;
    M708SPRQ **b1b;

    fade = Tween_Get(&lbl_1_bss_BF8);
    fp = &fade;
    fp2 = fp;
    if (*fp2 <= lbl_1_rodata_DD8) {
        return;
    }
    q = &lbl_1_bss_C18;
    if ((u32)q->count == 0) {
        return;
    }
    pe1 = &q->data;
    e1 = *pe1 + q->count;
    e1b = e1;
    pb1 = &q->data;
    b1 = *pb1;
    b1b = b1;
    fn_1_31834(b1b, e1b, (M708SPRCMP)fn_1_30ED0);
    fn_1_30EF0();
    a = lbl_1_data_92C;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    end = SprqEnd(q);
    for (it = SprqBegin(q); it != end; it++) {
        obj = *it;
        (((M708PtmfObj *)obj)->*(*(M708PTMFN0 *)&fn))();
    }
    ret = fn;
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_30654 <- m708DLL:fn_1_24168 (100%) */
M708SPRQ *fn_1_30654(M708SPRQ *thisP, s32 dataNum, s32 arg)
{
    thisP->f4 = arg;
    thisP->sx = lbl_1_rodata_DE0;
    thisP->sy = lbl_1_rodata_DE0;
    thisP->color = lbl_1_rodata_DDC;
    fn_1_31460(&thisP->tween, lbl_1_rodata_DE0, 0);
    fn_1_30914(thisP);
    fn_1_30B94(thisP, dataNum, 1);
    return thisP;
}

/* Record ctor for a plain colored w x h quad (no sprite data, id -1) on the given layer. */
M708SPRQ *fn_1_30708(M708SPRQ *thisP, GXColor *color, f32 w, f32 volatile h, s32 volatile layer)
{
    thisP->id = -1;
    thisP->f4 = layer;
    thisP->bmpNum = 0;
    thisP->f0C = 0;
    thisP->u0 = 0.0f;
    thisP->u1 = 1.0f;
    thisP->v0 = 0.0f;
    thisP->v1 = 1.0f;
    thisP->w = w;
    thisP->h = h;
    thisP->sx = 1.0f;
    thisP->sy = 1.0f;
    thisP->color.r = color->r;
    thisP->color.g = color->g;
    thisP->color.b = color->b;
    thisP->color.a = color->a;
    fn_1_31460(&thisP->tween, 1.0f, 0);
    fn_1_30914(thisP);
    return thisP;
}

/* fn_1_3081C <- m708DLL:fn_1_24330 (100%) */
M708SPRQ *fn_1_3081C(M708SPRQ *thisP, M708SPRQ *src)
{
    thisP->id = src->id;
    thisP->f4 = src->f4;
    thisP->bmpNum = src->bmpNum;
    thisP->f0C = src->f0C;
    thisP->u0 = src->u0;
    thisP->u1 = src->u1;
    thisP->v0 = src->v0;
    thisP->v1 = src->v1;
    thisP->w = src->w;
    thisP->h = src->h;
    thisP->x = src->x;
    thisP->y = src->y;
    thisP->sx = src->sx;
    thisP->sy = src->sy;
    thisP->color = src->color;
    thisP->tween.total = src->tween.total;
    thisP->tween.frame = src->tween.frame;
    thisP->tween.cur = src->tween.cur;
    thisP->tween.a = src->tween.a;
    thisP->tween.b = src->tween.b;
    fn_1_30914(thisP);
    return thisP;
}

/* fn_1_30914 <- m708DLL:fn_1_24428 (100%) */
/* Registers a record in the draw queue, creating the overlay (sprite group + draw func) on first use. */
void fn_1_30914(M708SPRQ *item)
{
    M708OVL *n;
    M708OVL *self;
    M708OVL *r;
    M708OVL *ovl = lbl_1_bss_C24;

    if (ovl == 0) {
        n = fn_1_1B910(0x14);
        if (n != 0) {
            self = n;
            lbl_1_bss_C24 = self;
            fn_1_246BC(&self->base, 0x3EB);
            self->base.vtbl = (void **)lbl_1_data_938;
            self->grp = HuSprGrpCreate(1);
            HuSprGrpMemberSet(self->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_304A8, 0x63));
            fn_1_1A29C();
            lbl_1_bss_C18.count = 0;
            fn_1_30DE0(lbl_1_rodata_DD8, lbl_1_rodata_DD8);
            r = self;
            n = r;
        }
    }
    {
        M708SPRQ **at = lbl_1_bss_C18.data + lbl_1_bss_C18.count;

        fn_1_353C((M708INTVEC *)&lbl_1_bss_C18, (s32 *)at, 1, (s32 *)&item);
    }
}

/* Record dtor: removes the record from the draw queue. */
M708SPRQ *fn_1_30A30(M708SPRQ *thisP, s16 del)
{
    M708SPRQ **it;
    M708SPRQ **first;
    M708SPRQ **last;
    M708SPRQ **i;
    M708SPRQ **res;
    M708SPRQ **res3;
    M708SPRQ **qend;
    M708SPRQ **q2;
    M708SPRQ **b1;
    M708SPRQ **res2;
    M708SPRQ **f;
    M708SPRQ **e1;
    M708SPRQ **q1;
    M708SPRQ **e2;
    M708SPRQ **b0;

    if (thisP != 0) {
        e1 = lbl_1_bss_C18.data + lbl_1_bss_C18.count;
        q1 = e1;
        qend = q1;
        e2 = lbl_1_bss_C18.data + lbl_1_bss_C18.count;
        q2 = e2;
        last = q2;
        b0 = lbl_1_bss_C18.data;
        b1 = b0;
        first = b1;
        it = first;
        for (; it != last && *it != thisP; it++) {
        }
        f = it;
        first = f;
        i = first;
        if (first == last) {
            res = first;
        } else {
            i++;
            res = fn_1_317BC(i, last, first, &thisP);
        }
        res2 = res;
        res3 = res2;
        fn_1_32008((M783INTVEC *)&lbl_1_bss_C18, (s32 *)res3, (s32 *)qend);
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

/* Drawn width. */
f32 fn_1_30B64(M708SPRQ *thisP)
{
    return thisP->w * thisP->sx;
}

/* Drawn height. */
f32 fn_1_30B74(M708SPRQ *thisP)
{
    return thisP->h * thisP->sy;
}

#pragma dont_inline reset
/* Record fade (0..1). */
f32 fn_1_30B84(M708SPRQ *thisP)
{
    return thisP->tween.cur;
}

/* Number of bitmaps (animation frames) of the record's sprite data. */
s32 fn_1_30B8C(M708SPRQ *thisP)
{
    return thisP->bmpNum;
}

#pragma dont_inline on
/* fn_1_30B94 <- m708DLL:fn_1_246A8 (100%) */
void fn_1_30B94(M708SPRQ *thisP, s32 dataNum, u8 volatile flag) // MATCH HACK
{
    thisP->id = dataNum;
    thisP->bmpNum = fn_1_1A4A8(dataNum)->bmpNum;
    thisP->f0C = 0;
    thisP->u0 = lbl_1_rodata_DD8;
    thisP->u1 = lbl_1_rodata_DE0;
    thisP->v0 = lbl_1_rodata_DD8;
    thisP->v1 = lbl_1_rodata_DE0;
    if (flag != 0) {
        thisP->w = fn_1_1A4A8(dataNum)->bmp->sizeX;
        thisP->h = fn_1_1A4A8(dataNum)->bmp->sizeY;
    }
}

/* Shown bitmap of the record's sprite data. */
void fn_1_30CA4(M708SPRQ *thisP, s32 bmp)
{
    thisP->f0C = bmp;
}

void fn_1_30CAC(M708SPRQ *thisP, f32 u0, f32 u1, f32 v0, f32 v1)
{
    thisP->u0 = u0;
    thisP->u1 = u1;
    thisP->v0 = v0;
    thisP->v1 = v1;
}

#pragma dont_inline reset
/* Record tint. */
void fn_1_30CC0(M708SPRQ *thisP, GXColor *color)
{
    thisP->color.r = color->r;
    thisP->color.g = color->g;
    thisP->color.b = color->b;
    thisP->color.a = color->a;
}

void fn_1_30CE4(M708SPRQ *thisP, u8 r, u8 g, u8 b, u8 a)
{
    thisP->color.r = r;
    thisP->color.g = g;
    thisP->color.b = b;
    thisP->color.a = a;
}

#pragma dont_inline on
/* Record position (quad centre). */
void fn_1_30CF8(M708SPRQ *thisP, f32 x, f32 y)
{
    thisP->x = x;
    thisP->y = y;
}

/* Record size. */
void fn_1_30D04(M708SPRQ *thisP, f32 w, f32 h)
{
    thisP->w = w;
    thisP->h = h;
}

/* Record scale (both axes). */
void fn_1_30D10(M708SPRQ *thisP, f32 scale)
{
    thisP->sx = scale;
    thisP->sy = scale;
}

/* Record scale per axis. */
void fn_1_30D1C(M708SPRQ *thisP, f32 sx, f32 sy)
{
    thisP->sx = sx;
    thisP->sy = sy;
}

/* fn_1_30D28 <- m708DLL:fn_1_2483C (100%) */
void fn_1_30D28(M708SPRQ *thisP, f32 target, f32 sec)
{
    f32 v;

    if (target < lbl_1_rodata_DD8) {
        v = lbl_1_rodata_DD8;
    } else if (target > lbl_1_rodata_DE0) {
        v = lbl_1_rodata_DE0;
    } else {
        v = target;
    }
    fn_1_31460(&thisP->tween, v, (s32)fn_1_111C(sec));
}

/* fn_1_30DE0 <- m708DLL:fn_1_248F4 (100%) */
void fn_1_30DE0(f32 target, f32 sec)
{
    f32 v;

    if (target < lbl_1_rodata_DD8) {
        v = lbl_1_rodata_DD8;
    } else if (target > lbl_1_rodata_DE0) {
        v = lbl_1_rodata_DE0;
    } else {
        v = target;
    }
    fn_1_31460(&lbl_1_bss_BF8, v, (s32)fn_1_111C(sec));
}

/* fn_1_30E94 <- m769Dll:fn_1_C918 (100%) */
f32 fn_1_30E94(void)
{
    return lbl_1_bss_BF8.cur;
}

#pragma dont_inline off
/* Record update (delegate lbl_1_data_920): advances its fade. */
void fn_1_30EA4(M708SPRQ *volatile thisP)
{
    fn_1_314D8((M783RAMP *)&thisP->tween);
}

#pragma dont_inline reset
/* fn_1_30ED0 <- m708DLL:fn_1_249E4 (100%) */
s32 fn_1_30ED0(M708SPRQ *a, M708SPRQ *b)
{
    return a->f4 > b->f4;
}

/* fn_1_30EF0 <- m708DLL:fn_1_24A04 (100%) */
/* GX state for the overlay quads: identity position matrix, one textured channel-less pass, alpha blend. */
void fn_1_30EF0(void)
{
    Mtx m;
    MtxPtr mp;

    PSMTXIdentity(m);
    mp = m;
    GXLoadPosMtxImm(mp, 0);
    GXSetNumChans(0);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(0, 1, 4, 0x3C, 0, 0x7D);
    GXSetNumTevStages(1);
    GXSetTevOrder(0, 0, 0, 0xFF);
    GXSetTevColorOp(0, 0, 0, 0, 0, 0);
    GXSetTevAlphaOp(0, 0, 0, 0, 0, 0);
    GXSetCullMode(0);
    GXSetColorUpdate(1);
    GXSetAlphaUpdate(0);
    GXSetZMode(0, 7, 0);
    GXSetAlphaCompare(4, 0, 0, 3, 0xFF);
    GXSetBlendMode(1, 4, 5, 5);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_DF0);
    GXSetVtxAttrFmtv(0, lbl_1_rodata_E08);
}

/* Record draw (delegate lbl_1_data_92C): a w*sx by h*sy quad centred on (x, y), textured when the record has
   sprite data, tinted by its color with alpha scaled by its fade and the global fade. Skipped when scaled to
   nothing, faded out or fully transparent. */
#pragma dont_inline off
void fn_1_31020(M708SPRQ *thisP)
{
    GXColor c;
    f32 hw;
    f32 hh;
    f32 x0;
    f32 x1;
    f32 y0;
    f32 y1;

    if (0.0f == thisP->sx || 0.0f == thisP->sy || Tween_Get(&thisP->tween) <= 0.0 || thisP->color.a == 0) {
        return;
    }
    c = lbl_1_rodata_E38;
    c.r = (s32)thisP->color.r;
    c.g = (s32)thisP->color.g;
    c.b = (s32)thisP->color.b;
    c.a = (f64)thisP->color.a * Tween_Get(&thisP->tween) * Tween_Get(&lbl_1_bss_BF8);
    GXSetTevColor(GX_TEVREG0, c);
    if (thisP->bmpNum > 0) {
        fn_1_1A584(thisP->id, thisP->f0C, 0, 0, 0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    } else {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    }
    hw = 0.5 * (thisP->w * thisP->sx);
    hh = 0.5 * (thisP->h * thisP->sy);
    x0 = thisP->x - hw;
    x1 = thisP->x + hw;
    y0 = thisP->y - hh;
    y1 = thisP->y + hh;
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition2f32(x0, y0);
    GXTexCoord2f32(thisP->u0, thisP->v0);
    GXPosition2f32(x1, y0);
    GXTexCoord2f32(thisP->u1, thisP->v0);
    GXPosition2f32(x1, y1);
    GXTexCoord2f32(thisP->u1, thisP->v1);
    GXPosition2f32(x0, y1);
    GXTexCoord2f32(thisP->u0, thisP->v1);
}
#pragma dont_inline reset

/* fn_1_31404 <- m784DLL:fn_1_BBB0 (100%) */
/* Timer base release: clears the singleton. */
M784TIMER *fn_1_31404(M784TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C24 = NULL;
        if (del > 0) {
            fn_1_1BA10(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_31460 <- m708DLL:fn_1_D44 (100%) */
void fn_1_31460(M708TWEEN *t, f32 end, s32 total)
{
    fn_1_314A4(t, t->cur, end, total);
}

/* fn_1_314A4 <- m708DLL:fn_1_D88 (100%) */
void fn_1_314A4(M708TWEEN *t, f32 start, f32 end, s32 total)
{
    t->total = total;
    t->frame = 0;
    if (total == 0) {
        t->cur = end;
        t->a = end;
        t->b = end;
    } else {
        t->cur = start;
        t->a = start;
        t->b = end;
    }
}

#pragma dont_inline off
/* fn_1_314D8 <- m783DLL:fn_1_19D8 (100%) */
f32 fn_1_314D8(M783RAMP *r)
{
    f32 v = r->value;

    if (r->cur <= r->total) {
        f64 num;
        f64 t;

        num = (f64)(r->cur = r->cur + 1);
        t = num / (f64)(r->total + 1);
        v = r->from * (1.0 - t) + r->to * t;
        r->value = v;
    }
    return v;
}

/* Deletes every record listed in v (each removed from the draw queue, then freed) and empties v. v is the draw
   queue itself here, so removing while walking it skips every other record and reads stale slots past the shrunk
   end (a record can be freed twice); in practice the queue is already empty when the overlay is destroyed. */
void fn_1_315B8(M708SPRQVEC *v)
{
    M708SPRQ **fit;
    M708SPRQ **pos;
    M708SPRQ **first;
    M708SPRQ **qend;
    M708SPRQ **it;
    M708SPRQ **last;
    M708SPRQ **i;
    M708SPRQ **res;
    M708SPRQ **eres;
    M708SPRQ **ee;
    M708SPRQ ***pb;
    M708SPRQ ***pe;
    M708SPRQ **end;
    M708SPRQ **le1;
    M708SPRQ *volatile rec; // MATCH HACK
    M708SPRQ **fb1;
    M708SPRQ **res2;
    M708SPRQ **ff;
    u32 n;
    M708SPRQ **b0;
    M708SPRQ **b1;
    M708SPRQ **e0;
    M708SPRQ **e1;
    M708SPRQ **qe0;
    M708SPRQ **qe1;
    M708SPRQ **le0;
    M708SPRQ **fb0;
    M708SPRQ **ee0;

    pb = &v->data;
    b0 = *pb;
    b1 = b0;
    it = b1;
    pe = &v->data;
    e0 = *pe + v->count;
    e1 = e0;
    end = e1;
    while (it != end) {
        rec = *it++;
        if (rec != 0) {
            qe0 = lbl_1_bss_C18.data + lbl_1_bss_C18.count;
            qe1 = qe0;
            qend = qe1;
            le0 = lbl_1_bss_C18.data + lbl_1_bss_C18.count;
            le1 = le0;
            last = le1;
            fb0 = lbl_1_bss_C18.data;
            fb1 = fb0;
            first = fb1;
            fit = first;
            for (; fit != last && *fit != rec; fit++) {
            }
            ff = fit;
            i = first = ff;
            if (first == last) {
                res = first;
            } else {
                i++;
                res = fn_1_317BC(i, last, first, (M708SPRQ **)&rec);
            }
            res2 = res;
            pos = res2;
            if (pos == qend) {
                eres = pos;
            } else {
                ee0 = lbl_1_bss_C18.data + lbl_1_bss_C18.count;
                ee = ee0;
                n = ee - qend;
                if (n != 0) {
                    fn_1_317F0(qend, ee, pos);
                }
                lbl_1_bss_C18.count -= qend - pos;
                eres = pos;
            }
            (void)eres; // MATCH HACK
            fn_1_1BA10(rec);
        }
    }
    v->count = 0;
}

#pragma dont_inline on
/* fn_1_317BC <- m783DLL:fn_1_6054 (100%) */
/* remove_copy: copies the elements that differ from *val. */
M708SPRQ **fn_1_317BC(M708SPRQ **first, M708SPRQ **last, M708SPRQ **out, M708SPRQ **val)
{
    for (; first != last; first++) {
        if (*first != *val) {
            *out = *first;
            out++;
        }
    }
    return out;
}

/* copy(first, last, out) for record pointers; returns the new out. */
M708SPRQ **fn_1_317F0(M708SPRQ **first, M708SPRQ **last, M708SPRQ **out)
{
    M708SPRQ **src;
    M708SPRQ **dst;

    dst = out;
    src = first;
    while (src < last) {
        *dst = *src;
        src++;
        dst++;
    }
    return dst;
}

#pragma dont_inline reset
/* fn_1_31834 <- m708DLL:fn_1_251F0 (100%) */
/* Quicksort on an array of record pointers (n <= 20: selection sort); the pivot offset cycles through bss_AF0. */
void fn_1_31834(M708SPRQ **first, M708SPRQ **last, M708SPRCMP cmp)
{
    s32 n;
    M708SPRQ **piv;
    M708SPRQ **i;
    M708SPRQ **j;
    const s32 range = 5;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_31D34(first, last, cmp);
            break;
        }
        if (lbl_1_bss_C2C == 0) {
            lbl_1_bss_C28 = -4;
            lbl_1_bss_C2C = 1;
        }
        i = first + (n / 4 + lbl_1_bss_C28 % range);
        if ((lbl_1_bss_C28 = lbl_1_bss_C28 + 1) >= 5) {
            lbl_1_bss_C28 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_C28 % range);
        if ((lbl_1_bss_C28 = lbl_1_bss_C28 + 1) >= 5) {
            lbl_1_bss_C28 = -4;
        }
        piv = last - 1;
        fn_1_31C14(i, j, piv, cmp);
        i = first;
        j = piv;
        while (cmp(*i, *piv)) {
            i++;
        }
        do {
            j--;
            if (i == j) {
                break;
            }
        } while (!cmp(*j, *piv));
        if (i < j) {
            M708_SWAP(i, j);
            i++;
            for (;;) {
                while (cmp(*i, *piv)) {
                    i++;
                }
                do {
                    j--;
                } while (!cmp(*j, *piv));
                if (i >= j) {
                    break;
                }
                M708_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M708_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M708_SWAP(i, j);
                }
            }
            if (i < j) {
                for (;;) {
                    while (!cmp(*first, *i)) {
                        i++;
                    }
                    while (cmp(*first, *--j)) {
                    }
                    if (i >= j) {
                        break;
                    }
                    M708_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_31834(first, i, cmp);
            first = i;
        } else {
            fn_1_31834(i, last, cmp);
            last = i;
        }
    }
}

/* fn_1_31C14 <-m708DLL:fn_1_255D0 (100%) */
/* Median of three: orders a, b, c around the pivot c. */
void fn_1_31C14(M708SPRQ **a, M708SPRQ **b, M708SPRQ **c, M708SPRCMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M708_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M708_SWAP(a, b);
            }
            if ((u8)ac) {
                M708_SWAP(b, c);
            } else {
                M708_SWAP(a, c);
            }
        }
    }
}

/* fn_1_31D34 <- m708DLL:fn_1_256F0 (100%) */
/* Selection sort. */
void fn_1_31D34(M708SPRQ **first, M708SPRQ **last, M708SPRCMP cmp)
{
    M708SPRQ **end;
    M708SPRQ **i;
    M708SPRQ **min;
    M708SPRQ **m2;
    M708SPRQ **m3;

    if (first != last) {
        end = last - 1;
        for (; first < end;) {
            i = first;
            min = i;
            if (i != last) {
                i++;
                for (; i != last;) {
                    if (cmp(*i, *min)) {
                        min = i;
                    }
                    i++;
                }
            }
            m2 = min;
            m3 = m2;
            if (m3 != first) {
                M708_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* Static initializer: global fade at 0 and the empty draw queue (destroyed at exit). */
void fn_1_31DF0(void)
{
    f32 old = lbl_1_bss_BF8.cur;
    M708SPRQVEC *q;
    M708SPRQVEC *q2;
    M708SPRQVEC *q3;

    lbl_1_bss_BF8.total = 0;
    lbl_1_bss_BF8.frame = 0;
    lbl_1_bss_BF8.cur = 0.0f;
    lbl_1_bss_BF8.a = 0.0f;
    lbl_1_bss_BF8.b = 0.0f;
    q = &lbl_1_bss_C18;
    q2 = q;
    q2->cap = 0;
    q2->count = 0;
    q2->data = NULL;
    q3 = q;
    fn_1_1B740(q3, fn_1_31EE8, lbl_1_bss_C0C);
    (void)old; // MATCH HACK
}

/* fn_1_31EE8 <- m784DLL:fn_1_6544 (100%) */
M784INTVEC *fn_1_31EE8(M784INTVEC *thisP, s16 del)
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

/* fn_1_31F7C <- m784DLL:fn_1_65D8 (100%) */
M784INTVEC *fn_1_31F7C(M784INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* fn_1_32008 <- m783DLL:fn_1_5EDC (100%) */
/* vector<int>::erase(first, last). */
s32 *fn_1_32008(M783INTVEC *v, s32 *first, s32 *last)
{
    s32 *end;
    s32 *dst;
    s32 *src;
    s32 **pd;
    u32 n;
    s32 *e0;

    if (first == last) {
        return first;
    }
    pd = &v->data;
    e0 = *pd + v->count;
    end = e0;
    n = end - last;
    if (n != 0) {
        dst = first;
        for (src = last; src < end;) {
            *dst = *src;
            src++;
            dst++;
        }
    }
    v->count = v->count - (last - first);
    return first;
}
