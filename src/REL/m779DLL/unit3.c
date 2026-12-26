#include "game/m779/m779dll.h"
#define STD_NEW fn_1_1396C
#define STD_DELETE fn_1_13A6C
#include "REL/std_views.h"

void fn_1_2811C(void)
{
}

OSPriority fn_1_28120(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}

/* CThread constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
THREADOBJ *fn_1_28144(THREADOBJ *obj, s32 stackSize)
{
    OSPriority prio;

    obj->vtbl = lbl_1_data_990;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_2A218((M745OSTHREAD *)&obj->thread, fn_1_28350, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}

/* CThread destructor. */
THREADOBJ *fn_1_281C0(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = lbl_1_data_990;
        fn_1_2A3E0((M745OSTHREAD *)&obj->thread, -1);
        if (del > 0) {
            fn_1_13A6C(obj);
        }
    }
    return obj;
}

u8 fn_1_28224(THREADOBJ *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}

/* Scheduler side: run the game thread until it yields (or return the last result if it has finished). */
s32 fn_1_2826C(THREADOBJ *obj, s32 arg)
{
    OSThread *t0;
    OSThread *t1;
    void *sem;

    t0 = &obj->thread;
    if (OSIsThreadTerminated(t0)) {
        return obj->result;
    }
    obj->result = arg;
    t1 = &obj->thread;
    OSResumeThread(t1);
    sem = obj->sem;
    OSWaitSemaphore(sem);
    return obj->result;
}

/* Game thread side: publish `arg`, wake the waiting scheduler, then sleep until resumed. */
s32 fn_1_282F0(THREADOBJ *obj, s32 arg)
{
    void *sem;
    OSThread *th;

    obj->result = arg;
    sem = obj->sem;
    OSSignalSemaphore(sem);
    th = &obj->thread;
    OSSuspendThread(th);
    return obj->result;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_28350 {
/* The thread object's class: vtable slot 0xC is run(result). */
class Thread {
public:
    virtual ~Thread();
    virtual void run(s32 arg);
};
extern "C" void *fn_1_28350(void *arg)
{
    THREADOBJ *obj = static_cast<THREADOBJ *>(arg);
    u8 *sem;

    reinterpret_cast<Thread *>(obj)->run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}
}
}
#pragma cplusplus reset

/* Overlay ctor: registers the singleton, makes a sprite group whose only member is the draw callback. */
M745OVL *fn_1_283AC(M745OVL *thisP)
{
    lbl_1_bss_F04 = thisP;
    fn_1_1C718(&thisP->base, 0x3EB);
    *(void **)((u8 *)thisP + 8) = lbl_1_data_9B8;
    thisP->grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(thisP->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_28610, 0x63));
    fn_1_122F8();
    lbl_1_bss_EF8.count = 0;
    fn_1_28F48(0.0f, 0.0f);
    return thisP;
}

/* Overlay dtor: frees every queued record and the sprite group, clears the singleton. */
struct M779Tween_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 frame;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 a;
    /* 0x10 */ f32 b;
};
typedef struct M779Tween_s M779TWEEN;
struct M779SprQ_s {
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
    /* 0x28 */ f32 f28;
    /* 0x2C */ f32 f2C;
    /* 0x30 */ f32 sx;
    /* 0x34 */ f32 sy;
    /* 0x38 */ GXColor color;
    /* 0x3C */ M779TWEEN tween;
};
typedef struct M779SprQ_s M779SPRQ;
typedef struct M779SprQVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M779SPRQ **data;
} M779SPRQVEC;
M745OVL *fn_1_28458(M745OVL *thisP, s16 del)
{
    if (thisP != 0) {
        M779SPRQVEC *q;

        thisP->base.vtbl = (void **)lbl_1_data_9B8;
        q = &lbl_1_bss_EF8;
        fn_1_29720(q);
        HuSprGrpKill(thisP->grp);
        fn_1_12378();
        fn_1_1C7F4(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_F04 = NULL;
        }
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* Overlay update: steps the global fade, then runs each record's update delegate (fn_1_2900C). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_284F8 {
struct Sprite {
    M745SPRQ rec;
};
typedef void (Sprite::*SpriteFn)();
extern "C" SpriteFn lbl_1_data_9A0; /* &Sprite::update (fn_1_2900C) */
/* MSL's vector<T *> is a cast view of vector<void *>. */
struct SpriteQueue : __vector<void *> {
    Sprite **begin() { return reinterpret_cast<Sprite **>(__vector<void *>::begin()); }
    Sprite **end() { return reinterpret_cast<Sprite **>(__vector<void *>::end()); }
};
template <class S, class T> class mem_fun_t {
public:
    explicit mem_fun_t(S (T::*p)()) : pm(p) {}
    S operator()(T *p) const { return (p->*pm)(); }
private:
    S (T::*pm)();
};
template <class S, class T> inline mem_fun_t<S, T> mem_fun(S (T::*f)()) { return mem_fun_t<S, T>(f); }
extern "C" void fn_1_284F8(M745OVL *this_)
{
    SpriteQueue *q;

    fn_1_29640(reinterpret_cast<M777TWEEN *>(&lbl_1_bss_ED8));
    q = reinterpret_cast<SpriteQueue *>(&lbl_1_bss_EF8);
    for_each(q->begin(), q->end(), mem_fun(lbl_1_data_9A0));
}
class __done;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Draw callback of the overlay: sorts the queued records, sets GX state and calls each record's draw delegate. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_28610 {
struct Sprite {
    M745SPRQ rec;
};
typedef void (Sprite::*SpriteFn)();
extern "C" SpriteFn lbl_1_data_9AC; /* &Sprite::draw (fn_1_29188) */
/* MSL's vector<T *> is a cast view of vector<void *>. */
struct SpriteQueue : __vector<void *> {
    Sprite **begin() { return reinterpret_cast<Sprite **>(__vector<void *>::begin()); }
    Sprite **end() { return reinterpret_cast<Sprite **>(__vector<void *>::end()); }
};
template <class S, class T> class mem_fun_t {
public:
    explicit mem_fun_t(S (T::*p)()) : pm(p) {}
    S operator()(T *p) const { return (p->*pm)(); }
private:
    S (T::*pm)();
};
template <class S, class T> inline mem_fun_t<S, T> mem_fun(S (T::*f)()) { return mem_fun_t<S, T>(f); }
inline f32 fade() { return lbl_1_bss_ED8.value; }
inline bool notPositive(const f32 &v) { return v <= 0.0f; }
extern "C" void fn_1_2999C(Sprite **first, Sprite **last, s32 (*cmp)(M745SPRQ *, M745SPRQ *));
extern "C" void fn_1_28610(void)
{
    const f32 &alpha = fade();

    if (!notPositive(alpha)) {
        SpriteQueue *q = reinterpret_cast<SpriteQueue *>(&lbl_1_bss_EF8);

        if (q->size_ != 0) {
            fn_1_2999C(q->begin(), q->end(), fn_1_29038);
            fn_1_29058();
            for_each(q->begin(), q->end(), mem_fun(lbl_1_data_9AC));
        }
    }
}
class __done;
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
M745SPRQ *__ct__10M745SpriteFll(M745SPRQ *thisP, s32 dataNum, s32 arg)
{
    thisP->f4 = arg;
    thisP->sx = 1.0f;
    thisP->sy = 1.0f;
    thisP->color = lbl_1_rodata_C94;
    fn_1_295C8(&thisP->tween, 1.0f, 0);
    fn_1_28A7C(thisP);
    fn_1_28CFC(thisP, dataNum, 1);
    return thisP;
}
#pragma dont_inline reset

/* Solid colour record (no texture) of size w x h. */
M745SPRQ *fn_1_28870(M745SPRQ *thisP, GXColor *color, f32 w, f32 h, s32 arg)
{
    thisP->id = -1;
    thisP->f4 = arg;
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
    fn_1_295C8(&thisP->tween, 1.0f, 0);
    fn_1_28A7C(thisP);
    return thisP;
}

#pragma dont_inline on
M745SPRQ *__ct__10M745SpriteFRC10M745Sprite(M745SPRQ *thisP, M745SPRQ *src)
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
    thisP->f28 = src->f28;
    thisP->f2C = src->f2C;
    thisP->sx = src->sx;
    thisP->sy = src->sy;
    thisP->color = src->color;
    thisP->tween.total = src->tween.total;
    thisP->tween.cur = src->tween.cur;
    thisP->tween.value = src->tween.value;
    thisP->tween.from = src->tween.from;
    thisP->tween.to = src->tween.to;
    fn_1_28A7C(thisP);
    return thisP;
}
#pragma dont_inline reset

/* Registers a record in the draw queue, creating the overlay (sprite group + draw func) on first use. */
#pragma dont_inline on
void fn_1_28A7C(M745SPRQ *item)
{
    M745OVL *r;
    M745OVL *ovl = lbl_1_bss_F04;

    if (ovl == 0) {
        M745OVL *n = fn_1_1396C(0x14);

        if (n != 0) {
            M745OVL *self = n;

            lbl_1_bss_F04 = self;
            fn_1_1C718(&self->base, 0x3EB);
            self->base.vtbl = (void **)lbl_1_data_9B8;
            self->grp = HuSprGrpCreate(1);
            HuSprGrpMemberSet(self->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_28610, 0x63));
            fn_1_122F8();
            lbl_1_bss_EF8.count = 0;
            fn_1_28F48(0.0f, 0.0f);
            r = self;
            n = r;
        }
    }
    {
        M745SPRQ **at = lbl_1_bss_EF8.data + lbl_1_bss_EF8.count;

        VecInsert((M745INTVEC *)&lbl_1_bss_EF8, (s32 *)at, 1, (s32 *)&item);
    }
}
#pragma dont_inline reset

/* Record dtor: unlinks it from the draw queue (std::remove + erase). */
M745SPRQ *__dt__10M745SpriteFv(M745SPRQ *thisP, s16 del)
{
    if (thisP != 0) {
        M745SPRQ **it;
        M745SPRQ **b3;
        M745SPRQ **l3;
        M745SPRQ **f3;
        M745SPRQ **res;
        M745SPRQ **r3;
        M745SPRQ **e3;
        M745SPRQ **l2;
        M745SPRQ **b2;
        M745SPRQ **r2;
        M745SPRQ **f1;
        M745SPRQ **e1;
        M745SPRQ **e2;
        M745SPRQ **l1;
        M745SPRQ **b1;

        e1 = lbl_1_bss_EF8.data + lbl_1_bss_EF8.count;
        e2 = e1;
        e3 = e2;
        l1 = lbl_1_bss_EF8.data + lbl_1_bss_EF8.count;
        l2 = l1;
        l3 = l2;
        b1 = lbl_1_bss_EF8.data;
        b2 = b1;
        b3 = b2;
        it = b3;
        for (; it != l3 && *it != thisP; it++) {
        }
        f1 = it;
        b3 = f1;
        f3 = b3;
        if (b3 == l3) {
            res = b3;
        } else {
            res = fn_1_29924(++f3, l3, b3, &thisP);
        }
        r2 = res;
        r3 = r2;
        fn_1_2A170((M745SPRQVEC *)(&lbl_1_bss_EF8), r3, e3);
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

f32 fn_1_28CCC(M745SPRQ *thisP)
{
    return thisP->w * thisP->sx;
}

f32 fn_1_28CDC(M745SPRQ *thisP)
{
    return thisP->h * thisP->sy;
}

f32 fn_1_28CEC(M745SPRQ *thisP)
{
    return thisP->tween.value;
}

s32 fn_1_28CF4(M745SPRQ *thisP)
{
    return thisP->bmpNum;
}

#pragma dont_inline on
void fn_1_28CFC(M745SPRQ *thisP, s32 dataNum, u8 flag)
{
    thisP->id = dataNum;
    thisP->bmpNum = fn_1_12504(dataNum)->bmpNum;
    thisP->f0C = 0;
    thisP->u0 = 0.0f;
    thisP->u1 = 1.0f;
    thisP->v0 = 0.0f;
    thisP->v1 = 1.0f;
    if (flag != 0) {
        thisP->w = fn_1_12504(dataNum)->bmp->sizeX;
        thisP->h = fn_1_12504(dataNum)->bmp->sizeY;
    }
}
#pragma dont_inline reset

void fn_1_28E0C(M745SPRQ *thisP, s32 v)
{
    thisP->f0C = v;
}

void fn_1_28E14(M745SPRQ *thisP, f32 u0, f32 u1, f32 v0, f32 v1)
{
    thisP->u0 = u0;
    thisP->u1 = u1;
    thisP->v0 = v0;
    thisP->v1 = v1;
}

void fn_1_28E28(M745SPRQ *thisP, GXColor *color)
{
    thisP->color.r = color->r;
    thisP->color.g = color->g;
    thisP->color.b = color->b;
    thisP->color.a = color->a;
}

void fn_1_28E4C(M745SPRQ *thisP, u8 r, u8 g, u8 b, u8 a)
{
    thisP->color.r = r;
    thisP->color.g = g;
    thisP->color.b = b;
    thisP->color.a = a;
}

void fn_1_28E60(M745SPRQ *thisP, f32 x, f32 y)
{
    thisP->f28 = x;
    thisP->f2C = y;
}

void fn_1_28E6C(M745SPRQ *thisP, f32 w, f32 h)
{
    thisP->w = w;
    thisP->h = h;
}

#pragma dont_inline on
void fn_1_28E78(M745SPRQ *thisP, f32 scale)
{
    thisP->sx = scale;
    thisP->sy = scale;
}
#pragma dont_inline reset

void fn_1_28E84(M745SPRQ *thisP, f32 sx, f32 sy)
{
    thisP->sx = sx;
    thisP->sy = sy;
}

#pragma dont_inline on
void fn_1_28E90(M745SPRQ *thisP, f32 target, f32 sec)
{
    f32 v;

    if (target < 0.0f) {
        v = 0.0f;
    } else if (target > 1.0f) {
        v = 1.0f;
    } else {
        v = target;
    }
    fn_1_295C8(&thisP->tween, v, (s32)SecToFramesF32(sec));
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_28F48(f32 target, f32 sec)
{
    f32 v;

    if (target < 0.0f) {
        v = 0.0f;
    } else if (target > 1.0f) {
        v = 1.0f;
    } else {
        v = target;
    }
    fn_1_295C8(&lbl_1_bss_ED8, v, (s32)SecToFramesF32(sec));
}
#pragma dont_inline reset

/* Current global fade of the overlay. */
f32 fn_1_28FFC(void)
{
    return lbl_1_bss_ED8.value;
}

/* Per-record update (delegate data_1A60): step its fade. */
void fn_1_2900C(M745SPRQ *thisP)
{
    fn_1_29640(&thisP->tween);
}

s32 fn_1_29038(M745SPRQ *a, M745SPRQ *b)
{
    return a->f4 > b->f4;
}

/* GX state for the overlay quads: identity position matrix, one textured channel-less pass, alpha blend. */
void fn_1_29058(void)
{
    Mtx m;
    MtxPtr pos;

    PSMTXIdentity(m);
    pos = m;
    GXLoadPosMtxImm(pos, 0);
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
    GXSetVtxDescv(lbl_1_rodata_CA8);
    GXSetVtxAttrFmtv(0, lbl_1_rodata_CC0);
}

/* Per-record draw (delegate data_1A6C): one textured or flat quad centred on. */
static inline f32 TweenCur(M777TWEEN *t)
{
    return t->cur;
}

#pragma dont_inline off
void fn_1_29188(M745SPRQ *thisP)
{
    GXColor c;
    f32 hw;
    f32 hh;
    f32 x0;
    f32 x1;
    f32 y0;
    f32 y1;

    if (0.0f == thisP->sx || 0.0f == thisP->sy || TweenCur(&thisP->tween) <= 0.0 || thisP->color.a == 0) {
        return;
    }
    c = lbl_1_rodata_CF0;
    c.r = (s32)thisP->color.r; // MATCH HACK
    c.g = (s32)thisP->color.g;
    c.b = (s32)thisP->color.b;
    c.a = (f64)thisP->color.a * TweenCur(&thisP->tween) * TweenCur(&lbl_1_bss_ED8);
    GXSetTevColor(GX_TEVREG0, c);
    if (thisP->bmpNum > 0) {
        fn_1_125E0(thisP->id, thisP->f0C, 0, 0, 0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    } else {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    }
    hw = 0.5 * (thisP->w * thisP->sx);
    hh = 0.5 * (thisP->h * thisP->sy);
    x0 = thisP->f28 - hw;
    x1 = thisP->f28 + hw;
    y0 = thisP->f2C - hh;
    y1 = thisP->f2C + hh;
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

/* Release of the view base: clears the singleton. */
M784VIEW *fn_1_2956C(M784VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_F04 = NULL;
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void fn_1_295C8(M777TWEEN *t, f32 to, s32 mode)
{
    fn_1_2960C(t, t->cur, to, mode);
}

void fn_1_2960C(M777TWEEN *t, f32 from, f32 to, s32 limit)
{
    t->limit = limit;
    t->count = 0;
    if (limit == 0) {
        t->cur = to;
        t->from = to;
        t->to = to;
    } else {
        t->cur = from;
        t->from = from;
        t->to = to;
    }
}
#pragma dont_inline reset

/* Tween step: returns the current value, advancing it while count <= limit. */
f32 fn_1_29640(M777TWEEN *t)
{
    f32 val;
    f64 num;
    f64 rate;

    val = t->cur;
    if (t->count <= t->limit) {
        num = ++t->count;
        rate = num / (f64)(t->limit + 1);
        val = t->from * (1.0 - rate) + t->to * rate;
        t->cur = val;
    }
    return val;
}

/* Deletes every record of a list (each one is first removed from the global draw queue), then empties it. */
void fn_1_29720(M745SPRQVEC *v)
{
    M779SPRQ *volatile rec;
    M779SPRQ **volatile tF;
    M779SPRQ **volatile tN;
    M779SPRQ **volatile tR;
    u32 volatile tC;
    M779SPRQ **volatile bA;
    M779SPRQ **volatile bB;
    M779SPRQ **volatile eA;
    M779SPRQ **volatile eB;
    M779SPRQ **volatile qA;
    M779SPRQ **volatile qB;
    M779SPRQ **volatile qC;
    M779SPRQ **volatile fA;
    M779SPRQ **volatile eT;
    M779SPRQ **f;
    M779SPRQ **newEnd;
    M779SPRQ **g;
    M779SPRQ **qend;
    M779SPRQ **it;
    M779SPRQ **qend2;
    M779SPRQ **h;
    M779SPRQ **res;
    M779SPRQ **cur;
    M779SPRQ **e;
    M779SPRQ ***pb = &v->data;
    M779SPRQ ***pe;
    M779SPRQ **end;
    M779SPRQ **qx;

    bA = *pb;
    bB = bA;
    it = bB;
    pe = &v->data;
    eA = *pe + v->count;
    eB = eA;
    end = eB;
    while (it != end) {
        rec = *it++;
        if (rec != 0) {
            qA = lbl_1_bss_EF8.data + lbl_1_bss_EF8.count;
            qB = qA;
            qend = qB;
            qC = lbl_1_bss_EF8.data + lbl_1_bss_EF8.count;
            qx = qC;
            qend2 = qx;
            fA = lbl_1_bss_EF8.data;
            tF = fA;
            g = tF;
            f = g;
            while (f != qend2 && *f != rec) {
                f++;
            }
            tR = f;
            h = g = tR;
            if (g == qend2) {
                res = g;
            } else {
                h++;
                res = (M779SPRQ **)fn_1_29924((M745SPRQ * *)h, (M745SPRQ * *)qend2, (M745SPRQ * *)g, (M745SPRQ * *)((M779SPRQ **)&rec));
            }
            tN = res;
            newEnd = tN;
            if (newEnd == qend) {
                cur = newEnd;
            } else {
                eT = lbl_1_bss_EF8.data + lbl_1_bss_EF8.count;
                e = eT;
                tC = e - qend;
                if (tC != 0) {
                    (M779SPRQ **)fn_1_29958((M745SPRQ * *)qend, (M745SPRQ * *)e, (M745SPRQ * *)newEnd);
                }
                lbl_1_bss_EF8.count -= qend - newEnd;
                cur = newEnd;
            }
            (cur); // MATCH HACK
            fn_1_13A6C(rec);
        }
    }
    v->count = 0;
}

/* std::remove_copy(first, last, out, value) over a pointer array. */
M745SPRQ **fn_1_29924(M745SPRQ **first, M745SPRQ **last, M745SPRQ **out, M745SPRQ **val)
{
    for (; first != last; first++) {
        if (*first != *val) {
            *out = *first;
            out++;
        }
    }
    return out;
}

/* std::copy over a pointer array. */
M745SPRQ **fn_1_29958(M745SPRQ **first, M745SPRQ **last, M745SPRQ **out)
{
    M745SPRQ **src;
    M745SPRQ **dst;

    dst = out;
    src = first;
    while (src < last) {
        *dst = *src;
        src++;
        dst++;
    }
    return dst;
}

/* Quicksort on an array of f32 pointers (n <= 20: selection sort), pivot offset cycles through bss_28. */
#pragma cplusplus on
/* Pivot jitter: the offset cycles through -4..4, taken modulo this span. */
static const s32 kJitterSpan = 5;
extern "C" void fn_1_2999C(f32 **first, f32 **last, M777CMP cmp)
{
    s32 n;
    f32 **piv;
    f32 **i;
    f32 **j;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_29E9C(first, last, cmp);
            break;
        }
        if (lbl_1_bss_F0C == 0) {
            lbl_1_bss_F08 = -4;
            lbl_1_bss_F0C = 1;
        }
        i = first + (n / 4 + lbl_1_bss_F08 % kJitterSpan);
        if ((lbl_1_bss_F08 = lbl_1_bss_F08 + 1) >= 5) {
            lbl_1_bss_F08 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_F08 % kJitterSpan);
        if ((lbl_1_bss_F08 = lbl_1_bss_F08 + 1) >= 5) {
            lbl_1_bss_F08 = -4;
        }
        piv = last - 1;
        fn_1_29D7C(i, j, piv, cmp);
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
            M777_SWAP(i, j);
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
                M777_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M777_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M777_SWAP(i, j);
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
                    M777_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_2999C(first, i, cmp);
            first = i;
        } else {
            fn_1_2999C(i, last, cmp);
            last = i;
        }
    }
}
#pragma cplusplus reset

/* Median of three: orders a, b, c around the pivot c. */
void fn_1_29D7C(f32 **a, f32 **b, f32 **c, M777CMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M777_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M777_SWAP(a, b);
            }
            if ((u8)ac) {
                M777_SWAP(b, c);
            } else {
                M777_SWAP(a, c);
            }
        }
    }
}

/* Selection sort. */
void fn_1_29E9C(f32 **first, f32 **last, M777CMP cmp)
{
    f32 **end;
    f32 **i;
    f32 **min;
    f32 **m2;
    f32 **m3;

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
                M777_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* Static constructor of this unit: global fade ramp at 0, empty draw queue (destructor registered). */
#pragma dont_inline off
void fn_1_29F58(void)
{
    M745SPRQVEC *q;
    M745SPRQVEC *q2;
    M745SPRQVEC *q3;

    fn_1_295C8((M777TWEEN *)&lbl_1_bss_ED8, 0.0f, 0);
    q = &lbl_1_bss_EF8;
    q2 = q;
    q2->cap = 0;
    q2->count = 0;
    q2->data = NULL;
    q3 = q;
    fn_1_1379C(q3, fn_1_2A050, (void **)&lbl_1_bss_EEC);
}
#pragma dont_inline reset

/* Vector buffer owners: free the buffer, then the object itself. */
M784INTVEC *fn_1_2A050(M784INTVEC *thisP, s16 del)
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

M784INTVEC *fn_1_2A0E4(M784INTVEC *thisP, s16 del)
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

/* vector::erase(first, last) on the record queue; returns first. */
M745SPRQ **fn_1_2A170(M745SPRQVEC *v, M745SPRQ **first, M745SPRQ **last)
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

/* OS thread with a heap-allocated stack. */
M745OSTHREAD *fn_1_2A218(M745OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_139EC(words * 4);

    os->stackMem = stack;
    fn_1_2A31C(os, func, arg, stack, words, prio, attr);
    return os;
}

/* OS thread on a caller-owned stack. */
M745OSTHREAD *fn_1_2A2A0(M745OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    fn_1_2A31C(os, func, arg, stack, words, prio, attr);
    return os;
}

/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_2A31C(M745OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_2A60C(stack, stackWords);
    fn_1_2A598(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_A00, 0x66, lbl_1_data_A0B);
    }
}

/* OS thread destructor: cancels the thread, reports stack usage in debug builds, frees the stack. */
M745OSTHREAD *fn_1_2A3E0(M745OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_F10 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_2A4F8(os);
            printf(lbl_1_data_A24, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_13AD0(os->stackMem);
        if (del > 0) {
            fn_1_13A6C(os);
        }
    }
    return os;
}

/* Returns how many bytes at the bottom of the stack were never touched. */
s32 fn_1_2A4F8(M745OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_2A598(base, 1) != 0) {
        OSPanic(lbl_1_data_A00, 0x85, lbl_1_data_A61);
    }
    cur = base;
    end = (u32 *)os->thread.stackBase;
    while (cur < end) {
        if (*cur != STACK_MAGIC) {
            break;
        }
        cur++;
    }
    return (s32)cur - (s32)base;
}

/* mode 0: write the guard words (first 8 words); mode 1: returns 1 if any was overwritten. */
s32 fn_1_2A598(u32 *stack, s32 mode)
{
    u32 *end = stack + 8;

    switch (mode) {
        case 0:
            while (stack != end) {
                *stack++ = STACK_MAGIC;
            }
            break;
        case 1:
            while (stack != end) {
                if (*stack++ != STACK_MAGIC) {
                    return 1;
                }
            }
            break;
    }
    return 0;
}

/* Debug builds fill the whole stack with the guard pattern. */
void fn_1_2A60C(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_F10 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}

/* MgTimer wrapper (holder of one MGTIMER *) constructor: timer kind 0..2, then default position. */
MGTIMER **fn_1_2A658(MGTIMER **t, s32 kind)
{
    switch (kind) {
        case 0:
            *t = MgTimerCreate(0);
            break;
        case 1:
            *t = MgTimerCreate(1);
            break;
        case 2:
            *t = MgTimerCreate(2);
            break;
        default:
            ASSERT(FALSE);
            break;
    }
    fn_1_2A7FC(t, 2, 0);
    return t;
}

/* MgTimer wrapper destructor: kills the wrapped timer. */
MGTIMER **fn_1_2A6F0(MGTIMER **thisP, s16 del)
{

    if (thisP != 0) {
        MgTimerKill(*thisP);
        if (del > 0) {
            fn_1_13A6C(thisP);
        }
    }
    return thisP;
}

/* MgTimer wrapper (holder of one MGTIMER *) methods used by Game_Run. */
void fn_1_2A744(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(*t, maxTime, endTime, recordTime);
}

s32 fn_1_2A78C(MGTIMER **t)
{
    return MgTimerValueGet(*t);
}

void fn_1_2A7BC(MGTIMER **t, f32 x, f32 y)
{
    MgTimerPosSet(*t, x, y);
}

/* Positions the timer from the per-type preset tables (xIdx, yIdx pick the column). */
void fn_1_2A7FC(MGTIMER **t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_DA0[(*t)->type][xIdx];
    y = lbl_1_rodata_DC4[(*t)->type][yIdx];
    MgTimerPosSet(*t, x, y);
}

void fn_1_2A8AC(MGTIMER **t, f32 *x, f32 *y)
{
    MgTimerPosGet(*t, x, y);
}

#pragma dont_inline on
void fn_1_2A8EC(MGTIMER **t, s32 onType)
{
    switch (onType) {
        case 0:
            MgTimerModeOnSet(*t, 0);
            break;
        case 1:
            MgTimerModeOnSet(*t, 1);
            break;
        case 2:
            MgTimerModeOnSet(*t, 2);
            return;
    }
}
#pragma dont_inline reset

void fn_1_2A970(MGTIMER **t)
{
    MgTimerModeOffSet(*t);
}

/* Starts the timer once. */
void fn_1_2A9A0(MGTIMER **t)
{
    if ((*t)->stopF == 0) {
        (*t)->stopF = 1;
        (*t)->mode = 1;
    }
}

void fn_1_2A9CC(MGTIMER **t)
{
    MgTimerRecordDispOn(*t);
}

/* Restarts the wrapped timer as a normal one. */
void fn_1_2A9FC(MGTIMER **t)
{
    MgTimerKill(*t);
    *t = MgTimerCreate(0);
}

u8 fn_1_2AA38(MGTIMER **t)
{
    return MgTimerDoneCheck(*t) != 0;
}

void fn_1_2AA78(MGTIMER **t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(*t, recordTime);
    }
}

void fn_1_2AAC4(MGTIMER **t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(*t, r, g, b);
}

