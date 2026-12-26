#define M741DLL_IMPL
#include "game/m741/m741dll.h"
/* operator new and the constructors that fn_1_650 / fn_1_7A4 call through C++ new-expressions carry their mangled
 * names (symbols.txt names them the same way), as in m709DLL / m735DLL. The classes are the M741*V views below. */
#define OpNew __nw__FUl
#define fn_1_1B1A8 __ct__8M741RegVFv
#define fn_1_18FC __ct__8M741CamVFv
#define fn_1_2BB8 __ct__9M741ViewVFlll
#define fn_1_254EC __ct__11M741ShadowVFUsPstructf
#define fn_1_20D6C __ct__11M741Model2VFl
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"

#pragma cplusplus on
/* C++ views of the polymorphic objects, for calls that dispatch virtually. Slot names are vtable
 * byte offsets. */
class M741ShellV {
public:
    /* 0x08 */ virtual M741ShellV *vdtor(s16 del);
    /* 0x0C */ virtual void setup(OMOBJMAN *objMan);
    /* 0x10 */ virtual void update();
    /* 0x14 */ virtual void onExit();
    /* 0x04 */ s32 winner[8];
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
};
/* M741OBJ: vptr after the two list words. */
class M741VNode {
public:
    /* 0x0 */ void *link[2];
    /* 0x08 */ virtual M741VNode *vdtor(s16 del);
    /* 0x0C */ virtual void update();
};
/* M741VT0: vptr at +0. */
class M741VObj0 {
public:
    /* 0x08 */ virtual M741VObj0 *vdtor(s16 del);
};
#pragma cplusplus reset

/* Quicksort comparator functor: compares against the pivot the pointer refers to. */
typedef struct M741Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M741CMP;

#define M741_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

/* begin() / end() / ++ / -- of a cdeque iterator. */
static void CDequeBegin(M741CDEQUEIT *it, M741CDEQUE *d)
{
    it->dq = d;
    it->idx = 0;
    it->ptr = d->data + d->start;
}

static void CDequeEnd(M741CDEQUEIT *it, M741CDEQUE *d)
{
    u32 j = d->start + d->size;

    it->dq = d;
    it->idx = d->size;
    if (j < d->cap) {
        it->ptr = d->data + j;
    } else {
        it->ptr = d->data + (j - d->cap);
    }
}

/* By-value begin() / end(): the original builds them through temporaries. */
static M741CDEQUEIT CDequeMk(M741CDEQUE *d, u32 idx, void **ptr)
{
    M741CDEQUEIT t;

    t.dq = d;
    t.idx = idx;
    t.ptr = ptr;
    return t;
}

static M741CDEQUEIT CDequeEndV(M741CDEQUE *d)
{
    u32 j = d->start + d->size;

    if (j < d->cap) {
        return CDequeMk(d, d->size, d->data + j);
    }
    return CDequeMk(d, d->size, d->data + (j - d->cap));
}

static M741CDEQUEIT CDequeBeginV(M741CDEQUE *d)
{
    return CDequeMk(d, 0, d->data + d->start);
}

/* operator* of the iterator (returns the element reference). */
static void **CDequeRef(M741CDEQUEIT *it)
{
    return it->ptr;
}

/* Wraps a logical slot into the circular buffer. */
static u32 CDequeWrap(M741CDEQUE *d, u32 j)
{
    u32 cap = d->cap;

    if (j >= cap) {
        j -= cap;
    }
    return j;
}

static void CDequeInc(M741CDEQUEIT *it)
{
    it->idx++;
    if (++it->ptr == it->dq->data + it->dq->cap) {
        it->ptr = it->dq->data;
    }
}

static void CDequeDec(M741CDEQUEIT *it)
{
    it->idx--;
    if (it->ptr == it->dq->data) {
        it->ptr = it->dq->data + it->dq->cap;
    }
    it->ptr--;
}

/* Object whose vtable pointer sits at +0 (dtor in slot 2). */
typedef struct M741Vt0_s {
    struct M741Vt0Tbl_s *vtbl;
} M741VT0;

typedef struct M741Vt0Tbl_s {
    void *rtti[2];
    struct M741Vt0_s *(*dtor)(struct M741Vt0_s *obj, s16 del);
} M741VT0TBL;

/* main2.c (shadow class). */
extern M741SHADOW *fn_1_254EC(M741SHADOW *s, u16 camBit, Vec *dir, f32 fovDeg);
extern void fn_1_25C00(M741SHADOW *s, s32 val, u16 mask);
extern void fn_1_258AC(M741SHADOW *s, u8 r, u8 g, u8 b, u8 a);

typedef M741RIDER *(*M741RIDERDTOR)(M741RIDER *, s32);

/* Prototypes, in address order. */
void ObjectSetup(void);
void Game_InitTimes(void);
f64 fn_1_E0(f64 sec);
s32 fn_1_F4(s32 sec);
M741CLOUDS *fn_1_FC(M741CLOUDS *thisP);
M741MODEL *fn_1_240(M741MODEL *r, s16 del);
M741GAME *fn_1_2A0(M741GAME *thisP); /* derived game ctor (object size 0x3A8) */
M741GAME *fn_1_4D0(M741GAME *thisP, s16 del);
void fn_1_650(void);
void fn_1_718(void);
void fn_1_7A4(M741GAME *thisP);
s32 fn_1_B08(void);
void fn_1_C6C(void);
void fn_1_CAC(void);
void fn_1_CB0(M741GAME *thisP);
void fn_1_1068(M741GAME *thisP);
void fn_1_1490(void);
struct M741ModelArr_s *fn_1_1524(struct M741ModelArr_s *thisP, s16 del);
void fn_1_1638(M741TWEEN *t, f32 to, s32 mode);
void fn_1_167C(M741TWEEN *r, f32 a, f32 b, s32 total);
f32 fn_1_16B0(M741TWEEN *r);
void fn_1_1790(void);
asm void fn_1_17C4(void);
asm void fn_1_17CC(void);
asm void fn_1_17D4(void);
asm void fn_1_17DC(void);
f32 fn_1_17E4(f32 x);
f32 fn_1_17FC(f32 x);
void fn_1_1810(void *p);
f32 fn_1_18A4(f32 t);
M741CAMOBJ *fn_1_18FC(M741CAMOBJ *thisP);
M741CAMOBJ *fn_1_1C80(M741CAMOBJ *thisP, s16 del);
void fn_1_1D00(M741CAMOBJ *self);
void fn_1_1D90(M741CAMOBJ *thisP);
M741INTVEC *fn_1_21D8(M741INTVEC *thisP, s16 del);
M741INTVEC *fn_1_226C(M741INTVEC *thisP, s16 del);
void fn_1_22F8(void);
void *fn_1_2398(void *thisP, s16 del);
M741INTVEC *fn_1_23F4(M741INTVEC *thisP, s16 del);
void fn_1_2478(void);
M741RIDER *fn_1_247C(M741RIDER *thisP, s32 slot, s32 camBit, s32 side);
void fn_1_26AC(M741RIDER *thisP);
void fn_1_2AE8(M741RIDER *thisP, Vec *v);
void fn_1_2B68(M741MODEL *m, f32 f);
M741VIEW *fn_1_2BB8(M741VIEW *thisP, s32 a, s32 b, s32 flag);
M741RIDER *fn_1_34BC(M741RIDER *thisP, s16 del);
M741VIEW *fn_1_3548(M741VIEW *thisP, s16 del);
void fn_1_3780(M741VIEW *thisP);
void fn_1_39AC(M741VIEW *thisP, u8 winner);
void fn_1_3A18(M741VIEW *thisP);
s32 fn_1_3FCC(M741DEQUE *d, f32 window);
f32 fn_1_416C(M741MODEL *m);
void fn_1_41BC(M741VIEW *thisP);
void fn_1_4968(M741VIEW *thisP);
void fn_1_50DC(M741VIEW *v, Vec *target);
void fn_1_51E8(M741DEQUE *d);
void fn_1_523C(M741VIEW *v, s32 which, u8 flag);
void fn_1_535C(M741VIEW *v, s32 which, s32 kind);
s32 fn_1_55B8(M741VIEW *v, s32 which);
void fn_1_5634(M741VIEW *view);
M741TIMER *fn_1_5844(M741TIMER *thisP, s16 del);
s32 fn_1_5898(M741EMITTER **thisP, s16 del);
M741TWEEN *fn_1_590C(M741TWEEN *t);
s32 fn_1_5950(struct M741RiderV_s **thisP, s16 del);
s32 fn_1_59CC(M741DEQUE *d, s16 del);
void fn_1_5BB0(M741DEQUE *d);
void fn_1_5E60(M741DEQUE *d);
void fn_1_5FAC(M741DEQUE *d);
void fn_1_6134(M741DEQUE *d, f32 *value);
M741CDEQUE *fn_1_6380(M741CDEQUE *d, s16 del);
void fn_1_63F4(M741STATE63 *o, u8 *tmp);
u8 fn_1_644C(M741DEQUE *d, u32 unused, M741CDEQUE *old, s32 *added, u32 last);
#pragma cplusplus on
/* C++ view of the cdeque iterator (MSL __cdeque::iterator). */
class M741CdqIt {
public:
    M741CdqIt() {}
    M741CdqIt(M741CDEQUE *d, u32 i, void **p) : dq(d), idx(i), ptr(p) {}
    /* plain element reference (cdeque-internal copies) */
    void *&slot() const { return *ptr; }
    /* untyped position; the deque casts it back, which costs the extra temp the target shows */
    void *raw() const { return ptr; }
    void *&operator*() const { return *(void **)raw(); }
    M741CdqIt &operator++()
    {
        idx++;
        if (++ptr == dq->data + dq->cap) {
            ptr = dq->data;
        }
        return *this;
    }
    void dec()
    {
        idx--;
        if (ptr == dq->data) {
            ptr = dq->data + dq->cap;
        }
        ptr--;
    }
    M741CdqIt &operator--()
    {
        dec();
        return *this;
    }
    M741CdqIt &prev()
    {
        idx--;
        if (ptr == dq->data) {
            ptr = dq->data + dq->cap;
        }
        ptr--;
        return *this;
    }
    bool operator!=(const M741CdqIt &o) const { return idx != o.idx; }
    bool operator==(const M741CdqIt &o) const { return idx == o.idx; }
    friend u32 operator-(const M741CdqIt &x, const M741CdqIt &y) { return x.idx - y.idx; }
    void add(u32 n)
    {
        u32 cap;
        u32 j;

        idx += n;
        cap = dq->cap;
        j = dq->start + idx;
        if (j >= cap) {
            j -= cap;
        }
        ptr = dq->data + j;
    }
    M741CdqIt &operator+=(u32 n)
    {
        add(n);
        return *this;
    }
    M741CdqIt operator+(u32 n) const { return M741CdqIt(*this) += n; }
    /* the same steps as the cdeque itself uses them: no wrapper layer */
    M741CdqIt &advance(u32 n)
    {
        u32 cap;
        u32 j;

        idx += n;
        cap = dq->cap;
        j = dq->start + idx;
        if (j >= cap) {
            j -= cap;
        }
        ptr = dq->data + j;
        return *this;
    }
    M741CdqIt plus(u32 n) const
    {
        M741CdqIt tmp(*this);

        return tmp.advance(n);
    }
    /* 0x0 */ M741CDEQUE *dq;
    /* 0x4 */ u32 idx;
    /* 0x8 */ void **ptr;
};

/* std::min. */
static inline const u32 &M741Min(const u32 &a, const u32 &b)
{
    return b < a ? b : a;
}

/* std::min as the deque calls it: the result goes through one more reference temporary. */
static inline const u32 &M741MinSize(const u32 &a, const u32 &b)
{
    return *(const u32 *)&M741Min(a, b); // MATCH HACK
}

/* std::max. */
static inline const u32 &M741Max(const u32 &a, const u32 &b)
{
    return a < b ? b : a;
}

/* The (empty) allocator and the destroy loop over one block; the elements are trivial. */
/* allocator<T>::destroy on a trivial element: the pseudo-destructor call still counts as a use of p. */
typedef void *M741ELEM;
struct M741ALLOC {
    M741ALLOC() {}
    void destroy(M741ELEM *p) { p->~M741ELEM(); }
    u32 max_size() const { return 0x3FFFFFFF; }
};
static inline void M741DqDestroyA(void **first, void **last, M741ALLOC a)
{
    for (; first < last; ++first) {
        a.destroy(first);
    }
}
static inline void M741DqDestroy(void **first, void **last)
{
    M741DqDestroyA(first, last, M741ALLOC());
}

/* deque const_iterator: map position, element pointer, end of its block, element index. */
class M741DqCIt {
public:
    M741DqCIt(const M741CdqIt &n, void **c, void **l, u32 i) : node(n), cur(c), last(l), idx(i) {}
    u32 operator-(const M741DqCIt &o) const { return idx - o.idx; }
    /* 0x00 */ M741CdqIt node;
    /* 0x0C */ void **cur;
    /* 0x10 */ void **last;
    /* 0x14 */ u32 idx;
};

/* deque iterator: the const_iterator with the mutating operators. */
class M741DqIt : public M741DqCIt {
public:
    M741DqIt(const M741CdqIt &n, void **c, void **l, u32 i) : M741DqCIt(n, c, l, i) {}
    /* the clock history is a deque<f32>; cur walks 4-byte elements */
    f32 &operator*() const { return *(f32 *)cur; }
    M741DqIt &operator++()
    {
        s32 n;

        idx++;
        if (++cur == last) {
            n = last - (void **)*node;
            ++node;
            void **p = (void **)*node;
            cur = p;
            last = p + n;
        }
        return *this;
    }
    bool operator!=(const M741DqIt &o) const { return cur != o.cur; }
};

/* cdeque begin(). */
static M741CdqIt M741CdqBegin(M741CDEQUE *d)
{
    M741CdqIt t(d, 0, d->data + d->start);

    return t;
}

/* cdeque end(): the slot after the last element wraps around the buffer. */
static M741CdqIt M741CdqEnd(M741CDEQUE *d)
{
    u32 j = d->start + d->size;

    if (j < d->cap) {
        return M741CdqIt(d, d->size, d->data + j);
    }
    return M741CdqIt(d, d->size, d->data + (j - d->cap));
}

/* cdeque end() as the deque receives it: a copy of the internal iterator. */
static inline M741CdqIt M741CdqEndN(M741CDEQUE *d)
{
    return M741CdqIt(M741CdqEnd(d));
}

/* cdeque begin() built field by field. */
static inline M741CdqIt M741CdqBeginN(M741CDEQUE *d)
{
    M741CdqIt t;
    void **p = d->data + d->start;
    t.dq = d;
    t.idx = 0;
    t.ptr = p;
    return t;
}
/* cdeque begin() as the deque receives it. */
static inline M741CdqIt M741CdqBeginW(M741CDEQUE *d)
{
    return M741CdqBegin(d);
}

/* cdeque begin() as a plain constructor temporary. */
static M741CdqIt M741CdqBeginT(M741CDEQUE *d)
{
    return M741CdqIt(d, 0, d->data + d->start);
}

extern "C" void **fn_1_6FB0(M741CDEQUE *d, u32 i);
extern "C" void OpDelete(void *p);
/* cdeque size(). */
static u32 M741CdqSize(M741CDEQUE *d)
{
    return d->size;
}
/* allocator deallocate(p) of the deque's block allocator. */
static void M741DqFree(void *p)
{
    OpDelete(p);
}
/* cdeque back(): the untyped slot, and the typed reference the deque layer casts it to. */
static inline void *M741CdqBackRaw(M741CDEQUE *d)
{
    return fn_1_6FB0(d, d->size - 1);
}
static inline void *&M741CdqBack(M741CDEQUE *d)
{
    return *(void **)M741CdqBackRaw(d);
}
/* cdeque operator[] as the deque uses it. */
static inline void *&M741CdqAt(M741CDEQUE *d, u32 i)
{
    return *(void **)fn_1_6FB0(d, i);
}
/* deque operator[], back() and the element capacity of the allocated blocks. */
static inline f32 &M741DqAt(M741DEQUE *d, u32 i)
{
    return ((f32 *)M741CdqAt(&d->map, i / d->blockSize))[i % d->blockSize];
}
/* cdeque front(): the untyped slot and the reference the deque casts it to. */
static inline void *M741CdqFrontRaw(M741CDEQUE *d)
{
    return d->data + d->start;
}
static inline void *&M741CdqFront(M741CDEQUE *d)
{
    return *(void **)M741CdqFrontRaw(d);
}
/* Local cdeque used while the map is regrown: empty on entry, its buffer is freed on exit. */
struct M741CdqBufBase {
    M741CdqBufBase()
    {
        M741CdqBufBase *self = this;

        self->cap = 0;
        self->size = 0;
        self->start = 0;
        self->data = 0;
    }
    /* same layout as M741CDEQUE */
    /* 0x0 */ u32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ u32 start;
    /* 0xC */ void **data;
};
struct M741CdqBuf : M741CdqBufBase {
    M741CdqBuf() {}
    ~M741CdqBuf()
    {
        if (data != 0) {
            M741DqFree(data);
        }
    }
};
static u32 M741DqCapacity(M741DEQUE *d)
{
    return d->blockSize * (M741CdqSize(&d->map) - 1);
}
/* The iterator pair as assign() receives it: the cdeque iterator in a 16-byte wrapper. */
class M741CdqIt4Pos {
public:
    M741CdqIt4Pos(const M741CdqIt &x) : dq(x.dq), idx(x.idx), ptr(x.ptr) {}
    /* 0x0 */ M741CDEQUE *dq;
    /* 0x4 */ u32 idx;
    /* 0x8 */ void **ptr;
};
class M741CdqIt4Base : public M741CdqIt4Pos {
public:
    M741CdqIt4Base(const M741CdqIt &x) : M741CdqIt4Pos(x) {}
};
class M741CdqIt4 : public M741CdqIt4Base {
public:
    M741CdqIt4(const M741CdqIt &x) : M741CdqIt4Base(x) {}
    void *cur() const { return ptr; }
    void *&ref() const { return *(void **)cur(); }
    void *operator*() const { return ref(); }
    M741CdqIt4 &operator++()
    {
        idx++;
        if (++ptr == dq->data + dq->cap) {
            ptr = dq->data;
        }
        return *this;
    }
    bool operator==(const M741CdqIt4 &o) const { return idx == o.idx; }
    bool operator!=(const M741CdqIt4 &o) const { return !(*this == o); }
    friend u32 operator-(const M741CdqIt4 &x, const M741CdqIt4 &y) { return x.idx - y.idx; }
    /* 0xC */ u32 pad;
};
struct M741InputTag {
};
struct M741ForwardTag : M741InputTag {
};
struct M741BidirTag : M741ForwardTag {
};
struct M741RandomTag : M741BidirTag {
};
extern "C" void fn_1_74C8(M741CDEQUE *d, M741CdqIt4 first, M741CdqIt4 last, M741RandomTag tag);
extern "C" void fn_1_723C(M741CDEQUE *d, u32 n, void *value);
extern "C" M741CdqIt fn_1_78D4(M741CDEQUE *d, M741CdqIt first, M741CdqIt last);
extern "C" void fn_1_7DC8(M741CDEQUE *d, M741CdqIt pos, u32 n, void *const &value);
extern "C" M741DqIt fn_1_5A58(M741DEQUE *d, u32 i);
extern "C" M741DqIt fn_1_6AB0(M741DEQUE *d, u32 i);
extern "C" void fn_1_6C08(M741DEQUE *d, M741DqCIt first, M741DqCIt last);
/* begin() / end() of the clock history deque. */
static M741DqIt M741DqBegin(M741DEQUE *d)
{
    return fn_1_5A58(d, d->start);
}
static M741DqIt M741DqEnd(M741DEQUE *d)
{
    return fn_1_5A58(d, d->start + d->size);
}
/* begin() / end() of the second deque instantiation (fn_1_6AB0). */
static M741DqIt M741DqBeginB(M741DEQUE *d)
{
    return fn_1_6AB0(d, d->start);
}
static M741DqIt M741DqEndB(M741DEQUE *d)
{
    return fn_1_6AB0(d, d->start + d->size);
}
#pragma cplusplus reset
asm void fn_1_6F34(void);
asm void fn_1_6F3C(void);
M741CDEQUE *fn_1_6F44(M741CDEQUE *d, s16 del);
void **fn_1_6FB0(M741CDEQUE *d, u32 i);
void fn_1_6FDC(M741CDEQUE *d);
void fn_1_7018(M741CDEQUE *d, u32 n);
void fn_1_7860(M741CDEQUE *a, M741CDEQUE *b);
void fn_1_8D9C(M741CDEQUE *d, void **value);
u32 fn_1_90F4(M741CDEQUE *d);
void fn_1_9154(void);
void fn_1_91A4(void);
f32 fn_1_950C(s32 side);
void fn_1_95B4(void);
void fn_1_97AC(void);
void fn_1_97C0(void);
typedef struct M701CtrlHolder_s {
    struct M701Ctrl_s *ctrl;
} M741CTRLHOLDER;

#pragma cplusplus on
class M741CtrlV {
public:
    virtual ~M741CtrlV();
};
#pragma cplusplus reset

M741CTRLHOLDER * fn_1_984C(M741CTRLHOLDER *self, s16 del);
M741EMITTER *fn_1_98C8(M741EMITTER *thisP, ANIMDATA *anim, s32 camIdx);
void fn_1_9A90(M741EMITTER *e, HU3D_PARTICLE_DATA *p);
void fn_1_9CC0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_A1A4(M741EMITTER *e, Vec *v);
void fn_1_A24C(M741EMITTER *e, Vec *v);
void fn_1_A2A4(M741EMITTER *e, f32 speed);
M741FX *fn_1_A2AC(M741FX *thisP, ANIMDATA *anim, Vec *pos, s32 camIdx);
M741FX *fn_1_A36C(M741FX *thisP, s16 del);
void fn_1_A3DC(M741FX *thisP);
void fn_1_A454(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx);
void fn_1_A664(void);
f32 fn_1_A6BC(f32 cur, f32 target, f32 scale, f32 gain, f32 range);
void fn_1_A77C(s32 *arr, s32 n);
void fn_1_A830(s32 *out);
void fn_1_A90C(s32 *out);
void fn_1_A9E8(s32 *out);
void fn_1_AAC4(s32 *out);
void fn_1_AB80(s32 *first, s32 *last);
void fn_1_ADE4(s32 *a, s32 *b, s32 *c);
s32 *fn_1_AED4(s32 *first, s32 *last, M741CMP *cmp);
s32 *fn_1_B200(s32 *first, s32 *last, M741CMP *cmp);
void fn_1_B5E8(s32 *first, s32 *last);
HU3D_CAMERA *fn_1_B688(u16 mask);
M741SNDVIEW *fn_1_B6EC(u16 mask);
f32 fn_1_B750(Vec *pos, Vec *out, HU3D_CAMERA *cam, M741SNDVIEW *view);
s32 fn_1_B8A4(f32 dist);
s16 fn_1_B998(f32 *x, s32 *range);
void fn_1_BA88(s32 id);
void fn_1_BAB0(s32 a0);
void fn_1_BAB0(s32 id)
{
    HuAudFXStop(id);
}

void fn_1_BAD8(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_BB04(void);
void fn_1_BB04(void)
{
}

void fn_1_BB08(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_BB68(s32 layout);
s32 fn_1_BF90(u16 mask, Vec *pos);
s16 fn_1_C114(u16 mask, Vec *pos);
void fn_1_C3AC(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_C78C(u16 mask, s32 id, Vec *pos);
void fn_1_CA4C(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_CD14(u16 mask, s32 id, Vec *pos);
void fn_1_D10C(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_D50C(u16 mask, s32 id, Vec *pos);
void fn_1_D7DC(u16 mask, s32 id, Vec *pos);
s32 fn_1_DA9C(u16 mask, s32 id, Vec *pos);
void fn_1_DC3C(u16 mask, s32 charNo, Vec *pos);
void fn_1_DDD4(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_E220(s32 id, s16 pitch);
void fn_1_E258(u16 mask);
void fn_1_E37C(u16 mask, f32 aspect);
f32 fn_1_E448(f32 y0, f32 y1, f32 *a, f32 *b);
void fn_1_E55C(f32 *a, f32 *b, f32 total, f32 m);
void fn_1_E6F8(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1);
void fn_1_EE7C(s32 mode);
void fn_1_EF7C(s32 on);
void fn_1_EFB8(s32 on);
void fn_1_EFF4(u16 mask);
void fn_1_F014(u16 mask);
void fn_1_F038(f32 v);
f32 fn_1_F048(f32 h, f32 w);
void fn_1_F070(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_F14C(s32 v);
s32 fn_1_F15C(void);
void fn_1_F16C(s32 x);
void fn_1_F1B0(s32 x);
void fn_1_F1F4(s32 w, s32 h);
void fn_1_F22C(s32 *xs, s32 nx);
void fn_1_F274(s32 *ys, s32 ny);
void fn_1_F2BC(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_F488(void);
SPRCACHE *fn_1_F508(SPRCACHE *m, s16 del);
void fn_1_F58C(void);
ANIMDATA *fn_1_F628(s32 id);
void fn_1_F6E8(void);
void fn_1_F768(void);
void fn_1_F804(s32 *ids, s32 count);
ANIMDATA *fn_1_F8F4(s32 id);
void fn_1_F9D0(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_FB18(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_FB94(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_FCBC(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_FDC8(SPRCACHE *m, SPRNODE *n);
void *fn_1_10228(SPRCACHE *m);
void *fn_1_10230(void *a);
void fn_1_10234(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_10274(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_103DC(SPRNODE *x, SPRNODE *root);
void fn_1_1081C(SPRNODE *x, SPRNODE **root);
void fn_1_108E4(SPRNODE *x, SPRNODE **root);
SPRCACHE *fn_1_109AC(SPRCACHE *m, s16 del);
void fn_1_10A08(void *a);
void fn_1_10A0C(void *a);
void fn_1_10A10(void *alloc, void *p, s32 n);
void fn_1_10A38(void *alloc, void *p);
void *fn_1_10A3C(s32 size);
void fn_1_10AC0(void);
void fn_1_10B8C(void *object, void *dtor, void **regmem);
void fn_1_10BB4(void);
asm u8 fn_1_10C14(M741DELEGATE *m);
asm u8 fn_1_10C44(M741DELEGATE *a, M741DELEGATE *b);


asm void __ptmf_scall(void);

M741DELEGATE *fn_1_10D38(s32 adj, M741DELEGATE *src, M741DELEGATE *dst);
void *OpNew(u32 size);
void *OpNewArr(u32 size);
void OpDelete(void *ptr);
void OpDeleteArr(void *ptr);
void *fn_1_10F24(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_10FB8(void *mem, s32 size);
void fn_1_11008(OPHEAP *h, void *p);
void fn_1_110EC(OPHEAP *h, HEAPBLK *blk);
void fn_1_11130(OPHEAP *h, void *base0, s32 size);
void *fn_1_111A8(OPHEAP *h, u32 n);
HEAPBLK *fn_1_11210(OPHEAP *h, s32 size);
void fn_1_11268(M741LOOK *look, f32 pitch, f32 yaw);
void fn_1_1132C(M741LOOK *look, f32 pitch);
void fn_1_11584(M741LOOK *look, f32 roll);
void fn_1_115F0(M741LOOK *look);
void fn_1_1164C(M741LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_116F4(M741LOOK *look, Mtx m);
void fn_1_11748(M741LOOK *look, Vec *v);
void fn_1_117B0(M741LOOK *look, Vec *d);
void fn_1_11804(M741LOOK *p);
void fn_1_11898(M741LOOK *look, Vec *pos);
void fn_1_11904(M741LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_119BC(M741CAMENT *e, u16 bit);
void fn_1_119FC(M741CAMENT *e, u16 bit);
void fn_1_11A3C(M741LOOK *look);
f32 fn_1_11A74(M741LOOK *look, void *b, M741VEC *list);
M741SOLVE *fn_1_11B40(M741SOLVE *s, s16 del);
M741INTVEC *fn_1_11C0C(M741INTVEC *thisP, s16 del);
M741INTVEC *fn_1_11CA0(M741INTVEC *thisP, s16 del);
f32 fn_1_11D2C(M741LOOK *look, void *b, void *target);
void fn_1_11E68(M741SOLVE *s, M741LOOK *look, M741VPORT *vp, M741VEC *arr);
s32 fn_1_11EF8(M741SOLVE *s, M741LOOK *look, M741VEC *arr);
void fn_1_120C0(M741SOLVE *s, M741VPORT *vp);
void fn_1_12260(M741SOLVE *s);
void fn_1_12538(M741SOLVE *s);
void fn_1_1260C(M741SOLVE *s, M741VPORT *vp);
void fn_1_1291C(M741SOLVE *s, M741LOOK *look);
void fn_1_129E4(M741VPORT *v);
void fn_1_12A78(M741VPORT *v, u16 bit);
void fn_1_12AF0(M741VPORT *v, u16 bit);
void *fn_1_12B48(M741VEC *v, s16 del);
void *fn_1_12BA8(M741VEC *v, s16 del);
void fn_1_12C00(M741VEC *v, u32 n, s32 *valp);
void VecInsert(M741INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void fn_1_130B0(M741VEC *v, u32 n);
void fn_1_131E4(M741VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_137D8(M741VEC *v, u32 n);
void fn_1_139FC(M741VEC *v);
M741VEC *fn_1_13A58(M741VEC *v, s16 del);
void fn_1_13AFC(M741LOOK *look, M741POSE *pose);
void fn_1_13B9C(M741LOOK *look, M741POSE *pose);
void fn_1_13C00(M741LOOK *out, M741POSE *a, M741POSE *b, f32 t);
void fn_1_13D10(M741LOOK *out, M741LOOK *a, M741LOOK *b, f32 t);
M741FOCUS *fn_1_13E80(M741FOCUS *p, s32 v);
M741FOCUS *fn_1_13EF8(M741FOCUS *p, M741FOCUS *src);
M741FOCUS *fn_1_13F3C(M741FOCUS *p, Vec *pos, s32 v);
M741FOCUS *fn_1_13FD0(M741FOCUS *p, Vec *pos, s32 v);
void fn_1_1406C(M741FOCUS *dst, M741FOCUS *src);
void fn_1_140D4(f32 *dst, f32 *src);
void fn_1_140F8(Vec *dst, Vec *src);
void *fn_1_14114(void *p, s16 del);
void fn_1_14168(M741INTVEC *vec, s32 id);
void fn_1_14228(M741INTVEC *vec, s32 id);
void fn_1_142E8(u8 *p);
void fn_1_14308(M741FOCUS *p);
void fn_1_14344(M741FOCUS *f, s32 v);
void fn_1_14354(M741FOCUS *f);
void fn_1_14368(void *a0);
void fn_1_1437C(M741FOCUS *f);
void fn_1_14390(M741FOCUS *f);
M741CAMMOTION *fn_1_143A4(M741CAMMOTION *thisP, s32 dataNum, u16 bit);
M741CAMMOTION *fn_1_1443C(M741CAMMOTION *thisP, s16 del);
void fn_1_144CC(M741CAMMOTION *thisP, u16 bit);
void fn_1_14558(M741CAMMOTION *thisP, u16 bit);
void fn_1_145B4(M741CAMMOTION *thisP);
s32 fn_1_14608(M741CAMMOTION *thisP);
f32 fn_1_1463C(M741CAMMOTION *thisP);
void fn_1_146B4(M741CAMMOTION *thisP);
asm void fn_1_14714(void);
asm void fn_1_1471C(void);
M741MODEL *fn_1_14724(M741MODEL *thisP, s16 del);
M741CHAR *fn_1_1477C(M741CHAR *c, s32 id, s32 arg);
void *fn_1_14808(M741VEC *v, s16 del);
void *fn_1_14868(M741VEC *v, s16 del);
M741CHAR *fn_1_148C0(M741CHAR *c);
M741CHAR *fn_1_14918(M741CHAR *c, s16 del);
void fn_1_14A2C(M741CHAR *c, s16 del, s32 id);
void fn_1_14A70(M741CHAR *c, u32 key);
void fn_1_14B00(M741CHAR *c, void *keys, s32 n);
void fn_1_14BB8(M741CHAR *c, u32 key, u32 attr);
void fn_1_14C88(M741CHAR *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_14D78(M741CHAR *c, u32 key, u16 attr);
void fn_1_14DB4(M741CHAR *c, f32 time);
f32 fn_1_14DF0(M741CHAR *c);
f32 fn_1_14E5C(M741CHAR *c);
u8 fn_1_14E90(M741CHAR *c);
s32 fn_1_14ED4(M741CHAR *c);
void fn_1_14F10(M741CHAR *c, u32 key);
void fn_1_14F64(M741CHAR *c);
void fn_1_14FAC(M741CHAR *c);
s32 fn_1_14FF4(M741MOTENT *e, u32 key);
s16 fn_1_15008(M741CHAR *c, u32 key);
void fn_1_1519C(M741MOTENT *it, M741MOTENT *last, M741KILLFN *f);
void fn_1_15214(M741VEC *v, M741MOTENT *volatile pos, u32 n, M741MOTENT *val);
M741VEC *fn_1_1584C(M741VEC *v, s16 del);
void fn_1_158D8(M741VEC *v);
void fn_1_15934(void);
void fn_1_15938(void);
void *fn_1_1593C(void *p);
void fn_1_159A0(void *p, s32 a, s32 b);
void fn_1_159A4(M741LOOK *dst, M741LOOK *src);
EVHUB *fn_1_15A04(EVHUB *p);
void *fn_1_15ABC(void *p, s16 del);
void *fn_1_15B24(M741VEC *v, s16 del);
void *fn_1_15B84(M741VEC *v, s16 del);
SPRCACHE *fn_1_15BDC(SPRCACHE *m, s16 del);
u8 *fn_1_15C60(u8 *p, s16 del);
void fn_1_15D2C(EVMAP *m, s32 key, M741FUNCTOR *f);
EVPAIR *fn_1_15ED8(EVPAIR *p, s16 del);
EVPAIR *fn_1_15F6C(EVPAIR *p, s16 del);
void fn_1_16000(EVMAP *m, M741FUNCTOR *f);
void *fn_1_16090(void *self);
void *fn_1_16164(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_16338(EVHUB *hub, M741EVMSG *msg);
s32 fn_1_16500(M741FUNCTOR *f, void *arg);
void fn_1_16540(M741EVMSG *msg, f32 delay);
void fn_1_167BC(M741LISTENER *thisP);
void *fn_1_167D8(void *p, s16 del);
void fn_1_168C4(void *f, s32 key);
void fn_1_16918(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_16E94(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_16F10(SPRCACHE *m, s16 del);
u8 fn_1_16F8C(FNSET *s, M741FUNCTOR **key);
SPRNODE *fn_1_17028(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_17134(void *itp);
void fn_1_171EC(EVMAP *m, EVNODE *n);
void *fn_1_179B4(void *a0);
void *fn_1_179BC(void *a0);
void *fn_1_179C0(void *a0);
void *fn_1_179C8(void *a0);
EVINS *fn_1_179CC(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_17B20(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_17B60(FNSET *m, FNNODE *n);
FNINS *fn_1_17FC0(FNINS *out, FNSET *s, M741FUNCTOR **key);
FNSET *fn_1_180FC(FNSET *dst, FNSET *src);
void fn_1_18200(SPRCACHE *m, u8 *cmp, u8 *cmp2);
FNNODE **fn_1_18240(FNNODE **out, FNSET *s, M741FUNCTOR **key);
EVNODE *fn_1_18328(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_18468(FNSET *s, FNNODE *parent, u8 left, u8 upd, M741FUNCTOR **key);
FNNODE *fn_1_185B4(FNSET *dst, FNNODE *src);
void fn_1_18CA4(u32 *p, u8 red);
void fn_1_18CD0(FNNODE *n, u8 red);
u8 fn_1_18CFC(FNNODE *n);
void fn_1_18D2C(void *a0, s32 a1);
void fn_1_18D40(FNSET *s, FNNODE **it);
void fn_1_18E7C(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_19C5C(EVPAIR *out, s32 key, FNSET *set);
SPRCACHE *fn_1_19CB4(SPRCACHE *m, s16 del);
void *fn_1_19D38(void *thisP, s16 del);
void *fn_1_19D94(void **thisP, s16 del);
void fn_1_19DEC(void *a0);
void fn_1_19DF0(void *a0);
void *fn_1_19DF4(void *a0);
void fn_1_19DF8(void *a0);
void fn_1_19DFC(void *a0);
void fn_1_19E00(void *alloc, void *p, s32 n);
void *fn_1_19E28(void *a0, void *a1);
void fn_1_19E2C(void *alloc, void *p, s32 n);
void fn_1_19E54(void *alloc, void *elem);
void fn_1_19E80(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_19ED4(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_19F20(FNSET *dst, FNSET *src);
void fn_1_19F5C(void *alloc, s32 *dst, s32 *src);
void *fn_1_19F90(void *alloc, u32 n, void *hint);
M741VEC *fn_1_19FF4(M741VEC *v, s16 del);
void fn_1_1A080(M741VEC *vp);
void fn_1_1A0DC(M741VEC *qv, M741QENT *first, M741QENT *last, u8 *a);
void fn_1_1A25C(M741VEC *qv, M741QENT *volatile pos, u32 n, M741QENT *val);
void fn_1_1A960(M741VEC *qv);
void fn_1_1A9E4(M741VEC *qv, M741QENT *ent);
M741PQ *fn_1_1AA78(M741PQ *v, u8 *cmp, M741PQ *src);
void fn_1_1AB5C(M741QENT *first, M741QENT *last, u8 *cmp);
void fn_1_1AC84(M741QENT *first, M741QENT *last, u8 *cmp);
void fn_1_1ADA8(M741QENT *first, M741QENT *last, u8 *cmp);
void fn_1_1AF30(M741QENT *first, s32 len, s32 hole, M741QENT *val, u8 *cmp);
void *fn_1_1B01C(s32 size, void *p);
void fn_1_1B024(char *msg);
void *fn_1_1B060(M741OBJ *obj, s32 type);
void *fn_1_1B0E4(M741VEC *v, s16 del);
void *fn_1_1B13C(void *obj, s16 del);
void *fn_1_1B1A8(M741REG *obj);
SPRCACHE *fn_1_1B234(SPRCACHE *m, s16 del);
void *fn_1_1B2B8(void *obj, s16 del);
void fn_1_1B4E4(M741REG *reg, M741OBJ *obj);
void fn_1_1B5CC(void *obj);
void fn_1_1B600(M741REG *reg, SPRPAIR *pair);
void EngineUpdateB(void);
void fn_1_1B91C(s32 key, void (*fn)(void));
void fn_1_1BA24(s32 key, void (*fn)(void));
LNODE *fn_1_1BB2C(s32 key);
s32 fn_1_1BBB8(s32 key);
void fn_1_1BCAC(s32 key, M741INTVEC *out);
SPRCACHE *fn_1_1BDDC(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1BE58(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1BEDC(SPRCACHE *m, s16 del);
SPRNODE *fn_1_1BF58(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRPAIR *fn_1_1C064(SPRCACHE *m, s32 *key);
u8 fn_1_1C18C(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_1C2D0(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1C3DC(SPRCACHE *m, SPRNODE *n);
void *fn_1_1C83C(SPRCACHE *m);
void fn_1_1C844(SPRCACHE *m);
SPRINS *fn_1_1C848(SPRINS *out, SPRCACHE *m, SPRPAIR *pair);
void fn_1_1C99C(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void fn_1_1C9DC(SPRCACHE *m, SPRNODE *n);
void *fn_1_1CE3C(SPRCACHE *m);
void fn_1_1CE44(SPRCACHE *m);
SPRINS *fn_1_1CE48(SPRINS *out, SPRCACHE *m, SPRPAIR *pair);
void fn_1_1CF9C(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1CFDC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_1D144(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1D2AC(SPRCACHE *m, SPRNODE **it);
void *fn_1_1D3E8(void *thisP, s16 del);
void fn_1_1D444(LNODE *list, void (*fn)(void *obj));
void *fn_1_1D534(M741VEC *v, s16 del);
void fn_1_1D58C(void *a);
void fn_1_1D590(SPRCACHE *m);
void fn_1_1D594(void *a);
void fn_1_1D598(SPRCACHE *m);
void fn_1_1D59C(void *alloc, void *p, s32 n);
void fn_1_1D5C4(SPRCACHE *m, s32 *key);
void fn_1_1D5C8(void *alloc, void *p, s32 n);
void fn_1_1D5F0(SPRCACHE *m, s32 *key);
void fn_1_1D5F4(LNODE *n);
void *fn_1_1D600(LNODE *n, s16 del);
void fn_1_1D664(LNODE *n);
void fn_1_1D688(LNODE *n, LNODE *pos);
void fn_1_1D6B8(LNODE *n, LNODE *pos);
void fn_1_1D6E8(LNODE *thisP, LNODE *other);
void fn_1_1D770(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1D828(LSNCMP cmp, LSN *head);
LSN *fn_1_1DED0(LSN *a);
LSN *fn_1_1DF24(LSNCMP cmp, LSN *a, LSN *b);
void fn_1_1DFD0(s32 bit);
s32 fn_1_1E068(void);
void fn_1_1E0F4(void);
void fn_1_1E164(void);
s32 fn_1_1E22C(void);
void fn_1_1E23C(void);
void *fn_1_1E294(LNODE *n, s16 del);
void fn_1_1E2EC(void);
void *fn_1_1E2F0(void *obj, s16 del);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *volatile shell, s32 volatile objMax, s32 volatile prio);
void GameShell_StartActor(GAMESHELL *shell);
void fn_1_1E5D4(void);
void GameShell_ObjFunc(OMOBJ *obj);
void GameShell_IsFinal(GAMESHELL *shell);
void GameShell_ExitObjFunc(OMOBJ *obj);
void GameShell_WinnerAdd(s32 player);
s32 GameShell_IsWinner(s32 player);
void GameShell_MesStart(void);
void GameShell_MesFinish(void);
s32 GameShell_MesDone(void);
void GameShell_ShowResult(void);
void GameShell_ShowRecord(s32 record);
void WipeFadeIn(void);
void WipeFadeOut(void);
void GameShell_Finish(void);
void fn_1_1ECF4(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL *fn_1_1EDB8(GAMESHELL *thisP, s16 del);
void GameShell_InitTimes(void);
void fn_1_1EE94(void);
f32 fn_1_1EE98(f64 a, f64 b);
f32 fn_1_1EF50(f64 a, f64 b, f32 limit);
void fn_1_1F0B4(M741MODEL *thisP);
M741MODEL *fn_1_1F130(M741MODEL *thisP, void *data);
M741MODEL *fn_1_1F1CC(M741MODEL *thisP, s32 dataNum);
void fn_1_1F210(M741MODEL *thisP, s32 dataNum);
M741MODEL *fn_1_1F2B0(M741MODEL *thisP, void *data);
s32 fn_1_1F34C(s32 n);
M741MODEL *fn_1_1F3B8(M741MODEL *thisP, s32 charNo, s32 kind);
M741MODEL *fn_1_1F4CC(M741MODEL *thisP, M741MODEL *volatile src);
M741MODEL *fn_1_1F57C(M741MODEL *thisP, M741MODEL *src);
s16 fn_1_1F630(M741MODEL *thisP, s16 id);
void fn_1_1F678(M741MODEL *thisP, s32 attr);
void fn_1_1F6B0(M741MODEL *thisP, s32 attr);
u32 fn_1_1F6E8(M741MODEL *thisP);
void fn_1_1F71C(M741MODEL *thisP, f32 *src);
void fn_1_1F798(M741MODEL *thisP, Vec *v);
Vec *fn_1_1F7E0(M741MODEL *thisP, Vec *v);
void fn_1_1F828(M741MODEL *thisP, Vec *v);
Vec *fn_1_1F870(M741MODEL *thisP, Vec *v);
void fn_1_1F8B8(M741MODEL *thisP, f32 y);
f32 fn_1_1F908(M741MODEL *thisP);
void fn_1_1F944(M741MODEL *thisP, Vec *v);
void fn_1_1F98C(M741MODEL *thisP, f32 s);
void fn_1_1F9D4(M741MODEL *thisP, f32 lvl);
void fn_1_1FA0C(M741MODEL *thisP, s16 layer);
void fn_1_1FA44(M741MODEL *thisP, u16 bit);
u8 fn_1_1FA7C(M741MODEL *thisP, u16 bit);
void fn_1_1FAC8(M741MODEL *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_1FB30(M741MODEL *thisP, u8 dynamicF);
void fn_1_1FB74(M741MODEL *thisP, Vec *v);
void fn_1_1FBB8(M741MODEL *thisP, void *p);
Mtx *fn_1_1FBD8(M741MODEL *thisP);
void fn_1_1FBF8(M741MODEL *thisP, Mtx src);
void fn_1_1FC60(M741MODEL *thisP, char *objName, Mtx mtx);
HSF_OBJECT *fn_1_1FCA4(M741MODEL *thisP, char *name);
void fn_1_1FCF0(M741MODEL *thisP, M741VEC *out);
void fn_1_1FD9C(M741MODEL *thisP, M741VEC *out, char *name);
M741INTVEC *fn_1_1FE34(M741INTVEC *thisP, s16 del);
M741INTVEC *fn_1_1FEC8(M741INTVEC *thisP, s16 del);
void fn_1_1FF54(M741MODEL *thisP, M741VEC *out, M741VEC *names);
void fn_1_200D0(M741MODEL *thisP);
void fn_1_20100(M741MODEL *thisP, char *objName);
void fn_1_20164(M741MODEL *thisP, char *objName);
void fn_1_201C8(M741MODEL *thisP);
void fn_1_201F8(M741MODEL *thisP);
void fn_1_20228(M741MODEL *thisP, s32 attr);
void fn_1_20260(M741MODEL *thisP);
void fn_1_20290(M741MODEL *thisP, char *objName);
void fn_1_202F4(M741MODEL *thisP, char *objName);
void fn_1_20354(M741MODEL *thisP, char *objName);
void fn_1_203B4(M741MODEL *thisP, char *objName);
void fn_1_20448(M741MODEL *thisP, char *objName);
Vec *fn_1_204DC(M741MODEL *thisP, char *objName, Vec *out);
void fn_1_2052C(M741MODEL *thisP, f32 lvl);
void fn_1_20564(M741MODEL *thisP, f32 lvl);
void fn_1_2059C(M741MODEL *thisP, f32 lvl);
void fn_1_205D4(M741MODEL *thisP, f32 start, f32 end);
f32 fn_1_2064C(M741MODEL *thisP);
f32 fn_1_206D0(M741MODEL *thisP);
f32 fn_1_20704(M741MODEL *thisP);
f32 fn_1_20738(M741MODEL *thisP);
f32 fn_1_2076C(M741MODEL *thisP);
f32 fn_1_207A0(M741MODEL *thisP);
void fn_1_207D4(M741MODEL *thisP, f32 speed, u8 inFrames);
void fn_1_208DC(M741MODEL *thisP, f32 speed, u8 inFrames);
u8 fn_1_2097C(M741MODEL *thisP);
s32 fn_1_209E4(M741MODEL *thisP);
u8 fn_1_20B0C(M741MODEL *thisP);
void fn_1_20B50(M741MODEL *thisP);
void fn_1_20B80(M741MODEL *thisP);
void fn_1_20BB0(M741MODEL *thisP, char *objName, u32 attr);
void fn_1_20BF0(M741MODEL *thisP, char *objName, s16 hookModel);
void fn_1_20C30(M741MODEL *thisP);
void fn_1_20C60(M741MODEL *thisP, char *objName, s16 dst);
void fn_1_20CB4(void);
void fn_1_20CC8(void);
void **fn_1_20CDC(M741VEC *v, void **it);
M741MODEL2 *fn_1_20D6C(M741MODEL2 *m, s32 id);
void *fn_1_20DD8(M741VEC *v, s16 del);
void *fn_1_20E38(M741VEC *v, s16 del);
M741MODEL2 *fn_1_20E90(M741MODEL2 *m, M741MODEL *src);
M741MODEL2 *fn_1_20EFC(M741MODEL2 *m, s16 del);
void fn_1_20F88(M741MODEL2 *c, u32 key);
void fn_1_21024(M741MODEL2 *c, u32 *keys, s32 n);
void fn_1_210E8(M741MODEL2 *c, u32 key, s32 attr);
void fn_1_211DC(M741MODEL2 *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_212F0(M741MODEL2 *c, u32 key);
void fn_1_21368(M741MODEL2 *c, u32 key, u32 attr);
void fn_1_21438(M741CHAR *c, u32 key, u16 attr);
s32 fn_1_21474(M741MODEL2 *volatile c);
s32 fn_1_214B8(M741MOTENT *e, u32 key);
s16 fn_1_214CC(M741MODEL2 *c, u32 key);
void fn_1_21648(M741VEC *v, M741MOTENT *volatile pos, u32 n, M741MOTENT *val);
M741VEC *fn_1_21C80(M741VEC *v, s16 del);
void fn_1_21D0C(M741VEC *v);
void fn_1_21D68(M741MT *r, u32 seed);
void fn_1_21DDC(M741MT *r, u32 *key, u32 len);
u32 fn_1_21FA0(M741MT *r);
u32 fn_1_2212C(M741MT *r);
f32 fn_1_222C4(M741MT *r);
f32 fn_1_22488(M741MT *r);
f32 fn_1_2264C(M741MT *r);
f64 fn_1_22820(M741MT *r);
f32 fn_1_22B98(M741MT *r);
M741PARTICLE *fn_1_22D68(M741PARTICLE *p, HU3D_PARTICLE_HOOK cb, ANIMDATA *anim, s32 maxCnt);
M741PARTICLE *fn_1_22E04(M741PARTICLE *thisP, s16 del);
void *fn_1_22E7C(M741PARTICLE *p);
HU3D_PARTICLE_DATA *fn_1_22EB4(M741PARTICLE *p);
HU3D_PARTICLE_DATA *fn_1_22F04(M741PARTICLE *p);
void fn_1_22F60(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx);
void fn_1_22FC4(M741PARTICLE *p, f32 v);
void fn_1_23008(M741PARTICLE *p, f32 v);
M741EMITTER *fn_1_2304C(HU3D_PARTICLE *particle);
void *fn_1_23068(M741CHAROBJ *p, s32 slot, s32 arg);
M741CHAROBJ *fn_1_230D0(M741CHAROBJ *p, s16 del);
void fn_1_23128(M741CHAROBJ *o, s32 slot);
s32 fn_1_23130(void *p);
s16 fn_1_23198(M741CHAROBJ *p);
s16 fn_1_231B4(M741CHAROBJ *p);
s32 fn_1_231D0(void *p);
s32 fn_1_231FC(void *p);
void fn_1_23218(s32 *self, s32 type, s32 time);
s32 fn_1_232E8(void);
M741INTVEC *fn_1_234A0(M741INTVEC *thisP, s16 del);
M741INTVEC *fn_1_23534(M741INTVEC *thisP, s16 del);
u16 fn_1_235C0(void *p);
s32 fn_1_23670(void *p);
u16 fn_1_23720(void *p);
f32 fn_1_237D0(void *p);
f32 fn_1_23898(void *p);
f32 fn_1_23960(void *p);
f32 fn_1_23A28(void *p);
f32 fn_1_23AF0(void *p);
f32 fn_1_23BB8(void *p);
u8 fn_1_23C80(void *p);
u8 fn_1_23D2C(void *p);
u8 fn_1_23DD8(void *p);
typedef struct M783Chr_s {
    /* 0x00 */ s32 slot;
    /* 0x04 */ u8 pad4[0x38];
    /* 0x3C */ s32 set;
    /* 0x40 */ u8 pad40[8];
    /* 0x48 */ u32 flags;
    /* 0x4C */ u8 pad4C[0xC];
    /* 0x58 */ f32 z;
    /* 0x5C */ u8 pad5C[0xD4 - 0x5C];
    /* 0xD4 */ struct M783Ai_s *ai;
} M741CHR;

s32 fn_1_23E84(M741CHR *p);
s32 fn_1_23F30(M741CHR *p);
f32 fn_1_23FDC(M741CHAROBJ *o);
void fn_1_2402C(u8 a0);
M741INTVEC *fn_1_2403C(M741INTVEC *thisP, s16 del);
void fn_1_240C0(M741S16VEC *v, u32 n, u16 *valp);
void fn_1_241BC(M741S16VEC *v, u16 *pos, u32 n, u16 *val);
void RandSeed(u32 seed);
s32 RandNext(void);
s32 RandMod(s32 n);
f32 RandNext2(void);
f32 fn_1_24648(f32 scale);
f32 fn_1_24680(f32 a, f32 b);
void fn_1_246D0(void);
void *fn_1_1E294(LNODE *n, s16 del)
{
    if (n != 0) {
        fn_1_1D600(n, 0);
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}

/* Static ctor of the listener list; registers its dtor. */
void fn_1_1E23C(void)
{
    LNODE *a = (LNODE *)lbl_1_bss_104;
    LNODE *b;

    fn_1_1D5F4(a);
    b = a;
    fn_1_10B8C(b, fn_1_1E294, (void **)lbl_1_bss_F8);
}

void fn_1_1FD9C(M741MODEL *thisP, M741VEC *out, char *name)
{
    M741VEC tmp;
    M741VEC *a = &tmp;
    M741VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_12C00(b, 1, (s32 *)&name);
    fn_1_1FF54(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

void fn_1_21368(M741MODEL2 *c, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)c->m.model;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_214CC(c, key));
    mdl2 = (s16)(s32)c->m.model;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_8E0);
    fn_1_1F6B0(&c->m, 0x400001C0);
    fn_1_1F678(&c->m, attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_2059C(&c->m, fn_1_207A0(&c->m));
    }
}

/* FWD-END */


void Game_InitTimes(void)
{
    lbl_1_bss_0 = fn_1_F4(2);
    lbl_1_bss_4 = (s32)fn_1_E0(3.5);
    lbl_1_bss_8 = (s32)fn_1_E0(3.5);
}


#pragma dont_inline on
f64 fn_1_E0(f64 sec)
{
    return 60.0 * sec;
}


s32 fn_1_F4(s32 sec)
{
    return sec * 60;
}

#pragma dont_inline reset
/* Builds the five cloud models (data dir 0x77) and looks up the parts of the last one. */
M741CLOUDS *fn_1_FC(M741CLOUDS *thisP)
{
    fn_1_1F1CC(&thisP->model[0], 0x770000);
    fn_1_1F1CC(&thisP->model[1], 0x770001);
    fn_1_1F1CC(&thisP->model[2], 0x770001);
    fn_1_1F1CC(&thisP->model[3], 0x770002);
    fn_1_1F1CC(&thisP->model[4], 0x770003);
    fn_1_1FB30(&thisP->model[0], 0);
    fn_1_1FA7C(&thisP->model[0], 3);
    fn_1_1F678(&thisP->model[0], 0x40000001);
    fn_1_1F678(&thisP->model[1], 0x40000001);
    fn_1_1F678(&thisP->model[2], 0x40000001);
    fn_1_1FA44(&thisP->model[1], 1);
    fn_1_1FA44(&thisP->model[2], 2);
    fn_1_201F8((M741MODEL *)&thisP->model[3]);
    thisP->part[0] = fn_1_1FCA4(&thisP->model[4], lbl_1_data_0);
    thisP->part[1] = fn_1_1FCA4(&thisP->model[4], lbl_1_data_7);
    thisP->part[2] = fn_1_1FCA4(&thisP->model[4], lbl_1_data_E);
    thisP->part[3] = fn_1_1FCA4(&thisP->model[4], lbl_1_data_14);
    thisP->part[4] = fn_1_1FCA4(&thisP->model[4], lbl_1_data_1B);
    return thisP;
}

M741MODEL *fn_1_240(M741MODEL *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_1F630((M741MODEL *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

/* Game object ctor: shell base, thread, listener, tweens, the cloud model set and the timer. */
M741GAME *fn_1_2A0(M741GAME *thisP)
{
    M741CLOUDS *n;
    M741CLOUDS *t;

    GameShell_ctor(&thisP->shell);
    ThreadCtor(&thisP->thread, 0x8000);
    fn_1_167BC(&thisP->listener);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_30;
    thisP->thread.vtbl = (void **)(lbl_1_data_30 + 0x18);
    thisP->listener.vtbl = lbl_1_data_30 + 0x28;
    fn_1_1638(&thisP->tw[0], lbl_1_rodata_28, 0);
    fn_1_1638(&thisP->tw[1], lbl_1_rodata_28, 0);
    n = OpNew(sizeof(M741CLOUDS));
    if (n != 0) {
        M741CLOUDS *self = n;
        M741CLOUDS *res;

        fn_1_1F1CC(&self->model[0], 0x770000);
        fn_1_1F1CC(&self->model[1], 0x770001);
        fn_1_1F1CC(&self->model[2], 0x770001);
        fn_1_1F1CC(&self->model[3], 0x770002);
        fn_1_1F1CC(&self->model[4], 0x770003);
        fn_1_1FB30(&self->model[0], 0);
        fn_1_1FA7C(&self->model[0], 3);
        fn_1_1F678(&self->model[0], 0x40000001);
        fn_1_1F678(&self->model[1], 0x40000001);
        fn_1_1F678(&self->model[2], 0x40000001);
        fn_1_1FA44(&self->model[1], 1);
        fn_1_1FA44(&self->model[2], 2);
        fn_1_201F8((M741MODEL *)&self->model[3]);
        self->part[0] = fn_1_1FCA4(&self->model[4], lbl_1_data_0);
        self->part[1] = fn_1_1FCA4(&self->model[4], lbl_1_data_7);
        self->part[2] = fn_1_1FCA4(&self->model[4], lbl_1_data_E);
        self->part[3] = fn_1_1FCA4(&self->model[4], lbl_1_data_14);
        self->part[4] = fn_1_1FCA4(&self->model[4], lbl_1_data_1B);
        res = self;
        n = res;
    }
    t = n;
    thisP->clouds = t;
    TimerCtor(&thisP->timer, 0);
    fn_1_BB68(2);
    lbl_1_bss_28 = lbl_1_rodata_28;
    lbl_1_bss_54 = 0;
    fn_1_F6E8();
    return thisP;
}

/* Game object dtor: drops the sprite cache, timer, cloud models, listener and thread, then the shell base. */
M741GAME *fn_1_4D0(M741GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_30;
        thisP->thread.vtbl = (void **)(lbl_1_data_30 + 0x18);
        thisP->listener.vtbl = lbl_1_data_30 + 0x28;
        fn_1_F768();
        TimerDtor(&thisP->timer, -1);
        if (&thisP->clouds != 0) {
            M741CLOUDS *c = thisP->clouds;

            if (c != 0) {
                if (&c->model[4] != 0) {
                    if (&c->model[4] != 0) {
                        fn_1_1F630((M741MODEL *)&c->model[4], -1);
                    }
                }
                if (&c->model[3] != 0) {
                    if (&c->model[3] != 0) {
                        fn_1_1F630((M741MODEL *)&c->model[3], -1);
                    }
                }
                if (&c->model[2] != 0) {
                    if (&c->model[2] != 0) {
                        fn_1_1F630((M741MODEL *)&c->model[2], -1);
                    }
                }
                if (&c->model[1] != 0) {
                    if (&c->model[1] != 0) {
                        fn_1_1F630((M741MODEL *)&c->model[1], -1);
                    }
                }
                if (c != 0) {
                    if (c != 0) {
                        fn_1_1F630((M741MODEL *)c, -1);
                    }
                }
                OpDelete(c);
            }
        }
        fn_1_167D8(&thisP->listener, 0);
        ThreadDtor(&thisP->thread, 0);
        GameShell_dtor(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
/* Constructor views for new-expressions: the registry (fn_1_1B1A8), camera object (fn_1_18FC), cloud side
 * (fn_1_2BB8), shadow (fn_1_254EC) and model (fn_1_20D6C). Each ctor is the C function of that name. */
class M741RegV {
public:
    M741RegV();
    u8 body[sizeof(M741REG)];
};
class M741CamV {
public:
    M741CamV();
    u8 body[sizeof(M741CAMOBJ)];
};
class M741ViewV {
public:
    M741ViewV(s32 a, s32 b, s32 flag);
    u8 body[0x158];
};
class M741ShadowV {
public:
    M741ShadowV(u16 camBit, Vec *dir, f32 fovDeg);
    u8 body[sizeof(M741SHADOW)];
};
class M741Model2V {
public:
    M741Model2V(s32 id);
    u8 body[sizeof(M741MODEL2)];
};

/* Builds the two cloud sides (lbl_1_bss_2C). */
void fn_1_650(void)
{
    fn_1_A9E8(lbl_1_bss_58);
    lbl_1_bss_2C[0] = (M741VIEW *)new M741ViewV(lbl_1_bss_58[0], lbl_1_bss_58[1], 0);
    lbl_1_bss_2C[1] = (M741VIEW *)new M741ViewV(lbl_1_bss_58[2], lbl_1_bss_58[3], 1);
}

void fn_1_718(void)
{
    M741VNode *a = (M741VNode *)lbl_1_bss_2C[0];
    M741VNode *b;

    if (a != 0) {
        a = a->vdtor(1);
    }
    b = (M741VNode *)lbl_1_bss_2C[1];
    if (b != 0) {
        b = b->vdtor(1);
    }
}

void fn_1_7A4(M741GAME *self)
{
    s32 i;
    M741MODEL2 *m;
    Vec pos;
    Vec dir;
    GXColor color;

    RandSeed(OSGetTick());
    new M741RegV;
    new M741CamV;
    fn_1_650();
    self->goal[0] = lbl_1_rodata_4C;
    self->goal[1] = lbl_1_rodata_4C;
    Hu3DGLightParamGet(0, &pos, &dir, &color);
    dir.x = lbl_1_rodata_28;
    dir.y = lbl_1_rodata_50;
    dir.z = lbl_1_rodata_28;
    lbl_1_bss_24 = (M741SHADOW *)new M741ShadowV(3, &dir, lbl_1_rodata_54);
    fn_1_25C00(lbl_1_bss_24, 0, 1);
    fn_1_25C00(lbl_1_bss_24, 1, 2);
    fn_1_258AC(lbl_1_bss_24, 0x20, 0x20, 0x30, 0x64);
    for (i = 0; i < 4; i++) {
        m = (M741MODEL2 *)new M741Model2V(lbl_1_rodata_2C[i].model);
        lbl_1_bss_34[0][i] = m;
        fn_1_20F88(m, lbl_1_rodata_2C[i].motion);
        fn_1_210E8(m, lbl_1_rodata_2C[i].motion, 0);
        fn_1_1FA44((M741MODEL *)m, 1);
        fn_1_1F678((M741MODEL *)m, 0x40000001);
        m = (M741MODEL2 *)new M741Model2V(lbl_1_rodata_2C[i].model);
        lbl_1_bss_34[1][i] = m;
        fn_1_20F88(m, lbl_1_rodata_2C[i].motion);
        fn_1_210E8(m, lbl_1_rodata_2C[i].motion, 0);
        fn_1_1FA44((M741MODEL *)m, 2);
        fn_1_1F678((M741MODEL *)m, 0x40000001);
    }
}
#pragma cplusplus reset

/* Game thread body (thread vtable +0xC): the whole round, then it parks forever. */
void fn_1_1068(M741GAME *thisP)
{
    f32 end1;
    f32 end2;
    f32 end3;
    f32 end4;
    THREADOBJ *th1;
    THREADOBJ *th2;
    s32 i;
    M741VIEW *va;
    M741VIEW *vb;
    u8 res;
    s32 ib;
    s32 ia;
    M741VIEW *a;
    M741VIEW *b;
    s32 bgm;
    u8 draw;

    fn_1_1DFD0(0);
    WipeFadeIn();
    end1 = lbl_1_rodata_74 + lbl_1_bss_28;
    while (lbl_1_bss_28 < end1) {
        ThreadYield(&thisP->thread, 0);
    }
    fn_1_1DFD0(1);
    GameShell_MesStart();
    bgm = HuAudSStreamPlay(0x3C);
    for (i = 0; (f64)i < fn_1_E0(lbl_1_rodata_80); i++) {
        ThreadYield(&thisP->thread, 0);
    }
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(&thisP->thread, 0);
    }
    fn_1_91A4();
    TimerParamSet(&thisP->timer, fn_1_F4(10), 0, 0);
    TimerModeOnSet(&thisP->timer, 1);
    fn_1_1DFD0(2);
    while (!(u8)TimerDoneCheck(&thisP->timer)) {
        ThreadYield(&thisP->thread, 0);
    }
    va = lbl_1_bss_2C[0];
    va->timeUp = 1;
    vb = lbl_1_bss_2C[1];
    vb->timeUp = 1;
    fn_1_1DFD0(3);
    HuAudSStreamFadeOut(bgm, 1000);
    GameShell_MesFinish();
    end2 = lbl_1_rodata_74 + lbl_1_bss_28;
    while (lbl_1_bss_28 < end2) {
        ThreadYield(&thisP->thread, 0);
    }
    {
        f32 sa;
        f32 sa2;
        f32 sb;
        f32 sb2;

        a = lbl_1_bss_2C[0];
        sa = a->score;
        sa2 = sa;
        ia = (s32)(lbl_1_rodata_58 * sa2);
        b = lbl_1_bss_2C[1];
        sb = b->score;
        sb2 = sb;
        ib = (s32)(lbl_1_rodata_58 * sb2);
        if (ia == ib) {
            fn_1_3780(lbl_1_bss_2C[0]);
            fn_1_3780(lbl_1_bss_2C[1]);
            res = 1;
        } else {
            if (ia < ib) {
                fn_1_3780(lbl_1_bss_2C[0]);
                fn_1_39AC(lbl_1_bss_2C[1], 1);
            } else {
                fn_1_3780(lbl_1_bss_2C[1]);
                fn_1_39AC(lbl_1_bss_2C[0], 1);
            }
            res = 0;
        }
        draw = res;
    }
    end3 = lbl_1_rodata_74 + lbl_1_bss_28;
    while (lbl_1_bss_28 < end3) {
        ThreadYield(&thisP->thread, 0);
    }
    th1 = (THREADOBJ *)thisP;
    if (th1 != 0) {
        th1 = (THREADOBJ *)((u8 *)th1 + 0x30);
    }
    GameShell_FadeOutWait(th1);
    fn_1_5634(lbl_1_bss_2C[0]);
    fn_1_5634(lbl_1_bss_2C[1]);
    fn_1_22F8();
    th2 = (THREADOBJ *)thisP;
    if (th2 != 0) {
        th2 = (THREADOBJ *)((u8 *)th2 + 0x30);
    }
    GameShell_FadeInWait(th2);
    fn_1_1DFD0(4);
    HuAudJinglePlay((s16)(draw ? 0x6A : 0x68));
    GameShell_ShowResult();
    end4 = lbl_1_rodata_88 + lbl_1_bss_28;
    while (lbl_1_bss_28 < end4) {
        ThreadYield(&thisP->thread, 0);
    }
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(&thisP->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield(&thisP->thread, (void *)-1);
    }
}

/* Game vtable +0x14 (onExit): deletes both sides and clears the listener list. */
#pragma cplusplus on
void fn_1_1490(void)
{
    M741VNode *a = (M741VNode *)lbl_1_bss_2C[0];
    M741VNode *b;

    if (a != 0) {
        a = a->vdtor(1);
    }
    b = (M741VNode *)lbl_1_bss_2C[1];
    if (b != 0) {
        b = b->vdtor(1);
    }
    fn_1_1E164();
    fn_1_97AC();
}
#pragma cplusplus reset

/* Holder of a heap array of 5 model handles; deletes them in reverse order. */
typedef struct M741ModelArr_s {
    /* 0x0 */ M741MODEL *arr;
} M741MODELARR;

M741MODELARR *fn_1_1524(M741MODELARR *thisP, s16 del)
{
    if (thisP != 0) {
        M741MODEL *a = thisP->arr;

        if (a != 0) {
            if (&a[4] != 0) {
                if (&a[4] != 0) {
                    fn_1_1F630(&a[4], -1);
                }
            }
            if (&a[3] != 0) {
                if (&a[3] != 0) {
                    fn_1_1F630(&a[3], -1);
                }
            }
            if (&a[2] != 0) {
                if (&a[2] != 0) {
                    fn_1_1F630(&a[2], -1);
                }
            }
            if (&a[1] != 0) {
                if (&a[1] != 0) {
                    fn_1_1F630(&a[1], -1);
                }
            }
            if (a != 0) {
                if (a != 0) {
                    fn_1_1F630(a, -1);
                }
            }
            OpDelete(a);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
void fn_1_1638(M741TWEEN *t, f32 to, s32 mode)
{
    fn_1_167C(t, t->cur, to, mode);
}

#pragma dont_inline reset
/* Round resolution: compares the two sides' scores (in frames). Returns 1 on a draw. */
s32 fn_1_B08(void)
{
    s32 ia;
    s32 ib;
    M741VIEW *a;
    M741VIEW *b;
    f32 sa;
    f32 sa2;
    f32 sb;
    f32 sb2;

    a = lbl_1_bss_2C[0];
    sa = a->score;
    sa2 = sa;
    ia = (s32)(lbl_1_rodata_58 * sa2);
    b = lbl_1_bss_2C[1];
    sb = b->score;
    sb2 = sb;
    ib = (s32)(lbl_1_rodata_58 * sb2);

    if (ia == ib) {
        fn_1_3780(lbl_1_bss_2C[0]);
        fn_1_3780(lbl_1_bss_2C[1]);
        return 1;
    }
    if (ia < ib) {
        fn_1_3780(lbl_1_bss_2C[0]);
        fn_1_39AC(lbl_1_bss_2C[1], 1);
    } else {
        fn_1_3780(lbl_1_bss_2C[1]);
        fn_1_39AC(lbl_1_bss_2C[0], 1);
    }
    return 0;
}

void fn_1_C6C(void)
{
    fn_1_5634(lbl_1_bss_2C[0]);
    fn_1_5634(lbl_1_bss_2C[1]);
    fn_1_22F8();
}

void fn_1_CAC(void)
{
}

/* Game vtbl update (+0x10), once per frame: runs the game thread, engine ticks, cloud timer sounds,
   scrolls the cloud models and the 5 cloud parts. */
extern int sprintf(char *s, const char *fmt, ...);

void fn_1_CB0(M741GAME *thisP)
{
    s32 i;
    s32 j;
    HSF_OBJECT *p;
    s32 k;
    M741MODEL2 *m;
    M741VIEW *v;
    s32 snd0;
    s32 snd1;
    M741CLOUDS *cl;
    M741CLOUDS *c1;
    M741CLOUDS *c2;
    s16 id;
    M741CLOUDS *c3;
    s16 id2;
    M741CLOUDS *volatile c4;
    f32 g;
    f32 t;
    f32 lim;
    f32 s;
    f32 s2;
    f32 d;
    char buf[0x20];

    ThreadResume(&thisP->thread, 0);
    EngineUpdateA();
    EngineUpdateB();
    fn_1_1E0F4();
    for (i = 0; i < 2; i++) {
        v = lbl_1_bss_2C[i];
        s = v->score;
        s2 = s;
        if (!(s2 < thisP->goal[i])) {
            g = thisP->goal[i];
            thisP->goal[i] += lbl_1_rodata_4C;
            t = lbl_1_rodata_5C * (g / lbl_1_rodata_4C);
            if (i == 0) {
                if (g >= lbl_1_rodata_60) {
                    snd0 = 0x63B;
                } else {
                    snd0 = 0x639;
                }
                fn_1_BA88(snd0);
                fn_1_1638((M741TWEEN *)((u8 *)thisP + 0x36C), t, (s32)fn_1_17FC(lbl_1_rodata_64));
            } else {
                if (g >= lbl_1_rodata_60) {
                    snd1 = 0x63C;
                } else {
                    snd1 = 0x63A;
                }
                fn_1_BA88(snd1);
                fn_1_1638((M741TWEEN *)((u8 *)thisP + 0x380), t, (s32)fn_1_17FC(lbl_1_rodata_64));
            }
        }
    }
    c1 = thisP->clouds;
    fn_1_2052C(&c1->model[1], fn_1_16B0((M741TWEEN *)((u8 *)thisP + 0x36C)));
    c2 = thisP->clouds;
    fn_1_2052C(&c2->model[2], fn_1_16B0((M741TWEEN *)((u8 *)thisP + 0x380)));
    for (j = 0; j < 4; j++) {
        sprintf(buf, (char *)lbl_1_data_22, j + 1);
        m = lbl_1_bss_34[0][j];
        id = (s16)(s32)m->m.model;
        c3 = thisP->clouds;
        fn_1_20C60(&c3->model[1], buf, id);
        m = lbl_1_bss_34[1][j];
        id2 = (s16)(s32)m->m.model;
        c4 = thisP->clouds;
        fn_1_20C60(&c4->model[2], buf, id2);
    }
    lbl_1_bss_28 = fn_1_17E4((f32)++lbl_1_bss_54);
    fn_1_95B4();
    for (k = 0; k < 5; k++) {
        cl = thisP->clouds;
        p = cl->part[k];
        d = lbl_1_rodata_58 * (lbl_1_rodata_68 * ((f32)(5 - k) * lbl_1_rodata_6C));
        p->mesh.base.pos.x += d;
        lim = lbl_1_rodata_70;
        if (p->mesh.base.pos.x > lim) {
            p->mesh.base.pos.x -= lbl_1_rodata_74 * lim;
        }
    }
}


#pragma dont_inline on
void fn_1_167C(M741TWEEN *r, f32 a, f32 b, s32 total)
{
    r->limit = total;
    r->count = 0;
    if (total == 0) {
        r->cur = b;
        r->from = b;
        r->to = b;
    } else {
        r->cur = a;
        r->from = a;
        r->to = b;
    }
}


f32 fn_1_16B0(M741TWEEN *r)
{
    f32 v = r->cur;

    if (r->count <= r->limit) {
        f64 num;
        f64 t;

        num = (f64)(r->count = r->count + 1);
        t = num / (f64)(r->limit + 1);
        v = r->from * (lbl_1_rodata_A0 - t) + r->to * t;
        r->cur = v;
    }
    return v;
}

#pragma dont_inline reset
void fn_1_1790(void)
{
    lbl_1_bss_18 = 120;
    lbl_1_bss_1C = 210;
    lbl_1_bss_20 = 210;
}

/* Multiple inheritance thunks: this-adjust, then the real method. */
asm void fn_1_17C4(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_1068
}

asm void fn_1_17CC(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_4D0
}

asm void fn_1_17D4(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_CAC
}

asm void fn_1_17DC(void)
{
    nofralloc
    subi r3, r3, 0x368
    b fn_1_4D0
}

#pragma dont_inline on
f32 fn_1_17E4(f32 x)
{
    return lbl_1_rodata_90[0] * x;
}

f32 fn_1_17FC(f32 x)
{
    return lbl_1_rodata_5C * x;
}
#pragma dont_inline reset

void fn_1_1810(void *p)
{
#define LK ((M741LOOK *)p)
    LK->pos.x = lbl_1_rodata_A8;
    LK->pos.y = lbl_1_rodata_A8;
    LK->pos.z = lbl_1_rodata_AC;
    LK->target.x = lbl_1_rodata_A8;
    LK->target.y = lbl_1_rodata_B0;
    LK->target.z = lbl_1_rodata_A8;
    LK->up.x = lbl_1_rodata_A8;
    LK->up.y = lbl_1_rodata_AC;
    LK->up.z = lbl_1_rodata_A8;
#undef LK
}

f32 fn_1_18A4(f32 t)
{
    f32 t2 = t * t;
    f32 t3 = t2 * t;

    return 3.0f * t2 - 2.0f * t3;
}

M741CAMOBJ *fn_1_18FC(M741CAMOBJ *thisP)
{
    M741TWEEN t0;
    M741TWEEN t1;
    Vec tmpv;
    f32 near;
    f32 far;
    M741CAMOBJ *b;

    fn_1_1B060(&thisP->obj, 0x8000);
    b = (M741CAMOBJ *)&thisP->v10;
    if (b != 0) {
        b = (M741CAMOBJ *)((u8 *)b - 0x10);
    }
    lbl_1_bss_6C = b;
    thisP->obj.vtbl = (void **)lbl_1_data_88;
    fn_1_1593C(&thisP->look);
    fn_1_1638(&thisP->tw0, lbl_1_rodata_A8, 0);
    fn_1_1638(&thisP->tw1, lbl_1_rodata_A8, 0);
    thisP->look.look.pos.x = lbl_1_rodata_A8;
    thisP->look.look.pos.y = lbl_1_rodata_A8;
    thisP->look.look.pos.z = lbl_1_rodata_AC;
    thisP->look.look.target.x = lbl_1_rodata_A8;
    thisP->look.look.target.y = lbl_1_rodata_B0;
    thisP->look.look.target.z = lbl_1_rodata_A8;
    thisP->look.look.up.x = lbl_1_rodata_A8;
    thisP->look.look.up.y = lbl_1_rodata_AC;
    thisP->look.look.up.z = lbl_1_rodata_A8;
    thisP->lookA.pos.x = lbl_1_rodata_A8;
    thisP->lookA.pos.y = lbl_1_rodata_A8;
    thisP->lookA.pos.z = lbl_1_rodata_AC;
    thisP->lookA.target.x = lbl_1_rodata_A8;
    thisP->lookA.target.y = lbl_1_rodata_B0;
    thisP->lookA.target.z = lbl_1_rodata_A8;
    thisP->lookA.up.x = lbl_1_rodata_A8;
    thisP->lookA.up.y = lbl_1_rodata_AC;
    thisP->lookA.up.z = lbl_1_rodata_A8;
    thisP->lookB.pos.x = lbl_1_rodata_A8;
    thisP->lookB.pos.y = lbl_1_rodata_A8;
    thisP->lookB.pos.z = lbl_1_rodata_AC;
    thisP->lookB.target.x = lbl_1_rodata_A8;
    thisP->lookB.target.y = lbl_1_rodata_B0;
    thisP->lookB.target.z = lbl_1_rodata_A8;
    thisP->lookB.up.x = lbl_1_rodata_A8;
    thisP->lookB.up.y = lbl_1_rodata_AC;
    thisP->lookB.up.z = lbl_1_rodata_A8;
    Hu3DCameraCreate(3);
    near = lbl_1_rodata_BC;
    far = lbl_1_rodata_C0;
    Hu3DCameraPerspectiveSet(3, lbl_1_rodata_C4, near, far, lbl_1_rodata_C8);
    fn_1_EE7C(1);
    fn_1_1638(&t0, lbl_1_rodata_CC, 0);
    thisP->tw0.limit = t0.limit;
    thisP->tw0.count = t0.count;
    thisP->tw0.cur = t0.cur;
    thisP->tw0.from = t0.from;
    thisP->tw0.to = t0.to;
    tmpv = *(Vec *)lbl_1_data_70;
    thisP->v10 = tmpv;
    thisP->fD8 = 0;
    fn_1_1638(&t1, lbl_1_rodata_AC, 0);
    thisP->tw1.limit = t1.limit;
    thisP->tw1.count = t1.count;
    thisP->tw1.cur = t1.cur;
    thisP->tw1.from = t1.from;
    thisP->tw1.to = t1.to;
    return thisP;
}

/* Camera object dtor. */
M741CAMOBJ *fn_1_1C80(M741CAMOBJ *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_88;
        if (&thisP->v10 != 0) {
            lbl_1_bss_6C = 0;
        }
        fn_1_1B13C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma cplusplus on
/* Real member pointer views of a delegate (M741DELEGATE), for calls from C++ code (emit __ptmf_scall). */
struct M741Cls;
typedef void (M741Cls::*M741PMF)(void);
typedef void (M741Cls::*M741PMFARG)(void *);

/* Camera object update: applies the look to the engine camera (entry form), or rebuilds it from the delegate. */
void fn_1_1D00(M741CAMOBJ *self)
{
    fn_1_159A0(&self->look, 0, 1);
    if ((u8)self->look.f0 != 0) {
        fn_1_119BC((M741CAMENT *)&self->look, 2);
    } else {
        (((M741Cls *)self)->*(*(M741PMF *)&self->v10))();
        fn_1_119BC((M741CAMENT *)&self->lookA, 1);
        fn_1_119BC((M741CAMENT *)&self->lookB, 2);
        fn_1_159A4(&self->look.look, &self->lookA);
    }
}
#pragma cplusplus reset

/* Camera object state handler (delegate data_70): after the intro delay, fits one look per side to the focus nodes. */
/* Empty int vector (vector ctor). */
static void M741IntVecCtor(M741INTVEC *v)
{
    M741INTVEC *base = v;
    M741INTVEC *self = base;

    self->unk0 = 0;
    self->count = 0;
    self->data = 0;
}

/* Int vector dtor body: frees the data block. */
static void M741IntVecDtor(M741INTVEC *v)
{
    if (v->data != 0) {
        s32 *d = v->data;

        OpDelete(d);
    }
}

void fn_1_1D90(M741CAMOBJ *thisP)
{
    M741VPORT vp;
    M741INTVEC listA;
    M741INTVEC listB;
    M741LOOK *la;
    M741LOOK *lb;
    M741POSE poseB;
    M741POSE poseA;
    f32 t;
    f32 s;
    f32 t2;
    f32 t3;
    f32 cur;
    f32 s0;
    f32 s1;

    fn_1_129E4(&vp);
    vp.w = vp.w * lbl_1_rodata_EC;
    switch (thisP->fD8) {
        case 0:
            if (lbl_1_bss_28 < lbl_1_rodata_F0) {
                break;
            }
            fn_1_1638(&thisP->tw0, lbl_1_rodata_F4, (s32)fn_1_E0(lbl_1_rodata_F8));
            fn_1_1638(&thisP->tw1, lbl_1_rodata_A8, (s32)fn_1_E0(lbl_1_rodata_F8));
            thisP->fD8++;
            break;
        case 1:
            break;
    }
    if (thisP->tw0.count <= thisP->tw0.limit) {
        fn_1_F16C((s32)fn_1_16B0(&thisP->tw0));
    }
    M741IntVecCtor(&listA);
    M741IntVecCtor(&listB);
    fn_1_14168(&listA, 0);
    fn_1_14168(&listB, 1);
    thisP->lookA.pos.x = lbl_1_rodata_A8;
    thisP->lookA.pos.y = lbl_1_rodata_A8;
    thisP->lookA.pos.z = lbl_1_rodata_AC;
    thisP->lookA.target.x = lbl_1_rodata_A8;
    thisP->lookA.target.y = lbl_1_rodata_B0;
    thisP->lookA.target.z = lbl_1_rodata_A8;
    thisP->lookA.up.x = lbl_1_rodata_A8;
    thisP->lookA.up.y = lbl_1_rodata_AC;
    thisP->lookA.up.z = lbl_1_rodata_A8;
    thisP->lookB.pos.x = lbl_1_rodata_A8;
    thisP->lookB.pos.y = lbl_1_rodata_A8;
    thisP->lookB.pos.z = lbl_1_rodata_AC;
    thisP->lookB.target.x = lbl_1_rodata_A8;
    thisP->lookB.target.y = lbl_1_rodata_B0;
    thisP->lookB.target.z = lbl_1_rodata_A8;
    thisP->lookB.up.x = lbl_1_rodata_A8;
    thisP->lookB.up.y = lbl_1_rodata_AC;
    thisP->lookB.up.z = lbl_1_rodata_A8;
    fn_1_12AF0(&vp, 1);
    fn_1_11A74(&thisP->lookA, &vp, (M741VEC *)&listA);
    fn_1_12AF0(&vp, 2);
    fn_1_11A74(&thisP->lookB, &vp, (M741VEC *)&listB);
    cur = thisP->tw1.cur;
    if (cur > lbl_1_rodata_100) {
        poseB = *(M741POSE *)lbl_1_rodata_D0;
        t = fn_1_16B0(&thisP->tw1);
        t2 = t * t;
        t3 = t2 * t;
        s0 = lbl_1_rodata_B4 * t2 - lbl_1_rodata_B8 * t3;
        s1 = s0;
        s = s1;
        fn_1_13B9C(&thisP->lookA, &poseA);
        fn_1_13C00(&thisP->lookA, &poseA, &poseB, s);
        fn_1_13B9C(&thisP->lookB, &poseA);
        fn_1_13C00(&thisP->lookB, &poseA, &poseB, s);
    }
    M741IntVecDtor(&listB);
    M741IntVecDtor(&listA);
}

M741INTVEC *fn_1_21D8(M741INTVEC *thisP, s16 del)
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

M741INTVEC *fn_1_226C(M741INTVEC *thisP, s16 del)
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

/* Camera object reset: both looks back to the default pose, state handler back to the idle delegate. */
void fn_1_22F8(void)
{
    M741CAMOBJ *a = lbl_1_bss_6C;
    M741CAMOBJ *b = a;
    M741CAMOBJ *c = b;
    M741DELEGATE tmp;

    fn_1_13AFC(&c->lookA, (M741POSE *)lbl_1_rodata_108);
    fn_1_13AFC(&c->lookB, (M741POSE *)lbl_1_rodata_108);
    tmp = *(M741DELEGATE *)lbl_1_data_7C;
    *(M741DELEGATE *)&c->v10 = tmp;
}

/* Rider released: clears the camera singleton in its base destructor path (twin m784dll:fn_1_1EE4). */
void *fn_1_2398(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_6C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

M741INTVEC *fn_1_23F4(M741INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Empty delegate target (camera object idle state, data_7C). */
void fn_1_2478(void)
{
}

/* Rider ctor: char object for the player slot, hop animation keys, focus node and the landing tween. */
M741RIDER *fn_1_247C(M741RIDER *thisP, s32 slot, s32 camBit, s32 side)
{
    s32 ang;
    f64 vx;
    f32 w;
    f32 k;
    M741TWEEN t;

    fn_1_23068((M741CHAROBJ *)thisP, *(s32 volatile *)&slot, 2);
    fn_1_1B060(&thisP->obj, 2);
    thisP->vtbl80 = lbl_1_data_D4;
    thisP->obj.vtbl = (void **)(lbl_1_data_D4 + 8);
    thisP->side = (u8)side;
    fn_1_13E80(&thisP->focus, 0);
    fn_1_1638(&thisP->tw, lbl_1_rodata_16C, 0);
    fn_1_14B00(&thisP->ch, lbl_1_rodata_140, 11);
    fn_1_200D0((M741MODEL *)&thisP->ch);
    fn_1_1FA44((M741MODEL *)&thisP->ch, 1 << camBit);
    thisP->state = 0;
    if ((u8)side != 0) {
        ang = 90;
    } else {
        ang = -90;
    }
    thisP->yawGoal = thisP->yaw = (f32)ang;
    thisP->vel.x = lbl_1_rodata_16C;
    thisP->vel.y = lbl_1_rodata_16C;
    thisP->vel.z = lbl_1_rodata_16C;
    if ((u8)side != 0) {
        vx = lbl_1_rodata_170;
    } else {
        vx = lbl_1_rodata_178;
    }
    thisP->vel.x = vx;
    w = lbl_1_rodata_180;
    thisP->focus.w = w;
    fn_1_14354(&thisP->focus);
    fn_1_14390(&thisP->focus);
    fn_1_14344(&thisP->focus, camBit);
    k = lbl_1_rodata_184;
    fn_1_1638(&t, k, 0);
    thisP->tw.limit = t.limit;
    thisP->tw.count = t.count;
    thisP->tw.cur = t.cur;
    thisP->tw.from = t.from;
    thisP->tw.to = t.to;
    return thisP;
}

/* Rider update: jump state machine (walk in from the side, hop onto the cloud, land), then ballistic motion and yaw. */
static inline f64 M741Abs(f64 x) { return (f64)fabs(x); } // MATCH HACK
static inline f64 M741DtSq(void) { return lbl_1_rodata_190 * lbl_1_rodata_190; }

void fn_1_26AC(M741RIDER *thisP)
{
    f32 d;
    f32 d2;
    s32 off;
    Vec v;

    switch (thisP->state) {
        case 0:
            if (thisP->side != 0) {
                off = -700;
            } else {
                off = 700;
            }
            thisP->focus.pos.x = thisP->goal.x + (f32)off;
            thisP->focus.pos.y = lbl_1_rodata_16C;
            thisP->focus.pos.z = thisP->goal.z;
            fn_1_14BB8(&thisP->ch, 0xB00002, 0x40000001);
            thisP->state++;
            break;
        case 1:
            d = thisP->focus.pos.x - thisP->goal.x;
            if (M741Abs(d) > lbl_1_rodata_198) {
                break;
            }
            fn_1_14C88(&thisP->ch, 0xB00003, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0);
            thisP->vel.y = lbl_1_rodata_1A4;
            thisP->state++;
            break;
        case 2:
            if (thisP->vel.y > lbl_1_rodata_16C) {
                break;
            }
            d2 = thisP->focus.pos.y - thisP->goal.y;
            if (M741Abs(d2) > lbl_1_rodata_1A8) {
                break;
            }
            fn_1_14C88(&thisP->ch, 0xB00004, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0);
            thisP->state++;
            break;
        case 3:
            if (thisP->focus.pos.y > thisP->goal.y) {
                break;
            }
            thisP->state++;
        case 4:
            thisP->focus.pos.x = thisP->goal.x;
            thisP->focus.pos.y = thisP->goal.y;
            if (fn_1_2097C((M741MODEL *)&thisP->ch) != 0) {
                fn_1_14C88(&thisP->ch, 0xB00001, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0x40000001);
                fn_1_1638(&thisP->tw, lbl_1_rodata_16C, (s32)fn_1_E0(lbl_1_rodata_1B0));
                thisP->yawGoal = lbl_1_rodata_16C;
                thisP->state = -1;
            }
            break;
    }
    if (thisP->state >= 0) {
        v = thisP->vel;
        thisP->vel.y = thisP->vel.y - lbl_1_rodata_1B8 * M741DtSq();
        PSVECAdd(&thisP->vel, &v, &v);
        PSVECScale(&v, &v, lbl_1_rodata_1C0);
        PSVECAdd(&v, &thisP->focus.pos, &thisP->focus.pos);
        if (thisP->focus.pos.y <= lbl_1_rodata_16C) {
            thisP->focus.pos.y = lbl_1_rodata_16C;
            thisP->vel.y = lbl_1_rodata_16C;
            v.y = lbl_1_rodata_16C;
        }
        fn_1_2AE8(thisP, &thisP->focus.pos);
    } else {
        fn_1_140F8(&thisP->focus.pos, &thisP->goal);
        fn_1_2AE8(thisP, &thisP->goal);
    }
    thisP->yaw += fn_1_1EF50(thisP->yawGoal, thisP->yaw, lbl_1_rodata_1C4);
    fn_1_1F8B8((M741MODEL *)&thisP->ch, thisP->yaw);
}

/* Puts the rider model at v, raised by the landing tween value. */
void fn_1_2AE8(M741RIDER *thisP, Vec *v)
{
    Vec p;
    f32 h;

    p = *v;
    h = fn_1_16B0(&thisP->tw);
    p.z += h;
    fn_1_1F798((M741MODEL *)&thisP->ch, &p);
}

void fn_1_2B68(M741MODEL *m, f32 f)
{
    f32 k = lbl_1_rodata_1C8;

    fn_1_2052C(*(M741MODEL *volatile *)&m, k * *(f32 volatile *)&f);
}

#pragma cplusplus on
/* Rider view for the virtual deleting destructor (vptr at +0x80, slot at vtable +0x1C). */
class M741RiderV {
public:
    u8 data[0x80];
    virtual void v08();
    virtual void v0C();
    virtual void v10();
    virtual void v14();
    virtual void v18();
    virtual M741RiderV *Dtor(s32 del);
};

extern "C" M741VIEW *fn_1_2BB8(M741VIEW *self, s32 a, s32 b, s32 flag)
{
    M741RIDER *pA;
    M741RIDER *pB;
    M741RIDER *oldA;
    M741RIDER *oldB;
    M741RIDER *rA;
    M741RIDER *rB;
    M741RIDER *newA;
    M741RIDER *newB;
    M741RIDER *retA;
    M741RIDER *retB;
    M741CHAROBJ *c0;
    M741CHAROBJ *c1;
    s16 hk;
    M741TWEEN tEnd;
    u8 tmpA;
    u8 tmpB;
    s16 mdl;
    f32 wFa;
    f32 wFb;
    f64 faY;
    f64 faZ;
    f64 goalY;
    f64 goalZ;
    f32 wA;
    f32 wB;
    f32 kA;
    f32 kB;
    f32 w;

    fn_1_1B060(&self->base, 1);
    self->base.vtbl = (void **)lbl_1_data_C4;
    self->camIdx = flag;
    self->cnt[0] = 0;
    self->cnt[1] = 0;
    fn_1_20D6C(&self->body, 0x770004);
    fn_1_1F1CC(&self->m64, 0x770017);
    fn_1_1F1CC(&self->m66, 0x770018);
    fn_1_1F1CC(&self->m68, 0x770007);
    self->chars[0] = 0;
    self->chars[1] = 0;
    fn_1_23128((M741CHAROBJ *)&self->players[0], *(s32 volatile *)&a);
    fn_1_23128((M741CHAROBJ *)&self->players[1], *(s32 volatile *)&b);
    fn_1_1638(&self->tw7C, lbl_1_rodata_16C, 0);
    __construct_array(self->twSide, fn_1_590C, 0, sizeof(M741TWEEN), 2);
    fn_1_1638(&self->tw, lbl_1_rodata_16C, 0);
    self->emitter = 0;
    fn_1_20D6C(&self->model, 0x770010);
    fn_1_63F4((M741STATE63 *)&self->dq0, &tmpA);
    fn_1_63F4((M741STATE63 *)&self->dq1, &tmpB);
    fn_1_13E80(&self->fa, 0);
    fn_1_13E80(&self->fb, 0);
    self->p154 = 0;
    /* new rider (side 1) */
    rA = (M741RIDER *)OpNew(sizeof(M741RIDER));
    if (rA != 0) {
        M741TWEEN tA;

        pA = rA;
        fn_1_23068((M741CHAROBJ *)pA, *(s32 volatile *)&a, 2);
        fn_1_1B060(&pA->obj, 2);
        pA->vtbl80 = lbl_1_data_D4;
        pA->obj.vtbl = (void **)(lbl_1_data_D4 + 8);
        pA->side = 1;
        fn_1_13E80(&pA->focus, 0);
        fn_1_1638(&pA->tw, lbl_1_rodata_16C, 0);
        fn_1_14B00(&pA->ch, lbl_1_rodata_140, 11);
        fn_1_200D0((M741MODEL *)&pA->ch);
        fn_1_1FA44((M741MODEL *)&pA->ch, 1 << flag);
        pA->state = 0;
        pA->yawGoal = pA->yaw = lbl_1_rodata_1CC;
        pA->vel.x = lbl_1_rodata_16C;
        pA->vel.y = lbl_1_rodata_16C;
        pA->vel.z = lbl_1_rodata_16C;
        pA->vel.x = lbl_1_rodata_1D0;
        wA = lbl_1_rodata_180;
        pA->focus.w = wA;
        fn_1_14354(&pA->focus);
        fn_1_14390(&pA->focus);
        fn_1_14344(&pA->focus, flag);
        kA = lbl_1_rodata_184;
        fn_1_1638(&tA, kA, 0);
        pA->tw.limit = tA.limit;
        pA->tw.count = tA.count;
        pA->tw.cur = tA.cur;
        pA->tw.from = tA.from;
        pA->tw.to = tA.to;
        retA = pA;
        rA = retA;
    }
    /* chars[0] = rA (owning pointer assignment) */
    newA = rA;
    if (self->chars[0] != (M741CHAROBJ *)newA) {
        oldA = (M741RIDER *)self->chars[0];
        if (oldA != 0) {
            oldA = (M741RIDER *)((M741RiderV *)oldA)->Dtor(1);
        }
        self->chars[0] = (M741CHAROBJ *)newA;
    }
    rB = (M741RIDER *)OpNew(sizeof(M741RIDER));
    if (rB != 0) {
        M741TWEEN tB;

        pB = rB;
        fn_1_23068((M741CHAROBJ *)pB, *(s32 volatile *)&b, 2);
        fn_1_1B060(&pB->obj, 2);
        pB->vtbl80 = lbl_1_data_D4;
        pB->obj.vtbl = (void **)(lbl_1_data_D4 + 8);
        pB->side = 0;
        fn_1_13E80(&pB->focus, 0);
        fn_1_1638(&pB->tw, lbl_1_rodata_16C, 0);
        fn_1_14B00(&pB->ch, lbl_1_rodata_140, 11);
        fn_1_200D0((M741MODEL *)&pB->ch);
        fn_1_1FA44((M741MODEL *)&pB->ch, 1 << flag);
        pB->state = 0;
        pB->yawGoal = pB->yaw = lbl_1_rodata_1D4;
        pB->vel.x = lbl_1_rodata_16C;
        pB->vel.y = lbl_1_rodata_16C;
        pB->vel.z = lbl_1_rodata_16C;
        pB->vel.x = lbl_1_rodata_1D8;
        wB = lbl_1_rodata_180;
        pB->focus.w = wB;
        fn_1_14354(&pB->focus);
        fn_1_14390(&pB->focus);
        fn_1_14344(&pB->focus, flag);
        kB = lbl_1_rodata_184;
        fn_1_1638(&tB, kB, 0);
        pB->tw.limit = tB.limit;
        pB->tw.count = tB.count;
        pB->tw.cur = tB.cur;
        pB->tw.from = tB.from;
        pB->tw.to = tB.to;
        retB = pB;
        rB = retB;
    }
    newB = rB;
    if (self->chars[1] != (M741CHAROBJ *)newB) {
        oldB = (M741RIDER *)self->chars[1];
        if (oldB != 0) {
            oldB = (M741RIDER *)((M741RiderV *)oldB)->Dtor(1);
        }
        self->chars[1] = (M741CHAROBJ *)newB;
    }
    c0 = self->chars[0];
    fn_1_14D78(&c0->ch, 0xAA003D, 1);
    c1 = self->chars[1];
    fn_1_14D78(&c1->ch, 0xAA003D, 1);
    fn_1_202F4(&self->body.m, lbl_1_data_98);
    hk = (s16)self->m68.model; // MATCH HACK
    fn_1_20BF0(&self->body.m, lbl_1_data_98, hk);
    fn_1_1F678(&self->m68, 0x40000002);
    fn_1_200D0((M741MODEL *)&self->m68);
    fn_1_20F88(&self->model, 0x770011);
    fn_1_20F88(&self->model, 0x770012);
    fn_1_20F88(&self->model, 0x770013);
    fn_1_20F88(&self->model, 0x770014);
    fn_1_20F88(&self->model, 0x770015);
    fn_1_20F88(&self->model, 0x770016);
    fn_1_20F88(&self->body, 0x770005);
    fn_1_20F88(&self->body, 0x770006);
    fn_1_210E8(&self->body, 0x770005, 0);
    mdl = (s16)self->body.m.model; // MATCH HACK
    Hu3DMotionStartEndSet(mdl, lbl_1_rodata_16C, lbl_1_rodata_16C);
    self->f90 = 1;
    fn_1_1FA44(&self->body.m, 1 << flag);
    fn_1_1FA44(&self->model.m, 1 << flag);
    fn_1_1FA44(&self->m64, 1 << flag);
    fn_1_1FA44(&self->m66, 1 << flag);
    fn_1_200D0((M741MODEL *)&self->body);
    fn_1_200D0((M741MODEL *)&self->model);
    fn_1_14344(&self->fa, flag);
    fn_1_14344(&self->fb, flag);
    wFa = lbl_1_rodata_1DC;
    self->fa.w = wFa;
    w = self->fa.w;
    wFb = w;
    self->fb.w = wFb;
    fn_1_1437C(&self->fb);
    fn_1_1FA0C(&self->body.m, 3);
    fn_1_1FA0C(&self->model.m, 2);
    fn_1_1F6B0(&self->model.m, 0x40000001);
    fn_1_1F678(&self->model.m, 0x40000002);
    fn_1_2052C(&self->model.m, lbl_1_rodata_1A0);
    self->f28 = lbl_1_rodata_16C;
    self->f34 = lbl_1_rodata_16C;
    self->score = lbl_1_rodata_16C;
    self->timeUp = 0;
    self->pad10 = 0;
    self->f38 = 1;
    self->f44 = lbl_1_rodata_1E0;
    faZ = lbl_1_rodata_1E8;
    faY = lbl_1_rodata_1F0;
    self->fa.pos.x = lbl_1_rodata_16C;
    self->fa.pos.y = faY;
    self->fa.pos.z = faZ;
    goalZ = lbl_1_rodata_1E8;
    goalY = lbl_1_rodata_1F0;
    self->goal.x = lbl_1_rodata_16C;
    self->goal.y = goalY;
    self->goal.z = goalZ;
    self->f30 = lbl_1_rodata_16C;
    self->done = 0;
    self->pad3D = 0;
    self->state = 0;
    self->stage = 0;
    self->f48 = lbl_1_rodata_16C;
    fn_1_1638(&tEnd, lbl_1_rodata_16C, 0);
    self->tw.limit = tEnd.limit;
    self->tw.count = tEnd.count;
    self->tw.cur = tEnd.cur;
    self->tw.from = tEnd.from;
    self->tw.to = tEnd.to;
    return self;
}
#pragma cplusplus reset

M741RIDER *fn_1_34BC(M741RIDER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl80 = lbl_1_data_D4;
        thisP->obj.vtbl = (void **)(lbl_1_data_D4 + 8);
        fn_1_14114(&thisP->focus, -1);
        fn_1_1B13C(&thisP->obj, 0);
        fn_1_230D0((M741CHAROBJ *)thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


/* Side (cloud) destructor: deque storage, focus nodes, the two riders, models and the emitter. */
#pragma cplusplus on
M741VIEW *fn_1_3548(M741VIEW *self, s16 del)
{
    if (self != 0) {
        M741EMITTER *e;
        M741RIDER *r1;
        M741RIDER *r0;
        void **mp1;
        void **mp0;

        self->base.vtbl = (void **)lbl_1_data_C4;
        if (&self->p154 != 0) {
            OpDelete(self->p154);
        }
        fn_1_14114(&self->fb, -1);
        fn_1_14114(&self->fa, -1);
        if (&self->dq1 != 0) {
            fn_1_5BB0(&self->dq1);
            if (&self->dq1.map != 0) {
                if (&self->dq1.map != 0) {
                    if (self->dq1.map.data != 0) {
                        mp1 = self->dq1.map.data;
                        OpDelete(mp1);
                    }
                }
            }
        }
        if (&self->dq0 != 0) {
            fn_1_5BB0(&self->dq0);
            if (&self->dq0.map != 0) {
                if (&self->dq0.map != 0) {
                    if (self->dq0.map.data != 0) {
                        mp0 = self->dq0.map.data;
                        OpDelete(mp0);
                    }
                }
            }
        }
        fn_1_20EFC(&self->model, -1);
        if (&self->emitter != 0) {
            e = self->emitter;
            if (e != 0) {
                fn_1_22E04(&e->part, -1);
                OpDelete(e);
            }
        }
        if (&self->chars[1] != 0) {
            r1 = (M741RIDER *)self->chars[1];
            if (r1 != 0) {
                r1 = (M741RIDER *)((M741RiderV *)r1)->Dtor(1);
            }
        }
        if (&self->chars[0] != 0) {
            r0 = (M741RIDER *)self->chars[0];
            if (r0 != 0) {
                r0 = (M741RIDER *)((M741RiderV *)r0)->Dtor(1);
            }
        }
        if (&self->m68 != 0) {
            if (&self->m68 != 0) {
                fn_1_1F630(&self->m68, -1);
            }
        }
        if (&self->m66 != 0) {
            if (&self->m66 != 0) {
                fn_1_1F630(&self->m66, -1);
            }
        }
        if (&self->m64 != 0) {
            if (&self->m64 != 0) {
                fn_1_1F630(&self->m64, -1);
            }
        }
        fn_1_20EFC(&self->body, -1);
        fn_1_1B13C(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

/* Side loses/draws: sound, a puff emitter above the cloud and the sad motions. */
void fn_1_3780(M741VIEW *thisP)
{
    M741EMITTER *em;
    M741EMITTER *old;
    M741EMITTER *new_;
    M741EMITTER *e1;
    M741EMITTER *e2;
    Vec dir;
    s16 id;
    s16 id2;
    f32 t0;
    M741CHAROBJ *c0;
    M741CHAROBJ *c1;

    thisP->state = 2;
    thisP->done = 1;
    fn_1_BA88(0x63F);
    em = OpNew(sizeof(M741EMITTER));
    if (em != 0) {
        em = fn_1_98C8(em, fn_1_F8F4(0x770019), thisP->camIdx);
    }
    new_ = em;
    if (thisP->emitter != new_) {
        old = thisP->emitter;
        if (old != 0) {
            fn_1_22E04(&old->part, -1);
            OpDelete(old);
        }
        thisP->emitter = new_;
    }
    e1 = thisP->emitter;
    fn_1_A2A4(e1, lbl_1_rodata_1E0);
    dir = lbl_1_rodata_1F8;
    e2 = thisP->emitter;
    fn_1_A24C(e2, &dir);
    id = (s16)(s32)thisP->model.m.model;
    Hu3DMotionStartEndSet(id, lbl_1_rodata_16C, fn_1_2064C(&thisP->model.m));
    t0 = fn_1_17FC(lbl_1_rodata_204);
    fn_1_211DC(&thisP->model, 0x770011, fn_1_17FC(lbl_1_rodata_204), t0, 0);
    id2 = (s16)(s32)thisP->model.m.model;
    Hu3DMotionShiftStartEndSet(id2, lbl_1_rodata_16C, lbl_1_rodata_208);
    c0 = thisP->chars[0];
    fn_1_14C88(&c0->ch, 0xAA003D, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0x40000001);
    c1 = thisP->chars[1];
    fn_1_14C88(&c1->ch, 0xAA003D, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0x40000001);
    fn_1_1638(&thisP->tw, lbl_1_rodata_16C, (s32)fn_1_17FC(lbl_1_rodata_20C));
}

/* Side wins: both of its players are added to the winner list; otherwise only the done flag is set. */
void fn_1_39AC(M741VIEW *thisP, u8 winner)
{
    if (*(u8 volatile *)&winner != 0) {
        s32 p0 = thisP->players[0];

        GameShell_WinnerAdd(p0);
        {
            s32 p1 = thisP->players[1];

            GameShell_WinnerAdd(p1);
        }
    } else {
        thisP->done = 1;
    }
}

/* Side idle/finished pose: model attrs, body motion reset, both characters placed at their side spot (one-time init). */
/* True when the side's character (which = 0: players[1], 1: players[0]) is a human. */
s32 fn_1_55B8(M741VIEW *v, s32 which)
{
    switch (which) {
    case 0:
        return !(u8)fn_1_231D0(&v->players[1]);
    case 1:
        return !(u8)fn_1_231D0(&v->players[0]);
    }
    return 0;
}

/* View update (vtable +0xC): runs the intro sequence on its own clock (bss_28), then feeds the idle-event timers and
 * ends with the two child updates. stage: 0 chars pose, 1 start tweens, 2 start cloud model, 3 spawn dust, 4 start motion. */
/* View char accessor. */
static inline M741CHAROBJ *M741ViewChar(M741VIEW *v, s32 i)
{
    return v->chars[i];
}
/* View emitter accessor and the emitter's gravity setter. */
static inline M741EMITTER *M741ViewEmitter(M741VIEW *v)
{
    return v->emitter;
}
static inline void M741EmitterGravitySet(M741EMITTER *e, f32 g)
{
    e->gravity = g;
}
#pragma cplusplus on
/* C++ view of a char object: 4 bytes of header, then the M741CHAR base whose first field is the model id wrapper.
 * Passing the object where the base is expected is the null-checked +4 pointer conversion the target shows. */
struct M741CharObjHead {
    u32 head;
};
struct M741ModelIdV {
    operator s16() const { return id; }
    s16 id;
};
struct M741CharBaseV {
    M741ModelIdV model;
};
struct M741CharObjV : M741CharObjHead, M741CharBaseV {
};
static inline s16 M741CharModelGet(M741CharBaseV *c)
{
    return c->model;
}
extern "C" void fn_1_3A18(M741VIEW *self)
{
    M741FX *fx;
    Vec pos;

    if (self->state == 0) {
        switch (self->stage) {
        case 0:
            if (!(lbl_1_bss_28 < lbl_1_rodata_21C)) {
                fn_1_14C88(&M741ViewChar(self, 0)->ch, 0xAA004C, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0);
                fn_1_14C88(&M741ViewChar(self, 1)->ch, 0xAA004C, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0);
                Hu3DMotionShiftStartEndSet(M741CharModelGet((M741CharObjV *)M741ViewChar(self, 0)), lbl_1_rodata_16C, lbl_1_rodata_16C);
                Hu3DMotionShiftStartEndSet(M741CharModelGet((M741CharObjV *)M741ViewChar(self, 1)), lbl_1_rodata_16C, lbl_1_rodata_16C);
                self->stage++;
            }
            break;
        case 1:
            if (!(lbl_1_bss_28 < lbl_1_rodata_20C)) {
                fn_1_167C(&self->twSide[0], lbl_1_rodata_16C, lbl_1_rodata_220, (s32)fn_1_17FC(lbl_1_rodata_224));
                fn_1_167C(&self->twSide[1], lbl_1_rodata_16C, lbl_1_rodata_220, (s32)fn_1_17FC(lbl_1_rodata_224));
                self->stage++;
            }
            break;
        case 2:
            if (!(lbl_1_bss_28 < lbl_1_rodata_228)) {
                fn_1_1F6B0(&self->model.m, 0x40000002);
                fn_1_1638(&self->tw, lbl_1_rodata_1E0, (s32)fn_1_17FC(lbl_1_rodata_1E0));
                self->stage++;
                self->state = 1;
            }
            break;
        }
    }
    switch (self->stage) {
    case 3:
        if (lbl_1_bss_28 < lbl_1_rodata_22C) {
            break;
        }
        self->f34 = lbl_1_rodata_230;
        pos = *(Vec *)lbl_1_rodata_210;
        pos.z = lbl_1_rodata_234;
        fx = (M741FX *)OpNew(sizeof(M741FX));
        if (fx != 0) {
            fx = fn_1_A2AC(fx, fn_1_F8F4(0x770019), &pos, self->camIdx);
        }
        self->stage++;
    case 4:
        if (!(lbl_1_bss_28 < lbl_1_rodata_238)) {
            fn_1_211DC(&self->body, 0x770006, (f32)fn_1_E0(lbl_1_rodata_1B0), lbl_1_rodata_16C, 0x40000001);
            self->stage++;
        }
        break;
    }
    if (fn_1_1E22C() == 2) {
        if ((u8)fn_1_231D0(&self->players[0])) {
            fn_1_535C(self, 0, fn_1_231FC(&self->players[0]));
        } else {
            fn_1_523C(self, 0, (fn_1_23670(&self->players[0]) & 0x100) != 0);
        }
        if ((u8)fn_1_231D0(&self->players[1])) {
            fn_1_535C(self, 1, fn_1_231FC(&self->players[1]));
        } else {
            fn_1_523C(self, 1, (fn_1_23670(&self->players[1]) & 0x100) != 0);
        }
    } else {
        fn_1_5E60(&self->dq0);
        fn_1_5E60(&self->dq1);
        self->f48 = lbl_1_rodata_16C;
    }
    if (fn_1_1E22C() == 4 && self->pad3D == 0) {
        self->pad3D = 1;
        if (self->done == 0) {
            fn_1_14C88(&M741ViewChar(self, 0)->ch, 0xB00006, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0);
            fn_1_14C88(&M741ViewChar(self, 1)->ch, 0xB00006, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0);
        } else {
            fn_1_14C88(&M741ViewChar(self, 0)->ch, 0xAA0031, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0);
            fn_1_14C88(&M741ViewChar(self, 1)->ch, 0xAA0031, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0);
        }
    }
    fn_1_41BC(self);
    fn_1_4968(self);
}
#pragma cplusplus reset

/* ++ of a deque iterator: steps to the next block when the current one is used up. */
static void M741DequeInc(M741DEQUEIT *it)
{
    u32 n;

    it->idx++;
    it->cur++;
    if (it->cur == it->last) {
        n = it->last - (void **)*it->node.ptr;
        CDequeInc(&it->node);
        it->cur = (void **)*it->node.ptr;
        it->last = it->cur + n;
    }
}

/* Number of entries at the front of the clock history (newest first) that are no older than `window`. */
#pragma cplusplus on
extern "C" s32 fn_1_3FCC(M741DEQUE *d, f32 window)
{
    M741DqIt it = M741DqBegin(d);
    M741DqIt end = M741DqEnd(d);
    s32 n = 0;

    while (it != end) {
        if (lbl_1_bss_28 - *it > window) {
            break;
        }
        n++;
        ++it;
    }
    return n;
}
#pragma cplusplus reset

/* Fraction of the current motion that has played. */
f32 fn_1_416C(M741MODEL *m)
{
    f32 total = fn_1_20738(m);

    return fn_1_2064C(m) / total;
}

/* Cloud side physics (called from the view update). state 2: the cloud falls under gravity and, once it lands, the
 * landing effects start (dust, sound, rumble) and state becomes 3. States 0/1: the side's height is pushed up by the
 * number of recent button presses (idle-history deques of both sides) and smoothed. */
void fn_1_41BC(M741VIEW *thisP)
{
    f32 sum;
    f32 fa;
    f32 fb;
    f32 gain;
    f32 grav;
    f32 dur;
    f64 g;
    M741FX *fx;
    M741TWEEN tw;
    Vec pos;

    if (thisP->state < 3) {
        if (thisP->state == 2) {
            g = lbl_1_rodata_190 * lbl_1_rodata_190;
            thisP->f30 = thisP->f30 - g * lbl_1_rodata_248;
            thisP->f28 = thisP->f28 + thisP->f30;
            if (thisP->f28 < lbl_1_rodata_250) {
                fn_1_210E8(&thisP->body, 0x770005, 0x40000001);
                fn_1_1F6B0(&thisP->body.m, 0x40000001);
                thisP->f90 = 0;
                dur = lbl_1_rodata_1C8 + lbl_1_rodata_254 * ((lbl_1_rodata_250 - thisP->f28) / lbl_1_rodata_250);
                fn_1_1638(&tw, dur, 0);
                thisP->tw7C.limit = tw.limit;
                thisP->tw7C.count = tw.count;
                thisP->tw7C.cur = tw.cur;
                thisP->tw7C.from = tw.from;
                thisP->tw7C.to = tw.to;
            }
            if (thisP->f28 < lbl_1_rodata_16C) {
                thisP->f28 = lbl_1_rodata_16C;
                thisP->state = 3;
                grav = lbl_1_rodata_258;
                M741EmitterGravitySet(M741ViewEmitter(thisP), grav);
                pos = *(Vec *)lbl_1_rodata_23C;
                pos.y = thisP->f28;
                pos.z = lbl_1_rodata_234;
                fn_1_14C88(&M741ViewChar(thisP, 0)->ch, 0xB00015, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0x40000001);
                fn_1_14C88(&M741ViewChar(thisP, 1)->ch, 0xB00015, lbl_1_rodata_1A0, lbl_1_rodata_16C, 0x40000001);
                fn_1_23218(&thisP->players[0], 2, 0x18);
                fn_1_23218(&thisP->players[1], 2, 0x18);
                fn_1_BA88(thisP->camIdx == 0 ? 0x63D : 0x63E);
                fx = OpNew(sizeof(M741FX));
                if (fx != 0) {
                    fx = fn_1_A2AC(fx, fn_1_F8F4(0x770019), &pos, thisP->camIdx);
                }
            }
            return;
        } else {
            fa = (f32)fn_1_3FCC(&thisP->dq0, 2.5f) / lbl_1_rodata_25C;
            fb = (f32)fn_1_3FCC(&thisP->dq1, 2.5f) / lbl_1_rodata_25C;
            if (fa >= lbl_1_rodata_1E0) {
                fa = lbl_1_rodata_16C;
            }
            if (fb >= lbl_1_rodata_1E0) {
                fb = lbl_1_rodata_16C;
            }
            sum = (fa + fb) / 2.0;
            sum = sum * lbl_1_rodata_260;
            if (sum > lbl_1_rodata_1E0) {
                sum = lbl_1_rodata_1E0;
            }
            thisP->f48 = sum;
            gain = lbl_1_rodata_264;
            thisP->f34 = thisP->f34 + gain * sum;
            thisP->f28 = fn_1_A6BC(thisP->f28, thisP->f34, lbl_1_rodata_268, lbl_1_rodata_26C, lbl_1_rodata_270);
            if (thisP->timeUp == 0) {
                thisP->score = thisP->f28;
            }
        }
    }
}

/* Current value of a tween. */
static f32 M741TweenCur(M741TWEEN *t)
{
    return t->cur;
}

/* Bob amplitude of the side models. */
static inline f32 M741SideBobAmp(void)
{
    return 30.000002f;
}

/* Bob amplitude of the cloud while it falls. */
static inline f64 M741CloudBobAmp(void)
{
    return 20.0;
}

/* Per-frame pose of one cloud side: bobs the three models around the cloud position (`base`), places the riders on their
 * hand nodes, follows with the view focus and moves the dust emitter. In state 1 (cloud falling) it also plays the landing
 * and the fall-speed/wobble motion; the second half drives the riders' bob motions from the side tweens. */
void fn_1_4968(M741VIEW *thisP)
{
    Vec base = *(Vec *)lbl_1_rodata_274;
    Vec mdl;
    Vec hand;
    Vec dust;
    M741CHAROBJ *c0b;
    M741CHAROBJ *c1b;
    s32 snd;
    s16 m1;
    M741CHAROBJ *c0;
    M741CHAROBJ *c1;
    M741EMITTER *em;
    M741EMITTER *em2;
    s16 m2;
    s16 m3;
    s16 m4;
    f32 frac;
    f32 lv;
    f32 w;
    f32 rate;
    f32 len3;
    f32 amp;
    f32 len4;
    f32 amp2;
    f32 cst;
    f32 sc;
    f32 len;
    f32 len2;

    base.y = thisP->f28;
    base.z = lbl_1_rodata_234;
    if (thisP->state == 1) {
        frac = lbl_1_bss_28 * lbl_1_rodata_1C0;
        frac = frac - floor(frac);
        base.y = base.y + sin(lbl_1_rodata_280 * (lbl_1_rodata_288 * frac)) * M741CloudBobAmp();
    }
    if (base.y < lbl_1_rodata_16C) {
        base.y = lbl_1_rodata_16C;
    }
    if (thisP->f90 == 0) {
        lv = fn_1_16B0(&thisP->tw7C);
        fn_1_2052C(&thisP->body.m, lv);
        m1 = (s16)(s32)thisP->body.m.model;
        Hu3DMotionStartEndSet(m1, lv, lv);
    }
    sc = fn_1_16B0(&thisP->tw);
    cst = lbl_1_rodata_1C8;
    fn_1_2052C(&thisP->m68, cst * sc);
    fn_1_1F798(&thisP->body.m, &base);
    fn_1_1F798(&thisP->model.m, &base);
    mdl = base;
    mdl.y = base.y - sin(M741TweenCur(&thisP->twSide[0])) * M741SideBobAmp();
    fn_1_1F798(&thisP->m64, &mdl);
    mdl.y = base.y - sin(M741TweenCur(&thisP->twSide[1])) * M741SideBobAmp();
    fn_1_1F798(&thisP->m66, &mdl);
    if (thisP->state < 4) {
        fn_1_204DC(&thisP->body.m, lbl_1_data_A0, &hand);
        c0 = thisP->chars[0];
        c0b = c0;
        c0b->pos.x = hand.x;
        c0b->pos.y = hand.y;
        c0b->pos.z = hand.z;
        fn_1_204DC(&thisP->body.m, (char *)lbl_1_data_A5, &hand);
        c1 = thisP->chars[1];
        c1b = c1;
        c1b->pos.x = hand.x;
        c1b->pos.y = hand.y;
        c1b->pos.z = hand.z;
    }
    fn_1_50DC(thisP, &base);
    em = thisP->emitter;
    if (em != 0) {
        dust = base;
        dust.y = dust.y + lbl_1_rodata_250;
        em2 = thisP->emitter;
        fn_1_A1A4(em2, &dust);
    }
    if (thisP->state == 1) {
        if (fn_1_2097C(&thisP->model.m) != 0) {
            if (thisP->camIdx == 0) {
                snd = 0x637;
            } else {
                snd = 0x638;
            }
            fn_1_BA88(snd);
            if ((thisP->f38 = thisP->f38 - 1) <= 0) {
                fn_1_211DC(&thisP->model, 0x770011, fn_1_17FC(lbl_1_rodata_204), fn_1_17FC(lbl_1_rodata_204), 0);
                fn_1_1F6B0(&thisP->model.m, 0x40000001);
                thisP->f38 = 1;
                thisP->pad10 = 0;
                thisP->f44 = lbl_1_rodata_1E0 + lbl_1_rodata_298 * thisP->f48;
            } else {
                fn_1_211DC(&thisP->model, 0x770016, lbl_1_rodata_16C, lbl_1_rodata_16C, 0);
                thisP->f44 = thisP->f44 * lbl_1_rodata_29C;
            }
        } else if (thisP->pad10 == 0 && thisP->f48 > lbl_1_rodata_2A0) {
            if (fn_1_416C(&thisP->model.m) > lbl_1_rodata_2A8) {
                if (fn_1_416C(&thisP->model.m) < lbl_1_rodata_1C0) {
                    thisP->pad10 = 1;
                    m2 = (s16)(s32)thisP->model.m.model;
                    Hu3DMotionStartEndSet(m2, lbl_1_rodata_16C, fn_1_2064C(&thisP->model.m));
                    rate = fn_1_17FC(lbl_1_rodata_204);
                    thisP->f44 = lbl_1_rodata_22C + lbl_1_rodata_298 * thisP->f48;
                    thisP->f38 = thisP->f38 + 2;
                    fn_1_211DC(&thisP->model, 0x770016, rate, lbl_1_rodata_16C, 0);
                }
            }
        }
        m3 = (s16)(s32)thisP->model.m.model;
        Hu3DData[m3].motWork.speed = thisP->f44;
        m4 = (s16)(s32)thisP->model.m.model;
        Hu3DData[m4].motShiftWork.speed = thisP->f44;
        if (thisP->twSide[0].count <= thisP->twSide[0].limit) {
            fn_1_14C88(&M741ViewChar(thisP, 0)->ch, 0xAA004C, lbl_1_rodata_16C, lbl_1_rodata_16C, 0x40000002);
            len3 = fn_1_20738((M741MODEL *)&M741ViewChar(thisP, 0)->ch);
            amp = len3 * sin(fn_1_16B0(&thisP->twSide[0]));
            fn_1_14DB4(&M741ViewChar(thisP, 0)->ch, amp);
        }
        if (thisP->twSide[1].count <= thisP->twSide[1].limit) {
            fn_1_14C88(&M741ViewChar(thisP, 1)->ch, 0xAA004C, lbl_1_rodata_16C, lbl_1_rodata_16C, 0x40000002);
            len4 = fn_1_20738((M741MODEL *)&M741ViewChar(thisP, 1)->ch);
            amp2 = len4 * sin(fn_1_16B0(&thisP->twSide[1]));
            fn_1_14DB4(&M741ViewChar(thisP, 1)->ch, amp2);
        }
    }
}

/* Moves the side's focus to `target` (offset by a fixed amount). In state 4 both focus nodes snap; otherwise y is smoothed. */
void fn_1_50DC(M741VIEW *v, Vec *target)
{
    Vec t = *target;

    t.x = t.x - lbl_1_rodata_1E0;
    t.y = t.y + lbl_1_rodata_2AC;
    if (v->state == 4) {
        fn_1_140F8(&v->fa.pos, &t);
        fn_1_140F8(&v->fb.pos, &t);
    } else {
        v->fa.pos.x = t.x;
        v->fa.pos.z = t.z;
        v->fa.pos.y = fn_1_A6BC(v->fa.pos.y, t.y, lbl_1_rodata_268, lbl_1_rodata_2B0, lbl_1_rodata_2B4);
        v->goal.x = t.x;
        v->goal.y = t.y;
        v->goal.z = t.z;
        fn_1_1406C(&v->fb, &v->fa);
    }
}

/* Records the clock in a history deque, keeping at most 150 entries. */
void fn_1_51E8(M741DEQUE *d)
{
    u32 n;

    fn_1_6134(d, &lbl_1_bss_28);
    n = d->size;
    if (n > 150) {
        fn_1_5FAC(d);
    }
}

/* Restarts a side's tween once it has run out. */
static void M741TweenRestart(M741TWEEN *t)
{
    if (t->count > t->limit) {
        fn_1_167C(t, lbl_1_rodata_16C, lbl_1_rodata_220, (s32)fn_1_17FC(lbl_1_rodata_2B8));
    }
}

/* Records the current clock in the side's history (kept to 150 entries) and restarts the side's tween when it has run out. */
void fn_1_523C(M741VIEW *v, s32 which, u8 flag)
{
    u32 n0;
    u32 n1;

    if (flag != 0) {
        switch (which) {
        case 0:
            fn_1_6134(&v->dq0, &lbl_1_bss_28);
            n0 = v->dq0.size;
            if (n0 > 150) {
                fn_1_5FAC(&v->dq0);
            }
            break;
        case 1:
            fn_1_6134(&v->dq1, &lbl_1_bss_28);
            n1 = v->dq1.size;
            if (n1 > 150) {
                fn_1_5FAC(&v->dq1);
            }
            break;
        }
        M741TweenRestart(&v->twSide[which]);
    }
}

/* Counts the side's idle timer down; when it expires, records the history sample and picks the next interval
 * (random per kind) in frames. */
void fn_1_535C(M741VIEW *v, s32 which, s32 kind)
{
    s32 *cnt;
    s32 *cnt0;
    u8 fired;
    u8 fired3;
    f32 f;
    s32 next;
    u8 fired2;
    u32 n0;
    u32 n1;

    if (which == 0) {
        cnt0 = &v->cnt[0];
    } else {
        cnt0 = &v->cnt[1];
    }
    cnt = cnt0;
    fired = 0;
    if (*cnt > 0) {
        if (--*cnt == 0) {
            fired = 1;
        }
    }
    fired2 = fired;
    fired3 = fired2;
    if (fired3 != 0) {
        switch (which) {
        case 0:
            fn_1_6134(&v->dq0, &lbl_1_bss_28);
            n0 = v->dq0.size;
            if (n0 > 150) {
                fn_1_5FAC(&v->dq0);
            }
            break;
        case 1:
            fn_1_6134(&v->dq1, &lbl_1_bss_28);
            n1 = v->dq1.size;
            if (n1 > 150) {
                fn_1_5FAC(&v->dq1);
            }
            break;
        }
        M741TweenRestart(&v->twSide[which]);
    }
    if (*cnt <= 0) {
        f = lbl_1_rodata_1E0;
        switch (kind) {
        case 0:
        default:
            f = fn_1_24680(lbl_1_rodata_20C, lbl_1_rodata_270);
            break;
        case 1:
            f = fn_1_24680(lbl_1_rodata_270, lbl_1_rodata_2BC);
            break;
        case 2:
            f = fn_1_24680(lbl_1_rodata_2C0, lbl_1_rodata_1A0);
            break;
        case 3:
            f = fn_1_24680(lbl_1_rodata_2C4, lbl_1_rodata_2C8);
            break;
        }
        next = (s32)fn_1_E0(lbl_1_rodata_2D0 / f);
        *cnt = next;
    }
}

void fn_1_5634(M741VIEW *thisP)
{
    s16 id;
    M741CHAROBJ *c0;
    M741CHAROBJ *c0b;
    M741CHAROBJ *c1;
    M741CHAROBJ *c1b;
    M741CHAROBJ *c0c;
    M741CHAROBJ *c1c;

    thisP->state = 4;
    thisP->f28 = lbl_1_rodata_16C;
    fn_1_1F6B0(&thisP->model.m, 0x40000001);
    fn_1_1F678(&thisP->model.m, 0x40000002);
    fn_1_1F678(&thisP->body.m, 0x40000002);
    fn_1_210E8(&thisP->body, 0x770005, 0);
    id = (s16)(s32)thisP->body.m.model;
    Hu3DMotionStartEndSet(id, lbl_1_rodata_16C, lbl_1_rodata_16C);
    fn_1_2052C(&thisP->body.m, lbl_1_rodata_16C);
    if (lbl_1_bss_84 == 0) {
        lbl_1_data_AC[0] = lbl_1_rodata_184;
        lbl_1_data_AC[2] = lbl_1_rodata_2D8;
        lbl_1_bss_84 = 1;
    }
    if (lbl_1_bss_85 == 0) {
        lbl_1_data_B8[0] = lbl_1_rodata_2DC[0];
        lbl_1_data_B8[2] = lbl_1_rodata_2D8;
        lbl_1_bss_85 = 1;
    }
    c0 = thisP->chars[0];
    c0b = c0;
    c0b->pos.x = lbl_1_data_AC[0];
    c0b->pos.y = lbl_1_data_AC[1];
    c0b->pos.z = lbl_1_data_AC[2];
    c1 = thisP->chars[1];
    c1b = c1;
    c1b->pos.x = lbl_1_data_B8[0];
    c1b->pos.y = lbl_1_data_B8[1];
    c1b->pos.z = lbl_1_data_B8[2];
    c0c = thisP->chars[0];
    fn_1_14BB8(&c0c->ch, 0xB00000, 0);
    c1c = thisP->chars[1];
    fn_1_14BB8(&c1c->ch, 0xB00000, 0);
}

M741TIMER *fn_1_5844(M741TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        OpDelete(thisP->timer);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Holder dtor: owns an emitter (dust particle) that dies with it. */
s32 fn_1_5898(M741EMITTER **thisP, s16 del)
{
    if (thisP != 0) {
        M741EMITTER *e = *thisP;

        if (e != 0) {
            fn_1_22E04(&e->part, -1);
            OpDelete(e);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return (s32)thisP;
}

M741TWEEN *fn_1_590C(M741TWEEN *t)
{
    fn_1_1638(t, lbl_1_rodata_16C, 0);
    return t;
}

struct M741RiderV_s;

typedef struct M741RiderVt_s {
    /* 0x00 */ void *slots[7];
    /* 0x1C */ struct M741RiderV_s *(*dtor)(struct M741RiderV_s *r, s32 del);
} M741RIDERVT;

/* A rider seen through its second vtable. */
typedef struct M741RiderV_s {
    /* 0x00 */ u8 pad[0x80];
    /* 0x80 */ M741RIDERVT *vtbl80;
} M741RIDERV;

/* Holder dtor: owns a rider, destroyed through its second vtable (+0x1C). */
#pragma cplusplus on
s32 fn_1_5950(M741RIDERV **self, s16 del)
{
    if (self != 0) {
        M741RiderV *r = (M741RiderV *)*self;

        if (r != 0) {
            r = r->Dtor(1);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return (s32)self;
}
#pragma cplusplus reset

/* Deque dtor: clears, frees the map and the object. */
s32 fn_1_59CC(M741DEQUE *d, s16 del)
{
    if (d != 0) {
        fn_1_5BB0(d);
        if (&d->map != 0 && &d->map != 0 && d->map.data != 0) {
            void **mp = d->map.data;

            OpDelete(mp);
        }
        if (del > 0) {
            OpDelete(d);
        }
    }
    return (s32)d;
}

#pragma cplusplus on
/* deque iterator at element i (second instantiation, same code as fn_1_6AB0). */
extern "C" M741DqIt fn_1_5A58(M741DEQUE *d, u32 i)
{
    void **block;
    void **cur;
    M741CdqIt node = M741CdqBegin(&d->map);

    if (i < d->blockSize) {
        if (d->map.size != 0) {
            block = (void **)*node;
        } else {
            block = 0;
        }
        cur = block + i;
    } else {
        node += i / d->blockSize;
        block = (void **)*node;
        cur = block + i % d->blockSize;
    }
    return M741DqIt(node, cur, block + d->blockSize, i);
}
#pragma cplusplus reset

#pragma cplusplus on
/* deque clear: destroys the elements (trivial) and frees every block of the map except the last. */
extern "C" void fn_1_5BB0(M741DEQUE *d)
{
    if (d->map.size != 0) {
        fn_1_6C08(d, M741DqBeginB(d), M741DqEndB(d));
        M741CdqIt last = --M741CdqEndN(&d->map);
        for (M741CdqIt it = M741CdqBeginW(&d->map); it != last; ++it) {
            M741DqFree(*it);
        }
    }
}

/* cdeque dtor. */
/* deque clear: destroys the elements (trivial), frees every block but the middle one and recenters start. */
extern "C" void fn_1_5E60(M741DEQUE *d)
{
    u32 n;

    if (d->map.size != 0) {
        fn_1_6C08(d, M741DqBeginB(d), M741DqEndB(d));
        d->size = 0;
        for (n = M741CdqSize(&d->map) - 2; n != 0; n--) {
            d->map.size--;
            void *&p = M741CdqBack(&d->map);
            M741DqFree(p);
            p = 0;
        }
        d->start = d->blockSize >> 1;
    }
}

#pragma cplusplus reset

/* deque pop_back: drops the last element and frees blocks that are no longer needed. */
#pragma cplusplus on
/* deque pop_back(): destroys the last element, then frees spare blocks at the back. */
extern "C" void fn_1_5FAC(M741DEQUE *d)
{
    M741ALLOC().destroy((M741ELEM *)&M741DqAt(d, d->start + d->size - 1));
    d->size--;
    while (M741DqCapacity(d) - (d->start + d->size) >= d->blockSize * 3 / 2) {
        d->map.size--;
        void *&p = M741CdqBack(&d->map);
        M741DqFree(p);
        p = 0;
    }
    if (d->size == 0) {
        for (u32 n = M741CdqSize(&d->map) - 2; n != 0; n--) {
            d->map.size--;
            void *&p = M741CdqBack(&d->map);
            M741DqFree(p);
            p = 0;
        }
        d->start = d->blockSize >> 1;
    }
}
#pragma cplusplus reset

M741CDEQUE *fn_1_6380(M741CDEQUE *d, s16 del)
{
    if (d != 0) {
        if (d != 0 && d->data != 0) {
            void *p = d->data;

            OpDelete(p);
        }
        if (del > 0) {
            OpDelete(d);
        }
    }
    return d;
}

/* deque<float>::push_front: grows the map at the front when needed, stores the value at --start and trims leading blocks. */
#pragma cplusplus on
/* deque max_size(): the allocator's limit. */
static u32 M741DqMaxSize(M741DEQUE *d)
{
    return M741ALLOC().max_size();
}
/* deque push_front(x). */
extern "C" void fn_1_6134(M741DEQUE *d, f32 *value)
{
    if (d->size > M741DqMaxSize(d) - 1) {
        fprintf(&__files[2], lbl_1_data_F4);
        fn_800F6464();
    }
    if (d->map.size == 0) {
        fn_1_7018(&d->map, 2);
        fn_1_723C(&d->map, 1, 0);
    }
    s32 added = 0;
    u32 start0 = d->start;
    M741CdqBuf old;
    u8 r = 0;
    if (d->start == 0) {
        r = fn_1_644C(d, start0, (M741CDEQUE *)&old, &added, 1);
    } else {
        d->start = d->start - 1;
    }
    /* construct the element in place: the front block, or through the map when start is past it */
    if (d->start < d->blockSize) {
        new ((f32 *)M741CdqFront(&d->map) + d->start) f32(*value);
    } else {
        new ((f32 *)M741CdqAt(&d->map, d->start / d->blockSize) + d->start % d->blockSize) f32(*value);
    }
    d->size = d->size + 1;
    while (d->start >= d->blockSize * 3 / 2) {
        M741DqFree(M741CdqFront(&d->map));
        fn_1_6FDC(&d->map);
        d->start = d->start - d->blockSize;
    }
}
#pragma cplusplus reset

void fn_1_63F4(M741STATE63 *o, u8 *tmp)
{
    o->init = lbl_1_rodata_2E8[0];
    {
        s32 *p = o->w;

        p[0] = 0;
        p[1] = 0;
        p[2] = 0;
        p[3] = 0;
    }
    o->f14 = 0;
    o->f18 = 0;
}
/* deque<float> front growth: pushes empty blocks onto the front of the map until (last - start) more elements fit.
 * A full map is swapped into `old` once and reallocated at twice the size. Returns whether the swap happened.
 * Afterwards `start` is moved into the new blocks. The second argument is unused. */
#pragma cplusplus on
/* std::copy into raw storage. */
static void **M741CdqCopy(M741CdqIt first, M741CdqIt last, void **dst)
{
    for (; first.idx != last.idx; ++first, dst++) {
        *dst = first.slot();
    }
    return dst;
}

/* allocator<void *>::deallocate(p). */
static void M741CdqDealloc(void **p)
{
    OpDelete(p);
}

/* cdeque capacity(). */
static u32 M741CdqCapacity(M741CDEQUE *d)
{
    return d->cap;
}

/* allocator<void *>::allocate(n). */
static void **M741CdqAlloc(u32 n)
{
    void **p = (void **)OpNew(n * sizeof(void *));

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_132);
        fn_800F6464();
    }
    return p;
}

/* Frees the ring buffer. */
static inline void M741CdqFreeData(M741CDEQUE *d)
{
    M741CdqDealloc(d->data);
}

static inline void M741CdqReserve(M741CDEQUE *d, u32 n)
{
    void **buf;

    if (n > fn_1_90F4(d)) {
        fprintf(&__files[2], lbl_1_data_114);
        fn_800F6464();
    }
    if (n > M741CdqCapacity(d)) {
        buf = M741CdqAlloc(n);
        if (d->data != 0) {
            M741CdqCopy(M741CdqBeginT(d), M741CdqEnd(d), buf);
            if (d->data != 0) {
                M741CdqFreeData(d);
            }
        }
        d->cap = n;
        d->data = buf;
        d->start = 0;
    }
}

static inline void M741CdqReserveW(M741CDEQUE *d, u32 n)
{
    M741CdqReserve(d, n);
}
/* The cdeque iterator seen as the 16-byte iterator assign() works on. */
struct M741IntTag {
};
static inline void M741CdqAssignTag(M741CDEQUE *d, M741CdqIt4 first, M741CdqIt4 last, M741IntTag tag)
{
    fn_1_74C8(d, first, last, M741RandomTag());
}
/* cdeque assign(first, last). */
static inline void M741CdqAssign4(M741CDEQUE *d, M741CdqIt4 first, M741CdqIt4 last)
{
    M741CdqAssignTag(d, first, last, M741IntTag(*(M741IntTag *)&lbl_1_bss_86));
}
static inline void M741CdqAssign(M741CDEQUE *d, M741CdqIt first, M741CdqIt last)
{
    M741CdqAssign4(d, M741CdqIt4(first), M741CdqIt4(last));
}

/* allocator<f32>::allocate(n). */
static f32 *M741DqAlloc(u32 n)
{
    f32 *p = (f32 *)OpNew(n * sizeof(f32));

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_132);
        fn_800F6464();
    }
    return p;
}

/* Sets an iterator field by field. */
static inline void M741CdqInit(M741CdqIt *t, M741CDEQUE *d, u32 i, void **p)
{
    t->dq = d;
    t->idx = i;
    t->ptr = p;
    ((void)0); // MATCH HACK
}
/* Points an iterator at the first element. */
static inline void M741CdqInitBegin(M741CdqIt *t, M741CDEQUE *d)
{
    M741CdqInit(t, d, 0, d->data + d->start);
}
/* cdeque begin() as assign() receives it. */
static inline M741CdqIt M741CdqBeginC(M741CDEQUE *d)
{
    M741CdqIt t;
    M741CdqInitBegin(&t, d);
    return t;
}

extern "C" u8 fn_1_644C(M741DEQUE *d, u32 unused, M741CDEQUE *old, s32 *added, u32 last)
{
    u8 swapped = 0;
    u32 n = last;

    n -= d->start;
    for (;;) {
        void *blk = M741DqAlloc(d->blockSize);
        if (!swapped && M741CdqSize(&d->map) == M741CdqCapacity(&d->map)) {
            fn_1_7860(&d->map, old);
            swapped = 1;
            M741CdqReserveW(&d->map, 2 * M741CdqCapacity(old));
            M741CdqAssign(&d->map, M741CdqBeginC(old), M741CdqEndN(old));
        }
        fn_1_8D9C(&d->map, &blk);
        (*added)++;
        d->start += d->blockSize;
        if (n <= d->blockSize) {
            if (d->size != 0) {
                d->start -= last;
            } else {
                d->start = (M741DqCapacity(d) - last) >> 1;
            }
            break;
        }
        n -= d->blockSize;
    }
    return swapped;
}
#pragma cplusplus reset

#pragma cplusplus on
/* deque iterator at element i. */
extern "C" M741DqIt fn_1_6AB0(M741DEQUE *d, u32 i)
{
    void **block;
    void **cur;
    M741CdqIt node = M741CdqBegin(&d->map);

    if (i < d->blockSize) {
        if (d->map.size != 0) {
            block = (void **)*node;
        } else {
            block = 0;
        }
        cur = block + i;
    } else {
        node += i / d->blockSize;
        block = (void **)*node;
        cur = block + i % d->blockSize;
    }
    return M741DqIt(node, cur, block + d->blockSize, i);
}
/* Destroys the elements in [first, last): trivial for pointers, so only the walk over the blocks remains. */
extern "C" void fn_1_6C08(M741DEQUE *d, M741DqCIt first, M741DqCIt last)
{
    if (first.cur == last.cur) {
        return;
    }
    u32 n = last - first;
    u32 off = first.idx;
    u32 nodeOff = off / d->blockSize;
    off %= d->blockSize;
    u32 e = off + n;
    u32 end = M741MinSize(d->blockSize, e);
    M741CdqIt node = M741CdqBeginN(&d->map) + nodeOff;
    void **block = (void **)*node;
    M741DqDestroy(block + off, block + end);
    n -= end - off;
    if (n == 0) {
        return;
    }
    ++node;
    for (; n >= d->blockSize; n -= d->blockSize) {
        block = (void **)*node;
        M741DqDestroy(block, block + d->blockSize);
        ++node;
    }
    if (n != 0) {
        block = (void **)*node;
        M741DqDestroy(block, block + n);
    }
}
#pragma cplusplus reset

/* cdeque reserve(n). */
/* Thunks from the engine-object subobject (+0x18) of a rider to the rider's own update / dtor. */
asm void fn_1_6F34(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_26AC
}

asm void fn_1_6F3C(void)
{
    nofralloc
    subi r3, r3, 0x18
    b fn_1_34BC
}

/* cdeque dtor (second instantiation). */
M741CDEQUE *fn_1_6F44(M741CDEQUE *d, s16 del)
{
    if (d != 0) {
        if (d->data != 0) {
            void *p = d->data;

            OpDelete(p);
        }
        if (del > 0) {
            OpDelete(d);
        }
    }
    return d;
}

/* cdeque element reference at logical index i. */
void **fn_1_6FB0(M741CDEQUE *d, u32 i)
{
    i += d->start;
    if (i >= d->cap) {
        i -= d->cap;
    }
    return d->data + i;
}

/* cdeque pop_front. */
void fn_1_6FDC(M741CDEQUE *d)
{
    d->size--;
    d->start++;
    if (d->start >= d->cap) {
        d->start -= d->cap;
    }
}

#pragma cplusplus on
/* cdeque reserve(n). */
extern "C" void fn_1_7018(M741CDEQUE *d, u32 n)
{
    void **buf;

    if (n > fn_1_90F4(d)) {
        fprintf(&__files[2], lbl_1_data_114);
        fn_800F6464();
    }
    if (n > M741CdqCapacity(d)) {
        buf = M741CdqAlloc(n);
        if (d->data != 0) {
            M741CdqCopy(M741CdqBeginT(d), M741CdqEnd(d), buf);
            if (d->data != 0) {
                M741CdqDealloc(d->data);
            }
        }
        d->cap = n;
        d->data = buf;
        d->start = 0;
    }
}
#pragma cplusplus reset

#pragma cplusplus on
/* cdeque resize(n, value). */
extern "C" void fn_1_723C(M741CDEQUE *d, u32 n, void *value)
{
    if (n > M741CdqSize(d)) {
        fn_1_7DC8(d, M741CdqEnd(d), n - M741CdqSize(d), value);
    } else if (n < M741CdqSize(d)) {
        fn_1_78D4(d, M741CdqBeginT(d).plus(n), M741CdqEnd(d));
    }
}
#pragma cplusplus reset

#pragma cplusplus on
static inline M741RandomTag M741ItCategory(const M741CdqIt4 &it)
{
    return M741RandomTag();
}
static inline u32 M741DistanceTag(M741CdqIt4 first, M741CdqIt4 last, M741RandomTag tag)
{
    return last - first;
}
static inline u32 M741Distance(M741CdqIt4 first, M741CdqIt4 last)
{
    return M741DistanceTag(first, last, M741RandomTag());
}
static inline void **M741CdqCopy4(M741CdqIt4 first, M741CdqIt4 last, void **dst)
{
    for (; first != last; ++first, ++dst) {
        *dst = *first;
    }
    return dst;
}
/* allocator<void *>::max_size() and cdeque max_size(). */
static u32 M741CdqAllocMax()
{
    return M741ALLOC().max_size();
}
static u32 M741CdqMaxSize(M741CDEQUE *d)
{
    u32 a = M741CdqAllocMax();
    u32 b = 0x7FFFFFFF;

    return M741Min(a, b);
}

/* cdeque assign(first, last). */
extern "C" void fn_1_74C8(M741CDEQUE *d, M741CdqIt4 first, M741CdqIt4 last, M741RandomTag tag)
{
    u32 n = M741Distance(first, last);

    if (n > M741CdqMaxSize(d)) {
        fprintf(&__files[2], lbl_1_data_154);
        fn_800F6464();
    }
    if (n <= M741CdqCapacity(d)) {
        M741CdqCopy4(first, last, d->data);
        d->start = 0;
        d->size = n;
    } else {
        void **old = d->data;
        d->data = M741CdqAlloc(n);
        M741CdqCopy4(first, last, d->data);
        if (old != 0) {
            OpDelete(old);
        }
        d->cap = n;
        d->size = n;
        d->start = 0;
    }
}
#pragma cplusplus reset

/* cdeque swap(other). */
void fn_1_7860(M741CDEQUE *a, M741CDEQUE *b)
{
    volatile u32 t;
    u32 t1;
    u32 t2;
    void **t3;

    if (a != b) {
        t = a->cap;
        a->cap = b->cap;
        b->cap = t;
        t1 = a->size;
        a->size = b->size;
        b->size = t1;
        t2 = a->start;
        a->start = b->start;
        b->start = t2;
        t3 = a->data;
        a->data = b->data;
        b->data = t3;
    }
}

#pragma cplusplus on
/* std::copy_backward and std::copy over cdeque iterators. */
static inline M741CdqIt M741CdqCopyBackIt(M741CdqIt first, M741CdqIt last, M741CdqIt result)
{
    while (last != first) {
        result.prev().slot() = last.prev().slot();
    }
    return result;
}
static inline M741CdqIt M741CdqCopyIt(M741CdqIt first, M741CdqIt last, M741CdqIt result)
{
    for (; first != last; ++first, ++result) {
        result.slot() = first.slot();
    }
    return result;
}

/* cdeque erase(first, last): moves the shorter side over the hole. */
extern "C" M741CdqIt fn_1_78D4(M741CDEQUE *d, M741CdqIt first, M741CdqIt last)
{
    if (first == last) {
        return first;
    }
    u32 before = first - M741CdqBeginT(d);
    u32 after = M741CdqEnd(d) - last;
    u32 n = last - first;
    if (before < after) {
        if (before != 0) {
            M741CdqCopyBackIt(M741CdqBeginT(d), first, last);
        }
        d->start += n;
        if (d->start >= d->cap) {
            d->start -= d->cap;
        }
    } else if (after != 0) {
        M741CdqCopyIt(last, M741CdqEnd(d), first);
    }
    d->size -= n;
    return first;
}
#pragma cplusplus reset

#pragma cplusplus on
/* std::fill_n over cdeque iterators and over raw storage. */
static inline void M741CdqFillIt(M741CdqIt first, u32 n, void *const &value)
{
    for (; n != 0; ++first, --n) {
        first.slot() = value;
    }
}
static inline void M741CdqFillRaw(void **first, u32 n, void *const &value)
{
    for (; n != 0; ++first, --n) {
        *first = value;
    }
}

/* cdeque::insert(pos, n, value): shifts the shorter side when there is room, otherwise reallocates (capacity at
 * least the default, doubled until it fits) and rebuilds the ring from slot 0. */
extern "C" void fn_1_7DC8(M741CDEQUE *d, M741CdqIt pos, u32 n, void *const &value)
{
    if (n == 0) {
        return;
    }
    u32 maxSz = M741CdqMaxSize(d);
    if (n > maxSz || d->size > maxSz - n) {
        fprintf(&__files[2], lbl_1_data_171);
        fn_800F6464();
    }
    if (d->size + n <= M741CdqCapacity(d)) {
        u32 before = pos - M741CdqBeginT(d);
        u32 after = M741CdqEnd(d) - pos;
        if (before < after) {
            /* open the gap at the front */
            if (d->start >= n) {
                d->start -= n;
            } else {
                d->start = d->cap - (n - d->start);
            }
            if (before == 0) {
                M741CdqFillIt(M741CdqBeginT(d), n, value);
            } else {
                M741CdqIt b = M741CdqBeginT(d);
                M741CdqCopyIt(b.plus(n), b.plus(n + before), b);
                M741CdqFillIt(b.plus(before), n, value);
            }
        } else if (after == 0) {
            M741CdqFillIt(M741CdqEnd(d), n, value);
        } else {
            /* open the gap at the back */
            M741CdqCopyBackIt(pos, M741CdqEnd(d), M741CdqEnd(d).plus(n));
            M741CdqFillIt(pos, n, value);
        }
        d->size += n;
    } else {
        u32 newSize = d->size + n;
        u32 cap = M741Max(d->cap, *(u32 *)&lbl_1_data_150);
        while (newSize > cap) {
            cap *= 2;
        }
        u32 before = pos - M741CdqBeginT(d);
        void **buf = M741CdqAlloc(cap);
        if (before != 0) {
            M741CdqCopy(M741CdqBeginT(d), pos, buf);
        }
        M741CdqFillRaw(buf + before, n, value);
        if (before < d->size) {
            M741CdqCopy(pos, M741CdqEnd(d), buf + before + n);
        }
        if (d->data != 0) {
            M741CdqFreeData(d);
        }
        d->data = buf;
        d->size = newSize;
        d->cap = cap;
        d->start = 0;
    }
}

/* cdeque push_front. */
/* cdeque push_front(x). */
extern "C" void fn_1_8D9C(M741CDEQUE *d, void **value)
{
    if (d->size == M741CdqMaxSize(d)) {
        fprintf(&__files[2], (char *)lbl_1_data_18E);
        fn_800F6464();
    }
    if (d->size < M741CdqCapacity(d)) {
        u32 s = d->start;
        if (d->start != 0) {
            d->start--;
        } else {
            d->start = d->cap - 1;
        }
        d->data[d->start] = *value;
        d->size++;
        return;
    }
    u32 n = d->size + 1;
    u32 cap = M741Max(d->cap, *(u32 *)&lbl_1_data_14C);
    if (n > cap) {
        cap *= 2;
    }
    void **buf = M741CdqAlloc(cap);
    u32 i = 0;
    *buf = *value;
    i++;
    if (d->size != 0) {
        M741CdqCopy(M741CdqBeginT(d), M741CdqEnd(d), buf + 1);
    }
    if (d->data != 0) {
        M741CdqDealloc(d->data);
    }
    d->data = buf;
    d->size++;
    d->cap = cap;
    d->start = 0;
}
#pragma cplusplus reset

/* cdeque max_size(). */
u32 fn_1_90F4(M741CDEQUE *d)
{
    u32 t = 0x3FFFFFFF;
    u32 a = t;
    u32 b = 0x7FFFFFFF;
    u32 *p;
    u32 *q;

    if (b < a) {
        p = &b;
    } else {
        p = &a;
    }
    q = p;
    return *q;
}


static inline void M741VecScale(Vec *a, Vec *out, f32 s)
{
    PSVECScale(a, out, s);
}
/* Sets a vector from three components (passed as doubles). */
static inline void M741VecSet(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}
static inline f32 M741VecDot(Vec *a, Vec *b)
{
    return PSVECDotProduct(a, b);
}
/* Particle scale from the random base scale. */
static f32 M741PartScale(f32 s)
{
    return lbl_1_rodata_380 * s;
}
/* Particle init callback: random life 3..10, velocity along the emitter direction, random spin and scale. */
void fn_1_9A90(M741EMITTER *e, HU3D_PARTICLE_DATA *p)
{
    Vec rnd;
    Vec tmp;
    f32 d;
    f32 dot2;

    p->time = 0;
    p->parManId = (RandNext() & 7) + 3;
    d = e->speed * lbl_1_rodata_368;
    M741VecScale(&e->dir, &p->accel, d);
    M741VecSet(&rnd, fn_1_24680(lbl_1_rodata_370, lbl_1_rodata_374), fn_1_24680(lbl_1_rodata_370, lbl_1_rodata_374),
        fn_1_24680(lbl_1_rodata_370, lbl_1_rodata_374));
    dot2 = M741VecDot(&e->dir, &rnd);
    M741VecScale(&e->dir, &tmp, -dot2);
    PSVECAdd(&tmp, &p->accel, &p->accel);
    p->pos.x = e->pos.x;
    p->pos.y = e->pos.y;
    p->pos.z = e->pos.z;
    p->scale = M741PartScale(lbl_1_rodata_378 * fn_1_24680(lbl_1_rodata_37C, lbl_1_rodata_374));
    p->zRot = fn_1_24680(lbl_1_rodata_384, lbl_1_rodata_388);
}

/* Returns the emitter a particle model belongs to (set by the emitter ctor). */
#pragma dont_inline on
M741EMITTER *fn_1_2304C(HU3D_PARTICLE *particle)
{
    M741PARTICLE *w = particle->work;

    return w->owner;
}
#pragma dont_inline reset

/* Spawn x offset for a random spread value. */
static inline f64 M741SpawnOffset(f64 r)
{
    return lbl_1_rodata_398 * r;
}

/* Particle update hook: idle particles fade in at a random spot near the emitter, then fade out and respawn. */
void fn_1_9CC0(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    M741EMITTER *e = fn_1_2304C(*(HU3D_PARTICLE *volatile *)&particle);
    HU3D_PARTICLE_DATA *p = fn_1_22EB4(&e->part);
    HU3D_PARTICLE_DATA *end = fn_1_22F04(&e->part);
    s32 alpha;
    s32 spawned = 0;

    for (; p != end; p++) {
        switch (p->time) {
        case 0: {
            s32 a;
            GXColor c;

            if (e->speed <= lbl_1_rodata_364) {
                break;
            }
            if (spawned >= 2) {
                continue;
            }
            spawned++;
            p->time++;
            p->pos.x += M741SpawnOffset(lbl_1_rodata_390 * fn_1_24680(lbl_1_rodata_370, lbl_1_rodata_374));
            a = (s32)(lbl_1_rodata_3A0 * fn_1_24680(lbl_1_rodata_3A4, lbl_1_rodata_3A8));
            c = lbl_1_rodata_38C;
            c.r = a;
            c.g = a;
            c.b = a;
            p->color = c;
        }
        case 1: {
            alpha = p->color.a;
            alpha += 8;
            if (alpha < 256) {
                p->color.a = alpha;
                p->scale += lbl_1_rodata_3AC;
                if (p->scale > lbl_1_rodata_3B0) {
                    p->scale = lbl_1_rodata_3B0;
                }
                break;
            }
            p->time++;
            p->color.a = 255;
        }
        case 2:
            p->color.a = p->color.a - p->parManId;
            if (p->color.a > 12) {
                break;
            }
            fn_1_9A90(e, p);
            continue;
        default:
            break;
        }
        p->zRot += lbl_1_rodata_3B4;
        PSVECAdd(&p->accel, &p->pos, &p->pos);
        p->pos.y += e->gravity;
        PSVECScale(&p->accel, &p->accel, lbl_1_rodata_3B8[0]);
    }
}


#pragma dont_inline on
void fn_1_97AC(void)
{
    lbl_1_bss_A8 = 0;
}

#pragma dont_inline reset
/* Emitter ctor: creates the particle model (0x60 particles) on the given camera bit and initialises every particle. */
/* Registers the two score-box holders for destruction at module unload. */
void fn_1_97C0(void)
{
    M741VT0 **a;
    M741VT0 **b;

    lbl_1_bss_94 = 0;
    a = (M741VT0 **)&lbl_1_bss_94;
    fn_1_10B8C(a, fn_1_984C, (void **)lbl_1_bss_88);
    lbl_1_bss_A4 = 0;
    b = (M741VT0 **)&lbl_1_bss_A4;
    fn_1_10B8C(b, fn_1_984C, (void **)lbl_1_bss_98);
}

/* Holder dtor: owns a score box, destroyed through its vtable. */
#pragma auto_inline off

#pragma cplusplus on
extern "C" M741CTRLHOLDER * fn_1_984C(M741CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M741CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off

#pragma auto_inline reset

/* Hu3D particle model id of the wrapper. */
static s16 M741PartModel(M741PARTICLE *p)
{
    return (s32)p->model;
}

#pragma inline_max_size(40)
M741EMITTER *fn_1_98C8(M741EMITTER *thisP, ANIMDATA *anim, s32 camIdx)
{
    Vec origin;
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *end;
    s16 id;
    s32 i;

    fn_1_22D68(&thisP->part, fn_1_9CC0, *(ANIMDATA *volatile *)&anim, 0x60);
    origin = lbl_1_rodata_310[0];
    fn_1_1F798((M741MODEL *)&thisP->part, &origin);
    fn_1_1FA0C((M741MODEL *)&thisP->part, 3);
    fn_1_22FC4(&thisP->part, lbl_1_rodata_364);
    fn_1_23008(&thisP->part, lbl_1_rodata_364);
    fn_1_1FA44((M741MODEL *)&thisP->part, 1 << *(s32 volatile *)&camIdx);
    thisP->part.owner = thisP;
    id = M741PartModel(&thisP->part);
    Hu3DParticleColSet(id, 255, 255, 255);
    Hu3DParticleBlendModeSet(id, 0);
    thisP->pos.x = lbl_1_rodata_364;
    thisP->pos.y = lbl_1_rodata_364;
    thisP->pos.z = lbl_1_rodata_364;
    thisP->dir.x = lbl_1_rodata_364;
    thisP->dir.y = lbl_1_rodata_364;
    thisP->dir.z = lbl_1_rodata_364;
    thisP->speed = lbl_1_rodata_364;
    thisP->gravity = lbl_1_rodata_364;
    p = fn_1_22EB4(&thisP->part);
    end = fn_1_22F04(&thisP->part);
    for (i = 0; p != end; p++, i++) {
        fn_1_9A90(thisP, p);
        p->scale = lbl_1_rodata_364;
    }
    return thisP;
}
#pragma inline_max_size(512)

/* Emitter direction set (normalised). */
/* Sets the emitter position and moves every freshly spawned (time 0) particle there. */
void fn_1_A1A4(M741EMITTER *e, Vec *v)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *end;

    e->pos.x = v->x;
    e->pos.y = v->y;
    e->pos.z = v->z;
    p = fn_1_22EB4(&e->part);
    end = fn_1_22F04(&e->part);
    while (p != end) {
        if (p->time == 0) {
            p->pos.x = e->pos.x;
            p->pos.y = e->pos.y;
            p->pos.z = e->pos.z;
        }
        p++;
    }
}

void fn_1_A24C(M741EMITTER *e, Vec *v)
{
    e->dir.x = v->x;
    e->dir.y = v->y;
    e->dir.z = v->z;
    PSVECNormalize(&e->dir, &e->dir);
}

void fn_1_A2A4(M741EMITTER *e, f32 speed)
{
    e->speed = speed;
}

/* ===== Job r1p4: game thread body, camera solver, vector<Vec>/<float> helpers ===== */

extern M741SCOREBOX *fn_1_27130(M741SCOREBOX *thisP, s32 w, s32 h);

extern f32 fn_1_27480(M741SCOREBOX *thisP);

extern f32 fn_1_27488(M741SCOREBOX *thisP);

extern void fn_1_2761C(M741SCOREBOX *thisP, f32 x, f32 y);

extern void fn_1_279D4(M741SCOREBOX *thisP, s32 color);

extern void fn_1_27A14(M741SCOREBOX *thisP, f32 level);

/* Dust effect ctor: particle model at pos for the camera bit. */
M741FX *fn_1_A2AC(M741FX *thisP, ANIMDATA *anim, Vec *pos, s32 camIdx)
{
    fn_1_1B060(&thisP->obj, 0x10);
    thisP->obj.vtbl = (void **)lbl_1_data_1B0;
    fn_1_22D68(&thisP->part, fn_1_A454, *(ANIMDATA *volatile *)&anim, 0x20);
    fn_1_1F798((M741MODEL *)&thisP->part, *(Vec *volatile *)&pos);
    fn_1_1FA0C((M741MODEL *)&thisP->part, 3);
    fn_1_22FC4(&thisP->part, lbl_1_rodata_364);
    fn_1_23008(&thisP->part, lbl_1_rodata_364);
    fn_1_1FA44((M741MODEL *)&thisP->part, 1 << *(s32 volatile *)&camIdx);
    return thisP;
}

/* Dust particle callback: first call scatters the particles on a ring, then they drift outward and fade. */
/* Dust effect dtor. */
M741FX *fn_1_A36C(M741FX *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->obj.vtbl = (void **)lbl_1_data_1B0;
        fn_1_22E04(&thisP->part, -1);
        fn_1_1B13C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* Dust effect update: dies once all its particles are gone. */
#pragma cplusplus on
void fn_1_A3DC(M741FX *fx)
{
    HU3D_PARTICLE *p = (HU3D_PARTICLE *)fn_1_22E7C(&fx->part);

    if (p->dataCnt < 0) {
        M741VNode *self = (M741VNode *)fx;

        if (self != 0) {
            self = self->vdtor(1);
        }
    }
}
#pragma cplusplus reset

void fn_1_A664(void)
{
    lbl_1_bss_B8 = lbl_1_rodata_420;
    lbl_1_bss_BC = lbl_1_rodata_428 * (lbl_1_rodata_428 * lbl_1_bss_B8);
}

/* Snaps to target inside the dead zone, otherwise moves cur away from it by gain * (range - distance) * scale. */
f32 fn_1_A6BC(f32 cur, f32 target, f32 scale, f32 gain, f32 range)
{
    f32 diff = cur - target;
    f32 dist = (diff < lbl_1_rodata_430) ? -diff : diff;
    f32 k;

    if (dist < lbl_1_rodata_434[0]) {
        cur = target;
    } else {
        k = gain * (range - dist);
        if (diff > lbl_1_rodata_430) {
            cur += k * scale;
        } else {
            cur -= k * scale;
        }
    }
    return cur;
}

/* Sorts n players by group (slot | grp << 16) and leaves the slots in arr. */
void fn_1_A77C(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_AB80(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

void fn_1_A830(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_AB80(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

void fn_1_A90C(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_AB80(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

#pragma push
#pragma cplusplus reset
void fn_1_A454(HU3D_MODEL *model, HU3D_PARTICLE *particle, Mtx mtx)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *q;
    HU3D_PARTICLE_DATA *end;
    f64 ang;
    s32 a;

    end = particle->data + particle->maxCnt;
    if (particle->count == 0) {
        for (p = particle->data; p != end; p++) {
            ang = fn_1_24680(lbl_1_rodata_384, lbl_1_rodata_388);
            p->vel.x = cos(ang);
            p->vel.y = lbl_1_rodata_364;
            p->vel.z = sin(ang);
            p->pos.x = lbl_1_rodata_380 * p->vel.x;
            p->pos.y = lbl_1_rodata_404;
            p->pos.z = lbl_1_rodata_380 * p->vel.z;
            p->vel.x = p->vel.x * lbl_1_rodata_408;
            p->vel.z = p->vel.z * lbl_1_rodata_408;
            p->color.a = 0x80;
            p->scale = lbl_1_rodata_380;
        }
    }
    for (q = particle->data; q != end; q++) {
        if (q->scale <= lbl_1_rodata_364) {
            continue;
        }
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        q->vel.x = q->vel.x * lbl_1_rodata_410;
        q->vel.y = q->vel.y + lbl_1_rodata_418;
        q->vel.z = q->vel.z * lbl_1_rodata_410;
        a = q->color.a;
        a -= 4;
        if (a < 0) {
            a = 0;
            q->scale = lbl_1_rodata_364;
            particle->dataCnt = -1;
        }
        q->color.a = a;
    }
}
#pragma pop

/* Builds the two score boxes and the two MgScore displays (hidden until the round starts). */
void fn_1_9154(void)
{
    lbl_1_bss_78 = fn_1_F4(2);
    lbl_1_bss_7C = 210;
    lbl_1_bss_80 = 210;
}

#pragma cplusplus on
void fn_1_91A4(void)
{
    M741SCOREBOX *boxA = (M741SCOREBOX *)OpNew(sizeof(M741SCOREBOX));
    M741SCOREBOX *boxB;
    M741SCOREBOX *newA;
    M741SCOREBOX *newB;
    M741SCOREBOX *volatile pa;
    M741SCOREBOX *volatile pb;
    M741SCOREBOX *g0;
    M741SCOREBOX *g1;
    M741SCOREBOX *g2;
    M741SCOREBOX *g3;
    M741SCOREBOX *g4;
    M741SCOREBOX *g5;
    M741SCOREBOX *h0;
    M741SCOREBOX *h1;
    f32 px;
    s32 i;

    if (boxA != 0) {
        boxA = fn_1_27130(boxA, 0x80, 0x30);
    }
    newA = boxA;
    if (lbl_1_bss_94 != newA) {
        M741VT0 *old = (M741VT0 *)lbl_1_bss_94;

        if (old != 0) {
            old = (M741VT0 *)((M741VObj0 *)old)->vdtor(1);
        }
        lbl_1_bss_94 = newA;
    }
    boxB = (M741SCOREBOX *)OpNew(sizeof(M741SCOREBOX));
    if (boxB != 0) {
        boxB = fn_1_27130(boxB, 0x80, 0x30);
    }
    newB = boxB;
    if (lbl_1_bss_A4 != newB) {
        M741VT0 *old = (M741VT0 *)lbl_1_bss_A4;

        if (old != 0) {
            old = (M741VT0 *)((M741VObj0 *)old)->vdtor(1);
        }
        lbl_1_bss_A4 = newB;
    }
    g0 = lbl_1_bss_94;
    fn_1_279D4(g0, 0);
    g1 = lbl_1_bss_A4;
    fn_1_279D4(g1, 1);
    g2 = lbl_1_bss_94;
    fn_1_2761C(g2, lbl_1_rodata_2F0, lbl_1_rodata_2F4);
    g3 = lbl_1_bss_A4;
    fn_1_2761C(g3, lbl_1_rodata_2F8, lbl_1_rodata_2F4);
    g4 = lbl_1_bss_94;
    fn_1_27A14(g4, lbl_1_rodata_2FC);
    g5 = lbl_1_bss_A4;
    fn_1_27A14(g5, lbl_1_rodata_2FC);
    for (i = 0; i < 2; i++) {
        lbl_1_bss_AC[i] = MgScoreCreate(0xBA001A, 0xBA001E, 0);
        MgScoreDigitNumSet(lbl_1_bss_AC[i], 4);
        MgScoreSpeedSet(lbl_1_bss_AC[i], 2);
        MgScoreDispOff(lbl_1_bss_AC[i]);
        MgScoreColorSet(lbl_1_bss_AC[i], 0xFF, 0xD8, 0x15);
    }
    h0 = lbl_1_bss_94;
    h1 = lbl_1_bss_94;
    px = fn_1_27480(h0);
    MgScorePosSet(lbl_1_bss_AC[0], lbl_1_rodata_300 + fn_1_27488(h1), px);
    pa = lbl_1_bss_A4;
    pb = lbl_1_bss_A4;
    px = fn_1_27480(pa);
    MgScorePosSet(lbl_1_bss_AC[1], lbl_1_rodata_300 + fn_1_27488(pb), px);
    lbl_1_bss_A8 = 1;
}
#pragma cplusplus reset

/* Remaining time shown for a side: score / 100 - 1.5, floored at 0. */
f32 fn_1_950C(s32 side)
{
    M741VIEW *v = lbl_1_bss_2C[side];
    f32 s = v->score;
    f32 s2 = s;
    f32 r = s2;

    r = r / lbl_1_rodata_304;
    r = r - lbl_1_rodata_308;
    if (r < lbl_1_rodata_30C) {
        r = lbl_1_rodata_30C;
    }
    return r;
}

/* Score display: shows each side's remaining time (score / 100 - 1.5, floored at 0). */
#pragma push
#pragma cplusplus reset
void fn_1_95B4(void)
{
    M741VIEW *a;
    M741VIEW *b;
    f32 va;
    f32 vb;
    f32 va2;
    f32 vb2;
    f32 sa;
    f32 sa2;
    f32 sb;
    f32 sb2;

    if (lbl_1_bss_A8 != 0) {
        a = lbl_1_bss_2C[0];
        sa = a->score;
        sa2 = sa;
        va = sa2;
        va = va / lbl_1_rodata_304;
        va = va - lbl_1_rodata_308;
        if (va < lbl_1_rodata_30C) {
            va = lbl_1_rodata_30C;
        }
        va2 = va;
        MgScoreValueSet(lbl_1_bss_AC[0], va2);
        b = lbl_1_bss_2C[1];
        sb = b->score;
        sb2 = sb;
        vb = sb2;
        vb = vb / lbl_1_rodata_304;
        vb = vb - lbl_1_rodata_308;
        if (vb < lbl_1_rodata_30C) {
            vb = lbl_1_rodata_30C;
        }
        vb2 = vb;
        MgScoreValueSet(lbl_1_bss_AC[1], vb2);
        MgScoreDispOn(lbl_1_bss_AC[0]);
        MgScoreDispOn(lbl_1_bss_AC[1]);
        MgScoreTPLvlSet(lbl_1_bss_AC[0], lbl_1_rodata_2FC);
        MgScoreTPLvlSet(lbl_1_bss_AC[1], lbl_1_rodata_2FC);
    }
}
#pragma pop

/* Ranking: sort the player slots by team group (key = slot | grp << 16), keep the slot, return the first two. */
void fn_1_A9E8(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_AB80(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_C0. */
void fn_1_AAC4(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_AB80(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#pragma cplusplus on
namespace std {
namespace __fn_1_AB80 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
inline void iter_swap(s32 *a, s32 *b)
{
    s32 saved = *a;
    *a = *b;
    *b = saved;
}
extern "C" void fn_1_B5E8(s32 *first, s32 *last);
extern "C" void fn_1_ADE4(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_AED4(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_B200(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_C0;
extern "C" s8 lbl_1_bss_C4;
extern "C" void fn_1_AB80(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_B5E8(first, last);
            return;
        }
        if (!lbl_1_bss_C4) { /* the static sample offset is set on the first use */
            lbl_1_bss_C0 = -4;
            lbl_1_bss_C4 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_C0 % 5);
        if (++lbl_1_bss_C0 >= 5) {
            lbl_1_bss_C0 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_C0 % cycle);
        if (++lbl_1_bss_C0 >= 5) {
            lbl_1_bss_C0 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_ADE4(left, right, pivot);
        sort_less before;
        left = fn_1_AED4(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_B200(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_AB80(first, left);
            first = left;
        } else {
            fn_1_AB80(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Median of three: orders *a, *b, *c so the median ends up in *c. */
void fn_1_ADE4(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M741_SWAP(a, b);
        } else {
            if (*b < *a) {
                M741_SWAP(a, b);
            }
            if ((u8)ac) {
                M741_SWAP(b, c);
            } else {
                M741_SWAP(a, c);
            }
        }
    }
}

static u8 M741_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M741_Lt1(M741CMP *c, s32 *a)
{
    return M741_Lt0(a, c->piv);
}

static u8 M741_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M741_Gt1(M741CMP *c, s32 *a)
{
    return M741_Gt0(c->piv, a);
}

/* Partition with the predicate x < *piv. */
#pragma cplusplus on
namespace std {
namespace __fn_1_AED4 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_AED4(s32 *first, s32 *last, const before_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Partition with the predicate *piv < x. */
#pragma cplusplus on
namespace std {
namespace __fn_1_B200 {
struct sort_less {
    bool operator()(const s32 &a, const s32 &b) const { return bool(a < b); }
};
/* x < *pivot */
struct before_pivot {
    sort_less op;
    const s32 *pivot;
    before_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(x, *pivot); }
};
/* *pivot < x */
struct after_pivot {
    sort_less op;
    const s32 *pivot;
    after_pivot(const sort_less &o, const s32 &p) : op(o), pivot(&p) {}
    bool operator()(const s32 &x) const { return op(*pivot, x); }
};
struct not_after_pivot {
    after_pivot pred;
    explicit not_after_pivot(const after_pivot &p) : pred(p) {}
    bool operator()(const s32 &x) const { return bool(!pred(x)); }
};
inline not_after_pivot not1(const after_pivot &p) { return not_after_pivot(p); }
struct random_access_tag {
    random_access_tag() {}
};
inline void iter_swap(s32 *a, s32 *b)
{
    swap(*a, *b);
}
template <class Predicate>
inline s32 *__partition_guarded(s32 *first, s32 *last, const Predicate &pred, random_access_tag)
{
    for (;;) {
        while (pred(*first)) {
            ++first;
        }
        while (!pred(*--last)) {
        }
        if (first < last) {
            iter_swap(first, last);
            ++first;
        } else {
            return first;
        }
    }
}
template <class Predicate> inline s32 *partition(s32 *first, s32 *last, const Predicate &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
extern "C" s32 *fn_1_B200(s32 *first, s32 *last, const not_after_pivot &pred)
{
    if (first == last) {
        return first;
    }
    bool firstBelongs = pred(*first);
    bool lastBelongs = !pred(*--last);
    if (firstBelongs && lastBelongs) {
        return __partition_guarded(++first, last, pred, random_access_tag());
    }
    if (lastBelongs) {
        if (first == last) {
            return first;
        }
        do {
            --last;
        } while (first != last && !pred(*last));
        if (first == last) {
            return first;
        }
    } else if (firstBelongs) {
        ++last;
        ++first;
        while (first != last && pred(*first)) {
            ++first;
        }
        if (first == last) {
            return first;
        }
        --last;
    }
    iter_swap(first, last);
    return __partition_guarded(++first, last, pred, random_access_tag());
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Selection sort. */
void fn_1_B5E8(s32 *first, s32 *last)
{
    s32 *end;
    s32 *i;
    s32 *min;
    s32 *m2;
    s32 *m3;

    if (first != last) {
        end = last - 1;
        for (; first < end;) {
            i = first;
            min = i;
            if (i != last) {
                i++;
                for (; i != last;) {
                    if (*i < *min) {
                        min = i;
                    }
                    i++;
                }
            }
            m2 = min;
            m3 = m2;
            if (m3 != first) {
                M741_SWAP(m3, first);
            }
            first++;
        }
    }
}

HU3D_CAMERA *fn_1_B688(u16 mask)
{
    s32 i;
    HU3D_CAMERA *c;

    c = Hu3DCamera;
    for (i = 0; i < 16; i++, c++) {
        if (mask & (1u << i)) {
            return c;
        }
    }
    return Hu3DCamera;
}

M741SNDVIEW *fn_1_B6EC(u16 mask)
{
    s32 i;
    M741SNDVIEW *v;

    v = lbl_1_data_1C0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_1C0;
}

/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_B750(Vec *pos, Vec *out, HU3D_CAMERA *cam, M741SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

/* Distance to volume: closer than near = lo..hi range maximum, falls off quadratically up to far. */
s32 fn_1_B8A4(f32 dist)
{
    M741RANGE *r = &lbl_1_data_280;
    f32 t;
    s32 v;

    if (dist < r->near) {
        dist = r->near;
    }
    if (dist > r->far) {
        dist = r->far;
    }
    t = 1.0 - (dist - r->near) / (r->far - r->near);
    t = t * t;
    v = (s32)((f32)r->lo + t * (f32)(r->hi - r->lo));
    return v;
}

/* Maps a projected x in -1..1 onto the view's pan range, clamped to its low end. */
s16 fn_1_B998(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

void fn_1_BA88(s32 id)
{
    HuAudFXPlay(id);
}

void fn_1_BAD8(s32 lo, s32 hi, f32 far, f32 near)
{
    M741RANGE *r = &lbl_1_data_280;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

void fn_1_BB08(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M741SNDVIEW *v;
    s32 i;

    v = lbl_1_data_1C0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

void fn_1_BB68(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_BB08(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_BB08(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_BB08(1, 0x30, 0x40, 0.59999996f);
        fn_1_BB08(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_BB08(5, 0x30, 0x40, 1.2f);
        fn_1_BB08(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_BB08(1, 0x30, 0x38, 0.29999998f);
        fn_1_BB08(2, 0x38, 0x40, 0.29999998f);
        fn_1_BB08(4, 0x40, 0x48, 0.29999998f);
        fn_1_BB08(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

/* Volume of a sound at a position, from the distance to the camera. */
s32 fn_1_BF90(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_B688(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_B8A4(PSVECMag(&d));
}

static f32 M741_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M741SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

/* Same as M741_Proj, distance through a pointer. */
static void M741_ProjD(Vec *pos, Vec *out, HU3D_CAMERA *cam, M741SNDVIEW *view, f32 *dist)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    *dist = PSVECMag(&tmp);
}

/* Pan of a sound at a position. */
typedef struct M784SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M784SNDVIEW;

f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
{
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    h = t * fabs(tmp.z);
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}
s16 fn_1_C114(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = (M784SNDVIEW *)fn_1_B6EC(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_B688(mask), view);
    return fn_1_B998(&out.x, (s32 *)view);
}

/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_C3AC(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = (M784SNDVIEW *)fn_1_B6EC(mask);
    dist = M784_Proj(pos, &out, fn_1_B688(mask), view);
    *vol = (s16)fn_1_B8A4(dist);
    *pan = fn_1_B998(&out.x, (s32 *)view);
}

void fn_1_C78C(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_C114(mask, pos));
}

void fn_1_CA4C(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_C114(mask, pos), delay);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_CD14 {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_1C0[16];
extern "C" SoundVolumeCurve lbl_1_data_280;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_1C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_1C0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_280;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" s32 HuAudFXPlayVolPan(s32 id, s16 volume, s32 pan);
extern "C" void fn_1_CD14(u16 mask, s32 id, const Vec *source)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayVolPan(id, volume, pan);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_D10C {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_1C0[16];
extern "C" SoundVolumeCurve lbl_1_data_280;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_1C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_1C0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_280;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" s32 HuAudFXPlayDelayVolPan(s32 id, s16 volume, s32 pan, u16 delay);
extern "C" void fn_1_D10C(u16 mask, s32 id, const Vec *source, u16 delay)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayDelayVolPan(id, volume, pan, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

s16 fn_1_D50C(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_C114(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

void fn_1_D7DC(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_C114(mask, pos));
}

s32 fn_1_DA9C(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_B688(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_B8A4(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

void fn_1_DC3C(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_B688(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_B8A4(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_DDD4 {
struct Vec {
    f32 x, y, z;
};
struct HU3D_CAMERA {
    f32 fov;
    f32 nnear;
    f32 ffar;
    f32 aspect;
    f32 upRot;
    Vec pos;
    Vec up;
    Vec target;
    u8 pad38[0x20];
};
struct CameraSoundParam {
    s32 minimum;
    s32 maximum;
    f32 horizontalScale;
};
struct SoundVolumeCurve {
    s32 farVolume;
    s32 nearVolume;
    f32 farDistance;
    f32 nearDistance;
};
extern "C" HU3D_CAMERA Hu3DCamera[16];
extern "C" CameraSoundParam lbl_1_data_1C0[16];
extern "C" SoundVolumeCurve lbl_1_data_280;
extern "C" double tan(double x);
inline double magnitude(double x) { return __fabs(x); }
extern "C" void C_MTXLookAt(f32 (*m)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVec(f32 (*m)[4], const Vec *in, Vec *out);
extern "C" void PSVECSubtract(const Vec *a, const Vec *b, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
inline HU3D_CAMERA *soundCamera(u16 mask)
{
    s32 i;
    HU3D_CAMERA *camera = Hu3DCamera;
    for (i = 0; i < 16; i++, camera++) {
        if (mask & (1U << i)) {
            return camera;
        }
    }
    return Hu3DCamera;
}
inline CameraSoundParam *soundCameraParam(u16 mask)
{
    s32 i;
    CameraSoundParam *param = lbl_1_data_1C0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_1C0;
}
inline f32 soundProject(const Vec *source, Vec *result, HU3D_CAMERA *camera, CameraSoundParam *param)
{
    f32 look[3][4];
    Vec transformed;
    f32 tangent;
    f32 depth;
    f32 width;
    C_MTXLookAt(look, &camera->pos, &camera->up, &camera->target);
    PSMTXMultVec(look, source, &transformed);
    tangent = tan(0.017453292f * (camera->fov / 2.0f));
    depth = tangent * magnitude(transformed.z);
    width = depth * param->horizontalScale;
    result->x = transformed.x / width;
    result->y = transformed.y / depth;
    result->z = -transformed.z;
    PSVECSubtract(source, &camera->pos, &transformed);
    return PSVECMag(&transformed);
}
inline s16 soundVolume(f32 value)
{
    SoundVolumeCurve *param = &lbl_1_data_280;
    f32 curve;
    s16 result;
    if (value < param->nearDistance) {
        value = param->nearDistance;
    }
    if (value > param->farDistance) {
        value = param->farDistance;
    }
    curve = 1.0 - (value - param->nearDistance) / (param->farDistance - param->nearDistance);
    curve *= curve;
    result = (f32)param->farVolume + curve * (f32)(param->nearVolume - param->farVolume);
    return result;
}
inline s16 soundPan(const f32 *fraction, CameraSoundParam *param)
{
    s32 midpoint = (param->maximum + param->minimum) / 2;
    s32 halfRange = (param->maximum - param->minimum) / 2;
    s32 value = (f32)midpoint + (f32)halfRange * *fraction;
    return value < param->minimum ? param->minimum : value > param->maximum ? param->maximum : value;
}
inline void soundVolumeAndPan(u16 mask, const Vec *source, s16 *volume, s32 *pan)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    f32 distance = soundProject(source, &projected, soundCamera(mask), param);
    *volume = soundVolume(distance);
    *pan = soundPan(&projected.x, param);
}
extern "C" void CharModelVoicePanSet(s32 character, s16 pan);
extern "C" void CharModelVoiceVolSet(s32 character, s16 volume);
inline s16 soundPanAt(u16 mask, const Vec *source)
{
    CameraSoundParam *param = soundCameraParam(mask);
    Vec projected;
    soundProject(source, &projected, soundCamera(mask), param);
    return soundPan(&projected.x, param);
}
inline s16 soundVolumeAt(u16 mask, const Vec *source)
{
    HU3D_CAMERA *camera = soundCamera(mask);
    Vec difference;
    PSVECSubtract(&camera->pos, source, &difference);
    return soundVolume(PSVECMag(&difference));
}
extern "C" void fn_1_DDD4(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

s32 fn_1_E220(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline off
/* Remembers each camera's fov, then blanks and kills the cameras of mask. */
void fn_1_E258(u16 mask)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov > 0.0f) {
                lbl_1_data_29C[i] = fov;
            }
        }
        i++;
        bit <<= 1;
    }
    Hu3DCameraViewportSet(mask, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, 0, 0, 0, 0);
    Hu3DCameraKill(mask);
}

/* Restores the saved fov of the cameras of mask (when they have none) and sets their aspect. */
void fn_1_E37C(u16 mask, f32 aspect)
{
    u16 bit = 1;
    s32 i;
    f32 fov;
    f32 near;
    f32 far;

    for (i = 0; i < 16;) {
        if ((mask & bit) != 0) {
            Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
            if (fov <= 0.0f) {
                fov = lbl_1_data_29C[i];
            }
            Hu3DCameraPerspectiveSet(bit, fov, near, far, aspect);
        }
        i++;
        bit <<= 1;
    }
}

#pragma dont_inline off
/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */
f32 fn_1_E448(f32 y0, f32 y1, f32 *a, f32 *b)
{
    f32 h = y1 - y0;
    f32 w = *b - *a;

    if (480.0f * h > 640.0f * w) {
        w = (480.0f * h) / 640.0f - w;
        *a = *a - w / 2;
        *b = *b + w / 2;
        return lbl_1_data_298;
    }
    return fn_1_F048(h, w);
}

/* max(0, m - a) */
static f32 Span_Under(f32 a, f32 m)
{
    f32 r;

    if (a < m) {
        r = m - a;
    } else {
        r = 0.0f;
    }
    return r;
}

/* max(0, b - limit) */
static f32 Span_Over(f32 b, f32 limit)
{
    f32 r;

    if (b > limit) {
        r = b - limit;
    } else {
        r = 0.0f;
    }
    return r;
}

static f32 Span_Max(f32 a, f32 b)
{
    f32 r;

    if (a > b) {
        r = a;
    } else {
        r = b;
    }
    return r;
}

static f32 Span_Clamp(f32 v, f32 lo, f32 hi)
{
    f32 r;
    f32 t;

    if (v < lo) {
        r = lo;
    } else {
        if (v > hi) {
            t = hi;
        } else {
            t = v;
        }
        r = t;
    }
    return r;
}

/* Moves the span a..b inside m..(total - m): pushes it back by the largest overshoot at either end. */
void fn_1_E55C(f32 *a, f32 *b, f32 total, f32 m)
{
    f32 lo = *a;
    f32 hi = *b;
    f32 margin = m;
    f32 limit = total - m;
    f32 under = (lo < margin) ? margin - lo : 0.0f;
    f32 over = (hi > limit) ? hi - limit : 0.0f;
    f32 shift = (under > over) ? under : over;

    lo = ((lo < margin) ? margin : ((lo > limit) ? limit : lo)) - shift;
    hi = shift + ((hi < margin) ? margin : ((hi > limit) ? limit : hi));
    *a = lo;
    *b = hi;
}

#define Span_FIT(A, B, LO, HI)                                                                     \
    {                                                                                              \
        f32 x_ = (A);                                                                              \
        f32 y_ = (B);                                                                              \
        f32 lo_ = (LO);                                                                            \
        f32 hi_ = (HI);                                                                            \
        f32 under_ = Span_Under(x_, lo_);                                                          \
        f32 over_ = Span_Over(y_, hi_);                                                            \
        f32 shift_ = Span_Max(under_, over_);                                                      \
        x_ = Span_Clamp(x_, lo_, hi_) - shift_;                                                    \
        y_ = shift_ + Span_Clamp(y_, lo_, hi_);                                                    \
        (A) = x_;                                                                                  \
        (B) = y_;                                                                                  \
    }

/* Sets viewport and scissor of the cameras in mask to the box x0..x1, y0..y1 (640x480 screen).
 * An empty or off-screen box hides the cameras instead. Flags data_290 / bss_C8 select the margin fit
 * and the 4:3 aspect fit. */
void fn_1_E6F8(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1)
{
    f32 wf;
    f32 hf;
    f32 aspect;
    f32 x0f;
    f32 x1f;
    f32 y0f;
    f32 y1f;

    if (x1 <= x0 || y1 <= y0 || x1 <= 0 || y1 <= 0 || x0 >= 640 || y0 >= 480) {
        fn_1_E258(mask);
        return;
    }
    if (x0 < 0) {
        x0 = 0;
    }
    if (y0 < 0) {
        y0 = 0;
    }
    if (x1 > 640) {
        x1 = 640;
    }
    if (y1 > 480) {
        y1 = 480;
    }
    wf = x1 - x0;
    hf = y1 - y0;
    x0f = x0;
    x1f = x1;
    y0f = y0;
    y1f = y1;
    aspect = lbl_1_data_298;
    if ((lbl_1_data_290 & mask) != 0) {
        fn_1_E55C(&x0f, &x1f, 640.0f, 17.777779f);
        fn_1_E55C(&y0f, &y1f, 480.0f, 40.0f);
    }
    if ((lbl_1_bss_C8 & mask) != 0) {
        aspect = fn_1_E448(x0f, x1f, &y0f, &y1f);
    }
    Hu3DCameraViewportSet(mask, x0f, y0f, x1f - x0f, y1f - y0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, x0, y0, (u32)wf, (u32)hf);
    fn_1_E37C(mask, aspect);
}

void fn_1_EE7C(s32 mode)
{
    fn_1_F14C(2);
    switch (mode) {
    case 0:
        fn_1_EF7C(1);
        fn_1_F038(lbl_1_rodata_4A0);
        fn_1_EFF4(1);
        fn_1_F014(2);
        break;
    case 1:
        fn_1_EF7C(1);
        fn_1_F038(lbl_1_rodata_4A4);
        fn_1_EFF4(1);
        fn_1_F014(2);
        break;
    case 2:
        fn_1_EF7C(1);
        fn_1_F038(lbl_1_rodata_4A8);
        fn_1_EFF4(1);
        fn_1_F014(14);
        break;
    case 3:
        fn_1_EF7C(0);
        fn_1_F038(lbl_1_rodata_4AC);
        fn_1_EFF4(1);
        fn_1_F014(14);
        break;
    }
}

void fn_1_EF7C(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_data_290 = v;
}

void fn_1_EFB8(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_bss_C8 = v;
}

void fn_1_EFF4(u16 mask)
{
    lbl_1_bss_C8 |= mask;
}

void fn_1_F014(u16 mask)
{
    lbl_1_bss_C8 &= ~mask;
}

void fn_1_F038(f32 v)
{
    lbl_1_data_298 = v;
}

f32 fn_1_F048(f32 h, f32 w)
{
    return (276480.0f * h) / (307200.0f * w);
}

/* Calls fn_1_E6F8 for every cell of the (nx+1) x (ny+1) grid cut by the xs / ys split lines. */
void fn_1_F070(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    u16 mask = 1;
    s32 n = 0;
    s32 i;
    s32 j;

    for (j = 0; j < ny; j++) {
        for (i = 0; i < nx; i++) {
            s32 x0 = xs[i * 2];
            s32 x1 = xs[i * 2 + 1];
            s32 y0 = ys[j * 2];
            s32 y1 = ys[j * 2 + 1];

            fn_1_E6F8(mask, x0, x1, y0, y1);
            if (++n >= 16) {
                return;
            }
            mask <<= 1;
        }
    }
}

void fn_1_F14C(s32 v)
{
    lbl_1_data_294 = v;
}

s32 fn_1_F15C(void)
{
    return lbl_1_data_294;
}

void fn_1_F16C(s32 x)
{
    ZEROV zero = { 0 };

    fn_1_F2BC(&x, &zero.v, 1, 0);
}

void fn_1_F1B0(s32 x)
{
    ZEROV zero = { 0 };

    fn_1_F2BC(&zero.v, &x, 0, 1);
}

void fn_1_F1F4(s32 w, s32 h)
{
    fn_1_F2BC(&w, &h, 1, 1);
}

void fn_1_F22C(s32 *xs, s32 nx)
{
    ZEROV zero = { 0 };

    fn_1_F2BC(xs, &zero.v, nx, 0);
}

void fn_1_F274(s32 *ys, s32 ny)
{
    ZEROV zero = { 0 };

    fn_1_F2BC(&zero.v, ys, 0, ny);
}

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_FDC8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_FDC8(m, (c)->right); \
    } \
    fn_1_10A38(fn_1_10230(m), &(c)->key); \
    fn_1_10A10(fn_1_10228(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_10230(m); \
    fn_1_10228(m); \
    OpDelete(b);

#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_10A0C(m); \
    fn_1_10A08(&m->root); \
    OpDelete(a);

static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

/* Key comparator (std::less<int>). */
static u8 SprLess(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 SprLessV(u8 *self, s32 a, s32 b)
{
    return a < b;
}

static SPRPAIR *SprDeref(SPRITER *it)
{
    return (SPRPAIR *)&it->n->key;
}

/* Splits the 640x480 screen into up to 16 camera viewports around the given x / y cut lines. */
void fn_1_F2BC(s32 *xs, s32 *ys, s32 nx, s32 ny)
{
    s32 xe[32];
    s32 ye[32];
    s32 i;
    s32 *px;
    s32 *py;
    s32 j;
    s32 k;
    s32 half;
    u16 bit;
    s32 rest;
    s32 cnt;

    half = lbl_1_data_294 / 2;
    rest = lbl_1_data_294 - half;
    px = xe;
    py = ye;

    *px++ = 0;
    for (i = 0; i < nx; i++) {
        *px++ = xs[i] - half;
        *px++ = rest + xs[i];
    }
    *px = 640;

    *py++ = 0;
    for (i = 0; i < ny; i++) {
        *py++ = ys[i] - half;
        *py++ = rest + ys[i];
    }
    *py = 480;

    bit = 1;
    cnt = 0;
    for (j = 0; j < ny + 1; j++) {
        for (k = 0; k < nx + 1; k++) {
            s32 y1, y0, x1, x0;
            x0 = xe[k * 2];
            x1 = xe[k * 2 + 1];
            y0 = ye[j * 2];
            y1 = ye[j * 2 + 1];

            fn_1_E6F8(bit, x0, x1, y0, y1);
            if (++cnt >= 16) {
                return;
            }
            bit <<= 1;
        }
    }
}

void fn_1_F488(void)
{
    SPRCACHE *self;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;

    m = lbl_1_bss_D0;
    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_D0 = self;
            base = self;
            fn_1_10234(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_F508(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_FDC8(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
#pragma dont_inline off
void fn_1_F58C(void)
{
    SPRCACHE *t = lbl_1_bss_D0;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_FDC8(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_D0 = NULL;
        }
        OpDelete(m);
    }
}

/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_F628(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pp;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a;
    SPRCACHE *b;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    a = lbl_1_bss_D0;
    b = a;
    m = b;
    fn_1_FCBC(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pp = (SPRPAIR *)&cur.n->key;
        return pp->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&fn_1_FB94(m, &id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}

void fn_1_F6E8(void)
{
    SPRCACHE *self;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;

    m = lbl_1_bss_D0;
    if (m == 0) {
        SPRCACHE *n = OpNew(0x10);
        u8 cmp[2];

        if (n != 0) {
            self = n;

            lbl_1_bss_D0 = self;
            base = self;
            fn_1_10234(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

/* Deletes the sprite cache (map) and clears the global. */
void fn_1_F768(void)
{
    SPRCACHE *t = lbl_1_bss_D0;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_FDC8(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_D0 = NULL;
        }
        OpDelete(m);
    }
}

/* Preloads a list of sprite data numbers. */
#pragma dont_inline off
static ANIMDATA **SprAt(SPRCACHE *m, s32 *key);
static ANIMDATA **SprAt(SPRCACHE *m, s32 *key)
{
    return (ANIMDATA **)&fn_1_FB94(m, key)->val;
}

void fn_1_F804(s32 *ids, s32 count)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    ANIMDATA **vp2;
    s32 *end;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *em;
    SPRNODE **er;
    SPRCACHE *a;
    SPRCACHE *b;
    SPRITER e;
    SPRITER it;
    SPRITER cur;
    s32 k;

    end = ids + count;
    while (ids != end) {
        k = *ids++;
        a = lbl_1_bss_D0;
        b = a;
        m = b;
        m2 = m;
        fn_1_FCBC(&it.n, m2, &k);
        cur = it;
        em = m;
        er = SprRoot(em);
        e.n = (SPRNODE *)er;
        if (cur.n != e.n) {
            (void)SprDeref(&cur);
        } else {
            anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            m3 = m;
            vp2 = SprAt(m3, &k);
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_F8F4(s32 id)
{
    ANIMDATA *anim;
    SPRCACHE *m;
    ANIMDATA *ret;
    SPRPAIR *pp;
    ANIMDATA **vp2;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *e;
    SPRNODE **er;
    SPRCACHE *a;
    SPRCACHE *b;
    SPRITER end;
    SPRITER it;
    SPRITER cur;
    s32 k;

    k = id;
    a = lbl_1_bss_D0;
    b = a;
    m = b;
    m2 = m;
    fn_1_FCBC(&it.n, m2, &k);
    cur = it;
    e = m;
    er = SprRoot(e);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pp = (SPRPAIR *)&cur.n->key;
        ret = pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        vp2 = SprAt(m3, &k);
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

/* Loads one bitmap of a cached sprite into a texture map slot (bmp is clamped to the sprite's range). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_F9D0 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_FCBC(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_FB94(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_FCBC(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_FB94(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_D0;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_D0;
}
inline __anim_entry &__anim_of(const __iterator &p)
{
    return static_cast<__anim_map::node *>(const_cast<__node_base *>(p.position))->value;
}
inline ANIMDATA *readAnim(s32 id)
{
    AnimCache *cache = animCache();
    __iterator position = cache->find(id);
    if (!(position == cache->end())) {
        return __anim_of(position).second;
    }
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, 2));
    (*cache)[id] = anim;
    HuSprAnimLock(anim);
    return anim;
}
extern "C" void fn_1_F9D0(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
SPRCACHE *fn_1_FB18(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_FDC8(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_FB94 {
extern "C" __int_map::node *fn_1_10274(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_FB94(__int_map *self, const s32 &key)
{
    __int_map::node *before = 0;
    __int_map::node *parent = reinterpret_cast<__int_map::node *>(&self->node_root.second());
    __int_map::node *p = static_cast<__int_map::node *>(self->root());
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(key, p->value)) {
            p = static_cast<__int_map::node *>(p->left);
            left = true;
        } else {
            before = parent;
            p = static_cast<__int_map::node *>(p->right);
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(before->value, key)) {
        return fn_1_10274(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_FCBC {
extern "C" __iterator fn_1_FCBC(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_FDC8 {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_10230(Tree *self);
extern "C" void *fn_1_10228(Tree *self);
extern "C" void fn_1_10A38(void *allocator, Element *element);
extern "C" void fn_1_10A10(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_10A0C(Tree *self);
extern "C" void *fn_1_10A08(TreeNode **root);
extern "C" void fn_1_FDC8(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_FDC8(self, node->left);
    }
    if (node->right) {
        fn_1_FDC8(self, node->right);
    }
    fn_1_10A38(fn_1_10230(self), &node->value);
    fn_1_10A10(fn_1_10228(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_10230(self), &node->value);
    deallocateNode(fn_1_10228(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_10A0C(self), &node->value);
    deallocateNode(fn_1_10A08(&self->root), node, 1);
}
extern "C" void fn_1_FDC8(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off

#pragma dont_inline on
void *fn_1_10228(SPRCACHE *m)
{
    return &m->root;
}

void *fn_1_10230(void *a)
{
    return a;
}
#pragma dont_inline reset

void fn_1_10234(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}

static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

#pragma cplusplus on
namespace std {
namespace __fn_1_10274 {
extern "C" char lbl_1_data_2FB[];
extern "C" void fn_1_103DC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_2E0[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_2FB> __map_lbl_1_data_2FB;
extern "C" __map_lbl_1_data_2FB::node *fn_1_10274(__map_lbl_1_data_2FB *self, __map_lbl_1_data_2FB::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_2E0);
    }
    __map_lbl_1_data_2FB::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_103DC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Red-black insert fixup. */
#pragma cplusplus on
namespace std {
namespace __fn_1_103DC {
extern "C" void fn_1_108E4(__node_base *p, __node_base *&root);
extern "C" void fn_1_1081C(__node_base *p, __node_base *&root);
extern "C" void fn_1_103DC(__node_base *p, __node_base *root)
{
    p->set_color(red);
    while (p != root && p->parent->color() == red) {
        if (p->parent == p->parent->parent->left) {
            __node_base *uncle = p->parent->parent->right;
            if (uncle && uncle->color() == red) {
                p->parent->set_color(black);
                uncle->set_color(black);
                p = p->parent->parent;
                p->set_color(red);
            } else {
                if (p == p->parent->right) {
                    p = p->parent;
                    fn_1_108E4(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_1081C(p->parent->parent, root);
            }
        } else {
            __node_base *uncle = p->parent->parent->left;
            if (uncle && uncle->color() == red) {
                p->parent->set_color(black);
                uncle->set_color(black);
                p = p->parent->parent;
                p->set_color(red);
            } else {
                if (p == p->parent->left) {
                    p = p->parent;
                    fn_1_1081C(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_108E4(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Rotate right around x (y = x->left). */
void fn_1_1081C(SPRNODE *x, SPRNODE **root)
{
    SPRNODE *y = x->left;

    if (*root == x) {
        *root = y;
    }
    x->left = y->right;
    if (y->right != 0) {
        u32 *pf = &y->right->parent;

        *pf = (u32)x | (*pf & 1);
    }
    y->parent = (x->parent & ~1) | (y->parent & 1);
    {
        SPRNODE *p1 = SPR_PARR(x);

        if (x == p1->left) {
            SPRNODE *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            SPRNODE *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->right = x;
    x->parent = (u32)y | (x->parent & 1);
}

/* Rotate left around x (y = x->right). */
void fn_1_108E4(SPRNODE *x, SPRNODE **root)
{
    SPRNODE *y = x->right;

    if (*root == x) {
        *root = y;
    }
    x->right = y->left;
    if (y->left != 0) {
        u32 *pf = &y->left->parent;

        *pf = (u32)x | (*pf & 1);
    }
    y->parent = (x->parent & ~1) | (y->parent & 1);
    {
        SPRNODE *p1 = SPR_PARR(x);

        if (x == p1->left) {
            SPRNODE *p2 = SPR_PARR(x);

            p2->left = y;
        } else {
            SPRNODE *p3 = SPR_PARR(x);

            p3->right = y;
        }
    }
    y->left = x;
    x->parent = (u32)y | (x->parent & 1);
}

#pragma dont_inline on
/* Sprite cache destructor: clears the global. */
SPRCACHE *fn_1_109AC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        lbl_1_bss_D0 = NULL;
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

void fn_1_10A08(void *a)
{
}

void fn_1_10A0C(void *a)
{
}

/* operator delete(allocator, ptr). */
void fn_1_10A10(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

void fn_1_10A38(void *alloc, void *p)
{
}
#pragma dont_inline reset

/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_10A3C(s32 size)
{
    void *p;

    switch (lbl_1_rodata_510) {
        case 0:
            p = HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
            break;
        case 1:
        default:
            p = HuMemDirectMallocNum(HEAP_DATA, size, 0x10000000);
            break;
    }
    return p;
}

void fn_1_10AC0(void)
{
    if (lbl_1_bss_D8 == 0) {
        s32 size = lbl_1_rodata_10;
        void *mem;

        switch (lbl_1_rodata_510) {
            case 0:
                mem = HuMemDirectMallocNum(HEAP_SYSTEM, size, 0x10000000);
                break;
            case 1:
            default:
                mem = HuMemDirectMallocNum(HEAP_DATA, size, 0x10000000);
                break;
        }
        {
            void *m2;
            void *m1 = mem;

            m2 = m1;
            lbl_1_bss_D8 = fn_1_10FB8(m2, size);
        }
    }
}

void fn_1_10B8C(void *object, void *dtor, void **regmem)
{
    regmem[0] = lbl_1_bss_E0;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_E0 = regmem;
}

void fn_1_10BB4(void)
{
    void **chain;

    while ((chain = lbl_1_bss_E0) != 0) {
        lbl_1_bss_E0 = chain[0];
        ((void (*)(void *, s32))chain[1])(chain[2], -1);
    }
}

/* Delegate tests with conditional returns. */
#pragma dont_inline on
asm u8 fn_1_10C14(M741DELEGATE *m)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 4(r3)
    lwz r7, 8(r3)
    li r3, 1
    cmpwi r5, 0
    cmpwi cr6, r6, 0
    cmpwi cr7, r7, 0
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}

asm u8 fn_1_10C44(M741DELEGATE *a, M741DELEGATE *b)
{
    nofralloc
    lwz r5, 0(r3)
    lwz r6, 0(r4)
    lwz r7, 4(r3)
    lwz r8, 4(r4)
    lwz r9, 8(r3)
    lwz r10, 8(r4)
    li r3, 1
    cmpw r5, r6
    cmpw cr6, r7, r8
    cmpw cr7, r9, r10
    bnelr
    bnelr cr6
    bnelr cr7
    li r3, 0
    blr
}
#pragma dont_inline reset

M741DELEGATE *fn_1_10D38(s32 adj, M741DELEGATE *src, M741DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

/* Member call thunks. */
asm void fn_1_10C80(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r3, r3, r0
    blt lbl_F060
    lwzx r12, r3, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r3, r3, r0
lbl_F060:
    mtctr r12
    bctr
}

asm void fn_1_10CB4(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    cmpwi r11, 0
    add r4, r4, r0
    blt lbl_F094
    lwzx r12, r4, r12
    add r12, r12, r11
    lwz r0, 4(r12)
    lwz r12, 0(r12)
    add r4, r4, r0
lbl_F094:
    mtctr r12
    bctr
}

asm void __ptmf_scall(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r3, r3, r0
    cmpwi r11, 0
    blt lbl_10D08
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_10D08:
    mtctr r12
    bctr
}

asm void fn_1_10D10(void)
{
    nofralloc
    lwz r0, 0(r12)
    lwz r11, 4(r12)
    lwz r12, 8(r12)
    add r4, r4, r0
    cmpwi r11, 0
    blt lbl_F0E4
    lwzx r12, r4, r12
    lwzx r12, r12, r11
lbl_F0E4:
    mtctr r12
    bctr
}

#pragma dont_inline on
void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_D8 == 0) {
        fn_1_10AC0();
    }
    p = fn_1_111A8(lbl_1_bss_D8, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_318, lbl_1_data_324, 0x20);
    return p;
}

void *OpNewArr(u32 size)
{
    void *p;

    if (lbl_1_bss_D8 == 0) {
        fn_1_10AC0();
    }
    p = fn_1_111A8(lbl_1_bss_D8, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_318, lbl_1_data_324, 0x20);
    return p;
}

void OpDelete(void *ptr)
{
    lbl_1_bss_D8 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_32C, lbl_1_data_324, 0x26);
    fn_1_11008(lbl_1_bss_D8, ptr);
}

void OpDeleteArr(void *ptr)
{
    lbl_1_bss_D8 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_32C, lbl_1_data_324, 0x26);
    fn_1_11008(lbl_1_bss_D8, ptr);
}
#pragma dont_inline reset


#pragma dont_inline on
void *fn_1_10F24(OPHEAP *h, HEAPBLK *blk, s32 size)
{
    s32 rem;
    HEAPBLK *nb;

    if (blk == 0) {
        return NULL;
    }
    rem = blk->size - size;
    if (rem < 0x20) {
        blk->size = -blk->size;
        return (u8 *)blk + 0x20;
    }
    nb = (HEAPBLK *)((u8 *)blk + size);
    nb->prev = blk->prev;
    nb->next = blk;
    blk->prev->next = nb;
    blk->prev = nb;
    blk->size = -size;
    nb->size = rem;
    nb->nextFree = h->freeHead;
    h->freeHead = nb;
    h->count++;
    return (u8 *)blk + 0x20;
}

#pragma dont_inline reset
OPHEAP *fn_1_10FB8(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_11130(h, (u8 *)h + 0xC, size);
    return h;
}

void fn_1_11008(OPHEAP *h, void *p)
{
    HEAPBLK *blk;
    HEAPBLK *prev;
    HEAPBLK *next;
    HEAPBLK *t;

    if (p == 0) {
        return;
    }
    t = (HEAPBLK *)((u8 *)p - 0x20);
    blk = t;
    blk->size = -blk->size;
    blk->nextFree = h->freeHead;
    h->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        prev->prev->next = blk;
        fn_1_110EC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_110EC(h, blk);
    }
}

void fn_1_110EC(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_11130(OPHEAP *h, void *base0, s32 size)
{
    void *volatile base = base0;
    HEAPBLK *volatile blk = (HEAPBLK *)(((u32)base + 0x1F) & ~0x1F);

    size -= (u32)blk - (u32)base;
    size &= ~0x1F;
    h->freeHead = blk;
    h->count = 1;
    h->last = blk;
    blk->prev = blk;
    blk->next = blk;
    blk->size = size;
    blk->nextFree = NULL;
}

void *fn_1_111A8(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_10F24(h, fn_1_11210(h, n), n);
}

HEAPBLK *fn_1_11210(OPHEAP *h, s32 size)
{
    HEAPBLK **link = &h->freeHead;

    while (*link != 0) {
        HEAPBLK *b = *link;

        if ((u32)b->size >= (u32)size) {
            *link = b->nextFree;
            return b;
        }
        link = &b->nextFree;
    }
    return NULL;
}

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
#pragma dont_inline on


#pragma dont_inline reset
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_11268(M741LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1164C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off

void fn_1_1132C(M741LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1164C(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

void fn_1_11584(M741LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

void fn_1_115F0(M741LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_1164C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_1164C(M741LOOK *look, Vec *x, Vec *y, Vec *z)
{
    Mtx m;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    x->x = m[0][0];
    x->y = m[0][1];
    x->z = m[0][2];
    y->x = m[1][0];
    y->y = m[1][1];
    y->z = m[1][2];
    z->x = m[2][0];
    z->y = m[2][1];
    z->z = m[2][2];
}


#pragma dont_inline on
void fn_1_116F4(M741LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

#pragma dont_inline reset
void fn_1_11748(M741LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_117B0(look, &d);
}

void fn_1_117B0(M741LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}


#pragma dont_inline on
void fn_1_11804(M741LOOK *p)
{
    p->up.x = lbl_1_rodata_5A8;
    p->up.y = lbl_1_rodata_5AC;
    p->up.z = lbl_1_rodata_5A8;
    p->pos.x = lbl_1_rodata_5A8;
    p->pos.y = lbl_1_rodata_5A8;
    p->pos.z = lbl_1_rodata_5B0;
    p->target.x = lbl_1_rodata_5A8;
    p->target.y = lbl_1_rodata_5A8;
    p->target.z = lbl_1_rodata_5A8;
}

#pragma dont_inline reset
void fn_1_11898(M741LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_11904(M741LOOK *look, Vec *a, Vec *b, f32 t)
{
    Vec q;
    Vec p;
    Vec d;

    PSVECScale(a, &q, 1.0f - t);
    PSVECScale(b, &p, t);
    PSVECAdd(&q, &p, &p);
    PSVECSubtract(&p, &look->pos, &d);
    look->pos.x = p.x;
    look->pos.y = p.y;
    look->pos.z = p.z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_119BC(M741CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_119FC(M741CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}

void fn_1_11A3C(M741LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

/* Fits the look so that all spheres in list are visible in viewport b. Returns the required scale. */
f32 fn_1_11A74(M741LOOK *look, void *b, M741VEC *list)
{
    M741SOLVE s;
    M741SOLVE *sp = &s;
    M741VEC *va = &sp->a;
    M741VEC *va2 = va;
    M741VEC *vb;
    M741VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_11E68(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_13A58(&s.a, 0);
    return res;
}

M741SOLVE *fn_1_11B40(M741SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_13A58(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

M741INTVEC *fn_1_11C0C(M741INTVEC *thisP, s16 del)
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

M741INTVEC *fn_1_11CA0(M741INTVEC *thisP, s16 del)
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

f32 fn_1_11D2C(M741LOOK *look, void *b, void *target)
{
    M741SOLVE s;
    M741VEC list;
    M741VEC *lp = &list;
    M741VEC *lp2;
    M741SOLVE *sp;
    M741VEC *va;
    M741VEC *va2;
    M741VEC *vb;
    M741VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_12C00(lp2, 1, (s32 *)&target);
    sp = &s;
    va = &sp->a;
    va2 = va;
    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_11E68(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        OpDelete(d);
    }
    fn_1_13A58(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        OpDelete(d2);
    }
    return ret;
}

void fn_1_11E68(M741SOLVE *s, M741LOOK *look, M741VPORT *vp, M741VEC *arr)
{
    if (fn_1_11EF8(s, look, arr) > 0) {
        fn_1_120C0(s, vp);
        fn_1_12260(s);
        fn_1_12538(s);
        fn_1_1260C(s, vp);
        fn_1_1291C(s, look);
    }
}

/* Transforms the spheres into view space (solver->mtx) and stores centers / radii. Returns the sphere count. */
s32 fn_1_11EF8(M741SOLVE *s, M741LOOK *look, M741VEC *arr)
{
    f32 r;
    M741SPHERE **volatile ptmp;
    Vec *volatile dstA;
    f32 *volatile dstB;
    s32 volatile ccount;
    void *volatile dstv;
    void *volatile srcv;
    void *volatile dstw;
    void *volatile srcw;
    s32 n;
    s32 cnt;
    s32 i;
    M741SPHERE *sp;
    M741SPHERE ***pd;
    M741SPHERE **pp;
    Vec **pa;
    f32 **pb;
    Vec **pa1;
    Vec **pa2;
    Vec **pa3;
    Vec **pa4;
    f32 rr;

    n = arr->count;
    cnt = n;
    if (cnt <= 0) {
        return 0;
    }
    C_MTXLookAt(s->mtx, &look->pos, &look->up, &look->target);
    fn_1_139FC(&s->a);
    s->b.count = 0;
    fn_1_137D8(&s->a, cnt);
    fn_1_130B0(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M741SPHERE ***)&arr->data;
        ptmp = (M741SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_5F4) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_131E4(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        VecInsert((M741INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
    }
    ccount = s->a.count;
    cnt = ccount;
    if (cnt <= 0) {
        return 0;
    }
    if (cnt > 1) {
        pa1 = (Vec **)&s->a.data;
        dstv = *pa1;
        pa2 = (Vec **)&s->a.data;
        srcv = *pa2;
        PSMTXMultVecArraySR(s->mtx, srcv, dstv, cnt);
    } else {
        pa3 = (Vec **)&s->a.data;
        dstw = *pa3;
        pa4 = (Vec **)&s->a.data;
        srcw = *pa4;
        PSMTXMultVecSR(s->mtx, srcw, dstw);
    }
    return cnt;
}

static f32 M741_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M741_Min2(f32 a, f32 b)
{
    return M741_Min1(a, b);
}

static f32 M741_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M741_Max2(f32 a, f32 b)
{
    return M741_Max1(a, b);
}

/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_120C0 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_5F8; /* one half */
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
struct CameraPerspective {
    f32 width;
    f32 height;
    f32 marginLeft;
    f32 marginRight;
    f32 marginTop;
    f32 marginBottom;
    f32 fovRadians;
};
template <class T> struct CameraList {
    u32 capacity;
    u32 count;
    T *data;
    u32 size() const { return count; }
    T *&storage_ref() { return data; }
    T &operator[](u32 index) { return storage_ref()[index]; }
};
/* The library keeps vectors of words in one shared class. */
struct FloatList {
    CameraList<u32> words;
    f32 &operator[](u32 index) { return reinterpret_cast<f32 &>(words[index]); }
};
struct CameraFitter {
    f32 distance;
    f32 view[3][4];
    CameraList<__vec3> centers;
    FloatList radii;
    f32 targetDepth;
    f32 aspect;
    f32 halfFovTangent;
    f32 horizontalSlope;
    f32 verticalSlope;
};
extern "C" void fn_1_120C0(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_5F8);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Bounding box of all spheres at their depth, in view space. */
#pragma optimization_level 0
#pragma optimization_level reset

#pragma cplusplus on
namespace std {
namespace __fn_1_12260 {
struct Vec3 {
    f32 x;
    f32 y;
    f32 z;
};
template <class T> struct __span {
    u32 capacity;
    u32 size_;
    T *data;
    T *&storage() { return data; }
    u32 size() const { return size_; }
    T &operator[](u32 index) { return storage()[index]; }
};
struct __float_span : __span<u32> {
    f32 &operator[](u32 index) { return reinterpret_cast<f32 &>(__span<u32>::operator[](index)); }
};
struct CameraFitter {
    f32 distance;
    f32 view[3][4];
    __span<Vec3> centers;
    __float_span radii;
    f32 targetDepth;
    f32 aspect;
    f32 halfFovTangent;
    f32 horizontalSlope;
    f32 verticalSlope;
    f32 left;
    f32 right;
    f32 top;
    f32 bottom;
};
template <class T> inline T cameraMin(T first, T second) { return first < second ? first : second; }
template <class T> inline T cameraMax(T first, T second) { return first > second ? first : second; }
extern "C" void fn_1_12260(CameraFitter *self)
{
    s32 centerCount = self->centers.size();
    self->left = self->centers[0].x;
    self->right = self->centers[0].x;
    self->top = self->centers[0].y;
    self->bottom = self->centers[0].y;
    for (s32 index = 0; index < centerCount; ++index) {
        Vec3 &center = self->centers[index];
        f32 depth = center.z - self->targetDepth;
        if (!(depth < 0.0f)) {
            f32 horizontalRadius = self->horizontalSlope * depth + self->radii[index];
            f32 verticalRadius = self->verticalSlope * depth + self->radii[index];
            self->left = cameraMin(self->left, center.x - horizontalRadius);
            self->right = cameraMax(self->right, center.x + horizontalRadius);
            self->top = cameraMax(self->top, center.y + verticalRadius);
            self->bottom = cameraMin(self->bottom, center.y - verticalRadius);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma optimization_level 0
#pragma optimization_level reset

/* Required scale in x and y; the result is the larger one. */
void fn_1_12538(M741SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M741_Max2(s->sx, s->sy);
}

static f32 M741_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_1260C(M741SOLVE *s, M741VPORT *vp)
{
    f32 *ml = &vp->mLeft;
    f32 *mr = &vp->mRight;
    f32 *mt = &vp->mTop;
    f32 *mb = &vp->mBottom;
    f32 mx = vp->w - (*ml + *mr);
    f32 my = vp->h - (*mt + *mb);

    if (s->sx > s->sy) {
        f32 extra;
        f32 k;

        s->sx = s->xmax - s->xmin;
        s->sy = s->sx * (my / mx);
        extra = s->sy - (s->ymax - s->ymin);
        k = M741_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M741_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
}

/* Camera target / position from the fitted box, rotated back to world space. */
void fn_1_1291C(M741SOLVE *s, M741LOOK *look)
{
    look->target.x = (s->xmin + s->xmax) / 2;
    look->target.y = (s->ymax + s->ymin) / 2;
    look->target.z = s->zmin;
    look->pos.x = look->target.x;
    look->pos.y = look->target.y;
    look->pos.z = look->target.z + s->result;
    PSMTXTranspose(s->mtx, s->mtx);
    PSMTXMultVecSR(s->mtx, &look->target, &look->target);
    PSMTXMultVecSR(s->mtx, &look->pos, &look->pos);
}

void fn_1_129E4(M741VPORT *v)
{
    v->w = lbl_1_rodata_608;
    v->h = lbl_1_rodata_60C;
    v->mLeft = lbl_1_rodata_610;
    v->mRight = lbl_1_rodata_610;
    v->mTop = lbl_1_rodata_614;
    v->mBottom = lbl_1_rodata_614;
    v->fov = lbl_1_rodata_618;
    v->biasX = lbl_1_rodata_5F8;
    v->biasY = lbl_1_rodata_5F8;
}

void fn_1_12A78(M741VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_61C * v->fov, near, far, v->w / v->h);
}

void fn_1_12AF0(M741VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_620 * v->fov;
}

void *fn_1_12B48(M741VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_13A58(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_12BA8(M741VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_13A58(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

static u32 VecAllocMax(void)
{
    return 0x3FFFFFFF;
}

static u32 VecMaxSize2(M741INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M741INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M741INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M741INTVEC *vec)
{
    s32 **p = &vec->data;

    return *p + vec->count;
}

static s32 *VecCopyBackward(s32 *first, s32 *last, s32 *result)
{
    while (last > first) {
        last--;
        result--;
        *result = *last;
    }
    return result;
}

static void VecFill(s32 *dst, s32 n, s32 *val)
{
    while (n != 0) {
        *dst = *val;
        dst++;
        n--;
    }
}

#pragma cplusplus on
namespace std {
namespace __fn_1_12C00 {
extern "C" char lbl_1_data_355[];
extern "C" char lbl_1_data_340[];
extern "C" void fn_1_12C00(__vector<u32, lbl_1_data_355> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_340);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        u32 *out;
        u32 remaining = count;
        out = self->storage_ref();
        for (; remaining != 0; ++out, --remaining) {
            *out = value;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void VecInsert(M741INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
{
    u32 cap;
    s32 *vl;
    s32 *old;
    s32 *end;
    s32 *src;
    s32 *src2;
    u32 max;
    s32 idx;
    s32 *dst;
    s32 *fill;
    s32 *d;
    s32 *d2;
    u32 k;
    volatile u32 elemsAfter;
    volatile u32 newCount;
    s32 **volatile apd;
    M741INTVEC *volatile av;
    s32 *volatile ap2;
    s32 *volatile ap;
    volatile u32 kk;
    s32 *volatile nd;
    s32 *volatile oldEnd;
    s32 *volatile nd2;
    s32 *volatile bs;
    s32 *volatile bd;

    if (n == 0) {
        return;
    }
    {
        M741INTVEC *volatile vt = vec;
        volatile u32 m1 = 0x3FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    {
        M741INTVEC *volatile cv = vec;
        volatile u32 vcap = cv->unk0;

        if (vec->count + n <= vcap) {
            {
                s32 **volatile epd = &vec->data;
                s32 *volatile ev = *epd + vec->count;

                end = ev;
            }
            elemsAfter = end - pos;
            vl = val;
            if (end - (elemsAfter - n) <= vl && vl < end) {
                vl += n;
            }
            if (elemsAfter != 0) {
                bd = end + n;
                bs = end;
                while (bs > pos) {
                    *--bd = *--bs;
                }
            }
            k = n;
            dst = pos;
            while (k != 0) {
                *dst = *vl;
                dst++;
                k--;
            }
            vec->count += n;
            return;
        }
    }
    {
        s32 **volatile bpd = &vec->data;
        s32 *volatile bv = *bpd;

        idx = pos - bv;
    }
    {
        s32 **volatile opd = &vec->data;

        old = *opd;
    }
    newCount = vec->count + n;
    {
        M741INTVEC *volatile ca = vec;
        M741INTVEC *volatile cb;
        volatile u32 ct;

        if ((u32)ca->unk0 != 0) {
            cb = vec;
            ct = cb->unk0;
        } else {
            ct = 1;
        }
        cap = ct;
    }
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    apd = &vec->data;
    {
        M741INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = OpNew(cap * 4);
    if (ap == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    ap2 = ap;
    *apd = ap2;
    kk = n;
    {
        s32 **volatile fpd = &vec->data;

        fill = *fpd + idx;
    }
    while (kk != 0) {
        *fill = *val;
        fill++;
        kk--;
    }
    if (old != 0) {
        {
            s32 **volatile pd = &vec->data;

            nd = *pd;
        }
        d = nd;
        for (src = old; src < old + idx;) {
            *d = *src;
            src++;
            d++;
        }
        {
            s32 **volatile pd2 = &vec->data;

            nd2 = *pd2 + idx + n;
        }
        oldEnd = old + vec->count;
        d2 = nd2;
        for (src2 = old + idx; src2 < oldEnd;) {
            *d2 = *src2;
            src2++;
            d2++;
        }
        OpDelete(old);
    }
    vec->count = newCount;
    {
        M741INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

/* vector<float>::reserve */
#pragma cplusplus on
namespace std {
namespace __fn_1_130B0 {
extern "C" char lbl_1_data_355[];
extern "C" char lbl_1_data_38C[];
extern "C" void fn_1_130B0(__vector<u32, lbl_1_data_355> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_38C);
    }
    u32 *old = self->storage_ref();
    self->storage_ref() = self->allocator_ref().allocate(count);
    if (old) {
        copy(old, old + self->size_, self->storage_ref());
        self->allocator_ref().deallocate(old, self->capacity_ref());
    }
    self->capacity_ref() = count;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<Vec>::insert(pos, n, val) */
#pragma cplusplus on
namespace std {
namespace __fn_1_131E4 {
extern "C" char lbl_1_data_355[];
extern "C" char lbl_1_data_36F[];
extern "C" void fn_1_131E4(__vector<__vec3, lbl_1_data_355> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_36F);
        }
        if (self->size_ + count <= self->capacity()) {
            __vec3 *last = self->end();
            u32 tail = last - position;
            const __vec3 *source = &value;
            if (count > tail) {
                __vec3 *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                __vec3 *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                __vec3 *in = last - count;
                __vec3 *out = last;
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
            __vector<__vec3, lbl_1_data_355> temporary(self->allocator_ref());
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
            __vec3 *out = temporary.storage_ref();
            __vec3 *in = self->begin();
            __vec3 *last = self->end();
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
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<Vec>::reserve */
#pragma cplusplus on
namespace std {
namespace __fn_1_137D8 {
extern "C" char lbl_1_data_355[];
extern "C" char lbl_1_data_38C[];
extern "C" void fn_1_137D8(__vector<__vec3, lbl_1_data_355> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_38C);
        }
        __vector<__vec3, lbl_1_data_355> temporary(self->allocator_ref());
        temporary.data_ = temporary.allocator_ref().allocate(count);
        temporary.capacity_ref() = count;
        __vec3 *out = temporary.storage_ref();
        __vec3 *first = self->begin();
        __vec3 *last = self->end();
        while (first < last) {
            temporary.allocator_ref().construct(out, *first);
            ++first;
            ++out;
            ++temporary.size_;
        }
        temporary.swap(*self);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* ----- vector<Vec> / vector<float> helpers of the camera solver ----- */

static Vec *M741_VecDtor(Vec *x)
{
    return x;
}

/* vector<Vec>::clear */
#pragma cplusplus on
namespace std {
namespace __fn_1_139FC {
extern "C" void fn_1_139FC(__vector<__vec3> *self)
{
    __vec3 *first = self->storage_ref();
    __vec3 *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* vector<Vec> dtor */
#pragma cplusplus on
namespace std {
namespace __fn_1_13A58 {
extern "C" __vector<__vec3> *fn_1_13A58(__vector<__vec3> *self, s16 flags)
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


#pragma dont_inline on
/* Pose to look: up vector from the quaternion matrix column 1, target = position minus column 2. */
void fn_1_13AFC(M741LOOK *look, M741POSE *pose)
{
    Mtx m;

    PSMTXQuat(m, &pose->q);
    look->up.x = m[0][1];
    look->up.y = m[1][1];
    look->up.z = m[2][1];
    look->pos.x = pose->pos.x;
    look->pos.y = pose->pos.y;
    look->pos.z = pose->pos.z;
    look->target.x = pose->pos.x - m[0][2];
    look->target.y = pose->pos.y - m[1][2];
    look->target.z = pose->pos.z - m[2][2];
}

#pragma dont_inline reset
void fn_1_13B9C(M741LOOK *look, M741POSE *pose)
{
    Mtx m;

    fn_1_116F4(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

/* Interpolates two poses (slerp of the orientation, lerp of the position) into a look. */
void fn_1_13C00(M741LOOK *out, M741POSE *a, M741POSE *b, f32 t)
{
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_664 - t);
    PSVECScale(&b->pos, &s2, t);
    PSVECAdd(&s1, &s2, &p);
    PSMTXQuat(m, &q);
    out->up.x = m[0][1];
    out->up.y = m[1][1];
    out->up.z = m[2][1];
    out->pos.x = p.x;
    out->pos.y = p.y;
    out->pos.z = p.z;
    out->target.x = p.x - m[0][2];
    out->target.y = p.y - m[1][2];
    out->target.z = p.z - m[2][2];
}

static void M741_BlendLook(M741LOOK *out, M741POSE *a, M741POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_664 - t);
    PSVECScale(&b->pos, &s2, t);
    PSVECAdd(&s1, &s2, &p);
    PSMTXQuat(m, &q);
    out->up.x = m[0][1];
    out->up.y = m[1][1];
    out->up.z = m[2][1];
    out->pos.x = p.x;
    out->pos.y = p.y;
    out->pos.z = p.z;
    out->target.x = p.x - m[0][2];
    out->target.y = p.y - m[1][2];
    out->target.z = p.z - m[2][2];
}

/* Blends two looks. */
void fn_1_13D10(M741LOOK *out, M741LOOK *a, M741LOOK *b, f32 t)
{
    M741POSE pa;
    M741POSE pb;

    fn_1_13B9C(a, &pa);
    fn_1_13B9C(b, &pb);
    M741_BlendLook(out, &pa, &pb, t);
}

M741FOCUS *fn_1_13E80(M741FOCUS *p, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    fn_1_142E8((u8 *)p);
    p->w = lbl_1_rodata_668;
    return p;
}

M741FOCUS *fn_1_13EF8(M741FOCUS *p, M741FOCUS *src)
{
    fn_1_1406C(p, src);
    fn_1_142E8((u8 *)p);
    return p;
}

M741FOCUS *fn_1_13F3C(M741FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    p->w = ((f32 *)pos)[3];
    fn_1_142E8((u8 *)p);
    return p;
}

M741FOCUS *fn_1_13FD0(M741FOCUS *p, Vec *pos, s32 v)
{
    p->val = v;
    p->flagA = 1;
    p->flagB = 1;
    p->pos.x = pos->x;
    p->pos.y = pos->y;
    p->pos.z = pos->z;
    fn_1_142E8((u8 *)p);
    p->w = lbl_1_rodata_668;
    return p;
}

void fn_1_1406C(M741FOCUS *dst, M741FOCUS *src)
{
    dst->pos.x = src->pos.x;
    dst->pos.y = src->pos.y;
    dst->pos.z = src->pos.z;
    dst->w = src->w;
    dst->val = src->val;
    dst->flagA = (u8)src->flagA;
    dst->flagB = (u8)src->flagB;
}

void fn_1_140D4(f32 *dst, f32 *src)
{
    dst[0] = src[0];
    dst[1] = src[1];
    dst[2] = src[2];
    dst[3] = src[3];
}

void fn_1_140F8(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}

void *fn_1_14114(void *p, s16 del)
{
    if (p != 0) {
        fn_1_14308(p);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

/* Appends every focus node whose value equals id to the vector. */
void fn_1_14168(M741INTVEC *vec, s32 id)
{
    M741FOCUS *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_E8;
    while (n != 0) {
        if (n->flagA && n->val == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}

/* Appends every focus node of the second flag whose value equals id to the vector. */
void fn_1_14228(M741INTVEC *vec, s32 id)
{
    M741FOCUS *n;
    s32 **pd;
    s32 *end;

    n = lbl_1_bss_E8;
    while (n != 0) {
        if (n->flagB && n->val == id) {
            pd = &vec->data;
            end = *pd + vec->count;
            VecInsert(vec, end, 1, (s32 *)&n);
        }
        n = n->next;
    }
}

void fn_1_142E8(u8 *p)
{
    *(void **)(p + 0x18) = lbl_1_bss_E8;
    lbl_1_bss_E8 = p;
}

void fn_1_14308(M741FOCUS *p)
{
    M741FOCUS **link = (M741FOCUS **)&lbl_1_bss_E8;

    while (*link != p) {
        link = &(*link)->next;
    }
    *link = p->next;
}

void fn_1_14344(M741FOCUS *f, s32 v)
{
    f->val = v;
}

void fn_1_14354(M741FOCUS *f)
{
    f->flagA = 0;
}

void fn_1_14368(void *a0)
{
    ((M741FOCUS *)a0)->flagA = 1;
}

void fn_1_1437C(M741FOCUS *f)
{
    f->flagB = 0;
}

void fn_1_14390(M741FOCUS *f)
{
    f->flagB = 1;
}

M741CAMMOTION *fn_1_143A4(M741CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1B060((M741OBJ *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_3E8;
    thisP->vtbl = lbl_1_data_3E8 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_144CC(thisP, bit);
    fn_1_1F678((M741MODEL *)thisP, 0x40000002);
    return thisP;
}

M741CAMMOTION *fn_1_1443C(M741CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_3E8;
        thisP->vtbl = lbl_1_data_3E8 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1B13C(thisP->base, 0);
        if (thisP != 0) {
            fn_1_1F630((M741MODEL *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void fn_1_144CC(M741CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_1F630((M741MODEL *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_1FA0C((M741MODEL *)thisP, 0);
    fn_1_207D4((M741MODEL *)thisP, lbl_1_rodata_670, 1);
}

typedef struct M745ModelRec_s {
    /* 0x00 */ s16 model;
} M741MODELREC;

void fn_1_14558(M741CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_14608(thisP)) {
        m = (s16)(s32)((M741MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_145B4(M741CAMMOTION *thisP)
{
    if ((u8)fn_1_14608(thisP)) {
        s16 m = (s16)(s32)((M741MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_14608(M741CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

f32 fn_1_1463C(M741CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_674;
    }
    return fn_1_2064C((M741MODEL *)thisP) / fn_1_20738((M741MODEL *)thisP);
}

void fn_1_146B4(M741CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_2097C((M741MODEL *)thisP)) {
        fn_1_1F630((M741MODEL *)thisP, -1);
    }
}

asm void fn_1_14714(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_146B4
}

asm void fn_1_1471C(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_1443C
}

M741MODEL *fn_1_14724(M741MODEL *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1F630((M741MODEL *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
M741CHAR *fn_1_1477C(M741CHAR *c, s32 id, s32 arg)
{
    fn_1_1F3B8((M741MODEL *)c, id, arg);
    c->id = id;
    {
        M741VEC *m1 = &c->motions;
        M741VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    CharMotionDataClose((s16)c->id);
    return c;
}

#pragma dont_inline reset
void *fn_1_14808(M741VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1584C(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_14868(M741VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1584C(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

M741CHAR *fn_1_148C0(M741CHAR *c)
{
    M741CHAR *self = c;

    self->model = -1;
    c->id = -1;
    {
        M741VEC *m1 = &c->motions;
        M741VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return c;
}

#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_14918 {
typedef pair<u32, s16> MotionRecord;
template <class T> struct RecordList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &back() { return *(storage_ref() + count - 1); }
    void push_back(const T &value);
};
template <class T, class Second> struct RecordTest {
    u8 (*test)(const T &, Second);
    explicit RecordTest(u8 (*function)(const T &, Second)) : test(function) {}
    u8 operator()(const T &first, Second second) const { return test(first, second); }
};
template <class T, class Second> inline RecordTest<T, Second> record_test(u8 (*function)(const T &, Second))
{
    return RecordTest<T, Second>(function);
}
template <class T, class Second> struct BoundTest {
    RecordTest<T, Second> op;
    Second value;
    BoundTest(const RecordTest<T, Second> &operation, const Second second) : op(operation), value(second) {}
    u8 operator()(const T &first) const { return op(first, value); }
};
template <class T, class Second, class V>
inline BoundTest<T, Second> bind_second(const RecordTest<T, Second> &operation, const V &second)
{
    return BoundTest<T, Second>(operation, second);
}
template <class I, class Predicate> inline I find_if(I first, I last, Predicate predicate)
{
    for (; first != last && !predicate(*first); ++first) {
    }
    return first;
}
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
template <class First, class Second, class Result> class binder1st {
public:
    pointer_to_binary_function<First, Second, Result> op;
    First value;
    binder1st(const pointer_to_binary_function<First, Second, Result> &operation, const First first)
        : op(operation), value(first) {}
};
template <class First, class Second, class Result, class T>
inline binder1st<First, Second, Result> bind1st(
    const pointer_to_binary_function<First, Second, Result> &operation, const T &first)
{
    return binder1st<First, Second, Result>(operation, first);
}
typedef binder1st<s16, u32, void> MotionCleanup;
extern "C" void fn_1_1519C(MotionRecord *first, MotionRecord *last, MotionCleanup cleanup);
extern "C" void fn_1_1584C(RecordList<MotionRecord> *self, s16 mode);
extern "C" void fn_1_1F630(void *self, s16 mode);
extern "C" void CharMotionKill(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
extern "C" MotionOwner *fn_1_14918(MotionOwner *self, s16 mode)
{
    if (self) {
        fn_1_1519C(self->motions.begin(), self->motions.end(), bind1st(ptr_fun(CharMotionKill), self->charNo));
        CharMotionDataClose(self->charNo);
        if (&self->motions) {
            if (&self->motions) {
                fn_1_1584C(&self->motions, 0);
            }
        }
        if (self) {
            if (self) {
                fn_1_1F630(self, -1);
            }
        }
        if (mode > 0) {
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

void fn_1_14A2C(M741CHAR *c, s16 del, s32 id)
{
    fn_1_1F630((M741MODEL *)c, del);
    c->id = id;
}

void fn_1_14A70(M741CHAR *c, u32 key)
{
    void **pd;
    s16 mot;
    u32 k2;
    s16 m2;
    M741MOTENT *pos;
    M741MOTENT ent;

    mot = CharMotionCreate((s16)c->id, key);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M741MOTENT *)*pd + c->motions.count;
    fn_1_15214((M741VEC *)&c->motions, (M741MOTENT *)pos, 1, (M741MOTENT *)&ent);
    CharMotionDataClose((s16)c->id);
}

void fn_1_14B00(M741CHAR *c, void *keys, s32 n)
{
    u32 *p;
    u32 key;
    void **pd;
    u32 *end;
    s16 mot;
    u32 k2;
    s16 m2;
    M741MOTENT *pos;
    M741MOTENT ent;

    end = (u32 *)keys + n;
    for (p = keys; p != end; p++) {
        key = *p;
        mot = CharMotionCreate((s16)c->id, key);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M741MOTENT *)*pd + c->motions.count;
        fn_1_15214((M741VEC *)&c->motions, (M741MOTENT *)pos, 1, (M741MOTENT *)&ent);
        CharMotionDataClose((s16)c->id);
    }
}

void fn_1_14BB8(M741CHAR *c, u32 key, u32 attr)
{
    s16 mot;
    s16 t;
    s16 cur;
    u32 setBits;
    u32 resetBits;

    if (CharMotionEndCheck((s16)c->id)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->model;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_15008(c, key);
    if (mot != cur) {
        CharMotionSet((s16)c->id, (s16)mot);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1F6B0((M741MODEL *)c, resetBits);
        fn_1_1F678((M741MODEL *)c, setBits);
    }
}

void fn_1_14C88(M741CHAR *c, u32 key, f32 a, f32 b, u32 flags)
{
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;

    if (CharMotionEndCheck((s16)c->id)) {
        t = -1;
    } else {
        s16 mdl = (s16)(s32)c->model;

        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    shift = CharMotionShiftIDGet((s16)c->id);
    if (shift < 0) {
        sel = cur;
    } else {
        sel = shift;
    }
    target = sel;
    mot = fn_1_15008(c, key);
    if (mot != target) {
        CharModelAttrSet((s16)c->id, 0x40000002);
        CharMotionShiftSet((s16)c->id, (s16)mot, b, a, flags);
    }
}

void fn_1_14D78(M741CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_15008(c, key), attr);
}

void fn_1_14DB4(M741CHAR *c, f32 time)
{
    CharMotionTimeSet((s16)c->id, time);
}

f32 fn_1_14DF0(M741CHAR *c)
{
    if (CharMotionShiftIDGet((s16)c->id) >= 0) {
        return CharMotionShiftTimeGet((s16)c->id) - lbl_1_rodata_6B8;
    }
    return CharMotionTimeGet((s16)c->id);
}

f32 fn_1_14E5C(M741CHAR *c)
{
    return CharMotionMaxTimeGet((s16)c->id);
}

u8 fn_1_14E90(M741CHAR *c)
{
    return CharMotionEndCheck((s16)c->id) != 0;
}

s32 fn_1_14ED4(M741CHAR *c)
{
    return CharMotionShiftIDGet((s16)c->id) < 0;
}

#pragma dont_inline on
void fn_1_14F10(M741CHAR *c, u32 key)
{
    s16 model = (s16)(s32)((M741MODELREC *)c)->model;

    Hu3DMotionOverlaySet(model, fn_1_15008(c, key));
}
#pragma dont_inline off

void fn_1_14F64(M741CHAR *c)
{
    CharModelAttrReset((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 1);
}

void fn_1_14FAC(M741CHAR *c)
{
    CharModelAttrSet((s16)c->id, 1);
    CharModelVoiceFlagSet((s16)c->id, 0);
}

s32 fn_1_14FF4(M741MOTENT *e, u32 key)
{
    return e->key == key;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_15008 {
typedef pair<u32, s16> MotionRecord;
template <class T> struct RecordList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &back() { return *(storage_ref() + count - 1); }
    void push_back(const T &value);
};
template <class T, class Second> struct RecordTest {
    u8 (*test)(const T &, Second);
    explicit RecordTest(u8 (*function)(const T &, Second)) : test(function) {}
    u8 operator()(const T &first, Second second) const { return test(first, second); }
};
template <class T, class Second> inline RecordTest<T, Second> record_test(u8 (*function)(const T &, Second))
{
    return RecordTest<T, Second>(function);
}
template <class T, class Second> struct BoundTest {
    RecordTest<T, Second> op;
    Second value;
    BoundTest(const RecordTest<T, Second> &operation, const Second second) : op(operation), value(second) {}
    u8 operator()(const T &first) const { return op(first, value); }
};
template <class T, class Second, class V>
inline BoundTest<T, Second> bind_second(const RecordTest<T, Second> &operation, const V &second)
{
    return BoundTest<T, Second>(operation, second);
}
template <class I, class Predicate> inline I find_if(I first, I last, Predicate predicate)
{
    for (; first != last && !predicate(*first); ++first) {
    }
    return first;
}
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }

extern "C" u8 fn_1_14FF4(const MotionRecord &record, u32 dataNum);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_F84[];
extern "C" const char *lbl_1_data_C74[];
extern "C" s16 CharMotionCreate(s16 character, u32 dataNum);
extern "C" void CharMotionDataClose(s16 character);
struct MotionOwner {
    s16 model;
    s32 charNo;
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_15214((M741VEC *)this, (M741MOTENT *)end(), 1, (M741MOTENT *)&value); }
inline void createCharacterMotion(MotionOwner *character, u32 dataNum)
{
    s16 motionId = CharMotionCreate(character->charNo, dataNum);
    character->motions.push_back(make_pair(dataNum, s16(motionId)));
    CharMotionDataClose(character->charNo);
}
extern "C" s16 fn_1_15008(MotionOwner *character, u32 dataNum)
{
    MotionRecord *record = character->motions.begin();
    MotionRecord *last = character->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_14FF4), dataNum));
    if (record == last) {
        printf(lbl_1_data_F84, lbl_1_data_C74[u16(dataNum)]);
        createCharacterMotion(character, dataNum);
        return character->motions.back().second;
    }
    return s32(record->second);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_1519C(M741MOTENT *it, M741MOTENT *last, M741KILLFN *f)
{
    volatile s32 mot;
    s16 id;

    for (; it != last; it++) {
        mot = it->mot;
        id = (s16)(s32)f->id;
        f->fn(id, mot);
    }
}


/* vector<M741MOTENT>::insert(pos, n, value) from the MSL headers. */
/* vector<M741MOTENT>::insert(pos, n, value) from the MSL headers. */
#define M741_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
    do {                                               \
        ta = (P);                                      \
        tb = ta;                                       \
        if (tb != 0) {                                 \
            R = tb;                                    \
            R->key = (S)->key;                         \
            R->mot = (S)->mot;                         \
            tc = R;                                    \
            td = tc;                                   \
            tb = td;                                   \
        }                                              \
    } while (0)

void fn_1_15214(M741VEC *v, M741MOTENT *volatile pos, u32 n, M741MOTENT *val)
{
    M741MOTENT *val2;
    M741MOTENT *end;
    M741MOTENT *p;
    M741MOTENT *p1;
    M741MOTENT *q1;
    M741MOTENT *q2;
    M741MOTENT *pf;
    M741MOTENT *r19;
    M741MOTENT *r18;
    M741MOTENT *r17;
    M741MOTENT *q;
    M741VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M741MOTENT *volatile pe;
    volatile u32 newCount;
    M741MOTENT *volatile oldEnd;
    volatile u32 kk;
    M741VEC *volatile vp;
    M741VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M741MOTENT *volatile bs;
    M741MOTENT *volatile bd;


    M741MOTENT *volatile rl1;
    M741MOTENT *volatile rl2;
    M741MOTENT *volatile rl3;
    void *volatile dl;
    M741MOTENT *volatile t_c0;
    M741MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M741VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M741VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M741MOTENT *volatile t_90;
    M741MOTENT *volatile t_8c;
    M741MOTENT *volatile t_88;
    M741MOTENT *volatile t_84;
    M741MOTENT *volatile t_80;
    M741MOTENT *volatile t_7c;
    M741MOTENT *volatile t_78;
    M741MOTENT *volatile t_74;
    M741MOTENT *volatile t_70;
    M741MOTENT *volatile t_6c;
    M741MOTENT *volatile t_68;
    M741MOTENT *volatile t_64;
    M741MOTENT *volatile t_60;
    M741VEC *volatile t_5c;
    M741VEC *volatile t_58;
    M741VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M741MOTENT *volatile t_44;
    void **volatile t_40;
    M741MOTENT *volatile t_3c;
    M741MOTENT *volatile t_38;
    M741MOTENT *volatile t_34;
    M741MOTENT *volatile t_30;
    M741MOTENT *volatile t_2c;
    M741MOTENT *volatile t_28;
    M741MOTENT *volatile t_24;
    M741MOTENT *volatile t_20;
    M741MOTENT *volatile t_1c;
    M741MOTENT *volatile t_18;
    M741MOTENT *volatile t_14;
    M741MOTENT *volatile t_10;
    M741MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_FAC);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M741MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M741_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M741_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M741_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
                q2++;
                pe++;
                v->count++;
            }
            if (end - (after - n) <= val2 && val2 < end) {
                val2 += n;
            }
            bd = end;
            bs = pos + (after - n);
            while (bs > pos) {
                t_bc = bs = bs - 1;
                t_c0 = bd = bd - 1;
                t_c0->key = t_bc->key;
                t_c0->mot = t_bc->mot;
            }
        }
        kk = n;
        pf = pos;
        while (kk != 0) {
            pf->key = val2->key;
            pf->mot = val2->mot;
            pf++;
            kk--;
        }
    } else {
        t_5c = v;
        vp = t_5c;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        newCount = v->count + n;
        t_58 = v;
        if ((u32)t_58->unk0 != 0) {
            t_54 = v;
            t_50 = t_54->unk0;
        } else {
            t_50 = 1;
        }
        cap = t_50;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tp = &tmp;
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_FC9);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = tmp.data;
        t_48 = &v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = &v->data;
        t_3c = (M741MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M741_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M741_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M741_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
            q++;
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            sw_b0 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = sw_b0;
            sw_b8 = tmp.data;
            tmp.data = v->data;
            v->data = sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_158D8(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

M741VEC *fn_1_1584C(M741VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_158D8(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_158D8 {
extern "C" void fn_1_158D8(__vector<__words<2> > *self)
{
    __words<2> *first = self->storage_ref();
    __words<2> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_15934(void)
{
}

void fn_1_15938(void)
{
}

struct M784Look_s;

typedef struct M784Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M784LOOK;

typedef struct M784LookEx_s {
    /* 0x00 */ M784LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M784LOOKEX;


#pragma dont_inline reset
void *fn_1_1593C(void *p)
{
#define P ((M784LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_11804((M741LOOK *)p);
    return p;
#undef P
}


void fn_1_159A0(void *p, s32 a, s32 b)
{
}

#pragma dont_inline reset
void fn_1_159A4(M741LOOK *dst, M741LOOK *src)
{
    M741LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

/* Event hub ctor: empty listener map, queue copy-constructed from an empty vector. */
EVHUB *fn_1_15A04(EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M741VEC vec;
    EVHUB *self = p;
    M741VEC *v1;
    M741VEC *v2;

    fn_1_17B20((SPRCACHE *)&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1AA78((M741PQ *)&p->queue, &t2, (M741PQ *)&vec);
    fn_1_19FF4(&vec, 0);
    lbl_1_bss_F0 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_730;
    return p;
}

void *fn_1_15ABC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_19FF4(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void *fn_1_15B24(M741VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_19FF4(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

void *fn_1_15B84(M741VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_19FF4(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

SPRCACHE *fn_1_15BDC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_171EC((EVMAP *)m, (EVNODE *)*q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

u8 *fn_1_15C60(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_F0 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_19FF4((M741VEC *)(p + 0x10), 0);
                }
            }
        }
        if (p != 0) {
            if (p != 0) {
                void **r = (void **)p + 1;
                void **r1 = r;

                if (*r1 != 0) {
                    void **q = (void **)p + 1;
                    void **q1 = q;

                    fn_1_171EC((EVMAP *)p, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_17B60(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_17B60(s, (c)->right); \
    } \
    fn_1_19E28(fn_1_179BC(s), &(c)->key); \
    fn_1_19E00(fn_1_179B4(s), (c), 1);

/* MATCH HACK */
#define FN_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        FN_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        FN_ERASE3(C1) \
    } \
    fn_1_179BC(s); \
    (void)(b); \
    fn_1_179B4(s); \
    OpDelete(b);

#define FN_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        FN_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        FN_ERASE2(B1, C2, C3) \
    } \
    fn_1_19DF0(s); \
    (void)(a); \
    fn_1_19DEC(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_171EC(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_171EC(m, (c)->right); \
    } \
    fn_1_19E54(fn_1_179C8(m), &(c)->pair); \
    fn_1_19E2C(fn_1_179C0(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_179C8(m); \
    fn_1_15ED8(&(b)->pair, -1); \
    fn_1_179C0(m); \
    OpDelete(b);

#define EV_ERASE1(a, B0, B1, C0, C1, C2, C3) \
    if ((a)->left != 0) { \
        B0 = (a)->left; \
        EV_ERASE2(B0, C0, C1) \
    } \
    if ((a)->right != 0) { \
        B1 = (a)->right; \
        EV_ERASE2(B1, C2, C3) \
    } \
    fn_1_19DFC(m); \
    if (&(a)->pair != 0) { \
        fn_1_19CB4((SPRCACHE *)&(a)->pair.set, -1); \
    } \
    fn_1_19DF8(&m->root); \
    OpDelete(a);

#define s (&n->pair.set)
void fn_1_171EC(EVMAP *m, EVNODE *n)
{
    EVNODE *volatile rc0;
    EVNODE *volatile rc1;
    EVNODE *volatile rc2;
    EVNODE *volatile rc3;
    FNNODE *volatile fc0;
    FNNODE *volatile fc1;
    FNNODE *volatile fc2;
    FNNODE *volatile fc3;
    EVMAP *volatile t18;
    FNNODE **volatile t14;
    FNNODE **volatile t10;
    void *volatile tc;
    FNNODE **volatile t8;
    FNNODE *root;
    FNNODE *fb0;
    FNNODE *fb1;
    EVNODE *lb0;
    EVNODE *lb1;
    EVNODE *rb0;
    EVNODE *rb1;
    EVNODE *lc0;
    EVNODE *lc1;
    EVNODE *lc2;
    EVNODE *lc3;

    if (n->left != 0) {
        EVNODE *a = n->left;
        EV_ERASE1(a, lb0, lb1, lc0, lc1, lc2, lc3)
    }
    if (n->right != 0) {
        EVNODE *a = n->right;
        EV_ERASE1(a, rb0, rb1, rc0, rc1, rc2, rc3)
    }
    t18 = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
                t14 = &(&n->pair.set)->root;
                t10 = t14;
                if (*t10 != 0) {
                    tc = fn_1_19DF4(&(&n->pair.set)->root);
                    t8 = (FNNODE **)tc;
                    root = *t8;
                    FN_ERASE1(root, fb0, fb1, fc0, fc1, fc2, fc3)
                }
            }
        }
    }
    OpDelete(n);
}
#undef s
#undef FN_ERASE1
#undef FN_ERASE2
#undef FN_ERASE3
#undef EV_ERASE1
#undef EV_ERASE2
#undef EV_ERASE3

EVPAIR *fn_1_15ED8(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17B60(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

EVPAIR *fn_1_15F6C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_17B60(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_16000(EVMAP *m, M741FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;
    EVPAIR *pr;

    bp = &m->begin;
    b0 = *bp;
    b = b0;
    it = b;
    e0 = (EVNODE *)&m->root;
    e2 = e0;
    e1 = e2;
    end = e1;
    while (it != end) {
        pr = &it->pair;
        s = &pr->set;
        fn_1_16F8C(s, &f);
        fn_1_17134(&it);
    }
}

void *fn_1_16090(void *self)
{
    EVHUB *hub;

    lbl_1_bss_C = self;
    hub = OpNew(sizeof(EVHUB));
    if (hub != 0) {
        EVHUB *h = hub;
        M741VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        EVHUB *h3;
        EVHUB *h2;
        M741VEC *v;
        M741VEC *v2;

        h2 = h;
        fn_1_17B20((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1AA78((M741PQ *)&h->queue, &t2, (M741PQ *)&vec);
        fn_1_19FF4(&vec, 0);
        lbl_1_bss_F0 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_730;
        h3 = h;
        hub = h3;
    }
    return self;
}

void *fn_1_16164(void *self, s16 del)
{
    if (self != 0) {
        EVHUB *tmp = lbl_1_bss_F0;
        EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_F0 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_19FF4(&hub->queue, 0);
                    }
                }
            }
            if (hub != 0) {
                if (hub != 0) {
                    EVNODE **r = &hub->map.root;
                    EVNODE **r1 = r;

                    if (*r1 != 0) {
                        EVNODE **q = &hub->map.root;
                        EVNODE **q1 = q;

                        fn_1_171EC((EVMAP *)hub, *q1);
                    }
                }
            }
            OpDelete(hub);
        }
        if (self != 0) {
            lbl_1_bss_C = NULL;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

/* Per-frame event tick: advances the hub clock and fires every queued event that is due. */
void EngineUpdateA(void)
{
    EVHUB *tmp = lbl_1_bss_F0;
    EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M741VEC *q;

        t = fn_1_17E4((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M741QENT *e1 = (M741QENT *)*dp;
            M741QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_16338(hub, (M741EVMSG *)e);
            fn_1_1A960(q);
        }
    }
}

#pragma dont_inline on
/* Fire an event now: call every functor registered for its key. */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_16338 {
extern "C" void fn_1_17134(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16500(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_FE8[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17134(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    __vector<EventEntry> queue;
    s32 compare;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_17028(__channel_map *self, const s32 &key);
extern "C" void fn_1_16338(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17028(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16500), packet));
            return;
        }
    }
    printf(lbl_1_data_FE8, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M741FunctorV {
public:
    virtual ~M741FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off

#pragma cplusplus on
extern "C" s32 fn_1_16500(M741FUNCTOR *f, void *arg)
{
    ((M741FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off

#pragma dont_inline on
#pragma dont_inline reset

/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma cplusplus on
namespace std {
namespace __fn_1_16540 {
extern "C" void fn_1_17134(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16500(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_FE8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A9E4(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_F0;
extern "C" const f32 lbl_1_rodata_730;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17134(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_17028(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17028(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16500), packet));
            return;
        }
    }
    printf(lbl_1_data_FE8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_F0; }
extern "C" void fn_1_16540(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_730) {
            fn_1_1A9E4(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Event functor dtor: removes itself from every listener set of the hub. */
void fn_1_167BC(M741LISTENER *thisP)
{
    thisP->vtbl = &lbl_1_data_1030;
    thisP->vtbl = &lbl_1_data_1020;
}

void *fn_1_167D8(void *p, s16 del)
{
#define self ((M741FUNCTOR *)p)
    if (self != 0) {
        EVHUB *hub;
        EVNODE **bp;
        FNSET *s;
        EVNODE *b0;
        EVNODE *e2;
        EVHUB *tmp;
        EVNODE *e0;
        EVPAIR *pr;

        self->vtbl = &lbl_1_data_1020;
        tmp = lbl_1_bss_F0;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M741FUNCTOR *fp;

            fp = self;
            bp = &hub->map.begin;
            b0 = *bp;
            b = b0;
            it = b;
            e0 = (EVNODE *)&hub->map.root;
            e2 = e0;
            e1 = e2;
            end = e1;
            while (it != end) {
                pr = &it->pair;
                s = &pr->set;
                fn_1_16F8C(s, &fp);
                fn_1_17134(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_1030;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}

/* Fire an event now. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_17028((SPRNODE **)&tmp, (SPRCACHE *)&(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M741CALLER f; \
            M741CALLER g; \
            M741CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_16500; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_17134(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_FE8, (mp)->key); \
        } \
    }

/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_15D2C {
extern "C" void fn_1_17B60(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_18200(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_180FC(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_17FC0(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_18200(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_180FC(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_17B60(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_17FC0(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_19C5C(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_17028(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_179CC(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_17028(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_179CC(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_15D2C(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_19C5C(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma dont_inline reset
/* Register functor f for event key on the hub. */
void fn_1_168C4(void *f, s32 key)
{
    EVHUB *hub;
    EVHUB *tmp = lbl_1_bss_F0;

    hub = tmp;
    fn_1_15D2C(&hub->map, key, f);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_16918 {
extern "C" void fn_1_17134(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16500(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_FE8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A9E4(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_F0;
extern "C" const f32 lbl_1_rodata_730;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17134(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_17028(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17028(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16500), packet));
            return;
        }
    }
    printf(lbl_1_data_FE8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_F0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_730) {
            fn_1_1A9E4(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_16918(s32 channel, u32 value, void *context, f32 delay)
{
    EventPacket packet = {};
    packet.channel = channel;
    packet.type = value;
    packet.context = context;
    sendEvent(packet, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __SeqLog {
extern "C" void fn_1_17134(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_16500(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_FE8[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1A9E4(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_F0;
extern "C" const f32 lbl_1_rodata_730;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_17134(cursor.position);
        return *this;
    }
    bool operator!=(const __receiver_iterator &other) const { return cursor.position != other.cursor.position; }
};
struct EventReceivers {
    __ptr_set entries;
    __receiver_iterator begin() { return entries.begin(); }
    __receiver_iterator end() { return entries.end(); }
    bool empty() const { return entries.empty(); }
};
struct __channel {
    s32 first;
    EventReceivers second;
};
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
struct CEventBroadcaster : __channel_map {
    EventQueue queue;
    s32 tick_count;
    f32 current_time;
    iterator end() { return __channel_map::end(); }
};
extern "C" __iterator fn_1_17028(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_17028(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_16500), packet));
            return;
        }
    }
    printf(lbl_1_data_FE8, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_F0; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_730) {
            fn_1_1A9E4(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void SeqLog(s32 channel, u32 value, f32 delay)
{
    EventPacket packet = {};
    packet.channel = channel;
    packet.type = value;
    sendEvent(packet, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Event map destructor: frees the whole tree. */
SPRCACHE *fn_1_16E94(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_171EC((EVMAP *)m, (EVNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* Listener set destructor: frees the whole tree. */
SPRCACHE *fn_1_16F10(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_17B60((FNSET *)m, (FNNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

/* std::set<functor *>::erase(key) */
u8 fn_1_16F8C(FNSET *s, M741FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_18240(&tmp, s, key);
    it = tmp;
    rp = &s->root;
    rp2 = rp;
    end = (FNNODE *)rp2;
    if (it == end) {
        return 0;
    }
    {
        FNNODE *x = it;
        FNNODE **px = &x;

        fn_1_18D40(s, px);
    }
    return 1;
}

#define IT ((FNNODE **)itp)
/* Event map lower_bound/find: iterator to the node with `key`, or end(). */
#pragma cplusplus on
namespace std {
namespace __fn_1_17028 {
extern "C" __iterator fn_1_17028(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Tree iterator ++. */
#pragma push
#pragma dont_inline on
void fn_1_17134(void *itp)
{
    FNNODE *x;
    u32 *pp;
    u32 *pq;
    u32 *pr;
    FNNODE *h;
    FNNODE *y;
    FNNODE *a;
    FNNODE *b;
    FNNODE *g;
    FNNODE *e;
    FNNODE *f;

    if ((*IT)->right != 0) {
        x = (*IT)->right;
        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *IT = y;
    } else {
        goto test;
    body:
        pp = &(*IT)->parent;
        a = (FNNODE *)(*pp & ~1);
        b = a;
        *IT = b;
    test:
        pq = &(*IT)->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*IT != h->left) {
            goto body;
        }
        pr = &(*IT)->parent;
        e = (FNNODE *)(*pr & ~1);
        f = e;
        *IT = f;
    }
}
#pragma pop
#undef IT


#pragma dont_inline on
/* Small std::set<functor *> helpers: node adjusters and empty destructor stubs. */
void *fn_1_179B4(void *a0)
{
    return (u8 *)a0 + 4;
}

void *fn_1_179BC(void *a0)
{
    return a0;
}

void *fn_1_179C0(void *a0)
{
    return (u8 *)a0 + 4;
}

void *fn_1_179C8(void *a0)
{
    return a0;
}
#pragma dont_inline reset

static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

/* map<s32, set>::insert(pair): returns {node, inserted}. */
#pragma cplusplus on
namespace std {
namespace __fn_1_179CC {
extern "C" const bool lbl_1_data_1042;
extern "C" const bool lbl_1_data_1043;
extern "C" __int_map::node *fn_1_18328(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_179CC(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_18328(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1042);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1043);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_17B20(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}

/* Child deleters of the set tree erase. */
#define FN_ERASE3(c)     if ((c)->left != 0) {         fn_1_17B60(m, (c)->left);     }     if ((c)->right != 0) {         fn_1_17B60(m, (c)->right);     }     fn_1_19E28(fn_1_179BC(m), &(c)->key);     fn_1_19E00(fn_1_179B4(m), (c), 1);

#define FN_ERASE2(b)     if ((b)->left != 0) {         FNNODE *c = (b)->left;         FN_ERASE3(c)     }     if ((b)->right != 0) {         FNNODE *c = (b)->right;         FN_ERASE3(c)     }     fn_1_179BC(m);     fn_1_179B4(m);     OpDelete(b);

#define FN_ERASE1(a)     if ((a)->left != 0) {         FNNODE *b = (a)->left;         FN_ERASE2(b)     }     if ((a)->right != 0) {         FNNODE *b = (a)->right;         FN_ERASE2(b)     }     fn_1_19DF0(m);     fn_1_19DEC(&m->root);     OpDelete(a);

/* Frees a set subtree (post order). The caller checks for null. */
#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_17B60 {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_179BC(Tree *self);
extern "C" void *fn_1_179B4(Tree *self);
extern "C" void fn_1_19E28(void *allocator, Element *element);
extern "C" void fn_1_19E00(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_19DF0(Tree *self);
extern "C" void *fn_1_19DEC(TreeNode **root);
extern "C" void fn_1_17B60(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_17B60(self, node->left);
    }
    if (node->right) {
        fn_1_17B60(self, node->right);
    }
    fn_1_19E28(fn_1_179BC(self), &node->value);
    fn_1_19E00(fn_1_179B4(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_179BC(self), &node->value);
    deallocateNode(fn_1_179B4(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_19DF0(self), &node->value);
    deallocateNode(fn_1_19DEC(&self->root), node, 1);
}
extern "C" void fn_1_17B60(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off

void fn_1_18200(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = (SPRNODE **)&m->cmp;

        *bp = r;
    }
}

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

static u8 FnLessR(u8 *self, M741FUNCTOR **a, M741FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

/* std::set<functor *>::find */
#pragma cplusplus on
namespace std {
namespace __fn_1_18240 {
extern "C" __iterator fn_1_18240(__ptr_set *self, const u32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__ptr_set::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__ptr_set::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* std::set<functor *>::insert(key): returns {node, inserted}. */
#pragma cplusplus on
namespace std {
namespace __fn_1_17FC0 {
extern "C" const bool lbl_1_data_1040;
extern "C" const bool lbl_1_data_1041;
extern "C" __ptr_set::node *fn_1_18468(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_17FC0(__ptr_set *self, const u32 &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__ptr_set::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__ptr_set::node *>(before)->value, value)) {
        p = fn_1_18468(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_1040);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_1041);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* std::set copy constructor. */
#pragma cplusplus on
namespace std {
namespace __fn_1_180FC {
extern "C" __ptr_set::node *fn_1_185B4(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_180FC(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_185B4(self, other.root());
        self->root()->parent = reinterpret_cast<__node_base *>(&self->tail());
        self->front() = static_cast<__ptr_set::node *>(__leftmost(self->root()));
    } else {
        self->front() = reinterpret_cast<__ptr_set::node *>(&self->tail());
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Allocates and links a map node (key, set copy), then rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_18328 {
extern "C" char lbl_1_data_1059[];
extern "C" void fn_1_103DC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1073[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_19E80(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_1059> __map_lbl_1_data_1059;
extern "C" __map_lbl_1_data_1059::node *fn_1_18328(__map_lbl_1_data_1059 *self, __map_lbl_1_data_1059::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1073);
    }
    __map_lbl_1_data_1059::node *added = self->node_alloc().allocate(1);
    fn_1_19E80(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_103DC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Allocates and links a set node, then rebalances. */
#pragma cplusplus on
namespace std {
namespace __fn_1_18468 {
extern "C" char lbl_1_data_1059[];
extern "C" void fn_1_103DC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1073[];
typedef __tree<u32, less<u32>, lbl_1_data_1059> __set_lbl_1_data_1059;
extern "C" __set_lbl_1_data_1059::node *fn_1_18468(__set_lbl_1_data_1059 *self, __set_lbl_1_data_1059::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1073);
    }
    __set_lbl_1_data_1059::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_103DC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_19F90(fn_1_179B4(dst), 1, 0); \
    c->left = c->right = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_185B4(dst, (s)->left); \
        fn_1_18D2C(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_185B4(dst, (s)->right); \
        fn_1_18D2C(&c->right->parent, (u32)c); \
    } \
    fn_1_19F5C(fn_1_179BC(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_18CD0(c, fn_1_18CFC(s)); \
    { \
        FNNODE *t = c; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

/* Copy a level 2 node (children are level 3). */
#define FN_COPY2(p, s, par, fld, ca, cb) \
    { \
        FNNODE *tmp = OpNew(0x10); \
        if (tmp == 0) { \
            fn_1_1B024(lbl_1_data_1059); \
        } \
        p = tmp; \
    } \
    p->left = p->right = 0; \
    if ((s)->left != 0) { \
        FNNODE *ls = (s)->left; \
        FN_COPY3(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3(cb, rs, p, right) \
    } \
    { \
        M741FUNCTOR **kp = &p->key; \
        fn_1_179BC(dst); \
        kp = (M741FUNCTOR **)fn_1_1B01C(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_18CFC(s); \
        fn_1_18CA4(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }

FNNODE *fn_1_185B4(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M741FUNCTOR **volatile vb0;
    FNNODE *volatile vac;
    FNNODE *volatile va8;
    FNNODE **volatile va4;
    FNNODE *volatile va0;
    FNNODE *volatile v9c;
    FNNODE *volatile v98;
    u32 *volatile v94;
    u32 volatile v90;
    FNNODE *volatile v8c;
    u32 *volatile v88;
    u32 volatile v84;
    M741FUNCTOR **volatile v80;
    M741FUNCTOR **volatile v7c;
    FNNODE *volatile v78;
    FNNODE **volatile v74;
    FNNODE *volatile v70;
    FNNODE *volatile v6c;
    FNNODE *volatile v68;
    u32 *volatile v64;
    u32 volatile v60;
    FNNODE *volatile v5c;
    u32 *volatile v58;
    u32 volatile v54;
    M741FUNCTOR **volatile v50;
    M741FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M741FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M741FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M741FUNCTOR **volatile v10;
    u8 volatile v0c;
    u8 volatile v0b;
    u8 volatile v0a;
    u8 volatile v09;
    u8 volatile v08;
    FNNODE *top;
    FNNODE *s2a;
    FNNODE *s2b;
    FNNODE *p2a;
    FNNODE *p2b;
    FNNODE *c3a;
    FNNODE *c3b;
    FNNODE *c3c;
    FNNODE *c3d;
    FNNODE *ls1;
    FNNODE *ls2;
    FNNODE *ls3;
    FNNODE *ls4;

    v44 = &dst->root;
    vc4 = v44;
    vbc = OpNew(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_1059);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = OpNew(0x10);
        if (v9c == 0) {
            fn_1_1B024(lbl_1_data_1059);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_19F90(fn_1_179B4((SPRCACHE *)dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_185B4(dst, ls1->left);
                fn_1_18D2C(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_185B4(dst, ls1->right);
                fn_1_18D2C(&c3a->right->parent, (u32)c3a);
            }
            fn_1_19F5C(fn_1_179BC(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_18CD0(c3a, fn_1_18CFC(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_19F90(fn_1_179B4((SPRCACHE *)dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_185B4(dst, ls2->left);
                fn_1_18D2C(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_185B4(dst, ls2->right);
                fn_1_18D2C(&c3b->right->parent, (u32)c3b);
            }
            fn_1_19F5C(fn_1_179BC(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_18CD0(c3b, fn_1_18CFC(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_179BC(dst);
        if ((v80 = fn_1_1B01C(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M741FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_18CFC(s2a);
        v2c = v78 = p2a;
        fn_1_18CA4(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = OpNew(0x10);
        if (v6c == 0) {
            fn_1_1B024(lbl_1_data_1059);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_19F90(fn_1_179B4((SPRCACHE *)dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_185B4(dst, ls3->left);
                fn_1_18D2C(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_185B4(dst, ls3->right);
                fn_1_18D2C(&c3c->right->parent, (u32)c3c);
            }
            fn_1_19F5C(fn_1_179BC(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_18CD0(c3c, fn_1_18CFC(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_19F90(fn_1_179B4((SPRCACHE *)dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_185B4(dst, ls4->left);
                fn_1_18D2C(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_185B4(dst, ls4->right);
                fn_1_18D2C(&c3d->right->parent, (u32)c3d);
            }
            fn_1_19F5C(fn_1_179BC(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_18CD0(c3d, fn_1_18CFC(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_179BC(dst);
        if ((v50 = fn_1_1B01C(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M741FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_18CFC(s2b);
        v14 = v48 = p2b;
        fn_1_18CA4(&v48->parent, v0a != 0);
        va8 = p2b;
        top->right = va8;
        vb4 = &top->right->parent;
        *vb4 = (u32)top | (*vb4 & 1);
    }
    v10 = &top->key;
    if ((vb0 = v10) != 0) {
        *vb0 = src->key;
    } else {
        (void)top;
    }
    v09 = (u8)((src->parent & 1) != 0);
    v08 = (u8)(v09 & 0xFF);
    v0c = v08;
    if (v0c != 0) {
        top->parent |= 1;
    } else {
        top->parent &= ~1;
    }
    return top;
}

void fn_1_18CA4(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_18CD0(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

u8 fn_1_18CFC(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

/* std::set<functor *>::erase(iterator) */
void fn_1_18D2C(void *a0, s32 a1)
{
    *(u32 *)a0 = a1 | (*(u32 *)a0 & 1);
}

#pragma cplusplus on
namespace std {
namespace __fn_1_18D40 {
extern "C" void fn_1_18E7C(__node_base *removed, __node_base *root);
extern "C" void fn_1_18D40(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_18E7C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Two parent-read forms: B keeps a pointer temp, A reads the word directly. */
static inline FNNODE *RbParB(FNNODE *n)
{
    u32 *p = &n->parent;

    return (FNNODE *)(*p & ~1u);
}

static inline FNNODE *RbMin(FNNODE *x)
{
    while (x->left != 0) {
        x = x->left;
    }
    return x;
}

static inline FNNODE *RbParA(FNNODE *n)
{
    return (FNNODE *)(n->parent & ~1u);
}

#define RB_PAR(n) RbParB(n)
#define RB_RED(n) (fn_1_18CFC(n) != 0)
#define RB_SETPAR(n, p) fn_1_18D2C(&(n)->parent, (s32)(p))
#define RB_SETRED(n) fn_1_18CD0(n, 1)
#define RB_SETBLK(n) fn_1_18CD0(n, 0)

/* Left rotation around xp (w = xp->right). */
#define RB_ROTL(xp, w) \
    (xp)->right = (w)->left; \
    if ((w)->left != 0) { \
        RB_SETPAR((w)->left, xp); \
    } \
    RB_SETPAR(w, RbParA(xp)); \
    if ((xp) == RbParA(xp)->left) { \
        RbParA(xp)->left = (w); \
    } else { \
        RbParA(xp)->right = (w); \
    } \
    (w)->left = (xp); \
    RB_SETPAR(xp, w);

/* Right rotation around xp (w = xp->left). */
#define RB_ROTR(xp, w) \
    (xp)->left = (w)->right; \
    if ((w)->right != 0) { \
        RB_SETPAR((w)->right, xp); \
    } \
    RB_SETPAR(w, RbParA(xp)); \
    if ((xp) == RbParA(xp)->right) { \
        RbParA(xp)->right = (w); \
    } else { \
        RbParA(xp)->left = (w); \
    } \
    (w)->right = (xp); \
    RB_SETPAR(xp, w);

#pragma cplusplus on
namespace std {
namespace __fn_1_18E7C {
extern "C" void fn_1_18E7C(__node_base *removed, __node_base *root)
{
    __node_base *moved = removed;
    if (removed->left && removed->right) __increment(const_cast<const __node_base *&>(moved));
    __node_base *child = moved->left ? moved->left : moved->right;
    __node_base *parent = moved->parent;
    if (child) child->parent = parent;
    bool left;
    if (moved == moved->parent->left) {
        moved->parent->left = child;
        left = true;
    }
    else {
        moved->parent->right = child;
        left = false;
    }
    bool repair = moved->color() == black;
    if (moved != removed) {
        moved->parent = removed->parent;
        if (removed == moved->parent->left) moved->parent->left = moved;
        else moved->parent->right = moved;
        moved->left = removed->left;
        if (moved->left) moved->left->parent = moved;
        else parent = moved;
        moved->right = removed->right;
        if (moved->right) moved->right->parent = moved;
        else parent = moved;
        moved->set_color(removed->color());
        if (root == removed) root = moved;
    } else if (!child && removed == root) repair = false;
    if (repair) {
        while (child != root && (!child || child->color() == black)) {
            if (left) {
                __node_base *sibling = parent->right;
                if (sibling->color() == red) {
                    sibling->set_color(black);
                    parent->set_color(red);
                    __rotate_left(parent, root);
                    sibling = parent->right;
                }
                if ((!sibling->left || sibling->left->color() == black)
                    && (!sibling->right || sibling->right->color() == black)) {
                    sibling->set_color(red);
                    child = parent;
                    parent = child->parent;
                    left = child == parent->left;
                } else {
                    if (!sibling->right || sibling->right->color() == black) {
                        sibling->left->set_color(black);
                        sibling->set_color(red);
                        __rotate_right(sibling, root);
                        sibling = parent->right;
                    }
                    sibling->set_color(parent->color());
                    parent->set_color(black);
                    sibling->right->set_color(black);
                    __rotate_left(parent, root);
                    child = root;
                }
            } else {
                __node_base *sibling = parent->left;
                if (sibling->color() == red) {
                    sibling->set_color(black);
                    parent->set_color(red);
                    __rotate_right(parent, root);
                    sibling = parent->left;
                }
                if ((!sibling->left || sibling->left->color() == black)
                    && (!sibling->right || sibling->right->color() == black)) {
                    sibling->set_color(red);
                    child = parent;
                    parent = child->parent;
                    left = child == parent->left;
                } else {
                    if (!sibling->left || sibling->left->color() == black) {
                        sibling->right->set_color(black);
                        sibling->set_color(red);
                        __rotate_left(sibling, root);
                        sibling = parent->left;
                    }
                    sibling->set_color(parent->color());
                    parent->set_color(black);
                    sibling->left->set_color(black);
                    __rotate_right(parent, root);
                    child = root;
                }
            }
        }
        if (child) child->set_color(black);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

typedef struct Ptmf_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} PTMF;

typedef struct M781Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ PTMF mfn;
    /* 0x10 */ void *obj;
} M781FUNCTOR;

typedef struct M781FnNode_s {
    /* 0x0 */ struct M781FnNode_s *left;
    /* 0x4 */ struct M781FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M781FUNCTOR *key;
} FNNODE_781;

typedef struct M781FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_781 *root;
    /* 0x8 */ FNNODE_781 *begin;
} FNSET_781;

#pragma dont_inline on
EVPAIR *fn_1_19C5C(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_180FC(dst, set);
    return self;
}
#pragma dont_inline off
#pragma dont_inline reset


#pragma dont_inline reset
/* Event hub holder release: clears the singleton. */
void *fn_1_19D38(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


SPRCACHE *fn_1_19CB4(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_17B60((FNSET *)m, (FNNODE *)*q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


void *fn_1_19D94(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_1030;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


void fn_1_19DEC(void *a0)
{
}


void fn_1_19DF0(void *a0)
{
}


void *fn_1_19DF4(void *a0)
{
    return a0;
}


void fn_1_19DF8(void *a0)
{
}


void fn_1_19DFC(void *a0)
{
}


void fn_1_19E00(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}


void *fn_1_19E28(void *a0, void *a1)
{
    return a0;
}


void fn_1_19E2C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}


#pragma dont_inline on
void fn_1_19E54(void *alloc, void *elem)
{
    fn_1_15ED8(elem, -1);
}
#pragma dont_inline off
#pragma dont_inline reset


#pragma dont_inline reset
void fn_1_19E80(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_19ED4(p, srcv);
    }
}


EVPAIR *fn_1_19ED4(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_19F20(&dst->set, &src->set);
    return dst;
}


#pragma dont_inline on
FNSET *fn_1_19F20(FNSET *dst, FNSET *src)
{
    fn_1_180FC(dst, src);
    return dst;
}
#pragma dont_inline off
#pragma dont_inline reset


#pragma dont_inline reset
void fn_1_19F5C(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}


void *fn_1_19F90(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_1059);
        fn_800F6464();
    }
    return p;
}


static M741QENT *M741_QEntDtor(M741QENT *x)
{
    return x;
}


M741VEC *fn_1_19FF4(M741VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1A080(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}
#pragma cplusplus on
namespace std {
namespace __fn_1_1A080 {
extern "C" void fn_1_1A080(__vector<__words<4> > *self)
{
    __words<4> *first = self->storage_ref();
    __words<4> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#define QENT_COPY(d, s)                    (d)->msg.key = (s)->msg.key;           (d)->msg.b = (s)->msg.b;               (d)->msg.c = (s)->msg.c;               (d)->time = (s)->time;

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)         (t).msg = (s)->msg;        (t).time = (s)->time;


/* greater<>: the entry due earlier is the top. */
static u8 QEntGtA(M741QENT *a, M741QENT *b)
{
    u8 r = a->time > b->time;

    return r;
}


#pragma dont_inline on
/* Copy-constructs the queue storage from [first, last). */
#pragma dont_inline off

#pragma cplusplus on
namespace std {
namespace __fn_1_1A0DC {
extern "C" char lbl_1_data_1044[];
extern "C" char lbl_1_data_1059[];
extern "C" void fn_1_1A0DC(__vector<EventEntry, lbl_1_data_1059> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_1044);
    }
    if (count != 0) {
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = count;
        EventEntry *out;
        out = self->begin();
        for (; first != last; ++first) {
            self->allocator_ref().construct(out, *first);
            ++out;
            ++self->size_;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
#pragma dont_inline reset


/* Construct (p) from (s): a pointer travels through a chain of temporaries before the copy (placement new + return). */
#define QCONS(a1, a2, a3, a4, d, p, s) \
    a1 = (p); \
    a2 = a1; \
    if (a2 != 0) { \
        d = a2; \
        d->msg = (s)->msg; \
        d->time = (s)->time; \
        a3 = d; \
        a4 = a3; \
        a2 = a4; \
    }


/* vector<M741QENT>::insert(pos, n, value) from the MSL headers; the original keeps every iterator temporary on the stack. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A25C {
extern "C" char lbl_1_data_1059[];
extern "C" char lbl_1_data_108E[];
extern "C" void fn_1_1A25C(__vector<EventEntry, lbl_1_data_1059> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_108E);
        }
        if (self->size_ + count <= self->capacity()) {
            EventEntry *last = self->end();
            u32 tail = last - position;
            const EventEntry *source = &value;
            if (count > tail) {
                EventEntry *out = last;
                while (count > tail) {
                    self->allocator_ref().construct(out, value);
                    ++out;
                    --count;
                    ++self->size_;
                }
                EventEntry *in = position;
                while (in < last) {
                    self->allocator_ref().construct(out, *in);
                    ++in;
                    ++out;
                    ++self->size_;
                }
            } else {
                EventEntry *in = last - count;
                EventEntry *out = last;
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
            __vector<EventEntry, lbl_1_data_1059> temporary(self->allocator_ref());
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
            EventEntry *out = temporary.storage_ref();
            EventEntry *in = self->begin();
            EventEntry *last = self->end();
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
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Pops the top of the delayed event queue (std::pop_heap + pop_back). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A960 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1AC84(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1A960(__queue *self)
{
    fn_1_1AC84(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* Pushes ent into the delayed event queue (push_back + push_heap). */
void fn_1_1A9E4(M741VEC *qv, M741QENT *ent)
{
#define Q ((M741PQ *)qv)
    M741QENT **pd = &Q->data;
    M741QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M741QENT **pd2;
    M741QENT *last;
    M741QENT **pd3;
    M741QENT *first;

    fn_1_1A25C(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_1AB5C(first, last, pc);
#undef Q
}


M741PQ *fn_1_1AA78(M741PQ *v, u8 *volatile cmp, M741PQ *src)
{
    M741QENT **pd1;
    M741QENT **pd2;
    M741QENT **pd3;
    M741QENT **pd4;
    M741PQ *self = v;
    M741PQ *self2 = self;
    M741PQ *srcv = src;
    M741PQ *volatile src2 = srcv; // MATCH HACK
    u8 *pc1;
    M741QENT *last;
    M741QENT *first;
    u8 *pc2;
    M741QENT *mlast;
    M741QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1; // MATCH HACK
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_1A0DC((M741VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1ADA8(mfirst, mlast, pc2);
    return v;
}


/* push_heap: sift the last element up. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1AB5C {
struct HeapPacket {
    s32 channel;
    s32 type;
    s32 context;
};
struct HeapEntry : HeapPacket {
    f32 time;
    HeapEntry(const HeapEntry &other) : HeapPacket(other), time(other.time) {}
    HeapEntry &operator=(const HeapEntry &other)
    {
        channel = other.channel;
        type = other.type;
        context = other.context;
        time = other.time;
        return *this;
    }
};
inline bool operator<(const HeapEntry &a, const HeapEntry &b) { return a.time > b.time; }
template <class T> struct heap_less {
    bool operator()(const T &a, const T &b) const { return bool(a < b); }
};
extern "C" void fn_1_1AB5C(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
{
    s32 count = last - first;
    if (count < 2) {
        return;
    }
    --count;
    s32 parent = (count - 1) / 2;
    HeapEntry *ancestor = first + parent;
    HeapEntry *position = first + count;
    if (compare(*ancestor, *position)) {
        HeapEntry saved(*position);
        do {
            *position = *ancestor;
            position = ancestor;
            if (position == first) {
                break;
            }
            --parent;
            parent /= 2;
            ancestor = first + parent;
        } while (compare(*ancestor, saved));
        *position = saved;
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


void fn_1_1AC84(M741QENT *first, M741QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M741QENT t2;
    M741QENT t1;
    u8 *pc;

    if (n >= 2) {
        last--;
        if (n == 2) {
            QENT_TMP(t1, first)
            QENT_COPY(first, last)
            QENT_COPY(last, &t1)
        } else {
            n--;
            QENT_TMP(t2, last)
            QENT_COPY(last, first)
            c = *cmp;
            pc = &c;
            fn_1_1AF30(first, n, 0, &t2, pc);
        }
    }
}


/* make_heap */
static void M741_AdjustHeap(M741QENT *first, s32 len, s32 hole, M741QENT *val, u8 *cmp)
{
    u8 c = *cmp;
    u8 *pc = &c;

    fn_1_1AF30(first, len, hole, val, pc);
}

static u8 QEntGtB(M741QENT *a, M741QENT *b)
{
    s32 r = a->time > b->time;

    return r;
}

void fn_1_1ADA8(M741QENT *first, M741QENT *last, u8 *cmp)
{
    M741QENT *pp;
    M741QENT *cp;
    M741QENT *cr;
    M741QENT *cl;
    s32 ci;
    s32 child;
    s32 n;
    s32 parent;

    n = last - first;
    if (n >= 2) {
        parent = (n - 2) / 2;
        pp = first + parent;
        ci = (parent + 1) * 2;
        cr = first + ci;
        cl = cr - 1;
        child = ci;
        cp = cr;
        if (ci == n || QEntGtB(cr, cl)) {
            child--;
            cp = cl;
        }
        for (;;) {
            if (QEntGtB(pp, cp)) {
                M741QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M741_AdjustHeap(first, n, child, &tmp, cmp);
            }
            if (parent-- == 0) {
                break;
            }
            pp--;
            ci -= 2;
            cr -= 2;
            cl -= 2;
            child = ci;
            cp = cr;
            if (QEntGtB(cr, cl)) {
                child--;
                cp = cl;
            }
        }
    }
}


/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M741QENT *a, M741QENT *b)
{
    u8 r = a->time > b->time;

    return r;
}


/* Sift the hole down the heap, then drop `val` in. */
static u8 QEntGt_783(M741QENT *a, M741QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}


void fn_1_1AF30(M741QENT *first, s32 len, s32 hole, M741QENT *val, u8 *cmp)
{
    M741QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M741QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt_783(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt_783(val, cp)) {
            (dst)->msg.key = (cp)->msg.key;      (dst)->msg.b = (cp)->msg.b;      (dst)->msg.c = (cp)->msg.c;      (dst)->time = (cp)->time;
            dst = cp;
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    (dst)->msg.key = (val)->msg.key;      (dst)->msg.b = (val)->msg.b;      (dst)->msg.c = (val)->msg.c;      (dst)->time = (val)->time;
}


void *fn_1_1B01C(s32 size, void *p)
{
    return p;
}


void fn_1_1B024(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}


/* Engine object base ctor: links into the registry under `type`. */
void *fn_1_1B060(M741OBJ *thisP, s32 type)
{
    M741OBJ *base = thisP;
    M741REG *tmp;
    M741REG *reg;

    fn_1_1D5F4((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_10B0;
    thisP->type = *(volatile s32 *)&type;
    tmp = lbl_1_bss_68;
    reg = tmp;
    fn_1_1B4E4(reg, thisP);
    return thisP;
}


void *fn_1_1B0E4(M741VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D600((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}


void *fn_1_1B13C(void *obj, s16 del)
{
    if (obj != 0) {
        *(void **)((u8 *)obj + 8) = (void *)lbl_1_data_10B0;
        if (obj != 0) {
            fn_1_1D600((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}


/* Registry ctor. */
void *fn_1_1B1A8(M741REG *thisP)
{
    M741REG *self;
    SPRCACHE *pre;
    SPRCACHE *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_68 = thisP;
    self = thisP;
    fn_1_1C99C(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1CF9C(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1CF9C(post, &postCmp[0], &postCmp[1]);
    return thisP;
}


/* Registry destructor: destroys every type list, then the three maps. */
SPRCACHE *fn_1_1B234(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1C9DC(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma cplusplus on
namespace std {
namespace __fn_1_1B2B8 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C740(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C4D4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C740(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C4D4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_68;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_68;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_17134(const __node_base *&position);
extern "C" void fn_1_1D600(Node *self, s16 mode);
extern "C" void fn_1_1C9DC(__hook_map *self, void *node);
extern "C" void fn_1_1C3DC(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1B2B8(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_17134(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1D600(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1C9DC(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1C9DC(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1C3DC(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_68 = 0;
        }
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Registry add: finds (or creates) the list for obj->type and links obj into it. */
void fn_1_1B4E4(M741REG *reg, M741OBJ *obj)
{
    SPRINS ins;
    SPRPAIR pair;
    SPRITER it;
    SPRITER found;
    s32 key;
    SPRNODE *volatile end;
    volatile s32 tmpk;
    LNODE *volatile hv;
    SPRINS *pi;
    LNODE *head;
    LNODE *h2;
    SPRPAIR *pp;
    LNODE *lst;
    s32 kt2;
    LNODE *h3;
    SPRNODE *e2;
    s32 kt;
    SPRNODE **e1;

    /* Structure ported from the m708 twin fn_1_16620; the volatile locals stand for C++ temporaries. */
    kt = obj->type;
    key = kt;
    fn_1_1BF58(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (SPRNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_1D5F4(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1C848(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = (SPRPAIR *)&it.n->key;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_1D6B8((LNODE *)obj, lst);
}
#pragma cplusplus on
class M741ObjV {
public:
    void *link[2];
    virtual ~M741ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void fn_1_1B5CC(void *obj)
{
    ((M741ObjV *)obj)->update();
}
#pragma cplusplus off

/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B600 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C2D0(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C064(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C2D0(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C064(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_C;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_C;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" s32 fn_1_1BBB8(s32 category);
extern "C" void fn_1_1B5CC(GameObject *object);
extern "C" void fn_1_1D444(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1B600(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1BBB8(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1D444(entry.second, fn_1_1B5CC);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* Per-frame registry tick: calls the bound member function for every type entry. */
#pragma cplusplus on

void EngineUpdateB(void)
{
    M741BOUND b3;
    M741BOUND b2;
    M741BOUND b;
    M741DELEGATE m3;
    M741DELEGATE m1;
    M741DELEGATE m2;
    SPRNODE *volatile it;
    SPRNODE *volatile it0;
    SPRNODE *volatile end;
    SPRNODE *volatile end0;
    M741REG *volatile t1;
    M741REG *volatile t2;
    M741DELEGATE *volatile pm3;
    M741BOUND *volatile pb0;
    M741BOUND *volatile pb1;
    SPRNODE *volatile e0;
    SPRNODE *volatile *volatile pe1;
    SPRNODE *volatile *volatile pi1;
    SPRPAIR *volatile pp0;
    M741REG *reg;
    M741BOUND *pb;
    M741BOUND *pb2;
    SPRNODE *volatile *pe;
    SPRNODE *volatile *pe2;
    SPRNODE **pbeg;
    SPRNODE *volatile *pi;
    SPRNODE *volatile *pi2;
    M741REG *ra;
    M741REG *rb;
    SPRPAIR *pp;
    M741REG *rc;
    void *o;
    SPRNODE *e1;
    SPRNODE *b0;

    t1 = lbl_1_bss_68;
    t2 = t1;
    reg = t2;
    m1 = lbl_1_data_10C0;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    b.mfn = m3;
    pb0 = &b;
    pb = pb0;
    b.obj = rc;
    pb1 = &b;
    pb2 = &b;
    b2 = *pb2;
    ra = reg;
    e0 = (SPRNODE *)&ra->types.root;
    e1 = e0;
    end0 = e1;
    pe = &end0;
    pe1 = &end0;
    pe2 = &end0;
    end = *pe2;
    rb = reg;
    pbeg = &rb->types.begin;
    b0 = *pbeg;
    it0 = b0;
    pi = &it0;
    pi1 = &it0;
    pi2 = &it0;
    it = *pi2;
    (void)pb; /* MATCH HACK */
    (void)pe; /* MATCH HACK */
    (void)pi; /* MATCH HACK */
    (void)pb; /* MATCH HACK */
    (void)pe; /* MATCH HACK */
    (void)pi; /* MATCH HACK */
    while (it != end) {
        pp0 = (SPRPAIR *)&it->key;
        pp = pp0;
        o = b2.obj;
        (((M741Cls *)o)->*(*(M741PMFARG *)&b2.mfn))(pp);
        fn_1_17134((void *)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset

/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B91C {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C2D0(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C064(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C18C(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CE48(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1CE48(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C2D0(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C064(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_68;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_68;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1B91C(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1C18C(&manager->preUpdate, category);
        return;
    }
    if (manager->preUpdate.count(category) == 0) {
        manager->preUpdate.insert(make_pair(category, hook));
        return;
    }
    manager->preUpdate[category] = hook;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Set (fn != 0) or clear the post hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BA24 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1C3C8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1C3C8(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C2D0(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C064(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C18C(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CE48(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1CE48(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C2D0(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C064(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_68;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_68;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1BA24(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1C18C(&manager->postUpdate, category);
        return;
    }
    if (manager->postUpdate.count(category) == 0) {
        manager->postUpdate.insert(make_pair(category, hook));
        return;
    }
    manager->postUpdate[category] = hook;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* The list head of a type, or NULL. */
LNODE *fn_1_1BB2C(s32 key)
{
    M741REG *reg;
    SPRPAIR *pp;
    SPRNODE *e2;
    M741REG *tmp;
    M741REG *tmp2;
    SPRNODE *e1;
    SPRNODE *volatile it;
    SPRNODE *found;
    SPRNODE *volatile end;

    tmp = lbl_1_bss_68;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1BF58(&found, &reg->types, &key);
    it = found;
    e1 = (SPRNODE *)&reg->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        return NULL;
    }
    pp = (SPRPAIR *)&it->key;
    return (LNODE *)pp->val;
}


/* Number of live objects of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BBB8 {
struct GameObject;
struct Node {
    Node *link0;
    Node *link4;
};
struct GameObject : Node {
    virtual ~GameObject();
    virtual void update() = 0;
    s32 category;
    s32 getCategory() const { return category; }
    Node *getNext() { return link0; }
    GameObject *next() { return static_cast<GameObject *>(link0); }
};
struct GameObjectGroup : Node {
    Node *getNext() { return link0; }
    Node *getPrevious() { return link4; }
    GameObject *begin() { return static_cast<GameObject *>(getNext()); }
    GameObject *back() { return static_cast<GameObject *>(getPrevious()); }
    GameObject *end() { return reinterpret_cast<GameObject *>(this); }
    bool empty() const { return link0 == this && link0 == link4; }
    s32 size()
    {
        s32 count = 0;
        GameObject *object = begin();
        while (object != end()) {
            ++count;
            object = object->next();
        }
        return count;
    }
};
typedef pair<const s32, GameObjectGroup *> __group_entry;
typedef __tree<__group_entry, __map_compare<s32, __group_entry> > __group_map;
typedef void (*Hook)();
typedef pair<const s32, Hook> __hook_entry;
typedef __tree<__hook_entry, __map_compare<s32, __hook_entry> > __hook_map;
extern "C" __iterator fn_1_1BF58(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1BF58(&entries, key); }
    __iterator begin() { return entries.begin(); }
    __iterator end() { return entries.end(); }
};
extern "C" __iterator fn_1_1C740(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1C4D4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1C5FC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1D2B8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1D2B8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1C740(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1C4D4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_68;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_68;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
inline GameObjectGroup *findGameObjectGroup(s32 category)
{
    GameObjectManager *manager = GameObjectManager::instance();
    __iterator position = manager->groups.find(category);
    if (position == manager->groups.end()) {
        return 0;
    }
    return __group_of(position).second;
}
extern "C" s32 fn_1_1BBB8(s32 category)
{
    GameObjectGroup *group = findGameObjectGroup(category);
    if (group == 0) {
        return 0;
    }
    return group->size();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* Collects the objects of a type into out (a vector of pointers). */
void fn_1_1BCAC(s32 key, M741INTVEC *out)
{
    struct { LNODE *n; } cur;
    SPRNODE *volatile end;
    SPRNODE *found;
    SPRNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    LNODE *volatile hd;
    s32 *volatile pos;
    LNODE *volatile t1b;
    LNODE *volatile t2b;
    LNODE *q;
    LNODE *lst;
    LNODE *head;
    M741REG *tmp3;
    LNODE *q2;
    SPRPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M741REG *reg;
    M741REG *r23;
    SPRNODE *e2;
    M741REG *tmp;
    M741REG *tmp2;
    SPRNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_68;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1BF58((SPRNODE * *)(&found), (SPRCACHE *)(&reg->types), &keyc);
    it = found;
    r23 = tmp3;
    e1 = (SPRNODE *)&r23->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = (SPRPAIR *)&it->key;
        head = (LNODE *)pp->val;
    }
    lst = head;
    if (lst != 0) {
        q = lst;
        t1 = q->next;
        t2 = t1;
        cur.n = t2;
        hd = q;
        hd2 = hd;
        while (cur.n != hd2) {
            pd = &out->data;
            pos = *pd + out->count;
            VecInsert(out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}


SPRCACHE *fn_1_1BDDC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1C9DC(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


SPRCACHE *fn_1_1BE58(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1C3DC(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


SPRCACHE *fn_1_1BEDC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1C3DC(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


/* map::find-like lower bound lookup. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BF58 {
extern "C" __iterator fn_1_1BF58(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* map::insert(pair): returns {node, inserted}. */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C064 {
extern "C" __int_map::node *fn_1_1D144(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1C064(__int_map *self, const s32 &key)
{
    __int_map::node *before = 0;
    __int_map::node *parent = reinterpret_cast<__int_map::node *>(&self->node_root.second());
    __int_map::node *p = static_cast<__int_map::node *>(self->root());
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(key, p->value)) {
            p = static_cast<__int_map::node *>(p->left);
            left = true;
        } else {
            before = parent;
            p = static_cast<__int_map::node *>(p->right);
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(before->value, key)) {
        return fn_1_1D144(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* Erase by key: returns 1 when an entry was removed. */
u8 fn_1_1C18C(SPRCACHE *m, s32 *key)
{
    SPRITER res2;
    SPRITER res;
    SPRITER endit;
    SPRITER it;
    SPRNODE *cur;
    SPRNODE *best;
    s32 *ka;
    s32 *kb;
    SPRNODE **rp;
    SPRNODE *best2;
    SPRNODE *e4;
    SPRNODE *e2;
    SPRNODE **ra;
    SPRNODE **ba;
    u8 *cp;
    SPRNODE **ea;
    u8 *cp2;
    u8 *volatile c;
    u8 *volatile c2;
    SPRNODE *volatile e;
    SPRNODE *volatile e3;
    SPRITER *volatile pit;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (SPRNODE *)ba;
    while (cur != 0) {
        ka = &cur->key;
        cp = &m->cmp;
        c = cp;
        if ((u8)(*ka < *key) == 0) {
            best = cur;
            cur = cur->left;
        } else {
            cur = cur->right;
        }
    }
    ea = &m->root;
    if (best == (SPRNODE *)ea || (kb = &best->key, cp2 = &m->cmp, c2 = cp2, (u8)(*key < *kb) != 0)) {
        e = (SPRNODE *)&m->root;
        e2 = e;
        res.n = e2;
    } else {
        best2 = best;
        res.n = best2;
    }
    res2 = res;
    e3 = (SPRNODE *)&m->root;
    e4 = e3;
    endit.n = e4;
    if (res2.n == endit.n) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_1D2AC(m, &pit->n);
    return 1;
}


/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C2D0 {
extern "C" __iterator fn_1_1C2D0(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (!self->comp()(static_cast<__int_map::node *>(p)->value, key)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    if (found == reinterpret_cast<__node_base *>(&self->node_root.second())
        || self->comp()(key, static_cast<__int_map::node *>(found)->value)) {
        return self->end();
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Child deleters of the tree erase. */
#define EB3(c) \
    if ((c)->left != 0) { \
        fn_1_1C3DC(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1C3DC(m, (c)->right); \
    } \
    fn_1_1C844(m); \
    fn_1_1D5C4(m, &(c)->key); \
    fn_1_1D59C(fn_1_1C83C(m), (c), 1);

#define EB2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        EB3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        EB3(c) \
    } \
    fn_1_1C844(m); \
    fn_1_1C83C(m); \
    OpDelete(b);

#define EB1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        EB2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        EB2(b) \
    } \
    fn_1_1D590(m); \
    fn_1_1D58C(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C3DC {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_1C844(Tree *self);
extern "C" void *fn_1_1C83C(Tree *self);
extern "C" void fn_1_1D5C4(void *allocator, Element *element);
extern "C" void fn_1_1D59C(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1D590(Tree *self);
extern "C" void *fn_1_1D58C(TreeNode **root);
extern "C" void fn_1_1C3DC(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_1C3DC(self, node->left);
    }
    if (node->right) {
        fn_1_1C3DC(self, node->right);
    }
    fn_1_1D5C4(fn_1_1C844(self), &node->value);
    fn_1_1D59C(fn_1_1C83C(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1C844(self), &node->value);
    deallocateNode(fn_1_1C83C(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1D590(self), &node->value);
    deallocateNode(fn_1_1D58C(&self->root), node, 1);
}
extern "C" void fn_1_1C3DC(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C844(SPRCACHE *m)
{
}

void *fn_1_1C83C(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

#pragma cplusplus on
namespace std {
namespace __fn_1_1C848 {
extern "C" const bool lbl_1_data_10CE;
extern "C" const bool lbl_1_data_10CF;
extern "C" __int_map::node *fn_1_1CFDC(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1C848(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_1CFDC(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_10CE);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_10CF);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_1C99C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}

/* Child deleters of the tree erase. */
#define EA3(c) \
    if ((c)->left != 0) { \
        fn_1_1C9DC(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1C9DC(m, (c)->right); \
    } \
    fn_1_1CE44(m); \
    fn_1_1D5F0(m, &(c)->key); \
    fn_1_1D5C8(fn_1_1CE3C(m), (c), 1);

#define EA2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        EA3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        EA3(c) \
    } \
    fn_1_1CE44(m); \
    fn_1_1CE3C(m); \
    OpDelete(b);

#define EA1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        EA2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        EA2(b) \
    } \
    fn_1_1D598(m); \
    fn_1_1D594(&m->root); \
    OpDelete(a);

/* Frees a subtree (post order). The caller checks for null. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C9DC {
struct Element {
    s32 key;
    void *data;
};
struct TreeNode {
    TreeNode *left;
    TreeNode *right;
    u32 parent;
    Element value;
};
struct Tree {
    u32 count;
    TreeNode *root;
};
extern "C" void *fn_1_1CE44(Tree *self);
extern "C" void *fn_1_1CE3C(Tree *self);
extern "C" void fn_1_1D5F0(void *allocator, Element *element);
extern "C" void fn_1_1D5C8(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_1D598(Tree *self);
extern "C" void *fn_1_1D594(TreeNode **root);
extern "C" void fn_1_1C9DC(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_1C9DC(self, node->left);
    }
    if (node->right) {
        fn_1_1C9DC(self, node->right);
    }
    fn_1_1D5F0(fn_1_1CE44(self), &node->value);
    fn_1_1D5C8(fn_1_1CE3C(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_1CE44(self), &node->value);
    deallocateNode(fn_1_1CE3C(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_1D598(self), &node->value);
    deallocateNode(fn_1_1D594(&self->root), node, 1);
}
extern "C" void fn_1_1C9DC(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy1(self, node->left);
    }
    if (node->right) {
        destroy1(self, node->right);
    }
    destroyElement(self, &node->value);
    deallocateNode(&self->root, node, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1CE44(SPRCACHE *m)
{
}

void *fn_1_1CE3C(SPRCACHE *m)
{
    return &m->root;
}
#pragma dont_inline reset

/* map::insert(pair) for the pre / post hook maps. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CE48 {
extern "C" const bool lbl_1_data_10CC;
extern "C" const bool lbl_1_data_10CD;
extern "C" __int_map::node *fn_1_1D144(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1CE48(__int_map *self, const __int_pair &value)
{
    __node_base *before = 0;
    __node_base *parent = reinterpret_cast<__node_base *>(&self->node_root.second());
    __node_base *p = self->root();
    bool left = true;
    bool first = true;
    while (p) {
        parent = p;
        if (self->comp()(value, static_cast<__int_map::node *>(p)->value)) {
            p = p->left;
            left = true;
        } else {
            before = parent;
            p = p->right;
            left = false;
            first = false;
        }
    }
    if (!before || self->comp()(static_cast<__int_map::node *>(before)->value, value)) {
        p = fn_1_1D144(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_10CC);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_10CD);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


void fn_1_1CF9C(SPRCACHE *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}


/* Allocates a node under `parent`, links it and rebalances. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CFDC {
extern "C" char lbl_1_data_10ED[];
extern "C" void fn_1_103DC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1107[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_10ED> __map_lbl_1_data_10ED;
extern "C" __map_lbl_1_data_10ED::node *fn_1_1CFDC(__map_lbl_1_data_10ED *self, __map_lbl_1_data_10ED::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1107);
    }
    __map_lbl_1_data_10ED::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_103DC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


void fn_1_1D59C(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}


void fn_1_1D5C8(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}
#pragma cplusplus on
namespace std {
namespace __fn_1_1D144 {
extern "C" char lbl_1_data_10ED[];
extern "C" void fn_1_103DC(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_1107[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_10ED> __map_lbl_1_data_10ED;
extern "C" __map_lbl_1_data_10ED::node *fn_1_1D144(__map_lbl_1_data_10ED *self, __map_lbl_1_data_10ED::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_1107);
    }
    __map_lbl_1_data_10ED::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_103DC(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* map::erase(iterator): fixes begin, unlinks, frees the node. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D2AC {
extern "C" void fn_1_18E7C(__node_base *removed, __node_base *root);
extern "C" void fn_1_1D2AC(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_18E7C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}


/* Runs fn on every object of a list; each is moved to the back while its callback runs. */
static u8 LEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}


void fn_1_1D444(LNODE *list, void (*fn)(void *obj))
{
    if (!LEmpty(list)) {
        LNODE tmp;

        LNODE *tp = &tmp;

        fn_1_1D5F4(tp);
        fn_1_1D6E8(list, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1D664(n);
            fn_1_1D6B8(n, list);
            fn(n);
        }
        fn_1_1D600((LNODE *)(&tmp), 0);
    }
}


/* Circular list node init: an empty list points at itself. */
void fn_1_1D5F4(LNODE *n)
{
    n->next = n;
    n->prev = n;
}


/* Registry holder release: clears the registry singleton. */
void *fn_1_1D3E8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_68 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


void *fn_1_1D534(M741VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1D600((LNODE *)v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}


void *fn_1_1D600(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            OpDelete(n);
        }
    }
    return n;
}


void fn_1_1D664(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}


void fn_1_1D688(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}


void fn_1_1D6B8(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

#pragma dont_inline on
void fn_1_1D58C(void *a)
{
}

void fn_1_1D590(SPRCACHE *m)
{
}

void fn_1_1D594(void *a)
{
}

void fn_1_1D598(SPRCACHE *m)
{
}

void fn_1_1D5C4(SPRCACHE *m, s32 *key)
{
}

void fn_1_1D5F0(SPRCACHE *m, s32 *key)
{
}
#pragma dont_inline reset


/* Moves every node of this list to the front of the other list. */
void fn_1_1D6E8(LNODE *thisP, LNODE *other)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LNODE *o = other;
        LNODE *first = thisP->next;
        LNODE *last = thisP->prev;

        thisP->next = thisP;
        thisP->prev = thisP;
        first->prev = o->prev;
        last->next = o;
        o->prev->next = first;
        o->prev = last;
    }
}


/* Merge sort of a next chain: split in half, sort both halves, merge. */
LSN *fn_1_1D828(LSNCMP cmp, LSN *head)
{
    LSN *a;
    LSN *second;

    if (head == 0) {
        return 0;
    }
    if (((LSN *)head)->next == 0) {
        return head;
    }
    a = head;
    second = fn_1_1DED0(a);
    a = fn_1_1D828(cmp, a);
    second = fn_1_1D828(cmp, second);
    return fn_1_1DF24(cmp, a, second);
}


/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_1D770(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1D828(cmp, (LSN *)thisP->next);
        thisP->next = (LNODE *)n;
        p = thisP;
        while (n != 0) {
            ((LNODE *)n)->prev = p;
            p = (LNODE *)n;
            n = n->next;
        }
        thisP->prev = p;
        p->next = thisP;
    }
}


LSN *fn_1_1DED0(LSN *a)
{
    LSN *fast = a->next;

    if (fast != 0) {
        fast = fast->next;
    }
    while (fast != 0) {
        a = a->next;
        fast = fast->next;
        if (fast != 0) {
            fast = fast->next;
        }
    }
    fast = a->next;
    a->next = NULL;
    return fast;
}


/* Listener vtable seen by the listener loops: +0xC and +0x10 are called with the object. */
typedef struct M741LstVtbl_s {
    void *rtti[2];
    void *dtor;
    void (*update3)();
    void (*update4)();
} M741LSTVTBL;

typedef struct M741Lst_s {
    LNODE node;
    M741LSTVTBL *vtbl;
    s32 type;
} M741LST;


/* Merges two sorted next chains. */
LSN *fn_1_1DF24(LSNCMP cmp, LSN *a, LSN *b)
{
    struct {
        LSN *next;
        LSN *prev;
    } head; /* sentinel node */
    LSN **tail = &head.next;

    while (a != 0 && b != 0) {
        if (cmp(a, b) != 0) {
            *tail = a;
            tail = &a->next;
            a = a->next;
        } else {
            *tail = b;
            tail = &b->next;
            b = b->next;
        }
    }
    if (a == 0) {
        *tail = b;
    } else {
        *tail = a;
    }
    return head.next;
}


/* Tells every listener object which camera bit is active and calls its vtable +0xC with it. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1DFD0 {
struct Node {
    Node *link0;
    Node *link4;
};
struct RequestObject : Node {
    virtual ~RequestObject();
    virtual void flagEnabled(s32 request);
    virtual void update();
    u32 flags;
    RequestObject *next() { return static_cast<RequestObject *>(link0); }
};
struct RequestList : Node {
    Node *first_node() { return link0; }
    RequestObject *front() { return static_cast<RequestObject *>(first_node()); }
    Node *end_node() { return this; }
};
extern "C" RequestList lbl_1_bss_104;
extern "C" u32 lbl_1_bss_10C;
extern "C" void fn_1_1DFD0(s32 request)
{
    RequestObject *object = lbl_1_bss_104.front();
    Node *end = lbl_1_bss_104.end_node();
    lbl_1_bss_10C = request;
    for (; object != end; object = object->next()) {
        object->flags |= 1U << request;
        object->flagEnabled(request);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* 0 when some listener already has the current camera bit set, else 1. */
s32 fn_1_1E068(void)
{
    M741LST *it;
    M741LST *end;
    s32 bit;
    LNODE *tmp;
    LNODE *tmp2;
    M741LST *next;

    tmp = (LNODE *)lbl_1_bss_104[0];
    tmp2 = tmp;
    it = (M741LST *)tmp2;
    end = (M741LST *)lbl_1_bss_104;
    while (it != end) {
        bit = lbl_1_bss_10C;
        if (it->type & (1 << bit)) {
            return 0;
        }
        next = (M741LST *)it->node.next;
        it = next;
    }
    return 1;
}


/* Per-frame update of every listener object (vtable +0x10). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1E0F4 {
struct Node {
    Node *link0;
    Node *link4;
};
struct RequestObject : Node {
    virtual ~RequestObject();
    virtual void flagEnabled(s32 request);
    virtual void update();
    u32 flags;
    RequestObject *next() { return static_cast<RequestObject *>(link0); }
};
struct RequestList : Node {
    Node *first_node() { return link0; }
    RequestObject *front() { return static_cast<RequestObject *>(first_node()); }
    Node *end_node() { return this; }
};
extern "C" RequestList lbl_1_bss_104;
extern "C" void fn_1_1E0F4(void)
{
    RequestObject *object = lbl_1_bss_104.front();
    Node *end = lbl_1_bss_104.end_node();
    for (; object != end; object = object->next()) {
        object->update();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

/* Listener loop: deletes every object left in the bss_104 list. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1E164 {
struct Node {
    Node *link0;
    Node *link4;
    bool empty() const
    {
        bool result = false;
        if (link0 == this && link0 == link4) {
            result = true;
        }
        return result;
    }
};
struct RequestObject : Node {
    virtual ~RequestObject();
};
struct RequestList : Node {
    Node *last_node() { return link4; }
    RequestObject *back() { return static_cast<RequestObject *>(last_node()); }
};
extern "C" RequestList lbl_1_bss_104;
extern "C" void fn_1_1E164(void)
{
    while (!lbl_1_bss_104.empty()) {
        delete lbl_1_bss_104.back();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


s32 fn_1_1E22C(void)
{
    return lbl_1_bss_10C;
}


void fn_1_1E2EC(void)
{
}


#pragma push
#pragma dont_inline on
void *fn_1_1E2F0(void *obj, s16 del)
{
    if (obj != 0) {
        ((M741OBJ *)obj)->vtbl = (void **)lbl_1_data_1128;
        if (obj != 0) {
            fn_1_1D600((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}
#pragma pop


/* Game shell ctor: registers the singleton, no winners yet. */
GAMESHELL *GameShell_ctor(GAMESHELL *thisP)
{
    s32 i;

    ShellInst = thisP;
    thisP->vtbl = &ShellBaseVtbl;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}


/* Game shell dtor: gives the winners the coin bonus (non-battle minigames) and clears the singleton. */
GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &ShellBaseVtbl;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = ShellInst;
            GAMESHELL *b = a;
            GAMESHELL *shell = b;
            s32 i;

            for (i = 0; i < 8; i++) {
                s32 player = shell->winner[i];

                if (player >= 0 && !_CheckFlag(GAME_FLAG_BATTLE_MG)) {
                    GwPlayer[player].mgCoinBonus = 10;
                }
            }
        }
        if (thisP != 0) {
            ShellInst = NULL;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


#pragma dont_inline on
#pragma dont_inline reset
#pragma cplusplus on
namespace std {
namespace __GameShell_Start {
struct OMOBJ;
struct OMOBJMAN;
extern "C" u8 lbl_1_bss_FC;
class MinigameCore {
public:
    virtual ~MinigameCore();
    virtual void setupObjects(OMOBJMAN *manager) = 0;
    virtual void updateGame();
    virtual void finishGame() = 0;
    s32 winners[4];
    u32 pad14[4];
    s32 returnHistory;
    s32 messageId;
    s32 messageFrames;
    s32 decrementMessageFrames()
    {
        s32 expired = 0;
        if (messageFrames > 0) {
            if ((messageFrames -= 1) == 0) {
                expired = 1;
            }
        }
        return expired;
    }
    s32 returnLevel() { if (lbl_1_bss_FC == 0) { return 1; } return returnHistory; }
};
extern "C" OMOBJMAN *omInitObjMan(s16 objMax, int prio);
extern "C" void omGameSysInit(OMOBJMAN *manager);
extern "C" OMOBJ *omAddObjEx(OMOBJMAN *manager, s16 prio, u16 modelCount, u16 motionCount, s16 group, void (*callback)(OMOBJ *));
extern "C" void GameShell_ObjFunc(OMOBJ *object);
extern "C" void GameShell_Start(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, GameShell_ObjFunc);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset

#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void GameShell_StartActor(GAMESHELL *shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, GameShell_ObjFunc);
}
#pragma cplusplus off


void fn_1_1E5D4(void)
{
    ShellNoFade = 1;
}


#pragma cplusplus on
void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (ShellNoFade == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell;
        GAMESHELL *a;

        a = ShellInst;
        shell = a;
        GameShell_IsFinal(shell);
    }
}


void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    ((M741ShellV *)shell)->update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; /* MATCH HACK */
    (void)done;
}
#pragma cplusplus reset


#pragma cplusplus on
static inline GAMESHELL *ShellGet(void)
{
    return ShellInst;
}

void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        GameShell_IsFinal(shell);
        return;
    }
    ((M741ShellV *)shell)->onExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((M741ShellV *)del)->vdtor(1);
    }
    CharModelKill(-1);
    if (ShellExitNormal == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset


void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *c;
    GAMESHELL *a;
    GAMESHELL *b;
    s32 *w;
    s32 i;

    a = ShellInst;
    b = a;
    c = b;
    w = c->winner;

    for (i = 0; i < 8; i++) {
        if (w[i] < 0) {
            w[i] = player;
            break;
        }
    }
}


s32 GameShell_IsWinner(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *a;
    GAMESHELL *b;
    s32 *winner;
    s32 i;

    a = ShellInst;
    b = a;
    shell = b;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}


/* Shows the "start" message (GMes 2,0). */
void GameShell_MesStart(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}


/* 1 once the message is gone and the shell is in mode 0. */
static u8 ShellIdle(GAMESHELL *shell)
{
    u32 r = shell->mode <= 0;

    return r;
}

s32 GameShell_MesDone(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;
    s32 done = 0;

    if (GMesStatGet(-1) == 0) {
        if (ShellIdle(c)) {
            done = 1;
        }
    }
    return done;
}


void GameShell_MesFinish(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}


/* Sorts the winner list by team group, then shows the winner message (a draw message when empty). */
void GameShell_ShowResult(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = ShellTimeB;
    winner = shell->winner;
    for (n = 0; n < 8; n++) {
        if (winner[n] < 0) {
            break;
        }
        winner[n] |= GwPlayerConf[winner[n]].grp << 16;
    }
    if (n == 0) {
        GMesCreate(2, 2);
        return;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j >= 1 && winner[j - 1] > winner[j]; j--) {
            tmp = winner[j - 1];
            winner[j - 1] = winner[j];
            winner[j] = tmp;
        }
    }
    for (k = 0; k < n; k++) {
        winner[k] &= 0xFFFF;
    }
    for (m = 0; m < 8; m++) {
        chr[m] = (winner[m] < 0) ? -1 : GwPlayerConf[winner[m]].charNo;
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}


void GameShell_ShowRecord(s32 record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = ShellInst;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}


void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}


void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}


void GameShell_Finish(void)
{
    ShellExitNormal = 1;
    omSysExitReq = 1;
}


void fn_1_1ECF4(void)
{
}


void GameShell_FadeOutWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}


void GameShell_FadeInWait(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}


/* Radians to 16 bit angle units. */
static s32 M741_AngToFix(f64 a)
{
    return (s32)(lbl_1_rodata_8B0 * a);
}


/* Wrapped difference of two 16 bit angles. */
static s32 M741_FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}


/* 16 bit angle units back to radians. */
static f32 M741_FixToAng(s32 w)
{
    return lbl_1_rodata_8B8 * w;
}


GAMESHELL *fn_1_1EDB8(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}


void GameShell_InitTimes(void)
{
    ShellTimeA = fn_1_F4(2);
    ShellTimeB = (s32)fn_1_E0(3.5);
    ShellTimeC = (s32)fn_1_E0(3.5);
}


void fn_1_1EE94(void)
{
}


/* Shortest signed angle difference a - b in radians. */
f32 fn_1_1EE98(f64 a, f64 b)
{
    s32 ia = M741_AngToFix(a);
    s32 ib = M741_AngToFix(b);
    s32 df = M741_FixDiff(ia, ib);

    return M741_FixToAng(df);
}


/* Angle difference a - b clamped to +-limit. */
f32 fn_1_1EF50(f64 a, f64 b, f32 limit)
{
    f32 d = fn_1_1EE98(a, b);
    f32 r;

    if (d < -limit) {
        r = -limit;
    } else if (d > limit) {
        r = limit;
    } else {
        r = d;
    }
    return r;
}


void fn_1_1F0B4(M741MODEL *thisP)
{
    if (lbl_1_bss_120 != 0) {
        fn_1_1F678(thisP, 0x4000);
    }
    if (lbl_1_bss_121 != 0) {
        fn_1_1F678(thisP, 0x40000040);
        fn_1_1F678(thisP, 0x40000001);
    }
}


#pragma dont_inline on
M741MODEL *fn_1_1F130(M741MODEL *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    if (lbl_1_bss_120 != 0) {
        fn_1_1F678(thisP, 0x4000);
    }
    if (lbl_1_bss_121 != 0) {
        fn_1_1F678(thisP, 0x40000040);
        fn_1_1F678(thisP, 0x40000001);
    }
    return thisP;
}

M741MODEL *fn_1_1F1CC(M741MODEL *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_1F210(thisP, dataNum);
    return thisP;
}
#pragma dont_inline reset


void fn_1_1F210(M741MODEL *thisP, s32 dataNum)
{
    fn_1_1F630(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1F0B4(thisP);
}


M741MODEL *fn_1_1F2B0(M741MODEL *thisP, void *data)
{
    s16 id = Hu3DHookFuncCreate((HU3D_MODEL_HOOK)data);

    thisP->model = id;
    fn_1_1F0B4(thisP);
    return thisP;
}


s32 fn_1_1F34C(s32 n)
{
    s32 flag = 0;

    switch (n) {
    case 0:
        flag = 1;
        break;
    case 1:
        flag = 2;
        break;
    case 2:
        flag = 4;
        break;
    case 3:
        flag = 8;
        break;
    case 4:
        flag = 0x10;
        break;
    }
    return flag;
}


M741MODEL *fn_1_1F3B8(M741MODEL *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_1F34C(kind));

    thisP->model = id;
    if (lbl_1_bss_120 != 0) {
        fn_1_1F678(thisP, 0x4000);
    }
    if (lbl_1_bss_121 != 0) {
        fn_1_1F678(thisP, 0x40000040);
        fn_1_1F678(thisP, 0x40000001);
    }
    return thisP;
}


#pragma dont_inline on
M741MODEL *fn_1_1F4CC(M741MODEL *thisP, M741MODEL *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    if (lbl_1_bss_120 != 0) {
        fn_1_1F678(thisP, 0x4000);
    }
    if (lbl_1_bss_121 != 0) {
        fn_1_1F678(thisP, 0x40000040);
        fn_1_1F678(thisP, 0x40000001);
    }
    return thisP;
}

M741MODEL *fn_1_1F57C(M741MODEL *thisP, M741MODEL *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    if (lbl_1_bss_120 != 0) {
        fn_1_1F678(thisP, 0x4000);
    }
    if (lbl_1_bss_121 != 0) {
        fn_1_1F678(thisP, 0x40000040);
        fn_1_1F678(thisP, 0x40000001);
    }
    return thisP;
}

s16 fn_1_1F630(M741MODEL *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_1F678(M741MODEL *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_1F6B0(M741MODEL *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}
#pragma dont_inline reset


u32 fn_1_1F6E8(M741MODEL *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}


void fn_1_1F71C(M741MODEL *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}


void fn_1_1F798(M741MODEL *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}


Vec *fn_1_1F7E0(M741MODEL *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}


void fn_1_1F828(M741MODEL *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}


Vec *fn_1_1F870(M741MODEL *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}


void fn_1_1F8B8(M741MODEL *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}


f32 fn_1_1F908(M741MODEL *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}


void fn_1_1F944(M741MODEL *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}


void fn_1_1F98C(M741MODEL *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}


void fn_1_1F9D4(M741MODEL *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}


void fn_1_1FA0C(M741MODEL *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}


void fn_1_1FA44(M741MODEL *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}


u8 fn_1_1FA7C(M741MODEL *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}


void fn_1_1FAC8(M741MODEL *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}


void fn_1_1FB30(M741MODEL *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}


void fn_1_1FB74(M741MODEL *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}


void fn_1_1FBB8(M741MODEL *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}


Mtx *fn_1_1FBD8(M741MODEL *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}


void fn_1_1FBF8(M741MODEL *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}


void fn_1_1FC60(M741MODEL *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}


HSF_OBJECT *fn_1_1FCA4(M741MODEL *thisP, char *name)
{
    HSF_OBJECT *obj = Hu3DModelObjPtrGet((s16)thisP->model, name);

    return obj;
}


void fn_1_1FCF0(M741MODEL *thisP, M741VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            VecInsert((M741INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}


M741INTVEC *fn_1_1FE34(M741INTVEC *thisP, s16 del)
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


M741INTVEC *fn_1_1FEC8(M741INTVEC *thisP, s16 del)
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
namespace __fn_1_1FF54 {
struct HSF_OBJECT {
    char *name;
    u8 pad4[0x140];
};
struct HSF_DATA {
    u8 pad0[0x4C];
    HSF_OBJECT *object;
    u8 pad50[0x1C];
    s16 objectNum;
};
struct HU3D_MODEL {
    u8 pad0[0xC4];
    HSF_DATA *hsf;
    u8 padC8[0x6C];
};
extern "C" HU3D_MODEL *Hu3DData;
extern "C" int strcmp(const char *a, const char *b);
template <class T> struct PointerList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    u32 size() const { return count; }
    bool empty() const { return count == 0; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &operator[](u32 index) { return storage_ref()[index]; }
    void clear() { count = 0; }
    void push_back(const T &value);
};
typedef PointerList<u32> WordList;
extern "C" void VecInsert(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_20CDC(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { VecInsert(this, end(), 1, value); }
struct NameList {
    WordList words;
    typedef char **iterator;
    iterator begin() { return reinterpret_cast<iterator>(words.begin()); }
    iterator end() { return reinterpret_cast<iterator>(words.end()); }
    u32 size() const { return words.size(); }
    bool empty() const { return words.empty(); }
    char *&operator[](u32 index) { return reinterpret_cast<char *&>(words[index]); }
    void clear() { words.clear(); }
    void push_back(char *const &name)
    {
        const u32 &word = reinterpret_cast<const u32 &>(name);
        VecInsert(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_20CDC(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_1FF54(s16 *model, NameList *found, NameList *names)
{
    u32 n;
    found->clear();
    if (*model >= 0) {
        HSF_DATA *hsf = Hu3DData[*model].hsf;
        s32 i;
        HSF_OBJECT *object = hsf->object;
        for (i = 0; i < hsf->objectNum; i++, object++) {
            found->push_back(object->name);
        }
    }
    if (!found->empty() && !names->empty()) {
        for (n = 0; n < names->size(); n++) {
            for (NameList::iterator it = found->begin(); it != found->end(); ++it) {
                if (strcmp((*names)[n], *it) == 0) {
                    it = found->erase(it) - 1;
                }
            }
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_200D0(M741MODEL *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}


void fn_1_20100(M741MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}


void fn_1_20164(M741MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}


void fn_1_201C8(M741MODEL *thisP)
{

    Hu3DModelShadowReset(thisP->model);
}


void fn_1_201F8(M741MODEL *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}


void fn_1_20228(M741MODEL *thisP, s32 attr)
{

    Hu3DModelShadowMapObjSet(thisP->model, (char *)attr);
}


void fn_1_20260(M741MODEL *thisP)
{

    Hu3DModelShadowMapReset(thisP->model);
}


void fn_1_20290(M741MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}


void fn_1_202F4(M741MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}


void fn_1_20354(M741MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}


void fn_1_203B4(M741MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags |= 0x400;
    t = &obj->mesh.base;
    t->scale.x = 0.0f;
    t->scale.y = 0.0f;
    t->scale.z = 0.0f;
}


void fn_1_20448(M741MODEL *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    HSF_TRANSFORM *t;

    obj->flags &= ~0x400;
    t = &obj->mesh.base;
    t->scale.x = 1.0f;
    t->scale.y = 1.0f;
    t->scale.z = 1.0f;
}


Vec *fn_1_204DC(M741MODEL *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}


void fn_1_2052C(M741MODEL *thisP, f32 lvl)
{
    Hu3DMotionTimeSet(thisP->model, lvl);
}


void fn_1_20564(M741MODEL *thisP, f32 lvl)
{
    Hu3DMotionOverlayTimeSet(thisP->model, lvl);
}


void fn_1_2059C(M741MODEL *thisP, f32 lvl)
{
    Hu3DMotionShapeTimeSet(thisP->model, lvl);
}


void fn_1_205D4(M741MODEL *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}


f32 fn_1_2064C(M741MODEL *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - lbl_1_rodata_8CC;
    }
    return t;
}


f32 fn_1_206D0(M741MODEL *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}


f32 fn_1_20704(M741MODEL *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}


f32 fn_1_20738(M741MODEL *thisP)
{
    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}


f32 fn_1_2076C(M741MODEL *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}


f32 fn_1_207A0(M741MODEL *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}


void fn_1_207D4(M741MODEL *thisP, f32 speed, u8 inFrames)
{
    f64 s;
    f32 sf;
    s32 i;

    if (inFrames != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    sf = s;
    Hu3DMotionSpeedSet(thisP->model, sf);
    Hu3DMotionShiftSpeedSet(thisP->model, sf);
    for (i = 0; i < 4; i++) {
        if (Hu3DData[thisP->model].motIdCluster[i] >= 0) {
            Hu3DMotionClusterSpeedSet(thisP->model, i, sf);
        }
    }
}


void fn_1_208DC(M741MODEL *thisP, f32 speed, u8 inFrames)
{
    f64 s;

    if (inFrames != 0) {
        s = 0.016666666666666666 * (60.0f * speed);
    } else {
        s = speed;
    }
    {
        s16 id = (s16)thisP->model;

        Hu3DMotionShapeSpeedSet(id, s);
    }
}


u8 fn_1_2097C(M741MODEL *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}


s32 fn_1_209E4(M741MODEL *thisP)
{
    u32 attr;
    f32 t;
    f32 mx;
    f32 t0;
    f32 mx0;

    if (Hu3DMotionShapeIDGet((s16)thisP->model) < 0) {
        return 1;
    }
    attr = Hu3DModelMotionAttrGet((s16)thisP->model) & ~0x40000000;
    if (attr & 0x40000040) {
        return 0;
    }
    t0 = Hu3DMotionShapeTimeGet((s16)thisP->model);
    t = t0;
    if (attr & 0x40000100) {
        return t <= 0.0f;
    }
    mx0 = Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
    mx = mx0;
    return t >= mx;
}


u8 fn_1_20B0C(M741MODEL *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}


void fn_1_20B50(M741MODEL *thisP)
{

    Hu3DMotionCalc(thisP->model);
}


void fn_1_20B80(M741MODEL *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}


void fn_1_20BB0(M741MODEL *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}


void fn_1_20BF0(M741MODEL *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}


void fn_1_20C30(M741MODEL *thisP)
{
    Hu3DModelHookReset(thisP->model);
}


void fn_1_20C60(M741MODEL *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}


void fn_1_20CB4(void)
{
    lbl_1_bss_120 = 1;
}


void fn_1_20CC8(void)
{
    lbl_1_bss_121 = 1;
}


void **fn_1_20CDC(M741VEC *v, void **it)
{
    void **end;
    void **dst;
    void **src;
    void ***pd;
    u32 n;
    void **e0;

    pd = (void ***)&v->data;
    e0 = *pd + v->count;
    end = e0;
    n = (end - it) - 1;
    if (n != 0) {
        dst = it;
        for (src = it + 1; src < end;) {
            *dst = *src;
            src++;
            dst++;
        }
    }
    v->count = v->count - 1;
    return it;
}


M741MODEL2 *fn_1_20D6C(M741MODEL2 *m, s32 id)
{
    fn_1_1F1CC(&m->m, id);
    {
        M741VEC *m1 = &m->motions;
        M741VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}


void *fn_1_20DD8(M741VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_21C80(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}


void *fn_1_20E38(M741VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_21C80(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}


M741MODEL2 *fn_1_20E90(M741MODEL2 *m, M741MODEL *src)
{
    fn_1_1F57C(&m->m, src);
    {
        M741VEC *m1 = &m->motions;
        M741VEC *m2 = m1;

        m2->unk0 = 0;
        m2->count = 0;
        m2->data = NULL;
    }
    return m;
}


M741MODEL2 *fn_1_20EFC(M741MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                fn_1_21C80(&m->motions, 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_1F630(&m->m, -1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


void fn_1_20F88(M741MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M741MOTENT *pos;
    M741MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.model;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M741MOTENT *)*pd + c->motions.count;
    fn_1_21648((M741VEC *)&c->motions, (M741MOTENT *)pos, 1, (M741MOTENT *)&ent);
}


typedef struct M739VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M741VECV;

typedef struct M737MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M737MOTENT;

#pragma dont_inline on
void fn_1_21024(M741MODEL2 *c, u32 *keys, s32 n)
{
    const u32 *end = keys + n;
    const u32 *p;

    for (p = keys; p != end; p++) {
        u32 key = *p;
        s16 mot;
        M737MOTENT ent;
        void *d;
        u32 k2;
        void **pd;
        s16 m2;
        s16 mid;
        M737MOTENT *pos;

        d = HuDataSelHeapReadNum(key, 0x10000000, 2);
        mid = (s16)c->m.model;
        mot = Hu3DJointMotion(mid, d);
        m2 = (s16)(s32)mot;
        k2 = key;
        ent.key = k2;
        ent.mot = (s16)m2;
        pd = &c->motions.data;
        pos = (M737MOTENT *)*pd + c->motions.count;
        fn_1_21648((M741VEC *)&c->motions, (M741MOTENT *)pos, 1, (M741MOTENT *)&ent);
    }
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_210E8(M741MODEL2 *c, u32 key, s32 attr)
{
    s16 mot;
    s16 t;
    s16 cur;
    u32 setBits;
    u32 resetBits;
    s16 e0;
    s16 mdl;
    s16 e1;
    s16 e2;

    e0 = (s16)(s32)c->m.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    mot = fn_1_214CC(c, key);
    if (mot != cur) {
        e1 = (s16)(s32)c->m.model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(s32)c->m.model;
        Hu3DMotionSpeedSet(e2, 1.0f);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_1F6B0((M741MODEL *)(&c->m), resetBits);
        fn_1_1F678((M741MODEL *)(&c->m), setBits);
    }
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_211DC(M741MODEL2 *c, u32 key, f32 a, f32 b, u32 flags)
{
    s16 shift;
    s16 mot;
    s16 t;
    s16 sel;
    s16 cur;
    s16 target;
    s16 e0;
    s16 mdl;
    s16 e2;
    s16 e3;
    s16 e4;

    e0 = (s16)(s32)c->m.model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)c->m.model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)c->m.model;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_214CC(c, key);
    if (mot != target) {
        fn_1_1F678((M741MODEL *)(&c->m), 0x40000002);
        e3 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)c->m.model;
        Hu3DMotionShiftSpeedSet(e4, 1.0f);
    }
}
#pragma dont_inline off

void fn_1_212F0(M741MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.model;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_214CC(c, key));
    mdl2 = (s16)(s32)c->m.model;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_8E0);
}

void fn_1_21438(M741CHAR *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_214CC((M741MODEL2 *)c, key), attr);
}

s32 fn_1_21474(M741MODEL2 *volatile c)
{
    s16 mdl = (s16)(s32)c->m.model;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}

s32 fn_1_214B8(M741MOTENT *e, u32 key)
{
    return e->key == key;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_214CC {
typedef pair<u32, s16> MotionRecord;
template <class T> struct RecordList {
    u32 capacity;
    u32 count;
    T *data;
    T *&storage_ref() { return data; }
    T *begin() { return storage_ref(); }
    T *end() { return storage_ref() + count; }
    T &back() { return *(storage_ref() + count - 1); }
    void push_back(const T &value);
};
template <class T, class Second> struct RecordTest {
    u8 (*test)(const T &, Second);
    explicit RecordTest(u8 (*function)(const T &, Second)) : test(function) {}
    u8 operator()(const T &first, Second second) const { return test(first, second); }
};
template <class T, class Second> inline RecordTest<T, Second> record_test(u8 (*function)(const T &, Second))
{
    return RecordTest<T, Second>(function);
}
template <class T, class Second> struct BoundTest {
    RecordTest<T, Second> op;
    Second value;
    BoundTest(const RecordTest<T, Second> &operation, const Second second) : op(operation), value(second) {}
    u8 operator()(const T &first) const { return op(first, value); }
};
template <class T, class Second, class V>
inline BoundTest<T, Second> bind_second(const RecordTest<T, Second> &operation, const V &second)
{
    return BoundTest<T, Second>(operation, second);
}
template <class I, class Predicate> inline I find_if(I first, I last, Predicate predicate)
{
    for (; first != last && !predicate(*first); ++first) {
    }
    return first;
}
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }

extern "C" u8 fn_1_214B8(const MotionRecord &record, u32 dataNum);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_21648((M741VEC *)this, (M741MOTENT *)end(), 1, (M741MOTENT *)&value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_214CC(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_214B8), dataNum));
    if (record == last) {
        createModelMotion(owner, dataNum);
        return owner->motions.back().second;
    }
    return s32(record->second);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


static u32 MVecAllocMax(void)
{
    return 0x1FFFFFFF;
}

static u32 MVecMax2(M741VEC *v)
{
    return MVecAllocMax();
}

static u32 MVecMax(M741VEC *v)
{
    return MVecMax2(v);
}

static u32 MVecCap(M741VEC *v)
{
    return v->unk0;
}

static M741MOTENT *MVecEnd(M741VEC *v)
{
    M741MOTENT **p = (M741MOTENT **)&v->data;

    return *p + v->count;
}

/* Placement construct of a motion entry. */
static M741MOTENT *MotConstruct2(M741MOTENT *p, M741MOTENT *val)
{
    M741MOTENT *r = p;

    if (r != 0) {
        r->key = val->key;
        r->mot = val->mot;
    }
    return r;
}

static M741MOTENT *MotConstruct(M741MOTENT *p, M741MOTENT *val)
{
    return MotConstruct2(p, val);
}

static void MotAssign(M741MOTENT *dst, M741MOTENT *src)
{
    dst->key = src->key;
    dst->mot = src->mot;
}

/* vector<M741MOTENT>::insert(pos, n, value) from the MSL headers: used to cache a created motion. */
void fn_1_21648(M741VEC *v, M741MOTENT *volatile pos, u32 n, M741MOTENT *val)
{
    M741MOTENT *val2;
    M741MOTENT *end;
    M741MOTENT *p;
    M741MOTENT *p1;
    M741MOTENT *q1;
    M741MOTENT *q2;
    M741MOTENT *pf;
    M741MOTENT *r19;
    M741MOTENT *r18;
    M741MOTENT *r17;
    M741MOTENT *q;
    M741VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M741MOTENT *volatile pe;
    volatile u32 newCount;
    M741MOTENT *volatile oldEnd;
    volatile u32 kk;
    M741VEC *volatile vp;
    M741VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M741MOTENT *volatile bs;
    M741MOTENT *volatile bd;


    M741MOTENT *volatile rl1;
    M741MOTENT *volatile rl2;
    M741MOTENT *volatile rl3;
    void *volatile dl;
    M741MOTENT *volatile t_c0;
    M741MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M741VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M741VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M741MOTENT *volatile t_90;
    M741MOTENT *volatile t_8c;
    M741MOTENT *volatile t_88;
    M741MOTENT *volatile t_84;
    M741MOTENT *volatile t_80;
    M741MOTENT *volatile t_7c;
    M741MOTENT *volatile t_78;
    M741MOTENT *volatile t_74;
    M741MOTENT *volatile t_70;
    M741MOTENT *volatile t_6c;
    M741MOTENT *volatile t_68;
    M741MOTENT *volatile t_64;
    M741MOTENT *volatile t_60;
    M741VEC *volatile t_5c;
    M741VEC *volatile t_58;
    M741VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M741MOTENT *volatile t_44;
    void **volatile t_40;
    M741MOTENT *volatile t_3c;
    M741MOTENT *volatile t_38;
    M741MOTENT *volatile t_34;
    M741MOTENT *volatile t_30;
    M741MOTENT *volatile t_2c;
    M741MOTENT *volatile t_28;
    M741MOTENT *volatile t_24;
    M741MOTENT *volatile t_20;
    M741MOTENT *volatile t_1c;
    M741MOTENT *volatile t_18;
    M741MOTENT *volatile t_14;
    M741MOTENT *volatile t_10;
    M741MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_11A8);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M741MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M741_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M741_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M741_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
                q2++;
                pe++;
                v->count++;
            }
            if (end - (after - n) <= val2 && val2 < end) {
                val2 += n;
            }
            bd = end;
            bs = pos + (after - n);
            while (bs > pos) {
                t_bc = bs = bs - 1;
                t_c0 = bd = bd - 1;
                t_c0->key = t_bc->key;
                t_c0->mot = t_bc->mot;
            }
        }
        kk = n;
        pf = pos;
        while (kk != 0) {
            pf->key = val2->key;
            pf->mot = val2->mot;
            pf++;
            kk--;
        }
    } else {
        t_5c = v;
        vp = t_5c;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        newCount = v->count + n;
        t_58 = v;
        if ((u32)t_58->unk0 != 0) {
            t_54 = v;
            t_50 = t_54->unk0;
        } else {
            t_50 = 1;
        }
        cap = t_50;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tp = &tmp;
        nb1 = OpNew(cap * 8);
        if (nb1 == 0) {
            fprintf(&__files[2], lbl_1_data_11C5);
            fn_800F6464();
        }
        nb2 = nb1;
        tmp.data = nb2;
        t_4c = &tmp.unk0;
        *t_4c = cap;
        p = tmp.data;
        t_48 = &v->data;
        t_44 = *t_48;
        q = t_44;
        t_40 = &v->data;
        t_3c = (M741MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M741_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M741_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M741_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
            q++;
            p++;
            tmp.count++;
        }
        if (&tmp != v) {
            sw_b0 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = sw_b0;
            sw_b8 = tmp.data;
            tmp.data = v->data;
            v->data = sw_b8;
            sw_b4 = tmp.count;
            tmp.count = v->count;
            v->count = sw_b4;
        }
        fn_1_21D0C(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

M741VEC *fn_1_21C80(M741VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_21D0C(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_21D0C {
extern "C" void fn_1_21D0C(__vector<__words<2> > *self)
{
    __words<2> *first = self->storage_ref();
    __words<2> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

void fn_1_21D68(M741MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

void fn_1_21DDC(M741MT *r, u32 *key, u32 len)
{
    u32 i;
    u32 j;
    u32 k;

    r->mt[0] = 19650218;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
    i = 1;
    j = 0;
    k = 624 > len ? 624 : len;
    for (; k != 0; k--) {
        r->mt[i] = ((r->mt[i] ^ (1664525U * (r->mt[i - 1] ^ (r->mt[i - 1] >> 30)))) + key[j]) + j;
        i++;
        j++;
        if (i >= 624) {
            r->mt[0] = r->mt[623];
            i = 1;
        }
        if (j >= len) {
            j = 0;
        }
    }
    for (k = 623; k != 0; k--) {
        r->mt[i] = (r->mt[i] ^ (1566083941U * (r->mt[i - 1] ^ (r->mt[i - 1] >> 30)))) - i;
        i++;
        if (i >= 624) {
            r->mt[0] = r->mt[623];
            i = 1;
        }
    }
    r->mt[0] = 0x80000000;
}

u32 fn_1_21FA0(M741MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_920[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_920[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_920[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

u32 fn_1_2212C(M741MT *r)
{
    return fn_1_21FA0(r) >> 1;
}

f32 fn_1_222C4(M741MT *r)
{
    return fn_1_21FA0(r) * lbl_1_rodata_928;
}

f32 fn_1_22488(M741MT *r)
{
    return fn_1_21FA0(r) * lbl_1_rodata_928;
}

f32 fn_1_2264C(M741MT *r)
{
    return (lbl_1_rodata_938 + fn_1_21FA0(r)) * lbl_1_rodata_928;
}

/* Mersenne twister float helpers: 53-bit double in [0,1) and 24-bit float. */
f64 fn_1_22820(M741MT *r)
{
    u32 a = fn_1_21FA0(r) >> 5;
    u32 b = fn_1_21FA0(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_22B98(M741MT *r)
{
    u32 v = fn_1_21FA0(r) >> 9;

    return v * 1.1920929e-7f;
}

M741PARTICLE *fn_1_22D68(M741PARTICLE *p, HU3D_PARTICLE_HOOK cb, ANIMDATA *anim, s32 maxCnt)
{
    s16 id = Hu3DParticleCreate(anim, (s16)maxCnt);
    s16 h1;
    s16 h2;
    HU3D_PARTICLE *pt;

    p->model = id;
    p->cb = cb;
    h1 = (s16)(s32)p->model;
    Hu3DParticleHookSet(h1, fn_1_22F60);
    h2 = (s16)(s32)p->model;
    Hu3DParticleBlendModeSet(h2, 0);
    pt = fn_1_22E7C(p);
    pt->work = p;
    return p;
}

/* Particle wrapper dtor: kills the particle model, then the base wrapper. */
M741PARTICLE *fn_1_22E04(M741PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        s16 id = (s16)(s32)thisP->model;

        Hu3DModelKill(id);
        fn_1_14724((M741MODEL *)thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

void *fn_1_22E7C(M741PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;

    return Hu3DData[(s16)id].hookData;
}

HU3D_PARTICLE_DATA *fn_1_22EB4(M741PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;
    HU3D_PARTICLE *q = Hu3DData[(s16)id].hookData;
    HU3D_PARTICLE *r = q;

    return r->data;
}

HU3D_PARTICLE_DATA *fn_1_22F04(M741PARTICLE *p)
{
    s16 id = (s16)(s32)p->model;
    HU3D_PARTICLE *q = Hu3DData[(s16)id].hookData;
    HU3D_PARTICLE *r = q;

    return r->data + r->maxCnt;
}

void fn_1_22F60(HU3D_MODEL *modelP, HU3D_PARTICLE *particleP, Mtx mtx)
{
    M741PARTICLE *p = particleP->work;

    p->cb(modelP, particleP, mtx);
    DCStoreRangeNoSync(particleP->data, particleP->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_22FC4(M741PARTICLE *p, f32 v)
{
    s16 m = (s16)(s32)(*(M741PARTICLE *volatile *)&p)->model;

    Hu3DParticleScaleSet(m, *(volatile f32 *)&v);
}

void fn_1_23008(M741PARTICLE *p, f32 v)
{
    s16 m = (s16)(s32)(*(M741PARTICLE *volatile *)&p)->model;

    Hu3DParticleTPLvlSet(m, *(volatile f32 *)&v);
}

void *fn_1_23068(M741CHAROBJ *p, s32 slot, s32 arg)
{
    fn_1_23128(p, slot);
    fn_1_1477C(&p->ch, GwPlayerConf[slot].charNo, arg);
    return p;
}

M741CHAROBJ *fn_1_230D0(M741CHAROBJ *p, s16 del)
{
    if (p != 0) {
        fn_1_14918(&p->ch, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

void fn_1_23128(M741CHAROBJ *o, s32 slot)
{
    o->slot = slot;
}

s32 fn_1_23130(void *p)
{
    s32 pad;

    if ((u8)fn_1_231D0(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[((M741CHAROBJ *)p)->slot].padNo;
    }
    return pad;
}

s16 fn_1_23198(M741CHAROBJ *p)
{
    return GwPlayerConf[p->slot].charNo;
}

s16 fn_1_231B4(M741CHAROBJ *p)
{
    return GwPlayerConf[p->slot].grp;
}

s32 fn_1_231D0(void *p)
{
    return GwPlayerConf[((M741CHAROBJ *)p)->slot].iscom != 0;
}

s32 fn_1_231FC(void *p)
{
    return GwPlayerConf[((M741CHAROBJ *)p)->slot].dif;
}

/* Controller rumble for a character's pad (type 0 short, 1 medium, 2 long); only when rumble is enabled. */
#pragma dont_inline on
void fn_1_23218(s32 *self, s32 type, s32 time)
{
    s32 player;

    if (lbl_1_data_11E0 != 0) {
        player = *self;
        if (player >= 0) {
            switch (type) {
            case 0:
                omVibrate(player, time, 4, 4);
                break;
            case 1:
                omVibrate(player, time, 7, 3);
                break;
            case 2:
                omVibrate(player, time, 20, 0);
                return;
            }
        }
    }
}
#pragma dont_inline reset

static s32 M741_ChrIsCom(void *p)
{
    return GwPlayerConf[((M741CHAROBJ *)p)->slot].iscom != 0;
}

/* True when every human player's pad has rumble running (or rumble is off in the settings: then 0). */
typedef struct M784S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M784S16VEC;

#pragma dont_inline on
s32 fn_1_232E8(void)
{
    M784S16VEC v;
    M784S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s16 pad;
    s16 *pp2;
    s32 ok;
    s32 allOk;
    M784S16VEC *pv;
    u16 *old;
    u16 *old2;
    u16 *at;
    s32 t;
    s16 *pp;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_240C0((M741S16VEC *)pv2, 4, &lbl_1_data_11E2);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_241BC((M741S16VEC *)(&v), at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            OpDelete(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        pp = (s16 *)(v.data + j);
        pp2 = pp;
        pad = (s16)*pp2;
        if ((s16)HuPadStatGet(pad) != 0 || (HuPadRumbleGet() & lbl_1_rodata_998[(s16)pad]) != 0) {
            cnt++;
        }
    }
    allOk = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        OpDelete(old2);
    }
    return allOk;
}
#pragma dont_inline off

/* Vector buffer owners: free the buffer, then the object itself. */
M741INTVEC *fn_1_234A0(M741INTVEC *thisP, s16 del)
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

M741INTVEC *fn_1_23534(M741INTVEC *thisP, s16 del)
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

/* Pad readers for the character's pad (no pad or COM: 0). */
#pragma cplusplus on
namespace std {
namespace __fn_1_235C0 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" u16 HuPadBtn[4];
extern "C" s32 fn_1_235C0(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadBtn[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Buttons newly pressed this frame by the character's pad (0 for COM). */
#pragma cplusplus on
namespace std {
namespace __fn_1_23670 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" u16 HuPadBtnDown[4];
extern "C" s32 fn_1_23670(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadBtnDown[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23720 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" u16 HuPadBtnRep[4];
extern "C" s32 fn_1_23720(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadBtnRep[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_237D0 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadStkXf[4];
extern "C" f32 fn_1_237D0(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadStkXf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23898 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadStkYf[4];
extern "C" f32 fn_1_23898(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadStkYf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23960 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadSubStkXf[4];
extern "C" f32 fn_1_23960(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadSubStkXf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23A28 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadSubStkYf[4];
extern "C" f32 fn_1_23A28(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadSubStkYf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23AF0 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadTrigLf[4];
extern "C" f32 fn_1_23AF0(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadTrigLf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23BB8 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" f32 HuPadTrigRf[4];
extern "C" f32 fn_1_23BB8(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0.0f : HuPadTrigRf[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23C80 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" u8 HuPadDStk[4];
extern "C" s32 fn_1_23C80(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadDStk[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23D2C {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" u8 HuPadDStkRep[4];
extern "C" s32 fn_1_23D2C(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadDStkRep[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma cplusplus on
namespace std {
namespace __fn_1_23DD8 {
struct PlayerConfig {
    s16 character;
    s16 pad;
    s16 difficulty;
    s16 group;
    s16 type;
};
extern "C" PlayerConfig GwPlayerConf[];
struct PlayerInfo {
    s32 playerNo;
    bool isComputer() { return GwPlayerConf[playerNo].type != 0; }
    s32 padNo() { return isComputer() ? -1 : GwPlayerConf[playerNo].pad; }
};
extern "C" u8 HuPadDStkDown[4];
extern "C" s32 fn_1_23DD8(PlayerInfo *self)
{
    s32 pad = self->padNo();
    return pad < 0 ? 0 : HuPadDStkDown[pad];
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

static s32 M783_ChrIsCom(M741CHR *p)
{
    return GwPlayerConf[p->slot].iscom != 0;
}
static s32 M783_ChrPad(M741CHR *p)
{
    return (u8)M783_ChrIsCom(p) ? -1 : GwPlayerConf[p->slot].padNo;
}
s32 fn_1_23E84(M741CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadStkDirGet(pad);
}

s32 fn_1_23F30(M741CHR *p)
{
    s32 pad = M783_ChrPad(p);

    return pad < 0 ? 0 : (u16)(s32)HuPadSubStkDirGet(pad);
}

f32 fn_1_23FDC(M741CHAROBJ *o)
{
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

void fn_1_2402C(u8 a0)
{
    lbl_1_data_11E0 = a0;
}

M741INTVEC *fn_1_2403C(M741INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

/* vector<s16>(n, value) fill constructor body. */
#pragma cplusplus on
namespace std {
namespace __fn_1_240C0 {
extern "C" char lbl_1_data_11F9[];
extern "C" char lbl_1_data_11E4[];
extern "C" void fn_1_240C0(__vector<u16, lbl_1_data_11F9> *self, u32 count, const u16 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_11E4);
        }
        self->storage_ref() = self->allocator_ref().allocate(count);
        self->capacity_ref() = self->size_ = count;
        u16 *out;
        u32 remaining = count;
        out = self->storage_ref();
        for (; remaining != 0; ++out, --remaining) {
            *out = value;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

static u16 *S16V_Begin(M741S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* vector<s16>::insert(pos, n, value). */
#pragma cplusplus on
namespace std {
namespace __fn_1_241BC {
extern "C" char lbl_1_data_11F9[];
extern "C" char lbl_1_data_1213[];
extern "C" void fn_1_241BC(__vector<u16, lbl_1_data_11F9> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_1213);
        }
        if (self->size_ + count <= self->capacity()) {
            u16 *last = self->end();
            u32 tail = last - position;
            const u16 *source = &value;
            if (last - (tail - count) <= source && source < last) {
                source += count;
            }
            if (tail != 0) {
                copy_backward(position, last, last + count);
            }
            fill_n(position, count, *source);
            self->size_ += count;
        } else {
            u32 index = position - self->begin();
            u16 *old = self->storage_ref();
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
            fill_n(self->storage_ref() + index, count, value);
            if (old) {
                copy(old, old + index, self->storage_ref());
                copy(old + index, old + self->size_, self->storage_ref() + index + count);
                self->allocator_ref().deallocate(old, self->capacity_ref());
            }
            self->size_ = newSize;
            self->capacity_ref() = newCapacity;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
void RandSeed(u32 seed)
{
    fn_1_21D68(&RandState, seed);
}

s32 RandNext(void)
{
    return fn_1_2212C(&RandState);
}

s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_2212C(&RandState) % n;
    }
    return r;
}

f32 RandNext2(void)
{
    return fn_1_22B98(&RandState);
}

f32 fn_1_24648(f32 scale)
{
    return scale * fn_1_22820(&RandState);
}

f32 fn_1_24680(f32 a, f32 b)
{
    return a + (b - a) * fn_1_222C4(&RandState);
}

void fn_1_246D0(void)
{
    fn_1_21D68(&RandState, 5489);
}
#pragma dont_inline reset


/* REL entry: allocate the derived game object (0x3A8 bytes), construct it, then start the shell. */
void ObjectSetup(void)
{
    M741GAME *g = (M741GAME *)OpNew(0x3A8);
    GAMESHELL *obj;

    if (g != 0) {
        g = fn_1_2A0(g);
    }
    obj = (GAMESHELL *)g;
    GameShell_Start(obj, 1, 0x2000);
}
