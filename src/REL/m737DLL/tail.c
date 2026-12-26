#include "dolphin.h"
#include "game/flag.h"
#include "game/mgtimer.h"
#include "game/sprite.h"
extern void printf(const char *fmt, ...);
extern void *fn_1_180AC(u32 size);
extern void fn_1_1812C(void *ptr);
extern void fn_1_18190(void *ptr);
typedef struct M737Sem_s {
    /* 0x0 */ OSThreadQueue queue;
    /* 0x8 */ s32 count;
} M737SEM;
extern void OSInitSemaphore(M737SEM *sem, s32 count);
extern s32 OSWaitSemaphore(M737SEM *sem);
extern s32 OSSignalSemaphore(M737SEM *sem);
#define STACK_MAGIC 0xDEADBABE
typedef struct M737OSThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ u32 *stackMem;
    /* 0x31C */ u8 pad31C[4];
} M737OSTHREAD;
struct M737Thread_s;
typedef struct M737ThreadVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M737Thread_s *(*dtor)(struct M737Thread_s *, s16);
    /* 0xC */ void (*run)(struct M737Thread_s *, void *);
} M737THREADVT;
typedef struct M737Thread_s {
    /* 0x000 */ M737THREADVT *vt;
    /* 0x004 */ u8 pad4[4];
    /* 0x008 */ M737OSTHREAD os;
    /* 0x328 */ M737SEM sem;
    /* 0x334 */ void *retVal;
} M737THREAD;
extern char lbl_1_data_CF0[];
extern char lbl_1_data_CFB[];
extern char lbl_1_data_D14[];
extern char lbl_1_data_D51[];
extern u8 lbl_1_bss_AB0;
extern M737THREADVT lbl_1_data_C80;
M737THREAD *fn_1_2C6D0(M737THREAD *thread, u32 stackSize);
M737THREAD *fn_1_2C74C(M737THREAD *thread, s16 del);
void *fn_1_2C8DC(void *volatile arg);
M737OSTHREAD *fn_1_2E7A4(M737OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr);
M737OSTHREAD *fn_1_2E82C(M737OSTHREAD *os, void *(*volatile func)(void *), void *volatile arg, u32 *volatile stack, u32 volatile stackSize, s32 volatile prio, u16 attr);
void fn_1_2E8A8(M737OSTHREAD *os, void *(*func)(void *), void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr);
M737OSTHREAD *fn_1_2E96C(M737OSTHREAD *os, s16 del);
s32 fn_1_2EA84(M737OSTHREAD *os);
s32 fn_1_2EB24(u32 *stack, s32 mode);
void fn_1_2EB98(u32 *stack, s32 words);
typedef struct M737Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M737TIMER;
extern f32 lbl_1_rodata_C18[3][3];
extern f32 lbl_1_rodata_C3C[3][2];
M737TIMER *fn_1_2ED88(M737TIMER *t, s32 xIdx, s32 yIdx);

/* ---- Sprite draw queue (same unit as m708DLL tail.c): records drawn by one HuSpr func each frame ---- */

/* Linear tween: value goes from a to b over total+1 steps. */
typedef struct M737Tween_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 frame;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 a;
    /* 0x10 */ f32 b;
} M737TWEEN; /* size 0x14 */

/* Draw record (0x50 bytes). */
typedef struct M737SprQ_s {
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
    /* 0x3C */ M737TWEEN tween; /* alpha */
    /* 0x50 */
} M737SPRQ;

typedef struct M737SprQVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M737SPRQ **data;
} M737SPRQVEC;

typedef u8 (*M737SPRCMP)(M737SPRQ *, M737SPRQ *);

typedef struct M737IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M737INTVEC;

/* Member function pointer {this adjust, vtable index or -1, function}. */
typedef struct M737Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M737DELEGATE;

/* Engine object base (built by fn_1_21CB4): list node, vtable, type id. */
typedef struct M737Obj_s {
    /* 0x0 */ void *node[2];
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M737OBJ;

/* Overlay singleton (bss_AA4, vtable data_CA8, type 0x3EB): sprite group running the queue draw func. */
typedef struct M737Ovl_s {
    /* 0x00 */ M737OBJ base;
    /* 0x10 */ s16 grp;
} M737OVL;

#define M737_SWAP(a, b)           \
    {                             \
        M737SPRQ *swapTmp = *(a); \
        *(a) = *(b);              \
        *(b) = swapTmp;           \
    }

extern M737TWEEN lbl_1_bss_A78; /* global fade of the whole queue */
extern u8 lbl_1_bss_A8C[0xC]; /* destructor chain node for bss_A98 */
extern M737SPRQVEC lbl_1_bss_A98;
extern M737OVL *lbl_1_bss_AA4;
extern s32 lbl_1_bss_AA8;
extern s8 lbl_1_bss_AAC; /* pivot offset initialized */
extern u8 lbl_1_data_CA8[];
extern M737DELEGATE lbl_1_data_C90;
extern M737DELEGATE lbl_1_data_C9C;
extern f32 lbl_1_rodata_B08;
extern GXColor lbl_1_rodata_B0C;
extern f32 lbl_1_rodata_B10;
extern GXVtxDescList lbl_1_rodata_B20[];
extern GXVtxAttrFmtList lbl_1_rodata_B38[];
extern GXColor lbl_1_rodata_B68;

/* main.c helpers */
extern void *fn_1_1802C(u32 size); /* operator new */
extern void fn_1_54BC(M737INTVEC *vec, s32 *pos, s32 n, s32 *val); /* vector insert */
extern f32 fn_1_1174C(f32 sec); /* seconds to frames */
extern void fn_1_169B8(void);
extern void fn_1_16A38(void);
extern ANIMDATA *fn_1_16BC4(s32 id);
extern void fn_1_16CA0(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
extern void fn_1_17E5C(void *obj, void *dtor, void *node); /* register a static object destructor */
extern void __ptmf_scall(void);
extern void *fn_1_21CB4(void *obj, s32 type);
extern void *fn_1_21D90(void *obj, s16 del);

M737OVL *fn_1_2C938(M737OVL *thisP);
M737OVL *fn_1_2C9E4(M737OVL *thisP, s16 del);
void fn_1_2CA84(M737OVL *thisP);
void fn_1_2CB9C(void);
void fn_1_2D008(M737SPRQ *item);
void fn_1_2D288(M737SPRQ *thisP, s32 dataNum, u8 volatile flag);
void fn_1_2D4D4(f32 target, f32 sec);
s32 fn_1_2D5C4(M737SPRQ *a, M737SPRQ *b);
void fn_1_2D5E4(void);
void fn_1_2DB54(M737TWEEN *t, f32 end, s32 total);
void fn_1_2DB98(M737TWEEN *t, f32 start, f32 end, s32 total);
f32 fn_1_2DBCC(M737TWEEN *t);
void fn_1_2DCAC(M737SPRQVEC *v);
M737SPRQ **fn_1_2DEB0(M737SPRQ **first, M737SPRQ **last, M737SPRQ **out, M737SPRQ **val);
M737SPRQ **fn_1_2DEE4(M737SPRQ **first, M737SPRQ **last, M737SPRQ **out);
void fn_1_2DF28(M737SPRQ **first, M737SPRQ **last, M737SPRCMP cmp);
void fn_1_2E308(M737SPRQ **a, M737SPRQ **b, M737SPRQ **c, M737SPRCMP cmp);
void fn_1_2E428(M737SPRQ **first, M737SPRQ **last, M737SPRCMP cmp);
M737SPRQVEC *fn_1_2E5DC(M737SPRQVEC *thisP, s16 del);
M737SPRQ **fn_1_2E6FC(M737SPRQVEC *v, M737SPRQ **first, M737SPRQ **last);


void fn_1_2C6A8(void) { }


s32 fn_1_2C6AC(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}


M737THREAD *fn_1_2C6D0(M737THREAD *thread, u32 stackSize)
{
    s32 prio;

    thread->vt = &lbl_1_data_C80;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_2E7A4(&thread->os, (void *(*)(void *))fn_1_2C8DC, thread, stackSize, prio, 1);
    OSInitSemaphore(&thread->sem, 0);
    return thread;
}


M737THREAD *fn_1_2C74C(M737THREAD *thread, s16 del)
{
    if (thread != 0) {
        thread->vt = &lbl_1_data_C80;
        fn_1_2E96C(&thread->os, -1);
        if (del > 0) {
            fn_1_1812C(thread);
        }
    }
    return thread;
}


u8 fn_1_2C7B0(M737THREAD *thread)
{
    OSThread *t = &thread->os.thread;

    return OSIsThreadTerminated(t) != 0;
}


void *fn_1_2C7F8(M737THREAD *thread, void *arg)
{
    M737OSTHREAD *a = &thread->os;
    M737OSTHREAD *b;
    M737SEM *c;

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


void *fn_1_2C87C(M737THREAD *thread, void *val)
{
    M737SEM *c;
    M737OSTHREAD *b;

    thread->retVal = *(void *volatile *)&val;
    c = &thread->sem;
    OSSignalSemaphore(c);
    b = &thread->os;
    OSSuspendThread(&b->thread);
    return thread->retVal;
}


#pragma cplusplus on
/* The thread object's virtual interface: slot 0xC is the thread body (m708 ThreadEntry). */
class M737ThreadV {
public:
    virtual void Dtor();
    virtual void Run(void *arg);
};
extern "C" void *fn_1_2C8DC(void *volatile arg)
{
    M737THREAD *thread = (M737THREAD *)arg;
    M737SEM *sem;

    ((M737ThreadV *)thread)->Run(thread->retVal);
    sem = &thread->sem;
    OSSignalSemaphore(sem);
    return NULL;
}
#pragma cplusplus reset

/* Overlay constructor: becomes the singleton, creates the sprite group with the queue draw func, clears the queue. */
M737OVL *fn_1_2C938(M737OVL *thisP)
{
    lbl_1_bss_AA4 = thisP;
    fn_1_21CB4(thisP, 0x3EB);
    thisP->base.vtbl = (void **)lbl_1_data_CA8;
    thisP->grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(thisP->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_2CB9C, 0x63));
    fn_1_169B8();
    lbl_1_bss_A98.count = 0;
    fn_1_2D4D4(lbl_1_rodata_B08, lbl_1_rodata_B08);
    return thisP;
}

/* Overlay destructor: frees every queued record, kills the sprite group. */
M737OVL *fn_1_2C9E4(M737OVL *thisP, s16 del)
{
    if (thisP != 0) {
        M737SPRQVEC *q;

        thisP->base.vtbl = (void **)lbl_1_data_CA8;
        q = &lbl_1_bss_A98;
        fn_1_2DCAC(q);
        HuSprGrpKill(thisP->grp);
        fn_1_16A38();
        fn_1_21D90(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_AA4 = NULL;
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}

static M737SPRQ **SprqBegin(M737SPRQVEC *v)
{
    M737SPRQ ***p = &v->data;

    return *p;
}

static M737SPRQ **SprqEnd(M737SPRQVEC *v)
{
    M737SPRQ ***p = &v->data;

    return *p + v->count;
}

/* Current value of a tween. */
inline f32 Tween_Get(M737TWEEN *t)
{
    return t->cur;
}

#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M737PtmfObj {};
typedef void (M737PtmfObj::*M737PTMFN0)();

/* Overlay update: steps the global fade, then each record's alpha tween (delegate data_C90 = fn_1_2D598). */
extern "C" void fn_1_2CA84(M737OVL *self)
{
    M737SPRQ **end;
    M737SPRQVEC *q;
    M737DELEGATE ret;
    M737DELEGATE fn;
    M737DELEGATE c;
    M737DELEGATE a;
    M737DELEGATE b;
    M737DELEGATE *p2;
    M737SPRQ **it;
    M737SPRQ *obj;
    M737DELEGATE *p1;

    fn_1_2DBCC(&lbl_1_bss_A78);
    q = &lbl_1_bss_A98;
    a = lbl_1_data_C90;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    (void)p1; // MATCH HACK
    end = SprqEnd(q);
    for (it = SprqBegin(q); it != end; it++) {
        obj = *it;
        (((M737PtmfObj *)obj)->*(*(M737PTMFN0 *)&fn))();
    }
    ret = fn;
}

/* Draw callback of the overlay: sorts the queued records, sets GX state and calls each record's draw delegate. */
extern "C" void fn_1_2CB9C(void)
{
    M737SPRQ **end;
    M737SPRQ *obj;
    f32 fade;
    f32 *fp;
    f32 *fp2;
    M737SPRQVEC *q;
    M737DELEGATE ret;
    M737DELEGATE fn;
    M737DELEGATE c;
    M737DELEGATE a;
    M737DELEGATE b;
    M737DELEGATE *p1;
    M737SPRQ ***pe1;
    M737SPRQ ***pb1;
    M737DELEGATE *p2;
    M737SPRQ **it;
    M737SPRQ **e1;
    M737SPRQ **e1b;
    M737SPRQ **b1;
    M737SPRQ **b1b;

    fade = Tween_Get(&lbl_1_bss_A78);
    fp = &fade;
    fp2 = fp;
    if (*fp2 <= lbl_1_rodata_B08) {
        return;
    }
    q = &lbl_1_bss_A98;
    if ((u32)q->count == 0) {
        return;
    }
    pe1 = &q->data;
    e1 = *pe1 + q->count;
    e1b = e1;
    pb1 = &q->data;
    b1 = *pb1;
    b1b = b1;
    fn_1_2DF28(b1b, e1b, (M737SPRCMP)fn_1_2D5C4);
    fn_1_2D5E4();
    a = lbl_1_data_C9C;
    b = a;
    c = b;
    p1 = &c;
    p2 = &c;
    fn = *p2;
    end = SprqEnd(q);
    for (it = SprqBegin(q); it != end; it++) {
        obj = *it;
        (((M737PtmfObj *)obj)->*(*(M737PTMFN0 *)&fn))();
    }
    ret = fn;
}
#pragma cplusplus reset


M737SPRQ *fn_1_2CD48(M737SPRQ *thisP, s32 dataNum, s32 arg)
{
    thisP->f4 = arg;
    thisP->sx = lbl_1_rodata_B10;
    thisP->sy = lbl_1_rodata_B10;
    thisP->color = lbl_1_rodata_B0C;
    fn_1_2DB54(&thisP->tween, lbl_1_rodata_B10, 0);
    fn_1_2D008(thisP);
    fn_1_2D288(thisP, dataNum, 1);
    return thisP;
}

/* Untextured record (id -1) of size w x h with a color, full alpha. */
M737SPRQ *fn_1_2CDFC(M737SPRQ *thisP, GXColor *color, f32 w, f32 h, s32 prio)
{
    thisP->id = -1;
    thisP->f4 = prio;
    thisP->bmpNum = 0;
    thisP->f0C = 0;
    thisP->u0 = lbl_1_rodata_B08;
    thisP->u1 = lbl_1_rodata_B10;
    thisP->v0 = lbl_1_rodata_B08;
    thisP->v1 = lbl_1_rodata_B10;
    thisP->w = w;
    thisP->h = h;
    thisP->sx = lbl_1_rodata_B10;
    thisP->sy = lbl_1_rodata_B10;
    thisP->color = *color;
    fn_1_2DB54(&thisP->tween, lbl_1_rodata_B10, 0);
    fn_1_2D008(thisP);
    return thisP;
}


M737SPRQ *fn_1_2CF10(M737SPRQ *thisP, M737SPRQ *src)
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
    fn_1_2D008(thisP);
    return thisP;
}


void fn_1_2D008(M737SPRQ *item)
{
    M737OVL *n;
    M737OVL *self;
    M737OVL *r;
    M737OVL *ovl = lbl_1_bss_AA4;

    if (ovl == 0) {
        n = fn_1_1802C(0x14);
        if (n != 0) {
            self = n;
            lbl_1_bss_AA4 = self;
            fn_1_21CB4(&self->base, 0x3EB);
            self->base.vtbl = (void **)lbl_1_data_CA8;
            self->grp = HuSprGrpCreate(1);
            HuSprGrpMemberSet(self->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_2CB9C, 0x63));
            fn_1_169B8();
            lbl_1_bss_A98.count = 0;
            fn_1_2D4D4(lbl_1_rodata_B08, lbl_1_rodata_B08);
            r = self;
            n = r;
        }
    }
    {
        M737SPRQ **at = lbl_1_bss_A98.data + lbl_1_bss_A98.count;

        fn_1_54BC((M737INTVEC *)&lbl_1_bss_A98, (s32 *)at, 1, (s32 *)&item);
    }
}

/* Record destructor: removes the record from the queue (std::remove + erase). */
M737SPRQ *fn_1_2D124(M737SPRQ *thisP, s16 del)
{
    M737SPRQ **it;
    M737SPRQ **first;
    M737SPRQ **last;
    M737SPRQ **i;
    M737SPRQ **res;
    M737SPRQ **res3;
    M737SPRQ **qend;
    M737SPRQ **q2;
    M737SPRQ **b1;
    M737SPRQ **res2;
    M737SPRQ **f;
    M737SPRQ **e1;
    M737SPRQ **q1;
    M737SPRQ **e2;
    M737SPRQ **b0;

    if (thisP != 0) {
        e1 = lbl_1_bss_A98.data + lbl_1_bss_A98.count;
        q1 = e1;
        qend = q1;
        e2 = lbl_1_bss_A98.data + lbl_1_bss_A98.count;
        q2 = e2;
        last = q2;
        b0 = lbl_1_bss_A98.data;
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
            res = fn_1_2DEB0(i, last, first, &thisP);
        }
        res2 = res;
        res3 = res2;
        fn_1_2E6FC(&lbl_1_bss_A98, res3, qend);
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}

/* Drawn width. */
f32 fn_1_2D258(M737SPRQ *thisP)
{
    return thisP->w * thisP->sx;
}

/* Drawn height. */
f32 fn_1_2D268(M737SPRQ *thisP)
{
    return thisP->h * thisP->sy;
}

/* Current alpha. */
f32 fn_1_2D278(M737SPRQ *thisP)
{
    return thisP->tween.cur;
}

s32 fn_1_2D280(M737SPRQ *thisP)
{
    return thisP->bmpNum;
}


void fn_1_2D288(M737SPRQ *thisP, s32 dataNum, u8 volatile flag) // MATCH HACK
{

    thisP->id = dataNum;
    thisP->bmpNum = fn_1_16BC4(dataNum)->bmpNum;
    thisP->f0C = 0;
    thisP->u0 = lbl_1_rodata_B08;
    thisP->u1 = lbl_1_rodata_B10;
    thisP->v0 = lbl_1_rodata_B08;
    thisP->v1 = lbl_1_rodata_B10;
    if (flag != 0) {
        thisP->w = fn_1_16BC4(dataNum)->bmp->sizeX;
        thisP->h = fn_1_16BC4(dataNum)->bmp->sizeY;
    }
}

void fn_1_2D398(M737SPRQ *thisP, s32 bmp)
{
    thisP->f0C = bmp;
}

void fn_1_2D3A0(M737SPRQ *thisP, f32 u0, f32 u1, f32 v0, f32 v1)
{
    thisP->u0 = u0;
    thisP->u1 = u1;
    thisP->v0 = v0;
    thisP->v1 = v1;
}

void fn_1_2D3B4(M737SPRQ *thisP, GXColor *color)
{
    thisP->color.r = color->r;
    thisP->color.g = color->g;
    thisP->color.b = color->b;
    thisP->color.a = color->a;
}

void fn_1_2D3D8(M737SPRQ *thisP, u8 r, u8 g, u8 b, u8 a)
{
    thisP->color.r = r;
    thisP->color.g = g;
    thisP->color.b = b;
    thisP->color.a = a;
}

void fn_1_2D3EC(M737SPRQ *thisP, f32 x, f32 y)
{
    thisP->f28 = x;
    thisP->f2C = y;
}

void fn_1_2D3F8(M737SPRQ *thisP, f32 w, f32 h)
{
    thisP->w = w;
    thisP->h = h;
}


void fn_1_2D404(M737SPRQ *thisP, f32 scale)
{
    thisP->sx = scale;
    thisP->sy = scale;
}

void fn_1_2D410(M737SPRQ *thisP, f32 sx, f32 sy)
{
    thisP->sx = sx;
    thisP->sy = sy;
}


void fn_1_2D41C(M737SPRQ *thisP, f32 target, f32 sec)
{
    f32 v;

    if (target < lbl_1_rodata_B08) {
        v = lbl_1_rodata_B08;
    } else if (target > lbl_1_rodata_B10) {
        v = lbl_1_rodata_B10;
    } else {
        v = target;
    }
    fn_1_2DB54(&thisP->tween, v, (s32)fn_1_1174C(sec));
}


void fn_1_2D4D4(f32 target, f32 sec)
{
    f32 v;

    if (target < lbl_1_rodata_B08) {
        v = lbl_1_rodata_B08;
    } else if (target > lbl_1_rodata_B10) {
        v = lbl_1_rodata_B10;
    } else {
        v = target;
    }
    fn_1_2DB54(&lbl_1_bss_A78, v, (s32)fn_1_1174C(sec));
}

/* Global fade of the queue. */
f32 fn_1_2D588(void)
{
    return lbl_1_bss_A78.cur;
}

/* Per-record update (delegate data_C90): steps the alpha tween. */
void fn_1_2D598(M737SPRQ *thisP)
{
    fn_1_2DBCC(&thisP->tween);
}


s32 fn_1_2D5C4(M737SPRQ *a, M737SPRQ *b)
{
    return a->f4 > b->f4;
}


void fn_1_2D5E4(void)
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
    GXSetVtxDescv(lbl_1_rodata_B20);
    GXSetVtxAttrFmtv(0, lbl_1_rodata_B38);
}

/* Per-record draw (delegate data_C9C): textured or flat quad with alpha = color.a * alpha * global fade. */
void fn_1_2D714(M737SPRQ *thisP)
{
    GXColor col;
    f32 hw;
    f32 hh;
    f32 x0;
    f32 x1;
    f32 y0;
    f32 y1;

    if (lbl_1_rodata_B08 == thisP->sx || lbl_1_rodata_B08 == thisP->sy || Tween_Get(&thisP->tween) <= 0.0 || thisP->color.a == 0) {
        return;
    }
    col = lbl_1_rodata_B68;
    col.r = (s32)thisP->color.r;
    col.g = (s32)thisP->color.g;
    col.b = (s32)thisP->color.b;
    col.a = (f64)thisP->color.a * Tween_Get(&thisP->tween) * Tween_Get(&lbl_1_bss_A78);
    GXSetTevColor(GX_TEVREG0, col);
    if (thisP->bmpNum > 0) {
        fn_1_16CA0(thisP->id, thisP->f0C, 0, 0, 0);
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
M737OVL *fn_1_2DAF8(M737OVL *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_AA4 = NULL;
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}

/* Tween from the current value to end over total frames. */
void fn_1_2DB54(M737TWEEN *t, f32 end, s32 total)
{
    fn_1_2DB98(t, t->cur, end, total);
}

void fn_1_2DB98(M737TWEEN *t, f32 start, f32 end, s32 total)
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
f32 fn_1_2DBCC(M737TWEEN *t)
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
void fn_1_2DCAC(M737SPRQVEC *v)
{
    M737SPRQ **fit;
    M737SPRQ **pos;
    M737SPRQ **first;
    M737SPRQ **qend;
    M737SPRQ **it;
    M737SPRQ **last;
    M737SPRQ **i;
    M737SPRQ **res;
    M737SPRQ **eres;
    M737SPRQ **ee;
    M737SPRQ ***pb;
    M737SPRQ ***pe;
    M737SPRQ **end;
    M737SPRQ **le1;
    M737SPRQ *volatile rec; // MATCH HACK
    M737SPRQ **fb1;
    M737SPRQ **res2;
    M737SPRQ **ff;
    u32 n;
    M737SPRQ **b0;
    M737SPRQ **b1;
    M737SPRQ **e0;
    M737SPRQ **e1;
    M737SPRQ **qe0;
    M737SPRQ **qe1;
    M737SPRQ **le0;
    M737SPRQ **fb0;
    M737SPRQ **ee0;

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
            qe0 = lbl_1_bss_A98.data + lbl_1_bss_A98.count;
            qe1 = qe0;
            qend = qe1;
            le0 = lbl_1_bss_A98.data + lbl_1_bss_A98.count;
            le1 = le0;
            last = le1;
            fb0 = lbl_1_bss_A98.data;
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
                res = fn_1_2DEB0(i, last, first, (M737SPRQ **)&rec);
            }
            res2 = res;
            pos = res2;
            if (pos == qend) {
                eres = pos;
            } else {
                ee0 = lbl_1_bss_A98.data + lbl_1_bss_A98.count;
                ee = ee0;
                n = ee - qend;
                if (n != 0) {
                    fn_1_2DEE4(qend, ee, pos);
                }
                lbl_1_bss_A98.count -= qend - pos;
                eres = pos;
            }
            (void)eres; // MATCH HACK
            fn_1_1812C(rec);
        }
    }
    v->count = 0;
}


M737SPRQ **fn_1_2DEB0(M737SPRQ **first, M737SPRQ **last, M737SPRQ **out, M737SPRQ **val)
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
M737SPRQ **fn_1_2DEE4(M737SPRQ **first, M737SPRQ **last, M737SPRQ **out)
{
    M737SPRQ **src;
    M737SPRQ **dst;

    dst = out;
    src = first;
    while (src < last) {
        *dst = *src;
        src++;
        dst++;
    }
    return dst;
}


void fn_1_2DF28(M737SPRQ **first, M737SPRQ **last, M737SPRCMP cmp)
{
    s32 n;
    M737SPRQ **piv;
    M737SPRQ **i;
    M737SPRQ **j;
    const s32 range = 5;

    for (;;) {
        n = last - first;
        if (n <= 1) {
            break;
        }
        if (n <= 20) {
            fn_1_2E428(first, last, cmp);
            break;
        }
        if (lbl_1_bss_AAC == 0) {
            lbl_1_bss_AA8 = -4;
            lbl_1_bss_AAC = 1;
        }
        i = first + (n / 4 + lbl_1_bss_AA8 % range);
        if ((lbl_1_bss_AA8 = lbl_1_bss_AA8 + 1) >= 5) {
            lbl_1_bss_AA8 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_AA8 % range);
        if ((lbl_1_bss_AA8 = lbl_1_bss_AA8 + 1) >= 5) {
            lbl_1_bss_AA8 = -4;
        }
        piv = last - 1;
        fn_1_2E308(i, j, piv, cmp);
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
            M737_SWAP(i, j);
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
                M737_SWAP(i, j);
                i++;
            }
        }
        if (i == first) {
            M737_SWAP(i, piv);
            i++;
            j = last;
            if (!cmp(*first, *--j)) {
                for (; i != last && !cmp(*first, *i); i++) {
                }
                if (i < j) {
                    M737_SWAP(i, j);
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
                    M737_SWAP(i, j);
                    i++;
                }
            }
            first = i;
        } else if (i - first < last - i) {
            fn_1_2DF28(first, i, cmp);
            first = i;
        } else {
            fn_1_2DF28(i, last, cmp);
            last = i;
        }
    }
}


void fn_1_2E308(M737SPRQ **a, M737SPRQ **b, M737SPRQ **c, M737SPRCMP cmp)
{
    s32 ac;
    s32 cb;

    ac = !cmp(*c, *a);
    cb = !cmp(*b, *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M737_SWAP(a, b);
        } else {
            if (cmp(*b, *a)) {
                M737_SWAP(a, b);
            }
            if ((u8)ac) {
                M737_SWAP(b, c);
            } else {
                M737_SWAP(a, c);
            }
        }
    }
}


void fn_1_2E428(M737SPRQ **first, M737SPRQ **last, M737SPRCMP cmp)
{
    M737SPRQ **end;
    M737SPRQ **i;
    M737SPRQ **min;
    M737SPRQ **m2;
    M737SPRQ **m3;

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
                M737_SWAP(m3, first);
            }
            first++;
        }
    }
}

/* Static constructor of this unit: zero tween and empty queue, destructor registered. */
void fn_1_2E4E4(void)
{
    f32 old = lbl_1_bss_A78.cur;
    M737SPRQVEC *q;
    M737SPRQVEC *q2;
    M737SPRQVEC *q3;

    lbl_1_bss_A78.total = 0;
    lbl_1_bss_A78.frame = 0;
    lbl_1_bss_A78.cur = lbl_1_rodata_B08;
    lbl_1_bss_A78.a = lbl_1_rodata_B08;
    lbl_1_bss_A78.b = lbl_1_rodata_B08;
    q = &lbl_1_bss_A98;
    q2 = q;
    q2->cap = 0;
    q2->count = 0;
    q2->data = NULL;
    q3 = q;
    fn_1_17E5C(q3, fn_1_2E5DC, (void **)&lbl_1_bss_A8C);
    (void)old; // MATCH HACK
}

/* Queue vector destructor (registered by the static constructor). */
M737SPRQVEC *fn_1_2E5DC(M737SPRQVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                M737SPRQ **const *p = &thisP->data;

                if (*p != 0) {
                    M737SPRQ ***q = &thisP->data;
                    M737SPRQ **d = *q;

                    fn_1_1812C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}

M737SPRQVEC *fn_1_2E670(M737SPRQVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            M737SPRQ **const *p = &thisP->data;

            if (*p != 0) {
                M737SPRQ ***q = &thisP->data;
                M737SPRQ **d = *q;

                fn_1_1812C(d);
            }
        }
        if (del > 0) {
            fn_1_1812C(thisP);
        }
    }
    return thisP;
}


M737SPRQ **fn_1_2E6FC(M737SPRQVEC *v, M737SPRQ **first, M737SPRQ **last)
{
    M737SPRQ **end2;
    M737SPRQ ***pd;
    u32 rem;
    M737SPRQ **dst;
    M737SPRQ **end;
    M737SPRQ **src;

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


M737OSTHREAD *fn_1_2E7A4(M737OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_180AC(words * 4);

    os->stackMem = stack;
    fn_1_2E8A8(os, func, arg, stack, words, prio, attr);
    return os;
}


M737OSTHREAD *fn_1_2E82C(M737OSTHREAD *os, void *(*volatile func)(void *), void *volatile arg, u32 *volatile stack, u32 volatile stackSize, s32 volatile prio, u16 attr)
{
    s32 words;

    os->stackMem = NULL;
    words = stackSize / 4;
    fn_1_2E8A8(os, func, arg, stack, words, prio, attr);
    return os;
}


void fn_1_2E8A8(M737OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_2EB98(stack, stackWords);
    fn_1_2EB24(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_CF0, 0x66, lbl_1_data_CFB);
    }
}


M737OSTHREAD *fn_1_2E96C(M737OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_AB0 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_2EA84(os);
            printf(lbl_1_data_D14, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_18190(os->stackMem);
        if (del > 0) {
            fn_1_1812C(os);
        }
    }
    return os;
}


s32 fn_1_2EA84(M737OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_2EB24(base, 1) != 0) {
        OSPanic(lbl_1_data_CF0, 0x85, lbl_1_data_D51);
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


s32 fn_1_2EB24(u32 *stack, s32 mode)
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


void fn_1_2EB98(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_AB0 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}


M737TIMER *fn_1_2EBE4(M737TIMER *t, s32 volatile kind)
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
    fn_1_2ED88(t, 2, 0);
    return t;
}


M737TIMER *fn_1_2EC7C(M737TIMER *t, s16 del)
{
    if (t != 0) {
        MgTimerKill(t->timer);
        if (del > 0) {
            fn_1_1812C(t);
        }
    }
    return t;
}


void fn_1_2ECD0(M737TIMER *t, s32 maxTime, s32 endTime, s32 recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}


s32 fn_1_2ED18(M737TIMER *t)
{
    return MgTimerValueGet(t->timer);
}


void fn_1_2ED48(M737TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}


M737TIMER *fn_1_2ED88(M737TIMER *t, s32 xIdx, s32 yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_C18[t->timer->type][xIdx];
    y = lbl_1_rodata_C3C[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}


void fn_1_2EE38(M737TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}


void fn_1_2EE78(M737TIMER *t, s32 offType)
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


void fn_1_2EEFC(M737TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}


void fn_1_2EF2C(M737TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}


void fn_1_2EF58(M737TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}


void fn_1_2EF88(M737TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}


u8 fn_1_2EFC4(M737TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}


void fn_1_2F004(M737TIMER *t, s32 recordTime)
{
    if (_CheckFlag(0x10010) == 0) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}


void fn_1_2F050(M737TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}


