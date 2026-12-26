#include "REL/m708dll.h"

/* Called by the game constructor; does nothing. */
void ThreadBaseNop(void)
{
}
OSPriority fn_1_23ACC(void)
{
    return OSGetThreadPriority(OSGetCurrentThread());
}
/* Thread class constructor: owns a heap stack of stackSize bytes, runs at the creator's priority. */
THREADOBJ *fn_1_23AF0(THREADOBJ *obj, s32 volatile stackSize)
{
    s32 prio;

    obj->vtbl = (void **)lbl_1_data_14D8;
    prio = OSGetThreadPriority(OSGetCurrentThread());
    fn_1_25A6C((M708OSTHREAD *)&obj->thread, (void *(*)(void *))ThreadEntry, obj, stackSize, prio, 1);
    OSInitSemaphore(obj->sem, 0);
    return obj;
}
#pragma dont_inline on
void *fn_1_23B6C(THREADOBJ *obj, s16 del)
{
    if (obj != 0) {
        obj->vtbl = (void **)lbl_1_data_14D8;
        fn_1_25C34((M708OSTHREAD *)&obj->thread, -1);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma dont_inline reset
u8 ThreadIsTerminated(THREADOBJ *obj)
{
    OSThread *thread = &obj->thread;

    return OSIsThreadTerminated(thread) != 0;
}
#pragma dont_inline on
s32 ThreadResume(THREADOBJ *obj, s32 arg)
{
    OSThread *thread = &obj->thread;
    OSThread *t2;
    u8 *sem;

    if (OSIsThreadTerminated(thread)) {
        return obj->result;
    }
    obj->result = arg;
    t2 = &obj->thread;
    OSResumeThread(t2);
    sem = obj->sem;
    OSWaitSemaphore(sem);
    return obj->result;
}
#pragma dont_inline reset
#pragma dont_inline on
s32 ThreadYield(THREADOBJ *obj, s32 arg)
{
    u8 *sem;
    OSThread *thread;

    obj->result = arg;
    sem = obj->sem;
    OSSignalSemaphore(sem);
    thread = &obj->thread;
    OSSuspendThread(thread);
    return obj->result;
}
#pragma dont_inline reset
#pragma cplusplus on
/* The thread object's virtual interface: slot 0xC is the thread body. */
class M708ThreadV {
public:
    virtual void Dtor();
    virtual void Run(s32 arg);
};
extern "C" void *ThreadEntry(THREADOBJ *volatile arg)
{
    THREADOBJ *obj = arg;
    u8 *sem;

    ((M708ThreadV *)obj)->Run(obj->result);
    sem = obj->sem;
    OSSignalSemaphore(sem);
    return 0;
}
#pragma cplusplus reset
/* Draw record constructor: no sprite yet (id -1), full uv rect, size (w, h), unit scale, white-ish color copy. */
M708SPRQ *fn_1_2421C(M708SPRQ *thisP, GXColor *color, f32 w, f32 h, s32 order)
{
    thisP->id = -1;
    thisP->f4 = order;
    thisP->bmpNum = 0;
    thisP->f0C = 0;
    thisP->u0 = lbl_1_rodata_948;
    thisP->u1 = lbl_1_rodata_950;
    thisP->v0 = lbl_1_rodata_948;
    thisP->v1 = lbl_1_rodata_950;
    thisP->w = w;
    thisP->h = h;
    thisP->sx = lbl_1_rodata_950;
    thisP->sy = lbl_1_rodata_950;
    thisP->color = *color;
    fn_1_D44(&thisP->tween, lbl_1_rodata_950, 0);
    fn_1_24428(thisP);
    return thisP;
}
/* Record destructor: removes the record from the draw queue (find, remove_copy, erase), then frees it if del > 0. */
void *fn_1_24544(M708SPRQ *thisP, s16 del)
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
        e1 = lbl_1_bss_AE0.data + lbl_1_bss_AE0.count;
        q1 = e1;
        qend = q1;
        e2 = lbl_1_bss_AE0.data + lbl_1_bss_AE0.count;
        q2 = e2;
        last = q2;
        b0 = lbl_1_bss_AE0.data;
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
            res = fn_1_25178(i, last, first, &thisP);
        }
        res2 = res;
        res3 = res2;
        fn_1_259C4(&lbl_1_bss_AE0, res3, qend);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
f32 fn_1_24678(M708SPRQ *thisP)
{
    return thisP->w * thisP->sx;
}
f32 fn_1_24688(M708SPRQ *thisP)
{
    return thisP->h * thisP->sy;
}
f32 fn_1_24698(M708SPRQ *thisP)
{
    return thisP->tween.cur;
}
s32 fn_1_246A0(M708SPRQ *thisP)
{
    return thisP->bmpNum;
}
void fn_1_247B8(M708SPRQ *thisP, s32 v)
{
    thisP->f0C = v;
}
void fn_1_247C0(M708SPRQ *thisP, f32 u0, f32 u1, f32 v0, f32 v1)
{
    thisP->u0 = u0;
    thisP->u1 = u1;
    thisP->v0 = v0;
    thisP->v1 = v1;
}
void fn_1_2480C(M708SPRQ *thisP, f32 a, f32 b)
{
    thisP->f28 = a;
    thisP->f2C = b;
}
void fn_1_24818(M708SPRQ *thisP, f32 a, f32 b)
{
    thisP->w = a;
    thisP->h = b;
}
/* OS thread with a heap-allocated stack. */
M708OSTHREAD *fn_1_25A6C(M708OSTHREAD *os, void *(*func)(void *), void *arg, u32 stackSize, s32 prio, u16 attr)
{
    s32 words = stackSize / 4;
    u32 *stack = fn_1_C3C4(words * 4);

    os->stackMem = stack;
    fn_1_25B70(os, func, arg, stack, words, prio, attr);
    return os;
}
/* Fills the stack with the guard pattern and creates the thread. */
void fn_1_25B70(M708OSTHREAD *volatile os, void *(*volatile func)(void *), void *volatile arg, u32 *stack, s32 stackWords, s32 prio, u16 attr)
{
    s32 ok;

    fn_1_25E60(stack, stackWords);
    fn_1_25DEC(stack, 0);
    ok = (u8)(OSCreateThread(&os->thread, (void *(*)(void *))func, arg, stack + stackWords, stackWords * 4, prio, attr) != 0);
    if (!(u8)ok) {
        OSPanic(lbl_1_data_1548, 0x66, lbl_1_data_1553);
    }
}
#pragma dont_inline on
M708OSTHREAD *fn_1_25C34(M708OSTHREAD *os, s16 del)
{
    s32 total;
    s32 remain;

    if (os != 0) {
        if (!OSIsThreadTerminated(&os->thread)) {
            OSCancelThread(&os->thread);
        }
        if (lbl_1_bss_AF8 != 0) {
            total = (s32)os->thread.stackBase - (s32)os->thread.stackEnd;
            remain = fn_1_25D4C(os);
            printf(lbl_1_data_156C, os, remain, total, 100.0 * (f64)(u32)remain / (f64)(u32)total);
        }
        fn_1_C4A8(os->stackMem);
        if (del > 0) {
            OpDelete(os);
        }
    }
    return os;
}
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_25D4C(M708OSTHREAD *os)
{
    u32 *base = os->thread.stackEnd;
    u32 *cur;
    u32 *end;

    if (fn_1_25DEC(base, 1) != 0) {
        OSPanic(lbl_1_data_1548, 0x85, lbl_1_data_15A9);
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
#pragma dont_inline reset
#pragma dont_inline on
s32 fn_1_25DEC(u32 *stack, s32 mode)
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
void fn_1_25E60(u32 *stack, s32 words)
{
    u32 *end;

    if (lbl_1_bss_AF8 != 0) {
        end = stack + words;
        while (stack != end) {
            *stack++ = STACK_MAGIC;
        }
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void *fn_1_25F44(MGTIMER **thisP, s16 del)
{
    if (thisP != 0) {
        MgTimerKill(*thisP);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset
extern void __ptmf_scall(void);
#define M708_SWAP(a, b)         \
    {                           \
        M708SPRQ *swapTmp = *(a); \
        *(a) = *(b);            \
        *(b) = swapTmp;         \
    }

/* Current value of a tween. */
inline f32 Tween_Get(M708TWEEN *t)
{
    return t->cur;
}
#pragma cplusplus on
/* A bound member function call `(obj->*fn)()`. */
class M708PtmfObj {};
typedef void (M708PtmfObj::*M708PTMFN0)();
/* Draw callback of the overlay: sorts the queued records, sets GX state and calls each record's draw delegate. */
extern "C" void fn_1_23FBC(void)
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

    fade = Tween_Get(&lbl_1_bss_AC0);
    fp = &fade;
    fp2 = fp;
    if (*fp2 <= lbl_1_rodata_948) {
        return;
    }
    q = &lbl_1_bss_AE0;
    if ((u32)q->count == 0) {
        return;
    }
    pe1 = &q->data;
    e1 = *pe1 + q->count;
    e1b = e1;
    pb1 = &q->data;
    b1 = *pb1;
    b1b = b1;
    fn_1_251F0(b1b, e1b, (M708SPRCMP)fn_1_249E4);
    fn_1_24A04();
    a = lbl_1_data_14F4;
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
M708SPRQ *fn_1_24168(M708SPRQ *thisP, s32 dataNum, s32 arg)
{
    thisP->f4 = arg;
    thisP->sx = lbl_1_rodata_950;
    thisP->sy = lbl_1_rodata_950;
    thisP->color = lbl_1_rodata_94C;
    fn_1_D44(&thisP->tween, lbl_1_rodata_950, 0);
    fn_1_24428(thisP);
    fn_1_246A8(thisP, dataNum, 1);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
M708SPRQ *fn_1_24330(M708SPRQ *thisP, M708SPRQ *src)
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
    fn_1_24428(thisP);
    return thisP;
}
#pragma dont_inline reset
#pragma dont_inline on
/* Registers a record in the draw queue, creating the overlay (sprite group + draw func) on first use. */
void fn_1_24428(M708SPRQ *item)
{
    M708OVL *n;
    M708OVL *self;
    M708OVL *r;
    M708OVL *ovl = lbl_1_bss_AEC;

    if (ovl == 0) {
        n = OpNew(0x14);
        if (n != 0) {
            self = n;
            lbl_1_bss_AEC = self;
            fn_1_1619C(&self->base, 0x3EB);
            self->base.vtbl = (void **)lbl_1_data_1500;
            self->grp = HuSprGrpCreate(1);
            HuSprGrpMemberSet(self->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_23FBC, 0x63));
            fn_1_ACD0();
            lbl_1_bss_AE0.count = 0;
            fn_1_248F4(lbl_1_rodata_948, lbl_1_rodata_948);
            r = self;
            n = r;
        }
    }
    {
        M708SPRQ **at = lbl_1_bss_AE0.data + lbl_1_bss_AE0.count;

        VecInsert((M708INTVEC *)&lbl_1_bss_AE0, (s32 *)at, 1, (s32 *)&item);
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_246A8(M708SPRQ *thisP, s32 dataNum, u8 volatile flag) // MATCH HACK
{
    thisP->id = dataNum;
    thisP->bmpNum = fn_1_AEDC(dataNum)->bmpNum;
    thisP->f0C = 0;
    thisP->u0 = lbl_1_rodata_948;
    thisP->u1 = lbl_1_rodata_950;
    thisP->v0 = lbl_1_rodata_948;
    thisP->v1 = lbl_1_rodata_950;
    if (flag != 0) {
        thisP->w = fn_1_AEDC(dataNum)->bmp->sizeX;
        thisP->h = fn_1_AEDC(dataNum)->bmp->sizeY;
    }
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_24824(M708SPRQ *thisP, f32 scale)
{
    thisP->sx = scale;
    thisP->sy = scale;
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_2483C(M708SPRQ *thisP, f32 target, f32 sec)
{
    f32 v;

    if (target < lbl_1_rodata_948) {
        v = lbl_1_rodata_948;
    } else if (target > lbl_1_rodata_950) {
        v = lbl_1_rodata_950;
    } else {
        v = target;
    }
    fn_1_D44(&thisP->tween, v, (s32)SecToFramesF32(sec));
}
#pragma dont_inline reset
#pragma dont_inline on
void fn_1_248F4(f32 target, f32 sec)
{
    f32 v;

    if (target < lbl_1_rodata_948) {
        v = lbl_1_rodata_948;
    } else if (target > lbl_1_rodata_950) {
        v = lbl_1_rodata_950;
    } else {
        v = target;
    }
    fn_1_D44(&lbl_1_bss_AC0, v, (s32)SecToFramesF32(sec));
}
#pragma dont_inline reset
f32 fn_1_249A8(void)
{
    return lbl_1_bss_AC0.cur;
}
s32 fn_1_249E4(M708SPRQ *a, M708SPRQ *b)
{
    return a->f4 > b->f4;
}
/* GX state for the overlay quads: identity position matrix, one textured channel-less pass, alpha blend. */
void fn_1_24A04(void)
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
    GXSetVtxDescv(lbl_1_rodata_960);
    GXSetVtxAttrFmtv(0, lbl_1_rodata_978);
}
/* std::remove_copy(first, last, out, value) over a pointer array. */
#pragma dont_inline on
M708SPRQ **fn_1_25178(M708SPRQ **first, M708SPRQ **last, M708SPRQ **out, M708SPRQ **val)
{
    for (; first != last; first++) {
        if (*first != *val) {
            *out = *first;
            out++;
        }
    }
    return out;
}
#pragma dont_inline reset
/* Quicksort on an array of record pointers (n <= 20: selection sort); the pivot offset cycles through bss_AF0. */
void fn_1_251F0(M708SPRQ **first, M708SPRQ **last, M708SPRCMP cmp)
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
            fn_1_256F0(first, last, cmp);
            break;
        }
        if (lbl_1_bss_AF4 == 0) {
            lbl_1_bss_AF0 = -4;
            lbl_1_bss_AF4 = 1;
        }
        i = first + (n / 4 + lbl_1_bss_AF0 % range);
        if ((lbl_1_bss_AF0 = lbl_1_bss_AF0 + 1) >= 5) {
            lbl_1_bss_AF0 = -4;
        }
        j = first + (n * 3 / 4 + lbl_1_bss_AF0 % range);
        if ((lbl_1_bss_AF0 = lbl_1_bss_AF0 + 1) >= 5) {
            lbl_1_bss_AF0 = -4;
        }
        piv = last - 1;
        fn_1_255D0(i, j, piv, cmp);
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
            fn_1_251F0(first, i, cmp);
            first = i;
        } else {
            fn_1_251F0(i, last, cmp);
            last = i;
        }
    }
}
/* Median of three: orders a, b, c around the pivot c. */
void fn_1_255D0(M708SPRQ **a, M708SPRQ **b, M708SPRQ **c, M708SPRCMP cmp)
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
/* Selection sort. */
void fn_1_256F0(M708SPRQ **first, M708SPRQ **last, M708SPRCMP cmp)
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
/* vector::erase(first, last) on the record queue; returns first. */
M708SPRQ **fn_1_259C4(M708SPRQVEC *v, M708SPRQ **first, M708SPRQ **last)
{
    M708SPRQ **end2;
    M708SPRQ ***pd;
    u32 rem;
    M708SPRQ **dst;
    M708SPRQ **end;
    M708SPRQ **src;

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
M708TIMER *fn_1_25EAC(M708TIMER *t, s32 volatile kind)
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
    fn_1_26050(t, 2, 0);
    return t;
}
/* Job r1p5: MgTimer wrapper methods. */
void MgTimerWrap_ParamSet(M708TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime)
{
    MgTimerParamSet(t->timer, maxTime, endTime, recordTime);
}
/* Shows the timer: 0 normal, 1 fade out, 2 flash. */
void MgTimerWrap_ModeOnSet(M708TIMER *t, s32 offType)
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
/* Starts the timer once (only the first call changes it). */
void MgTimerWrap_Stop(M708TIMER *t)
{
    if (t->timer->stopF == 0) {
        t->timer->stopF = 1;
        t->timer->mode = 1;
    }
}
u8 MgTimerWrap_DoneCheck(M708TIMER *t)
{
    return MgTimerDoneCheck(t->timer) != 0;
}
/* Positions the timer from the per-type preset tables. */
void fn_1_26050(M708TIMER *t, s32 volatile xIdx, s32 volatile yIdx)
{
    f32 x;
    f32 y;

    x = lbl_1_rodata_A58[t->timer->type][xIdx];
    y = lbl_1_rodata_A7C[t->timer->type][yIdx];
    MgTimerPosSet(t->timer, x, y);
}
/* Overlay constructor: registers the singleton, creates the sprite group with the draw callback. */
M708OVL *fn_1_23D58(M708OVL *thisP)
{
    lbl_1_bss_AEC = thisP;
    fn_1_1619C(&thisP->base, 0x3EB);
    thisP->base.vtbl = (void **)lbl_1_data_1500;
    thisP->grp = HuSprGrpCreate(1);
    HuSprGrpMemberSet(thisP->grp, 0, HuSprFuncCreate((HUSPR_FUNC)fn_1_23FBC, 0x63));
    fn_1_ACD0();
    lbl_1_bss_AE0.count = 0;
    fn_1_248F4(lbl_1_rodata_948, lbl_1_rodata_948);
    return thisP;
}
/* Overlay destructor: frees the queued records, the sprite group and the sprite cache. */
M708OVL *fn_1_23E04(M708OVL *thisP, s16 del)
{
    if (thisP != 0) {
        M708SPRQVEC *q;

        thisP->base.vtbl = (void **)lbl_1_data_1500;
        q = &lbl_1_bss_AE0;
        fn_1_24F74(q);
        HuSprGrpKill(thisP->grp);
        fn_1_AD50();
        fn_1_16278(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_AEC = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
/* Overlay update (vtbl data_1500): steps the fade tween, then updates every queued record. */
#pragma cplusplus on
extern "C" void fn_1_23EA4(M708OVL *self)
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

    fn_1_DBC(&lbl_1_bss_AC0);
    q = &lbl_1_bss_AE0;
    a = lbl_1_data_14E8;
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
/* Sets the record color (rgba). */
void fn_1_247D4(M708SPRQ *thisP, GXColor *color)
{
    thisP->color.r = color->r;
    thisP->color.g = color->g;
    thisP->color.b = color->b;
    thisP->color.a = color->a;
}
void fn_1_247F8(M708SPRQ *thisP, u8 r, u8 g, u8 b, u8 a)
{
    thisP->color.r = r;
    thisP->color.g = g;
    thisP->color.b = b;
    thisP->color.a = a;
}
void fn_1_24830(M708SPRQ *thisP, f32 sx, f32 sy)
{
    thisP->sx = sx;
    thisP->sy = sy;
}
/* Record update (delegate data_14E8): steps the record's alpha tween. */
void fn_1_249B8(M708SPRQ *thisP)
{
    fn_1_DBC(&thisP->tween);
}
/* Record draw (delegate data_14F4): sets the TEV color from the record and the overlay fade, draws one textured quad. */
void fn_1_24B34(M708SPRQ *thisP)
{
    GXColor c;
    f32 hw;
    f32 hh;
    f32 x0;
    f32 x1;
    f32 y0;
    f32 y1;

    if (lbl_1_rodata_948 == thisP->sx || lbl_1_rodata_948 == thisP->sy || Tween_Get(&thisP->tween) <= lbl_1_rodata_9B0 || thisP->color.a == 0) {
        return;
    }
    c = lbl_1_rodata_9A8;
    c.r = (s32)thisP->color.r;
    c.g = (s32)thisP->color.g;
    c.b = (s32)thisP->color.b;
    c.a = (f64)thisP->color.a * Tween_Get(&thisP->tween) * Tween_Get(&lbl_1_bss_AC0);
    GXSetTevColor(GX_TEVREG0, c);
    if (thisP->bmpNum > 0) {
        fn_1_AFB8(thisP->id, thisP->f0C, 0, 0, 0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_ZERO);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_A0, GX_CA_ZERO);
    } else {
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_C0);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_A0);
    }
    hw = lbl_1_rodata_9B8 * (thisP->w * thisP->sx);
    hh = lbl_1_rodata_9B8 * (thisP->h * thisP->sy);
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
/* Destructor of a second class: clears the overlay singleton pointer. */
void *fn_1_24F18(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_AEC = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
/* Frees every record in the vector (removing it from the draw queue first) and empties the vector. */
void fn_1_24F74(M708SPRQVEC *v)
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
            qe0 = lbl_1_bss_AE0.data + lbl_1_bss_AE0.count;
            qe1 = qe0;
            qend = qe1;
            le0 = lbl_1_bss_AE0.data + lbl_1_bss_AE0.count;
            le1 = le0;
            last = le1;
            fb0 = lbl_1_bss_AE0.data;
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
                res = fn_1_25178(i, last, first, (M708SPRQ **)&rec);
            }
            res2 = res;
            pos = res2;
            if (pos == qend) {
                eres = pos;
            } else {
                ee0 = lbl_1_bss_AE0.data + lbl_1_bss_AE0.count;
                ee = ee0;
                n = ee - qend;
                if (n != 0) {
                    fn_1_251AC(qend, ee, pos);
                }
                lbl_1_bss_AE0.count -= qend - pos;
                eres = pos;
            }
            (void)eres; // MATCH HACK
            OpDelete(rec);
        }
    }
    v->count = 0;
}
/* Copies [first, last) down to out; returns the new end. */
M708SPRQ **fn_1_251AC(M708SPRQ **first, M708SPRQ **last, M708SPRQ **out)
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
/* Static init: resets the fade tween and the record queue, registers the queue destructor. */
void fn_1_257AC(void)
{
    f32 old = lbl_1_bss_AC0.cur;
    M708SPRQVEC *q;
    M708SPRQVEC *q2;
    M708SPRQVEC *q3;

    lbl_1_bss_AC0.total = 0;
    lbl_1_bss_AC0.frame = 0;
    lbl_1_bss_AC0.cur = lbl_1_rodata_948;
    lbl_1_bss_AC0.a = lbl_1_rodata_948;
    lbl_1_bss_AC0.b = lbl_1_rodata_948;
    q = &lbl_1_bss_AE0;
    q2 = q;
    q2->cap = 0;
    q2->count = 0;
    q2->data = NULL;
    q3 = q;
    fn_1_C174(q3, fn_1_258A4, (void **)&lbl_1_bss_AD4);
    (void)old; // MATCH HACK
}
/* Queue vector destructor: frees the data block. */
M708SPRQVEC *fn_1_258A4(M708SPRQVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                M708SPRQ ***const p = &thisP->data;

                if (*p != 0) {
                    M708SPRQ ***q = &thisP->data;
                    M708SPRQ **d = *q;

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
M708SPRQVEC *fn_1_25938(M708SPRQVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            M708SPRQ ***const p = &thisP->data;

            if (*p != 0) {
                M708SPRQ ***q = &thisP->data;
                M708SPRQ **d = *q;

                OpDelete(d);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on
/* Thread wrapper constructor: no stack yet, then fills the guard and creates the thread. */
M708OSTHREAD *fn_1_25AF4(M708OSTHREAD *t, void *(*volatile func)(void *), void *volatile arg, u32 *volatile stack,
                         u32 volatile stackSize, s32 volatile prio, u16 attr)
{
    s32 words;

    t->stackMem = 0;
    words = stackSize / 4;
    fn_1_25B70(t, func, arg, stack, words, prio, attr);
    return t;
}
#pragma dont_inline reset
/* MgTimer wrapper methods. */
s32 fn_1_25FE0(M708TIMER *t)
{
    return MgTimerValueGet(t->timer);
}
void fn_1_26010(M708TIMER *t, f32 x, f32 y)
{
    MgTimerPosSet(t->timer, x, y);
}
void fn_1_26100(M708TIMER *t, f32 *x, f32 *y)
{
    MgTimerPosGet(t->timer, x, y);
}
void fn_1_261C4(M708TIMER *t)
{
    MgTimerModeOffSet(t->timer);
}
void fn_1_26220(M708TIMER *t)
{
    MgTimerRecordDispOn(t->timer);
}
void fn_1_26250(M708TIMER *t)
{
    MgTimerKill(t->timer);
    t->timer = MgTimerCreate(0);
}
void fn_1_262CC(M708TIMER *t, s32 recordTime)
{
    if (!_CheckFlag(0x10010)) {
        MgTimerRecordSet(t->timer, recordTime);
    }
}
void fn_1_26318(M708TIMER *t, u8 r, u8 g, u8 b)
{
    MgTimerBackColorSet(t->timer, r, g, b);
}
