#ifndef M722_H
#define M722_H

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
#include "game/hu3d.h"
#include "game/misc.h"
#include "game/animdata.h"
#include "game/memory.h"
#include "game/mic.h"
#include "humath.h"
#include "string.h"
#include "game/mgseq.h"
#include "game/process.h"
#include "game/sprite.h"
#include "game/mgscore.h"

struct GameShell_s;
struct M784Vec_s;
struct M781Ent_s;
struct M739Model2_s;
struct M783ModelObj_s;
struct M702ListOwner_s;
struct M702Part_s;
struct M702PartNode_s;
struct M784Look_s;
struct M784EvMap_s;
struct M784EvNode_s;
struct ThreadObj_s;

/* m784DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
 * class) runs the game on its own OS thread, and an om object (GameShell_ObjFunc) watches for
 * exit. */

/* Symbol aliases: functions that C++ code reaches through a mangled name (new expressions, constructors). */
#define fn_1_292B4 __ct__13M722PlayerObjFll
#define fn_1_1F54 __ct__12M722StateObjFP13M722PlayerObj
#define fn_1_C494 __ct__9M722AiObjFP13M722PlayerObjP11M739Model_sP11M739Model_sP11M739Model_sl
#define OpNew __nw__FUl
#define fn_1_5E54 __ct__13M722RenderTexFv
#define fn_1_A3E4 __ct__10M722FollowFPUcPUc
#define fn_1_B000 __ct__9M722FlockFlfff
#define fn_1_6064 __ct__8M722RingFllll
#define fn_1_9210 __ct__11M722MarkersFPv
#define fn_1_2B738 __ct__10M722ShadowFlPvf
#define fn_1_AD18 __ct__12M722OpponentFP14M784ModelRec_sl

#define GAME_FLAG_BATTLE_MG 0x10010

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

/* defined after M784DELEGATE */

/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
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

typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;

/* Scale node of a cell model (fn_1_24F70 returns it): only the scale vector is touched. */
typedef struct M784Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M784NODE;

/* Marker (size 0x78): a textured quad that follows one entity and fades in when it is close to a row. */
typedef struct M784Mark_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 sub10[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ void *vtbl18;
    /* 0x1C */ ANIMDATA *anim[6];
    /* 0x34 */ ANIMDATA *animA;
    /* 0x38 */ ANIMDATA *animB;
    /* 0x3C */ Vec pos;
    /* 0x48 */ Vec offset;
    /* 0x54 */ s32 slot; /* entity index; <= 3 selects the first colour set */
    /* 0x58 */ s32 row; /* row (player) index */
    /* 0x5C */ s32 texIdx;
    /* 0x60 */ s32 mode;
    /* 0x64 */ f32 scale;
    /* 0x68 */ u8 unk68;
    /* 0x69 */ u8 pad69[3];
    /* 0x6C */ M784DELEGATE cb;
} M784MARK;

/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M784View_s {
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
    /* 0x200 */ M784DELEGATE cb;
} M784VIEW;

/* One entry per camera bit: the range a sound pans over. */
typedef struct M784SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M784SNDVIEW;

/* Value range lo..hi, distance range near..far. */
typedef struct M784Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M784RANGE;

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

typedef struct M784Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M784LOOK;

/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

/* Child deleters of the tree erase. */
#define SPR_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_10390(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_10390(m, (c)->right); \
    } \
    fn_1_107F8(m); \
    fn_1_11000(m, &(c)->pair); \
    fn_1_10FD8(fn_1_107F0(m), (c), 1);

#define SPR_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        SPR_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        SPR_ERASE3(c) \
    } \
    fn_1_107F8(m); \
    fn_1_107F0(m); \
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
    fn_1_10FD4(m); \
    fn_1_10FD0(&m->root); \
    OpDelete(a);

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
/* Owner of one heap buffer (+4); defined with the camera layer hook types below. */
typedef struct M735BufOwner_s M735BUFOWNER;
typedef struct M784Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M784VEC;

typedef struct M784CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M784CAMENT;

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_148C8. */
typedef struct M784Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M784VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M784VEC b; /* f32[] sphere radii */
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
} M784SOLVE;

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M784Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M784SPHERE;

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M784Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M784VPORT;

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M784CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M784CAMMOTION;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M784Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M784VEC motions;
} M784CHAR;

/* ===== Slice 0x146FC-0x16FD0: char motion cache, event hub (same code as m782DLL, shifted by 0x2948) ===== */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M784Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M784PTMF;

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M784Bound_s {
    /* 0x0 */ M784PTMF mfn;
    /* 0xC */ void *obj;
} M784BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M784Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M784BOUND bound;
} M784FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M784MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M784MOTENT;

typedef struct M784KillFn_s {
    /* 0x0 */ void (*fn)(s16, u32);
    /* 0x4 */ s16 id;
} M784KILLFN;

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M784LookEx_s {
    /* 0x00 */ M784LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M784LOOKEX;

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M784Bind_s {
    /* 0x0 */ u8 (*fn)(M784MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M784BIND;

/* Listener set node (std::set<M784FUNCTOR *>, 0x10 bytes). */
typedef struct M784FnNode_s {
    /* 0x0 */ struct M784FnNode_s *left;
    /* 0x4 */ struct M784FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M784FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M784FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M784EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M784EvNode_s {
    /* 0x0 */ struct M784EvNode_s *left;
    /* 0x4 */ struct M784EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M784EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;
/* Event hub (lbl_1_bss_138): event map, a pending queue (heap, data = top), frame counter and time. */
typedef struct M722EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M784VEC queue;
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M722EVHUB;

/* An event: key plus two payload words. */
typedef struct M784EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M784EVMSG;

/* A queued event: due time follows the message. */
typedef struct M784QEnt_s {
    /* 0x0 */ M784EVMSG msg;
    /* 0xC */ f32 time;
} M784QENT;

/* The event hub (0x28 bytes, singleton lbl_1_bss_138). */
typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M784VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;

/* for_each functor: calls fn(element, arg). */
typedef struct M784Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M784CALLER;

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M784FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M784EvIns_s {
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
        fn_1_192F4(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M784CALLER f; \
            M784CALLER g; \
            M784CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_187CC; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_19400(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_1150, (mp)->key); \
        } \
    }

#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_19E2C(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_19E2C(s, (c)->right); \
    } \
    fn_1_1C0F4(fn_1_19C88(s), &(c)->key); \
    fn_1_1C0CC(fn_1_19C80(s), (c), 1);

#define FN_ERASE2(b) \
    if ((b)->left != 0) { \
        FNNODE *c = (b)->left; \
        FN_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        FNNODE *c = (b)->right; \
        FN_ERASE3(c) \
    } \
    fn_1_19C88(s); \
    fn_1_19C80(s); \
    OpDelete(b);

#define FN_ERASE1(a) \
    if ((a)->left != 0) { \
        FNNODE *b = (a)->left; \
        FN_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        FNNODE *b = (a)->right; \
        FN_ERASE2(b) \
    } \
    fn_1_1C0BC(s); \
    fn_1_1C0B8(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_194B8(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_194B8(m, (c)->right); \
    } \
    fn_1_1C120(fn_1_19C94(m), &(c)->pair); \
    fn_1_1C0F8(fn_1_19C8C(m), (c), 1);

#define EV_ERASE2(b) \
    if ((b)->left != 0) { \
        EVNODE *c = (b)->left; \
        EV_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        EVNODE *c = (b)->right; \
        EV_ERASE3(c) \
    } \
    fn_1_19C94(m); \
    fn_1_181A4(&(b)->pair, -1); \
    fn_1_19C8C(m); \
    OpDelete(b);

#define EV_ERASE1(a) \
    if ((a)->left != 0) { \
        EVNODE *b = (a)->left; \
        EV_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        EVNODE *b = (a)->right; \
        EV_ERASE2(b) \
    } \
    fn_1_1C0C8(m); \
    if (&(a)->pair != 0) { \
        fn_1_1BF80(&(a)->pair.set, -1); \
    } \
    fn_1_1C0C4(&m->root); \
    OpDelete(a);

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1C25C(fn_1_19C80(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_1A880(dst, (s)->left); \
        fn_1_1AFF8(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_1A880(dst, (s)->right); \
        fn_1_1AFF8(&c->right->parent, (u32)c); \
    } \
    fn_1_1C228(fn_1_19C88(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1AF9C(c, fn_1_1AFC8(s)); \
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
            fn_1_1D2F0(lbl_1_data_11C1); \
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
        M784FUNCTOR **kp = &p->key; \
        fn_1_19C88(dst); \
        kp = fn_1_1D2E8(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1AFC8(s); \
        fn_1_1AF70(&p->parent, red != 0); \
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

/* Delayed event queue: vector<M784QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M784PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M784QENT *data;
    /* 0xC */ u8 cmp;
} M784PQ;

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_1D32C): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M784Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M784OBJ;

typedef struct M784RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

/* std::map node (0x14 bytes). */
typedef struct M784RegNode_s {
    /* 0x0 */ struct M784RegNode_s *left;
    /* 0x4 */ struct M784RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M784RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

/* Registry singleton (bss_14, built by fn_1_1D474): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M784Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M784REG;

typedef struct M784RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M784Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M784HOOK;

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M784Lsn_s {
    struct M784Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

/* Mersenne twister state: 624 words and the index. */
typedef struct M784MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M784MT;

/* ===== Slice 0x1EE4C-0x20F84: char object / pad wrappers, s16 vector, rand wrappers ===== */

/* Char object: GwPlayerConf slot at +0, then the char motion wrapper. */
typedef struct M784CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M784CHAR ch;
} M784CHROBJ;

/* std::vector<s16> layout. */
typedef struct M784S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M784S16VEC;

#define CHROBJ ((M784CHROBJ *)p)

/* Shell vtable (same as m784DLL). Slots 0x00/0x04 are RTTI. */
typedef struct GameShellVtbl_s_r1 {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct GameShell_s_r1 *(*dtor)(struct GameShell_s_r1 *shell, s16 del);
    /* 0x0C */ void (*setup)(struct GameShell_s_r1 *shell, OMOBJMAN *objMan);
    /* 0x10 */ void (*update)(struct GameShell_s_r1 *shell);
    /* 0x14 */ void (*onExit)(struct GameShell_s_r1 *shell);
} GAMESHELLVTBL_r1;

/* Base shell (0x30 bytes). The derived game object is 0x370 bytes: shell, thread at +0x30, game data ptr at +0x36C. */
typedef struct GameShell_s_r1 {
    /* 0x00 */ GAMESHELLVTBL_r1 *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode; /* frame countdown used by the result display */
} GAMESHELL_r1;

/* Derived game object (size 0x370). */
typedef struct M783Game_s {
    /* 0x000 */ GAMESHELL_r1 shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* OS thread wrapper, see thread.c */
    /* 0x368 */ void *eventVtbl; /* secondary base, vtable data_F8 + 0x28 */
    /* 0x36C */ void *data; /* M783GAMEDATA (size 0x48), built in the ctor fn_1_1094 */
} M783GAME;

/* Object with a 30 bit field at +0x10 and two flag bits at +0x14 (fn_1_16668..fn_1_166B4). */
typedef struct M783BitA_s {
    /* 0x00 */ u8 unk0[0x10];
    /* 0x10 */ u32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
} M783BITA;

/* ===== Event hub listener set, functor and small class destructors (job r1p1) ===== */

/* Circular list node at +0 of every registered object. */
typedef struct M783LNode_s_r1 {
    /* 0x0 */ struct M783LNode_s_r1 *next;
    /* 0x4 */ struct M783LNode_s_r1 *prev;
} LNODE_r1;

/* Base of every engine object: list node, vtable (+8 dtor) and type key. */
typedef struct M783Obj_s {
    /* 0x0 */ LNODE_r1 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M783OBJ;

/* Small vector of ints. */
typedef struct M783IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M783INTVEC;

/* ===== Ramp, split-view helpers (job r1p1) ===== */

/* Linear interpolation over `total + 1` steps: value moves from `from` to `to`. */
typedef struct M783Ramp_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M783RAMP;

/* ===== Camera view controller helpers (job r1p1) ===== */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M783Ptmf_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M783PTMF;

/* Node of the bit-flag object list (bss_178): 30 bit value at +0x10, flag at +0x14, next at +0x18. */
typedef struct M783BitNode_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 radius;
    /* 0x10 */ s32 value : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x14 */ u8 rest : 6;
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ struct M783BitNode_s *next;
} M783BITNODE;

/* ===== Types shared by the job r1p4 functions (job r1p4) ===== */
/* Model record: just the Hu3D model id (same as m784DLL M784MODELREC). */
typedef struct M783ModelRec_s {
    /* 0x00 */ s16 model;
} M783MODELREC;

/* ===== Falling objects (type 6, model + counter): DE5C creates four of them (job r1p4) ===== */

/* Object type 6 (size 0x28): base, model record, position, name, counter. */
typedef struct M783ModelObj_s {
    /* 0x00 */ M783OBJ base;
    /* 0x10 */ M783MODELREC model;
    /* 0x14 */ M783PTMF state; /* per-frame state handler, called through fn_1_14A18 */
    /* 0x20 */ char *name;
    /* 0x24 */ s32 count;
} M783MODELOBJ;

/* ===== Sort of s32 arrays (introsort-like quicksort, selection sort below 21): job r1p4 ===== */

/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M783Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M783CMP;

#define M783_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

/* Plane from a normal and a point: n = normalize(dir), d = -dot(n, point). */
typedef struct M783Plane_s {
    /* 0x0 */ Vec n;
    /* 0xC */ f32 d;
} M783PLANE;

/* std::vector<T*> layout used throughout the module. */
typedef struct M782Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M782VEC;

/* Scene object base class (ctor fn_1_1918C, dtor fn_1_19268): vtbl at +8. */
typedef struct M782Stage_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 pad[4];
    /* 0x10 */ M782VEC vecA; /* unk0 = capacity */
    /* 0x1C */ M782VEC vecB;
} M782STAGE;

/* Vector with a raw buffer (capacity, size, buffer): the solver's Vec / f32 arrays. */
typedef struct M739SVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M739SVEC;

/* Camera focus node (0x1C): linked into the list at bss_178; val/flags are bitfields. */
typedef struct M739Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M739Focus_s *next;
} M739FOCUS;

typedef struct M739Node_s {
    /* 0x0 */ struct M739Node_s *next;
    /* 0x4 */ struct M739Node_s *prev;
} M739NODE;

/* ---- CModel: wrapper around a Hu3D model id (s16 at +0, -1 = none) ---- */

typedef struct M739Model_s {
    /* 0x0 */ s16 id;
} M739MODEL;

/* ---- CCharMotion: char model id (s32 at +4) ---- */

/* Vector of pointers (begin pointer at +8, element count at +4). */
typedef struct M739Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void **data;
} M739VEC;

/* Vector with a raw buffer pointer (void *data), as the char motion cache and event queue use it. */
typedef struct M739VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M739VECV;

/* Char motion wrapper: model handle at +0 (CModel base), char id, cache of created motions. */
typedef struct M739Char_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ s32 id;
    /* 0x8 */ M739VECV motions;
} M739CHAR;

/* dup: extern u8 lbl_1_data_1478[]; */

/* ---- Slice 0x0..0x2D58: camera controller, tween, sort, ripples, input ---- */

/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M739Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M739PTMF;

typedef struct M739Model2_s {
    /* 0x00 */ M739MODEL m;
    /* 0x04 */ M739VECV motions;
    /* 0x10 */ f32 unk10;
} M739MODEL2;

/* vector::erase(it): shifts the tail down and returns it. */

/* ===== Slice 0x2D58-0x5BD8, part 1 ===== */

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

/* ===== Slice 0x11A88-0x146C0: camera motion tail, char motion wrapper, event hub ===== */

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M739Bound_s {
    /* 0x0 */ M739PTMF mfn;
    /* 0xC */ void *obj;
} M739BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M739Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M739BOUND bound;
} M739FUNCTOR;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M739MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M739MOTENT;

/* bind2nd(fn, key) as copied around by find_if. */
typedef struct M739Bind_s {
    /* 0x0 */ u8 (*fn)(M739MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M739BIND;

/* Listener set node (std::set<M739FUNCTOR *>, 0x10 bytes). */
typedef struct M739FnNode_s_r3 {
    /* 0x0 */ struct M739FnNode_s_r3 *left;
    /* 0x4 */ struct M739FnNode_s_r3 *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M739FUNCTOR *key;
} FNNODE_r3;

/* ===== Slice 0x13D98-0x1A630: scene object registry (key -> object list, pre/post callbacks) ===== */

/* Generic std::map<s32, void *> used by the scene object registry (three instances). */
typedef struct M739RPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} RPAIR;

/* Node 0x14: left, right, parent|red, pair. */
typedef struct M739RNode_s {
    /* 0x0 */ struct M739RNode_s *left;
    /* 0x4 */ struct M739RNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ RPAIR pair;
} RNODE;

typedef struct M739RMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ RNODE *root; /* also end() */
    /* 0x8 */ u8 cmp;
    /* 0xC */ RNODE *begin;
} RMAP;

typedef struct M739SObjVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *(*dtor)(void *obj, s16 del);
    /* 0xC */ void (*vf3)(void *obj);
} M739SOBJVTBL;

/* Scene object: list node, vtbl, registration key (ctor fn_1_2966C, dtor fn_1_1D408). */
typedef struct M739SObj_s {
    /* 0x00 */ M739NODE link;
    /* 0x08 */ M739SOBJVTBL *vtbl;
    /* 0x0C */ s32 key;
} M739SOBJ;

/* genrand_int32. */

/* ===== Pad-bound char object (GwPlayerConf slot at +0, char motion wrapper at +4) ===== */

typedef struct M739CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M739CHAR ch;
} M739CHROBJ;

/* destructor chain record */

/* One flying bird of a flock. */
typedef struct M739Bird_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ Quaternion rot;
} M739BIRD;

/* size 0x28 */

typedef struct M739ModelVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M739MODEL *data;
} M739MODELVEC;

typedef struct M739BirdVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 count;
    /* 0x8 */ M739BIRD *data;
} M739BIRDVEC;

/* ---- Bird flock scene object (0x38, vtable data_580, key 9): birds circling over a spot; built by fn_1_1563C.
 * The world has four (two big flocks behind the teams, two small ones). ---- */
typedef struct M739Flock_s {
    /* 0x00 */ M739SOBJ base;
    /* 0x10 */ Vec center;
    /* 0x1C */ f32 radius;
    /* 0x20 */ M739MODELVEC models; /* dtor fn_1_C278 */
    /* 0x2C */ M739BIRDVEC birds; /* dtor fn_1_C304 */
} M739FLOCK;

/* size 0x3A8 */

/* Per-team track node object (0x54) built from "tracknull%02d" (fn_1_27034). */
typedef struct M739TrackNode_s M739TRACKNODE;

/* Reference counted string (rep shared between copies). */
typedef struct M739StrRep_s {
    /* 0x0 */ u32 len;
    /* 0x4 */ u32 cap;
    /* 0x8 */ u32 refs;
    /* 0xC */ char *data;
} M739STRREP;

typedef struct M739String_s {
    /* 0x0 */ M739STRREP *rep;
} M739STRING;

/* map<Mtx *, Mtx *>: attached matrix -> its matrix relative to the hook. */
typedef struct M739AttPair_s {
    /* 0x0 */ MtxPtr key;
    /* 0x4 */ MtxPtr val;
} M739ATTPAIR;

typedef struct M739AttNode_s {
    /* 0x0 */ struct M739AttNode_s *left;
    /* 0x4 */ struct M739AttNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ M739ATTPAIR pair;
} M739ATTNODE;

typedef struct M739AttMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ M739ATTNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ M739ATTNODE *begin;
} M739ATTMAP;

typedef struct M739AttIns_s {
    M739ATTNODE *it;
    u8 ok;
} M739ATTINS;

/* Hook: follows a named object of a model and carries attached matrices with it. */
struct M739TrackNode_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ Vec pos;
    /* 0x40 */ M739STRING name;
    /* 0x44 */ M739ATTMAP attached;
};

typedef struct M739Racer_s M739RACER;

typedef struct M739Goal_s M739GOAL;

/* Item handle: slot index (high half) and generation (low half); 0 = none. */
typedef struct M739ItemH_s {
    s32 id;
} M739ITEMH;

/* Facing helper (0x2C): position, current / target direction and angle (degrees). */
typedef struct M739Heading_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec dir;
    /* 0x18 */ Vec targetDir;
    /* 0x24 */ f32 angle;
    /* 0x28 */ f32 targetAngle;
} M739HEADING;

/* Racer state: name and update / enter / exit member functions (map value, 0x28). */
typedef struct M739RState_s {
    /* 0x00 */ char *name;
    /* 0x04 */ M739PTMF update;
    /* 0x10 */ M739PTMF enter;
    /* 0x1C */ M739PTMF exit;
} M739RSTATE;

typedef struct M739FsmPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ M739RSTATE val;
} M739FSMPAIR;

typedef struct M739FsmNode_s {
    /* 0x0 */ struct M739FsmNode_s *left;
    /* 0x4 */ struct M739FsmNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ M739FSMPAIR pair;
} M739FSMNODE;

/* size 0x38 */

typedef struct M739FsmMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ M739FSMNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ M739FSMNODE *begin;
} M739FSMMAP;

enum {
    RACER_IDLE,
    RACER_WALK,
    RACER_CAPTURE,
    RACER_RAKUTAN,
    RACER_IDLE2,
    RACER_CARRY,
    RACER_THROW,
    RACER_OSHIOKI,
    RACER_GOHOME,
    RACER_GOAL,
    RACER_PERFORM
};

/* Racer (one per player, 0x128). */
struct M739Racer_s {
    /* 0x000 */ M739SOBJ base;
    /* 0x010 */ M739CHROBJ *chr;
    /* 0x014 */ M739ITEMH held;
    /* 0x018 */ f32 stateTime;
    /* 0x01C */ Vec startPos;
    /* 0x028 */ Vec pos;
    /* 0x034 */ Vec prevPos;
    /* 0x040 */ M739FOCUS focus;
    /* 0x05C */ Vec vel;
    /* 0x068 */ M739HEADING head;
    /* 0x094 */ f32 stickX;
    /* 0x098 */ f32 stickY;
    /* 0x09C */ f32 stickMag;
    /* 0x0A0 */ u8 btnA;
    /* 0x0A1 */ u8 running;
    /* 0x0A4 */ f32 runTime;
    /* 0x0A8 */ u8 movable;
    /* 0x0AC */ s32 step;
    /* 0x0B0 */ M739FSMMAP states;
    /* 0x0C0 */ s32 state;
    /* 0x0C4 */ u32 resultMot;
    /* 0x0C8 */ M739TRACKNODE hook;
    /* 0x11C */ M739TRACKNODE *carried;
    /* 0x120 */ struct M739Cpu_s *com; /* COM driver state (owned) */
    /* 0x124 */ M739RACER *partner;
};

/* COM driver (0x30, owned by the racer): builds a virtual stick each frame. */
typedef struct M739Cpu_s {
    /* 0x00 */ M739RACER *racer;
    /* 0x04 */ M739ITEMH target;
    /* 0x08 */ Vec goal;
    /* 0x14 */ Vec stick;
    /* 0x20 */ s32 lastState;
    /* 0x24 */ s32 level; /* COM difficulty 0-3 */
    /* 0x28 */ s32 unk28;
    /* 0x2C */ f32 waitUntil;
} M739CPU;

/* ---- Team keeper (0x80, vtable data_590, key 8): stands at the team's goal, watches the track and the thrower,
 * cheers or sulks at deliveries. ---- */
struct M739Goal_s {
    /* 0x00 */ M739SOBJ base;
    /* 0x10 */ struct M739Heading_s head;
    /* 0x3C */ struct M739Model2_s body;
    /* 0x4C */ M739MODEL hookL;
    /* 0x4E */ M739MODEL hookR;
    /* 0x50 */ M739FOCUS focus;
    /* 0x6C */ s32 team;
    /* 0x70 */ M739MODEL *track;
    /* 0x74 */ char *trackObj;
    /* 0x78 */ f32 stateTime;
    /* 0x7C */ s32 state; /* 0 wait for the track, 1 start, 2 watch the thrower, 3 reacting */
};

/* size 0x10 */

/* One cached display list. */
typedef struct M739DLEntry_s {
    /* 0x0 */ u32 key;
    /* 0x4 */ void *list;
    /* 0x8 */ u32 size;
} M739DLENTRY;

/* size 0xC */

/* Display list cache: one buffer, carved into lists recorded on first use. */
typedef struct M739DLCache_s {
    /* 0x00 */ u8 *buf;
    /* 0x04 */ M739SVEC entries; /* M739DLENTRY */
    /* 0x10 */ u8 *cur;
    /* 0x14 */ u32 left;
} M739DLCACHE;

/* Allocates a node under `parent`, links it and rebalances. */

/* Red-black insert fixup. */


/* Right rotation: the left child moves up. */

/* Left rotation: the right child moves up. */

/* Sprite cache holder release: clears the singleton. */


/* operator delete(allocator, ptr). */


/* operator new: heap 0 for mode 0, otherwise heap 2. */

/* Creates the operator new heap (0x20000 bytes) on first use. */

/* ---- ptmf helpers ---- */


/* Member call thunks. */


/* Binds a ptmf to an object adjustment. */

/* ---- operator new / delete on the free-list heap ---- */


/* Takes a block from the free list: splits it when the remainder can hold a header. */


/* Frees a block and merges it with free neighbours. */

/* Unlinks a block from the free list. */


/* First fit search of the free list. */

/* ---- Camera look-at helpers (M784LOOK: pos, up, target) ---- */

/* Orbits: pitch around the camera's right axis, then yaw around world Y. */


/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M784Vec_s_r4 {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M784VEC_r4;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct M784Char_s_r4 {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M784VEC_r4 motions;
} M784CHAR_r4;

/* init_genrand. */

/* init_by_array. */

/* genrand_int32. */

/* genrand_int31: the tempered word >> 1. */

/* genrand_real variants (float / double results from one or two tempered words). */


/* ===== Slice 0x1EE4C-0x20F84: char object / pad wrappers, s16 vector, rand wrappers ===== */

/* Char object: GwPlayerConf slot at +0, then the char motion wrapper. */
typedef struct M784CharObj_s_r4 {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M784CHAR_r4 ch;
} M784CHROBJ_r4;

/* size 0x24 */
typedef struct M702ModelRec_s {
    /* 0x00 */ s16 model;
} M702MODELREC;

typedef struct M702LNode_s_r6 {
    /* 0x0 */ struct M702LNode_s_r6 *next;
    /* 0x4 */ struct M702LNode_s_r6 *prev;
} LNODE_r6;

typedef struct M702Obj_s {
    /* 0x0 */ LNODE_r6 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M702OBJ;

typedef struct M702Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M702HOOK;

/* intrusive list header: count, then a sentinel node whose links point at itself */
typedef struct M702ListNode_s {
    /* 0x0 */ struct M702ListNode_s *prev;
    /* 0x4 */ struct M702ListNode_s *next;
} M702LISTNODE;

typedef struct M702List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M702LISTNODE head;
} M702LIST;

/* Particle: position at +0, velocity at +0xC. Steps one frame with a random velocity jitter, returns 1 once it is
   farther than bss_30 from (0, bss_30 + bss_34, 0). */
typedef struct M702Part_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ f32 scale;
} M702PART;

/* Marker owner: base object at +0 (vtbl +8, second vtbl +0x14), hook at +0x10, list at +0x18. */
typedef struct M702ListOwner_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ u8 hook[4];
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ M702LIST list;
} M702LISTOWNER;

/* Particle node: intrusive list links, then the particle. */
typedef struct M702PartNode_s {
    /* 0x00 */ struct M702PartNode_s *prev;
    /* 0x04 */ struct M702PartNode_s *next;
    /* 0x08 */ M702PART part;
} M702PARTNODE;

typedef struct CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct CtrlObj_s *(*dtor)(struct CtrlObj_s *c, s16 del);
} CTRLVTBL;

typedef struct CtrlObj_s {
    /* 0x00 */ u8 pad0[8]; /* engine object node */
    /* 0x08 */ CTRLVTBL *vtbl;
} CTRLOBJ;

typedef struct CtrlHolder_s {
    /* 0x0 */ CTRLOBJ *ctrl;
} CTRLHOLDER;

typedef struct M783TNode_s M783TNODE;

typedef struct M783TPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} M783TPAIR;

struct M783TNode_s {
    /* 0x00 */ M783TNODE *left;
    /* 0x04 */ M783TNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ M783TPAIR pair;
};

typedef struct M783Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ M783TNODE *root; /* doubles as the header node */
    /* 0x08 */ u8 cmp;
    /* 0x0C */ M783TNODE *begin;
} M783TREE;

typedef struct M783Reg_s {
    /* 0x00 */ M783TREE types;
    /* 0x10 */ M783TREE pre;
    /* 0x20 */ M783TREE post;
} M783REG;

typedef struct M725Timer_s {
    /* 0x0 */ MGTIMER *timer;
    /* 0x4 */ u8 unk4[4];
} M725TIMER;

/* Game object (size 0x3A0): shell, game thread, event registry and the minigame timer. */
typedef struct M725Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x338];
    /* 0x368 */ M783REG events;
    /* 0x398 */ M725TIMER timer;
} M725GAME;

typedef struct ThreadObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ;

#define M781_VEC_MAX 0x3FFFFFFF

/* Starts a shot: dir0 = current direction, dir1 = random vector in a cone of half angle `ang` degrees around up, blended over `sec` seconds. */
#define M781_SHOT(thisP, sec, ang) \
    { \
        Vec *d; \
        f32 rad; \
        f32 s; \
        f32 m1; \
        f32 m2; \
        f32 k; \
        f32 k2; \
\
        (thisP)->dir0.x = (thisP)->plane.n.x; \
        (thisP)->dir0.y = (thisP)->plane.n.y; \
        (thisP)->dir0.z = (thisP)->plane.n.z; \
        d = &(thisP)->dir1; \
        d->y = lbl_1_rodata_524; \
        d->x = fn_1_2A8CC(lbl_1_rodata_52C, lbl_1_rodata_528); \
        d->z = fn_1_2A8CC(lbl_1_rodata_52C, lbl_1_rodata_528); \
        rad = lbl_1_rodata_530 * (ang); \
        s = sin(rad); \
        m1 = PSVECMag(d); \
        m2 = m1; \
        if (m2 > s) { \
            k = s / m2; \
        } else { \
            k = lbl_1_rodata_528; \
        } \
        k2 = k; \
        PSVECScale(d, d, k2); \
        d->y = cos(rad); \
        PSVECNormalize(d, d); \
        fn_1_AC90(&(thisP)->twDir, lbl_1_rodata_524, lbl_1_rodata_528, (s32)SecToFramesF32(sec)); \
    }

/* abort */

/* Hu3D model handle wrapper (first field is the Hu3D model id). */
typedef struct M781Model_s {
    /* 0x0 */ s16 id;
} M781MODEL;

typedef struct M781Ptr3_s {
    /* 0x0 */ void *a;
    /* 0x4 */ void *b;
    /* 0x8 */ void *c;
} M781PTR3;

/* Red-black tree node of a std::map<s32, T*>; bit 0 of parent is the colour (1 = red). */
typedef struct SprNode_s_r15 SPRNODE_r15;

typedef struct SprPair_s_r15 {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} SPRPAIR_r15;

struct SprNode_s_r15 {
    /* 0x00 */ SPRNODE_r15 *left;
    /* 0x04 */ SPRNODE_r15 *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ SPRPAIR_r15 pair;
};

/* The map object. `root` doubles as the header node: &root is end(), root is end()->left. */
typedef struct SprCache_s_r15 {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE_r15 *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE_r15 *begin;
} SPRCACHE_r15;

/* Same tree with a 0x28 byte value (nodes are 0x38 bytes). */
typedef struct SprBVal_s {
    /* 0x00 */ u32 w[10];
} SPRBVAL;

typedef struct SprBPair_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ SPRBVAL val;
} SPRBPAIR;

typedef struct SprBNode_s SPRBNODE;

struct SprBNode_s {
    /* 0x00 */ SPRBNODE *left;
    /* 0x04 */ SPRBNODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ SPRBPAIR pair;
};

typedef struct SprBMap_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRBNODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRBNODE *begin;
} SPRBMAP;

/* Range iterator object (pointer first, 8 bytes copied by value). */
typedef struct M781It_s {
    s32 *p;
    s32 unk;
} M781IT;

/* Small vector of ints/pointers: capacity, size, buffer. */
typedef struct M781IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M781INTVEC;

/* Circular list node at +0 of every registered object. */
typedef struct M781LNode_s_r15 {
    /* 0x0 */ struct M781LNode_s_r15 *next;
    /* 0x4 */ struct M781LNode_s_r15 *prev;
} LNODE_r15;

/* Base of every engine object (see fn_1_1AEF0): list node, vtable (+8 dtor) and the type key. */
typedef struct M781Obj_s {
    /* 0x0 */ LNODE_r15 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M781OBJ;

/* Result of map::insert: iterator and "inserted" flag. */
typedef struct M781RegIns_s_r15 {
    SPRNODE_r15 *it;
    u8 ok;
} REGINS_r15;

/* Camera focus node (0x1C): free list bss_108 (via +0x18); val/flags are bitfields. */
typedef struct M781Focus_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 w;
    /* 0x10 */ s32 val : 30;
    /* 0x10 */ u32 low : 2;
    /* 0x14 */ u8 flagA : 1;
    /* 0x14 */ u8 flagB : 1;
    /* 0x18 */ struct M781Focus_s *next;
} M781FOCUS;

/* Char model wrapper: model id, char id, cache of created motions (vector: capacity, count, data). */
typedef struct M781Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M781INTVEC motions;
} M781CHAR;

/* Char object: GwPlayerConf slot at +0, then the char wrapper. */
typedef struct M781CharObj_s {
    /* 0x0 */ s32 slot;
    /* 0x4 */ M781CHAR ch;
} M781CHROBJ;

/* Per entity state machine object (0x40 bytes): state id -> delegate map (0x28 byte values, delegate at value +4). */
typedef struct M781Fsm_s {
    /* 0x00 */ struct M781Ent_s *ent;
    /* 0x04 */ u8 pad4[0xC];
    /* 0x10 */ s32 enabled;
    /* 0x14 */ f32 speed; /* state parameter, scales the random start time of state 0 */
    /* 0x18 */ f32 rest; /* 1 - 0.25 * enabled */
    /* 0x1C */ f32 timer; /* time stamp compared with the sequence time bss_20[0] */
    /* 0x20 */ struct M781Ent_s *target; /* entity chosen by fn_1_8438 */
    /* 0x24 */ u8 dir; /* circling direction */
    /* 0x25 */ u8 pad25[3];
    /* 0x28 */ void *self; /* object the delegates run on (the state machine itself) */
    /* 0x2C */ s32 cur;    /* current state id, -1 = none */
    /* 0x30 */ SPRBMAP map;
} M781FSM;

/* Linear tween over limit + 1 steps from `from` to `to`. */
typedef struct M781Tween_s {
    /* 0x00 */ s32 limit;
    /* 0x04 */ s32 count;
    /* 0x08 */ f32 cur;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M781TWEEN;

/* Plane: unit normal and offset (signed distance of p is dot(n, p) + d). */
typedef struct M781Plane_s {
    /* 0x0 */ Vec n;
    /* 0xC */ f32 d;
} M781PLANE;

/* Spark/streak effect object (vtbl data_31C {dtor AB50, update B038}) with an embedded state machine (self at +0xA0, current state +0xA4,
   state map +0xA8). The states (enter handlers fn_1_B3B8, B78C, B504, B554...) fire a direction that is tweened between two vectors;
   fn_1_AC08/ACDC/ADB0 switch to state 0/1/2. */
typedef struct M781SmObj_s {
    /* 0x00 */ M781OBJ base;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec dir0; /* direction at the start of the tween */
    /* 0x28 */ Vec dir1; /* direction at the end of the tween */
    /* 0x34 */ Quaternion quat; /* rotation of up (0, 1, 0) onto the current direction */
    /* 0x44 */ M781PLANE plane; /* normal = current direction, passes through pos */
    /* 0x54 */ M781MODEL *mdlMtx; /* model whose matrix gets the rotation */
    /* 0x58 */ M781MODEL *mdlPos; /* model placed 100 below pos */
    /* 0x5C */ s32 timer; /* frames until the next shot */
    /* 0x60 */ M781TWEEN twDir; /* 0..1 direction blend */
    /* 0x74 */ M781TWEEN twRise;
    /* 0x88 */ M781TWEEN twAlt;
    /* 0x9C */ u8 pad9C[4];
    /* 0xA0 */ void *self;
    /* 0xA4 */ s32 cur;
    /* 0xA8 */ SPRBMAP map;
} M781SMOBJ;

/* Entity (0x11C bytes, 8 of them, pointers in bss_68[]). Only the fields used so far are named. */
typedef struct M781Ent_s {
    /* 0x000 */ M781OBJ base;
    /* 0x010 */ s32 slot; /* position index, slot >> 1 = pair */
    /* 0x014 */ M781CHROBJ *player; /* char object (GwPlayerConf slot at +0, char wrapper at +4) */
    /* 0x018 */ M781MODEL mdlA;
    /* 0x01A */ M781MODEL mdlB;
    /* 0x01C */ Vec pos;
    /* 0x028 */ Vec prevPos;
    /* 0x034 */ Vec nrm; /* ground normal under the entity */
    /* 0x040 */ M781FOCUS focusA; /* camera focus nodes, unlinked by the dtor */
    /* 0x05C */ M781FOCUS focusB; /* pos = entity pos with z - 220 (fn_1_3EF8) */
    /* 0x078 */ Quaternion quat;
    /* 0x088 */ Quaternion spin; /* extra rotation applied each frame in the fall state */
    /* 0x098 */ u8 pad98[4];
    /* 0x09C */ Mtx mtx;
    /* 0x0CC */ f32 yaw; /* faces the origin (fn_1_5BEC) */
    /* 0x0D0 */ f32 curYaw; /* turned toward yaw by fn_1_3C60 */
    /* 0x0D4 */ Vec push; /* pushed around by collisions */
    /* 0x0E0 */ Vec vel;
    /* 0x0EC */ f32 vx;
    /* 0x0F0 */ f32 vz;
    /* 0x0F4 */ f32 speed; /* length of the (vx, vz) input */
    /* 0x0F8 */ u8 done; /* round-over flag polled by Game_Run */
    /* 0x0F9 */ u8 padF9[3];
    /* 0x0FC */ f32 delay; /* start time stagger, set by fn_1_5B34 */
    /* 0x100 */ void *smSelf; /* object the state delegates run on */
    /* 0x104 */ s32 smCur; /* current state id, -1 = none */
    /* 0x108 */ SPRBMAP smMap; /* state id -> 0x28 byte value (update delegate at w[1], enter at w[4], exit at w[7]) */
    /* 0x118 */ M781FSM *fsm;
} M781ENT;

/* Object with a Vec accumulator at +4. */
typedef struct M781Acc_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ Vec v;
} M781ACC;

/* Screen layout the camera solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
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

/* Generic vector with an untyped buffer (same layout as M781INTVEC). */
typedef struct M781GVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M781GVEC;

/* Camera solver object (0x78): result, view matrix, sphere centers and radii, fitted layout. */
typedef struct M781Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M781GVEC a; /* Vec[] sphere centers */
    /* 0x40 */ M781GVEC b; /* f32[] sphere radii */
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
} M781SOLVE;

/* Camera look: position, up vector and target. */
typedef struct M781Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M781LOOK;

/* Multi-camera shadow wrapper (one camera bit, two 16 entry arrays of 12 byte elements). */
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

/* size 0x1C4 */

/* Hu3DShadowBuf entry as this module sees it (stride 0x9C): fov at +0x14, then pos / target / up. */
typedef struct M781ShBuf_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ f32 fov;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec target;
    /* 0x30 */ Vec up;
    /* 0x3C */ u8 pad3C[0x60];
} M781SHBUF;

/* Registry: three std::map<s32, T> (type -> object list head, type -> pre hook, type -> post hook). Same layout as SPRCACHE_r15. */
typedef struct M781Reg_s {
    /* 0x00 */ SPRCACHE_r15 types;
    /* 0x10 */ SPRCACHE_r15 pre;
    /* 0x20 */ SPRCACHE_r15 post;
} M781REG;

typedef struct ThreadVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *dtor;
    /* 0x0C */ void (*run)(struct ThreadObj_s_r17 *obj, s32 arg);
} THREADVTBL;

typedef struct ThreadObj_s_r17 {
    /* 0x000 */ THREADVTBL *vtbl;
    /* 0x004 */ u8 unk4[4];
    /* 0x008 */ OSThread thread;
    /* 0x320 */ u8 unk320[8];
    /* 0x328 */ u8 sem[0xC];
    /* 0x334 */ s32 result;
} THREADOBJ_r17;

#define STACK_PATTERN 0xDEADBABE

/* The OSThread followed by the allocated stack block. */
typedef struct CThread_s {
    /* 0x000 */ OSThread thread;
    /* 0x318 */ void *stack;
} CTHREAD;

#define GAME_FLAG_BATTLE_MG_r19 0x10010

typedef struct M783Timer_s {
    /* 0x0 */ MGTIMER *timer;
} M783TIMER;

/* Sphere/vector collision helpers (PSVEC based). */

/* Sphere: center and radius. */
typedef struct M783Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M783SPHERE2;

/* symbols */
extern void GameShell_ExitObjFunc(OMOBJ *obj);
extern void GameShell_IsFinal(GAMESHELL *shell);
extern void GameShell_ObjFunc(OMOBJ *obj);
extern void GameShell_Start(GAMESHELL_r1 *shell, s16 objMax, s32 prio);
extern GAMESHELL *GameShell_dtor(GAMESHELL *thisP, s16 del);
extern s32 SecToFrames(s32 sec);
extern f64 SecToFramesF(f64 sec);
extern f32 SecToFramesF32(f32 sec);
extern void ThreadBaseNop(void);
extern void *ThreadEntry(THREADOBJ_r17 *volatile arg);
extern s32 ThreadYield(THREADOBJ_r17 *obj, s32 arg);
extern void VecInsert(M781INTVEC *vec, s32 *pos, s32 n, s32 *val);
extern void WipeFadeOut(void);
extern FILESTUB __files[];
extern SPRPAIR *fn_1_12B2C(SPRCACHE *m, s32 *key);
extern SPRNODE *fn_1_12C54(SPRNODE **out, SPRCACHE *m, s32 *key);
extern void fn_1_12D60(SPRCACHE *m, SPRNODE *n);
extern void fn_1_131CC(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern SPRNODE *fn_1_1320C(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void *fn_1_13864(OPHEAP *h, HEAPBLK *blk, s32 size);
extern OPHEAP *fn_1_138F8(void *mem, s32 size);
extern void fn_1_13A2C(OPHEAP *h, HEAPBLK *blk);
extern void fn_1_13A70(OPHEAP *h, void *base0, s32 size);
extern HEAPBLK *fn_1_13B50(OPHEAP *h, s32 size);
extern void fn_1_13F8C(M784LOOK *look, Vec *x, Vec *y, Vec *z);
extern void fn_1_140F0(M784LOOK *look, Vec *d);
extern void fn_1_14144(void *p);
extern f32 fn_1_143B4(M781LOOK *look, void *b, M781GVEC *list);
extern void fn_1_148C8(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);
extern s32 fn_1_14958(M784SOLVE *s, M784LOOK *look, M784VEC *arr);
extern void fn_1_14B20(M784SOLVE *s, void *b);
extern void fn_1_14CC0(M784SOLVE *s);
extern void fn_1_14F98(M784SOLVE *s);
extern void fn_1_1506C(M784SOLVE *s, void *b);
extern void fn_1_1537C(M784SOLVE *s, M784LOOK *look);
extern void fn_1_15660(M784VEC *v, u32 n, s32 *valp);
extern void fn_1_15758(M784VEC *v, u32 n);
extern void fn_1_1588C(M784VEC *v, Vec *pos, u32 n, Vec *val);
extern void fn_1_15E80(M784VEC *v, u32 n);
extern void fn_1_160A4(M784VEC *v);
extern M784VEC *fn_1_16100(M784VEC *v, s16 del);
extern void fn_1_16390(M783BITNODE *n, M783BITNODE *o);
extern void *fn_1_16438(void *thisP, s16 del);
extern void fn_1_1654C(M781INTVEC *vec, s32 id);
extern void fn_1_1660C(M783BITNODE *n);
extern void fn_1_1662C(M783BITNODE *p);
extern void fn_1_167F0(M784CAMMOTION *thisP, u16 bit);
extern s32 fn_1_1692C(M784CAMMOTION *thisP);
extern M784CHAR *fn_1_16A48(M784CHAR *c, s32 id, s32 arg);
extern M784CHAR *fn_1_16BE4(M784CHAR *c, s16 del);
extern void fn_1_16E84(M784CHAR *c, u32 key, u32 attr);
extern u8 fn_1_1715C(M784CHAR *c);
extern u32 fn_1_172C0(M784MOTENT *e, u32 key);
extern s16 fn_1_172D4(M784CHAR *c, u32 key);
extern void fn_1_17468(M784MOTENT *it, M784MOTENT *last, M784KILLFN *f);
extern void fn_1_174E0(M784VEC *v, M784MOTENT *pos, u32 n, M784MOTENT *val);
extern M784VEC *fn_1_17B18(M784VEC *v, s16 del);
extern void fn_1_17BA4(M784VEC *v);
extern void fn_1_17FF8(EVMAP *m, s32 key, M784FUNCTOR *f);
extern EVPAIR *fn_1_181A4(EVPAIR *p, s16 del);
extern void fn_1_18604(M784EVHUB *hub, M784EVMSG *msg);
extern s32 fn_1_187CC(M784FUNCTOR *f, void *arg);
extern u8 fn_1_19258(FNSET *s, M784FUNCTOR **key);
extern EVNODE **fn_1_192F4(EVNODE **out, EVMAP *m, s32 *key);
extern void fn_1_19400(void *itp);
extern void fn_1_194B8(EVMAP *m, EVNODE *n);
extern void *fn_1_19C80(void *p);
extern void *fn_1_19C88(void *p);
extern void *fn_1_19C8C(void *p);
extern void *fn_1_19C94(void *p);
extern EVINS *fn_1_19C98(EVINS *out, EVMAP *m, EVPAIR *pair);
extern void fn_1_19DEC(void *pv, u8 *a, u8 *b);
extern void fn_1_19E2C(FNSET *s, FNNODE *n);
extern FNINS *fn_1_1A28C(FNINS *out, FNSET *s, M784FUNCTOR **key);
extern FNSET *fn_1_1A3C8(FNSET *dst, FNSET *src);
extern void fn_1_1A4CC(FNSET *s, u8 *a, u8 *b);
extern FNNODE **fn_1_1A50C(FNNODE **out, FNSET *s, M784FUNCTOR **key);
extern EVNODE *fn_1_1A5F4(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
extern FNNODE *fn_1_1A734(FNSET *s, FNNODE *parent, u8 left, u8 upd, M784FUNCTOR **key);
extern FNNODE *fn_1_1A880(FNSET *dst, FNNODE *src);
extern void fn_1_1AF70(u32 *p, u8 red);
extern void fn_1_1AF9C(FNNODE *n, u8 red);
extern u8 fn_1_1AFC8(FNNODE *n);
extern void fn_1_1AFF8(u32 *p, u32 v);
extern void fn_1_1B00C(FNSET *s, FNNODE **it);
extern void fn_1_1B148(FNNODE *z, FNNODE *root);
extern EVPAIR *fn_1_1BF28(EVPAIR *out, s32 key, FNSET *set);
extern void *fn_1_1BF80(void *sv, s16 del);
extern void fn_1_1C0B8(void *p);
extern void fn_1_1C0BC(void *p);
extern void *fn_1_1C0C0(void *p);
extern void fn_1_1C0C4(void *p);
extern void fn_1_1C0C8(void *p);
extern void fn_1_1C0CC(void *alloc, void *p, s32 n);
extern void fn_1_1C0F4(void *alloc, void *p);
extern void fn_1_1C0F8(void *alloc, void *p, s32 n);
extern void fn_1_1C120(void *alloc, void *elem);
extern void fn_1_1C14C(void *alloc, void *dstv, void *srcv);
extern EVPAIR *fn_1_1C1A0(EVPAIR *dst, EVPAIR *src);
extern FNSET *fn_1_1C1EC(FNSET *dst, FNSET *src);
extern void fn_1_1C228(void *alloc, s32 *dst, s32 *src);
extern void *fn_1_1C25C(void *alloc, u32 n, void *hint);
extern M784VEC *fn_1_1C2C0(M784VEC *v, s16 del);
extern void fn_1_1C34C(M784VEC *vp);
extern void fn_1_1C3A8(M784VEC *qv, M784QENT *first, M784QENT *last, u8 *a);
extern void fn_1_1C528(M784VEC *v, M784QENT *pos, u32 n, M784QENT *val);
extern void fn_1_1CC2C(M784VEC *qv);
extern void fn_1_1CCB0(M784VEC *qv, M784QENT *ent);
extern void *fn_1_1CD44(M784PQ *v, u8 *cmp, M784PQ *src);
extern void fn_1_1CE28(M784QENT *first, M784QENT *last, u8 *cmp);
extern void fn_1_1CF50(M784QENT *first, M784QENT *last, u8 *cmp);
extern void fn_1_1D074(M784QENT *first, M784QENT *last, u8 *cmp);
extern void fn_1_1D1FC(M784QENT *first, s32 len, s32 hole, M784QENT *val, u8 *cmp);
extern void *fn_1_1D2E8(s32 size, void *p);
extern void fn_1_1D2F0(char *msg);
extern void *fn_1_1D32C(M784OBJ *thisP, s32 type);
extern void *fn_1_1D408(void *obj, s16 del);
extern void fn_1_1D7B0(M784REG *reg, M784OBJ *obj);
extern void fn_1_1D898(void *obj);
extern void fn_1_1DBE8(s32 key, void (*fn)(void));
extern void fn_1_1DCF0(s32 key, void (*fn)(void));
extern s32 fn_1_1DE84(s32 key);
extern void fn_1_1DF78(s32 key, M784INTVEC *out);
extern void fn_1_1E224(REGNODE **out, REGMAP *m, s32 *key);
extern SPRPAIR_r15 *fn_1_1E330(SPRCACHE_r15 *m, s32 *key);
extern void fn_1_1E44(M784CHROBJ_r4 *o, s32 slot);
extern u8 fn_1_1E458(REGMAP *m, s32 *key);
extern SPRNODE_r15 *fn_1_1E59C(SPRNODE_r15 **out, SPRCACHE_r15 *m, s32 *key);
extern void fn_1_1E6A8(SPRCACHE *m, SPRNODE *n);
extern f32 fn_1_1EB0(f32 x);
extern REGINS *fn_1_1EB14(REGINS *out, REGMAP *m, REGPAIR *pair);
extern void fn_1_1EC68(REGMAP *m, u8 *cmp, u8 *cmp2);
extern void fn_1_1ECA8(SPRCACHE *m, SPRNODE *n);
extern REGINS_r15 *fn_1_1F114(REGINS_r15 *out, SPRCACHE_r15 *m, SPRPAIR_r15 *pair);
extern void fn_1_1F268(REGMAP *m, u8 *a, u8 *b);
extern REGNODE *fn_1_1F2A8(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
extern REGNODE *fn_1_1F410(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
extern void fn_1_1F578(REGMAP *m, REGNODE **it);
extern void fn_1_1F710(LNODE *list, void (*fn)(void *obj));
extern void *fn_1_1F8C0(M784HOOK *thisP);
extern void *fn_1_1F914(M784HOOK *thisP, s16 del);
extern void fn_1_1F988(HU3D_MODEL *model, Mtx *mtx);
extern void fn_1_1FE5C(void **dl);
extern void fn_1_1FF60(M739SVEC *v, M739DLENTRY *pos, u32 n, M739DLENTRY *val);
extern M739VECV *fn_1_206AC(M739VECV *v, s16 del);
extern void fn_1_20738(M739SVEC *v);
extern u8 *fn_1_20EF0(u8 *thisP);
extern u8 **fn_1_210FC(u8 **out, u8 *list, u8 **first, u8 **last);
extern void fn_1_21690(SPRCACHE *m, SPRNODE *n);
extern void fn_1_21C50(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern void fn_1_21C90(SPRCACHE *m, SPRNODE *n);
extern SPRNODE *fn_1_22290(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern SPRNODE *fn_1_223F8(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern void fn_1_226BC(LNODE *n);
extern void *fn_1_226C8(LNODE *n, s16 del);
extern void fn_1_2272C(LNODE *n);
extern void fn_1_22780(LNODE *n, LNODE *pos);
extern void fn_1_227B0(LNODE *thisP, LNODE *other);
extern LSN *fn_1_228F0(LSNCMP cmp, LSN *head);
extern LSN *fn_1_22F98(LSN *a);
extern LSN *fn_1_22FEC(LSNCMP cmp, LSN *a, LSN *b);
extern f32 fn_1_23BD4(f32 a, f32 b);
extern f32 fn_1_23C8C(f32 target, f32 cur, f32 maxStep);
extern void fn_1_23DF0(Vec *out, f32 *q, s32 axis);
extern void fn_1_24024(Quaternion *out, Vec *from, Vec *to);
extern void fn_1_24380(M784MODELREC *thisP);
extern M739MODEL *fn_1_24498(M739MODEL *m, s32 arg);
extern void fn_1_244DC(M739MODEL *m, s32 dataNum);
extern void *fn_1_2457C(M784MODELREC *thisP, void *fn);
extern s32 fn_1_24618(s32 n);
extern M784MODELREC *fn_1_24684(M784MODELREC *thisP, s32 charNo, s32 kind);
extern s16 fn_1_248FC(M784MODELREC *thisP, s16 id);
extern void fn_1_24944(M784MODELREC *thisP, s32 attr);
extern void fn_1_2497C(M739MODEL *m, u32 attr);
extern void fn_1_24A64(M739MODEL *m, Vec *v);
extern void fn_1_24B84(M739MODEL *m, f32 y);
extern f32 fn_1_24BD4(M784MODELREC *thisP);
extern void fn_1_24CD8(M784MODELREC *thisP, s16 layer);
extern void fn_1_24D10(M784MODELREC *thisP, u16 bit);
extern void fn_1_24E84(M784MODELREC *thisP, void *p);
extern void fn_1_24EC4(M739MODEL *m, Mtx mtx);
extern void fn_1_25220(M784MODELREC *thisP, M784VEC *out, M784VEC *names);
extern void fn_1_25868(M739MODEL *m, f32 time);
extern f32 fn_1_25918(M784MODELREC *thisP);
extern f32 fn_1_25A04(M784MODELREC *thisP);
extern f32 fn_1_25A6C(M739MODEL *m);
extern void fn_1_25AA0(M784MODELREC *thisP, f32 speed, u8 inFrames);
extern u8 fn_1_25C48(M784MODELREC *thisP);
extern void **fn_1_25FA8(M784VEC *v, void **it);
extern s32 fn_1_26784(s32 *p, s32 v);
extern s16 fn_1_26798(M739MODEL2 *c, u32 key);
extern void fn_1_26914(M739VECV *v, M739MOTENT *pos, u32 n, M739MOTENT *val);
extern M739VECV *fn_1_26F4C(M739VECV *v, s16 del);
extern void fn_1_26FD8(M739VECV *v);
extern M739TRACKNODE *fn_1_27120(M739TRACKNODE *n, s16 del);
extern M739ATTNODE **fn_1_27508(M739ATTNODE **out, M739ATTMAP *m, MtxPtr *key);
extern void fn_1_2760C(SPRCACHE *m, SPRNODE *n);
extern void fn_1_27A78(RMAP *s, RNODE **it);
extern M739ATTINS *fn_1_27BB4(M739ATTINS *out, M739ATTMAP *m, M739ATTPAIR *pair);
extern void fn_1_27D00(SPRCACHE *m, u8 *cmp, u8 *cmp2);
extern SPRNODE *fn_1_27D40(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
extern M739STRING *fn_1_27EA8(M739STRING *s, s16 del);
extern M739STRING *fn_1_27F84(M739STRING *s, char *str, void *alloc);
extern void fn_1_2802C(M739STRING *s, char *first, char *last, void *alloc, u8 *a);
extern void fn_1_281D4(M784MT *r, u32 seed);
extern u32 fn_1_2840C(M784MT *r);
extern u32 fn_1_28598(M784MT *r);
extern f32 fn_1_28730(M784MT *r);
extern f64 fn_1_28C8C(M784MT *r);
extern f32 fn_1_29004(M784MT *r);
extern void fn_1_29258(M783PLANE *pl, Vec *dir, Vec *pt);
extern void fn_1_29374(M784CHROBJ *o, s32 slot);
extern s32 fn_1_2941C(void *p);
extern void fn_1_2A30C(M784S16VEC *v, u32 n, u16 *valp);
extern void fn_1_2A408(M784S16VEC *v, u16 *pos, u32 n, u16 *val);
extern f32 fn_1_2A8CC(f32 a, f32 b);
extern Vec *fn_1_2B38C(const Vec *dir, Vec *up);
extern f32 fn_1_2B428(Vec *out, Vec *dir, Vec *target, f32 extent, f32 fov);
extern void fn_1_2C774(M781INTVEC *v, s32 *pos, M781IT *first, M781IT *last, u8 *tag);
extern void fn_1_2CC6C(M781INTVEC *v, s32 *pos, M781IT *first, M781IT *last, u8 *tag);
extern M781INTVEC *fn_1_2D164(M781INTVEC *v, M781INTVEC *src);
extern void fn_1_2D1E0(M781INTVEC *v, s32 *first, s32 *last, u8 *tag);
extern void *fn_1_2D9EC(void **obj, s16 del);
extern CTHREAD *fn_1_2DBD8(CTHREAD *t, void *(*volatile func)(THREADOBJ_r17 *), THREADOBJ_r17 *volatile arg, u32 volatile stackSize, s32 volatile prio, u16 volatile attr);
extern void fn_1_2DCDC(CTHREAD *volatile t, void *(*volatile func)(THREADOBJ_r17 *), THREADOBJ_r17 *volatile arg, u32 *stack, s32 stackWords, s32 volatile prio, u16 volatile attr);
extern CTHREAD *fn_1_2DDA0(CTHREAD *t, s16 del);
extern s32 fn_1_2DEB8(CTHREAD *t);
extern s32 fn_1_2DF58(u32 *p, s32 mode);
extern void fn_1_2DFCC(u32 *stack, s32 words);
extern MGTIMER **fn_1_2E0B0(MGTIMER **thisP, s16 volatile del);
extern void fn_1_415C(void *alloc, void *p, s32 n);
extern void fn_1_4184(void *alloc, void *p);
extern M739FSMPAIR *fn_1_4204(M739FSMMAP *m, s32 *key);
extern SPRNODE *fn_1_436C(SPRNODE **out, SPRCACHE *m, s32 *key);
extern void fn_1_4478(SPRCACHE *m, SPRNODE *n);
extern void *fn_1_48D8(SPRCACHE *m);
extern void *fn_1_48E0(void *a);
extern M739FSMNODE *fn_1_4924(M739FSMMAP *m, M739FSMNODE *parent, u8 left, u8 upd, M739FSMPAIR *pair);
extern void fn_1_4AD4(SPRNODE *x, SPRNODE *root);
extern void fn_1_4F14(SPRNODE *x, SPRNODE **root);
extern void fn_1_4FDC(SPRNODE *x, SPRNODE **root);
extern void fn_1_5128(void *a);
extern void fn_1_512C(void *a);
extern u8 **fn_1_89A8(u8 **out, u8 *list, u8 **first, u8 **last);
extern u8 **fn_1_9F24(u8 **out, u8 *list, u8 **first, u8 **last);
extern void fn_1_A244(u8 *thisP);
extern void fn_1_AC90(M783RAMP *r, s32 total, f32 a, f32 b);
extern f32 fn_1_B69C(Vec *in, Vec *out, f32 max);
extern M739VECV *fn_1_C278(M739VECV *v, s16 del);
extern M739VECV *fn_1_C304(M739VECV *v, s16 del);
extern void fn_1_C390(M739MODELVEC *v);
extern void fn_1_C404(M739BIRDVEC *v);
extern void fn_1_D288(void);
extern void fn_1_D358(void);
extern void fn_1_DEDC(SPRCACHE *m, SPRNODE *n);
extern M739FSMNODE *fn_1_E388(M739FSMMAP *m, M739FSMNODE *parent, u8 left, u8 upd, M739FSMPAIR *pair);
extern void fn_1_E77C_h3(M739RACER *r);
extern void fn_1_ED48(s32 *first, s32 *last);
extern void fn_1_EFAC(s32 *a, s32 *b, s32 *c);
extern s32 *fn_1_F09C(s32 *first, s32 *last, M783CMP *cmp);
extern s32 *fn_1_F3C8(s32 *first, s32 *last, M783CMP *cmp);
extern void fn_1_F7B0(s32 *first, s32 *last);
extern HU3D_CAMERA *fn_1_F850(u16 mask);
extern M784SNDVIEW *fn_1_F8B4(u16 mask);
extern s32 fn_1_FA6C(f32 dist);
extern s16 fn_1_FB60(f32 *x, s32 *range);
extern void fn_1_FCD0(u16 mask, s32 lo, s32 hi, f32 aspect);
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_10;
extern s32 lbl_1_bss_118;
extern s8 lbl_1_bss_11C;
extern SPRCACHE *lbl_1_bss_120;
extern OPHEAP *lbl_1_bss_128;
extern struct M783BitNode_s *lbl_1_bss_130;
extern void *lbl_1_bss_138;
extern void *lbl_1_bss_13C;
extern s32 lbl_1_bss_14;
extern u8 lbl_1_bss_140;
extern s32 lbl_1_bss_148;
extern s32 lbl_1_bss_14C;
extern s32 lbl_1_bss_150;
extern u8 lbl_1_bss_154;
extern u8 lbl_1_bss_155;
extern u8 lbl_1_bss_158;
extern u8 lbl_1_bss_159;
extern M784MT lbl_1_bss_160;
extern s32 lbl_1_bss_18;
extern f32 lbl_1_bss_20;
extern u8 lbl_1_bss_24;
extern s32 lbl_1_bss_4;
extern u8 *lbl_1_bss_68;
extern void *lbl_1_bss_6C;
extern M784REG *lbl_1_bss_78;
extern s32 lbl_1_bss_8;
extern f32 lbl_1_bss_80;
extern f32 lbl_1_bss_84;
extern f32 lbl_1_bss_88;
extern f32 lbl_1_bss_8C;
extern f32 lbl_1_bss_90;
extern f32 lbl_1_bss_94;
extern f32 lbl_1_bss_98;
extern f32 lbl_1_bss_9C;
extern u8 lbl_1_bss_A0;
extern u8 lbl_1_bss_B38;
extern GAMESHELL *lbl_1_bss_C;
extern u8 lbl_1_bss_DC;
extern f32 lbl_1_bss_E0;
extern f32 lbl_1_bss_E4;
extern char lbl_1_data_10EC[];
extern char lbl_1_data_1114[];
extern char lbl_1_data_1131[];
extern char lbl_1_data_1150[];
extern void *lbl_1_data_1188;
extern u8 lbl_1_data_1198;
extern u8 lbl_1_data_11A8;
extern u8 lbl_1_data_11A9;
extern u8 lbl_1_data_11AA;
extern u8 lbl_1_data_11AB;
extern char lbl_1_data_11AC[];
extern char lbl_1_data_11C1[];
extern char lbl_1_data_11DB[];
extern char lbl_1_data_11F6[];
extern u8 lbl_1_data_1218[];
extern M784DELEGATE lbl_1_data_1228;
extern u8 lbl_1_data_1234;
extern u8 lbl_1_data_1235;
extern u8 lbl_1_data_1236;
extern u8 lbl_1_data_1237;
extern char lbl_1_data_1255[];
extern char lbl_1_data_126F[];
extern void *lbl_1_data_1290[];
extern s32 lbl_1_data_12A0; /* the int 0 that std::fill takes by reference */
extern u32 lbl_1_data_12A4;
extern u8 lbl_1_data_12E0;
extern u8 lbl_1_data_12E1;
extern u8 lbl_1_data_12E2;
extern u8 lbl_1_data_12E3;
extern u8 lbl_1_data_12E4[0x1C];
extern char lbl_1_data_12FE[];
extern GAMESHELLVTBL lbl_1_data_1320;
extern char lbl_1_data_1388[];
extern char lbl_1_data_13A5[];
extern u8 lbl_1_data_13C0;
extern u8 lbl_1_data_13C1;
extern char lbl_1_data_13E4;
extern char lbl_1_data_13E5[];
extern char lbl_1_data_13FF[];
extern u8 lbl_1_data_1420;
extern u16 lbl_1_data_1422;
extern char lbl_1_data_1424[];
extern char lbl_1_data_1439[];
extern char lbl_1_data_1453[];
extern u8 lbl_1_data_1484[0x1D];
extern u8 lbl_1_data_14A1[0x1A];
extern u8 lbl_1_data_14BB[0x1D];
extern void *lbl_1_data_14D8[];
extern char lbl_1_data_14E8[];
extern char lbl_1_data_14F3[];
extern char lbl_1_data_150C[];
extern char lbl_1_data_1549[];
extern u8 lbl_1_data_164[0x1D];
extern u8 lbl_1_data_181[0x1A];
extern u8 lbl_1_data_1E8[0x1C];
extern u8 lbl_1_data_230[0x1C];
extern u8 lbl_1_data_268[];
extern M784SNDVIEW lbl_1_data_378[16];
extern M784RANGE lbl_1_data_438;
extern char lbl_1_data_448[];
extern char lbl_1_data_463[];
extern char lbl_1_data_4A8[];
extern char lbl_1_data_4BD[];
extern char lbl_1_data_4D7[];
extern char lbl_1_data_4F4[];
extern char lbl_1_data_550[];
extern char *lbl_1_data_DDC[];
extern u8 lbl_1_data_E8[];
extern s32 lbl_1_rodata_10;
extern f64 lbl_1_rodata_338;
extern GXVtxDescList lbl_1_rodata_424[];
extern GXVtxAttrFmtList lbl_1_rodata_43C[];
extern s8 lbl_1_rodata_480[];
extern u8 lbl_1_rodata_4C0[];
extern u8 lbl_1_rodata_4E0[];
extern f32 lbl_1_rodata_524;
extern f32 lbl_1_rodata_528;
extern f32 lbl_1_rodata_52C;
extern f32 lbl_1_rodata_530;
extern f64 lbl_1_rodata_78;
extern s32 lbl_1_rodata_7B8;
extern f32 lbl_1_rodata_850;
extern f32 lbl_1_rodata_854;
extern f32 lbl_1_rodata_858;
extern f32 lbl_1_rodata_89C;
extern f32 lbl_1_rodata_8A0;
extern f64 lbl_1_rodata_8A8;
extern f32 lbl_1_rodata_8B0;
extern f32 lbl_1_rodata_8B4;
extern f32 lbl_1_rodata_8B8;
extern f32 lbl_1_rodata_8BC;
extern f32 lbl_1_rodata_8C0;
extern f32 lbl_1_rodata_8C4;
extern f32 lbl_1_rodata_8C8;
extern f32 lbl_1_rodata_8D0;
extern f32 lbl_1_rodata_8D8;
extern f32 lbl_1_rodata_8DC;
extern f32 lbl_1_rodata_920;
extern f32 lbl_1_rodata_998;
extern f32 lbl_1_rodata_C48;
extern u32 lbl_1_rodata_CF8[4];
extern u32 lbl_1_rodata_D08[2];
extern u32 lbl_1_rodata_C88[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */
extern f32 lbl_1_rodata_DA0;
extern f32 lbl_1_rodata_DA4;
extern f64 lbl_1_rodata_DA8;
extern f32 lbl_1_rodata_DB0;
extern f64 lbl_1_rodata_DB8;
extern f32 lbl_1_rodata_DC0;
extern f64 lbl_1_rodata_DD0;
extern f32 lbl_1_rodata_E18;
extern f32 lbl_1_rodata_E1C;
extern f32 lbl_1_rodata_E20;
extern f32 lbl_1_rodata_E24;
extern f32 lbl_1_rodata_E28;

/* helpers */
static GAMESHELL *ShellGet(void)
{
    return lbl_1_bss_C;
}

static f32 M784_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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

static f32 M784_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M784_Min2(f32 a, f32 b)
{
    return M784_Min1(a, b);
}

static f32 M784_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M784_Max2(f32 a, f32 b)
{
    return M784_Max1(a, b);
}

static f32 M784_Clamp01(f32 x)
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
static Vec *M784_VecDtor(Vec *x)
{
    return x;
}

static M784MOTENT *M784_MotDtor(M784MOTENT *x)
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

static u8 FnLessR(u8 *self, M784FUNCTOR **a, M784FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

static M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M784QENT *a, M784QENT *b)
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

static s32 M784_ChrIsCom(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}

static s32 M784_ChrPad(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}

static u16 *S16V_Begin(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

static u8 M783_Lt0(s32 *a, s32 *b)
{
    u8 r = *a < *b;

    return r;
}

static u8 M783_Lt1(M783CMP *c, s32 *a)
{
    return M783_Lt0(a, c->piv);
}

static u8 M783_Gt0(s32 *a, s32 *b)
{
    u8 r = *a < *b;

    return r;
}

static u8 M783_Gt1(M783CMP *c, s32 *a)
{
    u8 r = M783_Gt0(c->piv, a);

    return r;
}

/* for_each: calls f on every element (f is passed and returned by value, hence the copies). */
static void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}

/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */

static Vec *M739_VecDtor(Vec *x)
{
    return x;
}

static M739MOTENT *M739_MotDtor2(M739MOTENT *x)
{
    return x;
}

/* Calls a pointer to member function (__ptmf_scall). */
static void M739Ptmf_Call(void *obj, M739PTMF *f)
{
    u8 *self = (u8 *)obj + f->delta;
    void (*fn)(void *);

    if (f->vtOff < 0) {
        fn = (void (*)(void *))f->fn;
    } else {
        fn = *(void (**)(void *))(*(u8 **)(self + (s32)f->fn) + f->vtOff);
    }
    fn(self);
}

static SPRNODE_r15 **SprRoot_r15(SPRCACHE_r15 *m)
{
    return &m->root;
}

static SPRBNODE **SprBRoot(SPRBMAP *m)
{
    return &m->root;
}

/* Key comparator (std::less<int>). */
static u8 SprLess_r15(u8 *self, s32 *a, s32 *b)
{
    u8 *s2 = self;
    u8 *volatile s = s2;

    return *a < *b;
}

static u32 VecAllocMax(void)
{
    return M781_VEC_MAX;
}

static u32 VecMaxSize2(M781INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M781INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M781INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M781INTVEC *vec)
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

static u8 ItEq(SPRNODE_r15 **a, SPRNODE_r15 **b)
{
    u8 e = *a == *b;

    return e;
}

static u8 ItNe(SPRNODE_r15 **a, SPRNODE_r15 **b)
{
    return !ItEq(a, b);
}

/* functions */
void ObjectSetup(void);
void GameShell_InitTimes(void);
void fn_1_194(s32 cam, s32 layer, void *tex);
void fn_1_1C0(s32 cam, s32 layer, void *tex);
void fn_1_121C(void);
void fn_1_1684(void);
CTRLHOLDER *fn_1_171C(CTRLHOLDER *thisP, s16 del);
void fn_1_1844(void *p);
void *fn_1_1870(void **p, s16 del);
CTRLHOLDER *fn_1_18C8(CTRLHOLDER *thisP, s16 del);
CTRLHOLDER *fn_1_1944(CTRLHOLDER *thisP, s16 del);
CTRLHOLDER *fn_1_19C0(CTRLHOLDER *thisP, s16 del);
CTRLHOLDER *fn_1_1AD0(CTRLHOLDER *thisP, s16 del);
M784MODELREC *fn_1_1E58(M784MODELREC *thisP, s16 del);
void fn_1_1EC8(void);
#pragma cplusplus on
struct M722State_s; /* defined with C++ on (bool member): the tag must first be seen that way */
#pragma cplusplus reset
void fn_1_2984(struct M722State_s *S);
void fn_1_2B20(void);
void fn_1_2B24(void);
void fn_1_2D80(void);
void fn_1_2EBC(struct M722State_s *self);
void fn_1_30B0(void);
void fn_1_30B4(struct M722State_s *S);
void fn_1_3100(struct M722State_s *self);
void fn_1_3370(void);
void fn_1_3668(void);
M784INTVEC *fn_1_3738(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_37CC(M784INTVEC *thisP, s16 del);
void *fn_1_3FB8(struct M722State_s *self, s16 del);
void **fn_1_4084(void **p, s16 del);
SPRCACHE *fn_1_40D8(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_4188(SPRCACHE *m, s16 del);
void fn_1_48E4(SPRCACHE *m, u8 *cmp, u8 *cmp2);
M784INTVEC *fn_1_50A4(M784INTVEC *thisP, s16 del);
void fn_1_522C(M781ACC *thisP, Vec *v, f32 s);
M784INTVEC *fn_1_540C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_54A0(M784INTVEC *thisP, s16 del);
void fn_1_57B4(Vec *acc, M739SVEC *points, Vec *pos);
void fn_1_5A88(f32 deg, Vec *out);
void fn_1_5B8C(M739HEADING *h, f32 dt);
void fn_1_5E08(M739HEADING *h, M739MODEL *m);
M784MODELREC *fn_1_6344(M784MODELREC *r, s16 del);
void fn_1_6C50(void);
f64 fn_1_6C98(f64 sec);
void fn_1_6CAC(void);
void fn_1_6E98(M739SVEC *out);
void *fn_1_751C(void *obj, s16 del);
void fn_1_7C14(void);
f32 fn_1_7C78(f32 x);
u8 *fn_1_8000(M702LIST *thisP, s16 del);
u8 *fn_1_8098(u8 *thisP, s16 del);
u8 *fn_1_8920(u8 *thisP, s16 del);
u8 **fn_1_8A84(u8 **out, u8 *list, u8 **it);
s32 fn_1_8B0C(M702PARTNODE **volatile out, M702LIST *list, M702PARTNODE **volatile pos, M702PART *val);
void fn_1_8CB8(u8 *thisP);
void fn_1_8CEC(void);
M784VIEW *fn_1_8D38(M784VIEW *thisP, s16 del);
M735BUFOWNER *fn_1_8E14(M735BUFOWNER *thisP, s16 del);
u8 *fn_1_9308(M702LIST *thisP, s16 del);
u8 *fn_1_93A0(u8 *thisP, s16 del);
void fn_1_9D04(void *thisP);
void fn_1_9E70(void *thisP);
u8 *fn_1_9E9C(u8 *thisP, s16 del);
u8 **fn_1_A000(u8 **out, u8 *list, u8 **it);
s32 fn_1_A088(M702PARTNODE **volatile out, M702LIST *list, M702PARTNODE **volatile pos, M702PART *val);
M784VIEW *fn_1_A2F0(M784VIEW *thisP, s16 del);
M735BUFOWNER *fn_1_A34C(M735BUFOWNER *thisP, s16 del);
void fn_1_A5F0(M781SMOBJ *thisP, f32 sec, f32 ang);
f32 fn_1_AB14(f32 t);
f32 fn_1_AB6C(M783RAMP *r);
void fn_1_AC4C(M783RAMP *r, f32 volatile to, s32 volatile total);
void *fn_1_B480(M784VEC *v, s16 del);
void *fn_1_B4E0(M784VEC *v, s16 del);
void *fn_1_B538(M784VEC *v, s16 del);
void *fn_1_B598(M784VEC *v, s16 del);
M739FLOCK *fn_1_B5F0(M739FLOCK *f, s16 del);
void fn_1_B780(M739FLOCK *f);
void fn_1_BFC0(M739MODELVEC *v, u32 n, M739MODEL *value);
void fn_1_C100(M739BIRDVEC *v, u32 n, M739BIRD *value);
void fn_1_C460(void);
SPRCACHE *fn_1_C994(SPRCACHE *m, s16 del);
void fn_1_D1E8(void);
void fn_1_D1EC(void);
void fn_1_D1F0(void);
void fn_1_D284(void);
SPRCACHE *fn_1_DBEC(SPRCACHE *m, s16 del);
M739FSMPAIR *fn_1_DC68(M739FSMMAP *m, s32 *key);
SPRNODE *fn_1_DDD0(SPRNODE **out, SPRCACHE *m, s32 *key);
void *fn_1_E33C(SPRCACHE *m);
void *fn_1_E344(void *a);
void fn_1_E348(SPRCACHE *m, u8 *cmp, u8 *cmp2);
void **fn_1_E554(void **p, s16 del);
void fn_1_E5A8(void *alloc, void *p, s32 n);
void fn_1_E5D0(void *alloc, void *p);
void fn_1_E5D4(void *a);
void fn_1_E5D8(void *a);
void fn_1_E944(s32 *arr, s32 n);
void fn_1_E9F8(s32 *out);
void fn_1_EBB0(s32 *out);
void fn_1_EC8C(s32 *out);
f32 fn_1_F918(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view);
s32 fn_1_FC50(s32 id);
void fn_1_FC78(s32 id);
void fn_1_FCA0(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_FCCC(void);
void fn_1_FD30(s32 layout);
s32 fn_1_10158(u16 mask, Vec *pos);
s16 fn_1_102DC(u16 mask, Vec *pos);
void fn_1_10574(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_10954(u16 mask, s32 id, Vec *pos);
void fn_1_10C14(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_112D4(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_116D4(u16 mask, s32 id, Vec *pos);
void fn_1_119A4(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_11C64(u16 mask, s32 id, Vec *pos);
void fn_1_11E04(u16 mask, s32 charNo, Vec *pos);
void fn_1_11F9C(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_123E8(s32 id, s16 pitch);
void fn_1_12420(void);
SPRCACHE *fn_1_124A0(SPRCACHE *m, s16 del);
void fn_1_12524(void);
ANIMDATA *fn_1_125C0(s32 id);
void fn_1_12680(void);
void fn_1_12700(void);
void fn_1_1279C(s32 *ids, s32 count);
ANIMDATA *fn_1_1288C(s32 id);
void fn_1_12968(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_12AB0(SPRCACHE *m, s16 del);
void *fn_1_131C0(SPRCACHE *m);
void *fn_1_131C8(void *a);
M784VIEW *fn_1_13374(M784VIEW *thisP, s16 del);
void fn_1_133D0(void *a);
void fn_1_133D4(void *a);
void fn_1_133D8(void *alloc, void *p, s32 n);
void fn_1_13400(void *alloc, void *p);
void *fn_1_13404(s32 size);
void fn_1_13488(void);
u8 fn_1_13554(M784DELEGATE *m);
u8 fn_1_13584(M784DELEGATE *a, M784DELEGATE *b);
M784DELEGATE *fn_1_13678(s32 adj, M784DELEGATE *src, M784DELEGATE *dst);
void fn_1_13948(OPHEAP *h, void *p);
void *fn_1_13AE8(OPHEAP *h, u32 n);
void fn_1_13BA8(M784LOOK *look, f32 pitch, f32 yaw);
void fn_1_13C6C(M784LOOK *look, f32 pitch);
void fn_1_13EC4(M784LOOK *look, f32 roll);
void fn_1_13F30(M784LOOK *look);
void fn_1_14034(M784LOOK *look, Mtx m);
void fn_1_14088(M784LOOK *look, Vec *v);
void fn_1_141D8(M784LOOK *look, Vec *pos);
void fn_1_14244(M784LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_142FC(M784CAMENT *e, u16 bit);
void fn_1_1433C(M784CAMENT *e, u16 bit);
void fn_1_1437C(M784LOOK *look);
M784SOLVE *fn_1_14480(M784SOLVE *s, s16 del);
M784INTVEC *fn_1_1454C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_145E0(M784INTVEC *thisP, s16 del);
f32 fn_1_1466C(M784LOOK *look, void *b, void *target);
M781INTVEC *fn_1_147A8(M781INTVEC *thisP, s16 del);
M784INTVEC *fn_1_1483C(M784INTVEC *thisP, s16 del);
void fn_1_15444(M781VPORT *vp);
void fn_1_154D8(M784VPORT *v, u16 bit);
void fn_1_15550(M784VPORT *v, u16 bit);
void *fn_1_155A8(M784VEC *v, s16 del);
void *fn_1_15608(M784VEC *v, s16 del);
M783BITNODE *fn_1_161A4(M783BITNODE *n, s32 v);
M783BITNODE *fn_1_1621C(M783BITNODE *n, M783BITNODE *o);
M783BITNODE *fn_1_16260(M783BITNODE *n, Vec *p, s32 v);
M783BITNODE *fn_1_162F4(M783BITNODE *n, Vec *p, s32 v);
void fn_1_163F8(M783BITNODE *n, M783BITNODE *o);
void fn_1_1641C(Vec *dst, Vec *src);
void fn_1_1648C(M783INTVEC *vec, s32 id);
void fn_1_16668(M783BITA *obj, u32 val);
void fn_1_16678(M783BITA *obj);
void fn_1_1668C(M783BITA *obj);
void fn_1_166A0(M783BITA *obj);
void fn_1_166B4(M783BITA *obj);
M784CAMMOTION *fn_1_166C8(M784CAMMOTION *thisP, s32 dataNum, u16 bit);
void fn_1_1687C(M784CAMMOTION *thisP, u16 bit);
void fn_1_168D8(M784CAMMOTION *thisP);
f32 fn_1_16960(M784CAMMOTION *thisP);
void *fn_1_16AD4(M784VEC *v, s16 del);
void *fn_1_16B34(M784VEC *v, s16 del);
M784CHAR *fn_1_16B8C(M784CHAR *c);
void fn_1_16CF8(M784CHAR *c, s16 del, s32 id);
void fn_1_16D3C(M784CHAR *c, u32 key);
void fn_1_16DCC(M784CHAR *c, u32 *keys, s32 n);
void fn_1_17044(M784CHAR *c, u32 key, u16 attr);
void fn_1_17080(M784CHAR *c, f32 time);
f32 fn_1_170BC(M784CHAR *c);
f32 fn_1_17128(M784CHAR *c);
s32 fn_1_171A0(M784CHAR *c);
void fn_1_171DC(M784CHAR *c, u32 key);
void fn_1_17230(M784CHAR *c);
void fn_1_17278(M784CHAR *c);
void fn_1_17C00(void);
void fn_1_17C04(void);
void *fn_1_17C08(void *p);
void fn_1_17C6C(void);
void fn_1_17C70(M784LOOK *dst, M784LOOK *src);
void *fn_1_17CD0(M722EVHUB *p);
void *fn_1_17D88(void *p, s16 del);
void *fn_1_17DF0(M784VEC *v, s16 del);
void *fn_1_17E50(M784VEC *v, s16 del);
SPRCACHE *fn_1_17EA8(SPRCACHE *m, s16 del);
u8 *fn_1_17F2C(u8 *p, s16 del);
EVPAIR *fn_1_18238(EVPAIR *p, s16 del);
void fn_1_182CC(EVMAP *m, M784FUNCTOR *f);
void *fn_1_1835C(void *self);
void *fn_1_18430(void *self, s16 del);
void EngineUpdateA(void);
void fn_1_1880C(M784EVMSG *msg, f32 delay);
void fn_1_18A88(void *p);
void *fn_1_18AA4(void *p, s16 del);
void fn_1_18B90(void *f, s32 key);
void fn_1_18BE4(s32 a, s32 b, s32 *c, f32 delay);
void SeqLog(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_19160(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_191DC(SPRCACHE *m, s16 del);
M784VIEW *fn_1_1C004(M784VIEW *thisP, s16 del);
void *fn_1_1C060(void **thisP, s16 del);
void *fn_1_1D3B0(M784VEC *v, s16 del);
M784REG *fn_1_1D474(M784REG *thisP);
SPRCACHE *fn_1_1D500(SPRCACHE *m, s16 del);
void fn_1_1D8CC(M784REG *reg, REGPAIR *pair);
void EngineUpdateB(void);
LNODE *fn_1_1DDF8(s32 key);
SPRCACHE *fn_1_1E0A8(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1E124(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1E1A8(SPRCACHE *m, s16 del);
void *fn_1_1EB08(SPRCACHE *m);
void *fn_1_1EB10(void *a);
void *fn_1_1F108(SPRCACHE *m);
void *fn_1_1F110(void *a);
M784VIEW *fn_1_1F6B4(M784VIEW *thisP, s16 del);
void *fn_1_1F800(M784VEC *v, s16 del);
void fn_1_1F858(void *a);
void fn_1_1F85C(void *a);
void fn_1_1F860(void *a);
void fn_1_1F864(void *a);
void fn_1_1F868(void *alloc, void *p, s32 n);
void fn_1_1F890(void *alloc, void *p);
void fn_1_1F894(void *alloc, void *p, s32 n);
void fn_1_1F8BC(void *alloc, void *p);
void fn_1_1F9CC(void *obj, void *img, u16 w, u16 h, GXTexFmt fmt, GXTexWrapMode ws, GXTexWrapMode wt, s32 mips, GXAnisotropy aniso);
void fn_1_1FB2C(GXTexObj *obj, GXTexMapID id);
GXTexFmt fn_1_1FB5C(GXTexObj *obj);
void fn_1_1FB84(void);
M739DLCACHE *fn_1_1FB88(M739DLCACHE *c, u32 size);
void *fn_1_1FC2C(M784VEC *v, s16 del);
void *fn_1_1FC8C(M784VEC *v, s16 del);
M739DLCACHE *fn_1_1FCE4(M739DLCACHE *c, s16 del);
u8 fn_1_1FD64(M739DLCACHE *c, u32 key);
void fn_1_1FE90(M739DLCACHE *c);
void **fn_1_1FF0C(void **p, s16 del);
void fn_1_20794(void);
u8 *fn_1_20A6C(u8 *thisP, s16 del);
SPRCACHE *fn_1_20F44(SPRCACHE *m, s16 del);
u8 *fn_1_21074(u8 *thisP, s16 del);
s32 fn_1_211D8(M702PARTNODE **volatile out, M702LIST *list, M702PARTNODE **volatile pos, M702PART *val);
void fn_1_2134C(u8 *thisP);
SPRCACHE *fn_1_21380(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_213FC(SPRCACHE *m, s16 del);
SPRNODE *fn_1_21478(SPRNODE **out, SPRCACHE *m, s32 *key);
SPRNODE *fn_1_21584(SPRNODE **out, SPRCACHE *m, s32 *key);
void *fn_1_21AF0(SPRCACHE *m);
void *fn_1_21AF8(void *a);
EVINS *fn_1_21AFC(EVINS *out, EVMAP *m, EVPAIR *pair);
void *fn_1_220F0(SPRCACHE *m);
void *fn_1_220F8(void *a);
EVINS *fn_1_220FC(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_22250(SPRCACHE *m, u8 *cmp, u8 *cmp2);
M784VIEW *fn_1_22560(M784VIEW *thisP, s16 del);
M735BUFOWNER *fn_1_225BC(M735BUFOWNER *thisP, s16 del);
void fn_1_22654(void *a);
void fn_1_22658(void *a);
void fn_1_2265C(void *a);
void fn_1_22660(void *a);
void fn_1_22664(void *alloc, void *p, s32 n);
void fn_1_2268C(void *alloc, void *p);
void fn_1_22690(void *alloc, void *p, s32 n);
void fn_1_226B8(void *alloc, void *p);
void fn_1_22750(LNODE *n, LNODE *pos);
void fn_1_22838(LNODE *thisP, LSNCMP cmp);
GAMESHELL *GameShell_ctor(GAMESHELL *thisP);
void GameShell_StartActor(GAMESHELL *shell);
void GameShell_SetNoFade(void);
void GameShell_WinnerAdd(s32 player);
s32 GameShell_IsWinner(s32 player);
void GameShell_MesStart(void);
void GameShell_MesFinish(void);
s32 GameShell_MesDone(void);
void GameShell_ShowResult(void);
void GameShell_ShowRecord(s32 record);
void WipeFadeIn(void);
void GameShell_Finish(void);
void fn_1_23A30(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
M784VIEW *fn_1_23AF4(M784VIEW *thisP, s16 del);
void fn_1_23B50(void);
void fn_1_23BD0(void);
M784MODELREC *fn_1_243FC(M784MODELREC *thisP, void *data);
M784MODELREC *fn_1_24798(M784MODELREC *thisP, M784MODELREC *volatile src);
M784MODELREC *fn_1_24848(M784MODELREC *thisP, M784MODELREC *src);
u32 fn_1_249B4(M784MODELREC *thisP);
void fn_1_249E8(M784MODELREC *thisP, f32 *src);
Vec *fn_1_24AAC(M784MODELREC *thisP, Vec *v);
void fn_1_24AF4(M784MODELREC *thisP, Vec *v);
Vec *fn_1_24B3C(M784MODELREC *thisP, Vec *v);
void fn_1_24C10(M784MODELREC *thisP, Vec *v);
void fn_1_24CA0(M784MODELREC *thisP, f32 lvl);
u8 fn_1_24D48(M784MODELREC *thisP, u16 bit);
void fn_1_24D94(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_24DFC(M784MODELREC *thisP, u8 dynamicF);
void fn_1_24E40(M784MODELREC *thisP, Vec *v);
Mtx *fn_1_24EA4(M784MODELREC *thisP);
void fn_1_24F2C(M784MODELREC *thisP, char *objName, Mtx mtx);
M784NODE *fn_1_24F70(M784MODELREC *thisP, const char *name);
void fn_1_24FBC(M784MODELREC *thisP, M784VEC *out);
void fn_1_25068(M784MODELREC *thisP, M784VEC *out, char *name);
M784INTVEC *fn_1_25100(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_25194(M784INTVEC *thisP, s16 del);
void fn_1_2539C(M784MODELREC *thisP);
void fn_1_253CC(M784MODELREC *thisP, char *objName);
void fn_1_25430(M784MODELREC *thisP, char *objName);
void fn_1_25494(M784MODELREC *thisP);
void fn_1_254C4(M784MODELREC *thisP);
void fn_1_254F4(M784MODELREC *thisP, char *objName);
void fn_1_2552C(M784MODELREC *thisP);
void fn_1_2555C(M784MODELREC *thisP, char *objName);
void fn_1_255C0(M784MODELREC *thisP, char *objName);
void fn_1_25620(M784MODELREC *thisP, char *objName);
void fn_1_25680(M784MODELREC *thisP, char *objName);
void fn_1_25714(M784MODELREC *thisP, char *objName);
Vec *fn_1_257A8(M784MODELREC *thisP, char *objName, Vec *out);
void fn_1_257F8(M784MODELREC *thisP, f32 t);
void fn_1_25830(M784MODELREC *thisP, f32 t);
void fn_1_258A0(M784MODELREC *thisP, f32 start, f32 end);
f32 fn_1_2599C(M784MODELREC *thisP);
f32 fn_1_259D0(M784MODELREC *thisP);
f32 fn_1_25A38(M784MODELREC *thisP);
void fn_1_25BA8(M784MODELREC *thisP, f32 speed, u8 inFrames);
s32 fn_1_25CB0(M784MODELREC *thisP);
u8 fn_1_25DD8(M784MODELREC *thisP);
void fn_1_25E1C(M784MODELREC *thisP);
void fn_1_25E4C(M784MODELREC *thisP);
void fn_1_25E7C(M784MODELREC *thisP, char *objName, u32 attr);
void fn_1_25EBC(M784MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_25EFC(M784MODELREC *thisP);
void fn_1_25F2C(M784MODELREC *thisP, char *objName, s16 dst);
void fn_1_25F80(void);
void fn_1_25F94(void);
M739MODEL2 *fn_1_26038(M739MODEL2 *m, u32 id);
void *fn_1_260A4(M784VEC *v, s16 del);
void *fn_1_26104(M784VEC *v, s16 del);
void *fn_1_261C8(M739MODEL2 *m, s16 del);
void fn_1_26254(M739MODEL2 *c, u32 key);
void fn_1_262F0(M739MODEL2 *c, u32 *keys, s32 n);
void fn_1_263B4(M739MODEL2 *c, u32 key, s32 attr);
void fn_1_264A8(M739MODEL2 *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_265BC(M739MODEL2 *c, u32 key);
void fn_1_26634(M739MODEL2 *c, u32 key, u32 attr);
void fn_1_26704(M784CHAR *c, u32 key, u16 attr);
s32 fn_1_26740(M739MODEL2 *c);
M739TRACKNODE *fn_1_27034(M739TRACKNODE *n, s16 model, char *name);
SPRCACHE *fn_1_2709C(SPRCACHE *m, s16 del);
void fn_1_27214(M739TRACKNODE *n, MtxPtr target);
void fn_1_272A0(M739TRACKNODE *n, MtxPtr target);
void fn_1_27350(M739TRACKNODE *n);
void fn_1_273B8(M739TRACKNODE *n);
SPRCACHE *fn_1_2748C(SPRCACHE *m, s16 del);
void *fn_1_27A6C(SPRCACHE *m);
void *fn_1_27A74(void *a);
void fn_1_281A0(void *a);
void fn_1_281A4(void *a);
void fn_1_281A8(void *alloc, void *p, s32 n);
void fn_1_281D0(void *alloc, void *p);
void fn_1_28248(M784MT *r, u32 *key, u32 len);
f32 fn_1_288F4(M784MT *r);
f32 fn_1_28AB8(M784MT *r);
void fn_1_291D4(M783PLANE *pl, Vec *a, Vec *b, Vec *volatile c);
void *fn_1_292B4(void *p, s32 slot, s32 arg);
void *fn_1_2931C(void *p, s16 del);
s32 fn_1_2937C(void *p);
s32 fn_1_293E4(void *p);
s16 fn_1_29400(void *p);
void fn_1_29464(s32 *self, s32 type, s32 time);
s32 fn_1_29534(void);
M784INTVEC *fn_1_296EC(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_29780(M784INTVEC *thisP, s16 del);
u32 fn_1_2980C(void *p);
u16 fn_1_298BC(void *p);
u16 fn_1_2996C(void *p);
f32 fn_1_29A1C(void *p);
f32 fn_1_29AE4(void *p);
f32 fn_1_29BAC(void *p);
f32 fn_1_29C74(void *p);
f32 fn_1_29D3C(void *p);
f32 fn_1_29E04(void *p);
u8 fn_1_29ECC(void *p);
u8 fn_1_29F78(void *p);
u8 fn_1_2A024(void *p);
u16 fn_1_2A0D0(void *p);
u16 fn_1_2A17C(void *p);
void fn_1_2A278(u8 v);
M784INTVEC *fn_1_2A288(M784INTVEC *thisP, s16 del);
void RandSeed(u32 seed);
s32 RandNext(void);
s32 RandMod(s32 n);
f32 fn_1_2A86C(void);
f32 fn_1_2A894(f32 scale);
void fn_1_2A91C(void);
void fn_1_2B4CC(s16 camBit, Vec *dir, Vec *target, f32 extent, f32 range, f32 fovDeg);
void fn_1_2B9E4(M781SHADOW *s);
void fn_1_2B9F8(M781SHADOW *s);
void fn_1_2BA68(M781SHADOW *s, u8 *rgba);
void fn_1_2BB8C(M781SHADOW *s, f32 tpLvl);
void fn_1_2BBC8(M781SHADOW *s, Vec *dir);
void fn_1_2BBFC(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_2BD9C(M781SHADOW *s, s32 val, u16 mask);
void fn_1_2BE4C(M781SHADOW *s, s32 val, u16 mask);
void fn_1_2BF04(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_2BFB0(M781SHADOW *s, s32 val, u16 mask);
void fn_1_2C074(M781SHADOW *s, M781INTVEC *src, u16 mask);
void fn_1_2C214(M781SHADOW *s);
void fn_1_2C5F0(void);
void fn_1_2C5F4(M781PTR3 *thisP);
M781INTVEC *fn_1_2C624(M781INTVEC *thisP, s16 del);
void fn_1_2C6B8(M781PTR3 *thisP);
M784INTVEC *fn_1_2C6E8(M784INTVEC *thisP, s16 del);
s32 fn_1_2D37C(M783SPHERE2 *a, M783SPHERE2 *b);
s32 fn_1_2D424(M783SPHERE2 *a, M783SPHERE2 *b, f32 w, f32 k);
s32 fn_1_2D5F4(f32 *tOut, Vec *a0, M783SPHERE2 *a1, Vec *b0, M783SPHERE2 *b1);
OSPriority ThreadCurrentPriority(void);
THREADOBJ_r17 *fn_1_2D970(THREADOBJ_r17 *obj, u32 volatile stackSize);
u8 ThreadIsTerminated(THREADOBJ_r17 *obj);
s32 ThreadResume(THREADOBJ_r17 *obj, s32 arg);
CTHREAD *fn_1_2DC60(CTHREAD *t, void *(*volatile func)(THREADOBJ_r17 *), THREADOBJ_r17 *volatile arg, u32 *volatile stack, u32 volatile stackSize, s32 volatile prio, u16 volatile attr);
M783TIMER *fn_1_2E018(M783TIMER *t, s32 kind);
void fn_1_2E104(M783TIMER *t, s32 volatile maxTime, s32 volatile endTime, s32 volatile recordTime);
s32 fn_1_2E14C(M783TIMER *t);
void fn_1_2E17C(M783TIMER *t, f32 x, f32 y);
void fn_1_2E26C(M783TIMER *t, f32 *x, f32 *y);
void fn_1_2E2AC(M783TIMER *t, s32 offType);
void fn_1_2E330(M783TIMER *t);
void fn_1_2E360(M783TIMER *t);
void fn_1_2E38C(M783TIMER *t);
void fn_1_2E3BC(M783TIMER *t);
u8 fn_1_2E3F8(M783TIMER *t);
void fn_1_2E438(M783TIMER *t, s32 recordTime);
void fn_1_2E484(M783TIMER *t, u8 r, u8 g, u8 b);

/* ===== hand-written declarations (m722DLL) ===== */

extern void fn_800F6464(void); /* abort */
/* GX calls that gx.h does not declare. */
void GXSetVtxAttrFmtv(GXVtxFmt vtxfmt, GXVtxAttrFmtList *list);
void GXSetTevIndWarp(GXTevStageID tev_stage, GXIndTexStageID ind_stage, GXBool signed_offset, GXBool replace_mode, GXIndTexMtxID matrix_sel);

/* Opponent marker (size 0x5C, ctor fn_1_AD18, dtor fn_1_1798, vtable data_278): a motion model (M739MODEL2 head
   without its unk10), two models and a hit node. */
typedef struct M722Opp_s {
    /* 0x00 */ M784OBJ base;
    /* 0x10 */ M739MODEL m;
    /* 0x12 */ u8 pad12[2];
    /* 0x14 */ M739VECV motions; /* with m: the M739MODEL2 layout */
    /* 0x20 */ M784MODELREC mdlA;
    /* 0x22 */ M784MODELREC mdlB;
    /* 0x24 */ Vec prev;
    /* 0x30 */ Vec pos;
    /* 0x3C */ s32 count;
    /* 0x40 */ M783BITNODE node;
} M722OPP;

/* Game state (lbl_1_bss_4C). */
/* `over` is a C++ bool (its getter result is tested with a truncation), so the struct is declared with C++ on. */
#pragma cplusplus on
typedef struct M722State_s {
    /* 0x00 */ M784OBJ base;
    /* 0x10 */ M784CHROBJ *pl;
    /* 0x14 */ f32 enterTime; /* lbl_1_bss_20 when the current state was entered */
    /* 0x18 */ Vec pos18;
    /* 0x24 */ Vec cur;
    /* 0x30 */ Vec prev;
    /* 0x3C */ M783BITNODE node;
    /* 0x58 */ M739HEADING heading;
    /* 0x84 */ Vec scale;
    /* 0x90 */ f32 unk90;
    /* 0x94 */ f32 unk94;
    /* 0x98 */ f32 unk98;
    /* 0x9C */ bool over; /* round-over flag polled by Game_Run */
    /* 0xA0 */ s32 unkA0;
    /* 0xA4 */ s32 unkA4;
    /* 0xA8 */ s32 unkA8;
    /* 0xAC */ M739FSMMAP fsm;
    /* 0xBC */ s32 state;
    /* 0xC0 */ s32 unkC0;
    /* 0xC4 */ void *com; /* owned, OpDelete in the dtor */
} M722STATE;
#pragma cplusplus reset

/* Opponent AI controller (size 0x164, ctor fn_1_C494, dtor fn_1_CCA0, vtable data_32C). `ready` is a C++ bool
   (a stored compare is not truncated), so the struct is declared with C++ on. */
#pragma cplusplus on
typedef struct M722Ai_s {
    /* 0x000 */ M784OBJ base;
    /* 0x010 */ Vec pos; /* with radius: an M783SPHERE2 */
    /* 0x01C */ f32 radius;
    /* 0x020 */ Vec prev;
    /* 0x02C */ Vec vel;
    /* 0x038 */ Vec start;
    /* 0x044 */ f32 unk44;
    /* 0x048 */ f32 unk48;
    /* 0x04C */ f32 unk4C;
    /* 0x050 */ f32 unk50;
    /* 0x054 */ f32 unk54;
    /* 0x058 */ bool ready;
    /* 0x05C */ void *helper; /* owned 0x1C object (fn_1_E63C) */
    /* 0x060 */ M783RAMP ramp;
    /* 0x074 */ M784CHROBJ *pl;
    /* 0x078 */ M783BITNODE node;
    /* 0x094 */ M784MODELREC *mA;
    /* 0x098 */ M784MODELREC *mB;
    /* 0x09C */ M784MODELREC *mC;
    /* 0x0A0 */ M739TRACKNODE trackA;
    /* 0x0F4 */ M739TRACKNODE trackB;
    /* 0x148 */ M739FSMMAP fsm;
    /* 0x158 */ s32 state;
    /* 0x15C */ s32 unk15C;
    /* 0x160 */ f32 enterTime;
} M722AI;
#pragma cplusplus reset
void *fn_1_CCA0(M722AI *self, s16 del);

/* AI helper (size 0x1C, fn_1_E63C): back pointer to its M722AI, then a timer. */
typedef struct M722AiHelper_s {
    /* 0x00 */ struct M722Ai_s *owner;
    /* 0x04 */ u8 pad4[0xC];
    /* 0x10 */ s32 level;
    /* 0x14 */ s32 count;
    /* 0x18 */ f32 wait;
} M722AIHELPER;

/* Derived game object (size 0x370): shell at +0, thread at +0x30, MgTimer wrapper at +0x36C. */
typedef struct M722Game_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30];
    /* 0x368 */ u8 *root; /* the root object (size 0x118, ctor fn_1_2DC) */
    /* 0x36C */ M783TIMER timer;
} M722GAME;

extern M722STATE *lbl_1_bss_4C;
extern s32 lbl_1_bss_28[4];
extern u8 *lbl_1_bss_38;
extern void *lbl_1_bss_50[3];
extern u8 lbl_1_bss_25;
extern void fn_1_A874(u8 *obj, f32 sec);
void Game_Run(M722GAME *game);

/* batch 1 */
typedef struct M722Hyst_s {
    /* 0x00 */ u8 unk0[0xA4];
    /* 0xA4 */ u8 on;
} M722HYST;

typedef struct M722Lerp_s {
    /* 0x00 */ u8 unk0[0x24];
    /* 0x24 */ Vec cur;
    /* 0x30 */ Vec target;
} M722LERP;

extern f32 lbl_1_bss_110;
extern f32 lbl_1_rodata_718;
extern f32 lbl_1_rodata_38;
extern f32 lbl_1_rodata_130;
extern f32 lbl_1_rodata_134;
extern f32 lbl_1_rodata_118;
extern f32 lbl_1_rodata_BC;
extern f32 lbl_1_rodata_C0;
extern u8 lbl_1_rodata_17C[];
extern u8 lbl_1_rodata_248[], lbl_1_rodata_260[], lbl_1_rodata_278[];
extern u8 lbl_1_rodata_188[];
extern s32 lbl_1_rodata_90[];
extern M739PTMF lbl_1_data_44, lbl_1_data_50, lbl_1_data_5C, lbl_1_data_68, lbl_1_data_74, lbl_1_data_80, lbl_1_data_8C, lbl_1_data_98, lbl_1_data_A4, lbl_1_data_B0, lbl_1_data_BC, lbl_1_data_C8;
extern char lbl_1_data_D4[], lbl_1_data_D9[], lbl_1_data_DE[], lbl_1_data_E2[];
extern f32 lbl_1_rodata_704;
extern f32 lbl_1_rodata_64C;
extern f32 lbl_1_rodata_720;
extern void fn_1_16F54(void *model, s32 anim, f32 a, f32 b, s32 flags);
extern void fn_1_66CC(u8 *thisP, void *unused, Mtx mtx);
struct M722RingHolder_s;
struct M722DrawObj_s;
struct M722MatInfo_s;
extern void fn_1_75A4(struct M722RingHolder_s *holder, struct M722DrawObj_s *drawObj, struct M722MatInfo_s *mat);
extern void fn_1_10EDC(u16 mask, s32 id, Vec *pos);

extern void fn_1_1E4C(s16 *p);
extern void fn_1_2BC(void);
extern f32 fn_1_296C(u8 *thisP);
extern f32 fn_1_CC4C(u8 *thisP);
extern void fn_1_D1F4(u8 *thisP);
extern void fn_1_E538(void);
extern u8 fn_1_2D84(M722HYST *thisP, f32 v);
extern void fn_1_3438(M722LERP *thisP, f32 t);
extern void fn_1_3B78(M722STATE *thisP);
extern void fn_1_3F08(M722STATE *thisP);
extern void fn_1_3F60(M722STATE *thisP);
extern void fn_1_DB3C(M722AI *thisP);
extern void fn_1_DB94(M722AI *thisP);
extern u8 *fn_1_5130(u8 *thisP, u8 *owner);
extern u8 *fn_1_E5DC(u8 *thisP, u8 *owner);
extern void fn_1_2850(u8 *thisP, Vec *a, u8 b);
extern void fn_1_6684(HU3DMODEL *model, Mtx *mtx);
extern void fn_1_6FF4(u8 *thisP, s32 a);
extern void fn_1_6FB4(u8 *thisP);


extern asm void fn_1_1F44(void);
extern asm void fn_1_1F4C(void);
extern asm void fn_1_8D20(void);
extern asm void fn_1_8D28(void);
extern asm void fn_1_8D30(void);
extern asm void fn_1_A2E0(void);
extern asm void fn_1_A2E8(void);
extern asm void fn_1_16A38(void);
extern asm void fn_1_16A40(void);
extern asm void fn_1_135C0(void);
extern asm void fn_1_135F4(void);
void __ptmf_scall(...);
extern asm void fn_1_13650(void);

/* batch 3 */
extern s32 lbl_1_bss_60;
extern s8 lbl_1_bss_64;
extern u8 *lbl_1_bss_5C;
extern u8 lbl_1_data_10[];
extern u8 lbl_1_data_278[];
extern u8 lbl_1_data_13C[];

extern M722GAME *fn_1_1094(M722GAME *thisP);
extern void fn_1_1220(M722GAME *thisP);
extern void fn_1_D58(u8 *root);
extern u8 *fn_1_1798(u8 *thisP, s16 del);
extern u8 *fn_1_1A3C(u8 *thisP, s16 del);

/* batch 4: root object */
extern void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
extern void __destroy_arr(void *ptr, void *dtor, u32 size, u32 count);
extern void *fn_1_1D584(void *obj, s16 del);
extern void fn_1_2A7B8(u32 seed);
#define M722_VDEL(o) ((void (*)(void *, s32))(*(void ***)((u8 *)(o) + 8))[2])((o), 1)

extern u8 *fn_1_2DC(u8 *thisP);
extern u8 *fn_1_DB0(u8 *thisP, s16 del);
extern u8 **fn_1_1B4C(u8 **thisP, s16 del);

extern s32 lbl_1_rodata_30[2];
extern f32 lbl_1_rodata_3C;
extern f32 lbl_1_rodata_40;

/* batch 5: fog / copy-clear callbacks */

extern void fn_1_5F68(GXTexObj *tex, u8 clear);
extern void fn_1_FC(s32 a, s32 b, GXTexObj *tex);
extern void fn_1_1EC(void);

extern f32 lbl_1_rodata_28;

extern f32 lbl_1_rodata_2C;

/* batch 6 */

extern void fn_1_27E8(u8 *thisP);
extern void fn_1_2DD4(u8 *thisP);
extern void fn_1_3374(u8 *thisP);

extern u8 lbl_1_rodata_144[];

/* batch 7 */
extern void fn_1_5284(u8 *thisP, f32 limit);
extern void fn_1_552C(u8 *thisP, f32 limit);

extern void fn_1_59C0(u8 *thisP, Vec *dir);
struct M722ComHead_s;
extern void fn_1_5180(struct M722ComHead_s *thisP);
extern u8 *fn_1_5B18(u8 *thisP);
extern void fn_1_5C4C(Vec *thisP, Vec *target, u8 flag);
extern void fn_1_A278(void);

extern f32 lbl_1_bss_A8;
extern f64 lbl_1_rodata_1E8;
extern f64 lbl_1_rodata_500;

extern f64 lbl_1_rodata_1E0;
extern f64 lbl_1_rodata_508;

extern f64 lbl_1_rodata_510;

extern f64 lbl_1_rodata_208, lbl_1_rodata_210, lbl_1_rodata_228, lbl_1_rodata_238;
extern const f64 lbl_1_rodata_230, lbl_1_rodata_240;
extern f64 lbl_1_rodata_2E8, lbl_1_rodata_2F0, lbl_1_rodata_300, lbl_1_rodata_308;
extern const f64 lbl_1_rodata_2D8, lbl_1_rodata_310;
extern f64 lbl_1_rodata_350, lbl_1_rodata_360;
extern f32 lbl_1_rodata_358;


/* batch 8 */
typedef struct M722RenderTex_s {
    /* 0x00 */ GXTexObj obj;
    /* 0x20 */ void *data;
} M722RENDERTEX;


/* batch 9 */

#pragma cplusplus on
extern "C" bool fn_1_AA70(void *unused, Vec *pos); /* returns a C++ bool */
#pragma cplusplus reset
extern f32 fn_1_D7DC(f32 cur, f32 target, f32 unused, f32 scale, f32 gain, f32 range);

extern u8 lbl_1_rodata_518[];
extern f32 lbl_1_rodata_538;
extern f32 lbl_1_rodata_6E4;

/* batch 10 */
extern void fn_1_20814(s32 slot, s32 cam, s32 a, s32 b);
struct M722RingObj_s;
extern u8 *fn_1_6064(struct M722RingObj_s *obj, s32 a, s32 b, s32 c, s32 d);
extern M722RENDERTEX *fn_1_5E54(M722RENDERTEX *thisP);
extern M722RENDERTEX *fn_1_5F14(M722RENDERTEX *thisP, s16 del);
extern u8 lbl_1_data_4[];


/* batch 11 */
extern void fn_1_CC64(void);
extern void fn_1_EAD4(s32 *slots);
extern M722STATE *fn_1_1F54(M722STATE *self, M784CHROBJ *pl);
extern s32 lbl_1_rodata_54[3];
extern void *lbl_1_bss_3C[4];


/* batch 12 */
extern u8 lbl_1_data_480[];
extern u8 lbl_1_data_48C[];
extern u8 lbl_1_data_494[];

extern void *OpNew(u32 size);
extern void *fn_1_1371C(u32 size);
extern void OpDelete(void *ptr);
extern void fn_1_13800(void *ptr);
extern void fn_1_362C(void);
extern void fn_1_207D8(void);
extern void fn_1_ACD8(M784MODELREC *thisP);

extern GAMESHELL *lbl_1_bss_70;

extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);
extern void fn_1_3BA8(void);

extern f32 lbl_1_rodata_F38[][3];
extern f32 lbl_1_rodata_F5C[][2];

/* batch 13 */

extern void fn_1_2E1BC(M783TIMER *t, s32 xIdx, s32 yIdx);

/* batch 14: shadow object */
extern u8 lbl_1_data_1474[];
extern s32 lbl_1_data_1470[1];

extern u8 *fn_1_2B738(u8 *thisP, u16 mask, Vec *dir, f32 size);
extern u8 *fn_1_2B950(u8 *thisP, s16 del);

extern f32 lbl_1_rodata_DC4;
extern f32 lbl_1_rodata_DC8;

/* batch 15 */
extern u8 lbl_1_data_250[];

extern u8 fn_1_7C90(u8 *thisP);
extern u8 *fn_1_A58C(u8 *thisP, s16 del);
extern u8 *fn_1_2615C(u8 *thisP, M784MODELREC *src);
extern void fn_1_D200(u8 *thisP);
extern void fn_1_A7BC(u8 *thisP);
extern void fn_1_DA80(u8 *thisP);

extern f32 lbl_1_rodata_534;
extern f32 lbl_1_rodata_6BC;
extern f32 lbl_1_rodata_700;

/* batch 16 */

extern void fn_1_5CE4(u8 *thisP, f32 ang, u8 both);
extern void fn_1_E63C(M722AIHELPER *thisP);

extern f32 lbl_1_rodata_1F0;

/* batch 17 */
extern f32 lbl_1_rodata_400;

extern void fn_1_9118(u8 *thisP, Mtx view, Mtx base);
extern void fn_1_A934(u8 *thisP);

extern Mtx lbl_1_bss_AC;

/* batch 18 */
extern u8 lbl_1_data_260[];

extern void fn_1_AEB4(u8 *thisP);

extern f32 lbl_1_rodata_57C;
extern f32 lbl_1_rodata_584;

extern f32 lbl_1_rodata_580;

/* batch 19 */
extern u8 lbl_1_data_154[];

extern u8 *fn_1_6CE0(u8 *thisP, M784MODELREC *src, s32 a, s32 b);

extern f32 lbl_1_rodata_2D0;
extern f32 lbl_1_rodata_2D4;

/* batch 20 */
extern u32 lbl_1_rodata_560[];

extern u8 *fn_1_AD18(u8 *thisP, M784MODELREC *src, s32 idx);
extern u8 *fn_1_A3E4(u8 *thisP, u8 *a, u8 *b);

/* batch 21 */
extern u8 *fn_1_1688(void);
extern void fn_1_6F6C(u8 *thisP, Vec *a, Vec *b, f32 t);

extern void fn_1_CF7C(u8 *thisP);
extern void fn_1_D6F8(u8 *thisP, u8 *other);

extern f32 lbl_1_rodata_6A0;
extern f32 lbl_1_rodata_6A4;
extern f32 lbl_1_rodata_6A8;
extern f32 lbl_1_rodata_6E0;

/* batch 22 */

extern void fn_1_8248(Vec *at);

/* batch 23 */
extern u8 lbl_1_data_1C8[];
extern u8 lbl_1_data_1A4[];

extern u8 *fn_1_7F2C(u8 *thisP, s32 arg);

/* batch 24 */

extern void fn_1_591C(struct M722State_s *thisP);

/* batch 25 */
extern u8 lbl_1_data_304[];
extern u8 lbl_1_data_310[];
extern u8 lbl_1_data_32C[];
extern u8 lbl_1_data_2D4[];
extern u8 lbl_1_data_2C8[];
extern u8 lbl_1_data_2BC[];
extern u8 lbl_1_data_2F8[];
extern u8 lbl_1_data_2EC[];
extern u8 lbl_1_data_2E0[];
extern u8 lbl_1_data_31F[];
extern u8 lbl_1_data_324[];


extern u8 lbl_1_rodata_630[];
extern u8 lbl_1_rodata_63C[];
extern f32 lbl_1_rodata_650;
extern const f64 lbl_1_rodata_658;
extern f32 lbl_1_rodata_660;
extern f32 lbl_1_rodata_664;
extern f32 lbl_1_rodata_668;

/* batch 26 */

extern void fn_1_20E54(u8 *m);

/* batch 27 */
extern u8 lbl_1_data_20C[];

extern u8 *fn_1_9430(u8 *thisP, s16 del);

/* batch 28 */
extern void fn_1_20D50(u8 *map, s32 mask);
extern void fn_1_20C6C(u8 *map);

extern void fn_1_20D50(u8 *map, s32 mask);
extern void fn_1_20C6C(u8 *map);

/* batch 29 */

extern void fn_1_D074(u8 *thisP);

extern s32 lbl_1_rodata_6AC[3];
extern f32 lbl_1_rodata_6B8, lbl_1_rodata_6C0, lbl_1_rodata_6C4;

/* batch 30 */

extern void fn_1_E77C(struct M722Ai_s *thisP);
extern void fn_1_CD84(M722AI *self);

/* batch 31 */

extern void fn_1_D898(struct M722Ai_s *thisP);

extern f32 lbl_1_rodata_6E8;
extern f32 lbl_1_rodata_6F0;
extern f64 lbl_1_rodata_6F8;

extern f32 lbl_1_rodata_6EC;

extern M739BIRD lbl_1_bss_E8;
M739FLOCK *fn_1_B000(M739FLOCK *f, s32 n, f32 x, f32 z, f32 radius);

extern f32 lbl_1_rodata_11C;
extern f32 lbl_1_rodata_138;
extern f32 lbl_1_rodata_13C, lbl_1_rodata_140;
extern f32 lbl_1_rodata_120, lbl_1_rodata_124, lbl_1_rodata_160;
extern s32 lbl_1_rodata_2C8;
extern u8 lbl_1_rodata_154[];
extern u8 lbl_1_rodata_168[];
extern f32 lbl_1_rodata_100, lbl_1_rodata_104;
extern f32 lbl_1_rodata_220, lbl_1_rodata_224;
extern f32 lbl_1_rodata_404, lbl_1_rodata_408, lbl_1_rodata_40C, lbl_1_rodata_410, lbl_1_rodata_414, lbl_1_rodata_418, lbl_1_rodata_41C;
void fn_1_954C(Vec *origin, Vec *vel, s32 count);
extern f32 lbl_1_rodata_2CC, lbl_1_rodata_2E0, lbl_1_rodata_2E4, lbl_1_rodata_2F8;
extern void fn_800A7FB0(const Quaternion *src, Quaternion *dst); /* PSQUATNormalize */
extern f32 lbl_1_rodata_368;
extern f32 lbl_1_rodata_330, lbl_1_rodata_334, lbl_1_rodata_2D4;
extern f32 lbl_1_rodata_318[2][3];
extern GXVtxDescList lbl_1_rodata_378[];
extern GXVtxAttrFmtList lbl_1_rodata_398[];

extern f32 lbl_1_rodata_3E0, lbl_1_rodata_3E4;
extern f64 lbl_1_rodata_3E8, lbl_1_rodata_3F0, lbl_1_rodata_3F8;
#pragma cplusplus on
struct M722DustList; /* a C++ class in main.c: the tag must first be seen with C++ on */
#pragma cplusplus reset
extern void fn_1_9AF8(struct M722DustList *thisP, Mtx view);
extern f32 lbl_1_rodata_400, lbl_1_rodata_420;
void fn_1_208B0(SPRCACHE *holder, s32 cam, s32 layer, void *rec);
void fn_1_20AFC(s16 layer);
extern M739RSTATE lbl_1_rodata_C4;
extern M739RSTATE lbl_1_rodata_66C;
void fn_1_22DC(u8 *thisP, s32 id, char *name, M739PTMF *update, M739PTMF *enter, M739PTMF *exit);
void fn_1_288C(M722STATE *thisP, s32 id);
u8 fn_1_3858(Vec *a, Vec *b, f32 capR, Vec *p, f32 rad, Vec *out);
void fn_1_CA18(u8 *thisP, s32 id, char *name, M739PTMF *update, M739PTMF *enter, M739PTMF *exit);
void fn_1_CB6C(M722AI *thisP, s32 id);
#define PTMF_THUNK(o, f) asm { mr r3, o; la r12, f; bl __ptmf_scall; nop }
/* Same call written as plain C. */
#define PTMF_CALL_C(o, f) \
    { \
        u8 *self_ = (u8 *)(o) + (f).delta; \
        if ((f).vtOff < 0) { \
            ((void (*)(void *))(f).fn)(self_); \
        } else { \
            (*(void (**)(void *))(*(u8 **)(self_ + (s32)(f).fn) + (f).vtOff))(self_); \
        } \
    }
/* Camera layer hook registry types (same code as m735DLL fn_1_23418..fn_1_23A58). */
typedef struct M735Link_s {
    /* 0x0 */ struct M735Link_s *prev;
    /* 0x4 */ struct M735Link_s *next;
} M735LINK;
/* list iterator (by-value struct) */
typedef struct M735Lit_s {
    /* 0x0 */ u8 *node;
} M735LIT;
typedef struct M735ListNode_s {
    /* 0x0 */ struct M735ListNode_s *prev;
    /* 0x4 */ struct M735ListNode_s *next;
} M735LISTNODE;
typedef struct M735List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M735LISTNODE head;
} M735LIST;
struct M735BufOwner_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ void *buf;
};
typedef struct M735LayerHook_s {
    /* 0x0 */ void (*fn)(s16 cameraNo, s16 layer, s32 arg);
    /* 0x4 */ s32 arg;
} M735LAYERHOOK;
/* The camera layer holder singleton getter (lbl_1_bss_70). */
static inline void *M735LayerHolderInstance(void)
{
    return lbl_1_bss_70;
}
static inline u8 *M735LayerHolderGet(void)
{
    return (u8 *)M735LayerHolderInstance();
}

#endif
