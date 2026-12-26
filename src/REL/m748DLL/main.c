#define M748DLL_IMPL
#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/pad.h"
#include "game/gamework.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgscore.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"

/* ======== Slice 0x1CC44-0x2063C: registry map nodes, intrusive list + merge sort, Hu3D model wrapper ======== */

#include "string.h"
#define STD_DELETE fn_1_1371C
#define STD_NEW fn_1_1361C
#include "REL/std_views.h"


/* m748DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
 * class) runs the game on its own OS thread, and an om object (fn_1_1F594) watches for exit. */

#define GAME_FLAG_BATTLE_MG 0x10010


struct GameShell_s;


/* Shell vtable. The base vtable has null entries for the pure virtuals. */
typedef struct GameShellVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct GameShell_s *(*dtor)(struct GameShell_s *shell, s16 del);
    /* 0x0C */ void (*setup)(struct GameShell_s *shell, OMOBJMAN *objMan);
    /* 0x10 */ void (*update)(struct GameShell_s *shell);
    /* 0x14 */ void (*onExit)(struct GameShell_s *shell);
} GAMESHELLVTBL;


/* Base shell; the derived game object is 0x378 bytes and holds the thread at +0x30. */
typedef struct GameShell_s {
    /* 0x00 */ GAMESHELLVTBL *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty; the group is packed in the high half while sorting */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
} GAMESHELL;


/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

#pragma cplusplus on
/* C++ view of the shell, for virtual calls the way the original makes them. */
struct GameShellObj {
    virtual GameShellObj *Dtor(s16 del);
    virtual void Setup(OMOBJMAN *objMan);
    virtual void Update(void);
    virtual void OnExit(void);
};
#pragma cplusplus reset

#pragma cplusplus on
/* Real member pointer view of a delegate, for calls from C++ regions. */
struct M748Cls;
typedef void (M748Cls::*M748PMF)(void);
typedef void (M748Cls::*M748PMFARG)(void *);
#pragma cplusplus reset

struct M748Vec_s;

struct M748EvMap_s;

struct M748EvNode_s;

 /* defined after M748DELEGATE */

/* Small vector of ints used to pick a random slot (fn_1_1575C inserts). */
typedef struct M748IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M748INTVEC;


/* Derived game object (size 0x378): shell at +0, thread at +0x30, event broadcaster at +0x368. */
typedef struct M748Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ void *broadcasterVtbl;
    /* 0x36C */ u8 broadcasterFlag;
    /* 0x370 */ void *broadcasterData;
    /* 0x374 */ u8 pad374[4];
} M748GAME;


typedef struct M748Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M748DELEGATE;

struct M748Look_s;


typedef struct M748ModelRec_s {
    /* 0x00 */ s16 model;
} M748MODELREC;


/* Scale node of a cell model (fn_1_1F604 returns it): only the scale vector is touched. */
typedef struct M748Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M748NODE;


/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M748View_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ void *vtbl10;
    /* 0x014 */ u8 pad14[0x1B4 - 0x14];
    /* 0x1B4 */ u8 sub1B4[0x1DC - 0x1B4];
    /* 0x1DC */ s32 timer; /* frames until the slide-out starts */
    /* 0x1E0 */ s32 vals[4]; /* camera viewport widths that shrink to targets */
    /* 0x1F0 */ u8 pad1F0[0x1FC - 0x1F0];
    /* 0x1FC */ u8 movieActive;
    /* 0x1FD */ u8 pad1FD[3];
    /* 0x200 */ M748DELEGATE cb;
} M748VIEW;


typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

 /* abort */

#define M748_VEC_MAX 0x3FFFFFFF


/* One entry per camera bit: the range a sound pans over. */
typedef struct M748SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M748SNDVIEW;


/* Value range lo..hi, distance range near..far. */
typedef struct M748Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M748RANGE;


/* Free-list heap behind operator new / delete (new.cpp). Blocks have a 0x20 byte header; size < 0 = in use. */
typedef struct HeapBlk_s HEAPBLK;

struct HeapBlk_s {
    /* 0x00 */ HEAPBLK *prev;
    /* 0x04 */ HEAPBLK *next;
    /* 0x08 */ HEAPBLK *nextFree;
    /* 0x0C */ s32 size;
    /* 0x10 */ u8 pad[0x10];
};


typedef struct OpHeap_s {
    /* 0x00 */ HEAPBLK *freeHead;
    /* 0x04 */ HEAPBLK *last;
    /* 0x08 */ s32 count;
} OPHEAP;


/* Red-black tree node of the sprite cache; bit 0 of parent is the colour (1 = red). */
typedef struct SprNode_s SPRNODE;

typedef struct SprPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ ANIMDATA *val;
} SPRPAIR;


struct SprNode_s {
    /* 0x00 */ SPRNODE *left;
    /* 0x04 */ SPRNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ SPRPAIR pair;
};


/* The map object. `root` doubles as the header node: &root is end(), root is end()->left. */
typedef struct SprCache_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE *begin;
} SPRCACHE;


typedef struct M748Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M748LOOK;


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


typedef struct ZeroV_s {
    s32 v;
} ZEROV;


/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;


/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_12688(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_12688(m, (c)->right); \
    } \
    fn_1_12AF0(m); \
    fn_1_132F8(m, &(c)->pair); \
    fn_1_132D0(fn_1_12AE8(m), (c), 1);


#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_12AF0(m); \
    fn_1_12AE8(m); \
    fn_1_1371C(b);


#define SPR_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        SPR_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        SPR_ERASE2(b) \
    } \
    fn_1_132CC(m); \
    fn_1_132C8(&m->root); \
    fn_1_1371C(a);

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))


/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M748Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M748VEC;


typedef struct M748CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M748CAMENT;


/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_124C8. */
typedef struct M748Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M748VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M748VEC b; /* f32[] sphere radii */
    /* 0x4C */ f32 zmin;
    /* 0x50 */ f32 aspect;
    /* 0x54 */ f32 tanHalf;
    /* 0x58 */ f32 halfW;
    /* 0x5C */ f32 halfH;
    /* 0x60 */ f32 xmin;
    /* 0x64 */ f32 xmax;
    /* 0x68 */ f32 ymax;
    /* 0x6C */ f32 ymin;
    /* 0x70 */ f32 sx;
    /* 0x74 */ f32 sy;
} M748SOLVE;


/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M748Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M748SPHERE;


/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M748Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M748VPORT;


/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M748CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M748CAMMOTION;

struct M748Vec_s;


/* ===== Slice 0x146FC-0x16FD0: char motion cache, event hub (same code as m782DLL, shifted by 0x2948) ===== */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M748Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M748PTMF;


/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M748Bound_s {
    /* 0x0 */ M748PTMF mfn;
    /* 0xC */ void *obj;
} M748BOUND;


/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M748Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M748BOUND bound;
} M748FUNCTOR;


/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M748LookEx_s {
    /* 0x00 */ M748LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M748LOOKEX;


/* Listener set node (std::set<M748FUNCTOR *>, 0x10 bytes). */
typedef struct M748FnNode_s {
    /* 0x0 */ struct M748FnNode_s *left;
    /* 0x4 */ struct M748FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M748FUNCTOR *key;
} FNNODE;


/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M748FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;


/* map<s32, set>::value_type. */
typedef struct M748EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;


/* Event map node (0x1C bytes). */
typedef struct M748EvNode_s {
    /* 0x0 */ struct M748EvNode_s *left;
    /* 0x4 */ struct M748EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;


/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M748EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;


/* An event: key plus two payload words. */
typedef struct M748EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M748EVMSG;


/* A queued event: due time follows the message. */
typedef struct M748QEnt_s {
    /* 0x0 */ M748EVMSG msg;
    /* 0xC */ f32 time;
} M748QENT;


/* The event hub (0x28 bytes, singleton lbl_1_bss_E8). */
typedef struct M748EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M748VEC queue; /* heap of M748QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M748EVHUB;


/* for_each functor: calls fn(element, arg). */
typedef struct M748Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M748CALLER;


/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M748FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;


typedef struct M748EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;


#define IT ((FNNODE **)itp)


/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1802C(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M748CALLER f; \
            M748CALLER g; \
            M748CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_17504; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_18138(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_3E0, (mp)->key); \
        } \
    }


#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_18B64(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_18B64(s, (c)->right); \
    } \
    fn_1_1AE44(fn_1_189C0(s), &(c)->key); \
    fn_1_1AE1C(fn_1_189B8(s), (c), 1);


#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_189C0(s); \
    fn_1_189B8(s); \
    fn_1_1371C(b);


#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1AE0C(s); \
    fn_1_1AE08(&s->root); \
    fn_1_1371C(a);


#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_181F0(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_181F0(m, (c)->right); \
    } \
    fn_1_1AE70(fn_1_189CC(m), &(c)->pair); \
    fn_1_1AE48(fn_1_189C4(m), (c), 1);


#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_189CC(m); \
    fn_1_16EDC(&(b)->pair, -1); \
    fn_1_189C4(m); \
    fn_1_1371C(b);


#define EV_ERASE1(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2(b) \
    } \
    fn_1_1AE18(m); \
    if (&(a)->pair != 0) { \
        fn_1_1ACB8(&(a)->pair.set, -1); \
    } \
    fn_1_1AE14(&m->root); \
    fn_1_1371C(a);


#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1AFAC(fn_1_189B8(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_195B8(dst, (s)->left); \
        fn_1_19D30(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_195B8(dst, (s)->right); \
        fn_1_19D30(&c->right->parent, (u32)c); \
    } \
    fn_1_1AF78(fn_1_189C0(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_19CD4(c, fn_1_19D00(s)); \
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
        FNNODE *tmp = fn_1_1361C(0x10); \
        if (tmp == 0) { \
            fn_1_1C040(lbl_1_data_451); \
        } \
        p = tmp; \
    } \
    p->right = p->left = 0; \
    if ((s)->left != 0) { \
        FNNODE *ls = (s)->left; \
        FN_COPY3(ca, ls, p, left) \
    } \
    if ((s)->right != 0) { \
        FNNODE *rs = (s)->right; \
        FN_COPY3(cb, rs, p, right) \
    } \
    { \
        M748FUNCTOR **kp = &p->key; \
        fn_1_189C0(dst); \
        kp = fn_1_1C038(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_19D00(s); \
        fn_1_19CA8(&p->parent, red != 0); \
    } \
    { \
        FNNODE *t = p; \
        u32 *q; \
        par->fld = t; \
        q = &par->fld->parent; \
        *q = (u32)par | (*q & 1); \
    }


#define RB_PAR(n) ((FNNODE *)((n)->parent & ~1u))

#define RB_RED(n) (((n)->parent & 1) != 0)

#define RB_SETPAR(n, p) ((n)->parent = (u32)(p) | ((n)->parent & 1))

#define RB_SETRED(n) ((n)->parent |= 1)

#define RB_SETBLK(n) ((n)->parent &= ~1u)


/* Left rotation around xp (w = xp->right). */
#define RB_ROTL(xp, w) \
    (xp)->right = (w)->left; \
    if ((w)->left != 0) { \
        RB_SETPAR((w)->left, xp); \
    } \
    RB_SETPAR(w, RB_PAR(xp)); \
    if ((xp) == RB_PAR(xp)->left) { \
        RB_PAR(xp)->left = (w); \
    } else { \
        RB_PAR(xp)->right = (w); \
    } \
    (w)->left = (xp); \
    RB_SETPAR(xp, w);


/* Right rotation around xp (w = xp->left). */
#define RB_ROTR(xp, w) \
    (xp)->left = (w)->right; \
    if ((w)->right != 0) { \
        RB_SETPAR((w)->right, xp); \
    } \
    RB_SETPAR(w, RB_PAR(xp)); \
    if ((xp) == RB_PAR(xp)->right) { \
        RB_PAR(xp)->right = (w); \
    } else { \
        RB_PAR(xp)->left = (w); \
    } \
    (w)->right = (xp); \
    RB_SETPAR(xp, w);


/* Delayed event queue: vector<M748QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M748PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M748QENT *data;
    /* 0xC */ u8 cmp;
} M748PQ;

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;


/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;


/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M748LNode_s {
    /* 0x0 */ struct M748LNode_s *next;
    /* 0x4 */ struct M748LNode_s *prev;
} LNODE;


/* Base of every engine object (see fn_1_1AE5C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M748Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M748OBJ;


typedef struct M748RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;


/* std::map node (0x14 bytes). */
typedef struct M748RegNode_s {
    /* 0x0 */ struct M748RegNode_s *left;
    /* 0x4 */ struct M748RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;


/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M748RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;


/* Registry singleton (bss_14, built by fn_1_1AFA4): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M748Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M748REG;


typedef struct M748RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

/* Map iterator (one node pointer). */
typedef struct M751RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;


/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M748Lsn_s {
    struct M748Lsn_s *next;
} LSN;


typedef u8 (*LSNCMP)(LSN *, LSN *);


/* Mersenne twister state: 624 words and the index. */
typedef struct M748MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M748MT;

extern void ThreadBaseNop(void);
extern s32 ThreadYield(void *thread, s32 arg);
extern FILESTUB __files[];
extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
extern void fn_1_13380(void);
extern f64 fn_1_1368(f64 sec);
extern void *fn_1_1C638(REGMAP *m);
extern void *fn_1_1C640(void *a);
extern void *fn_1_1CC38(REGMAP *m);
extern void *fn_1_1CC40(void *a);
extern void fn_1_1D388(void *a);
extern void fn_1_1D38C(void *a);
extern void fn_1_1D390(void *a);
extern void fn_1_1D394(void *a);
extern void fn_1_1D398(void *alloc, void *p, s32 n);
extern void fn_1_1D3C0(void *alloc, void *p);
extern void fn_1_1D3C4(void *alloc, void *p, s32 n);
extern void fn_1_1D3EC(void *alloc, void *p);
f32 fn_1_2292C(M748MT *r);
extern void fn_800F6464(void);
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern void *lbl_1_bss_18;
extern void *lbl_1_bss_2C;
extern void *lbl_1_bss_30;
extern void *lbl_1_bss_34;
extern void *lbl_1_bss_38;
extern void *lbl_1_bss_3C;
extern void *lbl_1_bss_40;
extern void *lbl_1_bss_44;
extern u16 lbl_1_bss_458;
extern void *lbl_1_bss_460;
extern OPHEAP *lbl_1_bss_468;
extern void *lbl_1_bss_478;
extern void *lbl_1_bss_47C;
extern s32 lbl_1_bss_498;
extern s32 lbl_1_bss_49C;
extern s32 lbl_1_bss_4A0;
extern u8 lbl_1_bss_4A4;
extern u8 lbl_1_bss_4A5;
extern u8 lbl_1_bss_4A8;
extern u8 lbl_1_bss_4A9;
extern M748MT lbl_1_bss_4B0;
extern s32 lbl_1_bss_60;
extern s32 lbl_1_bss_64;
extern s32 lbl_1_bss_68;
extern M748SNDVIEW lbl_1_data_1D0[16];
extern M748RANGE lbl_1_data_290;
extern u16 lbl_1_data_2A0;
extern s32 lbl_1_data_2A4;
extern f32 lbl_1_data_2A8;
extern f32 lbl_1_data_2AC[16];
extern char lbl_1_data_2F0[];
extern char lbl_1_data_30B[];
extern char lbl_1_data_328[];
extern char lbl_1_data_334[];
extern char lbl_1_data_33C[];
extern char lbl_1_data_350[];
extern char lbl_1_data_365[];
extern char lbl_1_data_37F[];
extern char lbl_1_data_39C[];
extern char lbl_1_data_3C0[];
extern char lbl_1_data_3E0[];
extern void *lbl_1_data_418;
extern u8 lbl_1_data_428;
extern u8 lbl_1_data_438;
extern u8 lbl_1_data_439;
extern u8 lbl_1_data_43A;
extern u8 lbl_1_data_43B;
extern char lbl_1_data_43C[];
extern char lbl_1_data_451[];
extern char lbl_1_data_46B[];
extern char lbl_1_data_486[];
extern u8 lbl_1_data_4A8[];
extern M748DELEGATE lbl_1_data_4B8;
extern u8 lbl_1_data_4C4;
extern u8 lbl_1_data_4C5;
extern u8 lbl_1_data_4C6;
extern u8 lbl_1_data_4C7;
extern char lbl_1_data_4E5[];
extern char lbl_1_data_4FF[];
extern GAMESHELLVTBL lbl_1_data_520;
extern u8 lbl_1_data_94[];
extern u32 lbl_1_rodata_C40[2];
extern s32 lbl_1_rodata_920;
extern f32 lbl_1_rodata_9B8;
extern f32 lbl_1_rodata_9BC;
extern f32 lbl_1_rodata_9C0;
extern f32 lbl_1_rodata_A04;
extern f32 lbl_1_rodata_A08;
extern f32 lbl_1_rodata_A18;
extern f32 lbl_1_rodata_A1C;
extern f32 lbl_1_rodata_A20;
extern f32 lbl_1_rodata_A24;
extern f32 lbl_1_rodata_A28;
extern f32 lbl_1_rodata_A2C;
extern f32 lbl_1_rodata_A38;
extern f32 lbl_1_rodata_AB0;
extern f64 lbl_1_rodata_AD8;
extern void fn_1_1D240(LNODE *head, void (*fn)(void *obj));
extern int printf(const char *fmt, ...);

void fn_1_618(void);
void fn_1_12BC(void);
void fn_1_1AAC(void);
void fn_1_3AF4(void);
void fn_1_3AF8(void);
void fn_1_3C1C(void);
void fn_1_E3C4(void);
void fn_1_16938(void);
void fn_1_1693C(void *p, int arg);
void fn_1_169A4(void);
void fn_1_1FCA0(void);
void fn_1_1FE40(void);
M748VIEW *fn_1_3AFC(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_5D54(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_7160(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_78CC(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_7C8C(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_8C14(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_DEEC(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_1326C(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_1AD3C(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_1E404(M748VIEW *thisP, s16 del);
M748VIEW *fn_1_1FD64(M748VIEW *thisP, s16 del);
f32 fn_1_1CC8(f32 sec);
M748INTVEC *fn_1_93A8(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_144CC(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_14728(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_20BC4(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_943C(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_14560(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_147BC(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_20C58(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_D2EC(M748INTVEC *thisP, s16 del);
M748INTVEC *fn_1_15528(M748INTVEC *thisP, s16 del);
void fn_1_1575C(M748INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
GAMESHELL *fn_1_1F308(GAMESHELL *thisP);
GAMESHELL *fn_1_1F38C(GAMESHELL *thisP, s16 del);
void fn_1_1F494(GAMESHELL *shell, s16 objMax, s32 prio);
void fn_1_1F518(GAMESHELL *shell);
void fn_1_1F580(void);
void fn_1_21A44(void);
void fn_1_21A58(void);
void fn_1_1F594(OMOBJ *obj);
void fn_1_1F638(GAMESHELL *shell);
void fn_1_1F6A4(OMOBJ *obj);
void fn_1_1F7A0(s32 player);
s32 fn_1_1F814(s32 player);
void fn_1_1F888(void);
void fn_1_1F8E8(void);
u8 fn_1_1F948(void);
void fn_1_1F9C4(void);
void fn_1_1FBA4(s32 record);
void fn_1_1FC24(void);
void fn_1_1FC50(void);
void fn_1_1FC7C(void);
void fn_1_1FCA4(void *thread);
void fn_1_1FD04(void *thread);
s32 fn_1_12E4(s32 sec);
/* Targets of the thunks below (defined with the game class at the end of the file). */
void fn_1_105C(struct Game_s *game);
struct Game_s *fn_1_E3C(struct Game_s *game, s16 del);

asm void fn_1_137C(void);
asm void fn_1_1384(void);
void fn_1_1EAC(void);
void fn_1_1FDC0(void);
asm void fn_1_168D0(void);
asm void fn_1_168D8(void);
HU3D_CAMERA *fn_1_DF48(u16 mask);
M748SNDVIEW *fn_1_DFAC(u16 mask);
f32 fn_1_E010(Vec *pos, Vec *out, HU3D_CAMERA *cam, M748SNDVIEW *view);
s32 fn_1_E164(f32 dist);
s16 fn_1_E258(f32 *x, s32 *range);
s32 fn_1_E348(s32 id);
void fn_1_E370(s32 id);
void fn_1_E398(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_E3C8(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_E428(s32 layout);
s32 fn_1_E850(u16 mask, Vec *pos);
s16 fn_1_E9D4(u16 mask, Vec *pos);
void fn_1_EC6C(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_F04C(u16 mask, s32 id, Vec *pos);
void fn_1_F30C(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_F5D4(u16 mask, s32 id, Vec *pos);
void fn_1_F9CC(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_FDCC(u16 mask, s32 id, Vec *pos);
void fn_1_1009C(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_1035C(u16 mask, s32 id, Vec *pos);
void fn_1_104FC(u16 mask, s32 charNo, Vec *pos);
void fn_1_10694(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_10AE0(s32 id, s16 pitch);
void fn_1_10B18(u16 mask);
void fn_1_10C3C(u16 mask, f32 aspect);
f32 fn_1_10D08(f32 y0, f32 y1, f32 *a, f32 *b);
void fn_1_10E1C(f32 *a, f32 *b, f32 total, f32 m);
void fn_1_10FB8(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1);
void fn_1_1173C(s32 mode);
void fn_1_1183C(s32 on);
void fn_1_11878(s32 on);
void fn_1_118B4(u16 mask);
void fn_1_118D4(u16 mask);
void fn_1_118F8(f32 v);
f32 fn_1_11908(f32 h, f32 w);
void fn_1_11930(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_11A0C(s32 v);
s32 fn_1_11A1C(void);
void fn_1_11A2C(s32 x);
void fn_1_11A70(s32 y);
void fn_1_11AB4(s32 w, s32 h);
void fn_1_11AEC(s32 *xs, s32 nx);
void fn_1_11B34(s32 *ys, s32 ny);
void fn_1_11B7C(s32 *xs, s32 *ys, s32 nx, s32 ny);
void fn_1_11D48(void);
void fn_1_11FA8(void);
SPRCACHE *fn_1_11DC8(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_16BE0(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1C250(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1CE74(SPRCACHE *m, s16 del);
void fn_1_11E4C(void);
void fn_1_12028(void);
ANIMDATA *fn_1_11EE8(s32 id);
void fn_1_120C4(s32 *ids, s32 count);
ANIMDATA *fn_1_121B4(s32 id);
void fn_1_12290(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_123D8(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_17E98(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_17F14(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1CDF8(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1CEF8(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_12454(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_1257C(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_12688(SPRCACHE *m, SPRNODE *n);
void fn_1_1D3F8(SPRCACHE *m, SPRNODE *n);
void fn_1_1D9F8(SPRCACHE *m, SPRNODE *n);
void *fn_1_12AE8(SPRCACHE *m);
void *fn_1_1D858(SPRCACHE *m);
void *fn_1_1DE58(SPRCACHE *m);
void *fn_1_12AF0(void *a);
void *fn_1_1D860(void *a);
void *fn_1_1DE60(void *a);
void fn_1_12AF4(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_12B34(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_12C9C(SPRNODE *x, SPRNODE *root);
void fn_1_130DC(SPRNODE *x, SPRNODE **root);
void fn_1_131A4(SPRNODE *x, SPRNODE **root);
void fn_1_132C8(void *a);
void fn_1_1E5A8(void *a);
void fn_1_1E5B0(void *a);
void fn_1_132CC(void *a);
void fn_1_1E5AC(void *a);
void fn_1_1E5B4(void *a);
void fn_1_132D0(void *alloc, void *p, s32 n);
void fn_1_1E5B8(void *alloc, void *p, s32 n);
void fn_1_1E5E4(void *alloc, void *p, s32 n);
void fn_1_132F8(void *alloc, void *p);
void fn_1_1E5E0(void *alloc, void *p);
void fn_1_1E60C(void *alloc, void *p);
void *fn_1_132FC(s32 size);
asm s32 fn_1_134D4(M748DELEGATE *m);
asm u8 fn_1_13504(M748DELEGATE *a, M748DELEGATE *b);
asm void fn_1_13540(void);
asm void fn_1_13574(void);
asm void __ptmf_scall(void);
asm void fn_1_135D0(void);
M748DELEGATE *fn_1_135F8(s32 adj, M748DELEGATE *src, M748DELEGATE *dst);
void *fn_1_1361C(u32 size);
void *fn_1_1369C(u32 size);
void fn_1_1371C(void *ptr);
void fn_1_13780(void *ptr);
void *fn_1_137E4(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_13878(void *mem, s32 size);
void fn_1_138C8(OPHEAP *h, void *p);
void fn_1_139AC(OPHEAP *h, HEAPBLK *blk);
void fn_1_139F0(OPHEAP *h, void *base0, s32 size);
void *fn_1_13A68(OPHEAP *h, u32 n);
HEAPBLK *fn_1_13AD0(OPHEAP *h, s32 size);
void fn_1_13B28(M748LOOK *look, f32 pitch, f32 yaw);
void fn_1_13BEC(M748LOOK *look, f32 pitch);
void fn_1_13E44(M748LOOK *look, f32 roll);
void fn_1_13EB0(M748LOOK *look);
void fn_1_13F0C(M748LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_13FB4(M748LOOK *look, Mtx m);
void fn_1_14008(M748LOOK *look, Vec *v);
void fn_1_14070(M748LOOK *look, Vec *d);
void fn_1_140C4(void *p);
void fn_1_14158(M748LOOK *look, Vec *pos);
void fn_1_141C4(M748LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_1427C(M748CAMENT *e, u16 bit);
void fn_1_142BC(M748CAMENT *e, u16 bit);
void fn_1_142FC(M748LOOK *look);
f32 fn_1_14334(M748LOOK *look, void *b, M748VEC *list);
M748SOLVE *fn_1_14400(M748SOLVE *s, s16 del);
f32 fn_1_145EC(M748LOOK *look, void *b, void *target);
void fn_1_14848(M748SOLVE *s, M748LOOK *look, void *b, M748VEC *arr);
s32 fn_1_148D8(M748SOLVE *s, M748LOOK *look, M748VEC *arr);
void fn_1_14AA0(M748SOLVE *s, void *b);
void fn_1_14C40(M748SOLVE *s);
void fn_1_14F18(M748SOLVE *s);
void fn_1_14FEC(M748SOLVE *s, void *b);
void fn_1_152FC(M748SOLVE *s, M748LOOK *look);
void fn_1_153C4(M748VPORT *v);
void fn_1_15458(M748VPORT *v, u16 bit);
void *fn_1_155AC(M748VEC *v, s16 del);
void *fn_1_16B28(M748VEC *v, s16 del);
void *fn_1_1B0(M748VEC *v, s16 del);
void *fn_1_D70(M748VEC *v, s16 del);
void *fn_1_16A0(M748VEC *v, s16 del);
void *fn_1_1DF4(M748VEC *v, s16 del);
void *fn_1_3BC4(M748VEC *v, s16 del);
void *fn_1_60BC(M748VEC *v, s16 del);
void *fn_1_6660(M748VEC *v, s16 del);
void *fn_1_6C58(M748VEC *v, s16 del);
void *fn_1_74AC(M748VEC *v, s16 del);
void *fn_1_7504(M748VEC *v, s16 del);
void *fn_1_755C(M748VEC *v, s16 del);
void *fn_1_D370(M748VEC *v, s16 del);
void *fn_1_D3C8(M748VEC *v, s16 del);
void *fn_1_1560C(M748VEC *v, s16 del);
void *fn_1_16B88(M748VEC *v, s16 del);
void *fn_1_1C100(M748VEC *v, s16 del);
void *fn_1_1E550(M748VEC *v, s16 del);
void *fn_1_1F2B0(M748VEC *v, s16 del);
void fn_1_15664(M748VEC *v, u32 n, s32 *valp);
void fn_1_15B14(M748VEC *v, u32 n);
void fn_1_15C48(M748VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_1623C(M748VEC *v, u32 n);
void fn_1_16460(M748VEC *v);
M748VEC *fn_1_164BC(M748VEC *v, s16 del);
M748CAMMOTION *fn_1_16560(M748CAMMOTION *thisP, s32 dataNum, u16 bit);
M748CAMMOTION *fn_1_165F8(M748CAMMOTION *thisP, s16 del);
void fn_1_16688(M748CAMMOTION *thisP, u16 bit);
void fn_1_16714(M748CAMMOTION *thisP, u16 bit);
void fn_1_16770(M748CAMMOTION *thisP);
s32 fn_1_167C4(M748CAMMOTION *thisP);
void fn_1_16870(M748CAMMOTION *thisP);
M748MODELREC *fn_1_168E0(M748MODELREC *thisP, s16 del);
M748MODELREC *fn_1_150(M748MODELREC *r, s16 del);
void *fn_1_16940(void *p);
void fn_1_169A8(M748LOOK *dst, M748LOOK *src);
struct M748Hub_s;
void *fn_1_16A08(struct M748Hub_s *p);
void *fn_1_16AC0(void *p, s16 del);
u8 *fn_1_16C64(u8 *p, s16 del);
EVNODE **fn_1_1802C(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_18138(void *itp);
u8 fn_1_17F90(FNSET *s, M748FUNCTOR **key);
EVPAIR *fn_1_16EDC(EVPAIR *p, s16 del);
EVPAIR *fn_1_16F70(EVPAIR *p, s16 del);
void fn_1_17004(EVMAP *m, M748FUNCTOR *f);
void *fn_1_17094(void *self);
void *fn_1_17168(void *self, s16 del);
void fn_1_1726C(void);
s32 fn_1_17504(M748FUNCTOR *volatile f, void *volatile arg);
void fn_1_1733C(M748EVHUB *hub, M748EVMSG *msg);
void fn_1_17544(M748EVMSG *msg, f32 delay);
void fn_1_177C0(void *p);
void *fn_1_177DC(void *p, s16 del);
void fn_1_178C8(void *f, s32 key);
void fn_1_1791C(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_17BE0(s32 a, s32 b, f32 delay);
void fn_1_16D30(EVMAP *m, s32 key, M748FUNCTOR *f);
void fn_1_181F0(EVMAP *m, EVNODE *n);
void *fn_1_189B8(void *p);
void *fn_1_189C0(void *p);
void *fn_1_189C4(void *p);
void *fn_1_189CC(void *p);
EVINS *fn_1_189D0(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_18B24(void *pv, u8 *a, u8 *b);
void fn_1_18B64(FNSET *s, FNNODE *n);
FNINS *fn_1_18FC4(FNINS *out, FNSET *s, M748FUNCTOR **key);
FNSET *fn_1_19100(FNSET *dst, FNSET *src);
void fn_1_19204(FNSET *s, u8 *a, u8 *b);
FNNODE **fn_1_19244(FNNODE **out, FNSET *s, M748FUNCTOR **key);
EVNODE *fn_1_1932C(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_1946C(FNSET *s, FNNODE *parent, u8 left, u8 upd, M748FUNCTOR **key);
FNNODE *fn_1_195B8(FNSET *dst, FNNODE *src);
void fn_1_19CA8(u32 *p, u8 red);
void fn_1_19CD4(FNNODE *n, u8 red);
u8 fn_1_19D00(FNNODE *n);
void fn_1_19D30(u32 *p, u32 v);
void fn_1_19D44(FNSET *s, FNNODE **it);
void fn_1_19E80(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_1AC60(EVPAIR *out, s32 key, FNSET *set);
void *fn_1_1ACB8(void *sv, s16 del);
void *fn_1_1AD98(void **thisP, s16 del);
f32 fn_1_1ADF0(f32 x);
void fn_1_1AE08(void *p);
void fn_1_1AE0C(void *p);
void *fn_1_1AE10(void *p);
void fn_1_1AE14(void *p);
void fn_1_1AE18(void *p);
void fn_1_1AE1C(void *alloc, void *p, s32 n);
void fn_1_1AE44(void *alloc, void *p);
void fn_1_1AE48(void *alloc, void *p, s32 n);
void fn_1_1AE70(void *alloc, void *elem);
void fn_1_1AE9C(void *alloc, void *dstv, void *srcv);
EVPAIR *fn_1_1AEF0(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1AF3C(FNSET *dst, FNSET *src);
void fn_1_1AF78(void *alloc, s32 *dst, s32 *src);
void *fn_1_1AFAC(void *alloc, u32 n, void *hint);
M748VEC *fn_1_1B010(M748VEC *v, s16 del);
void fn_1_1B09C(M748VEC *vp);
void fn_1_1BDC4(M748QENT *first, M748QENT *last, u8 *cmp);
void fn_1_1BB78(M748QENT *first, M748QENT *last, u8 *cmp);
void fn_1_1BCA0(M748QENT *first, M748QENT *last, u8 *cmp);
M748PQ *fn_1_1BA94(M748PQ *v, u8 *volatile cmp, M748PQ *src);
void fn_1_1B97C(M748VEC *qv);
void fn_1_1B0F8(M748VEC *qv, M748QENT *first, M748QENT *last, u8 *a);
void fn_1_1B278(M748VEC *v, M748QENT *pos, u32 n, M748QENT *val);
void fn_1_1BA00(M748VEC *qv, M748QENT *ent);
void fn_1_1BF4C(M748QENT *first, s32 len, s32 hole, M748QENT *val, u8 *cmp);
void *fn_1_1C038(s32 size, void *p);
void fn_1_1C040(char *msg);
void *fn_1_1C07C(void *obj, s32 type);
void *fn_1_3B58(void *obj, s16 del);
void *fn_1_1C158(void *obj, s16 del);
void *fn_1_1C1C4(M748REG *thisP);
void *fn_1_1C2D4(void *obj, s16 del);
void fn_1_1C500(M748REG *reg, M748OBJ *obj);
void fn_1_1C5E8(void *volatile obj);
void fn_1_1C61C(M748REG *reg, REGPAIR *pair);
void fn_1_1C788(void);
void fn_1_1C938(s32 key, void (*fn)(void));
void fn_1_1CA40(s32 key, void (*fn)(void));
LNODE *fn_1_1CB48(s32 key);
s32 fn_1_1CBD4(s32 key);
void fn_1_1CCC8(s32 key, M748INTVEC *out);
void fn_1_1CF74(REGNODE **out, REGMAP *m, s32 *key);
void fn_1_1D2EC(REGNODE **out, REGMAP *m, s32 *key);
REGPAIR *fn_1_1D080(REGMAP *m, s32 *key);
u8 fn_1_1D1A8(REGMAP *m, s32 *key);
REGINS *fn_1_1D864(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1D9B8(REGMAP *m, u8 *cmp, u8 *cmp2);
REGINS *fn_1_1DE64(REGINS *out, REGMAP *m, REGPAIR *pair);
void fn_1_1DFB8(REGMAP *m, u8 *a, u8 *b);
REGNODE *fn_1_1DFF8(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
REGNODE *fn_1_1E160(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_1E2C8(REGMAP *m, REGNODE **it);
void fn_1_1E460(LNODE *list, void (*fn)(void *obj));
void fn_1_1E610(LNODE *n);
void *fn_1_1E61C(LNODE *n, s16 del);
void fn_1_1E680(LNODE *n);
void fn_1_1E6A4(LNODE *n, LNODE *pos);
void fn_1_1E6D4(LNODE *n, LNODE *pos);
void fn_1_1E704(LNODE *thisP, LNODE *other);
void fn_1_1E78C(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1EEEC(LSN *a);
LSN *fn_1_1E844(LSNCMP cmp, LSN *volatile head);
LSN *fn_1_1EF40(LSNCMP cmp, LSN *a, LSN *b);
void fn_1_1FE44(M748MODELREC *thisP);
M748MODELREC *fn_1_1FEC0(M748MODELREC *thisP, void *data);
M748MODELREC *fn_1_1FF5C(M748MODELREC *thisP, s32 dataNum);
void fn_1_1FFA0(M748MODELREC *thisP, s32 dataNum);
void *fn_1_20040(M748MODELREC *thisP, void *fn);
s32 fn_1_200DC(s32 n);
M748MODELREC *fn_1_20148(M748MODELREC *thisP, s32 charNo, s32 kind);
M748MODELREC *fn_1_2025C(M748MODELREC *thisP, M748MODELREC *volatile src);
M748MODELREC *fn_1_2030C(M748MODELREC *thisP, M748MODELREC *src);
s16 fn_1_203C0(M748MODELREC *thisP, s16 id);
void fn_1_20408(M748MODELREC *thisP, s32 attr);
void fn_1_20440(M748MODELREC *thisP, s32 attr);
u32 fn_1_20478(M748MODELREC *thisP);
void fn_1_204AC(M748MODELREC *thisP, f32 *src);
void fn_1_20528(M748MODELREC *thisP, Vec *v);
Vec *fn_1_20570(M748MODELREC *thisP, Vec *v);
void fn_1_205B8(M748MODELREC *thisP, Vec *v);
Vec *fn_1_20600(M748MODELREC *thisP, Vec *v);
void fn_1_20648(M748MODELREC *thisP, f32 y);
f32 fn_1_20698(M748MODELREC *thisP);
void fn_1_206D4(M748MODELREC *thisP, Vec *v);
void fn_1_2071C(M748MODELREC *thisP, f32 s);
void fn_1_20764(M748MODELREC *thisP, f32 lvl);
void fn_1_2079C(M748MODELREC *thisP, s16 layer);
void fn_1_207D4(M748MODELREC *thisP, u16 bit);
u8 fn_1_2080C(M748MODELREC *thisP, u16 bit);
void fn_1_20858(M748MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_208C0(M748MODELREC *thisP, u8 dynamicF);
void fn_1_20904(M748MODELREC *thisP, Vec *v);
void fn_1_20948(M748MODELREC *thisP, void *p);
Mtx *fn_1_20968(M748MODELREC *thisP);
void fn_1_20988(M748MODELREC *thisP, Mtx src);
void fn_1_209F0(M748MODELREC *thisP, char *objName, Mtx mtx);
M748NODE *fn_1_20A34(M748MODELREC *thisP, const char *name);
void fn_1_20A80(M748MODELREC *thisP, M748VEC *out);
void fn_1_20B2C(M748MODELREC *thisP, M748VEC *out, char *name);
void fn_1_20CE4(M748MODELREC *thisP, M748VEC *out, M748VEC *names);
void fn_1_20E60(M748MODELREC *thisP);
void fn_1_20E90(M748MODELREC *thisP, char *objName);
void fn_1_20EF4(M748MODELREC *thisP, char *objName);
void fn_1_20F58(M748MODELREC *thisP);
void fn_1_20F88(M748MODELREC *thisP);
void fn_1_20FB8(M748MODELREC *thisP, char *objName);
void fn_1_20FF0(M748MODELREC *thisP);
void fn_1_21020(M748MODELREC *thisP, char *objName);
void fn_1_21084(M748MODELREC *thisP, char *objName);
void fn_1_210E4(M748MODELREC *thisP, char *objName);
void fn_1_21144(M748MODELREC *thisP, char *objName);
void fn_1_211D8(M748MODELREC *thisP, char *objName);
Vec *fn_1_2126C(M748MODELREC *thisP, char *objName, Vec *out);
void fn_1_212BC(M748MODELREC *thisP, f32 t);
void fn_1_212F4(M748MODELREC *thisP, f32 t);
void fn_1_2132C(M748MODELREC *thisP, f32 t);
void fn_1_21364(M748MODELREC *thisP, f32 start, f32 end);
f32 fn_1_213DC(M748MODELREC *thisP);
f32 fn_1_21460(M748MODELREC *thisP);
f32 fn_1_21494(M748MODELREC *thisP);
f32 fn_1_214C8(M748MODELREC *thisP);
f32 fn_1_214FC(M748MODELREC *thisP);
f32 fn_1_21530(M748MODELREC *thisP);
void fn_1_21564(M748MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_2166C(M748MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_2170C(M748MODELREC *thisP);
s32 fn_1_21774(M748MODELREC *thisP);
u8 fn_1_2189C(M748MODELREC *thisP);
void fn_1_218E0(M748MODELREC *thisP);
void fn_1_21910(M748MODELREC *thisP);
void fn_1_21940(M748MODELREC *thisP, char *objName, u32 attr);
void fn_1_21980(M748MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_219C0(M748MODELREC *thisP);
void fn_1_219F0(M748MODELREC *thisP, char *objName, s16 dst);
void **fn_1_21A6C(M748VEC *v, void **it);
void fn_1_21AFC(M748MT *r, u32 seed);
void fn_1_21B70(M748MT *r, u32 *key, u32 len);
u32 fn_1_21D34(M748MT *r);
u32 fn_1_21EC0(M748MT *r);
f32 fn_1_22058(M748MT *r);
f32 fn_1_2221C(M748MT *r);
f32 fn_1_223E0(M748MT *r);
f64 fn_1_225B4(M748MT *r);
void fn_1_22AFC(u32 seed);
s32 fn_1_22B2C(void);
f32 fn_1_22BB0(void);
s32 fn_1_22B54(s32 n);
f32 fn_1_22BD8(f32 scale);
f32 fn_1_22C10(f32 a, f32 b);
void fn_1_22C60(void);
/* ==== HAND BEGIN ==== */


/* ======================================================================================================
 * m748DLL game classes (hand written). The engine and container code above is shared with sibling modules.
 * ====================================================================================================== */

#pragma dont_inline reset

/* list::empty() (the result is a real local). */
static u8 M748_ListEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    (void)r; /* MATCH HACK */
    return r;
}

/* Assigning a member function pointer copies it through a temporary. */
#define M748_SET_CB(dst, src) \
    do { \
        M748DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

/* Intrusive list accessors. */
static inline LNODE *LnFirst1(LNODE *h)
{
    return h->next;
}

static inline LNODE *LnFirst2(LNODE *h)
{
    return LnFirst1(h);
}
/* list iterator by value (std::list<T>::iterator) */
typedef struct LIter_s {
    LNODE *n;
} LITER;
static inline LITER LnNextI(LNODE *n)
{
    return *(LITER *)&n->next;
}
static inline LITER LnBeginI(LNODE *h)
{
    return LnNextI(h);
}
static inline LNODE *LnNext(LNODE *n)
{
    return n->next;
}

static inline LNODE *LnLast1(LNODE *h)
{
    return h->prev;
}

static inline LNODE *LnLast2(LNODE *h)
{
    return LnLast1(h);
}

static inline LNODE *LnLast3(LNODE *h)
{
    return LnLast2(h);
}

static inline u8 LnEmptyH(LNODE *h)
{
    u8 empty = 0;

    if (h->next == h && h->next == h->prev) {
        empty = 1;
    }
    return empty;
}

/* A target marker: lives in the circular list lbl_1_bss_C, drawn by a model at +0x3C. */
typedef struct Tgt_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M748DELEGATE cb; /* state callback: data_0 = idle, data_C = collected */
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 done; /* set when the model animation has finished */
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ s32 rnd; /* running phase counter, seeded from the random generator */
    /* 0x34 */ s32 kind;
    /* 0x38 */ s32 id;
    /* 0x3C */ M748MODELREC model;
} TGT;

extern LNODE lbl_1_bss_C;
extern M748DELEGATE lbl_1_data_0;
extern M748DELEGATE lbl_1_data_C;

void fn_1_4C8(TGT *thisP);
void fn_1_538(TGT *thisP);
void fn_1_5D4(TGT *thisP);
void fn_1_3BC(TGT *thisP);
void fn_1_324(TGT *thisP);
void fn_1_208(void);
void fn_1_CB8(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_C58(LNODE *head, void (*fn)(void *));
void fn_1_2F4(void);
s32 fn_1_61C(Vec *out, Vec *pos, f32 maxDist);
s32 fn_1_728(Vec *out);
s32 fn_1_81C(Vec *pos);
u8 fn_1_95C(Vec *out, s32 id);
void fn_1_9F8(void);
s32 fn_1_AD4(Vec *a, Vec *b);


/* ---- game object (size 0x3A0): shell at +0, thread at +0x30, event broadcaster at +0x368, timer at +0x398 ---- */

typedef struct Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ u8 broadcaster[0x30];
    /* 0x398 */ u8 timer[8];
} GAME;

extern u8 lbl_1_data_18[];
extern M748DELEGATE lbl_1_data_60;
extern s32 lbl_1_bss_20;
extern s32 lbl_1_bss_24;
extern s32 lbl_1_bss_28;

extern void *fn_1_2379C(void *thread, s32 stack);
extern void *fn_1_23818(void *thread, s16 del);
extern void *fn_1_23E44(void *timer, s32 arg);
extern MGTIMER **fn_1_23EDC(void *timer, s32 arg);
extern void fn_1_23F30(void *timer, s32 frames, s32 a, s32 b);
extern void fn_1_240D8(void *timer, s32 mode);
extern void fn_1_2418C(void *timer);
extern void fn_1_1FC24(void);
extern void fn_1_1FC7C(void);
extern void fn_1_1F888(void);
extern void fn_1_1F8E8(void);
extern void fn_1_1C788(void);
extern s32 fn_1_12E4(s32 sec);
extern void *fn_1_1C1C4(M748REG *thisP);
extern void *fn_1_1C2D4(void *obj, s16 del);
void fn_1_208(void);
void fn_1_2F4(void);
void fn_1_324(TGT *thisP);
void fn_1_3BC(TGT *thisP);
void fn_1_4C8(TGT *thisP);
void fn_1_538(TGT *thisP);
void fn_1_5D4(TGT *thisP);
s32 fn_1_61C(Vec *out, Vec *pos, f32 maxDist);
s32 fn_1_728(Vec *out);
s32 fn_1_81C(Vec *pos);
u8 fn_1_95C(Vec *out, s32 id);
void fn_1_9F8(void);
s32 fn_1_AD4(Vec *a, Vec *b);
void fn_1_C58(LNODE *head, void (*fn)(void *));
void fn_1_CB8(LNODE *first, LNODE *last, void (*fn)(void *));
GAME *fn_1_DC8(GAME *thisP);
GAME *fn_1_E3C(GAME *thisP, s16 del);
void fn_1_ED4(GAME *game);
void fn_1_1020(GAME *game);
void fn_1_105C(GAME *game);
void fn_1_1190(GAME *game);
void fn_1_12C0(GAME *game);
void fn_1_12EC(void);
f64 fn_1_1368(f64 sec);
void fn_1_1A54(TGT *thisP);
void fn_1_1AA0(TGT *thisP);


/* ---- falling debris: same state-object layout as the target marker, list in lbl_1_bss_54 ---- */

typedef struct Deb_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M748DELEGATE cb; /* state callback: data_48 = fly, data_60 = done */
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 done; /* set when the debris has left the arena */
    /* 0x16 */ u8 pad16[2];
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot; /* only the yaw (+0x34) is used */
    /* 0x3C */ s32 count;
    /* 0x40 */ M748MODELREC model;
} DEB;

extern LNODE lbl_1_bss_54;
extern u8 lbl_1_bss_0[];
extern LNODE lbl_1_bss_48;
extern M748DELEGATE lbl_1_data_48;
extern Vec lbl_1_data_54;
extern Vec lbl_1_rodata_78;
extern s8 lbl_1_bss_5C;
void fn_1_208(void);
void fn_1_2F4(void);
void fn_1_324(register TGT *thisP);
void fn_1_3BC(TGT *thisP);
void fn_1_4C8(TGT *thisP);
void fn_1_538(TGT *thisP);
void fn_1_5D4(TGT *thisP);
s32 fn_1_61C(Vec *out, Vec *pos, f32 maxDist);
s32 fn_1_728(Vec *out);
s32 fn_1_81C(Vec *pos);
u8 fn_1_95C(Vec *out, s32 id);
void fn_1_9F8(void);
s32 fn_1_AD4(Vec *a, Vec *b);
void fn_1_C58(LNODE *head, void (*fn)(void *));
void fn_1_CB8(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_D18(void);
GAME *fn_1_DC8(GAME *thisP);
GAME *fn_1_E3C(GAME *thisP, s16 del);
void fn_1_ED4(GAME *game);
void fn_1_1020(GAME *game);
void fn_1_105C(GAME *game);
void fn_1_1190(GAME *game);
void fn_1_12C0(GAME *game);
void fn_1_12EC(void);
f64 fn_1_1368(f64 sec);
f32 fn_1_138C(Vec *out);
DEB *fn_1_149C(DEB *thisP, M748MODELREC *modelId);
void fn_1_16F8(void);
void fn_1_17E4(void);
void fn_1_1814(register DEB *thisP);
void fn_1_18AC(DEB *thisP);
void fn_1_18EC(DEB *thisP);
void fn_1_1A54(TGT *thisP);
void fn_1_1AA0(TGT *thisP);
u8 fn_1_1AB0(Vec *pos, Vec *vel);
void fn_1_1BFC(void);
void fn_1_1CDC(LNODE *head, void (*fn)(void *));
void fn_1_1D3C(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_1D9C(void);


/* ---- world: owns the 40 target markers, the arena camera model and five marker model ids ---- */

typedef struct World_s {
    /* 0x000 */ LNODE node; /* registered in the object list lbl_1_bss_48C */
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u32 flags; /* bit n set while the event n is pending */
    /* 0x010 */ M748MODELREC cam; /* arena model; its callback is fn_1_3AF4 */
    /* 0x014 */ s32 kind[40]; /* marker kind per slot, from lbl_1_rodata_E8 */
    /* 0x0B4 */ Vec pos[40]; /* marker positions */
    /* 0x294 */ M748MODELREC mdl[5]; /* marker models: 0 = kind 4 (bonus), 1..4 = kinds 0..3 */
} WORLD;

extern LNODE lbl_1_bss_48C;
extern u8 lbl_1_data_80[];
extern u8 lbl_1_data_94[];
extern s32 lbl_1_rodata_E8[40];

extern void fn_1_3AF4(void);
extern void fn_1_20948(M748MODELREC *model, void *owner);


/* ---- particle effects: three small classes (A, B, C), each a list node owning one Hu3D particle model ---- */

typedef struct Par_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s16 model; /* Hu3D particle model id */
    /* 0x0A */ u8 pad0A[2];
    /* 0x0C */ s32 count;
} PAR;

/* Sprite and particle resources loaded by fn_1_5DB0 (singleton lbl_1_bss_14). */
typedef struct Res_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ ANIMDATA *anim[2]; /* [0] = spark sheet, [1] = smoke sheet */
} RES;

extern RES *lbl_1_bss_14;
extern LNODE lbl_1_bss_B4;
extern LNODE lbl_1_bss_D0;
extern LNODE lbl_1_bss_E4;
extern f32 lbl_1_bss_BC;
extern s8 lbl_1_bss_C0;
extern u32 lbl_1_rodata_2C0[36];
extern u8 lbl_1_rodata_3C0[8][4];
extern u8 lbl_1_rodata_41C[4];
extern Vec lbl_1_rodata_3B4;
extern Vec lbl_1_rodata_410;


/* ---- registered objects: camera (bss_18), resources (bss_14), spawner (bss_34), glow (bss_3C) ---- */

/* One player view of the camera rig (size 0x44): eye, up, target, goal eye, goal target, flag. */
typedef struct CamView_s {
    /* 0x00 */ M748CAMENT e;
    /* 0x3C */ u8 pad3C[4];
    /* 0x40 */ u8 flag;
    /* 0x41 */ u8 pad41[3];
} CAMVIEW;

typedef struct Cam_s {
    /* 0x000 */ LNODE node;
    /* 0x008 */ void *vtbl;
    /* 0x00C */ int flags; /* bit n set while event n is pending */
    /* 0x010 */ f32 viewW; /* split point of the four viewports */
    /* 0x014 */ f32 viewH;
    /* 0x018 */ u8 pad18[4];
    /* 0x01C */ CAMVIEW view[4];
    /* 0x12C */ u8 sub12C[0x24];
    /* 0x150 */ s32 state;
    /* 0x154 */ M748DELEGATE cb;
    /* 0x160 */ u8 pad160[4];
    /* 0x164 */ s32 mode;
} CAM;

typedef struct Spawner_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ M748MODELREC model; /* template model copied into each debris */
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ s32 timer;
} SPAWNER;

typedef struct Glow_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ M748MODELREC mdl0; /* lit model */
    /* 0x12 */ M748MODELREC mdl1; /* flash model */
    /* 0x14 */ u8 on;
} GLOW;

extern void *lbl_1_bss_34;
extern void *lbl_1_bss_3C;
extern void *lbl_1_bss_18;
extern u8 lbl_1_bss_A8[];
extern u8 lbl_1_bss_C4[];
extern u8 lbl_1_bss_D8[];
extern u8 lbl_1_data_108[];
extern u8 lbl_1_data_120[];
extern u8 lbl_1_data_138[];
extern u8 lbl_1_data_F0[];
extern M748DELEGATE lbl_1_data_D8;
extern M748DELEGATE lbl_1_data_E4;
extern s32 lbl_1_rodata_2B0[2];


/* ---- score ring: a sprite function draws four coloured arcs, one per player (singleton lbl_1_bss_30) ---- */

typedef struct Ring_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ s16 grp; /* HuSprGrp holding the draw function */
    /* 0x12 */ s16 func; /* sprite function id */
    /* 0x14 */ u8 show; /* fading in while set */
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ f32 alpha; /* 0..255 */
} RING;

extern void *lbl_1_bss_30;
extern LNODE lbl_1_bss_408;
extern f32 lbl_1_bss_F0[];
extern f32 lbl_1_bss_1F8[];
extern f32 lbl_1_bss_300[];
extern f32 lbl_1_bss_370[];
extern f32 lbl_1_bss_3E0;
extern s8 lbl_1_bss_3E4;
extern u8 lbl_1_data_150[];


extern Vec lbl_1_rodata_4C0[4];


/* ---- players: one object per slot in the list lbl_1_bss_408, created in slot order by fn_1_ED4 ---- */

typedef struct Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M748DELEGATE cb; /* state callback (data_168 = initial) */
    /* 0x14 */ s32 idx; /* slot 0..3 */
    /* 0x18 */ s32 chr; /* character number */
    /* 0x1C */ s32 pad; /* controller port, -1 for COM */
    /* 0x20 */ s32 unk20;
    /* 0x24 */ s32 dif; /* COM difficulty */
    /* 0x28 */ f32 yaw; /* heading, degrees */
    /* 0x2C */ f32 bank;
    /* 0x30 */ s32 tick;
    /* 0x34 */ s32 unk34;
    /* 0x38 */ Vec knock; /* push from the last debris hit */
    /* 0x44 */ f32 lean;
    /* 0x48 */ u8 unk48;
    /* 0x49 */ u8 pad49[3];
    /* 0x4C */ Vec tilt;
    /* 0x58 */ Vec pos;
    /* 0x64 */ Vec prev; /* position of the previous frame */
    /* 0x70 */ Vec delta; /* pos - prev */
    /* 0x7C */ Vec unk7C;
    /* 0x88 */ M748MODELREC body;
    /* 0x8A */ M748MODELREC marker;
    /* 0x8C */ u8 unk8C;
    /* 0x8D */ u8 pad8D[3];
    /* 0x90 */ s32 score;
    /* 0x94 */ s32 unk94;
    /* 0x98 */ s32 unk98;
    /* 0x9C */ s32 goalId;
    /* 0xA0 */ Vec goal; /* COM target position */
    /* 0xAC */ s32 unkAC;
    /* 0xB0 */ s32 unkB0;
    /* 0xB4 */ struct M748Buf_s {
        void *a;
        void *b;
        void *data;
    } buf;
} PLAYER;

extern M748DELEGATE lbl_1_data_168;
extern u8 lbl_1_bss_3F8;
extern f32 lbl_1_rodata_508[4];
extern s32 lbl_1_rodata_540[4];
extern s32 lbl_1_rodata_550[16];


extern M748DELEGATE lbl_1_data_190;
extern M748DELEGATE lbl_1_data_19C;
extern void *lbl_1_bss_3F4;


extern Vec lbl_1_rodata_5B4;
extern Vec lbl_1_rodata_5C0;
extern Vec lbl_1_rodata_5CC;
extern Vec lbl_1_rodata_5D8;
extern Vec lbl_1_rodata_5E8;
extern Vec lbl_1_rodata_5F4;
extern void fn_1_20988(M748MODELREC *model, Mtx m);


extern M748DELEGATE lbl_1_data_1A8;


/* ---- HUD (bss_2C): per-player panels, 4 entries of 0x2C bytes from +0x14 ---- */

typedef struct Hud_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ u8 on;
    /* 0x11 */ u8 pad11;
    /* 0x12 */ u8 unk12;
    /* 0x13 */ u8 unk13;
    /* 0x14 */ struct {
        u8 pad0[0xC];
        f32 val;
        u8 pad10[0x2C - 0x10];
    } panel[4];
} HUD;

extern u8 lbl_1_data_1B8[];
extern s32 lbl_1_bss_3E8;
extern s32 lbl_1_bss_3EC;
extern s32 lbl_1_bss_3F0;
extern u8 lbl_1_bss_3FC[];


/* One HUD panel: score box, score number and their layout. */
typedef struct HudPanel_s {
    /* 0x00 */ s16 box; /* MgScoreBox id */
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ MGSCORE *score;
    /* 0x08 */ u8 flag;
    /* 0x09 */ u8 pad9[3];
    /* 0x0C */ f32 val;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ s32 value;
    /* 0x18 */ f32 bx;
    /* 0x1C */ f32 by;
    /* 0x20 */ f32 sx;
    /* 0x24 */ f32 sy;
    /* 0x28 */ f32 width;
} HUDPANEL;

extern void MgScoreBoxPosSet(s16 box, f32 x, f32 y);
extern void MgScoreBoxDispSet(s16 box, BOOL on);
extern void MgScoreBoxTPLvlSet(s16 box, f32 tp);
extern f32 lbl_1_bss_450;
extern s8 lbl_1_bss_454;


extern f32 lbl_1_rodata_800[4][2];


extern Vec lbl_1_rodata_1B8;
extern Vec lbl_1_rodata_1C4;
extern Vec lbl_1_rodata_1D0;
extern f32 lbl_1_bss_80[4];
extern u32 lbl_1_rodata_1A8[4];
extern M748DELEGATE lbl_1_data_A8;
extern M748DELEGATE lbl_1_data_B4;


/* ---- engine object registry: every game object is a list node in lbl_1_bss_48C with a small virtual interface ---- */

typedef struct RegVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *obj, s16 del);
    /* 0x0C */ void (*event)(void *obj, int ev);
    /* 0x10 */ void (*update)(void *obj);
} RVTBL;

typedef struct RegObj_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ RVTBL *vtbl;
    /* 0x0C */ int flags; /* bit n set while event n is pending */
} ROBJ;

/* Registered static destructor record (head lbl_1_bss_470). */
typedef struct AtExit_s {
    /* 0x00 */ struct AtExit_s *next;
    /* 0x04 */ void *(*dtor)(void *obj, s16 del);
    /* 0x08 */ void *obj;
} ATEXIT;

extern ATEXIT *lbl_1_bss_470;
extern s32 lbl_1_bss_494;
extern u8 lbl_1_bss_480[];
extern s32 lbl_1_rodata_50[4];
extern f32 lbl_1_rodata_A30;
extern s32 lbl_1_rodata_918;
extern f32 lbl_1_rodata_A3C;


extern f32 lbl_1_bss_90;
extern s8 lbl_1_bss_94;
extern M748DELEGATE lbl_1_data_C0;


extern f32 lbl_1_bss_98;
extern s8 lbl_1_bss_9C;
extern M748DELEGATE lbl_1_data_CC;
extern f32 lbl_1_rodata_220[4];
extern Vec lbl_1_rodata_258;
extern Vec lbl_1_rodata_264;


extern f32 lbl_1_bss_A0;
extern s8 lbl_1_bss_A4;


extern s32 fn_1_E348(s32 id);


extern s32 lbl_1_rodata_74C[4][3];
extern Vec lbl_1_rodata_77C[4];


extern s32 lbl_1_data_174[];


extern f64 lbl_1_bss_410;
extern s8 lbl_1_bss_418;


extern f64 lbl_1_bss_70;
extern s8 lbl_1_bss_78;
extern char lbl_1_data_70[];


extern f64 lbl_1_bss_430;
extern s8 lbl_1_bss_438;
extern f64 lbl_1_bss_440;
extern s8 lbl_1_bss_448;


extern f32 lbl_1_rodata_6F8[4];
extern f32 lbl_1_rodata_708[4];


extern Vec lbl_1_rodata_640[3];
extern f64 lbl_1_bss_420;
extern s8 lbl_1_bss_428;
#define M748_PROTOS_BEGIN
TGT *fn_1_0(TGT *thisP, M748MODELREC *src, Vec *pos, s32 kind, s32 id);
void fn_1_208(void);
void fn_1_2F4(void);
void fn_1_324(register TGT *thisP);
void fn_1_3BC(TGT *thisP);
void fn_1_4C8(TGT *thisP);
void fn_1_538(TGT *thisP);
void fn_1_5D4(TGT *thisP);
void fn_1_618(void);
s32 fn_1_61C(Vec *out, Vec *pos, f32 maxDist);
s32 fn_1_728(Vec *out);
s32 fn_1_81C(Vec *pos);
u8 fn_1_95C(Vec *out, s32 id);
void fn_1_9F8(void);
s32 fn_1_AD4(Vec *a, Vec *b);
void fn_1_B28(void);
void fn_1_C58(LNODE *head, void (*fn)(void *));
void fn_1_CB8(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_D18(void);
GAME *fn_1_DC8(GAME *thisP);
GAME *fn_1_E3C(GAME *thisP, s16 del);
void fn_1_ED4(GAME *game);
void fn_1_1020(GAME *game);
void fn_1_105C(GAME *game);
void fn_1_1190(GAME *game);
u8 fn_1_1290(GAME *game);
void fn_1_12C0(GAME *game);
void fn_1_12EC(void);
f64 fn_1_1368(f64 sec);
f32 fn_1_138C(Vec *out);
DEB *fn_1_149C(DEB *thisP, M748MODELREC *modelId);
void fn_1_16F8(void);
void fn_1_17E4(void);
void fn_1_1814(register DEB *thisP);
void fn_1_18AC(DEB *thisP);
void fn_1_18EC(DEB *thisP);
void fn_1_1A54(TGT *thisP);
void fn_1_1AA0(TGT *thisP);
u8 fn_1_1AB0(Vec *pos, Vec *vel);
void fn_1_1BFC(void);
void fn_1_1CDC(LNODE *head, void (*fn)(void *));
void fn_1_1D3C(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_1D9C(void);
void ObjectSetup(void);
void fn_1_1F2C(Vec *out);
WORLD *fn_1_1FF0(WORLD *thisP);
WORLD *fn_1_2394(WORLD *thisP, s16 del);
void fn_1_250C(Vec *v);
void fn_1_2750(void *unused, Vec *a, Vec *b, Vec *outA, Vec *outB);
void fn_1_2BF4(WORLD *thisP);
void fn_1_3A68(void);
typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;

typedef struct M725Listener_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
} M748LISTENER;

typedef struct M725Items_s {
    /* 0x00 */ M748LISTENER base;
    /* 0x10 */ M784MODELREC hook;
    /* 0x14 */ Vec pts[7];
    /* 0x68 */ M784MODELREC model;
} M748ITEMS;

void fn_1_3A8C(M748ITEMS *thisP, s32 phase);
CAM *fn_1_3C20(CAM *thisP);
void fn_1_3E74(CAM *thisP, int idx, f32 x, f32 y, f32 w, f32 h);
void fn_1_403C(CAM *thisP, f32 w, f32 h);
void fn_1_484C(CAM *cam, int i, Vec *a, Vec *b);
void fn_1_4914(CAM *cam, int i, Vec *outA, Vec *outB);
void fn_1_4A20(CAM *cam, int i, Vec *outA, Vec *outB);
void fn_1_4B2C(CAM *cam);
void fn_1_4C68(CAM *cam);
void fn_1_4DA4(CAM *thisP);
void fn_1_4E34(CAM *thisP);
f32 fn_1_50CC(Vec *out, int idx);
void fn_1_5260(CAM *thisP);
void fn_1_5674(CAM *thisP);
void fn_1_5AE0(CAM *thisP, s32 mode);
void fn_1_5B30(CAM *thisP, int ev);
void fn_1_5BFC(register CAM *thisP);
void fn_1_5C44(CAM *cam, Vec *out);
CAM *fn_1_5CB8(CAM *thisP, s16 del);
RES *fn_1_5DB0(RES *thisP);
RES *fn_1_5E94(RES *thisP, s16 del);
ANIMDATA *fn_1_5F64(int i);
void fn_1_5F9C(RES *thisP, int ev);
void fn_1_5FB4(void);
PAR *fn_1_5FDC(PAR *thisP, Vec *pos);
PAR *fn_1_6114(PAR *thisP, s16 del);
void fn_1_617C(void);
void fn_1_624C(void);
void fn_1_627C(PAR *thisP);
void fn_1_6300(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
PAR *fn_1_6568(PAR *thisP, Vec *pos);
PAR *fn_1_66B8(PAR *thisP, s16 del);
void fn_1_6720(void);
void fn_1_67F0(void);
void fn_1_6820(PAR *thisP);
void fn_1_68A4(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
PAR *fn_1_6B60(PAR *thisP, Vec *pos);
PAR *fn_1_6CB0(PAR *thisP, s16 del);
void fn_1_6D18(void);
void fn_1_6DE8(void);
void fn_1_6E18(PAR *thisP);
void fn_1_6E9C(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx);
void fn_1_71BC(LNODE *head, void (*fn)(void *));
void fn_1_721C(LNODE *head, void (*fn)(void *));
void fn_1_727C(LNODE *head, void (*fn)(void *));
void fn_1_72DC(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_733C(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_739C(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_73FC(void);
s32 fn_1_75B4(void);
SPAWNER *fn_1_75F0(SPAWNER *thisP);
SPAWNER *fn_1_76C4(SPAWNER *thisP, s16 del);
void fn_1_7788(SPAWNER *thisP);
void fn_1_7864(M748ITEMS *thisP, s32 phase);
GLOW *fn_1_7928(GLOW *thisP);
GLOW *fn_1_7A5C(GLOW *thisP, s16 del);
void fn_1_7B40(GLOW *thisP);
void fn_1_7BB4(GLOW *thisP);
void fn_1_7C64(GLOW *thisP, int ev);
RING *fn_1_7CE8(RING *thisP);
RING *fn_1_82C8(RING *thisP, s16 del);
void fn_1_836C(RING *thisP, int ev);
void fn_1_83D0(RING *thisP);
void fn_1_84D4(HUSPRITE *sprite);
void fn_1_8510(RING *thisP);
void fn_1_85F0(RING *thisP, Vec *pos, f32 score, s32 r, s32 g, s32 b, s32 alpha);
void fn_1_87A0(RING *thisP, s32 alpha);
void fn_1_8AF8(RING *thisP);
u8 fn_1_8C70(void);
f32 fn_1_8C80(Vec *out, int idx);
void fn_1_8E14(void);
PLAYER *fn_1_8EB8(PLAYER *thisP, int idx);
PLAYER *fn_1_94C8(PLAYER *thisP, s16 del);
void fn_1_95CC(Vec *pos);
void fn_1_965C(Vec *pos, f32 *score);
void fn_1_96FC(void);
void fn_1_97A8(PLAYER *thisP);
void fn_1_97C4(PLAYER *thisP);
void fn_1_97F8(void);
u8 fn_1_9C50(void);
void fn_1_9CF8(PLAYER *thisP);
void fn_1_9D3C(PLAYER *thisP);
void fn_1_9DE8(PLAYER *thisP);
void fn_1_9E2C(PLAYER *thisP);
void fn_1_9EAC(void);
void fn_1_9F14(int idx, Vec *a, Vec *b);
void fn_1_A070(int idx, Vec *a, Vec *b);
void fn_1_A1CC(register PLAYER *thisP);
void fn_1_A234(PLAYER *thisP);
void fn_1_A2E4(PLAYER *thisP);
void fn_1_A340(Mtx m, Vec *rot);
void fn_1_A44C(PLAYER *thisP);
u8 fn_1_A6FC(PLAYER *self, Vec *a, Vec *b, Vec *outA, Vec *outB);
void fn_1_AAE8(PLAYER *thisP);
void fn_1_B76C(PLAYER *thisP);
void fn_1_B7D8(PLAYER *thisP);
void fn_1_BA34(PLAYER *thisP, Vec *out);
void fn_1_BBC4(PLAYER *thisP, Vec *in);
void fn_1_BCD8(PLAYER *thisP, f32 v);
void fn_1_BD64(PLAYER *thisP);
void fn_1_C4C4(PLAYER *thisP, Vec *out);
void fn_1_CBCC(Vec *out);
void fn_1_CC90(PLAYER *thisP);
void fn_1_CFC8(PLAYER *thisP, Vec *out);
u8 fn_1_D0AC(PLAYER *thisP);
void fn_1_D420(LNODE *head, void (*fn)(void *));
void fn_1_D480(LNODE *first, LNODE *last, void (*fn)(void *));
void fn_1_D4E0(void);
HUD *fn_1_D56C(HUD *thisP);
void fn_1_D644(HUD *hud, int idx, u8 wide, f32 x, f32 y, f32 w, f32 h);
void fn_1_D854(HUD *hud, int idx, int chr);
void fn_1_DB90(HUD *hud, int idx, int value);
void fn_1_DBA0(HUD *hud, int idx);
void fn_1_DBB4(HUD *hud);
void fn_1_DBC0(HUD *hud, HUDPANEL *p);
void fn_1_DC50(HUD *thisP);
void fn_1_DDF0(HUD *thisP, int ev);
HUD *fn_1_DE50(HUD *thisP, s16 del);
void fn_1_13380(void);
void fn_1_1344C(void *obj, void *dtor, void *node);
void fn_1_13474(void);
void fn_1_154D0(M748VPORT *v, u16 bit);
f32 fn_1_167F8(M748CAMMOTION *thisP);
void fn_1_1EFEC(int ev);
u8 fn_1_1F084(void);
void fn_1_1F110(void);
void fn_1_1F180(void);
s32 fn_1_1F248(void);
void fn_1_1F258(void);
#define M748_PROTOS_END

/* Creates a marker that copies the model record `src`, at *pos. */
#pragma dont_inline on
TGT *fn_1_0(TGT *thisP, M748MODELREC *src, Vec *pos, s32 kind, s32 id)
{
    {
        LNODE *node = &thisP->node;

        fn_1_1E610(node);
    }
    thisP->active = 1;
    thisP->done = 0;
    thisP->pos = *pos;
    thisP->kind = kind;
    thisP->id = id;
    fn_1_2025C(&thisP->model, src);
    fn_1_1E6D4(&thisP->node, &lbl_1_bss_C);
    fn_1_2079C(&thisP->model, 3);
    fn_1_207D4(&thisP->model, 0xF);
    fn_1_20408(&thisP->model, 0x4000);
    fn_1_20408(&thisP->model, 0x40000002);
    fn_1_20440(&thisP->model, 1);
    fn_1_20528(&thisP->model, &thisP->pos);
    thisP->vel.x = thisP->vel.y = thisP->vel.z = 0.0f;
    thisP->rnd = fn_1_22B2C();
    M748_SET_CB(thisP->cb, lbl_1_data_0);
    return thisP;
}
#pragma dont_inline reset

/* Deletes every marker. */
void fn_1_208(void)
{
    while (!M748_ListEmpty(&lbl_1_bss_C)) {
        LNODE *t1 = lbl_1_bss_C.prev;
        LNODE *t2 = t1;
        TGT *t = (TGT *)t2;

        if (t != 0) {
            if (&t->model != 0) {
                if (&t->model != 0) {
                    fn_1_203C0(&t->model, -1);
                }
            }
            if (t != 0) {
                fn_1_1E61C(&t->node, 0);
            }
            fn_1_1371C(t);
        }
    }
}

/* Per frame update of all markers. */
#pragma dont_inline on
void fn_1_2F4(void)
{
    fn_1_C58(&lbl_1_bss_C, (void (*)(void *))fn_1_324);
}
#pragma dont_inline reset

/* Per marker tick: bob while alive, free once the collect animation is done. */
void fn_1_324(register TGT *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 8
        bl __ptmf_scall
        nop
    }
    if (thisP->done == 0) {
        fn_1_3BC(thisP);
    } else if (thisP != 0) {
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_203C0(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        fn_1_1371C(thisP);
    }
}

/* Bobs the marker up and down on a sine wave. */
void fn_1_3BC(TGT *thisP)
{
    f32 ph;
    Vec p;

    thisP->rnd++;
    ph = 360.0f * ((f32)(s32)(thisP->rnd & 0x7F) / 127.0f) - 180.0f;
    p.x = thisP->pos.x;
    p.y = thisP->pos.y + 100.0 * sin(3.141592653589793 * ph / 180.0);
    p.z = thisP->pos.z;
    fn_1_205B8(&thisP->model, &thisP->vel);
    fn_1_20528(&thisP->model, &p);
}

/* Idle state: occasionally spawns a trail particle. */
void fn_1_4C8(TGT *thisP)
{
    if (thisP->kind == 1 && (fn_1_22B2C() & 0xF) == 0) {
        void *p = fn_1_1361C(0x10);

        if (p != 0) {
            p = fn_1_6568(p, &thisP->pos);
        }
    }
}

/* Collected state setup: hides the model and switches the callback. */
void fn_1_538(TGT *thisP)
{
    thisP->active = 0;
    fn_1_20440(&thisP->model, 0x40000002);
    fn_1_20440(&thisP->model, 0x40000001);
    fn_1_212BC(&thisP->model, 0.0f);
    M748_SET_CB(thisP->cb, lbl_1_data_C);
}

/* Collected state: waits for the model animation to finish. */
void fn_1_5D4(TGT *thisP)
{
    if (fn_1_2170C(&thisP->model)) {
        thisP->done = 1;
    }
}

void fn_1_618(void)
{
}

static inline f32 M748_Mag(Vec *v)
{
    return PSVECMag(v);
}

/* Finds the nearest active marker to *pos within maxDist; returns its id (-1 if none) and its position. */
#pragma auto_inline off
s32 fn_1_61C(Vec *out, Vec *pos, f32 maxDist)
{
    f32 best = 28000.0f;
    s32 id = -1;
    TGT *it;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_C.next;
    f2 = first;
    it = (TGT *)f2;
    end = &lbl_1_bss_C;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active) {
            Vec d;
            f32 dist;

            PSVECSubtract(pos, &it->pos, &d);
            dist = M748_Mag(&d);
            if (best > dist && dist < maxDist) {
                best = dist;
                out->x = it->pos.x;
                out->y = it->pos.y;
                out->z = it->pos.z;
                id = it->id;
            }
        }
        next = it->node.next;
        it = (TGT *)next;
    }
    return id;
}
#pragma auto_inline reset

/* Picks a random active marker; returns its id (-1 if none) and its position. */
s32 fn_1_728(Vec *out)
{
    TGT *it;
    LNODE *end;
    LNODE *first;
    LNODE *f2;
    s32 count;
    s32 id;
    s32 k;

    first = lbl_1_bss_C.next;
    f2 = first;
    it = (TGT *)f2;
    end = &lbl_1_bss_C;
    count = 0;
    id = -1;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active) {
            count++;
        }
        next = it->node.next;
        it = (TGT *)next;
    }
    k = (count * (u16)fn_1_22B2C()) >> 16;
    {
        LNODE *first2 = lbl_1_bss_C.next;
        LNODE *f22 = first2;

        it = (TGT *)f22;
        end = &lbl_1_bss_C;
        while ((LNODE *)it != end) {
            if (it->active && --k < 0) {
                out->x = it->pos.x;
                out->y = it->pos.y;
                out->z = it->pos.z;
                id = it->id;
                break;
            }
            {
                LNODE *next = it->node.next;

                it = (TGT *)next;
            }
        }
    }
    return id;
}

/* Collects every active marker closer than 600 to *pos; returns the kind of the last one. */
s32 fn_1_81C(Vec *pos)
{
    TGT *it;
    LNODE *end;
    LNODE *first;
    LNODE *f2;
    s32 kind;

    first = lbl_1_bss_C.next;
    f2 = first;
    it = (TGT *)f2;
    end = &lbl_1_bss_C;
    kind = -1;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active) {
            Vec d;
            f32 dist;

            PSVECSubtract(pos, &it->pos, &d);
            dist = M748_Mag(&d);
            if (dist < 600.0f) {
                fn_1_538(it);
                kind = it->kind;
            }
        }
        next = it->node.next;
        it = (TGT *)next;
    }
    return kind;
}

/* Looks up the marker with the given id. */
#pragma auto_inline off
u8 fn_1_95C(Vec *out, s32 id)
{
    u8 found = 0;
    TGT *it;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    if (id < 0) {
        return found;
    }
    first = lbl_1_bss_C.next;
    f2 = first;
    it = (TGT *)f2;
    end = &lbl_1_bss_C;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->id == id) {
            out->x = it->pos.x;
            out->y = it->pos.y;
            out->z = it->pos.z;
            found = 1;
        }
        next = it->node.next;
        it = (TGT *)next;
    }
    return found;
}
#pragma auto_inline reset

/* Collects every active marker. */
void fn_1_9F8(void)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_C.next;
    LNODE *tmp2 = tmp;
    TGT *it = (TGT *)tmp2;

    end = &lbl_1_bss_C;

    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active) {
            fn_1_538(it);
        }
        next = it->node.next;
        it = (TGT *)next;
    }
}

/* Squared xz distance test: true when b is within 6000 units of a. */
s32 fn_1_AD4(Vec *a, Vec *b)
{
    f64 dx = b->x - a->x;
    f64 dz = b->z - a->z; /* computed but unused: the original only tests x */

    return dx * dx < 36000000.0;
}

/* Marker visibility: shows each marker only for the players within 6000 units. */
void fn_1_B28(void)
{
    Vec pos[4];
    TGT *it;
    LNODE *end;
    CAM *c0;
    CAM *cam;
    LNODE *first;
    LNODE *f2;

    c0 = (CAM *)lbl_1_bss_18;
    cam = c0;
    fn_1_5C44(cam, pos);
    first = lbl_1_bss_C.next;
    f2 = first;
    it = (TGT *)f2;
    end = &lbl_1_bss_C;
    while ((LNODE *)it != end) {
        LNODE *next;
        int mask = 0;
        int i;

        for (i = 0; i < 4; i++) {
            if (fn_1_AD4(&pos[i], &it->pos)) {
                mask |= lbl_1_rodata_50[i];
            }
        }
        if (mask == 0) {
            fn_1_20408(&it->model, 1);
        } else {
            fn_1_207D4(&it->model, (u16)mask);
            fn_1_20440(&it->model, 1);
        }
        next = it->node.next;
        it = (TGT *)next;
    }
}

void fn_1_C58(LNODE *head, void (*fn)(void *))
{
    LNODE *last = head;
    LNODE *cur = head->next;
    LNODE *first = cur;

    fn_1_CB8(first, last, fn);
}

/* Applies fn to each node in [first, last). */
void fn_1_CB8(LNODE *first, LNODE *last, void (*fn)(void *))
{
    while (first != last) {
        fn(first);
        first = LnNext(first);
    }
}

/* Static constructors: build the list heads and register their destructors. */
void fn_1_D18(void)
{
    LNODE *l = &lbl_1_bss_C;
    LNODE *m;

    fn_1_1E610(l);
    m = l;
    fn_1_1344C(m, (void *)fn_1_D70, lbl_1_bss_0);
}

/* Game constructor. */
#pragma dont_inline on
GAME *fn_1_DC8(GAME *thisP)
{
    fn_1_1F308(&thisP->shell);
    fn_1_2379C(thisP->thread, 0x8000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_18;
    *(void **)thisP->thread = lbl_1_data_18 + 0x18;
    fn_1_1C1C4((M748REG *)thisP->broadcaster);
    fn_1_23E44(thisP->timer, 0);
    return thisP;
}
#pragma dont_inline reset

/* Game destructor. */
GAME *fn_1_E3C(GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_18;
        *(void **)thisP->thread = lbl_1_data_18 + 0x18;
        fn_1_23EDC(thisP->timer, -1);
        fn_1_1C2D4(thisP->broadcaster, -1);
        fn_1_23818(thisP->thread, 0);
        fn_1_1F38C(&thisP->shell, 0);
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

/* Vtable 0x0C: seeds the random generator and creates the game parts. */
void fn_1_ED4(GAME *game)
{
    s32 i;
    void *res;
    void *cam;
    void *glow;
    void *ring;
    void *pl;
    void *world;
    void *spawner;
    void *hud;

    fn_1_22AFC(OSGetTick());
    res = fn_1_1361C(0x18);
    if (res != 0) {
        res = fn_1_7928(res);
    }
    cam = fn_1_1361C(0x168);
    if (cam != 0) {
        cam = fn_1_3C20(cam);
    }
    glow = fn_1_1361C(0xC4);
    if (glow != 0) {
        glow = fn_1_D56C(glow);
    }
    ring = fn_1_1361C(0x18);
    if (ring != 0) {
        ring = fn_1_5DB0(ring);
    }
    for (i = 0; i < 4; i++) {
        pl = fn_1_1361C(0xC0);
        if (pl != 0) {
            pl = fn_1_8EB8(pl, i);
        }
    }
    world = fn_1_1361C(0x2A0);
    if (world != 0) {
        world = fn_1_1FF0(world);
    }
    spawner = fn_1_1361C(0x18);
    if (spawner != 0) {
        spawner = fn_1_75F0(spawner);
    }
    hud = fn_1_1361C(0x1C);
    if (hud != 0) {
        hud = fn_1_7CE8(hud);
    }
}

/* Vtable 0x10: hand control to the game thread until it yields, then run the engine updates. */
void fn_1_1020(GAME *game)
{
    ThreadResume(game->thread, 0);
    fn_1_1F110();
    fn_1_96FC();
    fn_1_1C788();
}

/* Vtable 0x2C (thread run): the whole minigame script. Never returns; the shell ends the minigame. */
void fn_1_105C(GAME *game)
{
    s32 scene;
    s32 bgm;

    fn_1_E3C8(1, 0x30, 0x50, 1.2f);
    scene = fn_1_E348(0x66A);
    fn_1_1EFEC(0);
    fn_1_1FC24();
    while (fn_1_1F084() == 0) {
        ThreadYield(game->thread, 0);
    }
    bgm = HuAudBGMPlay(0x36);
    fn_1_1EFEC(1);
    fn_1_1F888();
    while (fn_1_1F948() == 0) {
        ThreadYield(game->thread, 0);
    }
    fn_1_1EFEC(2);
    fn_1_23F30(game->timer, fn_1_12E4(0x2D), 0, 0);
    fn_1_240D8(game->timer, 1);
    while (fn_1_1290(game) == 0) {
        ThreadYield(game->thread, 0);
    }
    fn_1_2418C(game->timer);
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_1190(game);
    fn_1_E370(scene);
    fn_1_1FC7C();
    for (;;) {
        ThreadYield(game->thread, -1);
    }
}

/* Result sequence: jingle for the outcome, then waits bss_28 frames. */
void fn_1_1190(GAME *game)
{
    s32 i;
    u8 flag;

    fn_1_1EFEC(3);
    fn_1_1F8E8();
    while (fn_1_1F948() == 0) {
        ThreadYield(game->thread, 0);
    }
    fn_1_97F8();
    if (_CheckFlag(0x30002) == 0) {
        s32 jingle;

        fn_1_9EAC();
        fn_1_1EFEC(4);
        flag = fn_1_9C50();
        if (fn_1_8C70()) {
            HuAudJinglePlay(0x69);
        } else {
            if (flag) {
                jingle = 0x6A;
            } else {
                jingle = 0x68;
            }
            HuAudJinglePlay((s16)jingle);
        }
        for (i = 0; i < lbl_1_bss_28; i++) {
            ThreadYield(game->thread, 0);
        }
    }
}

u8 fn_1_1290(GAME *game)
{
    extern u8 fn_1_24224(void *timer);

    return fn_1_24224(game->timer);
}

/* Vtable 0x14: exit hook. */
void fn_1_12C0(GAME *game)
{
    fn_1_8E14();
    fn_1_1F180();
}

/* Frame counts for the intro (bss_20) and for the result holds (bss_24, bss_28). */
void fn_1_12EC(void)
{
    lbl_1_bss_20 = 120;
    lbl_1_bss_24 = (s32)fn_1_1368(3.5);
    lbl_1_bss_28 = (s32)fn_1_1368(3.5);
}

#pragma dont_inline on
f64 fn_1_1368(f64 sec)
{
    return 60.0 * sec;
}
#pragma dont_inline reset

/* Picks a random yaw and a start position on a ring; returns the yaw with a small jitter. */
f32 fn_1_138C(Vec *out)
{
    Mtx m;
    f32 ang;

    ang = 360.0f * fn_1_22BB0() - 180.0f;
    PSMTXRotRad(m, 'y', 0.017453292f * ang);
    PSMTXMultVec(m, &lbl_1_rodata_78, out);
    out->y = 2000.0f;
    ang += 30.0f * fn_1_22BB0() - 15.0f;
    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    if (ang < -180.0f) {
        ang += 360.0f;
    }
    return ang;
}

/* Creates a debris object for model `modelId` on a random ring position. */
#pragma dont_inline on
DEB *fn_1_149C(DEB *thisP, M748MODELREC *modelId)
{
    Mtx m;
    f32 ang;
    f32 yaw;

    {
        LNODE *node = &thisP->node;

        fn_1_1E610(node);
    }
    thisP->active = 1;
    thisP->done = 0;
    fn_1_2025C(&thisP->model, modelId);
    fn_1_1E6D4(&thisP->node, &lbl_1_bss_54);
    fn_1_2079C(&thisP->model, 3);
    fn_1_207D4(&thisP->model, 0xF);
    fn_1_20408(&thisP->model, 0x4000);
    fn_1_2071C(&thisP->model, 2.0f);
    fn_1_20440(&thisP->model, 1);
    thisP->rot.x = thisP->rot.z = 0.0f;
    ang = 360.0f * fn_1_22BB0() - 180.0f;
    PSMTXRotRad(m, 'y', 0.017453292f * ang);
    PSMTXMultVec(m, &lbl_1_rodata_78, &thisP->pos);
    thisP->pos.y = 2000.0f;
    ang += 30.0f * fn_1_22BB0() - 15.0f;
    if (ang > 180.0f) {
        ang -= 360.0f;
    }
    if (ang < -180.0f) {
        ang += 360.0f;
    }
    yaw = ang;
    thisP->rot.y = yaw;
    fn_1_18AC(thisP);
    M748_SET_CB(thisP->cb, lbl_1_data_48);
    return thisP;
}
#pragma dont_inline reset

/* Deletes every debris object. */
void fn_1_16F8(void)
{
    while (!M748_ListEmpty(&lbl_1_bss_54)) {
        LNODE *t1 = lbl_1_bss_54.prev;
        LNODE *t2 = t1;
        DEB *t = (DEB *)t2;

        if (t != 0) {
            if (&t->model != 0) {
                if (&t->model != 0) {
                    fn_1_203C0(&t->model, -1);
                }
            }
            if (t != 0) {
                fn_1_1E61C(&t->node, 0);
            }
            fn_1_1371C(t);
        }
    }
}

/* Per frame update of all debris. */
void fn_1_17E4(void)
{
    fn_1_1CDC(&lbl_1_bss_54, (void (*)(void *))fn_1_1814);
}

/* Per debris tick: run the state callback, then free once done. */
void fn_1_1814(register DEB *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 8
        bl __ptmf_scall
        nop
    }
    if (thisP->done == 0) {
        fn_1_18AC(thisP);
    } else if (thisP != 0) {
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_203C0(&thisP->model, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        fn_1_1371C(thisP);
    }
}

/* Pushes the transform to the model. */
void fn_1_18AC(DEB *thisP)
{
    fn_1_205B8(&thisP->model, &thisP->rot);
    fn_1_20528(&thisP->model, &thisP->pos);
}

/* Flying state: leaves a trail, moves along the heading, finishes when out of the arena (r^2 > 6.76e8). */
void fn_1_18EC(DEB *thisP)
{
    Mtx m;

    if (lbl_1_bss_5C == 0) {
        lbl_1_data_54.z = 6000.0f / fn_1_1CC8(1.0f);
        lbl_1_bss_5C = 1;
    }
    if ((thisP->count & 3) == 0) {
        void *p = fn_1_1361C(0x10);

        if (p != 0) {
            p = fn_1_6B60(p, &thisP->pos);
        }
    }
    thisP->count++;
    PSMTXRotRad(m, 'y', 0.017453292f * thisP->rot.y);
    PSMTXMultVec(m, &lbl_1_data_54, &thisP->vel);
    thisP->pos.x += thisP->vel.x;
    thisP->pos.z += thisP->vel.z;
    fn_1_205B8(&thisP->model, &thisP->rot);
    fn_1_20528(&thisP->model, &thisP->pos);
    if (676000000.0f < thisP->pos.x * thisP->pos.x + thisP->pos.z * thisP->pos.z) {
        thisP->done = 1;
    }
}

/* Marker state setup: hides the marker and switches the callback (data_60 = done). */
void fn_1_1A54(TGT *thisP)
{
    thisP->active = 0;
    M748_SET_CB(thisP->cb, lbl_1_data_60);
}

void fn_1_1AA0(TGT *thisP)
{
    thisP->done = 1;
}

/* Destroys every active debris within 300 of *pos; returns 1 if any (and the first hit's velocity in *vel). */
u8 fn_1_1AB0(Vec *pos, Vec *vel)
{
    DEB *it;
    LNODE *end;
    LNODE *first;
    LNODE *f2;
    u8 hit;

    first = lbl_1_bss_54.next;
    f2 = first;
    it = (DEB *)f2;
    end = &lbl_1_bss_54;
    hit = 0;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (it->active) {
            Vec d;
            f32 dist;

            PSVECSubtract(pos, &it->pos, &d);
            dist = M748_Mag(&d);
            if (dist < 300.0f) {
                void *p;

                it->active = 0;
                M748_SET_CB(it->cb, lbl_1_data_60);
                vel->x = it->vel.x;
                vel->y = it->vel.y;
                vel->z = it->vel.z;
                hit = 1;
                p = fn_1_1361C(0x10);
                if (p != 0) {
                    p = fn_1_5FDC(p, &it->pos);
                }
            }
        }
        next = it->node.next;
        it = (DEB *)next;
    }
    return hit;
}

/* Destroys every active debris. */
#pragma dont_inline on
void fn_1_1BFC(void)
{
    LNODE *end;
    LNODE *tmp = lbl_1_bss_54.next;
    LNODE *tmp2 = tmp;
    DEB *it = (DEB *)tmp2;

    end = &lbl_1_bss_54;

    while ((LNODE *)it != end) {
        if (it->active != 0) {
            void *p;

            it->active = 0;
            M748_SET_CB(it->cb, lbl_1_data_60);
            p = fn_1_1361C(0x10);
            if (p != 0) {
                p = fn_1_5FDC(p, &it->pos);
            }
        }
        {
            LNODE *next = it->node.next;

            it = (DEB *)next;
        }
    }
}
#pragma dont_inline reset

void fn_1_1CDC(LNODE *head, void (*fn)(void *))
{
    LNODE *h = head;
    LNODE *f = head->next;
    LNODE *g = f;

    fn_1_1D3C(g, h, fn);
}

void fn_1_1D3C(LNODE *first, LNODE *last, void (*fn)(void *))
{
    while (first != last) {
        fn(first);
        first = LnNext(first);
    }
}

void fn_1_1D9C(void)
{
    LNODE *l = &lbl_1_bss_54;
    LNODE *m;

    fn_1_1E610(l);
    m = l;
    fn_1_1344C(m, (void *)fn_1_1DF4, &lbl_1_bss_48);
}

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void)
{
    GAME *game = fn_1_1361C(0x3A0);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_DC8(game);
    }
    shell = &game->shell;
    fn_1_1F494(shell, 1, 0x2000);
}

/* Random point on the arena ring: x/z rotated by a random yaw, y fixed at 2000. */
void fn_1_1F2C(Vec *out)
{
    Mtx m;
    Vec v;
    f32 ang;

    ang = 360.0f * fn_1_22BB0() - 180.0f;
    PSMTXRotRad(m, 'y', 0.017453292f * ang);
    v.x = v.y = 0.0f;
    v.z = 14000.0f * fn_1_22BB0();
    PSMTXMultVec(m, &v, out);
    out->y = 2000.0f;
}

/* World constructor: places the 40 markers around the arena. */
/* Sets the height of a marker position. */
static inline void WorldSetY(Vec *pos, f32 y)
{
    pos->y = y;
}

WORLD *fn_1_1FF0(WORLD *thisP)
{
    s32 j;
    s32 i;
    WORLD *self = thisP;
    WORLD *self2 = self;

    fn_1_1E610(&self2->node);
    self->vtbl = lbl_1_data_94;
    self->flags = 0;
    fn_1_1E6D4(&self->node, &lbl_1_bss_48C);
    {
        /* the singleton is kept through the camera base (cast back to the world) */
        WORLD *w = (WORLD *)&thisP->cam;

        if (w != 0) {
            w = (WORLD *)((u8 *)w - 0x10);
        }
        lbl_1_bss_38 = w;
    }
    fn_1_20040(&thisP->cam, fn_1_3AF4);
    thisP->vtbl = lbl_1_data_80;
    fn_1_1FF5C(&thisP->mdl[0], 0x7E0012);
    fn_1_1FF5C(&thisP->mdl[1], 0x7E0013);
    fn_1_1FF5C(&thisP->mdl[2], 0x7E0014);
    fn_1_1FF5C(&thisP->mdl[3], 0x7E0015);
    fn_1_1FF5C(&thisP->mdl[4], 0x7E0016);
    fn_1_20948(&thisP->cam, thisP);
    fn_1_2079C(&thisP->cam, 1);
    for (i = 0; i < 40; i++) {
        Mtx m;
        Vec v;
        f32 ang;

        thisP->kind[i] = lbl_1_rodata_E8[i];
        ang = 360.0f * fn_1_22BB0() - 180.0f;
        PSMTXRotRad(m, 'y', 0.017453292f * ang);
        v.x = v.y = 0.0f;
        v.z = 14000.0f * fn_1_22BB0();
        PSMTXMultVec(m, &v, &thisP->pos[i]);
        WorldSetY(&thisP->pos[i], 2000.0f);
    }
    fn_1_2BF4(thisP);
    for (j = 0; j < 40; j++) {
        switch (thisP->kind[j]) {
            case 0: {
                void *p = fn_1_1361C(0x40);

                if (p != 0) {
                    p = fn_1_0(p, &thisP->mdl[1], &thisP->pos[j], 0, j);
                }
                (void)p; // MATCH HACK
                break;
            }
            case 1: {
                void *p = fn_1_1361C(0x40);

                if (p != 0) {
                    p = fn_1_0(p, &thisP->mdl[2], &thisP->pos[j], 0, j);
                }
                (void)p; // MATCH HACK
                break;
            }
            case 2: {
                void *p = fn_1_1361C(0x40);

                if (p != 0) {
                    p = fn_1_0(p, &thisP->mdl[3], &thisP->pos[j], 0, j);
                }
                (void)p; // MATCH HACK
                break;
            }
            case 3: {
                void *p = fn_1_1361C(0x40);

                if (p != 0) {
                    p = fn_1_0(p, &thisP->mdl[4], &thisP->pos[j], 0, j);
                }
                (void)p; // MATCH HACK
                break;
            }
            case 4: {
                void *p = fn_1_1361C(0x40);

                if (p != 0) {
                    p = fn_1_0(p, &thisP->mdl[0], &thisP->pos[j], 1, j);
                }
                (void)p; // MATCH HACK
                break;
            }
        }
    }
    fn_1_20408(&thisP->mdl[0], 1);
    fn_1_20408(&thisP->mdl[1], 1);
    fn_1_20408(&thisP->mdl[2], 1);
    fn_1_20408(&thisP->mdl[3], 1);
    fn_1_20408(&thisP->mdl[4], 1);
    return thisP;
}

/* World destructor. */
#pragma dont_inline on
WORLD *fn_1_2394(WORLD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_80;
        fn_1_208();
        if (&thisP->mdl[4] != 0) {
            if (&thisP->mdl[4] != 0) {
                fn_1_203C0(&thisP->mdl[4], -1);
            }
        }
        if (&thisP->mdl[3] != 0) {
            if (&thisP->mdl[3] != 0) {
                fn_1_203C0(&thisP->mdl[3], -1);
            }
        }
        if (&thisP->mdl[2] != 0) {
            if (&thisP->mdl[2] != 0) {
                fn_1_203C0(&thisP->mdl[2], -1);
            }
        }
        if (&thisP->mdl[1] != 0) {
            if (&thisP->mdl[1] != 0) {
                fn_1_203C0(&thisP->mdl[1], -1);
            }
        }
        if (&thisP->mdl[0] != 0) {
            if (&thisP->mdl[0] != 0) {
                fn_1_203C0(&thisP->mdl[0], -1);
            }
        }
        if (&thisP->cam != 0) {
            if (&thisP->cam != 0) {
                fn_1_203C0(&thisP->cam, -1);
            }
        }
        if (&thisP->cam != 0) {
            lbl_1_bss_38 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_94;
            if (thisP != 0) {
                fn_1_1E61C(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Keeps a point inside the 14000 radius arena (xz only). */
void fn_1_250C(Vec *v)
{
    f64 x = v->x;
    f64 z = v->z;
    f64 len = sqrt(x * x + z * z);

    if (len > 14000.0) {
        v->x = 14000.0 * (x / len);
        v->z = 14000.0 * (z / len);
    }
}

/* Marker separation: if a and b are closer than 2000, writes opposite push vectors (half the 2000 spacing along
 * the line between them); coincident points are pushed apart in a random direction. */
void fn_1_2750(void *unused, Vec *a, Vec *b, Vec *outA, Vec *outB)
{
    f64 dx;
    f64 dz;
    f64 d;
    f64 k;

    if (lbl_1_bss_78 == 0) {
        lbl_1_bss_70 = 2000.0;
        lbl_1_bss_78 = 1;
    }
    dx = b->x - a->x;
    dz = b->z - a->z;
    d = sqrt(dx * dx + dz * dz);
    if (d > lbl_1_bss_70) {
        outA->x = 0.0f;
        outA->y = 0.0f;
        outA->z = 0.0f;
        outB->x = 0.0f;
        outB->y = 0.0f;
        outB->z = 0.0f;
    } else if (d < 1.0) {
        f32 ang;
        f32 cx;
        f32 sz;

        ang = 360.0f * fn_1_22BB0() - 180.0f;
        cx = lbl_1_bss_70 * cos(3.141592653589793 * ang / 180.0);
        sz = lbl_1_bss_70 * sin(3.141592653589793 * ang / 180.0);
        outA->x = cx;
        outA->z = sz;
        outB->x = -cx;
        outB->z = -sz;
    } else {
        k = 0.5 * lbl_1_bss_70 / d;
        outA->x = k * (a->x - b->x);
        outA->z = k * (a->z - b->z);
        outB->x = k * (b->x - a->x);
        outB->z = k * (b->z - a->z);
        printf(lbl_1_data_70, outA->x, outA->x, outB->x, outB->x);
    }
}

/* Relaxation of the marker layout: 10 passes; every marker is pushed away from the four player starts and from
 * every other marker (fn_1_2750) and kept inside the arena (fn_1_250C). */
/* Adds the x/z components of a push vector. */
static inline void WorldPushXZ(Vec *pos, Vec *push)
{
    pos->x += push->x;
    pos->z += push->z;
}

void fn_1_2BF4(WORLD *thisP)
{
    Vec pl[4];
    Vec o1;
    Vec o2;
    s32 pass;
    s32 i;
    s32 j;
    s32 k;

    fn_1_95CC(pl);
    for (pass = 0; pass < 10; pass++) {
        for (i = 0; i < 40; i++) {
            for (j = 0; j < 4; j++) {
                fn_1_2750(0, &thisP->pos[i], &pl[j], &o1, &o2);
                WorldPushXZ(&thisP->pos[i], &o1);
                WorldPushXZ(&thisP->pos[i], &o1);
                WorldPushXZ(&thisP->pos[i], &o1);
            }
            for (k = 0; k < 40; k++) {
                fn_1_2750(0, &thisP->pos[i], &thisP->pos[k], &o1, &o2);
                WorldPushXZ(&thisP->pos[i], &o1);
                WorldPushXZ(&thisP->pos[k], &o2);
                fn_1_250C(&thisP->pos[k]);
                fn_1_250C(&thisP->pos[i]);
            }
        }
    }
}

/* World vtable 0x14: per frame update. */
#pragma dont_inline on
void fn_1_3A68(void)
{
    fn_1_2F4();
    fn_1_B28();
}
#pragma dont_inline reset

/* World vtable 0x10: events (clears the pending bit; event 3 collects every marker). */
#pragma dont_inline on
void fn_1_3A8C(M748ITEMS *thisP, s32 phase)
{
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            fn_1_9F8();
            break;
        case 4:
            break;
    }
}
#pragma dont_inline reset

/* Camera rig constructor: four views, one Hu3D camera each. */
CAM *fn_1_3C20(CAM *thisP)
{
    s32 i;
    s32 j;
    CAM *self = thisP;
    CAM *self2 = self;
    u8 *p;

    fn_1_1E610(&self2->node);
    self->vtbl = lbl_1_data_94;
    self->flags = 0;
    fn_1_1E6D4(&self->node, &lbl_1_bss_48C);
    p = (u8 *)&thisP->viewW;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_18 = p;
    thisP->vtbl = lbl_1_data_F0;
    thisP->mode = -1;
    for (i = 0; i < 4; i++) {
        CAMVIEW *v = &thisP->view[i];

        v->e.a.x = lbl_1_rodata_1B8.x;
        v->e.a.y = lbl_1_rodata_1B8.y;
        v->e.a.z = lbl_1_rodata_1B8.z;
        v->e.b.x = lbl_1_rodata_1C4.x;
        v->e.b.y = lbl_1_rodata_1C4.y;
        v->e.b.z = lbl_1_rodata_1C4.z;
        v->e.c.x = lbl_1_rodata_1D0.x;
        v->e.c.y = lbl_1_rodata_1D0.y;
        v->e.c.z = lbl_1_rodata_1D0.z;
        v->flag = 0;
        thisP->state = 0;
        Hu3DCameraCreate(lbl_1_rodata_1A8[i]);
        Hu3DCameraPerspectiveSet(lbl_1_rodata_1A8[i], 45.0f, 100.0f, 20000.0f, 1.2f);
    }
    fn_1_1173C(2);
    for (j = 0; j < 4; j++) {
        lbl_1_bss_80[j] = 1.0f;
    }
    fn_1_403C(thisP, 640.0f, 480.0f);
    thisP->state = 0;
    M748_SET_CB(thisP->cb, lbl_1_data_A8);
    return thisP;
}

/* Sets the viewport of camera `idx` to (x, y, w, h) in screen pixels, clamped to 640 x 480. */
void fn_1_3E74(CAM *thisP, int idx, f32 x, f32 y, f32 w, f32 h)
{
    if (x < 0.0f) {
        x = 0.0f;
    }
    if (y < 0.0f) {
        y = 0.0f;
    }
    if (x > 640.0f) {
        x = 640.0f;
    }
    if (y > 480.0f) {
        y = 480.0f;
    }
    if (w < 0.0f) {
        w = 0.0f;
    }
    if (h < 0.0f) {
        h = 0.0f;
    }
    if (w > 640.0f) {
        w = 640.0f;
    }
    if (h > 480.0f) {
        h = 480.0f;
    }
    fn_1_10FB8((u16)lbl_1_rodata_1A8[idx], (s32)x, (s32)(x + w), (s32)y, (s32)(y + h));
}

/* Splits the screen into four viewports around the point (w, h) with a one pixel gap. */
void fn_1_403C(CAM *thisP, f32 w, f32 h)
{
    f32 x;
    f32 y;
    f32 vw;
    f32 vh;

    thisP->viewW = w;
    thisP->viewH = h;
    x = y = 0.0f;
    vw = w - 1.0f;
    vh = h - 1.0f;
    fn_1_3E74(thisP, 0, x, y, vw, vh);
    x = 1.0f + w;
    y = 0.0f;
    vw = 639.0f - w;
    vh = h - 1.0f;
    fn_1_3E74(thisP, 1, x, y, vw, vh);
    x = 0.0f;
    y = 1.0f + h;
    vw = w - 1.0f;
    vh = 479.0f - h;
    fn_1_3E74(thisP, 2, x, y, vw, vh);
    x = 1.0f + w;
    y = 1.0f + h;
    vw = 639.0f - w;
    vh = 479.0f - h;
    fn_1_3E74(thisP, 3, x, y, vw, vh);
}

static inline void M748_VecSub(Vec *a, Vec *b, Vec *out)
{
    PSVECSubtract(a, b, out);
}

static inline void M748_VecScale(Vec *a, Vec *out, f32 s)
{
    PSVECScale(a, out, s);
}

static inline void M748_VecAdd(Vec *a, Vec *b, Vec *out)
{
    PSVECAdd(a, b, out);
}

/* Eases the two points towards the view's target and eye. */
void fn_1_484C(CAM *cam, int i, Vec *a, Vec *b)
{
    CAMVIEW *v = &cam->view[i];

    M748_VecSub(a, &v->e.c, a);
    M748_VecScale(a, a, 0.1f);
    M748_VecAdd(a, &v->e.c, a);
    M748_VecSub(b, &v->e.a, b);
    M748_VecScale(b, b, 0.05f);
    M748_VecAdd(b, &v->e.a, b);
}

/* Eased rig offsets of player i (near offsets). */
void fn_1_4914(CAM *cam, int i, Vec *outA, Vec *outB)
{
    Vec va;
    Vec vb;

    fn_1_9F14(i, &va, &vb);
    fn_1_484C(cam, i, &va, &vb);
    outA->x = va.x;
    outA->y = va.y;
    outA->z = va.z;
    outB->x = vb.x;
    outB->y = vb.y;
    outB->z = vb.z;
}

/* Second copy of fn_1_4914 (same near offsets). */
void fn_1_4A20(CAM *cam, int i, Vec *outA, Vec *outB)
{
    Vec va;
    Vec vb;

    fn_1_9F14(i, &va, &vb);
    fn_1_484C(cam, i, &va, &vb);
    outA->x = va.x;
    outA->y = va.y;
    outA->z = va.z;
    outB->x = vb.x;
    outB->y = vb.y;
    outB->z = vb.z;
}

/* Follow cam: every view eases towards its player's rig offsets. */
void fn_1_4B2C(CAM *cam)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        CAMVIEW *v = &cam->view[i];

        fn_1_4914(cam, i, &v->e.c, &v->e.a);
        fn_1_1427C(&v->e, (u16)lbl_1_rodata_1A8[i]);
    }
}

/* Second copy of fn_1_4B2C. */
void fn_1_4C68(CAM *cam)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        CAMVIEW *v = &cam->view[i];

        fn_1_4A20(cam, i, &v->e.c, &v->e.a);
        fn_1_1427C(&v->e, (u16)lbl_1_rodata_1A8[i]);
    }
}

/* Debug camera: the D-pad down button snaps to the free cam callback. */
void fn_1_4DA4(CAM *thisP)
{
    fn_1_1693C(thisP->sub12C, 0);
    if (HuPadBtnDown[0] & 0x800) {
        M748_SET_CB(thisP->cb, lbl_1_data_B4);
    }
    fn_1_1427C((M748CAMENT *)thisP->sub12C, 1);
}

/* Zoom-in callback: shrinks the four viewports towards the screen centre over one second, then switches to follow. */
void fn_1_4E34(CAM *thisP)
{
    f32 t;

    if (lbl_1_bss_94 == 0) {
        lbl_1_bss_90 = fn_1_1CC8(1.0f);
        lbl_1_bss_94 = 1;
    }
    t = (f32)thisP->state++;
    if (t > lbl_1_bss_90) {
        t = lbl_1_bss_90;
        M748_SET_CB(thisP->cb, lbl_1_data_C0);
        thisP->flags &= ~1;
    }
    fn_1_403C(thisP, 640.0f - 320.0f * t / lbl_1_bss_90, 480.0f - 240.0f * t / lbl_1_bss_90);
    fn_1_4B2C(thisP);
}

/* Start position and heading of slot `idx` on the 10000 radius ring; returns the heading. */
f32 fn_1_50CC(Vec *out, int idx)
{
    f32 angs[4] = { 0.0f, 270.0f, 90.0f, 180.0f };
    f32 r = 10000.0f;
    f32 a;
    f32 rad;
    f64 c;
    f64 s;

    a = angs[idx] - 45.0f;
    if (a > 180.0) {
        a = a - 360.0;
    }
    rad = 3.141592653589793 * a / 180.0;
    s = r * sin(rad);
    c = r * -cos(rad);
    out->x = c;
    out->y = 2000.0f;
    out->z = s;
    a += 90.0f;
    if (a > 180.0) {
        a = a - 360.0;
    }
    return a;
}

/* Intro fly-around: each view orbits its player's start position for 2.5 s, then switches to the follow cam. */
void fn_1_5260(CAM *thisP)
{
    CAMVIEW *view;
    Mtx m;
    Vec v;
    Vec up;
    Vec off;
    M748DELEGATE cb;

    if (lbl_1_bss_9C == 0) {
        lbl_1_bss_98 = fn_1_1368(2.5);
        lbl_1_bss_9C = 1;
    }
    thisP->state++;
    if ((f32)thisP->state < lbl_1_bss_98) {
        s32 i;

        up = lbl_1_rodata_258;
        for (i = 0; i < 4; i++) {
            f32 a;
            f32 ang2;
            f32 rad;
            f32 angs[4] = { 0.0f, 270.0f, 90.0f, 180.0f };
            f32 r = 10000.0f;
            f32 yaw;
            f64 c;
            f64 s;

            a = angs[i] - 45.0f;
            if (a > 180.0) {
                a = a - 360.0;
            }
            rad = 3.141592653589793 * a / 180.0;
            s = r * sin(rad);
            c = r * -cos(rad);
            off.x = c;
            off.y = 2000.0f;
            off.z = s;
            a += 90.0f;
            if (a > 180.0) {
                a = a - 360.0;
            }
            yaw = a;
            ang2 = yaw;
            ang2 = -180.0f + 180.0f * (f32)thisP->state / lbl_1_bss_98;
            PSMTXRotRad(m, 'y', 0.017453292f * ang2);
            PSMTXMultVec(m, &lbl_1_rodata_264, &v);
            v.x = v.x + off.x;
            v.y = v.y + off.y;
            v.z = v.z + off.z;
            view = &thisP->view[i];
            view->e.a.x = v.x;
            view->e.a.y = v.y;
            view->e.a.z = v.z;
            view->e.b.x = up.x;
            view->e.b.y = up.y;
            view->e.b.z = up.z;
            view->e.c.x = off.x;
            view->e.c.y = off.y;
            view->e.c.z = off.z;
            fn_1_1427C(&view->e, (u16)lbl_1_rodata_1A8[i]);
        }
    } else {
        thisP->state = 0;
        cb = lbl_1_data_CC;
        thisP->cb = cb;
    }
    fn_1_403C(thisP, 640.0f, 480.0f);
}

/* Follow cam with the spotlight transition: after the camera mode is set, the focused player's view grows over 2 s. */
void fn_1_5674(CAM *thisP)
{
    s32 i;
    s32 j;
    f32 t;
    f32 w;
    f32 h;

    for (i = 0; i < 4; i++) {
        CAMVIEW *v = &thisP->view[i];

        fn_1_4914(thisP, i, &v->e.c, &v->e.a);
        fn_1_1427C(&v->e, (u16)lbl_1_rodata_1A8[i]);
    }
    if (thisP->mode >= 0) {
        if (lbl_1_bss_A4 == 0) {
            lbl_1_bss_A0 = fn_1_1CC8(2.0f);
            lbl_1_bss_A4 = 1;
        }
        t = (f32)thisP->state++;
        if (t > lbl_1_bss_A0) {
            t = lbl_1_bss_A0;
        }
        t = t / lbl_1_bss_A0;
        w = 320.0f;
        h = 240.0f;
        fn_1_11878(0);
        switch (thisP->mode) {
            case 0:
                w = 320.0 + 320.0 * t;
                h = 240.0 + 240.0 * t;
                fn_1_118B4(1);
                break;
            case 1:
                w = 320.0 - 320.0 * t;
                h = 240.0 + 240.0 * t;
                fn_1_118B4(2);
                break;
            case 2:
                w = 320.0 + 320.0 * t;
                h = 240.0 - 240.0 * t;
                fn_1_118B4(4);
                break;
            case 3:
                w = 320.0 - 320.0 * t;
                h = 240.0 - 240.0 * t;
                fn_1_118B4(8);
                break;
        }
        fn_1_403C(thisP, w, h);
        for (j = 0; j < 4; j++) {
            lbl_1_bss_80[j] = 1.0 - t;
            if (lbl_1_bss_80[j] < 0.0f) {
                lbl_1_bss_80[j] = 0.0f;
            }
        }
        lbl_1_bss_80[thisP->mode] = 1.0f;
    }
}

/* Camera state setup: mode, idle callback. */
#pragma dont_inline on
void fn_1_5AE0(CAM *thisP, s32 mode)
{
    thisP->mode = mode;
    M748_SET_CB(thisP->cb, lbl_1_data_D8);
    thisP->state = 0;
}
#pragma dont_inline reset

/* Camera events: event 2 switches to the follow callback. */
void fn_1_5B30(CAM *thisP, int ev)
{
    switch (ev) {
        case 0:
            break;
        case 1:
            thisP->flags &= ~(1 << ev);
            break;
        case 2:
            M748_SET_CB(thisP->cb, lbl_1_data_E4);
            thisP->flags &= ~(1 << ev);
            break;
        case 3:
            thisP->flags &= ~(1 << ev);
            break;
        case 4:
            thisP->flags &= ~(1 << ev);
            break;
    }
}

/* Runs the camera's state callback if one is set. */
void fn_1_5BFC(register CAM *thisP)
{
    if (fn_1_134D4(&thisP->cb)) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0x154
            bl __ptmf_scall
            nop
        }
    }
}

/* Copies the four player view positions. */
void fn_1_5C44(CAM *cam, Vec *out) /* the original indexes the positions as float[3] */
{
    s32 i;

    for (i = 0; i < 4; i++) {
        ((f32 *)&out[i])[0] = ((f32 *)&cam->view[i].e.c)[0];
        ((f32 *)&out[i])[1] = ((f32 *)&cam->view[i].e.c)[1];
        ((f32 *)&out[i])[2] = ((f32 *)&cam->view[i].e.c)[2];
    }
}

/* Camera destructor. */
CAM *fn_1_5CB8(CAM *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_F0;
        if (&thisP->viewW != 0) {
            lbl_1_bss_18 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_94;
            if (thisP != 0) {
                fn_1_1E61C(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

/* Resource object constructor: loads and locks the two effect sprite sheets. */
RES *fn_1_5DB0(RES *thisP)
{
    s32 i;
    RES *self = thisP;
    RES *self2 = self;
    u8 *p;

    fn_1_1E610(&self2->node);
    self->vtbl = lbl_1_data_94;
    self->flags = 0;
    fn_1_1E6D4(&self->node, &lbl_1_bss_48C);
    p = (u8 *)&thisP->anim[0];
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_14 = (RES *)p;
    thisP->vtbl = lbl_1_data_108;
    for (i = 0; i < 2; i++) {
        thisP->anim[i] = HuSprAnimRead(HuDataSelHeapReadNum(lbl_1_rodata_2B0[i], 0x10000000, 2));
        HuSprAnimLock(thisP->anim[i]);
    }
    return thisP;
}

/* Resource object destructor. */
RES *fn_1_5E94(RES *thisP, s16 del)
{
    s32 i;

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_108;
        fn_1_617C();
        fn_1_6720();
        for (i = 0; i < 2; i++) {
            HuSprAnimKill(thisP->anim[i]);
        }
        if (&thisP->anim[0] != 0) {
            lbl_1_bss_14 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_94;
            if (thisP != 0) {
                fn_1_1E61C(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

/* Resource object: returns the sprite animation `i`. */
ANIMDATA *fn_1_5F64(int i)
{
    RES *t = lbl_1_bss_14;
    RES *r = t;

    return r->anim[i];
}

void fn_1_5F9C(RES *thisP, int ev)
{
    thisP->flags &= ~(1 << ev);
}

/* Vtable 0x10 of the effect manager: updates all three effect classes. */
void fn_1_5FB4(void)
{
    fn_1_624C();
    fn_1_67F0();
    fn_1_6DE8();
}

/* Class A: sparks (list B4). */
PAR *fn_1_5FDC(PAR *thisP, Vec *pos)
{
    ANIMDATA *a2;
    LNODE *node = &thisP->node;
    RES *t1;
    RES *t2;
    ANIMDATA *a;

    fn_1_1E610(node);
    fn_1_1E6D4(&thisP->node, &lbl_1_bss_B4);
    t1 = lbl_1_bss_14;
    t2 = t1;
    a = t2->anim[0];
    a2 = a;
    thisP->model = Hu3DParticleCreate(a2, 30);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 4);
    Hu3DParticleScaleSet(thisP->model, 300.0f);
    Hu3DParticleHookSet(thisP->model, fn_1_6300);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->count = 0;
    return thisP;
}

PAR *fn_1_6114(PAR *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

static u8 M725_ListEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
void fn_1_617C(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_B4)) {
        LNODE *tmp = lbl_1_bss_B4.prev;
        LNODE *tmp2 = tmp;
        PAR *fx = (PAR *)tmp2;

        fn_1_6114(fx, 1);
    }
}

void fn_1_624C(void)
{
    fn_1_71BC(&lbl_1_bss_B4, (void (*)(void *))fn_1_627C);
}

/* Per frame: frees the effect once its particle model has finished. */
void fn_1_627C(PAR *thisP)
{
    HU3D_PARTICLE *p = (HU3D_PARTICLE *)Hu3DData[thisP->model].hookData;

    if (p->dataCnt < 0 && thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        fn_1_1371C(thisP);
    }
}

/* Explosion hook: 36 frame colour ramp, particles fly out and fall. */
void fn_1_6300(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *q;
    u32 col;
    s32 n;
    s32 a;
    s32 cnt;
    s32 r, g, b;

    if (p->count == 0) {
        for (d = p->data; d != end; d++) {
            if (lbl_1_bss_C0 == 0) {
                lbl_1_bss_BC = 4000.0f / fn_1_1CC8(1.0f);
                lbl_1_bss_C0 = 1;
            }
            d->vel.x = lbl_1_bss_BC * fn_1_22C10(-1.0f, 1.0f);
            d->vel.y = lbl_1_bss_BC * fn_1_22C10(-1.0f, 1.0f);
            d->vel.z = lbl_1_bss_BC * fn_1_22C10(-1.0f, 1.0f);
            d->pos.x = d->pos.y = d->pos.z = 0.0f;
            d->color.r = 0xFF;
            d->color.g = 0xFF;
            d->color.b = 0xFF;
            d->color.a = 0xFF;
        }
    }
    cnt = p->count;
    col = lbl_1_rodata_2C0[cnt];
    r = col >> 24;
    g = (col >> 16) & 0xFF;
    b = (col >> 8) & 0xFF;
    a = (col & 0xFF) >> 1;
    if (col == 0) {
        p->dataCnt = -1;
    }
    n = 0;
    for (q = p->data; q != end; q++) {
        q->vel.y = q->vel.y - 0.27240694444444447;
        PSVECScale(&q->vel, &q->vel, 0.9f);
        PSVECAdd(&q->vel, &q->pos, &q->pos);
        q->color.r = r;
        q->color.g = g;
        q->color.b = b;
        if (a == 0) {
            q->scale = 0.0f;
        }
        q->color.a = a;
        n++;
    }
    p->emitCnt = n;
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Class B: debris puffs (list D0). */
PAR *fn_1_6568(PAR *thisP, Vec *pos)
{
    ANIMDATA *a2;
    LNODE *node = &thisP->node;
    RES *t1;
    RES *t2;
    ANIMDATA *a;

    fn_1_1E610(node);
    fn_1_1E6D4(&thisP->node, &lbl_1_bss_D0);
    t1 = lbl_1_bss_14;
    t2 = t1;
    a = t2->anim[1];
    a2 = a;
    thisP->model = Hu3DParticleCreate(a2, 1);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 4);
    Hu3DParticleScaleSet(thisP->model, 100.0f + 200.0f * fn_1_22BB0());
    Hu3DParticleHookSet(thisP->model, fn_1_68A4);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->count = 0;
    return thisP;
}

PAR *fn_1_66B8(PAR *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

void fn_1_6720(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_D0)) {
        LNODE *tmp = lbl_1_bss_D0.prev;
        LNODE *tmp2 = tmp;
        PAR *fx = (PAR *)tmp2;

        fn_1_66B8(fx, 1);
    }
}

void fn_1_67F0(void)
{
    fn_1_721C(&lbl_1_bss_D0, (void (*)(void *))fn_1_6820);
}

void fn_1_6820(PAR *thisP)
{
    HU3D_PARTICLE *p = (HU3D_PARTICLE *)Hu3DData[thisP->model].hookData;

    if (p->dataCnt < 0 && thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        fn_1_1371C(thisP);
    }
}

/* Puff hook: each particle flies off in a random direction and fades out. */
void fn_1_68A4(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *q;

    if (p->count == 0) {
        for (d = p->data; d != end; d++) {
            Mtx mx;
            Mtx my;
            Vec v;
            f32 s;
            u8 *c;

            s = 1.0 / fn_1_1368(1.0);
            PSMTXRotRad(mx, 'X', 0.017453292f * (180.0f * fn_1_22BB0() - 90.0f));
            PSMTXRotRad(my, 'Y', 0.017453292f * (360.0f * fn_1_22BB0() - 180.0f));
            PSMTXConcat(my, mx, mx);
            PSMTXMultVec(mx, &lbl_1_rodata_3B4, &v);
            d->vel.x = v.x * s;
            d->vel.y = v.y * s;
            d->vel.z = v.z * s;
            d->pos.x = v.x;
            d->pos.y = v.y;
            d->pos.z = v.z;
            c = lbl_1_rodata_3C0[fn_1_22B2C() & 7];
            d->color.r = c[0];
            d->color.g = c[1];
            d->color.b = c[2];
            d->color.a = c[3];
            d->zRot = 360.0f * fn_1_22BB0() * 3.141592653589793 / 180.0;
        }
    }
    for (q = p->data; q != end; q++) {
        s32 a;

        PSVECAdd(&q->vel, &q->pos, &q->pos);
        a = q->color.a;
        a = a - p->emitCnt;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            p->dataCnt = -1;
        }
        q->color.a = a;
        q->zRot = 3.141592653589793 * (5.0 + 180.0 * (q->zRot / 3.141592653589793)) / 180.0;
    }
    p->emitCnt++;
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

/* Class C: ring puffs (list E4). */
PAR *fn_1_6B60(PAR *thisP, Vec *pos)
{
    ANIMDATA *a2;
    LNODE *node = &thisP->node;
    RES *t1;
    RES *t2;
    ANIMDATA *a;

    fn_1_1E610(node);
    fn_1_1E6D4(&thisP->node, &lbl_1_bss_E4);
    t1 = lbl_1_bss_14;
    t2 = t1;
    a = t2->anim[0];
    a2 = a;
    thisP->model = Hu3DParticleCreate(a2, 1);
    Hu3DModelPosSetV(thisP->model, pos);
    Hu3DModelLayerSet(thisP->model, 4);
    Hu3DParticleScaleSet(thisP->model, 100.0f + 200.0f * fn_1_22BB0());
    Hu3DParticleHookSet(thisP->model, fn_1_6E9C);
    Hu3DParticleTPLvlSet(thisP->model, 0.0f);
    Hu3DParticleBlendModeSet(thisP->model, 0);
    thisP->count = 0;
    return thisP;
}

PAR *fn_1_6CB0(PAR *thisP, s16 del)
{
    if (thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

void fn_1_6D18(void)
{
    while (!M725_ListEmpty(&lbl_1_bss_E4)) {
        LNODE *tmp = lbl_1_bss_E4.prev;
        LNODE *tmp2 = tmp;
        PAR *fx = (PAR *)tmp2;

        fn_1_6CB0(fx, 1);
    }
}

void fn_1_6DE8(void)
{
    fn_1_727C(&lbl_1_bss_E4, (void (*)(void *))fn_1_6E18);
}

void fn_1_6E18(PAR *thisP)
{
    HU3D_PARTICLE *p = (HU3D_PARTICLE *)Hu3DData[thisP->model].hookData;

    if (p->dataCnt < 0 && thisP != 0) {
        Hu3DModelKill(thisP->model);
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        fn_1_1371C(thisP);
    }
}

/* Ring puff hook: like the puff hook but the particles stay put and only fade. */
void fn_1_6E9C(HU3D_MODEL *model, HU3D_PARTICLE *p, Mtx mtx)
{
    HU3D_PARTICLE_DATA *end = p->data + p->maxCnt;
    HU3D_PARTICLE_DATA *d;
    HU3D_PARTICLE_DATA *q;

    if (p->count == 0) {
        for (d = p->data; d != end; d++) {
            Mtx mx;
            Mtx my;
            Vec v;
            f32 s;

            s = 1.0 / fn_1_1368(1.0);
            PSMTXRotRad(mx, 'X', 0.017453292f * (180.0f * fn_1_22BB0() - 90.0f));
            PSMTXRotRad(my, 'Y', 0.017453292f * (360.0f * fn_1_22BB0() - 180.0f));
            PSMTXConcat(my, mx, mx);
            PSMTXMultVec(mx, &lbl_1_rodata_410, &v);
            d->vel.x = 0.0f;
            d->vel.y = 0.0f;
            d->vel.z = 0.0f;
            d->pos.x = v.x;
            d->pos.y = v.y;
            d->pos.z = v.z;
            d->color.r = lbl_1_rodata_41C[0];
            d->color.g = lbl_1_rodata_41C[1];
            d->color.b = lbl_1_rodata_41C[2];
            d->color.a = lbl_1_rodata_41C[3];
            d->zRot = 360.0f * fn_1_22BB0() * 3.141592653589793 / 180.0;
        }
    }
    for (q = p->data; q != end; q++) {
        s32 a;

        PSVECAdd(&q->vel, &q->pos, &q->pos);
        a = q->color.a;
        a = a - p->emitCnt;
        if (a < 0) {
            a = 0;
            q->scale = 0.0f;
            p->dataCnt = -1;
        }
        q->color.a = a;
        q->zRot = 3.141592653589793 * (5.0 + 180.0 * (q->zRot / 3.141592653589793)) / 180.0;
    }
    p->emitCnt++;
    DCStoreRangeNoSync(p->data, p->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}

void fn_1_71BC(LNODE *head, void (*fn)(void *))
{
    LNODE *h = head;
    LNODE *f = head->next;
    LNODE *g = f;

    fn_1_739C(g, h, fn);
}

void fn_1_721C(LNODE *head, void (*fn)(void *))
{
    LNODE *end = head;
    LNODE *first = head->next;
    LNODE *it = first;

    fn_1_733C(it, end, fn);
}

void fn_1_727C(LNODE *head, void (*fn)(void *))
{
    LNODE *end = head;
    LNODE *first = head->next;
    LNODE *it = first;

    fn_1_72DC(it, end, fn);
}

void fn_1_72DC(LNODE *first, LNODE *last, void (*fn)(void *))
{
    while (first != last) {
        fn(first);
        first = LnNext(first);
    }
}

void fn_1_733C(LNODE *first, LNODE *last, void (*fn)(void *))
{
    while (first != last) {
        fn(first);
        first = LnNext(first);
    }
}

void fn_1_739C(LNODE *first, LNODE *last, void (*fn)(void *))
{
    while (first != last) {
        fn(first);
        first = LnNext(first);
    }
}

/* Static constructors for the three effect lists. */
void fn_1_73FC(void)
{
    LNODE *l1 = &lbl_1_bss_B4;
    LNODE *l2;
    LNODE *l3;
    LNODE *l1b;
    LNODE *l2b;
    LNODE *l3b;

    fn_1_1E610(l1);
    l1b = l1;
    fn_1_1344C(l1b, fn_1_755C, (void *)lbl_1_bss_A8);
    l2 = &lbl_1_bss_D0;
    fn_1_1E610(l2);
    l2b = l2;
    fn_1_1344C(l2b, fn_1_7504, (void *)lbl_1_bss_C4);
    l3 = &lbl_1_bss_E4;
    fn_1_1E610(l3);
    l3b = l3;
    fn_1_1344C(l3b, fn_1_74AC, (void *)lbl_1_bss_D8);
}

/* Frames until the next debris wave. */
s32 fn_1_75B4(void)
{
    return fn_1_22B54((s32)fn_1_1CC8(1.5f));
}

/* Spawner constructor. */
SPAWNER *fn_1_75F0(SPAWNER *thisP)
{
    SPAWNER *self = thisP;
    SPAWNER *self2 = self;
    u8 *p;

    fn_1_1E610(&self2->node);
    self->vtbl = lbl_1_data_94;
    self->flags = 0;
    fn_1_1E6D4(&self->node, &lbl_1_bss_48C);
    p = (u8 *)&thisP->model;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_34 = p;
    thisP->vtbl = lbl_1_data_120;
    fn_1_1FF5C(&thisP->model, 0x7E0017);
    fn_1_20408(&thisP->model, 1);
    thisP->timer = fn_1_75B4();
    return thisP;
}

/* Spawner destructor. */
#pragma dont_inline on
SPAWNER *fn_1_76C4(SPAWNER *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_120;
        fn_1_16F8();
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_203C0(&thisP->model, -1);
            }
        }
        if (&thisP->model != 0) {
            lbl_1_bss_34 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_94;
            if (thisP != 0) {
                fn_1_1E61C(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline reset

/* Spawner update: while the round runs, drops a new debris every few seconds. */
void fn_1_7788(SPAWNER *thisP)
{
    extern void fn_1_17E4(void); /* the debris code is another source file */

    if (fn_1_1F248() == 2) {
        if ((f32)(++thisP->timer) > fn_1_1CC8(2.0f)) {
            thisP->timer = fn_1_75B4();
            {
                void *p = fn_1_1361C(0x44);

                if (p != 0) {
                    p = fn_1_149C(p, &thisP->model);
                }
                (void)p; // MATCH HACK
            }
        }
    }
    fn_1_17E4();
}

/* Spawner events: event 3 clears all debris. */
#pragma dont_inline on
void fn_1_7864(M748ITEMS *thisP, s32 phase)
{
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            fn_1_1BFC();
            break;
        case 4:
            break;
    }
}
#pragma dont_inline off

/* Glow constructor. */
GLOW *fn_1_7928(GLOW *thisP)
{
    GLOW *self = thisP;
    u8 *p;
    s16 id;
    GLOW *self2 = self;
    s16 m;

    fn_1_1E610(&self2->node);
    self->vtbl = lbl_1_data_94;
    self->flags = 0;
    fn_1_1E6D4(&self->node, &lbl_1_bss_48C);
    p = (u8 *)&thisP->mdl0;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_3C = p;
    thisP->vtbl = lbl_1_data_138;
    fn_1_1FF5C(&thisP->mdl0, 0x7E0000);
    fn_1_1FF5C(&thisP->mdl1, 0x7E0001);
    m = (s16)thisP->mdl0.model; // MATCH HACK
    id = m;
    Hu3DModelLightInfoSet(id, 1);
    fn_1_2079C(&thisP->mdl0, 0);
    fn_1_20408(&thisP->mdl0, 0x40000001);
    fn_1_20408(&thisP->mdl0, 0x40000040);
    fn_1_20408(&thisP->mdl0, 0x4000);
    fn_1_207D4(&thisP->mdl0, 0xF);
    fn_1_2079C(&thisP->mdl1, 0);
    fn_1_20408(&thisP->mdl1, 0x4000);
    fn_1_207D4(&thisP->mdl1, 0xF);
    fn_1_7B40(thisP);
    return thisP;
}

/* Glow destructor. */
GLOW *fn_1_7A5C(GLOW *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_138;
        if (&thisP->mdl1 != 0) {
            if (&thisP->mdl1 != 0) {
                fn_1_203C0(&thisP->mdl1, -1);
            }
        }
        if (&thisP->mdl0 != 0) {
            if (&thisP->mdl0 != 0) {
                fn_1_203C0(&thisP->mdl0, -1);
            }
        }
        if (&thisP->mdl0 != 0) {
            lbl_1_bss_3C = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_94;
            if (thisP != 0) {
                fn_1_1E61C(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

/* Starts the flash: hides the flash model until its animation runs. */
void fn_1_7B40(GLOW *thisP)
{
    fn_1_20440(&thisP->mdl1, 0x40000002);
    fn_1_20440(&thisP->mdl1, 0x40000001);
    fn_1_20440(&thisP->mdl1, 0x40000040);
    fn_1_212BC(&thisP->mdl1, 0.0f);
    thisP->on = 1;
}

/* Glow update: waits for the flash to finish, then randomly flashes again. */
void fn_1_7BB4(GLOW *thisP)
{
    if (thisP->on) {
        if (fn_1_2170C(&thisP->mdl1)) {
            thisP->on = 0;
        }
    } else if ((fn_1_22B2C() & 0x7F) == 0) {
        fn_1_7B40(thisP);
    }
}

void fn_1_7C64(GLOW *thisP, int ev)
{
    thisP->flags &= ~(1 << ev);
    switch (ev) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            break;
        case 3:
            break;
        case 4:
            break;
    }
}

/* Ring constructor: builds the circle and arc lookup tables. */
RING *fn_1_7CE8(RING *thisP)
{
    s32 k;
    s32 j;
    s32 i;
    s32 m;
    s32 n;
    RING *self = thisP;
    RING *self2 = self;
    u8 *p;

    fn_1_1E610(&self2->node);
    self->vtbl = lbl_1_data_94;
    self->flags = 0;
    fn_1_1E6D4(&self->node, &lbl_1_bss_48C);
    p = (u8 *)&thisP->grp;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_30 = p;
    thisP->vtbl = lbl_1_data_150;
    thisP->grp = HuSprGrpCreate(1);
    thisP->show = 0;
    thisP->alpha = 0.0f;
    HuSprGrpMemberSet(thisP->grp, 0, thisP->func = HuSprFuncCreate(fn_1_84D4, 99));
    HuSprData[thisP->func].data3D = (HUSPR_3DDATA *)thisP;
    k = 0;
    for (i = 0; i < 33; i++) {
        f32 ang;
        f32 rad;

        ang = 360.0f * ((f32)(s32)(i & 0x1F) / 32.0f) - 180.0f;
        ang += 90.0f;
        if (ang > 180.0f) {
            ang -= 360.0f;
        }
        rad = 3.141592653589793 * ang / 180.0;
        lbl_1_bss_F0[k] = 1.2000000476837158 * cos(rad);
        lbl_1_bss_1F8[k] = 1.2000000476837158 * sin(rad);
        k++;
        lbl_1_bss_F0[k] = cos(rad);
        lbl_1_bss_1F8[k] = sin(rad);
        k++;
    }
    for (j = 0; j < 7; j++) {
        f32 x;
        f64 y;

        x = 40.0 * ((f32)(j - 3) / 4.0);
        y = sqrt(1600.0 - x * x);
        lbl_1_bss_300[j * 2] = -y;
        lbl_1_bss_300[j * 2 + 1] = y;
        lbl_1_bss_370[j * 2] = x;
        lbl_1_bss_370[j * 2 + 1] = x;
    }
    for (m = 0; m < 14; m++) {
        lbl_1_bss_300[m + 14] = lbl_1_bss_370[m];
        lbl_1_bss_370[m + 14] = lbl_1_bss_300[m];
    }
    return thisP;
}

/* Ring destructor. */
RING *fn_1_82C8(RING *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_150;
        HuSprGrpKill(thisP->grp);
        if (&thisP->grp != 0) {
            lbl_1_bss_30 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_94;
            if (thisP != 0) {
                fn_1_1E61C(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

/* Ring events: event 2 shows the ring, event 3 hides it. */
void fn_1_836C(RING *thisP, int ev)
{
    thisP->flags &= ~(1 << ev);
    switch (ev) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            thisP->show = 1;
            break;
        case 3:
            thisP->show = 0;
            break;
        case 4:
            break;
    }
    thisP->flags &= ~(1 << ev);
}

/* Ring update: fades the alpha in or out over 0.5 s. */
void fn_1_83D0(RING *thisP)
{
    if (lbl_1_bss_3E4 == 0) {
        lbl_1_bss_3E0 = 255.0f / fn_1_1CC8(0.5f);
        lbl_1_bss_3E4 = 1;
    }
    if (thisP->show) {
        if ((thisP->alpha = thisP->alpha + lbl_1_bss_3E0) > 255.0f) {
            thisP->alpha = 255.0f;
        }
    } else {
        if ((thisP->alpha = thisP->alpha - lbl_1_bss_3E0) < 0.0f) {
            thisP->alpha = 0.0f;
        }
    }
}

/* Sprite function: draws the ring. */
void fn_1_84D4(HUSPRITE *sprite)
{
    RING *r = (RING *)sprite->data3D;

    fn_1_8510(r);
}

/* Draws the base disc, then one arc per player. */
void fn_1_8510(RING *thisP)
{
    Vec pos[4];
    f32 score[4];
    s32 n;

    fn_1_8AF8(thisP);
    n = (s32)thisP->alpha;
    fn_1_87A0(thisP, n);
    fn_1_965C(pos, score);
    fn_1_85F0(thisP, &pos[0], score[0], 255, 0, 0, n);
    fn_1_85F0(thisP, &pos[1], score[1], 128, 128, 255, n);
    fn_1_85F0(thisP, &pos[2], score[2], 0, 255, 0, n);
    fn_1_85F0(thisP, &pos[3], score[3], 255, 255, 0, n);
}

/* Draws one player's marker as a rotated quad. */
void fn_1_85F0(RING *thisP, Vec *pos, f32 score, s32 r, s32 g, s32 b, s32 alpha)
{
    Mtx m;
    Vec v;
    f32 ox;
    f32 oy;
    s32 i;

    PSMTXRotRad(m, 'z', 0.017453292f * -score);
    ox = 288.0f + 40.0f * pos->x / 16000.0f;
    oy = 240.0f + 40.0f * pos->z / 16000.0f;
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 4);
    for (i = 0; i < 4; i++) {
        PSMTXMultVec(m, &lbl_1_rodata_4C0[i], &v);
        GXPosition2f32(v.x + ox, v.y + oy);
        GXColor4u8(r, g, b, alpha);
    }
}

/* Draws the clock face: filled rim, dark disc and the outline. */
void fn_1_87A0(RING *thisP, s32 alpha)
{
    s32 i;
    s32 j;
    s32 k;

    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 66);
    for (i = 0; i < 66; i++) {
        f32 x = 40.0f * lbl_1_bss_F0[i];
        f32 y = 40.0f * lbl_1_bss_1F8[i];

        GXPosition2f32(288.0f + x, 240.0f + y);
        GXColor4u8(0, 128, 0, alpha);
    }
    GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 34);
    GXPosition2f32(288.0f, 240.0f);
    GXColor4u8(64, 64, 128, alpha);
    for (j = 0; j < 33; j++) {
        f32 x = 40.0f * lbl_1_bss_F0[j * 2 + 1];
        f32 y = 40.0f * lbl_1_bss_1F8[j * 2 + 1];

        GXPosition2f32(288.0f + x, 240.0f + y);
        GXColor4u8(64, 64, 64, alpha);
    }
    GXBegin(GX_LINES, GX_VTXFMT0, 28);
    for (k = 0; k < 28; k++) {
        GXPosition2f32(288.0f + lbl_1_bss_300[k], 240.0f + lbl_1_bss_370[k]);
        GXColor4u8(0, 128, 0, alpha / 2);
    }
}

/* Sets up the GX state for flat coloured 2D quads. */
void fn_1_8AF8(RING *thisP)
{
    Mtx m;

    PSMTXIdentity(m);
    {
        MtxPtr mp = m;

        GXLoadPosMtxImm(mp, 0);
    }
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_DISABLE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XY, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
}

u8 fn_1_8C70(void)
{
    return lbl_1_bss_3F8;
}

/* Start position and heading of slot `idx` on the 10000 radius ring; returns the heading. */
f32 fn_1_8C80(Vec *out, int idx)
{
    f32 angs[4] = { 0.0f, 270.0f, 90.0f, 180.0f };
    f32 r = 10000.0f;
    f32 a;
    f32 rad;
    f64 c;
    f64 s;

    a = angs[idx] - 45.0f;
    if (a > 180.0) {
        a = a - 360.0;
    }
    rad = 3.141592653589793 * a / 180.0;
    s = r * sin(rad);
    c = r * -cos(rad);
    out->x = c;
    out->y = 2000.0f;
    out->z = s;
    a += 90.0f;
    if (a > 180.0) {
        a = a - 360.0;
    }
    return a;
}

/* Deletes every player. */
void fn_1_8E14(void)
{
    while (!LnEmptyH(&lbl_1_bss_408)) {
        PLAYER *a = (PLAYER *)lbl_1_bss_408.prev;
        PLAYER *b = a;

        fn_1_94C8(b, 1);
    }
}

/* Player constructor. */
PLAYER *fn_1_8EB8(PLAYER *thisP, int idx)
{
    f32 a;
    f32 rad;
    f32 yaw;
    f64 c;
    f64 s;
    s32 pad;
    M748DELEGATE cb;

    {
        LNODE *node = &thisP->node;

        fn_1_1E610(node);
    }
    thisP->tick = 0;
    thisP->unk34 = 0;
    thisP->lean = 0.0f;
    thisP->unk48 = 0;
    thisP->unk7C.x = 0.0f;
    thisP->unk7C.y = 0.0f;
    thisP->unk7C.z = 0.0f;
    fn_1_1FF5C(&thisP->body, lbl_1_rodata_540[idx]);
    fn_1_1FF5C(&thisP->marker, lbl_1_rodata_550[GwPlayerConf[idx].charNo]);
    thisP->unk8C = 0;
    thisP->score = 0;
    thisP->unk94 = 0;
    thisP->unk98 = 0;
    thisP->goalId = -1;
    thisP->unkAC = 0;
    thisP->unkB0 = 0;
    {
        struct M748Buf_s *b0 = &thisP->buf;
        struct M748Buf_s *b = b0;

        b->a = 0;
        b->b = 0;
        b->data = 0;
    }
    fn_1_1E6D4(&thisP->node, &lbl_1_bss_408);
    thisP->idx = idx;
    thisP->chr = GwPlayerConf[idx].charNo;
    thisP->dif = GwPlayerConf[idx].dif;
    if (GwPlayerConf[idx].iscom != 0) {
        pad = -1;
    } else {
        pad = GwPlayerConf[idx].padNo;
    }
    thisP->pad = pad;
    {
        f32 angs[4] = { 0.0f, 270.0f, 90.0f, 180.0f };
        f32 r = 10000.0f;

    a = angs[idx] - 45.0f;
    if (a > 180.0) {
        a = a - 360.0;
    }
    rad = 3.141592653589793 * a / 180.0;
    s = r * sin(rad);
    c = r * -cos(rad);
    thisP->pos.x = c;
    thisP->pos.y = 2000.0f;
    thisP->pos.z = s;
    a += 90.0f;
    if (a > 180.0) {
        a = a - 360.0;
    }
    yaw = a;
    thisP->yaw = yaw;
    thisP->bank = 0.0f;
    thisP->delta.x = 0.0f;
    thisP->delta.y = 0.0f;
    thisP->delta.z = 0.0f;
    thisP->tilt.x = 0.0f;
    thisP->tilt.y = 0.0f;
    thisP->tilt.z = 0.0f;
    fn_1_2079C(&thisP->body, 2);
    fn_1_207D4(&thisP->body, 0xF);
    fn_1_20528(&thisP->body, &thisP->pos);
    fn_1_20408(&thisP->body, 0x4000);
    fn_1_20408(&thisP->body, 0x40000001);
    fn_1_20408(&thisP->body, 0x40000040);
    fn_1_2071C(&thisP->body, 1.5f);
    fn_1_2079C(&thisP->marker, 1);
    fn_1_207D4(&thisP->marker, 0xF);
    fn_1_20528(&thisP->marker, &thisP->pos);
    fn_1_20408(&thisP->marker, 0x4000);
    fn_1_20408(&thisP->marker, 0x40000001);
    fn_1_20408(&thisP->marker, 0x40000040);
    fn_1_2071C(&thisP->marker, 1.5f);
    {
        void *h0 = lbl_1_bss_2C;
        void *hud = h0;

        fn_1_D854(hud, thisP->idx, thisP->chr);
    }
    {
        void *h0 = lbl_1_bss_2C;
        void *hud = h0;

        fn_1_DB90(hud, thisP->idx, 0);
    }
    fn_1_CC90(thisP);
    cb = lbl_1_data_168;
    thisP->cb = cb;
    return thisP;
    }
}

/* Player destructor. */
PLAYER *fn_1_94C8(PLAYER *thisP, s16 del)
{
    if (thisP != 0) {
        if (&thisP->buf != 0) {
            if (&thisP->buf != 0) {
                if (&thisP->buf != 0) {
                    void **q = &thisP->buf.data;

                    if (*q != 0) {
                        void **q2 = &thisP->buf.data;
                        void *d = *q2;

                        fn_1_1371C(d);
                    }
                }
            }
        }
        if (&thisP->marker != 0) {
            if (&thisP->marker != 0) {
                fn_1_203C0(&thisP->marker, -1);
            }
        }
        if (&thisP->body != 0) {
            if (&thisP->body != 0) {
                fn_1_203C0(&thisP->body, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1E61C(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

/* Copies each player's position out, indexed by player number. */
void fn_1_95CC(Vec *pos)
{
    PLAYER *p;
    s32 i;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_408.next;
    f2 = first;
    p = (PLAYER *)f2;
    end = &lbl_1_bss_408;
    i = 0;

    while ((LNODE *)p != end) {
        LNODE *next;

        pos[i].x = p->pos.x;
        pos[i].y = p->pos.y;
        pos[i].z = p->pos.z;
        next = p->node.next;
        p = (PLAYER *)next;
        i++;
    }
}

/* Copies each player's position and score out, indexed by player number. */
void fn_1_965C(Vec *pos, f32 *score)
{
    PLAYER *p;
    s32 n;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_408.next;
    f2 = first;
    p = (PLAYER *)f2;
    end = &lbl_1_bss_408;
    n = 0;

    while ((LNODE *)p != end) {
        LNODE *next;
        s32 idx = p->idx;

        pos[idx].x = p->pos.x;
        pos[idx].y = p->pos.y;
        pos[idx].z = p->pos.z;
        score[idx] = p->yaw;
        next = p->node.next;
        p = (PLAYER *)next;
        n++;
    }
}

/* Per frame player update; the first player in the list is rotated to the back so turn order changes. */
void fn_1_96FC(void)
{
    LNODE *a;
    LNODE *b;
    LNODE *c;

    fn_1_D420(&lbl_1_bss_408, (void (*)(void *))fn_1_97A8);
    fn_1_D420(&lbl_1_bss_408, (void (*)(void *))fn_1_A1CC);
    fn_1_D420(&lbl_1_bss_408, (void (*)(void *))fn_1_97C4);
    a = lbl_1_bss_408.next;
    b = a;
    c = b;
    if (c != &lbl_1_bss_408) {
        fn_1_1E680(c);
        fn_1_1E6D4(c, &lbl_1_bss_408);
    }
}

/* Remembers the current position. */
void fn_1_97A8(PLAYER *thisP)
{
    thisP->prev.x = thisP->pos.x;
    thisP->prev.y = thisP->pos.y;
    thisP->prev.z = thisP->pos.z;
}

/* Movement since the position was remembered. */
void fn_1_97C4(PLAYER *thisP)
{
    thisP->delta.x = thisP->pos.x - thisP->prev.x;
    thisP->delta.y = thisP->pos.y - thisP->prev.y;
    thisP->delta.z = thisP->pos.z - thisP->prev.z;
}

/* Final ranking. Players are sorted by their marker score; places are written to GwPlayer[].mgCoinBonus
 * (ties share a place, all four at 0 is a draw: everyone gets place 3, lbl_1_bss_3F8 set). The winner is
 * remembered in lbl_1_bss_3F4 for the camera. In the group variant (flag 0x30002) the score is stored instead. */
static inline void *M748_HudInst(void)
{
    return lbl_1_bss_2C;
}

static inline HUD *M748_Hud(void)
{
    return (HUD *)M748_HudInst();
}

/* First player of the list (same two getter levels). */
static inline void *M748_PlayerInst(void)
{
    return lbl_1_bss_408.next;
}

static inline PLAYER *M748_PlayerFirst(void)
{
    return (PLAYER *)M748_PlayerInst();
}

#pragma cplusplus on
void fn_1_97F8(void)
{
    PLAYER *plist[4];
    s32 score[4];
    s32 i;
    s32 b;
    LNODE *it;
    s32 k;
    s32 tied;
    s32 j;
    s32 m;
    s32 rank;
    s32 a;
    LNODE *end;

    it = &M748_PlayerFirst()->node;
    end = &lbl_1_bss_408;
    lbl_1_bss_3F4 = 0;
    s32 order[4] = { 0, 1, 2, 3 };

    i = 0;
    for (; it != end;) {
        plist[i] = (PLAYER *)it;
        score[i] = ((PLAYER *)it)->score;
        i++;
        it = LnNext(it);
    }
    for (a = 0; a < 3; a++) {
        for (b = 0; b < 3; b++) {
            if (score[b] < score[b + 1]) {
                s32 t1 = score[b];
                s32 t2 = score[b + 1];

                score[b] = t2;
                score[b + 1] = t1;
                t1 = order[b];
                t2 = order[b + 1];
                order[b] = t2;
                order[b + 1] = t1;
            }
        }
    }
    if (_CheckFlag(0x30002) == 0) {
        tied = 1;
        for (j = 1; j < 4; j++) {
            if (score[0] == score[j]) {
                tied++;
            }
        }
        lbl_1_bss_3F8 = 0;
        if (tied == 4 && score[0] == 0) {
            lbl_1_bss_3F8 = 1;
            for (m = 0; m < 4; m++) {
                s32 idx = plist[order[m]]->idx;

                if (_CheckFlag(0x10010) == 0) {
                    GwPlayer[idx].mgCoinBonus = 3;
                }
            }
            return;
        }
        if (tied == 1) {
            lbl_1_bss_3F4 = plist[order[0]];
            fn_1_DBB4(M748_Hud());
        }
        for (k = 0; k < tied; k++) {
            plist[order[k]]->unk8C = 1;
            fn_1_1F7A0(plist[order[k]]->idx);
            fn_1_DBA0(M748_Hud(), plist[order[k]]->idx);
        }
    } else {
        for (i = 0; i < 4; i++) {
            s32 idx;
            s32 sc;

            sc = score[i];
            idx = plist[order[i]]->idx;

            GwPlayer[idx].mgScore = sc;
        }
    }
    rank = 0;
    for (i = 0; i < 4; i++) {
        s32 idx = plist[order[i]]->idx;

        if (_CheckFlag(0x10010) == 0) {
            GwPlayer[idx].mgCoinBonus = rank;
        }
        printf((char *)lbl_1_data_174, plist[order[i]]->idx, rank, score[i]);
        if (i < 3 && score[i] != score[i + 1]) {
            rank++;
        }
    }
}
#pragma cplusplus reset

/* Starts the next state for every player; returns 0 if any player is mid-state. */
u8 fn_1_9C50(void)
{
    PLAYER *p;
    u8 all;
    s32 n;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    s16 chrs[4];

    tmp = lbl_1_bss_408.next;
    tmp2 = tmp;
    p = (PLAYER *)tmp2;
    end = &lbl_1_bss_408;
    all = 1;
    n = 0;
    while ((LNODE *)p != end) {
        LNODE *next;

        chrs[n++] = (s16)p->chr;
        if (p->unk8C) {
            fn_1_9CF8(p);
            all = 0;
        } else {
            fn_1_9DE8(p);
        }
        next = p->node.next;
        p = (PLAYER *)next;
    }
    return all;
}

void fn_1_9CF8(PLAYER *thisP)
{
    M748_SET_CB(thisP->cb, lbl_1_data_190);
}

/* Per frame player step. */
void fn_1_9D3C(PLAYER *thisP)
{
    Vec v;

    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    if (thisP->unk48) {
        fn_1_BA34(thisP, &v);
    } else {
        v.x = 0.3f;
        v.y = 1.0f;
    }
    fn_1_BBC4(thisP, &v);
    thisP->unk48 = fn_1_D0AC(thisP);
}

void fn_1_9DE8(PLAYER *thisP)
{
    M748_SET_CB(thisP->cb, lbl_1_data_19C);
}

/* Lowers the player to the floor at 400 units per second. */
void fn_1_9E2C(PLAYER *thisP)
{
    if (thisP->pos.y > 1600.0f) {
        thisP->pos.y = thisP->pos.y - 400.0f / fn_1_1CC8(1.0f);
    } else {
        thisP->pos.y = 1600.0f;
    }
}

/* Points the camera at the tracked player. */
void fn_1_9EAC(void)
{
    if (lbl_1_bss_3F4 != 0) {
        CAM *tmp = (CAM *)lbl_1_bss_18;
        CAM *c = tmp;

        fn_1_5AE0(c, ((PLAYER *)lbl_1_bss_3F4)->idx);
    }
}

/* Camera rig offsets of player `idx` in world space: eye in *a, target in *b. */
void fn_1_9F14(int idx, Vec *a, Vec *b)
{
    PLAYER *p;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_408.next;
    f2 = first;
    p = (PLAYER *)f2;
    end = &lbl_1_bss_408;

    while ((LNODE *)p != end) {
        LNODE *next;
        Mtx m;

        PSMTXRotRad(m, 'y', 0.017453292f * p->yaw);
        if (p->idx == idx) {
            if (p->unk8C) {
                PSMTXMultVec(m, &lbl_1_rodata_5B4, a);
                PSMTXMultVec(m, &lbl_1_rodata_5C0, b);
            } else {
                PSMTXMultVec(m, &lbl_1_rodata_5CC, a);
                PSMTXMultVec(m, &lbl_1_rodata_5D8, b);
            }
            a->x = a->x + p->pos.x;
            a->y = a->y + p->pos.y;
            a->z = a->z + p->pos.z;
            b->x = b->x + p->pos.x;
            b->y = b->y + p->pos.y;
            b->z = b->z + p->pos.z;
            break;
        }
        next = p->node.next;
        p = (PLAYER *)next;
    }
}

/* Same with the fixed far offsets. */
void fn_1_A070(int idx, Vec *a, Vec *b)
{
    PLAYER *p;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_408.next;
    f2 = first;
    p = (PLAYER *)f2;
    end = &lbl_1_bss_408;

    while ((LNODE *)p != end) {
        LNODE *next;
        Mtx m;

        PSMTXRotRad(m, 'y', 0.017453292f * p->yaw);
        if (p->idx == idx) {
            Vec va = lbl_1_rodata_5E8;
            Vec vb = lbl_1_rodata_5F4;

            PSMTXMultVec(m, &va, a);
            PSMTXMultVec(m, &vb, b);
            a->x = a->x + p->pos.x;
            a->y = a->y + p->pos.y;
            a->z = a->z + p->pos.z;
            b->x = b->x + p->pos.x;
            b->y = b->y + p->pos.y;
            b->z = b->z + p->pos.z;
            break;
        }
        next = p->node.next;
        p = (PLAYER *)next;
    }
}

/* Player update: state callback, motion, vibration, model tilt. */
#pragma cplusplus on
extern "C" void fn_1_A1CC(PLAYER *self)
{
    (((M748Cls *)self)->*(*(M748PMF *)&self->cb))();
    fn_1_A2E4(self);
    if (fn_1_1F248() == 2) {
        fn_1_A234(self);
    }
    fn_1_A44C(self);
    self->unkB0++;
}
#pragma cplusplus reset

/* Controller vibration timers. */
void fn_1_A234(PLAYER *thisP)
{
    if (thisP->pad >= 0) {
        if (thisP->unk94 > 0) {
            thisP->unk94--;
        }
        if (thisP->unk98 > 0) {
            thisP->unk98--;
        }
        if (thisP->unk94 != 0) {
            omVibrate((s16)thisP->idx, 20, 7, 3);
        } else if (thisP->unk98 != 0) {
            omVibrate((s16)thisP->idx, 20, 20, 0);
        }
    }
}

void fn_1_A2E4(PLAYER *thisP)
{
    thisP->unk48 = 0;
    fn_1_AAE8(thisP);
    {
        u8 *hit = &thisP->unk48;

        *hit = *hit | fn_1_D0AC(thisP);
    }
}

/* Applies the Z, X, Y rotations of *rot to m. */
void fn_1_A340(Mtx m, Vec *rot)
{
    Mtx t;

    if (0.0f != rot->z) {
        PSMTXRotRad(t, 'Z', 0.017453292f * rot->z);
        PSMTXConcat(t, m, m);
    }
    if (0.0f != rot->x) {
        PSMTXRotRad(t, 'X', 0.017453292f * rot->x);
        PSMTXConcat(t, m, m);
    }
    if (0.0f != rot->y) {
        PSMTXRotRad(t, 'Y', 0.017453292f * rot->y);
        PSMTXConcat(t, m, m);
    }
}

/* Orients the body and marker models: heading plus a wobble that grows with the tick count. */
void fn_1_A44C(PLAYER *thisP)
{
    Vec rot;
    Mtx m;
    Mtx t;
    f32 ang;
    f32 amp;

    thisP->tilt.y = thisP->yaw;
    thisP->tilt.x = 20.0f * thisP->lean;
    thisP->tilt.z = 20.0f * -thisP->bank;
    rot = thisP->tilt;
    ang = 360.0f * (thisP->tick & 0x1F) / 32.0f - 180.0f;
    amp = (f32)(s32)thisP->tick / 10.0f;
    rot.x = rot.x + amp * cos(3.141592653589793 * ang / 180.0);
    rot.z = rot.z + amp * sin(3.141592653589793 * ang / 180.0);
    PSMTXIdentity(m);
    if (0.0f != rot.z) {
        PSMTXRotRad(t, 'Z', 0.017453292f * rot.z);
        PSMTXConcat(t, m, m);
    }
    if (0.0f != rot.x) {
        PSMTXRotRad(t, 'X', 0.017453292f * rot.x);
        PSMTXConcat(t, m, m);
    }
    if (0.0f != rot.y) {
        PSMTXRotRad(t, 'Y', 0.017453292f * rot.y);
        PSMTXConcat(t, m, m);
    }
    fn_1_20988(&thisP->body, m);
    fn_1_20528(&thisP->body, &thisP->pos);
    fn_1_20988(&thisP->marker, m);
    fn_1_20528(&thisP->marker, &thisP->pos);
}

/* Player-player collision: if a and b are closer than 400, writes the displacement that moves each to the
 * 400 separation (along the line between them, from the midpoint) and returns 1. */
u8 fn_1_A6FC(PLAYER *self, Vec *a, Vec *b, Vec *outA, Vec *outB)
{
    f64 dx;
    f64 dz;
    f64 d;
    f64 ux;
    f64 uz;
    f64 mx;
    f64 mz;

    if (lbl_1_bss_418 == 0) {
        lbl_1_bss_410 = 400.0;
        lbl_1_bss_418 = 1;
    }
    dx = b->x - a->x;
    dz = b->z - a->z;
    d = sqrt(dx * dx + dz * dz);
    if (d > lbl_1_bss_410 || d == 0.0) {
        outA->x = 0.0f;
        outA->y = 0.0f;
        outA->z = 0.0f;
        outB->x = 0.0f;
        outB->y = 0.0f;
        outB->z = 0.0f;
        return 0;
    }
    ux = dx * lbl_1_bss_410 / d;
    uz = dz * lbl_1_bss_410 / d;
    mx = 0.5 * (b->x + a->x);
    mz = 0.5 * (b->z + a->z);
    ux = ux / 2.0;
    uz = uz / 2.0;
    outA->x = mx - ux - a->x;
    outA->z = mz - uz - a->z;
    outB->x = mx + ux - b->x;
    outB->z = mz + uz - b->z;
    return 1;
}

/* Player-player collision: each player is a capsule of three points along its heading. Overlapping points are
 * pushed apart (fn_1_A6FC); on a hit both players get a vibration timer, a push-back and a sound. */
void fn_1_AAE8(PLAYER *thisP)
{
    LNODE *end;
    u8 hit;
    PLAYER *other;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_408.next;
    f2 = first;
    other = (PLAYER *)f2;
    end = &lbl_1_bss_408;
    {
    Vec cap[3] = { { 0.0f, 0.0f, 100.0f }, { 0.0f, 0.0f, -100.0f }, { 0.0f, 0.0f, -300.0f } };

    for (; &other->node != end; other = (PLAYER *)LnNext(&other->node)) {
        Mtx ma;
        Mtx mb;
        Vec pa[3];
        Vec pb[3];
        f64 dy;
        f64 dx;
        f64 dz;
        f64 d;
        s32 i;
        s32 j;
        s32 k;

        if (thisP == other) {
            continue;
        }
        dy = other->pos.y - thisP->pos.y;
        if (fabs(dy) > 300.0) {
            continue;
        }
        dx = other->pos.x - thisP->pos.x;
        dz = other->pos.z - thisP->pos.z;
        d = sqrt(dx * dx + dz * dz);
        if (d > 1000.0 || d == 0.0) {
            continue;
        }
        PSMTXRotRad(ma, 'y', 0.017453292f * thisP->yaw);
        PSMTXRotRad(mb, 'y', 0.017453292f * other->yaw);
        for (i = 0; i < 3; i++) {
            PSMTXMultVec(ma, &cap[i], &pa[i]);
            PSMTXMultVec(mb, &cap[i], &pb[i]);
            pa[i].x += thisP->pos.x;
            pa[i].z += thisP->pos.z;
            pb[i].x += other->pos.x;
            pb[i].z += other->pos.z;
        }
        for (j = 0; j < 3; j++) {
            for (k = 0; k < 3; k++) {
                Vec pushA;
                Vec pushB;
                s32 m;

                hit = fn_1_A6FC(thisP, &pa[j], &pb[k], &pushA, &pushB);
                thisP->pos.x += pushA.x;
                thisP->pos.z += pushA.z;
                other->pos.x += pushB.x;
                other->pos.z += pushB.z;
                for (m = 0; m < 3; m++) {
                    pa[m].x += pushA.x;
                    pa[m].z += pushA.z;
                    pb[m].x += pushB.x;
                    pb[m].z += pushB.z;
                }
                if (hit) {
                    f64 dx;
                    f64 dz;
                    f64 d;
                    f64 kx;
                    f64 kz;
                    u8 first = 0;

                    if (thisP->unk94 == 0) {
                        thisP->unk94 = (s32)fn_1_1CC8(0.25f);
                        first = 1;
                    }
                    if (other->unk94 == 0) {
                        other->unk94 = (s32)fn_1_1CC8(0.25f);
                        first = 1;
                    }
                    if (first) {
                        HuAudFXPlay(0x671);
                    }
                    other->unkAC = thisP->unkAC = (s32)fn_1_1CC8(0.25f);
                    other->unk34 = thisP->unk34 = other->tick = thisP->unk34 = (s32)fn_1_1CC8(0.5f);
                    dx = thisP->pos.x - other->pos.x;
                    dz = thisP->pos.z - other->pos.z;
                    d = sqrt(dx * dx + dz * dz);
                    if (lbl_1_bss_428 == 0) {
                        lbl_1_bss_420 = 100.0 / fn_1_1CC8(1.0f);
                        lbl_1_bss_428 = 1;
                    }
                    kx = lbl_1_bss_420 * dx / d;
                    kz = lbl_1_bss_420 * dz / d;
                    thisP->knock.x = kx;
                    thisP->knock.z = kz;
                    other->knock.x = -kx;
                    other->knock.z = -kz;
                }
            }
        }
        fn_1_D0AC(thisP);
        fn_1_D0AC(other);
    }
    }
}

/* Waits for the round to start, then switches to the playing state. */
void fn_1_B76C(PLAYER *thisP)
{
    if (fn_1_1F248() == 2) {
        M748_SET_CB(thisP->cb, lbl_1_data_1A8);
    }
}

/* Playing state: steer (COM or stick), collect markers, take hits from debris. */
#pragma dont_inline on
void fn_1_B7D8(PLAYER *thisP)
{
    Vec in;
    Vec hit;

    in.x = 0.0f;
    in.y = 0.0f;
    in.z = 0.0f;
    if (thisP->unk48) {
        fn_1_BA34(thisP, &in);
    } else if (--thisP->unkAC < 0) {
        thisP->unkAC = 0;
        fn_1_CFC8(thisP, &in);
    }
    fn_1_BBC4(thisP, &in);
    switch (fn_1_81C(&thisP->pos)) {
        case 0: {
            HUD *h0;
            HUD *hud;

            thisP->score++;
            h0 = (HUD *)lbl_1_bss_2C;
            hud = h0;
            fn_1_DB90(hud, thisP->idx, thisP->score);
            if ((thisP->idx & 1) == 0) {
                fn_1_E348(0x66B);
            } else {
                fn_1_E348(0x66C);
            }
            break;
        }
        case 1: {
            HUD *h0;
            HUD *hud;

            thisP->score += 3;
            h0 = (HUD *)lbl_1_bss_2C;
            hud = h0;
            fn_1_DB90(hud, thisP->idx, thisP->score);
            if ((thisP->idx & 1) == 0) {
                fn_1_E348(0x66D);
            } else {
                fn_1_E348(0x66E);
            }
            break;
        }
    }
    if (fn_1_1AB0(&thisP->pos, &hit)) {
        thisP->unk94 = (s32)fn_1_1CC8(0.5f);
        thisP->unkAC = (s32)fn_1_1CC8(0.5f);
        thisP->unk34 = thisP->tick = (s32)fn_1_1CC8(0.5f);
        thisP->knock.x = hit.x;
        thisP->knock.y = hit.y;
        thisP->knock.z = hit.z;
        thisP->knock.x *= 0.05f;
        thisP->knock.z *= 0.05f;
        if ((thisP->idx & 1) == 0) {
            fn_1_E348(0x66F);
        } else {
            fn_1_E348(0x670);
        }
    }
}
#pragma dont_inline reset

/* COM steering: turn towards the arena centre; out->x = steer (-1..1), out->y = throttle (+1 / -1). */
void fn_1_BA34(PLAYER *thisP, Vec *out)
{
    f32 target;
    f32 d;

    target = 180.0 * (atan2(-thisP->pos.x, -thisP->pos.z) / 3.141592653589793);
    d = target - thisP->tilt.y;
    if (d > 180.0f) {
        d -= 360.0f;
    }
    if (d < -180.0f) {
        d += 360.0f;
    }
    out->x = -d / 90.0f;
    if (out->x > 1.0f) {
        out->x = 1.0f;
    }
    if (out->x < -1.0f) {
        out->x = -1.0f;
    }
    if (fabs(d) < 90.0) {
        out->y = 1.0f;
    } else {
        out->y = -1.0f;
    }
}

/* Applies steering input: eases the bank, turns the heading, then the speed. */
void fn_1_BBC4(PLAYER *thisP, Vec *in)
{
    thisP->bank += (-in->x - thisP->bank) / fn_1_1368(0.2);
    thisP->yaw += 90.0f * thisP->bank / fn_1_1368(1.0);
    if (thisP->yaw > 180.0f) {
        thisP->yaw -= 360.0f;
    }
    if (thisP->yaw < -180.0f) {
        thisP->yaw += 360.0f;
    }
    fn_1_BCD8(thisP, in->y);
    fn_1_BD64(thisP);
}

/* Eases the lean towards the throttle (reverse is half strength). */
void fn_1_BCD8(PLAYER *thisP, f32 v)
{
    if (v < 0.0f) {
        v = v / 2.0;
    }
    thisP->lean = thisP->lean + (v - thisP->lean) / fn_1_1CC8(0.5f);
}

/* Player physics step: smooths the velocity, adds thrust along the heading, applies sideways drag in local
 * space (3x while sliding), then integrates the position and the hit knock-back. */
void fn_1_BD64(PLAYER *thisP)
{
    f64 vx;
    f64 vy;
    f64 vz;
    f64 len;
    f32 drag;
    f32 grip;
    f32 yawNew;
    f32 k;
    f32 side;
    Vec b;
    Vec a;
    Vec c;
    Mtx m;
    Mtx inv;

    if (lbl_1_bss_438 == 0) {
        lbl_1_bss_430 = fn_1_1CC8(1.0f);
        lbl_1_bss_438 = 1;
    }
    vx = lbl_1_bss_430 * thisP->delta.x / 100.0;
    vy = lbl_1_bss_430 * thisP->delta.y / 100.0;
    vz = lbl_1_bss_430 * thisP->delta.z / 100.0;
    len = sqrt(vx * vx + vz * vz);
    a.x = 0.0f;
    a.y = 0.0f;
    a.z = len;
    PSMTXRotRad(m, 'y', 0.017453292f * thisP->yaw);
    PSMTXMultVec(m, &a, &b);
    vx = 0.01 * (99.0 * vx + b.x);
    vy = 0.01 * (99.0 * vy + b.y);
    vz = 0.01 * (99.0 * vz + b.z);
    grip = 1.0f;
    a.x = 0.0f;
    a.y = 0.0f;
    a.z = 2.0 * (0.002 * thisP->lean * grip);
    yawNew = thisP->yaw + 0.05 * thisP->bank;
    if (thisP->yaw > 180.0f) {
        thisP->yaw -= 360.0f;
    }
    if (thisP->yaw < -180.0f) {
        thisP->yaw += 360.0f;
    }
    PSMTXRotRad(m, 'y', 0.017453292f * yawNew);
    PSMTXMultVec(m, &a, &b);
    if (lbl_1_bss_448 == 0) {
        lbl_1_bss_440 = 10000.0 / lbl_1_bss_430;
        lbl_1_bss_448 = 1;
    }
    vx += lbl_1_bss_440 * b.x;
    vy += lbl_1_bss_440 * b.y;
    vz += lbl_1_bss_440 * b.z;
    drag = 1.0f;
    a.x = vx;
    a.y = vy;
    a.z = vz;
    PSMTXInverse(m, inv);
    PSMTXMultVec(inv, &a, &b);
    if (thisP->unk48) {
        drag *= 3.0f;
    }
    c.z = b.z - 0.015 * b.z * drag;
    c.x = b.x - 0.03 * b.x * drag;
    c.y = 0.0f;
    side = b.x; /* MATCH HACK */
    PSMTXMultVec(m, &c, &b);
    thisP->tick--;
    if (thisP->tick < 0) {
        thisP->tick = 0;
    } else {
        k = (f32)thisP->tick / (f32)thisP->unk34;
        thisP->pos.x = thisP->pos.x + thisP->knock.x * k;
        thisP->pos.z = thisP->pos.z + thisP->knock.z * k;
    }
    thisP->pos.x = thisP->pos.x + 100.0 * (b.x / lbl_1_bss_430);
    thisP->pos.z = thisP->pos.z + 100.0 * (b.z / lbl_1_bss_430);
    thisP->unk48 = 0;
}

/* COM driver: picks/validates a target, then turns towards it and sets stick x (steer) and y (throttle). */
void fn_1_C4C4(PLAYER *thisP, Vec *out)
{
    f64 dx;
    f64 dz;
    f64 dist;
    f32 target;
    f32 diff;
    f32 ad;

    if (thisP->goalId < 0) {
        thisP->goalId = fn_1_61C(&thisP->goal, &thisP->pos, lbl_1_rodata_6F8[thisP->dif]);
    } else if (!fn_1_95C(&thisP->goal, thisP->goalId)) {
        fn_1_CC90(thisP);
    }
    dx = thisP->goal.x - thisP->pos.x;
    dz = thisP->goal.z - thisP->pos.z;
    dist = sqrt(dx * dx + dz * dz);
    if (dist < 500.0) {
        fn_1_CC90(thisP);
        dx = thisP->goal.x - thisP->pos.x;
        dz = thisP->goal.z - thisP->pos.z;
        dist = sqrt(dx * dx + dz * dz);
    }
    target = 180.0 * (atan2(dx, dz) / 3.141592653589793);
    diff = target - thisP->tilt.y;
    if (diff > 180.0f) {
        diff -= 360.0f;
    }
    if (diff < -180.0f) {
        diff += 360.0f;
    }
    ad = fabs(diff);
    if (ad < 90.0 || dist > 2500.0) {
        if (ad < 45.0f) {
            out->y = 100.0 * (dist / 15.0);
        }
        out->x = -diff / 10.0f;
    } else {
        if (ad > 135.0f) {
            out->y = 100.0 * (-dist / 5.0);
        }
        out->x = (180.0 - diff) / 10.0;
    }
    if (out->x > 1.0f) {
        out->x = 1.0f;
    }
    if (out->x < -1.0f) {
        out->x = -1.0f;
    }
    if (out->y > 1.0f) {
        out->y = 1.0f;
    }
    if (out->y < -1.0f) {
        out->y = -1.0f;
    }
    out->x = out->x * lbl_1_rodata_708[thisP->dif];
    out->y = out->y * lbl_1_rodata_708[thisP->dif];
}

/* Random point on the arena ring (second copy). */
void fn_1_CBCC(Vec *out)
{
    Mtx m;
    Vec v;
    f32 ang;

    ang = 360.0f * fn_1_22BB0() - 180.0f;
    PSMTXRotRad(m, 'y', 0.017453292f * ang);
    v.x = v.y = 0.0f;
    v.z = 14000.0f * fn_1_22BB0();
    PSMTXMultVec(m, &v, out);
    out->y = 2000.0f;
}

/* COM target choice. dif 3 tries the nearest marker, 2 a random marker, otherwise (or on a miss) a random point
 * in the quadrant away from the current one. */
#pragma inline_max_size(16)
void fn_1_CC90(PLAYER *thisP)
{
    switch (thisP->dif) {
        case 0: {
            Mtx m;
            Vec v;
            f32 ang;

            ang = 360.0f * fn_1_22BB0() - 180.0f;
            PSMTXRotRad(m, 'y', 0.017453292f * ang);
            v.x = v.y = 0.0f;
            v.z = 14000.0f * fn_1_22BB0();
            PSMTXMultVec(m, &v, &thisP->goal);
            thisP->goal.y = 2000.0f;
            thisP->goalId = -1;
            break;
        }
        case 3:
            if (fn_1_22B2C() & 1) {
                thisP->goalId = fn_1_61C(&thisP->goal, &thisP->pos, 5000.0f);
                if (thisP->goalId >= 0) {
                    break;
                }
            }
            /* fallthrough */
        case 2:
            if (fn_1_22B2C() & 1) {
                thisP->goalId = fn_1_728(&thisP->goal);
                if (thisP->goalId >= 0) {
                    break;
                }
            }
            /* fallthrough */
        case 1: {
            s32 sel;
            s32 zq;
            s32 xq;
            s32 q;
            s32 pick;
            Mtx m;
            Vec v;
            f32 ang;

            if (thisP->pos.y < 0.0f) {
                zq = 0;
            } else {
                zq = 2;
            }
            if (thisP->pos.x < 0.0f) {
                xq = 0;
            } else {
                xq = 1;
            }
            q = xq + zq;
            pick = (3 * (u16)fn_1_22B2C()) >> 16;
            sel = lbl_1_rodata_74C[q][pick];
            ang = 360.0f * fn_1_22BB0() - 180.0f;
            PSMTXRotRad(m, 'y', 0.017453292f * ang);
            v.x = v.y = 0.0f;
            v.z = 14000.0f * fn_1_22BB0();
            PSMTXMultVec(m, &v, &thisP->goal);
            thisP->goal.y = 2000.0f;
            thisP->goalId = -1;
            thisP->goal.x = lbl_1_rodata_77C[sel].x * fabs(thisP->goal.x);
            thisP->goal.z = lbl_1_rodata_77C[sel].z * fabs(thisP->goal.z);
            break;
        }
    }
}
#pragma inline_max_size(512)

/* Sets a vector from three values. */
static inline void M748_VecSet(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

/* Reads the movement input of a player: stick for humans, AI for COM. */
void fn_1_CFC8(PLAYER *thisP, Vec *out)
{
    f32 x;
    f32 y;

    if (fn_1_1F248() == 2) {
        x = 0.0f;
        y = 0.0f;
        if (thisP->pad < 0) {
            fn_1_C4C4(thisP, out);
        } else {
            x = HuPadStkXf[thisP->pad];
            y = HuPadStkYf[thisP->pad];
            M748_VecSet(out, x, y, 0.0f);
        }
    }
}

/* Arena boundary: if the player is more than 16000 from the centre, pull the position back; returns 1 when it did. */
u8 fn_1_D0AC(PLAYER *thisP)
{
    f64 x = thisP->pos.x;
    f64 z = thisP->pos.z;
    f64 d2 = x * x + z * z;
    f64 len;

    if (d2 > 256000000.0) {
        len = sqrt(d2);
        thisP->pos.x = thisP->pos.x - 0.001 * (thisP->pos.x - 16000.0 * (x / len));
        thisP->pos.z = thisP->pos.z - 0.001 * (thisP->pos.z - 16000.0 * (z / len));
        return 1;
    }
    return 0;
}

void fn_1_D420(LNODE *head, void (*fn)(void *))
{
    LNODE *h = head;
    LNODE *t = head->next;
    LNODE *f = t;

    fn_1_D480(f, h, fn);
}

void fn_1_D480(LNODE *first, LNODE *last, void (*fn)(void *))
{
    while (first != last) {
        fn(first);
        first = LnNext(first);
    }
}

/* Static constructor: game timing constants and the player list head. */
void fn_1_D4E0(void)
{
    LNODE *l;
    LNODE *m;

    lbl_1_bss_3E8 = fn_1_12E4(2);
    lbl_1_bss_3EC = 210;
    lbl_1_bss_3F0 = 210;
    l = &lbl_1_bss_408;
    fn_1_1E610(l);
    m = l;
    fn_1_1344C(m, (void *)fn_1_D3C8, lbl_1_bss_3FC);
}

/* HUD constructor. */
HUD *fn_1_D56C(HUD *thisP)
{
    s32 i;
    HUD *self = thisP;
    HUD *self2 = self;
    u8 *p;

    fn_1_1E610(&self2->node);
    self->vtbl = lbl_1_data_94;
    self->flags = 0;
    fn_1_1E6D4(&self->node, &lbl_1_bss_48C);
    p = (u8 *)&thisP->on;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_2C = p;
    thisP->vtbl = lbl_1_data_1B8;
    thisP->on = 0;
    thisP->unk12 = 0;
    thisP->unk13 = 0;
    for (i = 0; i < 4; i++) {
        HUDPANEL *p2 = (HUDPANEL *)&thisP->panel[i];

        p2->val = 0.0f;
    }
    return thisP;
}

/* Lays out panel `idx` around (x, y) with the given text width and height, clamped to the screen. */
void fn_1_D644(HUD *hud, int idx, u8 wide, f32 x, f32 y, f32 w, f32 h)
{
    HUDPANEL *p = (HUDPANEL *)&hud->panel[idx];
    f32 hh;
    f32 base;
    s32 n;
    f32 fw;
    f32 halfW;
    f32 halfH;
    f32 pad;
    f32 sx;

    hh = h - 6.0f;
    base = 0.0f;
    if (wide) {
        base = 48.0f;
    }
    n = (s32)(base + w);
    n = (n + 15) & 0xFFF0;
    fw = (f32)n;
    halfW = fw / 2.0f;
    halfH = hh / 2.0f;
    if (x + halfW > 562.0f) {
        x = 562.0f - halfW;
    }
    if (x - halfW < 16.0f) {
        x = 16.0f + halfW;
    }
    if (y + halfH > 442.0f) {
        y = 442.0f - halfH;
    }
    if (y - halfH < 39.0f) {
        y = 39.0f + halfH;
    }
    sx = x - halfW;
    pad = (fw - base) / 2.0f;
    sx += (base + pad) - 0.5f * w;
    p->width = fw;
    p->bx = x;
    p->by = y;
    p->sx = sx;
    p->sy = y;
}

/* Creates the panel of player `idx` at its corner of the screen. */
void fn_1_D854(HUD *hud, int idx, int chr)
{
    HUDPANEL *p;
    MGSCORE *score;


    fn_1_D644(hud, idx, 1, lbl_1_rodata_800[idx][0], lbl_1_rodata_800[idx][1], 40.0f, 48.0f);
    p = (HUDPANEL *)&hud->panel[idx];
    p->flag = 0;
    p->box = MgScoreBoxCreateChar((s16)p->width, 0x30, chr);
    MgScoreBoxTPLvlSet(p->box, 0.0f);
    MgScoreBoxDispSet(p->box, 0);
    MgScoreBoxCharColorSet(p->box, idx);
    MgScoreBoxPosSet(p->box, p->bx, p->by);
    score = p->score = MgScoreCreate(0xBA001A, -1, 1);
    MgScoreDigitNumSet(score, 2);
    MgScoreDispOff(score);
    MgScorePosSet(score, p->sx, p->sy);
    MgScoreColorSet(score, 255, 216, 21);
    *(s32 *)p->pad10 = chr;
    p->value = 0;
}

void fn_1_DB90(HUD *hud, int idx, int value)
{
    *(s32 *)((u8 *)hud + idx * 0x2C + 0x28) = value;
}

void fn_1_DBA0(HUD *hud, int idx)
{
    *((u8 *)hud + idx * 0x2C + 0x1C) = 1;
}

void fn_1_DBB4(HUD *hud)
{
    hud->unk13 = 1;
}

/* Pushes one panel to the score box and score number. */
void fn_1_DBC0(HUD *hud, HUDPANEL *p)
{
    MgScoreBoxPosSet(p->box, p->bx, p->by);
    MgScoreBoxDispSet(p->box, 1);
    MgScoreBoxTPLvlSet(p->box, 1.0f);
    MgScorePosSet(p->score, p->sx, p->sy);
    MgScoreValueIntSet(p->score, p->value);
    MgScoreDispOn(p->score);
    MgScoreTPLvlSet(p->score, 1.0f);
}

/* HUD update: slides the panels apart while the score boxes are shown. */
void fn_1_DC50(HUD *thisP)
{
    s32 i;

    if (thisP->on) {
        for (i = 0; i < 4; i++) {
            HUDPANEL *p = (HUDPANEL *)&thisP->panel[i];

            if (lbl_1_bss_454 == 0) {
                lbl_1_bss_450 = 200.0 / fn_1_1CC8(0.5f);
                lbl_1_bss_454 = 1;
            }
            if (thisP->unk12) {
                if (i & 1) {
                    p->bx = p->bx + lbl_1_bss_450;
                    p->sx = p->sx + lbl_1_bss_450;
                } else {
                    p->bx = p->bx - lbl_1_bss_450;
                    p->sx = p->sx - lbl_1_bss_450;
                }
            }
            fn_1_DBC0(thisP, p);
        }
    }
}

/* HUD events. */
void fn_1_DDF0(HUD *thisP, int ev)
{
    thisP->flags &= ~(1 << ev);
    switch (ev) {
        case 0:
            break;
        case 1:
            break;
        case 2:
            thisP->on = 1;
            break;
        case 3:
            break;
        case 4:
            if (thisP->unk13 != 0) {
                thisP->unk12 = 1;
            }
            break;
    }
}

/* HUD destructor. */
HUD *fn_1_DE50(HUD *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_1B8;
        if (&thisP->on != 0) {
            lbl_1_bss_2C = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_94;
            if (thisP != 0) {
                fn_1_1E61C(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

/* Creates the operator new heap on first use. */
void fn_1_13380(void)
{
    if (lbl_1_bss_468 == 0) {
        s32 size = lbl_1_rodata_918;
        void *mem;

        switch (lbl_1_rodata_920) {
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
            lbl_1_bss_468 = fn_1_13878(m2, size);
        }
    }
}

/* Registers a destructor for a static object. */
#pragma dont_inline on
void fn_1_1344C(void *obj, void *dtor, void *node)
{
    ((ATEXIT *)node)->next = lbl_1_bss_470;
    ((ATEXIT *)node)->dtor = dtor;
    ((ATEXIT *)node)->obj = obj;
    lbl_1_bss_470 = node;
}
#pragma dont_inline reset

/* Runs the registered static destructors. */
void fn_1_13474(void)
{
    ATEXIT *p;

    while ((p = lbl_1_bss_470) != 0) {
        lbl_1_bss_470 = p->next;
        p->dtor(p->obj, -1);
    }
}

/* Reads the camera fov into the layout, converted to radians. */
void fn_1_154D0(M748VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_A30 * v->fov;
}

/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_167F8(M748CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_A3C;
    }
    return fn_1_213DC((M748MODELREC *)thisP) / fn_1_214C8((M748MODELREC *)thisP);
}

/* Posts event `ev` to every registered object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1EFEC {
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
extern "C" RequestList lbl_1_bss_48C;
extern "C" u32 lbl_1_bss_494;
extern "C" void fn_1_1EFEC(s32 request)
{
    RequestObject *object = lbl_1_bss_48C.front();
    Node *end = lbl_1_bss_48C.end_node();
    lbl_1_bss_494 = request;
    for (; object != end; object = object->next()) {
        object->flags |= 1U << request;
        object->flagEnabled(request);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* True once every object has handled the current event. */
u8 fn_1_1F084(void)
{
    LNODE *it;
    LNODE *end;
    s32 ev;
    LNODE *a;
    LNODE *b;
    LNODE *nx;

    a = lbl_1_bss_48C.next;
    b = a;
    it = b;
    end = &lbl_1_bss_48C;
    while (it != end) {
        ev = lbl_1_bss_494;

        if (((ROBJ *)it)->flags & (1 << ev)) {
            return 0;
        }
        nx = it->next;
        it = nx;
    }
    return 1;
}

static inline void RobjUpdate(ROBJ *o)
{
    o->vtbl->update(o);
}

/* Updates every registered object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F110 {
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
extern "C" RequestList lbl_1_bss_48C;
extern "C" void fn_1_1F110(void)
{
    RequestObject *object = lbl_1_bss_48C.front();
    Node *end = lbl_1_bss_48C.end_node();
    for (; object != end; object = object->next()) {
        object->update();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Destroys every registered object (last first). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F180 {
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
extern "C" RequestList lbl_1_bss_48C;
extern "C" void fn_1_1F180(void)
{
    while (!lbl_1_bss_48C.empty()) {
        delete lbl_1_bss_48C.back();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

s32 fn_1_1F248(void)
{
    return lbl_1_bss_494;
}

/* Static constructor of the registry head. */
void fn_1_1F258(void)
{
    LNODE *l = &lbl_1_bss_48C;
    LNODE *m;

    fn_1_1E610(l);
    m = l;
    fn_1_1344C(m, (void *)fn_1_1F2B0, lbl_1_bss_480);
}

/* ==== HAND END ==== */


static u32 VecAllocMax(void)
{
    return M748_VEC_MAX;
}


static u32 VecMaxSize2(M748INTVEC *vec)
{
    return VecAllocMax();
}


static u32 VecMaxSize(M748INTVEC *vec)
{
    return VecMaxSize2(vec);
}


static u32 VecCapacity(M748INTVEC *vec)
{
    return vec->unk0;
}


static s32 *VecEnd(M748INTVEC *vec)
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


static GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_44;
}
#pragma dont_inline off


static f32 M748_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M748SNDVIEW *view)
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
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

static u8 SprLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}
static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}
/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}
static f32 M748_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}


static f32 M748_Min2(f32 a, f32 b)
{
    return M748_Min1(a, b);
}


static f32 M748_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}


static f32 M748_Max2(f32 a, f32 b)
{
    return M748_Max1(a, b);
}

static f32 M748_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}
/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M748_VecDtor(Vec *x)
{
    return x;
}
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}


static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}


static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}


static u8 FnLessR(u8 *self, M748FUNCTOR **a, M748FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}
static M748QENT *M748_QEntDtor(M748QENT *x)
{
    return x;
}


/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M748QENT *a, M748QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}


/* std::less<s32>. */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}


/* map::insert(pair): returns the node and whether it was new. */
static u8 RegLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 RegLessR2(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline off


/* ---- intrusive circular list (LNODE) ---- */

/* Circular list is empty (sentinel points at itself). */
static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}
#pragma dont_inline off

M748MODELREC *fn_1_150(M748MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_203C0((M748MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_1371C(r);
        }
    }
    return r;
}


void *fn_1_1B0(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}


void *fn_1_D70(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline off


void fn_1_12BC(void)
{
}
#pragma dont_inline on

s32 fn_1_12E4(s32 sec)
{
    return sec * 60;
}
#pragma dont_inline off

/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_137C(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_105C
}


/* Adjustor thunks of the game object's secondary bases. */
asm void fn_1_1384(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_E3C
}
#pragma dont_inline off


void *fn_1_16A0(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline off


void fn_1_1AAC(void)
{
}
#pragma dont_inline on
f32 fn_1_1CC8(f32 sec)
{
    return 60.0f * sec;
}
#pragma dont_inline off


void *fn_1_1DF4(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline off


/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_1EAC(void)
{
    lbl_1_bss_60 = fn_1_12E4(2);
    lbl_1_bss_64 = (s32)fn_1_1368(3.5);
    lbl_1_bss_68 = (s32)fn_1_1368(3.5);
}


void fn_1_3AF4(void)
{
}


void fn_1_3AF8(void)
{
}


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_3AFC(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on


/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_3B58(void *obj, s16 del)
{
    if (obj != 0) {
        ((M748OBJ *)obj)->vtbl = (void **)lbl_1_data_94;
        if (obj != 0) {
            fn_1_1E61C((LNODE *)obj, 0);
        }
        if (del > 0) {
            fn_1_1371C(obj);
        }
    }
    return obj;
}
#pragma dont_inline off


void *fn_1_3BC4(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline off


void fn_1_3C1C(void)
{
}


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_5D54(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_18 = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off


void *fn_1_60BC(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}


void *fn_1_6660(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}


void *fn_1_6C58(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline off


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_7160(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off


void *fn_1_74AC(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}


void *fn_1_7504(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}


void *fn_1_755C(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline off


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_78CC(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_7C8C(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3C = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_8C14(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}

/* Vector buffer owners: free the buffer, then the object itself. */
M748INTVEC *fn_1_93A8(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1371C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


M748INTVEC *fn_1_943C(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1371C(d);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


M748INTVEC *fn_1_D2EC(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1371C(d);
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off


void *fn_1_D370(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}


void *fn_1_D3C8(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline off


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_DEEC(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_DF48(u16 mask)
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


M748SNDVIEW *fn_1_DFAC(u16 mask)
{
    s32 i;
    M748SNDVIEW *v;

    v = lbl_1_data_1D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_1D0;
}


/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_E010(Vec *pos, Vec *out, HU3D_CAMERA *cam, M748SNDVIEW *view)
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


/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_E164(f32 dist)
{
    M748RANGE *r = &lbl_1_data_290;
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


/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_E258(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}


s32 fn_1_E348(s32 id)
{
    return HuAudFXPlay(id);
}


void fn_1_E370(s32 id)
{
    HuAudFXStop(id);
}


/* Sets the distance range table (data_710). */
void fn_1_E398(s32 lo, s32 hi, f32 far, f32 near)
{
    M748RANGE *r = &lbl_1_data_290;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}
#pragma dont_inline off


void fn_1_E3C4(void)
{
}
#pragma dont_inline off


/* Sets the view entries of every camera bit in mask. */
void fn_1_E3C8(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M748SNDVIEW *v;
    s32 i;

    v = lbl_1_data_1D0;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}


/* View layouts by player count / split mode. */
void fn_1_E428(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_E3C8(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_E3C8(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_E3C8(1, 0x30, 0x40, 0.59999996f);
        fn_1_E3C8(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_E3C8(5, 0x30, 0x40, 1.2f);
        fn_1_E3C8(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_E3C8(1, 0x30, 0x38, 0.29999998f);
        fn_1_E3C8(2, 0x38, 0x40, 0.29999998f);
        fn_1_E3C8(4, 0x40, 0x48, 0.29999998f);
        fn_1_E3C8(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}


/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_E850(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DF48(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_E164(PSVECMag(&d));
}


f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M748SNDVIEW *view)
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
s16 fn_1_E9D4(u16 mask, Vec *pos)
{
    M748SNDVIEW *view = fn_1_DFAC(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_DF48(mask), view);
    return fn_1_E258(&out.x, (s32 *)view);
}


/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_EC6C(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M748SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_DFAC(mask);
    dist = M784_Proj(pos, &out, fn_1_DF48(mask), view);
    *vol = (s16)fn_1_E164(dist);
    *pan = fn_1_E258(&out.x, (s32 *)view);
}


void fn_1_F04C(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_E9D4(mask, pos));
}


void fn_1_F30C(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_E9D4(mask, pos), delay);
}


#pragma cplusplus on
namespace std {
namespace __fn_1_F5D4 {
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
extern "C" CameraSoundParam lbl_1_data_1D0[16];
extern "C" SoundVolumeCurve lbl_1_data_290;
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
    CameraSoundParam *param = lbl_1_data_1D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_1D0;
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
    SoundVolumeCurve *param = &lbl_1_data_290;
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
extern "C" void fn_1_F5D4(u16 mask, s32 id, const Vec *source)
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
namespace __fn_1_F9CC {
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
extern "C" CameraSoundParam lbl_1_data_1D0[16];
extern "C" SoundVolumeCurve lbl_1_data_290;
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
    CameraSoundParam *param = lbl_1_data_1D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_1D0;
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
    SoundVolumeCurve *param = &lbl_1_data_290;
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
extern "C" void fn_1_F9CC(u16 mask, s32 id, const Vec *source, u16 delay)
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


s16 fn_1_FDCC(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_E9D4(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}


void fn_1_1009C(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_E9D4(mask, pos));
}


s32 fn_1_1035C(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DF48(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_E164(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}


void fn_1_104FC(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_DF48(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_E164(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}


/* Pan and volume of a character voice at a position. */
#pragma cplusplus on
namespace std {
namespace __fn_1_10694 {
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
extern "C" CameraSoundParam lbl_1_data_1D0[16];
extern "C" SoundVolumeCurve lbl_1_data_290;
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
    CameraSoundParam *param = lbl_1_data_1D0;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_1D0;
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
    SoundVolumeCurve *param = &lbl_1_data_290;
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
extern "C" void fn_1_10694(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on
s32 fn_1_10AE0(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}
#pragma dont_inline off
/* Remembers each camera's fov, then blanks and kills the cameras of mask. */
void fn_1_10B18(u16 mask)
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
                lbl_1_data_2AC[i] = fov;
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
void fn_1_10C3C(u16 mask, f32 aspect)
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
                fov = lbl_1_data_2AC[i];
            }
            Hu3DCameraPerspectiveSet(bit, fov, near, far, aspect);
        }
        i++;
        bit <<= 1;
    }
}

/* Fits a 4:3 box: if the span a..b is too narrow for the height, widens it (returns the stored aspect). */
f32 fn_1_10D08(f32 y0, f32 y1, f32 *a, f32 *b)
{
    f32 h = y1 - y0;
    f32 w = *b - *a;

    if (480.0f * h > 640.0f * w) {
        w = (480.0f * h) / 640.0f - w;
        *a = *a - w / 2;
        *b = *b + w / 2;
        return lbl_1_data_2A8;
    }
    return fn_1_11908(h, w);
}


/* Moves the span a..b inside m..(total - m): pushes it back by the largest overshoot at either end. */
void fn_1_10E1C(f32 *a, f32 *b, f32 total, f32 m)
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


/* Sets viewport and scissor of the cameras in mask to the box x0..x1, y0..y1 (640x480 screen).
 * An empty or off-screen box hides the cameras instead. Flags data_4D0 / bss_68 select the margin fit
 * and the 4:3 aspect fit. */
void fn_1_10FB8(u16 mask, s32 x0, s32 x1, s32 y0, s32 y1)
{
    f32 wf;
    f32 hf;
    f32 aspect;
    f32 x0f;
    f32 x1f;
    f32 y0f;
    f32 y1f;

    if (x1 <= x0 || y1 <= y0 || x1 <= 0 || y1 <= 0 || x0 >= 640 || y0 >= 480) {
        fn_1_10B18(mask);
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
    aspect = lbl_1_data_2A8;
    if ((lbl_1_data_2A0 & mask) != 0) {
        fn_1_10E1C(&x0f, &x1f, 640.0f, 17.777779f);
        fn_1_10E1C(&y0f, &y1f, 480.0f, 40.0f);
    }
    if ((lbl_1_bss_458 & mask) != 0) {
        aspect = fn_1_10D08(x0f, x1f, &y0f, &y1f);
    }
    Hu3DCameraViewportSet(mask, x0f, y0f, x1f - x0f, y1f - y0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(mask, x0, y0, (u32)wf, (u32)hf);
    fn_1_10C3C(mask, aspect);
}
#pragma dont_inline on

void fn_1_1173C(s32 mode)
{
    fn_1_11A0C(2);
    switch (mode) {
    case 0:
        fn_1_1183C(1);
        fn_1_118F8(2.057143f);
        fn_1_118B4(1);
        fn_1_118D4(2);
        break;
    case 1:
        fn_1_1183C(1);
        fn_1_118F8(0.6333333f);
        fn_1_118B4(1);
        fn_1_118D4(2);
        break;
    case 2:
        fn_1_1183C(1);
        fn_1_118F8(1.0857143f);
        fn_1_118B4(1);
        fn_1_118D4(14);
        break;
    case 3:
        fn_1_1183C(0);
        fn_1_118F8(0.3f);
        fn_1_118B4(1);
        fn_1_118D4(14);
        break;
    }
}


void fn_1_1183C(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_data_2A0 = v;
}


void fn_1_11878(s32 on)
{
    s32 v;

    if (on != 0) {
        v = 0xFFFF;
    } else {
        v = 0;
    }
    lbl_1_bss_458 = v;
}


void fn_1_118B4(u16 mask)
{
    lbl_1_bss_458 |= mask;
}


void fn_1_118D4(u16 mask)
{
    lbl_1_bss_458 &= ~mask;
}


void fn_1_118F8(f32 v)
{
    lbl_1_data_2A8 = v;
}


f32 fn_1_11908(f32 h, f32 w)
{
    return (276480.0f * h) / (307200.0f * w);
}


/* Calls fn_1_10FB8 for every cell of the (nx+1) x (ny+1) grid cut by the xs / ys split lines. */
void fn_1_11930(s32 *xs, s32 *ys, s32 nx, s32 ny)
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

            fn_1_10FB8(mask, x0, x1, y0, y1);
            if (++n >= 16) {
                return;
            }
            mask <<= 1;
        }
    }
}


void fn_1_11A0C(s32 v)
{
    lbl_1_data_2A4 = v;
}


s32 fn_1_11A1C(void)
{
    return lbl_1_data_2A4;
}


void fn_1_11A2C(s32 x)
{
    ZEROV zero = { 0 };

    fn_1_11B7C(&x, &zero.v, 1, 0);
}


void fn_1_11A70(s32 y)
{
    ZEROV zero = { 0 };

    fn_1_11B7C(&zero.v, &y, 0, 1);
}


void fn_1_11AB4(s32 w, s32 h)
{
    fn_1_11B7C(&w, &h, 1, 1);
}


void fn_1_11AEC(s32 *xs, s32 nx)
{
    ZEROV zero = { 0 };

    fn_1_11B7C(xs, &zero.v, nx, 0);
}

/* ---- 2D split grid helpers (D6F8 wrapper) ---- */

void fn_1_11B34(s32 *ys, s32 ny)
{
    ZEROV zero = { 0 };

    fn_1_11B7C(&zero.v, ys, 0, ny);
}


#pragma dont_inline off
void fn_1_11B7C(s32 *xs, s32 *ys, s32 nx, s32 ny)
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

    half = lbl_1_data_2A4 / 2;
    rest = lbl_1_data_2A4 - half;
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

            fn_1_10FB8(bit, x0, x1, y0, y1);
            if (++cnt >= 16) {
                return;
            }
            bit <<= 1;
        }
    }
}
#pragma dont_inline on

void fn_1_11D48(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_460;

    if (m == 0) {
        u8 cmp[2];
        SPRCACHE *self;
        SPRCACHE *n;

        n = fn_1_1361C(0x10);

        if (n != 0) {
            self = n;
            lbl_1_bss_460 = self;
            base = self;
            fn_1_12AF4(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline off
SPRCACHE *fn_1_11DC8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_12688(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}

void fn_1_11E4C(void)
{
    SPRCACHE *t = lbl_1_bss_460;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_12688(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_460 = NULL;
        }
        fn_1_1371C(m);
    }
}


/* Returns the cached sprite for a data number, loading and locking it on first use. */
ANIMDATA *fn_1_11EE8(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_460;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_1257C(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_12454((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma dont_inline on


void fn_1_11FA8(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_460;

    if (m == 0) {
        u8 cmp[2];
        SPRCACHE *self;
        SPRCACHE *n;

        n = fn_1_1361C(0x10);

        if (n != 0) {
            self = n;
            lbl_1_bss_460 = self;
            base = self;
            fn_1_12AF4(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}
#pragma dont_inline off

void fn_1_12028(void)
{
    SPRCACHE *t = lbl_1_bss_460;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_12688(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_460 = NULL;
        }
        fn_1_1371C(m);
    }
}

typedef struct M748TNode_s M748TNODE;

typedef struct M783TPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} M748TPAIR;

struct M748TNode_s {
    /* 0x00 */ M748TNODE *left;
    /* 0x04 */ M748TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M748TPAIR pair;
};

typedef struct M783Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M748TNODE *root; /* doubles as the header node */
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M748TNODE *begin;
} M748TREE;

typedef struct M783TIter_s {
    M748TNODE *n;
} M748TIT;

void fn_1_120C4(s32 *ids, s32 count)
{
    s32 *end = ids + count;

    while (ids != end) {
        SPRITER e;
        SPRITER it;
        SPRITER cur;
        s32 k;
        SPRCACHE *m;
        SPRCACHE *m3;
        SPRCACHE *m2;
        SPRCACHE *em;
        SPRNODE **er2;
        SPRCACHE *a;
        SPRCACHE *b;
        SPRNODE **er;
        SPRPAIR *pp;

        k = *ids++;
        a = lbl_1_bss_460;
        b = a;
        m = b;
        m2 = m;
        fn_1_1257C(&it.n, m2, &k);
        cur = it;
        em = m;
        er = &em->root;
        er2 = er;
        e.n = (SPRNODE *)er2;
        if (cur.n != e.n) {
            pp = &cur.n->pair;

            (void)pp;
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            ANIMDATA **vp;
            ANIMDATA **vp2;

            m3 = m;
            vp = &fn_1_12454(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA * fn_1_121B4(s32 id)
{
    M748TIT end;
    M748TIT it;
    M748TIT cur;
    s32 k = id;
    ANIMDATA *anim;
    M748TREE *m;
    ANIMDATA *ret;
    M748TPAIR *pp;
    ANIMDATA **vp2;
    M748TREE *m3;
    M748TREE *m2;
    M748TREE *e;
    M748TNODE *en;

    {
        M748TREE *a = lbl_1_bss_460;
        M748TREE *b = a;

        m = b;
    }
    m2 = m;
    (struct M748TNode_s *)fn_1_1257C((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
    cur = it;
    e = m;
    {
        M748TNODE **er = &e->root;

        en = (M748TNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = (ANIMDATA *)pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_12454((SPRCACHE *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

#pragma cplusplus on
namespace std {
namespace __fn_1_12290 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_1257C(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_12454(__anim_map *self, const s32 &key);
extern "C" void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_1257C(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_12454(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_460;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_460;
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
extern "C" void fn_1_12290(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

SPRCACHE *fn_1_123D8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_12688(m, *q);
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}

/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_12454 {
extern "C" __int_map::node *fn_1_12B34(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_12454(__int_map *self, const s32 &key)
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
        return fn_1_12B34(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* lower_bound-style find: *out = the node with key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1257C {
extern "C" __iterator fn_1_1257C(__int_map *self, const s32 &key)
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
#pragma dont_inline on

/* Frees a subtree (post order). The caller checks for null. */
void fn_1_12688(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_12688(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_12688(m, (c)->right);      }      fn_1_132F8(fn_1_12AF0(m), &(c)->pair);      fn_1_132D0(fn_1_12AE8((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_12688(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_12688(m, (c)->right);      }      fn_1_132F8(fn_1_12AF0(m), &(c)->pair);      fn_1_132D0(fn_1_12AE8((SPRCACHE *)m), (c), 1);      }      fn_1_12AF0(m);      fn_1_12AE8((SPRCACHE *)m);      fn_1_1371C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_12688(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_12688(m, (c)->right);      }      fn_1_132F8(fn_1_12AF0(m), &(c)->pair);      fn_1_132D0(fn_1_12AE8((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_12688(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_12688(m, (c)->right);      }      fn_1_132F8(fn_1_12AF0(m), &(c)->pair);      fn_1_132D0(fn_1_12AE8((SPRCACHE *)m), (c), 1);      }      fn_1_12AF0(m);      fn_1_12AE8((SPRCACHE *)m);      fn_1_1371C(b);      }      fn_1_132CC(m);      fn_1_132C8(&m->root);      fn_1_1371C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_12688(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_12688(m, (c)->right);      }      fn_1_132F8(fn_1_12AF0(m), &(c)->pair);      fn_1_132D0(fn_1_12AE8((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_12688(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_12688(m, (c)->right);      }      fn_1_132F8(fn_1_12AF0(m), &(c)->pair);      fn_1_132D0(fn_1_12AE8((SPRCACHE *)m), (c), 1);      }      fn_1_12AF0(m);      fn_1_12AE8((SPRCACHE *)m);      fn_1_1371C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_12688(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_12688(m, (c)->right);      }      fn_1_132F8(fn_1_12AF0(m), &(c)->pair);      fn_1_132D0(fn_1_12AE8((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_12688(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_12688(m, (c)->right);      }      fn_1_132F8(fn_1_12AF0(m), &(c)->pair);      fn_1_132D0(fn_1_12AE8((SPRCACHE *)m), (c), 1);      }      fn_1_12AF0(m);      fn_1_12AE8((SPRCACHE *)m);      fn_1_1371C(b);      }      fn_1_132CC(m);      fn_1_132C8(&m->root);      fn_1_1371C(a);
    }
    (void)n;
    fn_1_1371C(n);
}


void *fn_1_12AE8(SPRCACHE *m)
{
    return &m->root;
}


void *fn_1_12AF0(void *a)
{
    return a;
}


void fn_1_12AF4(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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
namespace __fn_1_12B34 {
extern "C" char lbl_1_data_30B[];
extern "C" void fn_1_12C9C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_2F0[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_30B> __map_lbl_1_data_30B;
extern "C" __map_lbl_1_data_30B::node *fn_1_12B34(__map_lbl_1_data_30B *self, __map_lbl_1_data_30B::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_2F0);
    }
    __map_lbl_1_data_30B::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12C9C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on
#pragma dont_inline off


#pragma cplusplus on
namespace std {
namespace __fn_1_12C9C {
extern "C" void fn_1_131A4(__node_base *p, __node_base *&root);
extern "C" void fn_1_130DC(__node_base *p, __node_base *&root);
extern "C" void fn_1_12C9C(__node_base *p, __node_base *root)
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
                    fn_1_131A4(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_130DC(p->parent->parent, root);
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
                    fn_1_130DC(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_131A4(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

/* Right rotation: the left child moves up. */
void fn_1_130DC(SPRNODE *x, SPRNODE **root)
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


/* Left rotation: the right child moves up. */
void fn_1_131A4(SPRNODE *x, SPRNODE **root)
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
#pragma dont_inline off


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_1326C(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_460 = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on

void fn_1_132C8(void *a)
{
}


void fn_1_132CC(void *a)
{
}


/* operator delete(allocator, ptr). */
void fn_1_132D0(void *alloc, void *p, s32 n)
{
    fn_1_1371C(p);
}


void fn_1_132F8(void *alloc, void *p)
{
}


/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_132FC(s32 size)
{
    void *p;

    switch (lbl_1_rodata_920) {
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
/* Delegate (ptmf) tests. */
asm s32 fn_1_134D4(M748DELEGATE *m)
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

asm u8 fn_1_13504(M748DELEGATE *a, M748DELEGATE *b)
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

/* Member call thunks. */
asm void fn_1_13540(void)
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


asm void fn_1_13574(void)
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
    blt lbl_F0BC
    lwzx r12, r3, r12
    lwzx r12, r12, r11
lbl_F0BC:
    mtctr r12
    bctr
}


asm void fn_1_135D0(void)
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


/* Binds a ptmf to an object adjustment. */
M748DELEGATE *fn_1_135F8(s32 adj, M748DELEGATE *src, M748DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}


/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_1361C(u32 size)
{
    void *p;

    if (lbl_1_bss_468 == 0) {
        fn_1_13380();
    }
    p = fn_1_13A68(lbl_1_bss_468, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_328, lbl_1_data_334, 0x20);
    return p;
}


/* ---- operator new / delete on the free-list heap ---- */

void *fn_1_1369C(u32 size)
{
    void *p;

    if (lbl_1_bss_468 == 0) {
        fn_1_13380();
    }
    p = fn_1_13A68(lbl_1_bss_468, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_328, lbl_1_data_334, 0x20);
    return p;
}


void fn_1_1371C(void *ptr)
{
    lbl_1_bss_468 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_33C, lbl_1_data_334, 0x26);
    fn_1_138C8(lbl_1_bss_468, ptr);
}


void fn_1_13780(void *ptr)
{
    lbl_1_bss_468 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_33C, lbl_1_data_334, 0x26);
    fn_1_138C8(lbl_1_bss_468, ptr);
}


/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_137E4(OPHEAP *h, HEAPBLK *blk, s32 size)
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


OPHEAP *fn_1_13878(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_139F0(h, (u8 *)h + 0xC, size);
    return h;
}


/* Frees a block and merges it with free neighbours. */
void fn_1_138C8(OPHEAP *h, void *p)
{
    HEAPBLK *b0;
    HEAPBLK *blk;
    HEAPBLK *prev;
    HEAPBLK *next;

    if (p == 0) {
        return;
    }
    b0 = (HEAPBLK *)((u8 *)p - 0x20);
    blk = b0;
    blk->size = -blk->size;
    blk->nextFree = h->freeHead;
    h->freeHead = blk;
    prev = blk->prev;
    if (prev->size > 0 && prev > blk) {
        blk->size += prev->size;
        blk->prev = prev->prev;
        prev->prev->next = blk;
        fn_1_139AC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_139AC(h, blk);
    }
}


/* Unlinks a block from the free list. */
void fn_1_139AC(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}


void fn_1_139F0(OPHEAP *h, void *base0, s32 size)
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


void *fn_1_13A68(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_137E4(h, fn_1_13AD0(h, n), n);
}


/* First fit search of the free list. */
HEAPBLK *fn_1_13AD0(OPHEAP *h, s32 size)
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


/* ---- Camera look-at helpers (M748LOOK: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_13B28(M748LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_13F0C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline off
void fn_1_13BEC(M748LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_13F0C(look, &x, &y, &z);
    pitch = 0.017453292f * pitch;
    xx = z.x * z.x;
    zz = z.z * z.z;
    pitch = pitch - atan2(-z.y, sqrt(xx + zz));
    PSMTXRotAxisRad(m, &x, pitch);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}
#pragma dont_inline on

/* Rolls the up vector around the view direction. */
void fn_1_13E44(M748LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}


/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_13EB0(M748LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_13F0C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}


/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_13F0C(M748LOOK *look, Vec *x, Vec *y, Vec *z)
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


/* Camera to world matrix. */
void fn_1_13FB4(M748LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}


/* Moves the camera by v given in view space. */
void fn_1_14008(M748LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_14070(look, &d);
}


/* Translates position and target by d. */
void fn_1_14070(M748LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}


/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_140C4(void *p)
{
#define LK ((M748LOOK *)p)
    LK->up.x = lbl_1_rodata_9B8;
    LK->up.y = lbl_1_rodata_9BC;
    LK->up.z = lbl_1_rodata_9B8;
    LK->pos.x = lbl_1_rodata_9B8;
    LK->pos.y = lbl_1_rodata_9B8;
    LK->pos.z = lbl_1_rodata_9C0;
    LK->target.x = lbl_1_rodata_9B8;
    LK->target.y = lbl_1_rodata_9B8;
    LK->target.z = lbl_1_rodata_9B8;
#undef LK
}


/* Moves the camera to pos, dragging the target along. */
void fn_1_14158(M748LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}


/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_141C4(M748LOOK *look, Vec *a, Vec *b, f32 t)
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


void fn_1_1427C(M748CAMENT *e, u16 bit)
{
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}


void fn_1_142BC(M748CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}


void fn_1_142FC(M748LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}


/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_14334(M748LOOK *look, void *b, M748VEC *list)
{
    M748SOLVE s;
    M748SOLVE *sp = &s;
    M748VEC *va = &sp->a;
    M748VEC *va2 = va;
    M748VEC *vb;
    M748VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_14848(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_1371C(d);
    }
    fn_1_164BC(&s.a, 0);
    return res;
}


M748SOLVE *fn_1_14400(M748SOLVE *s, s16 del)
{
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1371C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_164BC(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(s);
        }
    }
    return s;
}
#pragma dont_inline off


/* Vector buffer owners: free the buffer, then the object itself. */
M748INTVEC *fn_1_144CC(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1371C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


M748INTVEC *fn_1_14560(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1371C(d);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on


/* Single target version of fn_1_14334. */
f32 fn_1_145EC(M748LOOK *look, void *b, void *target)
{
    M748SOLVE s;
    M748VEC list;
    M748VEC *lp = &list;
    M748VEC *lp2;
    M748SOLVE *sp;
    M748VEC *va;
    M748VEC *va2;
    M748VEC *vb;
    M748VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_15664(lp2, 1, (s32 *)&target);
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
    fn_1_14848(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_1371C(d);
    }
    fn_1_164BC(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_1371C(d2);
    }
    return ret;
}
#pragma dont_inline off


/* Vector buffer owners: free the buffer, then the object itself. */
M748INTVEC *fn_1_14728(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1371C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


M748INTVEC *fn_1_147BC(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1371C(d);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on


/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_14848(M748SOLVE *s, M748LOOK *look, void *b, M748VEC *arr)
{
    if (fn_1_148D8(s, look, arr) > 0) {
        fn_1_14AA0(s, b);
        fn_1_14C40(s);
        fn_1_14F18(s);
        fn_1_14FEC(s, b);
        fn_1_152FC(s, look);
    }
}


/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_148D8(M748SOLVE *s, M748LOOK *look, M748VEC *arr)
{
    f32 r;
    M748SPHERE **volatile ptmp;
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
    M748SPHERE *sp;
    M748SPHERE ***pd;
    M748SPHERE **pp;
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
    fn_1_16460(&s->a);
    s->b.count = 0;
    fn_1_1623C(&s->a, cnt);
    fn_1_15B14(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M748SPHERE ***)&arr->data;
        ptmp = (M748SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_A04) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_15C48(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_1575C((M748INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
#pragma dont_inline off


/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_14AA0 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_A08; /* one half */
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
extern "C" void fn_1_14AA0(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_A08);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma optimization_level 0
static void **M751_VecBegin(M748VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_14C40(M748SOLVE *s)
{
    volatile s32 cnt;
    volatile s32 cnt0;
    Vec *volatile pv;
    f32 *volatile qv;
    f32 *volatile qv2;
    Vec *p;
    s32 i;
    void **pd0;
    Vec *d0;
    void **pd1;
    Vec *d1;
    void **pd2;
    Vec *d2;
    void **pd3;
    Vec *d3;
    void **pd;
    void **pr;
    f32 dz;
    f32 ex;
    f32 ey;

    cnt0 = s->a.count;
    cnt = cnt0;
    pd0 = &s->a.data;
    d0 = *pd0;
    s->xmin = d0->x;
    pd1 = &s->a.data;
    d1 = *pd1;
    s->xmax = d1->x;
    pd2 = &s->a.data;
    d2 = *pd2;
    s->ymax = d2->y;
    pd3 = &s->a.data;
    d3 = *pd3;
    s->ymin = d3->y;
    for (i = 0; i < cnt; i++) {
        pd = &s->a.data;
        pv = (Vec *)*pd + i;
        p = pv;
        dz = p->z - s->zmin;
        if (dz < lbl_1_rodata_A04) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M748_Min2(s->xmin, p->x - ex);
        s->xmax = M748_Max2(s->xmax, p->x + ex);
        s->ymax = M748_Max2(s->ymax, p->y + ey);
        s->ymin = M748_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset


/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_14F18(M748SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M748_Max2(s->sx, s->sy);
}


/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_14FEC(M748SOLVE *s, void *b)
{
#define vp ((M748VPORT *)b)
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
        k = M748_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M748_Clamp01(vp->biasX);
        s->xmin = s->xmin - k * extra;
        s->xmax = s->xmax + (1.0 - k) * extra;
    }
    s->xmin = s->xmin - s->sx * (*ml / mx);
    s->xmax = s->xmax + s->sx * (*mr / mx);
    s->ymax = s->ymax + s->sy * (*mt / my);
    s->ymin = s->ymin - s->sy * (*mb / my);
#undef vp
}
#pragma dont_inline on

/* Final look: target at the box center and nearest depth, camera result units in front, back to world space. */
void fn_1_152FC(M748SOLVE *s, M748LOOK *look)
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


/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_153C4(M748VPORT *v)
{
    v->w = lbl_1_rodata_A18;
    v->h = lbl_1_rodata_A1C;
    v->mLeft = lbl_1_rodata_A20;
    v->mRight = lbl_1_rodata_A20;
    v->mTop = lbl_1_rodata_A24;
    v->mBottom = lbl_1_rodata_A24;
    v->fov = lbl_1_rodata_A28;
    v->biasX = lbl_1_rodata_A08;
    v->biasY = lbl_1_rodata_A08;
}


/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_15458(M748VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_A2C * v->fov, near, far, v->w / v->h);
}
#pragma dont_inline off


M748INTVEC *fn_1_15528(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1371C(d);
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off
void *fn_1_155AC(M748VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_164BC(v, 0);
        }
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}


void *fn_1_1560C(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_164BC(v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline on

/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15664 {
extern "C" char lbl_1_data_365[];
extern "C" char lbl_1_data_350[];
extern "C" void fn_1_15664(__vector<u32, lbl_1_data_365> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_350);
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
#pragma dont_inline on
#pragma dont_inline off


/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
void fn_1_1575C(M748INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M748INTVEC *volatile av;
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
        M748INTVEC *volatile vt = vec;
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
        M748INTVEC *volatile cv = vec;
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
        M748INTVEC *volatile ca = vec;
        M748INTVEC *volatile cb;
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
        M748INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = fn_1_1361C(cap * 4);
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
        fn_1_1371C(old);
    }
    vec->count = newCount;
    {
        M748INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}
#pragma dont_inline on


/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15B14 {
extern "C" char lbl_1_data_365[];
extern "C" char lbl_1_data_39C[];
extern "C" void fn_1_15B14(__vector<u32, lbl_1_data_365> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_39C);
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
#pragma dont_inline on


/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_15C48 {
extern "C" char lbl_1_data_365[];
extern "C" char lbl_1_data_37F[];
extern "C" void fn_1_15C48(__vector<__vec3, lbl_1_data_365> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_37F);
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
            __vector<__vec3, lbl_1_data_365> temporary(self->allocator_ref());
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
#pragma dont_inline reset


/* vector<Vec>::reserve(n). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1623C {
extern "C" char lbl_1_data_365[];
extern "C" char lbl_1_data_39C[];
extern "C" void fn_1_1623C(__vector<__vec3, lbl_1_data_365> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_39C);
        }
        __vector<__vec3, lbl_1_data_365> temporary(self->allocator_ref());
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
#pragma dont_inline reset
#pragma dont_inline off


/* vector<Vec>::clear (Vec has no destructor). */
#pragma cplusplus on
namespace std {
namespace __fn_1_16460 {
extern "C" void fn_1_16460(__vector<__vec3> *self)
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


/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_164BC {
extern "C" __vector<__vec3> *fn_1_164BC(__vector<__vec3> *self, s16 flags)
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


/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M748CAMMOTION *fn_1_16560(M748CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_1C07C(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_3C0;
    thisP->vtbl = lbl_1_data_3C0 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_16688(thisP, bit);
    fn_1_20408((M748MODELREC *)thisP, 0x40000002);
    return thisP;
}


M748CAMMOTION *fn_1_165F8(M748CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_3C0;
        thisP->vtbl = lbl_1_data_3C0 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1C158(thisP->base, 0);
        if (thisP != 0) {
            fn_1_203C0((M748MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


void fn_1_16688(M748CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_203C0((M748MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_2079C((M748MODELREC *)thisP, 0);
    fn_1_21564((M748MODELREC *)thisP, lbl_1_rodata_A38, 1);
}


void fn_1_16714(M748CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_167C4(thisP)) {
        s16 m = (s16)(s32)((M748MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}


void fn_1_16770(M748CAMMOTION *thisP)
{
    if ((u8)fn_1_167C4(thisP)) {
        s16 m = (s16)(s32)((M748MODELREC *)thisP)->model;

        Hu3DCameraMotionOff(m);
    }
}


s32 fn_1_167C4(M748CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}


/* Releases the model once the motion is done. */
void fn_1_16870(M748CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_2170C((M748MODELREC *)thisP)) {
        fn_1_203C0((M748MODELREC *)thisP, -1);
    }
}
#pragma dont_inline off


/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */

asm void fn_1_168D0(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16870
}


/* ---- Slice 0xBC40-0xEA10: viewport / camera / positional sound helpers (same code as m782DLL) ---- */

asm void fn_1_168D8(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_165F8
}
#pragma dont_inline on


M748MODELREC *fn_1_168E0(M748MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_203C0((M748MODELREC *)thisP, -1);
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline off


void fn_1_16938(void)
{
}


void fn_1_1693C(void *p, int arg)
{
}
#pragma dont_inline on

/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_16940(void *p)
{
#define P ((M748LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_140C4(p);
    return p;
#undef P
}
#pragma dont_inline off


void fn_1_169A4(void)
{
}
#pragma dont_inline on


/* Look copy. */
void fn_1_169A8(M748LOOK *dst, M748LOOK *src)
{
    M748LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}


/* Event hub singleton (bss_478). */
typedef struct M748Hub_s {
    /* 0x00 */ u8 map[0x10];
    /* 0x10 */ u8 queue[0x10];
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M748HUB;

/* Event hub ctor: event map, priority queue, registers itself in bss_478, clears frame and time. */
void *fn_1_16A08(M748HUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M748VEC vec;
    M748HUB *self = p;
    M748VEC *v1;
    M748VEC *v2;

    fn_1_18B24(self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1BA94((M748PQ *)p->queue, &t2, (M748PQ *)&vec);
    fn_1_1B010(&vec, 0);
    lbl_1_bss_478 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_AB0;
    return p;
}
#pragma dont_inline off
void *fn_1_16AC0(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1B010(p, 0);
            }
        }
        if (del > 0) {
            fn_1_1371C(p);
        }
    }
    return p;
}

void *fn_1_16B28(M748VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1B010(v, 0);
        }
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}


void *fn_1_16B88(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1B010(v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}

SPRCACHE *fn_1_16BE0(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_181F0((struct M748EvMap_s *)m, (struct M748EvNode_s *)(*q));
            }
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* World/event class dtor. */
u8 *fn_1_16C64(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_478 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1B010((M748VEC *)(p + 0x10), 0);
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

                    fn_1_181F0((struct M748EvMap_s *)p, (struct M748EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1371C(p);
        }
    }
    return p;
}


/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_16D30 {
extern "C" void fn_1_18B64(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_19204(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_19100(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_18FC4(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_19204(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_19100(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_18B64(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_18FC4(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1AC60(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_1802C(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_189D0(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_1802C(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_189D0(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_16D30(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1AC60(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_16EDC(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_18B64(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1371C(p);
        }
    }
    return p;
}


/* map<s32, set>::value_type dtor (two identical copies). */
EVPAIR *fn_1_16F70(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_18B64(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1371C(p);
        }
    }
    return p;
}


/* Remove a listener functor from every key's set. */
void fn_1_17004(EVMAP *m, M748FUNCTOR *f)
{
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;
    EVPAIR *pr;
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;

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

        fn_1_17F90(s, &f);
        fn_1_18138(&it);
    }
}


/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_17094(void *self)
{
    M748EVHUB *hub;

    lbl_1_bss_47C = self;
    hub = fn_1_1361C(sizeof(M748EVHUB));
    if (hub != 0) {
        M748EVHUB *h = hub;
        M748VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M748EVHUB *h3;
        M748EVHUB *h2;
        M748VEC *v;
        M748VEC *v2;

        h2 = h;
        fn_1_18B24((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1BA94((M748PQ *)&h->queue, &t2, (M748PQ *)&vec);
        fn_1_1B010(&vec, 0);
        lbl_1_bss_478 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_AB0;
        h3 = h;
        hub = h3;
    }
    return self;
}


/* Hub holder dtor. */
void *fn_1_17168(void *self, s16 del)
{
    if (self != 0) {
        M748EVHUB *tmp = lbl_1_bss_478;
        M748EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_478 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1B010(&hub->queue, 0);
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

                        fn_1_181F0((struct M748EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_1371C(hub);
        }
        if (self != 0) {
            lbl_1_bss_47C = NULL;
        }
        if (del > 0) {
            fn_1_1371C(self);
        }
    }
    return self;
}


/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_1726C(void)
{
    M748EVHUB *tmp = lbl_1_bss_478;
    M748EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M748VEC *q;

        t = fn_1_1ADF0((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M748QENT *e1 = (M748QENT *)*dp;
            M748QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1733C(hub, (M748EVMSG *)e);
            fn_1_1B97C(q);
        }
    }
}


#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1733C {
extern "C" void fn_1_18138(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17504(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_3E0[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_18138(cursor.position);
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
extern "C" __iterator fn_1_1802C(__channel_map *self, const s32 &key);
extern "C" void fn_1_1733C(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1802C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17504), packet));
            return;
        }
    }
    printf(lbl_1_data_3E0, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M748FunctorV {
public:
    virtual ~M748FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" s32 fn_1_17504(M748FUNCTOR *volatile f, void *volatile arg) // MATCH HACK
{
    ((M748FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off
#pragma dont_inline on


/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17544 {
extern "C" void fn_1_18138(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17504(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_3E0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1BA00(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_478;
extern "C" const f32 lbl_1_rodata_AB0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_18138(cursor.position);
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
extern "C" __iterator fn_1_1802C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1802C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17504), packet));
            return;
        }
    }
    printf(lbl_1_data_3E0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_478; }
extern "C" void fn_1_17544(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AB0) {
            fn_1_1BA00(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


void fn_1_177C0(void *p)
{
    *(void **)p = &lbl_1_data_428;
    *(void **)p = &lbl_1_data_418;
}


/* Listener base dtor: unregister from every key. */
typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M748VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;

void *fn_1_177DC(void *p, s16 del)
{
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;
#define self ((M748FUNCTOR *)p)
    if (self != 0) {
        self->vtbl = &lbl_1_data_418;
        tmp = lbl_1_bss_478;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M748FUNCTOR *fp;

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

                fn_1_17F90(s, &fp);
                fn_1_18138(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_428;
        }
        if (del > 0) {
            fn_1_1371C(self);
        }
    }
    return p;
#undef self
}


/* Register functor f for event key on the hub. */
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}
void fn_1_178C8(void *f, s32 key)
{
    M748EVHUB *hub;
    M748EVHUB *tmp = lbl_1_bss_478;

    hub = tmp;
    fn_1_16D30(&hub->map, key, (M748FUNCTOR *)f);
}


#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1791C {
extern "C" void fn_1_18138(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17504(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_3E0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1BA00(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_478;
extern "C" const f32 lbl_1_rodata_AB0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_18138(cursor.position);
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
extern "C" __iterator fn_1_1802C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1802C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17504), packet));
            return;
        }
    }
    printf(lbl_1_data_3E0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_478; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AB0) {
            fn_1_1BA00(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_1791C(s32 channel, u32 value, void *context, f32 delay)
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
#pragma dont_inline reset


#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_17BE0 {
extern "C" void fn_1_18138(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_17504(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_3E0[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1BA00(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_478;
extern "C" const f32 lbl_1_rodata_AB0;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_18138(cursor.position);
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
extern "C" __iterator fn_1_1802C(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1802C(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_17504), packet));
            return;
        }
    }
    printf(lbl_1_data_3E0, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_478; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_AB0) {
            fn_1_1BA00(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_17BE0(s32 channel, u32 value, f32 delay)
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
#pragma dont_inline reset
#pragma dont_inline off

SPRCACHE *fn_1_17E98(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_181F0((struct M748EvMap_s *)m, (struct M748EvNode_s *)(*q));
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_17F14(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_18B64((struct M748FnSet_s *)m, (struct M748FnNode_s *)(*q));
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}
#pragma dont_inline on


/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_17F90(FNSET *s, M748FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_19244(&tmp, s, key);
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

        fn_1_19D44(s, px);
    }
    return 1;
}
#pragma dont_inline off

/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1802C {
extern "C" __iterator fn_1_1802C(__int_map *self, const s32 &key)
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
#pragma dont_inline on
/* Tree iterator ++ (works for both node types). */
#pragma dont_inline off
void fn_1_18138(void *itp)
{
    if ((*(SPRNODE **)itp)->right != 0) {
        SPRNODE *x = (*(SPRNODE **)itp)->right;
        SPRNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *(SPRNODE **)itp = y;
    } else {
        u32 *pp;
        SPRNODE *a;
        SPRNODE *b;
        u32 *pq;
        SPRNODE *g;
        u32 *pe;
        SPRNODE *h;
        SPRNODE *e;
        SPRNODE *f;

        goto test;
    body:
        pp = &(*(SPRNODE **)itp)->parent;
        a = (SPRNODE *)(*pp & ~1);
        b = a;
        *(SPRNODE **)itp = b;
    test:
        pq = &(*(SPRNODE **)itp)->parent;
        g = (SPRNODE *)(*pq & ~1);
        h = g;
        if (*(SPRNODE **)itp != h->left) {
            goto body;
        }
        pe = &(*(SPRNODE **)itp)->parent;
        e = (SPRNODE *)(*pe & ~1);
        f = e;
        *(SPRNODE **)itp = f;
    }
}
#pragma dont_inline on


#pragma dont_inline off
#pragma optimization_level 0
#define EV_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        EV_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        EV_ERASE3(c2) \
    } \
    fn_1_189CC(m); \
    fn_1_16EDC(&(b)->pair, -1); \
    fn_1_189C4(m); \
    fn_1_1371C(b);
#define EV_ERASE_A(a, b1, c11, c12, b2, c21, c22) \
    if ((a)->left != 0) { \
        b1 = (a)->left; \
        EV_ERASE_B(b1, c11, c12) \
    } \
    if ((a)->right != 0) { \
        b2 = (a)->right; \
        EV_ERASE_B(b2, c21, c22) \
    } \
    fn_1_1AE18(m); \
    if (&(a)->pair != 0) { \
        fn_1_1ACB8(&(a)->pair.set, -1); \
    } \
    fn_1_1AE14(&m->root); \
    fn_1_1371C(a);
#define FN_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        FN_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        FN_ERASE3(c2) \
    } \
    fn_1_189C0(s); \
    fn_1_189B8(s); \
    fn_1_1371C(b);
#define FN_ERASE_A(a, b1, c11, c12, b2, c21, c22) \
    if ((a)->left != 0) { \
        b1 = (a)->left; \
        FN_ERASE_B(b1, c11, c12) \
    } \
    if ((a)->right != 0) { \
        b2 = (a)->right; \
        FN_ERASE_B(b2, c21, c22) \
    } \
    fn_1_1AE0C(s); \
    fn_1_1AE08(&s->root); \
    fn_1_1371C(a);
#pragma push
#pragma dont_inline on
#pragma optimization_level reset
void fn_1_181F0(EVMAP *m, EVNODE *n)
{
    EVNODE *a1;
    EVNODE *a2;
    FNNODE *root;
    FNNODE *sb1;
    FNNODE *sb2;
    EVNODE *b11;
    EVNODE *b12;
    EVNODE *b21;
    EVNODE *b22;
    EVNODE *c111;
    EVNODE *c112;
    EVNODE *c121;
    EVNODE *c122;
    EVNODE *c211;
    EVNODE *c212;
    EVNODE *c221;
    EVNODE *c222;
    FNNODE *sc11;
    FNNODE *sc12;
    FNNODE *sc21;
    FNNODE *sc22;
    EVMAP *mc;
    FNNODE **rp0;
    FNNODE **rp;
    FNNODE **rr0;
    FNNODE **rr;

    if (n->left != 0) {
        a1 = n->left;
        EV_ERASE_A(a1, b11, c111, c112, b12, c121, c122)
    }
    if (n->right != 0) {
        a2 = n->right;
        EV_ERASE_A(a2, b21, c211, c212, b22, c221, c222)
    }
    mc = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
#define s (&n->pair.set)
                rp0 = &s->root;
                rp = rp0;
                if (*rp != 0) {
                    rr0 = (FNNODE **)fn_1_1AE10(&s->root);
                    rr = rr0;
                    root = *rr;
                    FN_ERASE_A(root, sb1, sc11, sc12, sb2, sc21, sc22)
                    (void)root; /* MATCH HACK */
                    (void)root;
                    (void)sb1; /* MATCH HACK */
                    (void)sb1;
                    (void)sb2; /* MATCH HACK */
                    (void)sb2;
                }
#undef s
            }
        }
    }
    fn_1_1371C(n);
}
#pragma pop
#pragma optimization_level reset
#pragma dont_inline reset


void *fn_1_189B8(void *p)
{
    return (u8 *)p + 4;
}


void *fn_1_189C0(void *p)
{
    return p;
}


void *fn_1_189C4(void *p)
{
    return (u8 *)p + 4;
}


void *fn_1_189CC(void *p)
{
    return p;
}
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_189D0 {
extern "C" const bool lbl_1_data_43A;
extern "C" const bool lbl_1_data_43B;
extern "C" __int_map::node *fn_1_1932C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_189D0(__int_map *self, const __int_pair &value)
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
        p = fn_1_1932C(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_43A);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_43B);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

void fn_1_18B24(void *pv, u8 *a, u8 *b)
{
#define P ((EVMAP *)pv)
    P->size = 0;
    P->root = NULL;
    P->cmp = *a;
    {
        EVNODE *r = (EVNODE *)&P->root;
        EVNODE **bp = &P->begin;

        *bp = r;
    }
#undef P
}


void fn_1_18B64(FNSET *s, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18B64(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_18B64(s, (c)->right);      }      fn_1_1AE44(fn_1_189C0(s), &(c)->key);      fn_1_1AE1C(fn_1_189B8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18B64(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_18B64(s, (c)->right);      }      fn_1_1AE44(fn_1_189C0(s), &(c)->key);      fn_1_1AE1C(fn_1_189B8((void *)((FNSET *)s)), (c), 1);      }      fn_1_189C0(s);      fn_1_189B8((void *)((FNSET *)s));      fn_1_1371C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18B64(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_18B64(s, (c)->right);      }      fn_1_1AE44(fn_1_189C0(s), &(c)->key);      fn_1_1AE1C(fn_1_189B8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18B64(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_18B64(s, (c)->right);      }      fn_1_1AE44(fn_1_189C0(s), &(c)->key);      fn_1_1AE1C(fn_1_189B8((void *)((FNSET *)s)), (c), 1);      }      fn_1_189C0(s);      fn_1_189B8((void *)((FNSET *)s));      fn_1_1371C(b);      }      fn_1_1AE0C(s);      fn_1_1AE08(&s->root);      fn_1_1371C(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18B64(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_18B64(s, (c)->right);      }      fn_1_1AE44(fn_1_189C0(s), &(c)->key);      fn_1_1AE1C(fn_1_189B8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18B64(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_18B64(s, (c)->right);      }      fn_1_1AE44(fn_1_189C0(s), &(c)->key);      fn_1_1AE1C(fn_1_189B8((void *)((FNSET *)s)), (c), 1);      }      fn_1_189C0(s);      fn_1_189B8((void *)((FNSET *)s));      fn_1_1371C(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_18B64(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_18B64(s, (c)->right);      }      fn_1_1AE44(fn_1_189C0(s), &(c)->key);      fn_1_1AE1C(fn_1_189B8((void *)((FNSET *)s)), (c), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_18B64(s, (c)->left);      }      if ((c)->right != 0) {          fn_1_18B64(s, (c)->right);      }      fn_1_1AE44(fn_1_189C0(s), &(c)->key);      fn_1_1AE1C(fn_1_189B8((void *)((FNSET *)s)), (c), 1);      }      fn_1_189C0(s);      fn_1_189B8((void *)((FNSET *)s));      fn_1_1371C(b);      }      fn_1_1AE0C(s);      fn_1_1AE08(&s->root);      fn_1_1371C(a);
    }
    (void)n;
    fn_1_1371C(n);
}
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_18FC4 {
extern "C" const bool lbl_1_data_438;
extern "C" const bool lbl_1_data_439;
extern "C" __ptr_set::node *fn_1_1946C(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_18FC4(__ptr_set *self, const u32 &value)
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
        p = fn_1_1946C(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_438);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_439);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19100 {
extern "C" __ptr_set::node *fn_1_195B8(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_19100(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_195B8(self, other.root());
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
#pragma dont_inline reset


void fn_1_19204(FNSET *s, u8 *a, u8 *b)
{
    s->size = 0;
    s->root = NULL;
    *(u8 *)&s->begin = *a;
    {
        FNNODE *r = (FNNODE *)&s->root;
        FNNODE **bp = &s->begin;

        *bp = r;
    }
}
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19244 {
extern "C" __iterator fn_1_19244(__ptr_set *self, const u32 &key)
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
#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1932C {
extern "C" char lbl_1_data_451[];
extern "C" void fn_1_12C9C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_46B[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1AE9C(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_451> __map_lbl_1_data_451;
extern "C" __map_lbl_1_data_451::node *fn_1_1932C(__map_lbl_1_data_451 *self, __map_lbl_1_data_451::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_46B);
    }
    __map_lbl_1_data_451::node *added = self->node_alloc().allocate(1);
    fn_1_1AE9C(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12C9C(added, self->root());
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


#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1946C {
extern "C" char lbl_1_data_451[];
extern "C" void fn_1_12C9C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_46B[];
typedef __tree<u32, less<u32>, lbl_1_data_451> __set_lbl_1_data_451;
extern "C" __set_lbl_1_data_451::node *fn_1_1946C(__set_lbl_1_data_451 *self, __set_lbl_1_data_451::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_46B);
    }
    __set_lbl_1_data_451::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12C9C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on


FNNODE *fn_1_195B8(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M748FUNCTOR **volatile vb0;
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
    M748FUNCTOR **volatile v80;
    M748FUNCTOR **volatile v7c;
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
    M748FUNCTOR **volatile v50;
    M748FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M748FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M748FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M748FUNCTOR **volatile v10;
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
    vbc = fn_1_1361C(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_451);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_1361C(0x10);
        if (v9c == 0) {
            fn_1_1C040(lbl_1_data_451);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1AFAC(fn_1_189B8(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_195B8(dst, ls1->left);
                fn_1_19D30(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_195B8(dst, ls1->right);
                fn_1_19D30(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1AF78(fn_1_189C0(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_19CD4(c3a, fn_1_19D00(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1AFAC(fn_1_189B8(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_195B8(dst, ls2->left);
                fn_1_19D30(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_195B8(dst, ls2->right);
                fn_1_19D30(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1AF78(fn_1_189C0(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_19CD4(c3b, fn_1_19D00(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_189C0(dst);
        if ((v80 = fn_1_1C038(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M748FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_19D00(s2a);
        v2c = v78 = p2a;
        fn_1_19CA8(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_1361C(0x10);
        if (v6c == 0) {
            fn_1_1C040(lbl_1_data_451);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1AFAC(fn_1_189B8(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_195B8(dst, ls3->left);
                fn_1_19D30(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_195B8(dst, ls3->right);
                fn_1_19D30(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1AF78(fn_1_189C0(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_19CD4(c3c, fn_1_19D00(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1AFAC(fn_1_189B8(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_195B8(dst, ls4->left);
                fn_1_19D30(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_195B8(dst, ls4->right);
                fn_1_19D30(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1AF78(fn_1_189C0(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_19CD4(c3d, fn_1_19D00(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_189C0(dst);
        if ((v50 = fn_1_1C038(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M748FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_19D00(s2b);
        v14 = v48 = p2b;
        fn_1_19CA8(&v48->parent, v0a != 0);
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


void fn_1_19CA8(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}


void fn_1_19CD4(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}


u8 fn_1_19D00(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}


void fn_1_19D30(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}


#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19D44 {
extern "C" void fn_1_19E80(__node_base *removed, __node_base *root);
extern "C" void fn_1_19D44(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_19E80(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on


#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19E80 {
extern "C" void fn_1_19E80(__node_base *removed, __node_base *root)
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
#pragma dont_inline reset


EVPAIR *fn_1_1AC60(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_19100(dst, set);
    return self;
}
#pragma dont_inline off
void *fn_1_1ACB8(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_18B64(S, *q);
            }
        }
        if (del > 0) {
            fn_1_1371C(S);
        }
    }
    return S;
#undef S
}
#pragma dont_inline off


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_1AD3C(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_47C = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on

/* Functor base dtor: restores the base vtable. */
void *fn_1_1AD98(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_428;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


f32 fn_1_1ADF0(f32 x)
{
    return lbl_1_rodata_AD8 * x;
}


void fn_1_1AE08(void *p)
{
}


void fn_1_1AE0C(void *p)
{
}


void *fn_1_1AE10(void *p)
{
    return p;
}


void fn_1_1AE14(void *p)
{
}


void fn_1_1AE18(void *p)
{
}


void fn_1_1AE1C(void *alloc, void *p, s32 n)
{
    fn_1_1371C(p);
}


void fn_1_1AE44(void *alloc, void *p)
{
}


void fn_1_1AE48(void *alloc, void *p, s32 n)
{
    fn_1_1371C(p);
}


void fn_1_1AE70(void *alloc, void *elem)
{
    fn_1_16EDC(elem, -1);
}


void fn_1_1AE9C(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1AEF0(p, srcv);
    }
}


EVPAIR *fn_1_1AEF0(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1AF3C(&dst->set, &src->set);
    return dst;
}


FNSET *fn_1_1AF3C(FNSET *dst, FNSET *src)
{
    fn_1_19100(dst, src);
    return dst;
}


void fn_1_1AF78(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}


void *fn_1_1AFAC(void *alloc, u32 n, void *hint)
{
    void *p = fn_1_1361C(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_451);
        fn_800F6464();
    }
    return p;
}


/* vector<M748QENT> dtor shape: clear, free the buffer, free the object. */
M748VEC *fn_1_1B010(M748VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1B09C(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1371C(d);
        }
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline off


#pragma cplusplus on
namespace std {
namespace __fn_1_1B09C {
extern "C" void fn_1_1B09C(__vector<__words<4> > *self)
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
#pragma dont_inline on


/* vector<M748QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B0F8 {
extern "C" char lbl_1_data_43C[];
extern "C" char lbl_1_data_451[];
extern "C" void fn_1_1B0F8(__vector<EventEntry, lbl_1_data_451> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_43C);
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


/* vector<M748QENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B278 {
extern "C" char lbl_1_data_451[];
extern "C" char lbl_1_data_486[];
extern "C" void fn_1_1B278(__vector<EventEntry, lbl_1_data_451> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_486);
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
            __vector<EventEntry, lbl_1_data_451> temporary(self->allocator_ref());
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


/* pop: pop_heap then drop the last element. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B97C {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1BCA0(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1B97C(__queue *self)
{
    fn_1_1BCA0(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* push: append at the end, then push_heap. */
void fn_1_1BA00(M748VEC *qv, M748QENT *ent)
{
#define Q ((M748PQ *)qv)
    M748QENT **pd = &Q->data;
    M748QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M748QENT **pd2;
    M748QENT *last;
    M748QENT **pd3;
    M748QENT *first;

    fn_1_1B278(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_1BB78(first, last, pc);
#undef Q
}


/* priority_queue ctor from a vector: copy the elements, then make_heap. */
M748PQ *fn_1_1BA94(M748PQ *v, u8 *volatile cmp, M748PQ *src) /* MATCH HACK */
{
    M748QENT **pd1;
    M748QENT **pd2;
    M748QENT **pd3;
    M748QENT **pd4;
    M748PQ *self = v;
    M748PQ *self2 = self;
    M748PQ *srcv = src;
    M748PQ *volatile src2 = srcv;
    u8 *pc1;
    M748QENT *last;
    M748QENT *first;
    u8 *pc2;
    M748QENT *mlast;
    M748QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1;
    pc1 = &c1;
    pd1 = &src->data;
    last = *pd1 + src->count;
    pd2 = &src->data;
    first = *pd2;
    fn_1_1B0F8((M748VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1BDC4(mfirst, mlast, pc2);
    return v;
}
#pragma dont_inline off


/* push_heap. */
void fn_1_1BB78(M748QENT *first, M748QENT *last, u8 *cmp)
{
    s32 parent;
    s32 n = last - first;
    M748QENT *pp;
    M748QENT *cp;

    if (n >= 2) {
        parent = (--n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M748QENT tmp;

            QENT_TMP(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent--;
                parent /= 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}


/* pop_heap. */
void fn_1_1BCA0(M748QENT *first, M748QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M748QENT t2;
    M748QENT t1;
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
            fn_1_1BF4C(first, n, 0, &t2, pc);
        }
    }
}


/* make_heap. */
static inline void M737HeapAdjust(M748QENT *first, s32 len, s32 hole, M748QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1BF4C(first, len, hole, val, pc);
}
void fn_1_1BDC4(M748QENT *first, M748QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M748QENT *pp;
    M748QENT *cr;
    M748QENT *cl;
    s32 ci;
    s32 child;
    M748QENT *cp;

    if (n >= 2) {
        parent = (n - 2) / 2;
        pp = first + parent;
        ci = (parent + 1) * 2;
        cr = first + ci;
        cl = cr - 1;
        child = ci;
        cp = cr;
        if (ci == n || QEntGt(cr, cl)) {
            child--;
            cp = cl;
        }
        for (;;) {
            if (QEntGt(pp, cp)) {
                M748QENT tmp;

                (tmp).msg = (pp)->msg;     (tmp).time = (pp)->time;
                (pp)->msg.key = (cp)->msg.key;      (pp)->msg.b = (cp)->msg.b;      (pp)->msg.c = (cp)->msg.c;      (pp)->time = (cp)->time;
                M737HeapAdjust(first, n, child, &tmp, *cmp);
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
            if (QEntGt(cr, cl)) {
                child--;
                cp = cl;
            }
        }
    }
}


/* adjust_heap (sift down), the comparator is unused. */
void fn_1_1BF4C(M748QENT *first, s32 len, s32 hole, M748QENT *val, u8 *cmp)
{
    M748QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M748QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt(val, cp)) {
            QENT_COPY(dst, cp)
            dst = cp;
            child++;
            child *= 2;
        } else {
            break;
        }
    }
    QENT_COPY(dst, val)
}
#pragma dont_inline on


void *fn_1_1C038(s32 size, void *p)
{
    return p;
}


/* Print the message and abort (allocation failure). */
void fn_1_1C040(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}


/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
void *fn_1_1C07C(void *obj, s32 type)
{
    M748OBJ *base = ((M748OBJ *)obj);
    M748REG *tmp;
    M748REG *reg;

    fn_1_1E610((LNODE *)base);
    ((M748OBJ *)obj)->vtbl = (void **)lbl_1_data_4A8;
    ((M748OBJ *)obj)->type = type;
    tmp = lbl_1_bss_40;
    reg = tmp;
    fn_1_1C500(reg, ((M748OBJ *)obj));
    return ((M748OBJ *)obj);
}
#pragma dont_inline off


void *fn_1_1C100(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline on


/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_1C158(void *obj, s16 del)
{
    if (obj != 0) {
        ((M748OBJ *)obj)->vtbl = (void **)lbl_1_data_4A8;
        if (obj != 0) {
            fn_1_1E61C((LNODE *)obj, 0);
        }
        if (del > 0) {
            fn_1_1371C(obj);
        }
    }
    return obj;
}


/* Registry ctor: becomes the singleton, builds the three maps. */
void *fn_1_1C1C4(M748REG *thisP)
{
    M748REG *self;
    void *pre;
    void *post;
    u8 types[2];
    u8 preCmp[2];
    u8 postCmp[2];

    lbl_1_bss_40 = thisP;
    self = thisP;
    fn_1_1D9B8(&self->types, &types[0], &types[1]);
    pre = &thisP->pre;
    fn_1_1DFB8(pre, &preCmp[0], &preCmp[1]);
    post = &thisP->post;
    fn_1_1DFB8(post, &postCmp[0], &postCmp[1]);
    return thisP;
}
#pragma dont_inline off

SPRCACHE *fn_1_1C250(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1D9F8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}
#pragma dont_inline on

/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C2D4 {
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
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_18138(const __node_base *&position);
extern "C" void fn_1_1E61C(Node *self, s16 mode);
extern "C" void fn_1_1D9F8(__hook_map *self, void *node);
extern "C" void fn_1_1D3F8(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_1C2D4(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_18138(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_1E61C(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_1D9F8(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_1D9F8(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_1D3F8(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_40 = 0;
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


/* Add an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_1C500(M748REG *reg, M748OBJ *obj)
{
    REGINS ins;
    REGPAIR pair;
    REGITER it;
    REGITER found;
    s32 key;
    REGNODE *volatile end;
    volatile s32 tmpk;
    LNODE *volatile hv;
    REGINS *pi;
    LNODE *head;
    LNODE *h2;
    REGPAIR *pp;
    LNODE *lst;
    s32 kt2;
    LNODE *h3;
    REGNODE *e2;
    s32 kt;
    REGNODE **e1;

    kt = obj->type;
    key = kt;
    fn_1_1CF74(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = fn_1_1361C(8);
        if (head != 0) {
            h2 = head;
            fn_1_1E610(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1D864(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_1E6D4((LNODE *)obj, lst);
}


/* for_each callback: runs the object update (vtable +0xC). */
#pragma cplusplus on
class M748ObjV {
public:
    void *link[2];
    virtual ~M748ObjV() = 0;
    virtual void update() = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_1C5E8(void *volatile obj) // MATCH HACK
{
    ((M748ObjV *)obj)->update();
}
#pragma cplusplus off
#pragma dont_inline on


/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C61C {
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
extern "C" __iterator fn_1_1D2EC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1D080(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_1D2EC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1D080(this, key).second; }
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
extern "C" s32 fn_1_1CBD4(s32 category);
extern "C" void fn_1_1C5E8(GameObject *object);
extern "C" void fn_1_1E460(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_1C61C(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_1CBD4(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_1E460(entry.second, fn_1_1C5E8);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset


/* Per-frame engine tick: runs fn_1_1C61C for every type. */
#pragma cplusplus on
void fn_1_1C788(void)
{
    M748BOUND b3;
    M748BOUND b2;
    M748BOUND b;
    M748DELEGATE m3;
    M748DELEGATE m1;
    M748DELEGATE m2;
    REGNODE *volatile it;
    REGNODE *volatile it0;
    REGNODE *volatile end;
    REGNODE *volatile end0;
    M748REG *volatile t1;
    M748REG *volatile t2;
    M748DELEGATE *volatile pm3;
    M748BOUND *volatile pb0;
    M748BOUND *volatile pb1;
    REGNODE *volatile e0;
    REGNODE *volatile *volatile pe1;
    REGNODE *volatile *volatile pi1;
    REGPAIR *volatile pp0;
    M748REG *reg;
    M748BOUND *pb;
    M748BOUND *pb2;
    REGNODE *volatile *pe;
    REGNODE *volatile *pe2;
    REGNODE **pbeg;
    REGNODE *volatile *pi;
    REGNODE *volatile *pi2;
    M748REG *ra;
    M748REG *rb;
    REGPAIR *pp;
    M748REG *rc;
    void *o;
    REGNODE *e1;
    REGNODE *b0;

    t1 = (M748REG *)lbl_1_bss_40;
    t2 = t1;
    reg = t2;
    m1 = lbl_1_data_4B8;
    m2 = m1;
    m3 = m2;
    pm3 = &m3;
    rc = reg;
    *(M748DELEGATE *)&b.mfn = m3;
    pb0 = &b;
    pb = pb0;
    b.obj = rc;
    pb1 = &b;
    pb2 = &b;
    b2 = *pb2;
    ra = reg;
    e0 = (REGNODE *)&ra->types.root;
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
        pp0 = &it->pair;
        pp = pp0;
        o = b2.obj;
        (((M748Cls *)o)->*(*(M748PMFARG *)&b2.mfn))(pp);
        fn_1_18138((REGNODE **)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset


/* Set (fn != 0) or clear the pre hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C938 {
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
extern "C" __iterator fn_1_1D2EC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1D080(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1D1A8(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1DE64(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1DE64(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1D2EC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1D080(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1C938(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1D1A8(&manager->preUpdate, category);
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
namespace __fn_1_1CA40 {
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
extern "C" __iterator fn_1_1D2EC(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_1D080(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_1D1A8(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1DE64(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_1DE64(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_1D2EC(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_1D080(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1CA40(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_1D1A8(&manager->postUpdate, category);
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
LNODE *fn_1_1CB48(s32 key)
{
    REGNODE *volatile it;
    REGNODE *found;
    M748REG *reg;
    REGPAIR *pp;
    REGNODE *e2;
    M748REG *tmp;
    M748REG *tmp2;
    REGNODE *e1;
    REGNODE *volatile end;

    tmp = lbl_1_bss_40;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1CF74(&found, &reg->types, &key);
    it = found;
    e1 = (REGNODE *)&reg->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        return NULL;
    }
    pp = &it->pair;
    return (LNODE *)pp->val;
}


/* Number of live objects of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CBD4 {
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
extern "C" __iterator fn_1_1CF74(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_1CF74(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_40;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_40;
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
extern "C" s32 fn_1_1CBD4(s32 category)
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
void fn_1_1CCC8(s32 key, M748INTVEC *out)
{
    struct { LNODE *n; } cur;
    REGNODE *volatile end;
    REGNODE *found;
    REGNODE *volatile it;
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
    M748REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M748REG *reg;
    M748REG *r23;
    REGNODE *e2;
    M748REG *tmp;
    M748REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_40;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1CF74(&found, &reg->types, &keyc);
    it = found;
    r23 = tmp3;
    e1 = (REGNODE *)&r23->types.root;
    e2 = e1;
    end = e2;
    if (it == end) {
        head = NULL;
    } else {
        pp = &it->pair;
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
            fn_1_1575C(out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}
#pragma dont_inline off

SPRCACHE *fn_1_1CDF8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1D9F8(m, *q);
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1CE74(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1D3F8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1CEF8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1D3F8(m, *q);
        }
        if (del > 0) {
            fn_1_1371C(m);
        }
    }
    return m;
}

/* Map lookup: *out = the node with the key, or end() (&m->root). Same as the sprite cache find. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CF74 {
extern "C" __iterator fn_1_1CF74(__int_map *self, const s32 &key)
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


/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D080 {
extern "C" __int_map::node *fn_1_1E160(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_1D080(__int_map *self, const s32 &key)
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
        return fn_1_1E160(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* map::erase(key): returns 1 if the key was present. */

u8 fn_1_1D1A8(REGMAP *m, s32 *key)
{
    REGITER res2;
    REGITER res;
    REGITER endit;
    REGITER it;
    REGNODE *cur;
    REGNODE *best;
    s32 *ka;
    s32 *kb;
    REGNODE **rp;
    REGNODE *best2;
    REGNODE *e4;
    REGNODE *e2;
    REGNODE **ra;
    REGNODE **ba;
    u8 *cp;
    REGNODE **ea;
    u8 *cp2;
    u8 *volatile c;
    u8 *volatile c2;
    REGNODE *volatile e;
    REGNODE *volatile e3;
    REGITER *volatile pit;

    ra = &m->root;
    rp = ra;
    cur = *rp;
    ba = &m->root;
    best = (REGNODE *)ba;
    while (cur != 0) {
        ka = &cur->pair.key;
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
    if (best == (REGNODE *)ea || (kb = &best->pair.key, cp2 = &m->cmp, c2 = cp2, (u8)(*key < *kb) != 0)) {
        e = (REGNODE *)&m->root;
        e2 = e;
        res.n = e2;
    } else {
        best2 = best;
        res.n = best2;
    }
    res2 = res;
    e3 = (REGNODE *)&m->root;
    e4 = e3;
    endit.n = e4;
    if (res2.n == endit.n) {
        return 0;
    }
    it = res2;
    pit = &it;
    fn_1_1E2C8(m, &pit->n);
    return 1;
}


#pragma cplusplus on
namespace std {
namespace __fn_1_1D2EC {
extern "C" __iterator fn_1_1D2EC(__int_map *self, const s32 &key)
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
#pragma dont_inline on


/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1D3F8(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D3F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D3F8(m, (c)->right);      }      fn_1_1E5E0(fn_1_1D860(m), &(c)->pair);      fn_1_1E5B8(fn_1_1D858((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D3F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D3F8(m, (c)->right);      }      fn_1_1E5E0(fn_1_1D860(m), &(c)->pair);      fn_1_1E5B8(fn_1_1D858((SPRCACHE *)m), (c), 1);      }      fn_1_1D860(m);      fn_1_1D858((SPRCACHE *)m);      fn_1_1371C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D3F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D3F8(m, (c)->right);      }      fn_1_1E5E0(fn_1_1D860(m), &(c)->pair);      fn_1_1E5B8(fn_1_1D858((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D3F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D3F8(m, (c)->right);      }      fn_1_1E5E0(fn_1_1D860(m), &(c)->pair);      fn_1_1E5B8(fn_1_1D858((SPRCACHE *)m), (c), 1);      }      fn_1_1D860(m);      fn_1_1D858((SPRCACHE *)m);      fn_1_1371C(b);      }      fn_1_1E5AC(m);      fn_1_1E5A8(&m->root);      fn_1_1371C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D3F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D3F8(m, (c)->right);      }      fn_1_1E5E0(fn_1_1D860(m), &(c)->pair);      fn_1_1E5B8(fn_1_1D858((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D3F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D3F8(m, (c)->right);      }      fn_1_1E5E0(fn_1_1D860(m), &(c)->pair);      fn_1_1E5B8(fn_1_1D858((SPRCACHE *)m), (c), 1);      }      fn_1_1D860(m);      fn_1_1D858((SPRCACHE *)m);      fn_1_1371C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D3F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D3F8(m, (c)->right);      }      fn_1_1E5E0(fn_1_1D860(m), &(c)->pair);      fn_1_1E5B8(fn_1_1D858((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D3F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D3F8(m, (c)->right);      }      fn_1_1E5E0(fn_1_1D860(m), &(c)->pair);      fn_1_1E5B8(fn_1_1D858((SPRCACHE *)m), (c), 1);      }      fn_1_1D860(m);      fn_1_1D858((SPRCACHE *)m);      fn_1_1371C(b);      }      fn_1_1E5AC(m);      fn_1_1E5A8(&m->root);      fn_1_1371C(a);
    }
    (void)n;
    fn_1_1371C(n);
}


void *fn_1_1D858(SPRCACHE *m)
{
    return &m->root;
}


void *fn_1_1D860(void *a)
{
    return a;
}
#pragma dont_inline off


#pragma cplusplus on
namespace std {
namespace __fn_1_1D864 {
extern "C" const bool lbl_1_data_4C6;
extern "C" const bool lbl_1_data_4C7;
extern "C" __int_map::node *fn_1_1DFF8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1D864(__int_map *self, const __int_pair &value)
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
        p = fn_1_1DFF8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_4C6);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_4C7);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


void fn_1_1D9B8(REGMAP *m, u8 *cmp, u8 *cmp2)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        REGNODE *r = (REGNODE *)&m->root;
        REGNODE **bp = &m->begin;

        *bp = r;
    }
}
#pragma dont_inline on


/* Frees a subtree (post order). The caller checks for null. */
void fn_1_1D9F8(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D9F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D9F8(m, (c)->right);      }      fn_1_1E60C(fn_1_1DE60(m), &(c)->pair);      fn_1_1E5E4(fn_1_1DE58((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D9F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D9F8(m, (c)->right);      }      fn_1_1E60C(fn_1_1DE60(m), &(c)->pair);      fn_1_1E5E4(fn_1_1DE58((SPRCACHE *)m), (c), 1);      }      fn_1_1DE60(m);      fn_1_1DE58((SPRCACHE *)m);      fn_1_1371C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D9F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D9F8(m, (c)->right);      }      fn_1_1E60C(fn_1_1DE60(m), &(c)->pair);      fn_1_1E5E4(fn_1_1DE58((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D9F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D9F8(m, (c)->right);      }      fn_1_1E60C(fn_1_1DE60(m), &(c)->pair);      fn_1_1E5E4(fn_1_1DE58((SPRCACHE *)m), (c), 1);      }      fn_1_1DE60(m);      fn_1_1DE58((SPRCACHE *)m);      fn_1_1371C(b);      }      fn_1_1E5B4(m);      fn_1_1E5B0(&m->root);      fn_1_1371C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D9F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D9F8(m, (c)->right);      }      fn_1_1E60C(fn_1_1DE60(m), &(c)->pair);      fn_1_1E5E4(fn_1_1DE58((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D9F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D9F8(m, (c)->right);      }      fn_1_1E60C(fn_1_1DE60(m), &(c)->pair);      fn_1_1E5E4(fn_1_1DE58((SPRCACHE *)m), (c), 1);      }      fn_1_1DE60(m);      fn_1_1DE58((SPRCACHE *)m);      fn_1_1371C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D9F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D9F8(m, (c)->right);      }      fn_1_1E60C(fn_1_1DE60(m), &(c)->pair);      fn_1_1E5E4(fn_1_1DE58((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D9F8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D9F8(m, (c)->right);      }      fn_1_1E60C(fn_1_1DE60(m), &(c)->pair);      fn_1_1E5E4(fn_1_1DE58((SPRCACHE *)m), (c), 1);      }      fn_1_1DE60(m);      fn_1_1DE58((SPRCACHE *)m);      fn_1_1371C(b);      }      fn_1_1E5B4(m);      fn_1_1E5B0(&m->root);      fn_1_1371C(a);
    }
    (void)n;
    fn_1_1371C(n);
}


void *fn_1_1DE58(SPRCACHE *m)
{
    return &m->root;
}


void *fn_1_1DE60(void *a)
{
    return a;
}
#pragma dont_inline off


#pragma cplusplus on
namespace std {
namespace __fn_1_1DE64 {
extern "C" const bool lbl_1_data_4C4;
extern "C" const bool lbl_1_data_4C5;
extern "C" __int_map::node *fn_1_1E160(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1DE64(__int_map *self, const __int_pair &value)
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
        p = fn_1_1E160(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_4C4);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_4C5);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline off

void fn_1_1DFB8(REGMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        REGNODE *r = (REGNODE *)&m->root;
        REGNODE **bp = &m->begin;

        *bp = r;
    }
}


/* Allocates a node under `parent`, links it and rebalances (same as fn_1_12B34). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1DFF8 {
extern "C" char lbl_1_data_4E5[];
extern "C" void fn_1_12C9C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_4FF[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_4E5> __map_lbl_1_data_4E5;
extern "C" __map_lbl_1_data_4E5::node *fn_1_1DFF8(__map_lbl_1_data_4E5 *self, __map_lbl_1_data_4E5::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_4FF);
    }
    __map_lbl_1_data_4E5::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12C9C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


#pragma cplusplus on
namespace std {
namespace __fn_1_1E160 {
extern "C" char lbl_1_data_4E5[];
extern "C" void fn_1_12C9C(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_4FF[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_4E5> __map_lbl_1_data_4E5;
extern "C" __map_lbl_1_data_4E5::node *fn_1_1E160(__map_lbl_1_data_4E5 *self, __map_lbl_1_data_4E5::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_4FF);
    }
    __map_lbl_1_data_4E5::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_12C9C(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Erases the node at *it (advances *it to the successor when it is the begin node). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1E2C8 {
extern "C" void fn_1_19E80(__node_base *removed, __node_base *root);
extern "C" void fn_1_1E2C8(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_19E80(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_1E404(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_40 = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
static u8 LEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
void fn_1_1E460(LNODE *list, void (*fn)(void *obj))
{
    if (!LEmpty(list)) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1E610(t);
        fn_1_1E704(list, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1E680(n);
            fn_1_1E6D4(n, list);
            fn(n);
        }
        fn_1_1E61C((LNODE *)&tmp, 0);
    }
}
#pragma dont_inline off


void *fn_1_1E550(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline on


void fn_1_1E5A8(void *a)
{
}


void fn_1_1E5AC(void *a)
{
}


void fn_1_1E5B0(void *a)
{
}


void fn_1_1E5B4(void *a)
{
}


/* operator delete(allocator, ptr). */
void fn_1_1E5B8(void *alloc, void *p, s32 n)
{
    fn_1_1371C(p);
}


void fn_1_1E5E0(void *alloc, void *p)
{
}


/* operator delete(allocator, ptr). */
void fn_1_1E5E4(void *alloc, void *p, s32 n)
{
    fn_1_1371C(p);
}


void fn_1_1E60C(void *alloc, void *p)
{
}
#pragma dont_inline off


void fn_1_1E610(LNODE *n)
{

    n->next = n;
    n->prev = n;
}


/* Unlink (and optionally delete). */
void *fn_1_1E61C(LNODE *n, s16 del)
{
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_1371C(n);
        }
    }
    return n;
}


/* Unlink and self-link. */
void fn_1_1E680(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}


/* Insert n after pos. */
void fn_1_1E6A4(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}


/* Insert n before pos. */
void fn_1_1E6D4(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}


/* Moves every node of `this` before `other`. */
void fn_1_1E704(LNODE *thisP, LNODE *other)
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


/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_1E78C(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1E844(cmp, (LSN *)thisP->next);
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

LSN * fn_1_1E844(LSNCMP cmp, LSN *head)
{
    LSN *first;
    LSN *second;

    if (head == 0) {
        return 0;
    }
    if (((LSN *)head)->next == 0) { // the original downcasts the link base here
        return head;
    }
    first = head;
    second = fn_1_1EEEC(first);
    first = fn_1_1E844(cmp, first);
    second = fn_1_1E844(cmp, second);
    return fn_1_1EF40(cmp, first, second);
}
#pragma dont_inline on
LSN *fn_1_1EEEC(LSN *a)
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
LSN *fn_1_1EF40(LSNCMP cmp, LSN *a, LSN *b)
{
    LNODE head;
    LSN **tail = (LSN **)&head.next;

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
    return (LSN *)head.next;
}
#pragma dont_inline off


#pragma dont_inline on
void *fn_1_1F2B0(M748VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1E61C((struct M748LNode_s *)v, 0);
        if (del > 0) {
            fn_1_1371C(v);
        }
    }
    return v;
}
#pragma dont_inline reset
#pragma dont_inline off


GAMESHELL *fn_1_1F308(GAMESHELL *thisP)
{
    s32 i;

    lbl_1_bss_44 = thisP;
    thisP->vtbl = &lbl_1_data_520;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}


GAMESHELL *fn_1_1F38C(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_520;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_44;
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
            lbl_1_bss_44 = NULL;
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}
#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F494 {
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
extern "C" void fn_1_1F594(OMOBJ *object);
extern "C" void fn_1_1F494(MinigameCore *self, s32 objectLimit, s32 priority)
{
    OMOBJMAN *manager = omInitObjMan(objectLimit, priority);
    omGameSysInit(manager);
    self->setupObjects(manager);
    omAddObjEx(manager, 0, 0, 0, -1, fn_1_1F594);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline off

#pragma cplusplus on
class GameShellV {
public:
    virtual ~GameShellV() = 0;
    virtual void setup(OMOBJMAN *objman) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void fn_1_1F518(GAMESHELL *shell)
{
    OMOBJMAN *objman = MgActorObjectSetup();

    ((GameShellV *)shell)->setup(objman);
    omAddObjEx(objman, 0, 0, 0, -1, fn_1_1F594);
}
#pragma cplusplus off


void fn_1_1F580(void)
{
    lbl_1_bss_4A5 = 1;
}


void fn_1_1F594(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_1FC50();
        if (lbl_1_bss_4A5 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_1F6A4;
    } else {
        GAMESHELL *shell = ShellGet();

        fn_1_1F638(shell);
    }
}


#pragma cplusplus on
void fn_1_1F638(GAMESHELL *shell)
{
    s32 done;

    ((GameShellObj *)shell)->Update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; /* MATCH HACK */
    (void)done;
}
#pragma cplusplus reset


#pragma cplusplus on
void fn_1_1F6A4(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        fn_1_1F638(shell);
        return;
    }
    ((GameShellObj *)shell)->OnExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((GameShellObj *)del)->Dtor(1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_4A4 == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus reset


void fn_1_1F7A0(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_44;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (winner[i] < 0) {
            winner[i] = player;
            break;
        }
    }
}


s32 fn_1_1F814(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_44;
    s2 = s;
    shell = s2;
    winner = shell->winner;

    for (i = 0; i < 8; i++) {
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}


void fn_1_1F888(void)
{
    GAMESHELL *a = lbl_1_bss_44;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}


void fn_1_1F8E8(void)
{
    GAMESHELL *a = lbl_1_bss_44;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}


u8 fn_1_1F948(void)
{
    GAMESHELL *a = lbl_1_bss_44;
    GAMESHELL *b = a;
    GAMESHELL *shell = b;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        s32 idle = (shell->mode <= 0);

        if ((u8)idle) {
            done = 1;
        }
    }
    return done;
}


void fn_1_1F9C4(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_44;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_49C;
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
        chr[m] = winner[m] < 0 ? -1 : GwPlayerConf[winner[m]].charNo;
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}


void fn_1_1FBA4(s32 record)
{
    if (!_CheckFlag(GAME_FLAG_BATTLE_MG)) {
        GAMESHELL *a = lbl_1_bss_44;
        GAMESHELL *b = a;
        GAMESHELL *shell = b;

        shell->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}


void fn_1_1FC24(void)
{
    WipeCreate(1, 5, 60);
}


void fn_1_1FC50(void)
{
    WipeCreate(2, 0, 60);
}


void fn_1_1FC7C(void)
{
    lbl_1_bss_4A4 = 1;
    omSysExitReq = 1;
}


void fn_1_1FCA0(void)
{
}


void fn_1_1FCA4(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}


void fn_1_1FD04(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}


/* Release of the view base: clears the singleton. */
M748VIEW *fn_1_1FD64(M748VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_44 = NULL;
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_1FDC0(void)
{
    lbl_1_bss_498 = fn_1_12E4(2);
    lbl_1_bss_49C = (s32)fn_1_1368(3.5);
    lbl_1_bss_4A0 = (s32)fn_1_1368(3.5);
}


void fn_1_1FE40(void)
{
}

/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_1FE44(M748MODELREC *thisP)
{
    if (lbl_1_bss_4A8 != 0) {
        fn_1_20408(thisP, 0x4000);
    }
    if (lbl_1_bss_4A9 != 0) {
        fn_1_20408(thisP, 0x40000040);
        fn_1_20408(thisP, 0x40000001);
    }
}


M748MODELREC *fn_1_1FEC0(M748MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_1FE44(thisP);
    return thisP;
}


M748MODELREC *fn_1_1FF5C(M748MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_1FFA0(thisP, dataNum);
    return thisP;
}


void fn_1_1FFA0(M748MODELREC *thisP, s32 dataNum)
{
    fn_1_203C0(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_1FE44(thisP);
}


void *fn_1_20040(M748MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_1FE44(thisP);
    return thisP;
}


/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_200DC(s32 n)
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


M748MODELREC *fn_1_20148(M748MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, fn_1_200DC(kind));

    thisP->model = id;
    fn_1_1FE44(thisP);
    return thisP;
}


/* Copy constructor: link to the source model. */
M748MODELREC *fn_1_2025C(M748MODELREC *thisP, M748MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1FE44(thisP);
    return thisP;
}


M748MODELREC *fn_1_2030C(M748MODELREC *thisP, M748MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_1FE44(thisP);
    return thisP;
}


/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_203C0(M748MODELREC *thisP, s16 id)
{
    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}


void fn_1_20408(M748MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrSet(thisP->model, attr);
}


void fn_1_20440(M748MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}


u32 fn_1_20478(M748MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}


/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_204AC(M748MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}


void fn_1_20528(M748MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}


Vec *fn_1_20570(M748MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}


void fn_1_205B8(M748MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}


Vec *fn_1_20600(M748MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}


/* Y rotation only. */
void fn_1_20648(M748MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}


f32 fn_1_20698(M748MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}


void fn_1_206D4(M748MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}


void fn_1_2071C(M748MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}


void fn_1_20764(M748MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}


void fn_1_2079C(M748MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}


void fn_1_207D4(M748MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}


u8 fn_1_2080C(M748MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}


void fn_1_20858(M748MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}


void fn_1_208C0(M748MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}


/* Ambient colour (R, B, G order as stored). */
void fn_1_20904(M748MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}


void fn_1_20948(M748MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}


Mtx *fn_1_20968(M748MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}


void fn_1_20988(M748MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}


void fn_1_209F0(M748MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}


M748NODE *fn_1_20A34(M748MODELREC *thisP, const char *name)
{
    M748NODE *obj = (M748NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}


/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_20A80(M748MODELREC *thisP, M748VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_1575C((M748INTVEC *)out, (s32 *)at, 1, (s32 *)obj);
        }
    }
}


void fn_1_20B2C(M748MODELREC *thisP, M748VEC *out, char *name)
{
    M748VEC tmp;
    M748VEC *a = &tmp;
    M748VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_15664(b, 1, (s32 *)&name);
    fn_1_20CE4(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_1371C(d);
    }
}


/* Vector buffer owners: free the buffer, then the object itself. */
M748INTVEC *fn_1_20BC4(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1371C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


M748INTVEC *fn_1_20C58(M748INTVEC *thisP, s16 del)
{
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1371C(d);
            }
        }
        if (del > 0) {
            fn_1_1371C(thisP);
        }
    }
    return thisP;
}


#pragma cplusplus on
namespace std {
namespace __fn_1_20CE4 {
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
extern "C" void fn_1_1575C(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_21A6C(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { fn_1_1575C(this, end(), 1, value); }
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
        fn_1_1575C(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_21A6C(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_20CE4(s16 *model, NameList *found, NameList *names)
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


void fn_1_20E60(M748MODELREC *thisP)
{

    Hu3DModelShadowSet(thisP->model);
}


/* Object visibility bits live in the const data (+8) flags. */
void fn_1_20E90(M748MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}


void fn_1_20EF4(M748MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}


void fn_1_20F58(M748MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}


void fn_1_20F88(M748MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}


void fn_1_20FB8(M748MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}


void fn_1_20FF0(M748MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}


void fn_1_21020(M748MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}


/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_21084(M748MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}


void fn_1_210E4(M748MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}


void fn_1_21144(M748MODELREC *thisP, char *objName)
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


void fn_1_211D8(M748MODELREC *thisP, char *objName)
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


Vec *fn_1_2126C(M748MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}


void fn_1_212BC(M748MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}


void fn_1_212F4(M748MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}


void fn_1_2132C(M748MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}


/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_21364(M748MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}


f32 fn_1_213DC(M748MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}


f32 fn_1_21460(M748MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}


f32 fn_1_21494(M748MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}


f32 fn_1_214C8(M748MODELREC *thisP)
{

    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}


f32 fn_1_214FC(M748MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}


f32 fn_1_21530(M748MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}


/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_21564(M748MODELREC *thisP, f32 speed, u8 inFrames)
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


void fn_1_2166C(M748MODELREC *thisP, f32 speed, u8 inFrames)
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


u8 fn_1_2170C(M748MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}


/* Shape motion finished? (1 when there is none) */
s32 fn_1_21774(M748MODELREC *thisP)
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


u8 fn_1_2189C(M748MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}


void fn_1_218E0(M748MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}


void fn_1_21910(M748MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}


void fn_1_21940(M748MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}


void fn_1_21980(M748MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}


void fn_1_219C0(M748MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}


/* Moves model `dst` to the position of an object of this model. */
void fn_1_219F0(M748MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}


void fn_1_21A44(void)
{
    lbl_1_bss_4A8 = 1;
}


void fn_1_21A58(void)
{
    lbl_1_bss_4A9 = 1;
}
#pragma dont_inline off

void **fn_1_21A6C(M748VEC *v, void **it)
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
#pragma dont_inline on

/* init_genrand. */
void fn_1_21AFC(M748MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}


/* init_by_array. */
void fn_1_21B70(M748MT *r, u32 *key, u32 len)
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
#pragma dont_inline off
u32 fn_1_21D34(M748MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C40[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_C40[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_C40[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}


/* genrand_int31: the tempered word >> 1. */
u32 fn_1_21EC0(M748MT *r)
{
    return fn_1_21D34(r) >> 1;
}


/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_22058(M748MT *r)
{
    return fn_1_21D34(r) * 2.3283064e-10f;
}


/* genrand_real variants (float / double results from one or two tempered words). */
f32 fn_1_2221C(M748MT *r)
{
    return fn_1_21D34(r) * 2.3283064e-10f;
}


f32 fn_1_223E0(M748MT *r)
{
    return (0.5f + fn_1_21D34(r)) * 2.3283064e-10f;
}


f64 fn_1_225B4(M748MT *r)
{
    u32 a = fn_1_21D34(r) >> 5;
    u32 b = fn_1_21D34(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_2292C(M748MT *r)
{
    u32 v = fn_1_21D34(r) >> 9;

    return v * 1.1920929e-7f;
}
#pragma dont_inline on

/* Game RNG wrappers around the shared Mersenne twister instance bss_A0. */
void fn_1_22AFC(u32 seed)
{
    fn_1_21AFC(&lbl_1_bss_4B0, seed);
}


s32 fn_1_22B2C(void)
{
    return fn_1_21EC0(&lbl_1_bss_4B0);
}


/* Random integer in 0..n-1 (0 when n == 0). */
s32 fn_1_22B54(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_21EC0(&lbl_1_bss_4B0) % n;
    }
    return r;
}


f32 fn_1_22BB0(void)
{
    return fn_1_2292C(&lbl_1_bss_4B0);
}


f32 fn_1_22BD8(f32 scale)
{
    return scale * fn_1_225B4(&lbl_1_bss_4B0);
}


/* Random float in [a, b). */
f32 fn_1_22C10(f32 a, f32 b)
{
    return a + (b - a) * fn_1_22058(&lbl_1_bss_4B0);
}


void fn_1_22C60(void)
{
    fn_1_21AFC(&lbl_1_bss_4B0, 5489);
}
