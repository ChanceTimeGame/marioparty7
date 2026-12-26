#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"
#include "game/sprite.h"
extern void printf(const char *fmt, ...);
extern void *fn_1_1C64C(u32 size);
extern void OpDelete(void *ptr);
extern void fn_1_1C730(void *ptr);
typedef struct M745Sem_s {
    /* 0x0 */ OSThreadQueue queue;
    /* 0x8 */ s32 count;
} M745SEM;
extern void OSInitSemaphore(M745SEM *sem, s32 count);
extern s32 OSWaitSemaphore(M745SEM *sem);
extern s32 OSSignalSemaphore(M745SEM *sem);
#define STACK_MAGIC 0xDEADBABE
typedef struct M745OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M745OSTHREAD;
struct M745Thread_s;
typedef struct M745ThreadVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M745Thread_s *(*dtor)(struct M745Thread_s *, s16);
    /* 0xC */ void (*run)(struct M745Thread_s *, void *);
} M745THREADVT;
typedef struct M745Thread_s {
    /* 0x000 */ M745THREADVT *vt;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ M745OSTHREAD os;
    /* 0x328 */ M745SEM sem;
    /* 0x334 */ void *retVal;
} M745THREAD;
extern char lbl_1_data_1AC0[];
extern char lbl_1_data_1ACB[];
extern char lbl_1_data_1AE4[];
extern char lbl_1_data_1B21[];
extern u8 lbl_1_bss_AB8;
extern M745THREADVT lbl_1_data_1A50;
M745THREAD *fn_1_31FB8(M745THREAD *thread, u32 stackSize);
M745THREAD *fn_1_32034(M745THREAD *thread, s16 del);
void *ThreadEntry(void *volatile arg);
M745OSTHREAD *fn_1_3408C(M745OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M745OSTHREAD *fn_1_34114(M745OSTHREAD *os, void *(*volatile func)(void *), void *volatile arg, u32 *volatile stack, u32 volatile stackSize, s32 volatile prio, u16 attr);
void fn_1_34190(M745OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M745OSTHREAD *fn_1_34254(M745OSTHREAD *os, s16 del);
s32 fn_1_3436C(M745OSTHREAD *os);
s32 fn_1_3440C(u32 *stack, s32 mode);
void fn_1_34480(u32 *stack, s32 words);
typedef struct M745Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M745TIMER;
extern f32 lbl_1_rodata_1398[3][3];
extern f32 lbl_1_rodata_13BC[3][2];
M745TIMER *fn_1_34670(M745TIMER *t, s32 xIdx, s32 yIdx);

/* ---- Sprite draw queue (same unit as m708DLL tail.c): records drawn by one HuSpr func each frame ---- */

/* Linear tween: value goes from a to b over total+1 steps. */
typedef struct M745Tween_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 frame;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 a;
    /* 0x10 */ f32 b;
} M745TWEEN; /* size 0x14 */

/* Draw record (0x50 bytes). */
typedef struct M745SprQ_s {
    /* 0x00 */ s32 id; /* sprite data number, -1 = untextured */
    /* 0x04 */ s32 f4; /* sort key */
    /* 0x08 */ s32 bmpNum;
    /* 0x0C */ s32 f0C; /* bitmap index */
    /* 0x10 */ f32 u0;
    /* 0x14 */ f32 u1;
    /* 0x18 */ f32 v0;
    /* 0x1C */ f32 v1;
    /* 0x20 */ f32 w;
    /* 0x24 */ f32 h;
    /* 0x28 */ f32 f28; /* center x */
    /* 0x2C */ f32 f2C; /* center y */
    /* 0x30 */ f32 sx;
    /* 0x34 */ f32 sy;
    /* 0x38 */ GXColor color;
    /* 0x3C */ M745TWEEN tween; /* alpha */
    /* 0x50 */
} M745SPRQ;

typedef struct M745SprQVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M745SPRQ **data;
} M745SPRQVEC;

typedef u8 (*M745SPRCMP)(M745SPRQ *, M745SPRQ *);

typedef struct M745IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M745INTVEC;

/* Member function pointer {this adjust, vtable index or -1, function}. */
typedef struct M745Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M745DELEGATE;

/* Engine object base (built by fn_1_261A4): list node, vtable, type id. */
typedef struct M745Obj_s {
    /* 0x0 */ void *node[2];
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M745OBJ;

/* Overlay singleton (bss_AA4, vtable data_CA8, type 0x3EB): sprite group running the queue draw func. */
typedef struct M745Ovl_s {
    /* 0x00 */ M745OBJ base;
    /* 0x10 */ s16 grp;
} M745OVL;

#define M745_SWAP(a, b)           \
    {                             \
        M745SPRQ *swapTmp = *(a); \
        *(a) = *(b);              \
        *(b) = swapTmp;           \
    }

extern M745TWEEN lbl_1_bss_A80; /* global fade of the whole queue */
extern u8 lbl_1_bss_A94[0xC]; /* destructor chain node for bss_A98 */
extern M745SPRQVEC lbl_1_bss_AA0;
extern M745OVL *lbl_1_bss_AAC;
extern s32 lbl_1_bss_AB0;
extern s8 lbl_1_bss_AB4; /* pivot offset initialized */
extern u8 lbl_1_data_1A78[];
extern M745DELEGATE lbl_1_data_1A60;
extern M745DELEGATE lbl_1_data_1A6C;
extern f32 lbl_1_rodata_1288;
extern GXColor lbl_1_rodata_128C;
extern f32 lbl_1_rodata_1290;
extern GXVtxDescList lbl_1_rodata_12A0[];
extern GXVtxAttrFmtList lbl_1_rodata_12B8[];
extern GXColor lbl_1_rodata_12E8;

/* main.c helpers */
extern void *__nw__FUl(u32 size); /* operator new */
extern void VecInsert(M745INTVEC *vec, s32 *pos, s32 n, s32 *val); /* vector insert */
extern f32 SecToFramesF32(f32 sec); /* seconds to frames */
extern void fn_1_1AF58(void);
extern void fn_1_1AFD8(void);
extern ANIMDATA *fn_1_1B164(s32 id);
extern void fn_1_1B240(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
extern void GXSetVtxAttrFmtv(GXVtxFmt vtxfmt, GXVtxAttrFmtList *list);
extern void fn_1_1C3FC(void *obj, void *dtor, void *node); /* register a static object destructor */
extern void __ptmf_scall(void);
extern void *fn_1_261A4(void *obj, s32 type);
extern void *fn_1_26280(void *obj, s16 del);

M745OVL *fn_1_32220(M745OVL *thisP);
M745OVL *fn_1_322CC(M745OVL *thisP, s16 del);
void fn_1_3236C(M745OVL *thisP);
void fn_1_32484(void);
void fn_1_328F0(M745SPRQ *item);
void fn_1_32B70(M745SPRQ *thisP, s32 dataNum, u8 volatile flag);
void fn_1_32DBC(f32 target, f32 sec);
s32 fn_1_32EAC(M745SPRQ *a, M745SPRQ *b);
void fn_1_32ECC(void);
void fn_1_3343C(M745TWEEN *t, f32 end, s32 total);
void fn_1_33480(M745TWEEN *t, f32 start, f32 end, s32 total);
f32 fn_1_334B4(M745TWEEN *t);
void fn_1_33594(M745SPRQVEC *v);
M745SPRQ **fn_1_33798(M745SPRQ **first, M745SPRQ **last, M745SPRQ **out, M745SPRQ **val);
M745SPRQ **fn_1_337CC(M745SPRQ **first, M745SPRQ **last, M745SPRQ **out);
void fn_1_33810(M745SPRQ **first, M745SPRQ **last, M745SPRCMP cmp);
void fn_1_33BF0(M745SPRQ **a, M745SPRQ **b, M745SPRQ **c, M745SPRCMP cmp);
void fn_1_33D10(M745SPRQ **first, M745SPRQ **last, M745SPRCMP cmp);
M745SPRQVEC *fn_1_33EC4(M745SPRQVEC *thisP, s16 del);
M745SPRQ **fn_1_33FE4(M745SPRQVEC *v, M745SPRQ **first, M745SPRQ **last);


void fn_1_31F90(void) { }


s32 ThreadCurrentPriority(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}


M745THREAD *fn_1_31FB8(M745THREAD *thread, u32 stackSize)
{
    s32 prio;

    thread->vt = &lbl_1_data_1A50;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_3408C(&thread->os, (void *(*)(void *))ThreadEntry, thread, stackSize, prio, 1);
    OSInitSemaphore(&thread->sem, 0);
    return thread;
}


M745THREAD *fn_1_32034(M745THREAD *thread, s16 del)
{
    if (thread != 0) {
        thread->vt = &lbl_1_data_1A50;
        fn_1_34254(&thread->os, -1);
        if (del > 0) {
            OpDelete(thread);
        }
    }
    return thread;
}


u8 ThreadIsTerminated(M745THREAD *thread)
{
    OSThread *t = &thread->os.thread;

    return OSIsThreadTerminated(t) != 0;
}


void *ThreadResume(M745THREAD *thread, void *arg)
{
    M745OSTHREAD *a = &thread->os;
    M745OSTHREAD *b;
    M745SEM *c;

    if (OSIsThreadTerminated(&a->thread)) {
        return thread->retVal;
    }
    thread->retVal = *(void *volatile *)&arg;
    b = &thread->os;
    OSResumeThread(&b->thread);
    c = &thread->sem;
    OSWaitSemaphore(c);
    return thread->retVal;
}


void *ThreadYield(M745THREAD *thread, void *val)
{
    M745SEM *c;
    M745OSTHREAD *b;

    thread->retVal = *(void *volatile *)&val;
    c = &thread->sem;
    OSSignalSemaphore(c);
    b = &thread->os;
    OSSuspendThread(&b->thread);
    return thread->retVal;
}


#pragma cplusplus on
/* The thread object's virtual interface: slot 0xC is the thread body (m708 ThreadEntry). */
class M745ThreadV {
public:
    virtual void Dtor();
    virtual void Run(void *arg);
};
extern "C" void *ThreadEntry(void *volatile arg)
{
    M745THREAD *thread = (M745THREAD *)arg;
    M745SEM *sem;

    ((M745ThreadV *)thread)->Run(thread->retVal);
    sem = &thread->sem;
    OSSignalSemaphore(sem);
    return NULL;
}
#pragma cplusplus reset

/* Overlay constructor: becomes the singleton, creates the sprite group with the queue draw func, clears the queue. */
M745OVL *fn_1_32220(M745OVL *thisP)
{
    lbl_1_bss_AAC = thisP;
    fn_1_261A4(thisP, 0x3EB);
    thisP->base.vtbl = (void **)lbl_1_data_1A78;
    thisP->grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(thisP->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_32484, 0x63));
    fn_1_1AF58();
    lbl_1_bss_AA0.count = 0;
    fn_1_32DBC(lbl_1_rodata_1288, lbl_1_rodata_1288);
    return thisP;
}

/* Overlay destructor: frees every queued record, kills the sprite group. */
M745OVL *fn_1_322CC(M745OVL *thisP, s16 del)
{
    if (thisP != 0) {
        M745SPRQVEC *q;

        thisP->base.vtbl = (void **)lbl_1_data_1A78;
        q = &lbl_1_bss_AA0;
        fn_1_33594(q);
        HuSprGrpKill(thisP->grp);
        fn_1_1AFD8();
        fn_1_26280(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_AAC = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

static M745SPRQ **SprqBegin(M745SPRQVEC *v)
{
    M745SPRQ ***p = &v->data;

    return *p;
}

static M745SPRQ **SprqEnd(M745SPRQVEC *v)
{
    M745SPRQ ***p = &v->data;

    return *p + v->count;
}

/* Current value of a tween. */
inline f32 Tween_Get(M745TWEEN *t)
{
    return t->cur;
}

#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M745PtmfObj {};
typedef void (M745PtmfObj::*M745PTMFN0)();

/* Overlay update: steps the global fade, then each record's alpha tween (delegate data_C90 = fn_1_32E80). */
extern "C" void fn_1_3236C(M745OVL *self)
{
    M745SPRQ **end;
    M745SPRQVEC *q;
    M745DELEGATE ret;
    M745DELEGATE fn;
    M745DELEGATE c;
    M745DELEGATE a;
    M745DELEGATE b;
    M745DELEGATE *p2;
    M745SPRQ **it;
    M745SPRQ *obj;
    M745DELEGATE *p1;

    fn_1_334B4(&lbl_1_bss_A80);
    q = &lbl_1_bss_AA0;
    a = lbl_1_data_1A60;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    (void)p1; // MATCH HACK
    end = SprqEnd(q);
    for (it = SprqBegin(q); it != end; it++) {
        obj = *it;
        (((M745PtmfObj *)obj)->*(*(M745PTMFN0 *)&fn))();
    }
    ret = fn;
}

/* Draw callback of the overlay: sorts the queued records, sets GX state and calls each record's draw delegate. */
extern "C" void fn_1_32484(void)
{
    M745SPRQ **end;
    M745SPRQ *obj;
    f32 fade;
    f32 *fp;
    f32 *fp2;
    M745SPRQVEC *q;
    M745DELEGATE ret;
    M745DELEGATE fn;
    M745DELEGATE c;
    M745DELEGATE a;
    M745DELEGATE b;
    M745DELEGATE *p1;
    M745SPRQ ***pe1;
    M745SPRQ ***pb1;
    M745DELEGATE *p2;
    M745SPRQ **it;
    M745SPRQ **e1;
    M745SPRQ **e1b;
    M745SPRQ **b1;
    M745SPRQ **b1b;

    fade = Tween_Get(&lbl_1_bss_A80);
    fp = &fade;
    fp2 = fp;
    if (*fp2 <= lbl_1_rodata_1288) {
        return;
    }
    q = &lbl_1_bss_AA0;
    if ((u32)q->count == 0) {
        return;
    }
    pe1 = &q->data;
    e1 = *pe1 + q->count;
    e1b = e1;
    pb1 = &q->data;
    b1 = *pb1;
    b1b = b1;
    fn_1_33810(b1b, e1b, (M745SPRCMP)fn_1_32EAC);
    fn_1_32ECC();
    a = lbl_1_data_1A6C;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    end = SprqEnd(q);
    for (it = SprqBegin(q); it != end; it++) {
        obj = *it;
        (((M745PtmfObj *)obj)->*(*(M745PTMFN0 *)&fn))();
    }
    ret = fn;
}
#pragma cplusplus reset


M745SPRQ *fn_1_32630(M745SPRQ *thisP, s32 dataNum, s32 arg)
{
    thisP->f4 = arg;
    thisP->sx = lbl_1_rodata_1290;
    thisP->sy = lbl_1_rodata_1290;
    thisP->color = lbl_1_rodata_128C;
    fn_1_3343C(&thisP->tween, lbl_1_rodata_1290, 0);
    fn_1_328F0(thisP);
    fn_1_32B70(thisP, dataNum, 1);
    return thisP;
}

/* Untextured record (id -1) of size w x h with a color, full alpha. */
M745SPRQ *fn_1_326E4(M745SPRQ *thisP, GXColor *color, f32 w, f32 h, s32 prio)
{
    thisP->id = -1;
    thisP->f4 = prio;
    thisP->bmpNum = 0;
    thisP->f0C = 0;
    thisP->u0 = lbl_1_rodata_1288;
    thisP->u1 = lbl_1_rodata_1290;
    thisP->v0 = lbl_1_rodata_1288;
    thisP->v1 = lbl_1_rodata_1290;
    thisP->w = w;
    thisP->h = h;
    thisP->sx = lbl_1_rodata_1290;
    thisP->sy = lbl_1_rodata_1290;
    thisP->color = *color;
    fn_1_3343C(&thisP->tween, lbl_1_rodata_1290, 0);
    fn_1_328F0(thisP);
    return thisP;
}


M745SPRQ *fn_1_327F8(M745SPRQ *thisP, M745SPRQ *src)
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
    thisP->tween.frame = src->tween.frame;
    thisP->tween.cur = src->tween.cur;
    thisP->tween.a = src->tween.a;
    thisP->tween.b = src->tween.b;
    fn_1_328F0(thisP);
    return thisP;
}


void fn_1_328F0(M745SPRQ *item)
{
    M745OVL *n;
    M745OVL *self;
    M745OVL *r;
    M745OVL *ovl = lbl_1_bss_AAC;

    if (ovl == 0) {
        n = __nw__FUl(0x14);
        if (n != 0) {
            self = n;
            lbl_1_bss_AAC = self;
            fn_1_261A4(&self->base, 0x3EB);
            self->base.vtbl = (void **)lbl_1_data_1A78;
            self->grp = HuSprGrpCreate(1);
            HuSprGrpMemberSet(self->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_32484, 0x63));
            fn_1_1AF58();
            lbl_1_bss_AA0.count = 0;
            fn_1_32DBC(lbl_1_rodata_1288, lbl_1_rodata_1288);
            r = self;
            n = r;
        }
    }
    {
        M745SPRQ **at = lbl_1_bss_AA0.data + lbl_1_bss_AA0.count;

        VecInsert((M745INTVEC *)&lbl_1_bss_AA0, (s32 *)at, 1, (s32 *)&item);
    }
}

/* Record destructor: removes the record from the queue (std::remove + erase). */
M745SPRQ *fn_1_32A0C(M745SPRQ *thisP, s16 del)
{
    M745SPRQ **it;
    M745SPRQ **first;
    M745SPRQ **last;
    M745SPRQ **i;
    M745SPRQ **res;
    M745SPRQ **res3;
    M745SPRQ **qend;
    M745SPRQ **q2;
    M745SPRQ **b1;
    M745SPRQ **res2;
    M745SPRQ **f;
    M745SPRQ **e1;
    M745SPRQ **q1;
    M745SPRQ **e2;
    M745SPRQ **b0;

    if (thisP != 0) {
        e1 = lbl_1_bss_AA0.data + lbl_1_bss_AA0.count;
        q1 = e1;
        qend = q1;
        e2 = lbl_1_bss_AA0.data + lbl_1_bss_AA0.count;
        q2 = e2;
        last = q2;
        b0 = lbl_1_bss_AA0.data;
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
            res = fn_1_33798(i, last, first, &thisP);
        }
        res2 = res;
        res3 = res2;
        fn_1_33FE4(&lbl_1_bss_AA0, res3, qend);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Drawn width. */
f32 fn_1_32B40(M745SPRQ *thisP)
{
    return thisP->w * thisP->sx;
}

/* Drawn height. */
f32 fn_1_32B50(M745SPRQ *thisP)
{
    return thisP->h * thisP->sy;
}

/* Current alpha. */
f32 fn_1_32B60(M745SPRQ *thisP)
{
    return thisP->tween.cur;
}

s32 fn_1_32B68(M745SPRQ *thisP)
{
    return thisP->bmpNum;
}


void fn_1_32B70(M745SPRQ *thisP, s32 dataNum, u8 volatile flag) // MATCH HACK
{

    thisP->id = dataNum;
    thisP->bmpNum = fn_1_1B164(dataNum)->bmpNum;
    thisP->f0C = 0;
    thisP->u0 = lbl_1_rodata_1288;
    thisP->u1 = lbl_1_rodata_1290;
    thisP->v0 = lbl_1_rodata_1288;
    thisP->v1 = lbl_1_rodata_1290;
    if (flag != 0) {
        thisP->w = fn_1_1B164(dataNum)->bmp->sizeX;
        thisP->h = fn_1_1B164(dataNum)->bmp->sizeY;
    }
}

void fn_1_32C80(M745SPRQ *thisP, s32 bmp)
{
    thisP->f0C = bmp;
}

void fn_1_32C88(M745SPRQ *thisP, f32 u0, f32 u1, f32 v0, f32 v1)
{
    thisP->u0 = u0;
    thisP->u1 = u1;
    thisP->v0 = v0;
    thisP->v1 = v1;
}

void fn_1_32C9C(M745SPRQ *thisP, GXColor *color)
{
    thisP->color.r = color->r;
    thisP->color.g = color->g;
    thisP->color.b = color->b;
    thisP->color.a = color->a;
}

void fn_1_32CC0(M745SPRQ *thisP, u8 r, u8 g, u8 b, u8 a)
{
    thisP->color.r = r;
    thisP->color.g = g;
    thisP->color.b = b;
    thisP->color.a = a;
}

void fn_1_32CD4(M745SPRQ *thisP, f32 x, f32 y)
{
    thisP->f28 = x;
    thisP->f2C = y;
}

void fn_1_32CE0(M745SPRQ *thisP, f32 w, f32 h)
{
    thisP->w = w;
    thisP->h = h;
}


void fn_1_32CEC(M745SPRQ *thisP, f32 scale)
{
    thisP->sx = scale;
    thisP->sy = scale;
}

void fn_1_32CF8(M745SPRQ *thisP, f32 sx, f32 sy)
{
    thisP->sx = sx;
    thisP->sy = sy;
}


void fn_1_32D04(M745SPRQ *thisP, f32 target, f32 sec)
{
    f32 v;

    if (target < lbl_1_rodata_1288) {
        v = lbl_1_rodata_1288;
    } else if (target > lbl_1_rodata_1290) {
        v = lbl_1_rodata_1290;
    } else {
        v = target;
    }
    fn_1_3343C(&thisP->tween, v, (s32)SecToFramesF32(sec));
}


void fn_1_32DBC(f32 target, f32 sec)
{
    f32 v;

    if (target < lbl_1_rodata_1288) {
        v = lbl_1_rodata_1288;
    } else if (target > lbl_1_rodata_1290) {
        v = lbl_1_rodata_1290;
    } else {
        v = target;
    }
    fn_1_3343C(&lbl_1_bss_A80, v, (s32)SecToFramesF32(sec));
}

/* Global fade of the queue. */
f32 fn_1_32E70(void)
{
    return lbl_1_bss_A80.cur;
}

/* Per-record update (delegate data_C90): steps the alpha tween. */
void fn_1_32E80(M745SPRQ *thisP)
{
    fn_1_334B4(&thisP->tween);
}


s32 fn_1_32EAC(M745SPRQ *a, M745SPRQ *b)
{
    return a->f4 > b->f4;
}


void fn_1_32ECC(void)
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
    GXSetVtxDescv(lbl_1_rodata_12A0);
    GXSetVtxAttrFmtv(0, lbl_1_rodata_12B8);
}

/* Per-record draw (delegate data_C9C): textured or flat quad with alpha = color.a * alpha * global fade. */
void fn_1_32FFC(M745SPRQ *thisP)
{
    GXColor col;
    f32 hw;
    f32 hh;
    f32 x0;
    f32 x1;
    f32 y0;
    f32 y1;

    if (lbl_1_rodata_1288 == thisP->sx || lbl_1_rodata_1288 == thisP->sy || Tween_Get(&thisP->tween) <= 0.0 || thisP->color.a == 0) {
        return;
    }
    col = lbl_1_rodata_12E8;
    col.r = (s32)thisP->color.r;
    col.g = (s32)thisP->color.g;
    col.b = (s32)thisP->color.b;
    col.a = (f64)thisP->color.a * Tween_Get(&thisP->tween) * Tween_Get(&lbl_1_bss_A80);
    GXSetTevColor(GX_TEVREG0, col);
    if (thisP->bmpNum > 0) {
        fn_1_1B240(thisP->id, thisP->f0C, 0, 0, 0);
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

/* Overlay singleton deleter used by the base class. */
M745OVL *fn_1_333E0(M745OVL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_AAC = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Tween from the current value to end over total frames. */
void fn_1_3343C(M745TWEEN *t, f32 end, s32 total)
{
    fn_1_33480(t, t->cur, end, total);
}

void fn_1_33480(M745TWEEN *t, f32 start, f32 end, s32 total)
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

/* Steps the tween; returns the new value. */
f32 fn_1_334B4(M745TWEEN *t)
{
    f32 v = t->cur;

    if (t->frame <= t->total) {
        f64 num;
        f64 r;

        num = (f64)(t->frame = t->frame + 1);
        r = num / (f64)(t->total + 1);
        v = t->a * (1.0 - r) + t->b * r;
        t->cur = v;
    }
    return v;
}

/* Deletes every queued record (each one removes itself from the queue), then empties the queue. */
void fn_1_33594(M745SPRQVEC *v)
{
    M745SPRQ **fit;
    M745SPRQ **pos;
    M745SPRQ **first;
    M745SPRQ **qend;
    M745SPRQ **it;
    M745SPRQ **last;
    M745SPRQ **i;
    M745SPRQ **res;
    M745SPRQ **eres;
    M745SPRQ **ee;
    M745SPRQ ***pb;
    M745SPRQ ***pe;
    M745SPRQ **end;
    M745SPRQ **le1;
    M745SPRQ *volatile rec; // MATCH HACK
    M745SPRQ **fb1;
    M745SPRQ **res2;
    M745SPRQ **ff;
    u32 n;
    M745SPRQ **b0;
    M745SPRQ **b1;
    M745SPRQ **e0;
    M745SPRQ **e1;
    M745SPRQ **qe0;
    M745SPRQ **qe1;
    M745SPRQ **le0;
    M745SPRQ **fb0;
    M745SPRQ **ee0;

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
            qe0 = lbl_1_bss_AA0.data + lbl_1_bss_AA0.count;
            qe1 = qe0;
            qend = qe1;
            le0 = lbl_1_bss_AA0.data + lbl_1_bss_AA0.count;
            le1 = le0;
            last = le1;
            fb0 = lbl_1_bss_AA0.data;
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
                res = fn_1_33798(i, last, first, (M745SPRQ **)&rec);
            }
            res2 = res;
            pos = res2;
            if (pos == qend) {
                eres = pos;
            } else {
                ee0 = lbl_1_bss_AA0.data + lbl_1_bss_AA0.count;
                ee = ee0;
                n = ee - qend;
                if (n != 0) {
                    fn_1_337CC(qend, ee, pos);
                }
                lbl_1_bss_AA0.count -= qend - pos;
                eres = pos;
            }
            (void)eres; // MATCH HACK
            OpDelete(rec);
        }
    }
    v->count = 0;
}


M745SPRQ **fn_1_33798(M745SPRQ **first, M745SPRQ **last, M745SPRQ **out, M745SPRQ **val)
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
M745SPRQ **fn_1_337CC(M745SPRQ **first, M745SPRQ **last, M745SPRQ **out)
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


void fn_1_33810(M745SPRQ **first, M745SPRQ **last, M745SPRCMP cmp)
{
    s32 n;
    M745SPRQ **piv;
    M745SPRQ **i;
    M745SPRQ **j;
    const s32 range = 5;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_33D10(first, last, cmp);
            break;
        }
        if (lbl_1_bss_AB4 == 0) {
            lbl_1_bss_AB0 = -4;
            lbl_1_bss_AB4 = 1;
        }
        i = first + (n / 4 + lbl_1_bss_AB0 % range);
        if ((lbl_1_bss_AB0 = lbl_1_bss_AB0 + 1) >= 5) {
            lbl_1_bss_AB0 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_AB0 % range);
        if ((lbl_1_bss_AB0 = lbl_1_bss_AB0 + 1) >= 5) {
            lbl_1_bss_AB0 = -4;
        }
        piv = last - 1;
        fn_1_33BF0(i, j, piv, cmp);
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
            M745_SWAP(i, j);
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
                M745_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M745_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M745_SWAP(i, j);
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
                    M745_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_33810(first, i, cmp);
            first = i;
        } else {
            fn_1_33810(i, last, cmp);
            last = i;
        }
    }
}


void fn_1_33BF0(M745SPRQ **a, M745SPRQ **b, M745SPRQ **c, M745SPRCMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M745_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M745_SWAP(a, b);
            }
            if ((u8)ac) {
                M745_SWAP(b, c);
            } else {
                M745_SWAP(a, c);
            }
        }
    }
}


void fn_1_33D10(M745SPRQ **first, M745SPRQ **last, M745SPRCMP cmp)
{
    M745SPRQ **end;
    M745SPRQ **i;
    M745SPRQ **min;
    M745SPRQ **m2;
    M745SPRQ **m3;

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
                M745_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* Static constructor of this unit: zero tween and empty queue, destructor registered. */
void fn_1_33DCC(void)
{
    f32 old = lbl_1_bss_A80.cur;
    M745SPRQVEC *q;
    M745SPRQVEC *q2;
    M745SPRQVEC *q3;

    lbl_1_bss_A80.total = 0;
    lbl_1_bss_A80.frame = 0;
    lbl_1_bss_A80.cur = lbl_1_rodata_1288;
    lbl_1_bss_A80.a = lbl_1_rodata_1288;
    lbl_1_bss_A80.b = lbl_1_rodata_1288;
    q = &lbl_1_bss_AA0;
    q2 = q;
    q2->cap = 0;
    q2->count = 0;
    q2->data = NULL;
    q3 = q;
    fn_1_1C3FC(q3, fn_1_33EC4, (void **)&lbl_1_bss_A94);
    (void)old; // MATCH HACK
}

/* Queue vector destructor (registered by the static constructor). */
M745SPRQVEC *fn_1_33EC4(M745SPRQVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                M745SPRQ **const *p = &thisP->data;

                if (*p != 0) {
                    M745SPRQ ***q = &thisP->data;
                    M745SPRQ **d = *q;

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

M745SPRQVEC *fn_1_33F58(M745SPRQVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            M745SPRQ **const *p = &thisP->data;

            if (*p != 0) {
                M745SPRQ ***q = &thisP->data;
                M745SPRQ **d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


M745SPRQ **fn_1_33FE4(M745SPRQVEC *v, M745SPRQ **first, M745SPRQ **last)
{
    M745SPRQ **end2;
    M745SPRQ ***pd;
    u32 rem;
    M745SPRQ **dst;
    M745SPRQ **end;
    M745SPRQ **src;

    if (first == last) {
        return first;
    }
    pd = &v->data;
    end = *pd + v->count;
    end2 = end;
    rem = end2 - last;
    if (rem != 0) {
        dst = first;
        src = last;
        while (src < end2) {
            *dst = *src;
            src++;
            dst++;
        }
    }
    v->count -= last - first;
    return first;
}


M745OSTHREAD *fn_1_3408C(M745OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_1C64C(words * 4);

    os->stackMem = stack;
    fn_1_34190(os, func, arg, stack, words, prio, attr);
    return os;
}


M745OSTHREAD *fn_1_34114(M745OSTHREAD *os, void *(*volatile func)(void *), void *volatile arg, u32 *volatile stack, u32 volatile stackSize, s32 volatile prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    fn_1_34190(os, func, arg, stack, words, prio, attr);
    return os;
}


void fn_1_34190(M745OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_34480(stack, stackWords);
    fn_1_3440C(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_1AC0, 0x66, lbl_1_data_1ACB);
    }
}


M745OSTHREAD *fn_1_34254(M745OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_AB8 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_3436C(os);
            printf(lbl_1_data_1AE4, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_1C730(os->stackMem);
        if (del > 0) {
            OpDelete(os);
        }
    }
    return os;
}


s32 fn_1_3436C(M745OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_3440C(base, 1) != 0) {
        OSPanic(lbl_1_data_1AC0, 0x85, lbl_1_data_1B21);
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


s32 fn_1_3440C(u32 *stack, s32 mode)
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


void fn_1_34480(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_AB8 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}


M745TIMER *fn_1_344CC(M745TIMER *t, s32 volatile kind)
{
    switch (kind) {
        case 0:
            t->timer = MgTimerCreate(0);
            break;
        case 1:
            t->timer = MgTimerCreate(1);
            break;
        case 2:
            t->timer = MgTimerCreate(2);
            break;
        default:
            (void)0; // MATCH HACK
            break;
    }
    fn_1_34670(t, 2, 0);
    return t;
}


M745TIMER *fn_1_34564(M745TIMER *t, s16 del)
{
    if (t != 0) {
        MgTimerKill(t->timer);
        if (del > 0) {
            OpDelete(t);
        }
    }
    return t;
}


void fn_1_345B8(M745TIMER *t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}


s32 fn_1_34600(M745TIMER *t)
{
    return MgTimerValueGet(t->timer);
}


void fn_1_34630(M745TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}


M745TIMER *fn_1_34670(M745TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_1398[t->timer->type][xIdx];
    y = lbl_1_rodata_13BC[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}


void fn_1_34720(M745TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}


void fn_1_34760(M745TIMER *t, s32 offType)
{
    switch (offType) {
        case 0:
            MgTimerModeOnSet(t->timer, 0);
            break;
        case 1:
            MgTimerModeOnSet(t->timer, 1);
            break;
        case 2:
            MgTimerModeOnSet(t->timer, 2);
            return;
    }
}


void fn_1_347E4(M745TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}


void fn_1_34814(M745TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}


void fn_1_34840(M745TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}


void fn_1_34870(M745TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}


u8 fn_1_348AC(M745TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}


void fn_1_348EC(M745TIMER *t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}


void fn_1_34938(M745TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}


