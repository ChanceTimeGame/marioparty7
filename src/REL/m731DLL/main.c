#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/mic.h"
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
#pragma mpwc_relax on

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

struct M784Vec_s;

struct M784EvMap_s;

struct M784EvNode_s;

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

struct M784Look_s;

struct M784Pose_s;

typedef struct M784ModelRec_s {
    /* 0x00 */ s16 model;
} M784MODELREC;

/* Scale node of a cell model (fn_1_1F604 returns it): only the scale vector is touched. */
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

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

 /* abort */

#define M784_VEC_MAX 0x3FFFFFFF

static u32 VecAllocMax(void)
{
    return M784_VEC_MAX;
}

static u32 VecMaxSize2(M784INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M784INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M784INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M784INTVEC *vec)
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

#pragma dont_inline off
static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

#pragma dont_inline reset
/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

#pragma dont_inline off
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

#pragma dont_inline reset
/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */

/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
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

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_124C8. */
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

#pragma dont_inline off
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

#pragma dont_inline reset
/* ---- Camera pose / camera motion wrappers ---- */

/* Camera pose: position and orientation quaternion. */
typedef struct M784Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M784POSE;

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

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M784LookEx_s {
    /* 0x00 */ M784LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M784LOOKEX;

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

/* The event hub (0x28 bytes, singleton lbl_1_bss_E8). */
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

#pragma dont_inline off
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

#pragma dont_inline reset
/* Delayed event queue: vector<M784QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M784PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M784QENT *data;
    /* 0xC */ u8 cmp;
} M784PQ;

#pragma dont_inline off
static M784QENT *M784_QEntDtor(M784QENT *x)
{
    return x;
}

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M784QENT *a, M784QENT *b)
{
    u8 r = a->time > b->time;

    return r;
}

#pragma dont_inline reset
/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M784LNode_s {
    /* 0x0 */ struct M784LNode_s *next;
    /* 0x4 */ struct M784LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_1AE5C): list node, vtable (+8 dtor, +0xC update) and the type key. */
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

/* Registry singleton (bss_14, built by fn_1_1AFA4): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M784Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M784REG;

typedef struct M784RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

#pragma dont_inline off
static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

/* std::less<s32>. */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

#pragma dont_inline reset
/* ---- intrusive circular list (LNODE) ---- */

/* Circular list is empty (sentinel points at itself). */
/* Same test written as one expression. */
static u8 ListEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}

/* Request list object (list head lbl_1_bss_1AC): node, vtable, bit set of posted requests. */
struct LstObj_s;

typedef struct LstObjVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct LstObj_s *(*dtor)(struct LstObj_s *self, s16 del);
    /* 0x0C */ void (*request)(struct LstObj_s *self, s32 bit);
    /* 0x10 */ void (*update)(struct LstObj_s *self);
} LSTOBJVTBL;

typedef struct LstObj_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ LSTOBJVTBL *vtbl;
    /* 0x0C */ s32 type;
} LSTOBJ;

static u8 LnEmpty(LNODE *l)
{
    u8 r = 0;

    if (l->next == l && l->next == l->prev) {
        r = 1;
    }
    return r;
}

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

#pragma dont_inline off
static u16 *S16V_Begin(M784S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

#pragma dont_inline reset
struct M737Vec_s;

typedef struct M737Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M737VEC;

typedef struct M737VObjVtbl2_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ struct M737VObj2_s *(*dtor)(struct M737VObj2_s *obj, s16 del);
} M737VOBJVTBL2;

typedef struct M737VObj2_s {
    /* 0x0 */ u8 pad0[8];
    /* 0x8 */ M737VOBJVTBL2 *vtbl;
} M737VOBJ2;

typedef struct M737Owner_s {
    /* 0x0 */ M737VOBJ2 *obj;
} M737OWNER;

/* Game resources listener (bss_14, 0x30 bytes): sprite anims and helper vectors. */
typedef struct M737Res_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[4];
    /* 0x08 */ M737VEC anims; /* ANIMDATA * */
    /* 0x14 */ M737VEC v14;
    /* 0x20 */ M737VEC v20;
    /* 0x2C */ void *p2C;
} M737RES;

/* Team score display (bss_1C): one owned meter per team. */
typedef struct M737Score_s {
    /* 0x0 */ M737OWNER team[2];
} M737SCORE;

typedef struct M702Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M702DELEGATE;

 /* size 0x24 */
typedef struct M702ModelRec_s {
    /* 0x00 */ s16 model;
} M702MODELREC;

typedef struct M702Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M702VEC;

typedef struct M702Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M702VEC motions;
} M702CHAR;

typedef struct M702LNode_s {
    /* 0x0 */ struct M702LNode_s *next;
    /* 0x4 */ struct M702LNode_s *prev;
} LNODE_3;

typedef struct M702Obj_s {
    /* 0x0 */ LNODE_3 node;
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

typedef struct M702Ramp_s {
    /* 0x00 */ s32 total; /* frames */
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M702RAMP;

typedef struct M702VtblObj8_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
} M702VTBLOBJ8;

typedef struct M702Pchr_s {
    /* 0x00 */ s32 slot; /* GwPlayerConf index */
    /* 0x04 */ M702CHAR ch;
    /* 0x18 */ M702OBJ obj; /* registered object (vtbl at +0x20) */
    /* 0x28 */ void *vtbl28;
    /* 0x2C */ M702DELEGATE cb2C; /* initial state: lbl_1_data_240 */
    /* 0x38 */ M702DELEGATE cb;
    /* 0x44 */ char *hook; /* item hook name (CharModelItemHookGet 0x10) */
    /* 0x48 */ u8 flag48 : 1; /* bit 7: finished */
    u8 flag48b : 1;
    /* 0x49 */ u8 pad49[3];
    /* 0x4C */ Vec pos;
    /* 0x58 */ f32 radius;
    /* 0x5C */ Vec vel;
    /* 0x68 */ f32 tiltA;
    /* 0x6C */ f32 tiltB;
    /* 0x70 */ f32 f70;
    /* 0x74 */ Vec home;
    /* 0x80 */ f32 f80;
    /* 0x84 */ s32 s84;
    /* 0x88 */ M702RAMP ramp;
    /* 0x9C */ f32 f9C;
    /* 0xA0 */ f32 fA0;
    /* 0xA4 */ void *ctrl; /* human input (0x8 B) or AI (0x20 B) controller */
} M702PCHR;

struct M702Part_s;

struct M702ListOwner_s;

struct M702PartNode_s;

struct M702Flake_s;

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

 /* size 0x2C */

/* Falling particle (0x2C bytes). */
typedef struct M702Flake_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ f32 f0C;
    /* 0x10 */ Vec pos2;
    /* 0x1C */ Vec d;
    /* 0x28 */ f32 phase;
} M702FLAKE;

/* Particle node: intrusive list links, then the particle. */
typedef struct M702PartNode_s {
    /* 0x00 */ struct M702PartNode_s *prev;
    /* 0x04 */ struct M702PartNode_s *next;
    /* 0x08 */ M702PART part;
} M702PARTNODE;

/* ----- Player controllers (0x0-0x2158): human pad controller and COM maze runner ----- */
/* std::list node / list (count, then the sentinel node). */
typedef struct M753ListNode_s {
    /* 0x0 */ struct M753ListNode_s *prev;
    /* 0x4 */ struct M753ListNode_s *next;
} M753LISTNODE;

typedef struct M753List_s {
    /* 0x0 */ s32 count;
    /* 0x4 */ M753LISTNODE head;
} M753LIST;

/* Doubly linked list node: unlinks itself on destruction. */
typedef struct LNode_s {
    /* 0x0 */ struct LNode_s *next;
    /* 0x4 */ struct LNode_s *prev;
} LNODE_7;

/* Model wrapper (new'd, 4 bytes): model id, -1 = none. */
typedef struct ModelRef_s {
    /* 0x0 */ s16 id;
} MODELREF;

/* Camera look: position, up vector, target. */
typedef struct Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} LOOK;

/* ===== Job r1p3 types ===== */
/* Base of every engine object registered by type: list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct EngObj_s {
    /* 0x0 */ LNODE_7 node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} ENGOBJ;

typedef struct LookEx_s {
    /* 0x00 */ LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} LOOKEX;

/* Camera state: the current look plus the camera pose it was captured from. */
typedef struct CamState_s {
    /* 0x00 */ LOOK look;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec target;
    /* 0x3C */ u8 pad3C[0x10];
    /* 0x4C */ u8 flag;
} CAMSTATE;

/* Scene camera object: an engine object (type 8) with a model, the captured camera and a default look. */
typedef struct CamObj_s {
    /* 0x00 */ ENGOBJ base;
    /* 0x10 */ MODELREF model;
    /* 0x14 */ CAMSTATE cam;
    /* 0x64 */ u8 pad64[0x50];
    /* 0xB4 */ LOOKEX look;
    /* 0xDC */ Vec vec;
} CAMOBJ;

/* Item handle: slot index (high half) and generation (low half); 0 = none. */
typedef struct M739ItemH_s {
    s32 id;
} M739ITEMH;

/* Player name window (shadow.c unit). */
typedef struct M739Win_s M739WIN;

/* Team panel (0x14): icon group, window group, name window, delivered count per item kind. */
typedef struct M739Panel_s {
    /* 0x00 */ s16 grp;
    /* 0x02 */ s16 grpWin;
    /* 0x04 */ M739WIN *win;
    /* 0x08 */ s32 count[3];
} M739PANEL;

/* ===== Ramp, split-view helpers (job r1p1) ===== */

/* Linear interpolation over `total + 1` steps: value moves from `from` to `to`. */
typedef struct M783Ramp_s {
    /* 0x00 */ s32 total;
    /* 0x04 */ s32 cur;
    /* 0x08 */ f32 value;
    /* 0x0C */ f32 from;
    /* 0x10 */ f32 to;
} M783RAMP;

/* ===== Singleton dtor, operator new, cleanup list, ptmf helpers ===== */
typedef struct M783CleanNode_s {
    /* 0x0 */ struct M783CleanNode_s *next;
    /* 0x4 */ void (*dtor)(void *obj, s32 del);
    /* 0x8 */ void *obj;
} M783CLEANNODE;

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

typedef struct M782LNode_s {
    /* 0x0 */ struct M782LNode_s *next;
    /* 0x4 */ struct M782LNode_s *prev;
} M782LNODE;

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

/* Second flying object kind (list lbl_1_bss_24, size 0x4C): also carries a target slot. */
typedef struct M725Shot2_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 dead;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 frame;
    /* 0x40 */ s32 target;
    /* 0x44 */ s32 sound;
    /* 0x48 */ M784MODELREC model;
} M725SHOT2;

/* Listener object base (lbl_1_data_8C vtable): list node, vtable, phase bits. */
typedef struct M725Listener_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
} M725LISTENER;

/* Stage object (size 0x14): two model records holding the shot models. */
typedef struct M725Stage_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC shotModel;
    /* 0x12 */ M784MODELREC shot2Model;
} M725STAGE;

 /* size 0x10 */
/* Effect resources: listener that owns the three particle textures and updates every effect list. */
typedef struct M725FxRes_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ ANIMDATA *anim[3];
} M725FXRES;

 /* size 0x10 */
/* Scene camera: intro camera motion, then a fixed view; also owns the shadow caster. */
typedef struct M725Camera_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784LOOK look;
    /* 0x34 */ s32 time;
    /* 0x38 */ M784DELEGATE state;
    /* 0x44 */ s32 unk44;
    /* 0x48 */ s16 camModel;
    /* 0x4C */ M725LISTENER *shadow;
    /* 0x50 */ M784LOOKEX shadowLook;
} M725CAMERA;

/* Arena: the floor model plus four walls that rise from below at the start (each with a landing sound). */
typedef struct M725Field_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC floor;
    /* 0x12 */ M784MODELREC wall[4];
    /* 0x1C */ Vec wallPos[4];
    /* 0x4C */ u8 wallUp[4];
} M725FIELD;

/* Item field: seven item spots scattered over the arena (relaxed apart), the shared item model and a draw hook. */
typedef struct M725Items_s {
    /* 0x00 */ M725LISTENER base;
    /* 0x10 */ M784MODELREC hook;
    /* 0x14 */ Vec pts[7];
    /* 0x68 */ M784MODELREC model;
} M725ITEMS;

/* Vehicle of the solo player (team 0): a tank; parts 1-4 are the two treads (two models each, animated by time).
   When knocked out (unk0) the parts fly apart with vel/spin. */
typedef struct M725Tank_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M784MODELREC part[5];
    /* 0x0C */ struct {
        f32 time[2]; /* 0..1, wraps */
        f32 len[2]; /* motion length of the two models */
    } tread[2];
    /* 0x2C */ Vec pos[5];
    /* 0x68 */ Vec rot[5];
    /* 0xA4 */ Vec vel[5];
    /* 0xE0 */ Vec spin[5];
} M725TANK;

 /* size 0x11C */
/* Vehicle of a team player (team 1): a kart; part 0 is the body (per player), 1-6 the wheels. When knocked out
   (unk0) the parts fly apart with vel/spin. */
typedef struct M725Kart_s {
    /* 0x00 */ u8 unk0; /* knocked out */
    /* 0x01 */ u8 hidden;
    /* 0x02 */ M784MODELREC part[7];
    /* 0x10 */ Vec pos[7];
    /* 0x64 */ f32 steer;
    /* 0x68 */ Vec rot[7];
    /* 0xBC */ Vec vel[7];
    /* 0x110 */ Vec spin[7];
} M725KART;

 /* size 0x164 */
/* Player: one per pad; the solo player (team 0) has ten lives, each team player (team 1) three. */
typedef struct M725Player_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ u8 unk8;
    /* 0x09 */ u8 win;
    /* 0x0C */ s32 pad; /* -1 for a COM */
    /* 0x10 */ f32 rotY;
    /* 0x14 */ f32 unk14;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec drawPos;
    /* 0x30 */ Vec unk30;
    /* 0x3C */ Vec rot;
    /* 0x48 */ u8 atEdge; /* pushed back at the arena edge this frame */
    /* 0x49 */ u8 soundOn;
    /* 0x4C */ s32 sound;
    /* 0x50 */ M784DELEGATE state;
    /* 0x5C */ u8 out; /* game over: parked at the side */
    /* 0x60 */ s32 playerNo;
    /* 0x64 */ s32 team;
    /* 0x68 */ s32 charNo;
    /* 0x6C */ s32 teamIdx;
    /* 0x70 */ s32 life;
    /* 0x74 */ f32 unk74;
    /* 0x78 */ s32 motNo;
    /* 0x7C */ s32 dif;
    /* 0x80 */ M784MODELREC model;
    /* 0x84 */ s32 frame;
    /* 0x88 */ u8 unk88;
    /* 0x8C */ s32 blink;
    /* 0x90 */ u8 hidden;
    /* 0x94 */ u8 unk94[4];
    /* 0x98 */ f32 motLen;
    /* 0x9C */ f32 motPos;
    /* 0xA0 */ f32 lean;
    /* 0xA4 */ s32 aiTimer;
    /* 0xA8 */ s32 aiMode;
    /* 0xAC */ Vec aiTarget;
    /* 0xB8 */ s32 vibSmall;
    /* 0xBC */ s32 vibBig;
    /* 0xC0 */ M725TANK *tank;
    /* 0xC4 */ M725KART *kart;
    /* 0xC8 */ s32 unkC8;
    /* 0xCC */ s32 shotWait;
    /* 0xD0 */ M784S16VEC motions;
    /* 0xDC */ M725LISTENER *scoreBox;
} M725PLAYER;

typedef struct M748Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M748DELEGATE;

typedef struct M748ModelRec_s {
    /* 0x00 */ s16 model;
} M748MODELREC;

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */

/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M748LNode_s {
    /* 0x0 */ struct M748LNode_s *next;
    /* 0x4 */ struct M748LNode_s *prev;
} LNODE_12;

/* ---- falling debris: same state-object layout as the target marker, list in lbl_1_bss_54 ---- */

typedef struct Deb_s {
    /* 0x00 */ LNODE_12 node;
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

typedef struct Glow_s {
    /* 0x00 */ LNODE_12 node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ M748MODELREC mdl0; /* lit model */
    /* 0x12 */ M748MODELREC mdl1; /* flash model */
    /* 0x14 */ u8 on;
} GLOW;

/* ---- score ring: a sprite function draws four coloured arcs, one per player (singleton lbl_1_bss_30) ---- */

typedef struct Ring_s {
    /* 0x00 */ LNODE_12 node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ int flags;
    /* 0x10 */ s16 grp; /* HuSprGrp holding the draw function */
    /* 0x12 */ s16 func; /* sprite function id */
    /* 0x14 */ u8 show; /* fading in while set */
    /* 0x15 */ u8 pad15[3];
    /* 0x18 */ f32 alpha; /* 0..255 */
} RING;

/* ---- players: one object per slot in the list lbl_1_bss_408, created in slot order by fn_1_ED4 ---- */

typedef struct Player_s {
    /* 0x00 */ LNODE_12 node;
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
    /* 0xB4 */ struct {
        void *a;
        void *b;
        void *data;
    } buf;
} PLAYER;

/* m731 player object (0x44 bytes, list lbl_1_bss_120, created by fn_1_97E4). Only the fields the dtor touches. */
typedef struct M731Player_s {
    /* 0x00 */ LNODE_12 node;
    /* 0x08 */ u8 unk08[0x20];
    /* 0x28 */ M748MODELREC body;
    /* 0x2A */ M748MODELREC marker;
    /* 0x2C */ u8 unk2C[0xC];
    /* 0x38 */ struct {
        void *a;
        void *b;
        void *data;
    } buf;
} M731PLAYER;

typedef struct M730Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M730DELEGATE;

typedef struct M730CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M730CAMENT;

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M730CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M730CAMMOTION;

typedef struct M751Spray_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec vel;
    /* 0x24 */ u8 active;
    /* 0x25 */ u8 stop;
} M751SPRAY;

typedef struct M646WorldEdge_s {
    Vec first; /* First endpoint in world coordinates. */
    Vec second; /* Second endpoint in world coordinates. */
    Vec normal; /* Edge normal; zero when its endpoints coincide, including model-target buffers. */
    f32 planeConstant; /* Plane offset in world units. */
} M646WorldEdge;

typedef struct M646ModelAttachment_s M646ModelAttachment;

typedef struct M646ModelCollider_s {
    u32 kind; /* Registration and active-collision flags. */
    s32 group; /* Collision group bits. */
    s32 callbackType; /* Target type used for score and sound reactions. */
    s32 unusedPlayerIndex; /* Player-index slot unused by target attachments. */
    s32 callbackMode; /* Manager mode for model attachment collision checks. */
    M646ModelAttachment *owner; /* Attachment work that owns this collider. */
    void (*update)(M646ModelAttachment *); /* Unused target-update callback; setup assigns an empty
                                            * function. */
    s32 (*contact)(void *, void *); /* Optional callback for a target contact. */
    s32 edgeCount; /* Number of edges in this collider. */
    M646WorldEdge *current; /* Active world-space edge buffer. */
    M646WorldEdge *alternate; /* Spare edge buffer. */
    s32 transformCount; /* Number of transforms applied to the collider. */
    HSF_TRANSFORM pose; /* Joint position and scale used by this attachment. */
    Mtx *matrices; /* Transform matrices for collider geometry. */
    M646WorldEdge *contactEdge; /* Edge supplied to the target's contact callback. */
    s16 category; /* Selects the category-specific contact distance. */
    HU3D_MODELID model; /* Model that supplies this attachment's joint position. */
    char jointName[64]; /* Joint used to follow the target model. */
    HSF_OBJECT *source; /* HSF object used to initialize this collider. */
    s32 assigned; /* Nonzero while a computer player's target selection has reserved this
                   * attachment. */
} M646ModelCollider;

typedef struct BLRAUTO_s BLRAUTO;
typedef struct CHROBJ_s CHROBJ;
typedef struct GAME_FLAG_BATTLE_MG_s GAME_FLAG_BATTLE_MG;
typedef struct M725ITEM_s M725ITEM;
typedef struct M725SHOT_s M725SHOT;
extern FILESTUB __files[];
extern void fn_1_1D240(LNODE *head, void (*fn)(void *obj));
extern u8 lbl_1_bss_0[];
extern u8 lbl_1_data_0[];
extern u8 lbl_1_bss_10[];
extern M784MT lbl_1_bss_108;
extern LNODE lbl_1_bss_120;
extern s32 lbl_1_bss_130;
extern s32 lbl_1_bss_134;
extern s32 lbl_1_bss_138;
extern f32 lbl_1_bss_13C;
extern void *lbl_1_bss_14;
extern u8 lbl_1_bss_148[];
extern s32 lbl_1_bss_160;
extern s32 lbl_1_bss_164;
extern s32 lbl_1_bss_168;
extern f32 lbl_1_bss_16C;
extern u8 lbl_1_bss_178[];
extern void *lbl_1_bss_180;
extern char lbl_1_bss_188[];
extern void *lbl_1_bss_190;
extern void *lbl_1_bss_198;
extern void *lbl_1_bss_19C;
extern u8 lbl_1_bss_1AC[];
extern s32 lbl_1_bss_1B4;
extern s32 lbl_1_bss_1B8;
extern s32 lbl_1_bss_1BC;
extern s32 lbl_1_bss_1C0;
extern u8 lbl_1_bss_1C4;
extern u8 lbl_1_bss_1C5;
extern u8 lbl_1_bss_1C8;
extern u8 lbl_1_bss_1C9;
extern M784MT lbl_1_bss_1D0;
extern u8 lbl_1_bss_24[];
extern void *lbl_1_bss_28;
extern void *lbl_1_bss_2C;
extern void *lbl_1_bss_30;
extern void *lbl_1_bss_34;
extern void *lbl_1_bss_38;
extern void *lbl_1_bss_3C;
extern void *lbl_1_bss_40;
extern void *lbl_1_bss_44;
extern void *lbl_1_bss_48;
extern s32 lbl_1_bss_50;
extern s32 lbl_1_bss_54;
extern s32 lbl_1_bss_58;
extern f32 lbl_1_bss_5C;
extern u8 lbl_1_bss_68[];
extern s32 lbl_1_bss_78;
extern s32 lbl_1_bss_7C;
extern s32 lbl_1_bss_80;
extern f32 lbl_1_bss_84;
extern u8 lbl_1_bss_90[];
extern u8 lbl_1_bss_B0[];
extern M784MODELREC lbl_1_bss_C;
extern LNODE lbl_1_bss_CC;
extern s32 lbl_1_bss_D8;
extern s32 lbl_1_bss_DC;
extern u8 lbl_1_bss_E;
extern s32 lbl_1_bss_E0;
extern void *lbl_1_bss_E8;
extern LNODE lbl_1_bss_FC;
extern void *lbl_1_data_10[];
extern char lbl_1_data_113[];
extern char lbl_1_data_1440[];
extern u8 lbl_1_data_150[];
extern u16 lbl_1_data_15FA;
extern u8 lbl_1_data_20[0x24];
extern u8 lbl_1_data_210[];
extern void *lbl_1_data_2D4[];
extern M784DELEGATE lbl_1_data_36C;
extern M784DELEGATE lbl_1_data_378;
extern M730DELEGATE lbl_1_data_390;
extern M784DELEGATE lbl_1_data_39C;
extern u8 lbl_1_data_3A8[];
extern u8 lbl_1_data_3C0[];
extern u8 lbl_1_data_3EC[0x10];
extern M784DELEGATE lbl_1_data_400;
extern u8 lbl_1_data_418[];
extern u8 lbl_1_data_44[];
extern M784DELEGATE lbl_1_data_450;
extern M784DELEGATE lbl_1_data_45C;
extern s32 lbl_1_data_558[3];
extern u8 lbl_1_data_64[0x1C];
extern u8 lbl_1_data_700[];
extern M784SNDVIEW lbl_1_data_788[16];
extern char lbl_1_data_7A8[];
extern char lbl_1_data_7B4[];
extern M784RANGE lbl_1_data_848;
extern char lbl_1_data_858[];
extern char lbl_1_data_873[];
extern OPHEAP *lbl_1_data_890;
extern char lbl_1_data_8B8[];
extern char lbl_1_data_8CD[];
extern char lbl_1_data_8E7[];
extern char lbl_1_data_904[];
extern char lbl_1_data_928[];
extern u8 lbl_1_data_980[];
extern u8 lbl_1_data_990[];
extern u8 lbl_1_data_9A0;
extern u8 lbl_1_data_9A1;
extern u8 lbl_1_data_9A2;
extern u8 lbl_1_data_9A3;
extern char lbl_1_data_9A4[];
extern char lbl_1_data_9B9[];
extern char lbl_1_data_9D3[];
extern char lbl_1_data_9EE[];
extern u8 lbl_1_data_A10[];
extern M784DELEGATE lbl_1_data_A20;
extern u8 lbl_1_data_A2C;
extern u8 lbl_1_data_A2D;
extern u8 lbl_1_data_A2E;
extern u8 lbl_1_data_A2F;
extern char lbl_1_data_A4D[];
extern char lbl_1_data_A67[];
extern void *lbl_1_data_A88[];
extern GAMESHELLVTBL lbl_1_data_A98;
extern u8 lbl_1_data_B0[];
extern u8 lbl_1_data_B00;
extern char lbl_1_data_B04[];
extern char lbl_1_data_B19[];
extern u8 lbl_1_data_C4[];
extern M784DELEGATE lbl_1_data_DC;
extern char lbl_1_data_F6[];
extern u32 lbl_1_rodata_1008[2];
extern u32 lbl_1_rodata_B88[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */
extern GXVtxDescList lbl_1_rodata_128[];
extern GXVtxAttrFmtList lbl_1_rodata_140[];
extern s8 lbl_1_rodata_180[];
extern u8 lbl_1_rodata_1C0[];
extern s32 lbl_1_rodata_C18;
extern f32 lbl_1_rodata_CB0;
extern f32 lbl_1_rodata_CB4;
extern f32 lbl_1_rodata_CB8;
extern f32 lbl_1_rodata_CFC;
extern f32 lbl_1_rodata_D24;
extern f32 lbl_1_rodata_D28;
extern f32 lbl_1_rodata_D6C;
extern f32 lbl_1_rodata_D70;
extern f32 lbl_1_rodata_D74;
extern f32 lbl_1_rodata_E30;
extern u32 lbl_1_rodata_FF8[4];

f32 fn_1_0(f64 a, f64 b);
void fn_1_B364(void);
extern s32 fn_1_24E90(void *thread, s32 arg);
void fn_1_B128(void);
void fn_1_B938(register u8 *thisP);
void fn_1_B1D4(PLAYER *self);
s16 fn_1_6958(u8 *thisP, s32 volatile dataNum);
void fn_1_E398(u8 *thisP);
void fn_1_9C38(void);
M784MODELREC *fn_1_22B4(M784MODELREC *thisP, s16 del);
void fn_1_6E20(void);
void fn_1_E370(void *obj);
void fn_1_9FB4(u8 *thisP);
void fn_1_16EF0();
void fn_1_8CE8(void);
void fn_1_9740(void);
void fn_1_AB38(void);
void *fn_1_6D38(u8 *thisP, s16 del);
void *fn_1_7E74(u8 *thisP, s16 del);
void *fn_1_89C0(u8 *thisP, s16 del);
f64 fn_1_B8(f64 a, f64 b, f64 limit);
f64 fn_1_21C(Vec *a, Vec *b);
f64 fn_1_24C(Vec *a, Vec *b, Vec *p, Vec *out);
u8 fn_1_39C(Vec *a, Vec *b, Vec *p, Vec *out);
f64 fn_1_58C(Vec *a, Vec *b, Vec *p, Vec *out);
void fn_1_9F0(Vec *pos, s32 n);
void *fn_1_A78();
void *fn_1_B58(M753LIST *thisP, s16 del);
void *fn_1_BF0(M753LIST *thisP, s16 del);
void fn_1_D9C(M702LISTOWNER *mgr, Vec *pos, s32 n);
void fn_1_EEC(u8 *m);
void fn_1_FAC(void *thisP);
void fn_1_1120();
void fn_1_150C(M702FLAKE *obj, Mtx cam, Mtx base);
M784MODELREC *fn_1_16EC(M784MODELREC *r, s16 del);
CAMOBJ *fn_1_19CC(CAMOBJ *thisP, s16 del);
void *fn_1_1A70(M753LIST *thisP, s16 del);
void fn_1_1AF8();
s32 fn_1_1C5C(M702PARTNODE **out, M702LIST *list, M702PARTNODE **pos, M702PART *val);
void fn_1_1E50();
void fn_1_1E84(void);
M784MARK *fn_1_1ED8(M784MARK *thisP, s16 del);
M784VIEW *fn_1_1F58(M784VIEW *thisP, s16 del);
M784VIEW *fn_1_1FB4(M784VIEW *thisP, s16 del);
void fn_1_2010(M783RAMP *r, f32 to, s32 total);
void fn_1_2054(M783RAMP *r, s32 total, f32 a, f32 b);
f32 fn_1_2088(M783RAMP *r);
s32 fn_1_2168(s32 frames);
f64 fn_1_21B4(f64 x);
f32 fn_1_21C8(f32 x);
f64 fn_1_2208(f64 sec);
M725GAME *fn_1_2324(M725GAME *thisP);
void fn_1_2430(M725GAME *thisP, OMOBJMAN *objMan);
u8 fn_1_2850(M725GAME *thisP);
void fn_1_28AC(void);
s32 fn_1_28D4(s32 sec);
void *fn_1_2968(u8 *thisP);
RING *fn_1_2A2C(RING *thisP, s16 del);
void fn_1_2ACC();
void fn_1_2AEC(M725FIELD *thisP, s32 phase);
void *fn_1_2B14(u8 *thisP);
M784INTVEC *fn_1_2C68(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_2CFC(M784INTVEC *thisP, s16 del);
M784SOLVE *fn_1_2D88(M784SOLVE *s, s16 del);
void fn_1_3020(void);
void fn_1_3078(M784MARK *thisP);
void fn_1_30A0(M784MARK *thisP);
void fn_1_30C8(M784MARK *thisP);
u8 fn_1_31F8(void);
void fn_1_3544(u8 *thisP);
void fn_1_35AC(f32 *p);
u8 fn_1_35D8();
void fn_1_39F4(M725PLAYER *thisP, s32 motIdx, u8 loop);
void fn_1_3AB0(M784MARK *thisP);
void *fn_1_3E68(void *thisP, s16 del);
void *fn_1_3EC4(void *obj, s16 del);
void *fn_1_3F30(M784VEC *v, s16 del);
M784INTVEC *fn_1_3F8C(M784INTVEC *thisP, s16 del);
void *fn_1_4010(void *thisP, s16 del);
s16 *fn_1_4068(M784S16VEC *thisP, u32 idx);
void fn_1_40E0(M784S16VEC *v, u16 *pos, u32 n, u16 *val);
void fn_1_45B8(void);
f32 fn_1_4674(f32 sec);
void *fn_1_4688(void *thisP, s16 del);
void fn_1_46E0(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_4740(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
RING *fn_1_4850(RING *thisP, s16 del);
void fn_1_48F0();
void fn_1_4910(M725FIELD *thisP, s32 phase);
void *fn_1_4938(u8 *thisP);
M784SOLVE *fn_1_4AF0(M784SOLVE *s, s16 del);
void fn_1_4D88();
void fn_1_4DB8(M784MARK *thisP);
void fn_1_4F88(M725PLAYER *thisP, s32 motIdx, u8 loop);
u8 fn_1_5044(void);
void fn_1_50C0(M725PLAYER *thisP);
void fn_1_51FC(M784MARK *thisP);
void *fn_1_54A8(void *thisP, s16 del);
void *fn_1_5504(void *thisP, s16 del);
void fn_1_555C(void);
void *fn_1_5614(void *thisP, s16 del);
void fn_1_566C(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_56CC(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
void *fn_1_572C(u8 *thisP);
RING *fn_1_57DC(RING *thisP, s16 del);
void fn_1_587C();
void fn_1_589C(M725FIELD *thisP, s32 phase);
void *fn_1_58C4(u8 *thisP);
M784SOLVE *fn_1_5A04(M784SOLVE *s, s16 del);
void fn_1_5C9C();
void fn_1_5CCC(M784MARK *thisP);
void fn_1_5CF4(DEB *thisP);
void fn_1_5D34(M725PLAYER *thisP, s32 motIdx, u8 loop);
u8 fn_1_5DF0(void);
void fn_1_5E6C(M725PLAYER *thisP);
void fn_1_5FA4(M784MARK *thisP);
void *fn_1_659C(void *thisP, s16 del);
void *fn_1_65F8(void *thisP, s16 del);
void *fn_1_66DC(void *thisP, s16 del);
void fn_1_6734(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_6794(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
M725ITEMS *fn_1_69F0(M725ITEMS *thisP, s16 del);
void fn_1_6B10();
void fn_1_6B30(M725FIELD *thisP, s32 phase);
void *fn_1_6CE0(void *thisP, s16 del);
void fn_1_6DBC(void);
void fn_1_6E20(void);
void fn_1_E370(void *obj);
void fn_1_9FB4(u8 *thisP);
void fn_1_16EF0();
void fn_1_6F0C();
void fn_1_6F3C(M725ITEM *thisP);
void fn_1_7038(M725PLAYER *thisP, s32 motIdx, u8 loop);
void fn_1_711C(M725PLAYER *thisP);
void *fn_1_75E8(void *thisP, s16 del);
void *fn_1_7640(void *thisP, s16 del);
void fn_1_769C(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_76FC(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
void fn_1_77BC(void);
RING *fn_1_7954(RING *thisP, s16 del);
void fn_1_79FC(M725CAMERA *thisP, s32 phase);
void fn_1_7B78(u8 *thisP);
void fn_1_7BE4(u8 *thisP);
void fn_1_7C74(M784VIEW *thisP);
void *fn_1_7CC4(void *thisP, s16 del);
GLOW *fn_1_7D20(GLOW *thisP);
void *fn_1_783C(u8 *thisP);
void *fn_1_47A0(u8 *thisP);
void *fn_1_67F4(u8 *thisP);
void fn_1_174C(void);
void fn_1_8074(M725FIELD *thisP, s32 phase);
void fn_1_809C(GLOW *thisP);
void fn_1_81FC(HU3D_MODEL *model, Mtx *mtx);
void fn_1_8244(GXTexObj *obj, GXTexMapID id);
void *fn_1_8624(void *thisP, s16 del);
M702VTBLOBJ8 *fn_1_874C(M702VTBLOBJ8 *thisP, s16 del);
void fn_1_87CC(M751SPRAY *thisP, s32 cam);
void fn_1_880C(void *thisP);
s32 fn_1_8830(u8 *p);
void fn_1_8838(u8 *p);
void *fn_1_88A8(void *thisP, s16 del);
M725STAGE *fn_1_8904();
void fn_1_8A84(M725STAGE *stage, Vec *pos, f32 rotY, s32 target);
void fn_1_8AE4();
void fn_1_8B04(M725FIELD *thisP, s32 phase);
M725SHOT2 *fn_1_8B2C(M725SHOT2 *thisP, M784MODELREC *src, Vec *pos, f32 rotY, s32 target);
void *fn_1_8C90(void *thisP, s16 del);
void fn_1_8DD4();
void fn_1_8F00(Vec *pos, Vec *center, Vec *corners);
void fn_1_91E8(u8 *thisP);
void fn_1_928C(u8 *thisP);
void fn_1_9564(u8 *p);
void *fn_1_9574(void *thisP, s16 del);
void fn_1_95D0(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_9630(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
void *fn_1_96E8(void *thisP, s16 del);
void fn_1_9740(void);
void *fn_1_97E4(void *thisP, s32 playerNo);
M731PLAYER *fn_1_9AB4(M731PLAYER *thisP, s16 del);
s16 fn_1_9BB8(M725PLAYER *thisP, s32 dataNum);
void fn_1_9C7C(M784MARK *thisP);
void fn_1_9CA4(void);
void fn_1_9D28(u8 *thisP);
void fn_1_9DC4(M725PLAYER *thisP);
void fn_1_9DF4(M725PLAYER *thisP);
void fn_1_9E40(u8 win);
void fn_1_9ECC(M784VIEW *thisP);
void fn_1_9F10();
void fn_1_9F54(M725PLAYER *thisP);
void fn_1_9F84(M725PLAYER *thisP);
u8 *fn_1_A00C();
void fn_1_A07C(M725PLAYER *thisP, s32 motIdx, u8 loop);
void fn_1_A134(void *player);
void *fn_1_A83C(void *thisP, s16 del);
void fn_1_A894(M725PLAYER *thisP);
void *fn_1_A950(void *thisP, s16 del);
void fn_1_A9A8(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_AA08(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
void fn_1_AB38(void);
void *fn_1_ABDC(void *thisP, s32 playerNo, s32 teamIdx);
M784SOLVE *fn_1_AFCC(M784SOLVE *s, s16 del);
s16 fn_1_B0AC(M725PLAYER *thisP, s32 dataNum);
void fn_1_B1FC(M646ModelCollider *collider);
void fn_1_B9B8(u8 *thisP);
u8 fn_1_B254();
u8 fn_1_B2D8(void);
void fn_1_B6A4(void);
void fn_1_B824(u8 *thisP);
void fn_1_B894(M702PCHR *thisP);
u8 fn_1_BA3C(PLAYER *self, Vec *a, Vec *b, Vec *outA, Vec *outB);
void fn_1_BDE0(OMOBJ *object);
void fn_1_BE84(M725PLAYER *thisP, s32 motIdx, u8 loop);
void fn_1_C5B8(u8 *thisP);
void fn_1_C808(PLAYER *thisP, Vec *out);
void fn_1_D5DC(PLAYER *thisP, Vec *out);
void *fn_1_D818(void *thisP, s16 del);
void fn_1_D870(void);
void *fn_1_D92C(void *thisP, s16 del);
void fn_1_D984(u32 *thisP, void (*fn)(void *));
void fn_1_D9E4(u32 *p, u32 *end, void (*fn)(void *));
void *fn_1_DA44(u8 *thisP);
RING *fn_1_DB08(RING *thisP, s16 del);
void fn_1_DBA8();
void *fn_1_DBF0(u8 *thisP);
M784SOLVE *fn_1_DD2C(M784SOLVE *s, s16 del);
void fn_1_DFC4(void);
void fn_1_E01C(Vec *pos, Vec *a, Vec *b, Vec *center);
void fn_1_E320(void *obj);
void fn_1_E348(void *obj);
void fn_1_E400(f32 *p);
void fn_1_E940(M725PLAYER *thisP, s32 motIdx, u8 loop);
u8 fn_1_EB2C(void);
void *fn_1_F110(void *thisP, s16 del);
void *fn_1_F16C(void *thisP, s16 del);
void fn_1_F1C4(void);
void *fn_1_F280(void *thisP, s16 del);
void fn_1_F2D8(u32 *thisP, void (*fn)(void *));
void fn_1_F338(u32 *p, u32 *end, void (*fn)(void *));
HU3D_CAMERA *fn_1_F398(u16 mask);
M784SNDVIEW *fn_1_F3FC(u16 mask);
f32 fn_1_F460(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view);
s32 fn_1_F5B4(f32 dist);
s16 fn_1_F6A8(f32 *x, s32 *range);
void fn_1_F798(s32 id);
void fn_1_F7C0(s32 id);
void fn_1_F7E8(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_F818(u16 mask, s32 lo, s32 hi, f32 aspect);
void fn_1_F878(s32 layout);
s32 fn_1_FCA0(u16 mask, Vec *pos);
s16 fn_1_FE24(u16 mask, Vec *pos);
void fn_1_100BC(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_1049C(u16 mask, s32 id, Vec *pos);
void fn_1_1075C(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_10A24(u16 mask, s32 id, Vec *pos);
void fn_1_10E1C(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_1121C(u16 mask, s32 id, Vec *pos);
void fn_1_114EC(u16 mask, s32 id, Vec *pos);
s32 fn_1_117AC(u16 mask, s32 id, Vec *pos);
void fn_1_1194C(u16 mask, s32 charNo, Vec *pos);
void fn_1_11AE4(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_11F30(s32 id, s16 pitch);
void fn_1_11F68(void);
SPRCACHE *fn_1_11FE8(SPRCACHE *m, s16 del);
void fn_1_1206C(void);
ANIMDATA *fn_1_12108(s32 id);
void fn_1_121C8(void);
void fn_1_12248(void);
void fn_1_122E4(s32 *ids, s32 count);
ANIMDATA *fn_1_123D4(s32 id);
void fn_1_124B0(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRCACHE *fn_1_125F8(SPRCACHE *m, s16 del);
SPRPAIR *fn_1_12674(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_1279C(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_128A8(SPRCACHE *m, SPRNODE *n);
void *fn_1_12D08();
void * fn_1_12D10();
void fn_1_12D14(SPRCACHE *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_12D54(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_12EBC(SPRNODE *x, SPRNODE *root);
void fn_1_132FC(SPRNODE *x, SPRNODE **root);
void fn_1_133C4(SPRNODE *x, SPRNODE **root);
M784VIEW *fn_1_1348C(M784VIEW *thisP, s16 del);
void fn_1_134E8();
void fn_1_134EC();
void fn_1_134F0(void *alloc, void *p, s32 n);
void fn_1_13518();
void *fn_1_1351C(s32 size);
void fn_1_135A0(void);
void fn_1_1366C(void *object, void *dtor, void **regmem);
void fn_1_13694(void);
u8 fn_1_136F4(M784DELEGATE *m);
u8 fn_1_13724(M784DELEGATE *a, M784DELEGATE *b);
asm void fn_1_13760(void);
asm void fn_1_13794(void);
asm void fn_1_137C8(void);
asm void fn_1_137F0(void);
M784DELEGATE *fn_1_13818(s32 adj, M784DELEGATE *src, M784DELEGATE *dst);
void *fn_1_1383C();
void *fn_1_138BC(u32 size);
void fn_1_1393C();
void fn_1_139A0(void *ptr);
void *fn_1_13A04(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_13A98(void *mem, s32 size);
void fn_1_13AE8(OPHEAP *h, void *p);
void fn_1_13BCC(OPHEAP *h, HEAPBLK *blk);
void fn_1_13C10();
void *fn_1_13C88(OPHEAP *h, u32 n);
HEAPBLK *fn_1_13CF0(OPHEAP *h, s32 size);
void fn_1_13D48(M784LOOK *look, f32 pitch, f32 yaw);
void fn_1_13E0C(M784LOOK *look, f32 pitch);
void fn_1_14064(M784LOOK *look, f32 roll);
void fn_1_140D0(M784LOOK *look);
void fn_1_1412C(M784LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_141D4(M784LOOK *look, Mtx m);
void fn_1_14228(M784LOOK *look, Vec *v);
void fn_1_14290(M784LOOK *look, Vec *d);
void fn_1_142E4(void *p);
void fn_1_14378(M784LOOK *look, Vec *pos);
void fn_1_143E4(M784LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_1449C(M784CAMENT *e, u16 bit);
void fn_1_144DC(M784CAMENT *e, u16 bit);
void fn_1_1451C(M784LOOK *look);
f32 fn_1_14554(M784LOOK *look, void *b, M784VEC *list);
M784SOLVE *fn_1_14620(M784SOLVE *s, s16 del);
M784INTVEC *fn_1_146EC(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_14780(M784INTVEC *thisP, s16 del);
f32 fn_1_1480C(M784LOOK *look, void *b, void *target);
M784INTVEC *fn_1_14948(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_149DC(M784INTVEC *thisP, s16 del);
void fn_1_14A68(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr);
s32 fn_1_14AF8(M784SOLVE *s, M784LOOK *look, M784VEC *arr);
void fn_1_14CC0(M784SOLVE *s, void *b);
void fn_1_14E60(M784SOLVE *s);
void fn_1_15138(M784SOLVE *s);
void fn_1_1520C(M784SOLVE *s, void *b);
void fn_1_1551C(M784SOLVE *s, M784LOOK *look);
void fn_1_155E4(void *p);
void fn_1_15678(M784VPORT *v, u16 bit);
void fn_1_156F0(M784VPORT *v, u16 bit);
M784INTVEC *fn_1_15748(M784INTVEC *thisP, s16 del);
void *fn_1_157CC(M784VEC *v, s16 del);
void *fn_1_1582C(M784VEC *v, s16 del);
void fn_1_15884(M784VEC *v, u32 n, s32 *valp);
void fn_1_1597C();
void fn_1_15D34(M784VEC *v, u32 n);
void fn_1_15E68(M784VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_1645C(M784VEC *v, u32 n);
void fn_1_16680(M784VEC *v);
M784VEC *fn_1_166DC(M784VEC *v, s16 del);
void fn_1_16780(M784LOOK *look, M784POSE *pose);
void fn_1_16820(M784LOOK *look, M784POSE *pose);
void fn_1_16884(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t);
void fn_1_16994(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t);
M784CAMMOTION *fn_1_16B04(M784CAMMOTION *thisP, s32 dataNum, u16 bit);
M784CAMMOTION *fn_1_16B9C(M784CAMMOTION *thisP, s16 del);
void fn_1_16C2C(M784CAMMOTION *thisP, u16 bit);
void fn_1_16CB8(M784CAMMOTION *thisP, u16 bit);
void fn_1_16D14(M784CAMMOTION *thisP);
s32 fn_1_16D68();
f32 fn_1_16D9C(M784CAMMOTION *thisP);
void fn_1_16E14(M784CAMMOTION *thisP);
void *fn_1_16E8C(void *p);
void fn_1_16EF4(M784LOOK *dst, M784LOOK *src);
void *fn_1_16F54(u8 *p);
void *fn_1_1700C(void *p, s16 del);
void *fn_1_17074(M784VEC *v, s16 del);
void *fn_1_170D4(M784VEC *v, s16 del);
SPRCACHE *fn_1_1712C(SPRCACHE *m, s16 del);
u8 *fn_1_171B0(u8 *p, s16 del);
void fn_1_1727C(EVMAP *m, s32 key, M784FUNCTOR *f);
EVPAIR *fn_1_17428(EVPAIR *p, s16 del);
EVPAIR *fn_1_174BC(EVPAIR *p, s16 del);
void fn_1_17550(EVMAP *m, M784FUNCTOR *f);
void *fn_1_175E0(void *self);
void *fn_1_176B4(void *self, s16 del);
void fn_1_177B8(void);
void fn_1_17888(M784EVHUB *hub, M784EVMSG *msg);
s32 fn_1_17A50(M784FUNCTOR *f, void *arg);
void fn_1_17A90(M784EVMSG *msg, f32 delay);
void fn_1_17D0C(void **p);
void *fn_1_17D28(void *p, s16 del);
void fn_1_17E14(void *f, s32 key);
void fn_1_17E68(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_1812C(s32 a, s32 b, f32 delay);
SPRCACHE *fn_1_183E4(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_18460(SPRCACHE *m, s16 del);
u8 fn_1_184DC(FNSET *s, M784FUNCTOR **key);
SPRNODE *fn_1_18578();
void fn_1_18684(void *itp);
void fn_1_1873C(SPRCACHE *m, SPRNODE *n);
void *fn_1_18F04();
void * fn_1_18F0C();
void *fn_1_18F10(void *p);
EVINS *fn_1_18F1C(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_19070();
void fn_1_190B0();
FNINS *fn_1_19510(FNINS *out, FNSET *s, M784FUNCTOR **key);
FNSET *fn_1_1964C(FNSET *dst, FNSET *src);
void fn_1_19750();
FNNODE **fn_1_19790(FNNODE **out, FNSET *s, M784FUNCTOR **key);
EVNODE *fn_1_19878(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_199B8(FNSET *s, FNNODE *parent, u8 left, u8 upd, M784FUNCTOR **key);
FNNODE *fn_1_19B04(FNSET *dst, FNNODE *src);
void fn_1_1A1F4(u32 *p, u8 red);
void fn_1_1A220(u32 *p, u8 red);
u8 fn_1_1A24C(FNNODE *n);
void fn_1_1A27C(u32 *p, u32 v);
void fn_1_1A290(FNSET *s, FNNODE **it);
void fn_1_1A3CC(FNNODE *z, FNNODE *root);
EVPAIR *fn_1_1B1AC(EVPAIR *out, s32 key, FNSET *set);
SPRCACHE *fn_1_1B204(SPRCACHE *m, s16 del);
M784VIEW *fn_1_1B288(M784VIEW *thisP, s16 del);
void *fn_1_1B2E4(void **thisP, s16 del);
f32 fn_1_1B33C(f64 x);
void fn_1_1B354();
void fn_1_1B358();
void fn_1_1B368(void *alloc, void *p, s32 n);
void fn_1_1B390();
void fn_1_1B394(void *alloc, void *p, s32 n);
void fn_1_1B3BC(void *alloc, void *elem);
void fn_1_1B3E8();
EVPAIR *fn_1_1B43C(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1B488(FNSET *dst, FNSET *src);
void fn_1_1B4C4(void *alloc, s32 *dst, s32 *src);
void *fn_1_1B4F8(void *alloc, u32 n, void *hint);
M784VEC *fn_1_1B55C(M784VEC *v, s16 del);
void fn_1_1B5E8();
void fn_1_1B644();
void fn_1_1B7C4();
void fn_1_1BEC8();
void fn_1_1BF4C();
M784VEC *fn_1_1BFE0();
void fn_1_1C0C4(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_1C1EC(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_1C310(M784QENT *first, M784QENT *last, u8 *cmp);
void fn_1_1C498(M784QENT *first, s32 len, s32 hole, M784QENT *val);
void *fn_1_1C584();
void fn_1_1C58C(char *msg);
void *fn_1_1C5C8();
void *fn_1_1C64C(M784VEC *v, s16 del);
void *fn_1_1C6A4(void *obj, s16 del);
void *fn_1_1C710(void *obj);
SPRCACHE *fn_1_1C79C(SPRCACHE *m, s16 del);
void *fn_1_1C820(void *obj, s16 del);
void fn_1_1CA4C(M784REG *reg, M784OBJ *obj);
void fn_1_1CB34(void *obj);
void fn_1_1CCD4(void);
void fn_1_1CE84(s32 key, void (*fn)(void));
void fn_1_1CF8C(s32 key, void (*fn)(void));
LNODE *fn_1_1D094(s32 key);
s32 fn_1_1D120(s32 key);
void fn_1_1D214(s32 key, M784INTVEC *out);
SPRCACHE *fn_1_1D344(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1D3C0(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1D444(SPRCACHE *m, s16 del);
SPRNODE *fn_1_1D4C0();
SPRPAIR *fn_1_1D5CC();
u8 fn_1_1D6F4(REGMAP *m, s32 *key);
SPRNODE *fn_1_1D838();
void fn_1_1D944();
void *fn_1_1DDA4();
void * fn_1_1DDAC();
EVINS *fn_1_1DDB0();
void fn_1_1DF04();
void fn_1_1DF44();
void *fn_1_1E3A4();
void * fn_1_1E3AC();
EVINS *fn_1_1E3B0();
void fn_1_1E504();
SPRNODE *fn_1_1E544(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
SPRNODE *fn_1_1E6AC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1E814();
M784VIEW *fn_1_1E950(M784VIEW *thisP, s16 del);
void fn_1_1E9AC(LNODE *list, void (*fn)(void *obj));
void *fn_1_1EA9C(M784VEC *v, s16 del);
void fn_1_1EAF4();
void fn_1_1EAF8();
void fn_1_1EAFC();
void fn_1_1EB00();
void fn_1_1EB04(void *alloc, void *p, s32 n);
void fn_1_1EB2C();
void fn_1_1EB30(void *alloc, void *p, s32 n);
void fn_1_1EB58();
void *fn_1_1EB5C();
void *fn_1_1EBB0(M784HOOK *thisP, s16 del);
void fn_1_1EC24(HU3D_MODEL *model, Mtx *mtx);
void fn_1_1EC68();
void *fn_1_1EC74(LNODE *n, s16 del);
void fn_1_1ECD8(LNODE *n);
void fn_1_1ECFC(LNODE *n, LNODE *pos);
void fn_1_1ED2C();
void fn_1_1ED5C(LNODE *thisP, LNODE *other);
void fn_1_1EDE4(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_1EE9C(LSNCMP cmp, LSN *head);
LSN *fn_1_1F544(LSN *a);
LSN *fn_1_1F598(LSNCMP cmp, LSN *a, LSN *b);
void fn_1_1F644(s32 bit);
u8 fn_1_1F6DC(void);
void fn_1_1F768(void);
void fn_1_1F7D8(void);
s32 fn_1_1F8A0();
void *fn_1_1F908(M784VEC *v, s16 del);
GAMESHELL *fn_1_1F960(GAMESHELL *thisP);
GAMESHELL *fn_1_1F9E4(GAMESHELL *thisP, s16 del);
void fn_1_1FAEC(GAMESHELL *shell, s16 objMax, s32 prio);
void fn_1_1FB70(GAMESHELL *shell);
void fn_1_1FBD8(void);
void fn_1_1FBEC(OMOBJ *obj);
void fn_1_1FC90(GAMESHELL *shell);
void fn_1_1FCFC(OMOBJ *obj);
void fn_1_1FDF8();
s32 fn_1_1FE6C(s32 player);
void fn_1_1FEE0(void);
void fn_1_1FF40(void);
u8 fn_1_1FFA0(void);
void fn_1_2001C(void);
void fn_1_201FC(s32 record);
void fn_1_2027C(void);
void fn_1_202A8(void);
void fn_1_202D4(void);
void fn_1_202FC(void *thread);
void fn_1_2035C(void *thread);
M784VIEW *fn_1_203BC(M784VIEW *thisP, s16 del);
void fn_1_20418(void);
void fn_1_2049C(M784MODELREC *thisP);
M784MODELREC *fn_1_20518(M784MODELREC *thisP, void *data);
M784MODELREC *fn_1_205B4();
void fn_1_205F8(M784MODELREC *thisP, s32 dataNum);
M784MODELREC *fn_1_20698(M784MODELREC *thisP, void *data);
s32 fn_1_20734(s32 n);
M784MODELREC *fn_1_208B4(M784MODELREC *thisP, M784MODELREC *src);
M784MODELREC *fn_1_20964(M784MODELREC *thisP, M784MODELREC *src);
void fn_1_20A18(M784MODELREC *thisP, s16 id);
void fn_1_20A60();
void fn_1_20A98(M784MODELREC *thisP, s32 attr);
u32 fn_1_20AD0(M784MODELREC *thisP);
void fn_1_20B04(M784MODELREC *thisP, f32 *src);
void fn_1_20B80();
Vec *fn_1_20BC8(M784MODELREC *thisP, Vec *v);
void fn_1_20C10();
Vec *fn_1_20C58(M784MODELREC *thisP, Vec *v);
void fn_1_20CA0(M784MODELREC *thisP, f32 y);
f32 fn_1_20CF0(M784MODELREC *thisP);
void fn_1_20D2C(M784MODELREC *thisP, Vec *v);
void fn_1_20D74(M784MODELREC *thisP, f32 s);
void fn_1_20DBC(M784MODELREC *thisP, f32 lvl);
void fn_1_20DF4(M784MODELREC *thisP, s16 layer);
void fn_1_20E2C(M784MODELREC *thisP, u16 bit);
u8 fn_1_20E64(M784MODELREC *thisP, u16 bit);
void fn_1_20EB0(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_20F18(M784MODELREC *thisP, u8 dynamicF);
void fn_1_20F5C(M784MODELREC *thisP, Vec *v);
void fn_1_20FA0(M784MODELREC *thisP, void *p);
Mtx *fn_1_20FC0(M784MODELREC *thisP);
void fn_1_20FE0(M784MODELREC *thisP, Mtx src);
void fn_1_21048(M784MODELREC *thisP, char *objName, Mtx mtx);
M784NODE *fn_1_2108C(M784MODELREC *thisP, const char *name);
void fn_1_210D8(M784MODELREC *thisP, M784VEC *out);
void fn_1_21184(M784MODELREC *thisP, M784VEC *out, char *name);
M784INTVEC *fn_1_2121C(M784INTVEC *thisP, s16 del);
M784INTVEC *fn_1_212B0(M784INTVEC *thisP, s16 del);
void fn_1_2133C(M784MODELREC *thisP, M784VEC *out, M784VEC *names);
void fn_1_214B8(u8 *obj);
void fn_1_214E8(M784MODELREC *thisP, char *objName);
void fn_1_2154C(M784MODELREC *thisP, char *objName);
void fn_1_215B0(u8 *obj);
void fn_1_215E0(u8 *obj);
void fn_1_21610(M784MODELREC *thisP, s32 attr);
void fn_1_21648(u8 *obj);
void fn_1_21678(M784MODELREC *thisP, char *objName);
void fn_1_216DC(M784MODELREC *thisP, char *objName);
void fn_1_2173C(M784MODELREC *thisP, char *objName);
void fn_1_2179C(M784MODELREC *thisP, char *objName);
void fn_1_21830(M784MODELREC *thisP, char *objName);
Vec *fn_1_218C4(M784MODELREC *thisP, char *objName, Vec *out);
void fn_1_21914(M784MODELREC *thisP, f32 lvl);
void fn_1_2194C(M784MODELREC *thisP, f32 lvl);
void fn_1_21984(M784MODELREC *thisP, f32 lvl);
void fn_1_219BC(M784MODELREC *thisP, f32 start, f32 end);
f32 fn_1_21A34();
u32 fn_1_21AB8(M784MODELREC *thisP);
u32 fn_1_21AEC(M784MODELREC *thisP);
u32 fn_1_21B20(M784MODELREC *thisP);
u32 fn_1_21B54(M784MODELREC *thisP);
u32 fn_1_21B88(M784MODELREC *thisP);
void fn_1_21BBC(M784MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_21CC4(M784MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_21D64();
s32 fn_1_21DCC(M784MODELREC *thisP);
u8 fn_1_21EF4(M784MODELREC *thisP);
void fn_1_21F38(u8 *obj);
void fn_1_21F68(u8 *obj);
void fn_1_21F98(M784MODELREC *thisP, char *objName, u32 attr);
void fn_1_21FD8(M784MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_22018(s16 *model);
void fn_1_22048(M784MODELREC *thisP, char *objName, s16 dst);
void fn_1_2209C(void);
void fn_1_220B0(void);
void **fn_1_220C4(M784VEC *v, void **it);
void fn_1_22154(M784MT *r, u32 seed);
void fn_1_221C8(M784MT *r, u32 *key, u32 len);
u32 fn_1_2238C(M784MT *r);
u32 fn_1_22518(M784MT *r);
f32 fn_1_226B0(M784MT *r);
f32 fn_1_22874(M784MT *r);
f32 fn_1_22A38(M784MT *r);
f64 fn_1_22C0C(M784MT *r);
f32 fn_1_22F84(M784MT *r);
void fn_1_23154(s32 *p, s32 v);
s32 fn_1_2315C(void *p);
s16 fn_1_231C4(s32 *p);
s16 fn_1_231E0(s32 *p);
s32 fn_1_231FC();
s16 fn_1_23228(s32 *p);
void fn_1_23244(s32 *self, s32 type, s32 time);
s32 fn_1_23314(void);
u16 fn_1_234CC(void *p);
u16 fn_1_2357C(void *p);
u16 fn_1_2362C(void *p);
f32 fn_1_236DC(void *p);
f32 fn_1_237A4(void *p);
f32 fn_1_2386C(void *p);
f32 fn_1_23934(void *p);
f32 fn_1_239FC(void *p);
f32 fn_1_23AC4(void *p);
u8 fn_1_23B8C(void *p);
u8 fn_1_23C38(void *p);
u8 fn_1_23CE4(void *p);
u16 fn_1_23D90(void *p);
u16 fn_1_23E3C(void *p);
f32 fn_1_23EE8(M784CHROBJ *o);
void fn_1_23F38(u8 v);
void fn_1_23F48(M784S16VEC *v, u32 n, u16 *valp);
void fn_1_24044(u32 seed);
s32 fn_1_24074(void);
s32 fn_1_2409C(s32 n);
s32 fn_1_240F8(void);
f32 fn_1_24120(f32 scale);
f32 fn_1_24158(f32 a, f32 b);
void fn_1_241A8(void);
void GameShell_ObjFunc(OMOBJ *obj);
void ThreadBaseNop(void);
void ThreadYield(void *thread, s32 arg);
void *__construct_array(void *ptr, void *ctor, void *dtor, u32 size, u32 count);
void __msl_assertion_failed(const char *cond, const char *file, s32 line);
void fn_1_11228(void);
asm void fn_1_138F8(void);
void *fn_1_17798(void *p);
void fn_1_18AB4(FNNODE *n, u8 red);
s32 fn_1_18AF8(u16 mask, s32 id, Vec *pos);
f64 fn_1_1980(Vec *a, Vec *b, Vec *p, Vec *out);
void fn_1_1E3BC(s32 a, s32 b, f32 delay);
void fn_1_1E6D4(LNODE_12 *n, LNODE_12 *pos);
void *fn_1_1EC10(M784MODELREC *thisP, void *fn);
f32 fn_1_20098(M784MODELREC *obj);
void fn_1_2498(M702LISTNODE **out, M702LIST *list, M702LISTNODE **first, M702LISTNODE **last);
void fn_1_26D14(M782LNODE *n, M782LNODE *pos);
void fn_1_2A084(void);
void fn_1_2B13C(u32 seed);
void fn_1_75C(M725SHOT *thisP);
u8 fn_1_A56C(void);
void fn_1_A850(M725PLAYER *thisP);
void fn_1_E988(void);
struct M739Panel_s **fn_1_E9C0(struct M739Panel_s **h, s16 del);
void fn_1_EA14(M739ITEMH *h);
void fn_800F6464(void);
int fprintf(FILESTUB *file, const void *fmt, ...);
int printf(const char *fmt, ...);
void (*M782Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *);

#pragma dont_inline off
/* Base list object constructor: links the object into the request list (lbl_1_bss_1AC). */
static void LstNodeCtor(LNODE *n)
{
    fn_1_1EC68(n);
}

static LSTOBJ *LstObjCtor(LSTOBJ *o)
{
    LSTOBJ *self = o;

    LstNodeCtor(&self->node);
    self->vtbl = (LSTOBJVTBL *)lbl_1_data_C4;
    self->type = 0;
    fn_1_1ED2C(self, &lbl_1_bss_1AC);
    return self;
}

#pragma dont_inline reset

u8 *fn_1_C80(u8 *thisP, s16 del);
s32 fn_1_267C();
M725GAME *fn_1_2398(M725GAME *thisP, s16 del);
void fn_1_4490(M784S16VEC *v, u32 n);
s16 fn_1_2E68(u8 *thisP, s32 volatile dataNum);
s16 fn_1_4BD0(u8 *thisP, s32 volatile dataNum);
s16 fn_1_5AE4(u8 *thisP, s32 volatile dataNum);
s16 fn_1_DE0C(u8 *thisP, s32 volatile dataNum);
s32 fn_1_EE60();
s32 fn_1_E440();
#pragma dont_inline off
static s32 AngToFix(f64 a)
{
    return (s32)(182.04444444444445 * a);
}
static s32 FixDiff(s32 a, s32 b)
{
    return ((a - b - 0x8000) & 0xFFFF) - 0x8000;
}
static f32 FixToAng(s32 w)
{
    return 0.0054931640625 * w;
}
#pragma dont_inline reset
f32 fn_1_0(f64 a, f64 b)
{
    s32 ia = AngToFix(a);
    s32 ib = AngToFix(b);
    s32 d = FixDiff(ia, ib);

    return FixToAng(d);
}
f64 fn_1_B8(f64 a, f64 b, f64 limit){
    f32 d = fn_1_0(a, b);
    f64 r;

    if (d < -limit) {
        r = -limit;
    } else if (d > limit) {
        r = limit;
    } else {
        r = d;
    }
    return r;
}

#define M725_DOT(a, b) ((f64)(a)->z * (f64)(b)->z + ((f64)(a)->x * (f64)(b)->x + (f64)(a)->y * (f64)(b)->y))
f64 fn_1_21C(Vec *a, Vec *b){
    return M725_DOT(a, b);
}

#pragma dont_inline off
f64 fn_1_24C(Vec *a, Vec *b, Vec *p, Vec *out){
    Vec d;
    f64 len2b;
    f64 len2;
    f64 da;
    f64 dp;
    f64 t;

    PSVECSubtract(b, a, &d);
    len2 = M725_DOT(&d, &d);
    len2b = len2;
    da = M725_DOT(a, &d);
    dp = M725_DOT(p, &d);
    t = (dp - da) / len2b;
    PSVECScale(&d, &d, t);
    PSVECAdd(a, &d, out);
    return t;
}

static f64 fn_1_159C_39C(Vec *a, Vec *b, Vec *p, Vec *out)
{
    Vec d;
    f64 len2;
    f64 len2b;
    f64 da;
    f64 dp;
    f64 t;

    PSVECSubtract(b, a, &d);
    len2 = M725_DOT(&d, &d);
    len2b = len2;
    da = M725_DOT(a, &d);
    dp = M725_DOT(p, &d);
    t = (dp - da) / len2b;
    PSVECScale(&d, &d, t);
    PSVECAdd(a, &d, out);
    return t;
}
u8 fn_1_39C(Vec *a, Vec *volatile b, Vec *p, Vec *out){
    f64 t = fn_1_159C_39C(a, b, p, out);

    return t >= 0.0 && t <= 1.0;
}

f64 fn_1_58C(Vec *a, Vec *volatile b, Vec *p, Vec *out){
    if (fn_1_39C(a, b, p, out)) {
        f32 dx = p->x - out->x;
        f32 dy = p->y - out->y;
        f32 dz = p->z - out->z;

        return sqrt((f64)dz * (f64)dz + ((f64)dx * (f64)dx + (f64)dy * (f64)dy));
    }
    return -1.0;
}

#pragma dont_inline off
static M702LISTOWNER *PartMgrGet_9F0(void)
{
    return lbl_1_bss_14;
}

/* Spawns `n` particles at pos (creates the particle manager singleton on first use). */
void fn_1_9F0(Vec *pos, s32 n){
    M702LISTOWNER *mgr = PartMgrGet_9F0();

    if (mgr == 0) {
        M702LISTOWNER *o = fn_1_1383C(0x24);

        if (o != 0) {
            o = fn_1_A78(o);
        }
        mgr = o;
    }
    fn_1_D9C(mgr, pos, n);
}

#pragma dont_inline reset
#define lbl_1_data_44 (*(u8 (*)[0x20])lbl_1_data_44)
void *fn_1_A78(M702LISTOWNER *thisP){
    M702LISTOWNER *b;
    M702LIST *l1;
    M702LIST *l2;

    lbl_1_bss_14 = thisP;
    b = thisP;
    fn_1_1C5C8((M702OBJ *)b, 5);
    fn_1_1EB5C((M702HOOK *)b->hook);
    b->vtbl = lbl_1_data_44;
    b->vtbl14 = lbl_1_data_44 + 0x10;
    thisP->vtbl = lbl_1_data_20;
    thisP->vtbl14 = lbl_1_data_20 + 0x10;
    l1 = &thisP->list;
    l2 = l1;
    fn_1_1E50(l2);
    fn_1_20DF4((M702MODELREC *)thisP->hook, 2);
    fn_1_1AF8((M702MODELREC *)thisP->hook, 3);
    {
        M702LISTNODE *n0 = &thisP->list.head;
        M702LISTNODE *n1 = n0;
        M702LISTNODE *end = n1;
        M702LISTNODE **pe = &end;
        M702LISTNODE *h = &thisP->list.head;
        M702LISTNODE *bb = h->next;
        M702LISTNODE *begin = bb;
        M702LISTNODE **pb = &begin;
        M702LISTNODE *out;

        fn_1_2498(&out, &thisP->list, pb, pe);
    }
    return thisP;
}
#undef lbl_1_data_44

void *fn_1_B58(M753LIST *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                M753LISTNODE *h;
                M753LISTNODE *b;
                M753LISTNODE *n1;
                M753LISTNODE *n0;
                M753LISTNODE *end;
                M753LISTNODE **pe;
                M753LISTNODE *begin;
                M753LISTNODE **pb;
                M753LISTNODE *out;

                n0 = &thisP->head;
                n1 = n0;
                end = n1;
                pe = &end;
                h = &thisP->head;
                b = h->next;
                begin = b;
                pb = &begin;

                fn_1_1AF8(&out, thisP, pb, pe);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void *fn_1_BF0(M753LIST *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            M753LISTNODE *n0 = &thisP->head;
            M753LISTNODE *n1 = n0;
            M753LISTNODE *end = n1;
            M753LISTNODE **pe = &end;
            M753LISTNODE *h = &thisP->head;
            M753LISTNODE *b = h->next;
            M753LISTNODE *begin = b;
            M753LISTNODE **pb = &begin;
            M753LISTNODE *out;

            fn_1_1AF8(&out, thisP, pb, pe);
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

/* Particle manager dtor: frees every particle, then the hook and base. */
u8 *fn_1_C80(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)(thisP + 8) = lbl_1_data_20;
        *(void **)(thisP + 0x14) = lbl_1_data_20 + 0x10;
        if (thisP + 0x18 != 0) {
            if (thisP + 0x18 != 0) {
                if (thisP + 0x18 != 0) {
                    u8 *hdr;
                    u8 *fv;
                    u8 *h2;
                    u8 *h;
                    u8 **pl;
                    u8 **pf;
                    u8 *last;
                    u8 *first;
                    u8 *out;

                    h = thisP + 0x1C;
                    h2 = h;
                    last = h2;
                    pl = &last;
                    hdr = thisP + 0x1C;
                    fv = *(u8 **)(hdr + 4);
                    first = fv;
                    pf = &first;
                    fn_1_1AF8(&out, thisP + 0x18, pf, pl);
                }
            }
        }
        if (thisP != 0) {
            *(void **)(thisP + 8) = lbl_1_data_44;
            *(void **)(thisP + 0x14) = lbl_1_data_44 + 0x10;
            fn_1_1EBB0((M784HOOK *)(thisP + 0x10), 0);
            fn_1_1C6A4(thisP, 0);
        }
        if (thisP != 0) {
            lbl_1_bss_14 = 0;
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_EEC(u8 *m){
    u8 *volatile it;
    u8 *volatile end;

    it = *(u8 **)(m + 8);
    end = m + 4;
    while (it != end) {
        fn_1_1120(*(void **)(it + 8));
        it = *(u8 **)(it + 4);
    }
}

#pragma dont_inline reset
void fn_1_FAC(void *thisP){
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT_NULL, GX_DF_NONE, GX_AF_NONE);
    GXSetNumTexGens(0);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ONE);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_RASA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_NONE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_128);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_140);
    GXSetArray(GX_VA_POS, lbl_1_rodata_180, 3);
    GXSetArray(GX_VA_CLR0, lbl_1_rodata_1C0, 2);
}

#pragma dont_inline on
extern u8 lbl_1_rodata_120[];
void fn_1_1120(void){
    GXCallDisplayList(lbl_1_rodata_120, 32);
}

void fn_1_150C(M702FLAKE *obj, Mtx cam, Mtx base){
    Mtx m;
    Mtx s;
    f32 a = obj->d.y;
    f32 b = a;

    PSMTXTransApply(base, m, obj->pos.x, obj->pos.y, obj->pos.z);
    PSMTXScale(s, b, b, b);
    PSMTXConcat(m, s, m);
    PSMTXConcat(cam, m, m);
    GXLoadPosMtxImm(m, 0);
}

#pragma dont_inline off
M784MODELREC *fn_1_16EC(M784MODELREC *r, s16 del){
    if (r != 0) {
        if (r != 0) {
            fn_1_20A18((M784MODELREC *)r, -1);
        }
        if (del > 0) {
            fn_1_1393C(r);
        }
    }
    return r;
}

#pragma dont_inline on
#define lbl_1_bss_10 (*(s32 *)lbl_1_bss_10)
void *fn_1_18D8(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(u8 **)(thisP + 8) = lbl_1_data_0;
        if ((M784MODELREC *)(thisP + 0x10) != 0) {
            if ((M784MODELREC *)(thisP + 0x10) != 0) {
                fn_1_20A18((M784MODELREC *)(thisP + 0x10), -1);
            }
        }
        fn_1_1C6A4(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

/* Kills the object (virtual dtor) once its model reports done. */
void fn_1_1960(u8 *thisP)
{
    if (fn_1_21D64(thisP + 0x10) != 0) {
        LSTOBJ *self = (LSTOBJ *)thisP;

        if (self != 0) {
            self = self->vtbl->dtor(self, 1);
        }
    }
}

CAMOBJ *fn_1_19CC(CAMOBJ *thisP, s16 del){
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_10;
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20A18(&thisP->model, -1);
            }
        }
        fn_1_1C6A4(&thisP->base, 0);
        if (thisP != 0) {
            lbl_1_bss_10 = 0;
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_bss_10

#pragma dont_inline reset
asm void fn_1_1A6C()
{
    nofralloc
    blr
}

void *fn_1_1A70(M753LIST *thisP, s16 del){
    if (thisP != 0) {
        M753LISTNODE *out;
        M753LISTNODE *h = &thisP->head;
        M753LISTNODE *b = h->next;
        M753LISTNODE *begin = b;
        M753LISTNODE *n0 = &thisP->head;
        M753LISTNODE *n1 = n0;
        M753LISTNODE *end = n1;
        M753LISTNODE **pe = &end;
        M753LISTNODE **pb = &begin;

        fn_1_1AF8(&out, thisP, pb, pe);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_1AF8(M753LISTNODE **out, M753LIST *list, M753LISTNODE **first, M753LISTNODE **last){
    M753LISTNODE **o1;
    M753LISTNODE **o2;

    if (*first == *last) {
        *out = *last;
        o1 = out;
        o2 = o1;
    } else {
        M753LISTNODE *l = (*last)->prev;
        M753LISTNODE *f = *first;

        f->prev->next = l->next;
        l->next->prev = f->prev;
        while (*first != *last) {
            u8 *d0 = (u8 *)*first + 8;
            u8 *d1 = d0;
            M753LISTNODE *node = *first;

            *first = (*first)->next;
            fn_1_1393C(node);
            {
                M753LIST **pl = &list;
                M753LIST *lp = *pl;

                lp->count--;
            }
        }
        *out = *last;
        o1 = out;
        o2 = o1;
    }
}

/* list::erase(it): unlinks and frees the node, returns the next one. */
u8 **fn_1_1BD4(u8 **out, u8 *list, u8 **it)
{
    u8 *node = *it;

    *it = *(u8 **)(*it + 4);
    *(u8 **)(*(u8 **)node + 4) = *(u8 **)(node + 4);
    *(u8 **)*(u8 **)(node + 4) = *(u8 **)node;
    fn_1_1393C(node);
    (*(s32 *)list)--;
    *out = *it;
    return out;
}

#pragma dont_inline on
s32 fn_1_1C5C(M702PARTNODE **volatile out, M702LIST *list, M702PARTNODE **volatile pos, M702PART *val){
    struct {
        u8 c;
        M702PARTNODE *node;
        M702LISTNODE *head;
    } ins;
    M702PARTNODE *volatile owned;
    M702PARTNODE *volatile alias;
    M702PARTNODE *n;
    M702PARTNODE *n1;
    M702PARTNODE *n2;
    M702PART *volatile dst;
    M702LISTNODE *volatile h1;
    M702LISTNODE *volatile h2;
    M702PARTNODE *np;
    M702PARTNODE *np2;
    M702PARTNODE *at;
    M702PARTNODE *taken;
    M702LIST *l2;
    volatile u8 c0 = lbl_1_bss_E;
    volatile u8 c1 = c0;

    h1 = (M702LISTNODE *)&list->head;
    h2 = (M702LISTNODE *)&list->head;
    h2 = h2;
    n = fn_1_1383C(sizeof(M702PARTNODE));
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_64);
        fn_800F6464();
    }
    n1 = n;
    n2 = n1;
    ins.c = c1;
    ins.node = n2;
    ins.head = (M702LISTNODE *)h1;
    owned = ins.node;
    dst = &owned->part;
    if (dst != 0) {
        M702PART *d = dst;

        d->pos = val->pos;
        d->vel = val->vel;
        d->scale = val->scale;
        dst = d;
    }
    taken = owned;
    owned = 0;
    np2 = taken;
    np = np2;
    at = *pos;
    at->prev->next = np;
    np->prev = at->prev;
    at->prev = np;
    np->next = at;
    l2 = list;
    l2->count++;
    *out = np;
    if (owned != 0) {
        M702PARTNODE *volatile pp = (M702PARTNODE *)&owned;
        M702PARTNODE *q = owned;

        fn_1_1393C(q);
    }
    return 0;
}

#pragma dont_inline reset
void fn_1_1E50(M753LIST *list){
    M753LISTNODE *node;
    M753LISTNODE *self;

    list->count = 0;
    node = &list->head;
    self = node;
    self->next = self;
    self->prev = self;
}

#pragma dont_inline on
/* Static init: the model record lbl_1_bss_C starts empty and is released at exit. */
void fn_1_1E84(void)
{
    M784MODELREC *r;

    lbl_1_bss_C.model = -1;
    r = &lbl_1_bss_C;
    fn_1_1366C(r, fn_1_22B4, (void **)lbl_1_bss_0);
}

#pragma dont_inline reset
#define lbl_1_data_44 (*(u8 (*)[])lbl_1_data_44)
M784MARK *fn_1_1ED8(M784MARK *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_44;
        thisP->vtbl14 = lbl_1_data_44 + 0x10;
        fn_1_1EBB0((struct M784Hook_s *)thisP->sub10, 0);
        fn_1_1C6A4(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_data_44

M784VIEW *fn_1_1F58(M784VIEW *thisP, s16 del){
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#define lbl_1_bss_10 (*(void * *)lbl_1_bss_10)
M784VIEW *fn_1_1FB4(M784VIEW *thisP, s16 del){
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_bss_10

#pragma dont_inline on
void fn_1_2010(M783RAMP *r, f32 volatile to, s32 volatile total){
    fn_1_2054(r, total, r->value, to);
}

void fn_1_2054(M783RAMP *r, s32 total, f32 a, f32 b){
    r->total = total;
    r->cur = 0;
    if (total == 0) {
        r->value = b;
        r->from = b;
        r->to = b;
    } else {
        r->value = a;
        r->from = a;
        r->to = b;
    }
}

#pragma dont_inline reset
f32 fn_1_2088(M783RAMP *r){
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

#pragma dont_inline off
s32 fn_1_2168(s32 frames){
    return (1.0 / 60.0) * frames;
}

#pragma dont_inline reset
f64 fn_1_21B4(f64 x)
{
    return x * 3.141592653589793;
}

#pragma dont_inline on
f32 fn_1_21C8(f32 x){
    f32 t = 100.0f * x;

    return (1.0 / 60.0) * t;
}

#pragma dont_inline reset
f64 fn_1_2208(f64 sec)
{
    return 60.0 * sec;
}

M784MODELREC *fn_1_22B4(M784MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_20A18(thisP, -1);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

asm void fn_1_230C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_1ED8
}

asm void fn_1_2314(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_EEC
}

asm void fn_1_231C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_C80
}

extern u8 lbl_1_data_80[];
void *fn_1_24CE4(void *obj, u32 stackSize);
void *fn_1_24D60(void *obj, s16 del);
MGTIMER **fn_1_2538C(MGTIMER **t, s32 kind);
MGTIMER **fn_1_25424(MGTIMER **thisP, s16 del);

/* Game object ctor: shell, thread (0x8000 stack), vtables, event registry, timer. */
M725GAME *fn_1_2324(M725GAME *thisP)
{
    fn_1_1F960(&thisP->shell);
    fn_1_24CE4(thisP->thread, 0x8000);
    thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_80;
    *(void **)thisP->thread = lbl_1_data_80 + 0x18;
    fn_1_1C710(&thisP->events);
    fn_1_2538C(&thisP->timer.timer, 0);
    return thisP;
}

/* Game object dtor. */
M725GAME *fn_1_2398(M725GAME *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->shell.vtbl = (GAMESHELLVTBL *)lbl_1_data_80;
        *(void **)thisP->thread = lbl_1_data_80 + 0x18;
        fn_1_25424(&thisP->timer.timer, -1);
        fn_1_1C820(&thisP->events, -1);
        fn_1_24D60(thisP->thread, 0);
        fn_1_1F9E4(&thisP->shell, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_2430(M725GAME *thisP, OMOBJMAN *objMan){
    s32 i;
    s32 teamIdx;
    void *stage;
    void *camera;
    void *spawnA;
    void *obj4;
    void *spawnB;
    void *obj6;
    void *obj7;
    void *obj8;
    void *p1;
    void *p2;
    void *p3;
    u8 found;
    s32 grp;

    fn_1_24044(OSGetTick());
    stage = fn_1_1383C(0x6254);
    if (stage != 0) {
        stage = fn_1_7D20(stage);
    }
    camera = fn_1_1383C(0x84);
    if (camera != 0) {
        camera = fn_1_783C(camera);
    }
    spawnA = fn_1_1383C(0x10);
    if (spawnA != 0) {
        spawnA = fn_1_47A0(spawnA);
    }
    obj4 = fn_1_1383C(0x14);
    if (obj4 != 0) {
        obj4 = fn_1_8904(obj4);
    }
    spawnB = fn_1_1383C(0x10);
    if (spawnB != 0) {
        spawnB = fn_1_572C(spawnB);
    }
    obj6 = fn_1_1383C(0x10);
    if (obj6 != 0) {
        obj6 = fn_1_2968(obj6);
    }
    obj7 = fn_1_1383C(0x10);
    if (obj7 != 0) {
        obj7 = fn_1_DA44(obj7);
    }
    obj8 = fn_1_1383C(0x20);
    if (obj8 != 0) {
        obj8 = fn_1_67F4(obj8);
    }
    fn_1_174C();
    teamIdx = 0;
    found = 0;
    for (i = 0; i < 4; i++) {
        grp = GwPlayerConf[i].grp;
        if (grp == 0 && found == 0) {
            p1 = fn_1_1383C(0x44);
            if (p1 != 0) {
                p1 = fn_1_97E4(p1, i);
            }
            found = 1;
        } else {
            if (teamIdx == 3) {
                p2 = fn_1_1383C(0x44);
                if (p2 != 0) {
                    p2 = fn_1_97E4(p2, i);
                }
                (void)0; // MATCH HACK
            } else {
                p3 = fn_1_1383C(0xB8);
                if (p3 != 0) {
                    p3 = fn_1_ABDC(p3, i, teamIdx);
                }
            }
            teamIdx++;
        }
    }
    CharEffectLayerSet(5);
}

#pragma dont_inline on
void fn_1_263C(M725GAME *thisP){
    fn_1_24E0C(thisP->thread, 0);
    fn_1_1F768();
    fn_1_9C38();
    fn_1_B128();
    fn_1_1CCD4();
}

/* Game vtable: result phase. Posts request 3, waits, picks the winner, then request 4 and waits again. */
void fn_1_2798(M725GAME *thisP)
{
    u8 win;

    fn_1_1F644(3);
    fn_1_1FF40();
    fn_1_9CA4();
    fn_1_B364();
    while (fn_1_1FFA0() == 0) {
        fn_1_24E90(thisP->thread, 0);
    }
    win = fn_1_B2D8();
    fn_1_1F644(4);
    HuAudJinglePlay(0x68);
    fn_1_9E40(win);
    if (win == 0) {
        fn_1_B6A4();
    }
    fn_1_2001C();
    while (fn_1_1FFA0() == 0) {
        fn_1_24E90(thisP->thread, 0);
    }
}

u8 fn_1_2850(M725GAME *volatile thisP){
    u8 done = 1;

    if (fn_1_B254(&thisP->timer) == 0 && fn_1_A56C() == 0) {
        done = 0;
    }
    return done;
}

#pragma dont_inline off
void fn_1_28AC(void){
    fn_1_9740();
    fn_1_AB38();
    fn_1_1F7D8();
}

#pragma dont_inline reset
s32 fn_1_28D4(s32 sec)
{
    return sec * 60;
}

extern s32 lbl_1_bss_18;
extern s32 lbl_1_bss_1C;
extern s32 lbl_1_bss_20;
void fn_1_28DC(void)
{
    lbl_1_bss_18 = 120;
    lbl_1_bss_1C = (s32)fn_1_2208(3.5);
    lbl_1_bss_20 = (s32)fn_1_2208(3.5);
}

asm void fn_1_2958(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_267C
}

asm void fn_1_2960(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_2398
}

#define lbl_1_data_C4 (*(u8 (*)[])lbl_1_data_C4)
#pragma dont_inline off
/* Object pool owner (singleton lbl_1_bss_38): creates six fn_1_2B14 objects. */
void *fn_1_2968(u8 *thisP)
{
    u8 *p;
    void *o;

    LstObjCtor((LSTOBJ *)thisP);
    p = thisP + 0x10;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_38 = p;
    *(u8 **)(thisP + 8) = lbl_1_data_B0;
    {
        s32 i;

        for (i = 0; i < 6; i++) {
            if ((o = fn_1_1383C(0x5C)) != 0) {
                o = fn_1_2B14(o);
            }
        }
    }
    return thisP;
}
#pragma dont_inline reset

RING *fn_1_2A2C(RING *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_B0;
        fn_1_2F00();
        if (&thisP->grp != 0) {
            lbl_1_bss_38 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_C4;
            if (thisP != 0) {
                fn_1_1EC74(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_data_C4

#pragma dont_inline off
void fn_1_2ACC(){
    fn_1_3020();
}

#pragma dont_inline reset
void fn_1_2AEC(M725FIELD *thisP, s32 phase){
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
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

#define lbl_1_bss_68 (*(u8 (*)[])lbl_1_bss_68)
void *fn_1_2B14(u8 *thisP)
{
    u8 *base = thisP;
    s32 *vec;

    fn_1_1EC68(base);
    vec = (s32 *)(thisP + 8);
    vec[0] = 0;
    vec[1] = 0;
    vec[2] = 0;
    fn_1_205B4(thisP + 0x18, 0x6D0010);
    *(u8 *)(thisP + 0x1B) = 1;
    *(s32 *)(thisP + 0x4C) = 0;
    *(s32 *)(thisP + 0x54) = 0;
    fn_1_1ED2C(thisP, lbl_1_bss_68);
    *(s32 *)(thisP + 0xC) = 0;
    fn_1_4490(thisP + 8, 2);
    fn_1_2E68(thisP, 0x6D0011);
    fn_1_2E68(thisP, 0x6D0012);
    *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x24) = 0.0f;
    *(f32 *)(thisP + 0x40) = *(f32 *)(thisP + 0x44) = *(f32 *)(thisP + 0x48) = 0.0f;
    *(s32 *)(thisP + 0x14) = -1;
    fn_1_20DF4(thisP + 0x18, 2);
    fn_1_20E2C(thisP + 0x18, 1);
    fn_1_20A60(thisP + 0x18, 1);
    fn_1_20A60(thisP + 0x18, 0x4000);
    fn_1_39F4(thisP, 0, 0);
    return thisP;
}
#undef lbl_1_bss_68

M784INTVEC *fn_1_2C68(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1393C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_2CFC(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1393C(d);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
M784SOLVE *fn_1_2D88(M784SOLVE *s, s16 del){
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_1EC74(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(s);
        }
    }
    return s;
}

#pragma dont_inline reset
s16 fn_1_2E68(u8 *thisP, s32 volatile dataNum)
{
    s16 model = (s16)(s32)*(s16 *)(thisP + 0x18);
    s16 mot = Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    u16 **dp = (u16 **)(thisP + 0x10);
    u16 *at = *dp + *(s32 *)(thisP + 0xC);

    fn_1_40E0((M784S16VEC *)(thisP + 0x8), at, 1, (u16 *)&mot);
    return mot;
}

#define lbl_1_bss_68 (*(LNODE *)lbl_1_bss_68)
void fn_1_3020(void)
{
    fn_1_46E0(&lbl_1_bss_68, (void (*)(M725SHOT2 *))fn_1_3078);
    fn_1_46E0(&lbl_1_bss_68, (void (*)(M725SHOT2 *))fn_1_30A0);
    fn_1_46E0(&lbl_1_bss_68, (void (*)(M725SHOT2 *))fn_1_30C8);
}
#undef lbl_1_bss_68

void fn_1_3078(M784MARK *thisP){
    fn_1_3AB0(thisP);
}

void fn_1_30A0(M784MARK *thisP){
    fn_1_35D8(thisP);
}

void fn_1_30C8(M784MARK *thisP){
    fn_1_3544(thisP);
}

#pragma dont_inline off
#define lbl_1_bss_68 (*(LNODE *)lbl_1_bss_68)
u8 fn_1_31F8(void){
    LNODE *tmp = lbl_1_bss_68.next;
    LNODE *tmp2 = tmp;
    M725PLAYER *p = (M725PLAYER *)tmp2;
    LNODE *end = &lbl_1_bss_68;
    u8 draw = 1;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->win != 0) {
            fn_1_A894(p);
            draw = 0;
        } else {
            fn_1_A850(p);
        }
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
    return draw;
}
#undef lbl_1_bss_68

#pragma dont_inline reset
void fn_1_3544(u8 *thisP)
{
    if (*(u8 *)(thisP + 0x1B) == 0) {
        if ((fn_1_24074() & 0x1F) == 0) {
            fn_1_9F0((Vec *)(thisP + 0x1C), 3);
        }
        fn_1_20C10(thisP + 0x18, thisP + 0x40);
        fn_1_20B80(thisP + 0x18, thisP + 0x1C);
    }
}

void fn_1_35AC(f32 *p)
{
    if (p[8] > 840.0) {
        p[8] = 840.0f;
    }
}

#define lbl_1_bss_68 (*(f64 *)lbl_1_bss_68)
u8 fn_1_35D8(PLAYER *self, Vec *a, Vec *b, Vec *outA, Vec *outB){
    f32 dx;
    f32 dz;
    f64 d;
    f64 ux;
    f64 uz;
    f64 mx;
    f64 mz;

    if (lbl_1_bss_68 == 0) {
        lbl_1_bss_68 = 400.0;
        lbl_1_bss_68 = 1;
    }
    dx = b->x - a->x;
    dz = b->z - a->z;
    d = sqrt(dx * dx + dz * dz);
    if (d > lbl_1_bss_68 || d == 0.0) {
        outA->x = 0.0f;
        outA->y = 0.0f;
        outA->z = 0.0f;
        outB->x = 0.0f;
        outB->y = 0.0f;
        outB->z = 0.0f;
        return 0;
    }
    ux = dx * lbl_1_bss_68 / d;
    uz = dz * lbl_1_bss_68 / d;
    mx = 0.5 * (b->x + a->x);
    mz = 0.5 * (b->z + a->z);
    ux = ux * 0.5;
    uz = uz * 0.5;
    outA->x = mx - ux - a->x;
    outA->z = mz - uz - a->z;
    outB->x = mx + ux - b->x;
    outB->z = mz + uz - b->z;
    return 1;
}
#undef lbl_1_bss_68

#pragma dont_inline off
static void fn_1_20BE8_39F4(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}
void fn_1_39F4(M725PLAYER *thisP, s32 motIdx, u8 volatile loop){
    s16 *m = (s16 *)fn_1_4068(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_20BE8_39F4(&thisP->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

#pragma dont_inline reset
void *fn_1_3E68(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_38 = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
#define lbl_1_data_C4 (*(u8 (*)[])lbl_1_data_C4)
void *fn_1_3EC4(void *obj, s16 del){
    if (obj != 0) {
        ((M784OBJ *)obj)->vtbl = (void **)lbl_1_data_C4;
        if (obj != 0) {
            fn_1_1EC74((LNODE *)obj, 0);
        }
        if (del > 0) {
            fn_1_1393C(obj);
        }
    }
    return obj;
}
#undef lbl_1_data_C4

#pragma dont_inline off
void *fn_1_3F30(M784VEC *v, s16 del){
    if (v != 0) {
        fn_1_1EC74(v, 0);
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

#pragma dont_inline reset
asm void fn_1_3F88()
{
    nofralloc
    blr
}

M784INTVEC *fn_1_3F8C(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1393C(d);
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void *fn_1_4010(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

extern char lbl_1_data_D8[];
s16 *fn_1_4068(M784S16VEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], lbl_1_data_D8);
        fn_800F6464();
    }
    {
        s16 **dp = (s16 **)&thisP->data;

        return *dp + idx;
    }
}

#pragma dont_inline off
void fn_1_40E0(M784S16VEC *v, u16 *pos, u32 n, u16 *val){
    u16 *end;
    u16 *dst;
    u16 *old;
    u16 *buf;
    u16 *nd;
    u16 *nd2;
    u16 *p;
    u32 elemsAfter;
    s32 idx;
    s32 newCount;
    u32 max;
    u32 cap;
    u32 k;
    s32 c1;
    s32 c2;
    u32 vcap;

    if (n != 0) {
        {
            M784S16VEC *volatile vt = v;
            volatile u32 m1 = 0x7FFFFFFF;
            volatile u32 m2 = m1;
            volatile u32 m3 = m2;

            max = m3;
        }
        if (n > max || (u32)v->count > max - n) {
            fprintf(&__files[2], lbl_1_data_F6);
            fn_800F6464();
        }
        {
            M784S16VEC *volatile cv = v;

            vcap = cv->unk0;
        }
        if (v->count + n <= vcap) {
            {
                u16 **volatile epd = &v->data;
                u16 *volatile ev = *epd + v->count;

                end = ev;
            }
            elemsAfter = end - pos;
            if (end - (elemsAfter - n) <= val && val < end) {
                val += n;
            }
            if (elemsAfter != 0) {
                dst = end + n;
                c1 = end - pos;
                dst = dst - c1;
                memmove(dst, pos, c1 * 2);
            }
            dst = pos;
            for (k = n; k != 0; k--) {
                *dst = *val;
                dst++;
            }
            v->count += n;
        } else {
            {
                u16 **volatile bpd = &v->data;
                u16 *volatile bv = *bpd;

                idx = pos - bv;
            }
            {
                u16 **volatile opd = &v->data;

                old = *opd;
            }
            newCount = v->count + n;
            {
                M784S16VEC *volatile ca = v;
                volatile u32 ct;

                if (ca->unk0 != 0) {
                    M784S16VEC *volatile cb = v;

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
            {
                u16 **volatile apd = &v->data;
                M784S16VEC *volatile av = v;
                u16 *volatile ap = fn_1_1383C(cap * 2);
                u16 *volatile ap2;

                if (ap == 0) {
                    fprintf(&__files[2], lbl_1_data_113);
                    fn_800F6464();
                }
                ap2 = ap;
                *apd = ap2;
            }
            {
                u16 **volatile fpd = &v->data;

                dst = *fpd + idx;
            }
            for (k = n; k != 0; k--) {
                *dst = *val;
                dst++;
            }
            if (old != 0) {
                nd = S16V_Begin(v);
                c1 = (old + idx) - old;
                memcpy(nd, old, c1 * 2);
                nd2 = S16V_Begin(v) + (idx + n);
                c2 = (old + v->count) - (old + idx);
                memcpy(nd2, old + idx, c2 * 2);
                fn_1_1393C(old);
            }
            v->count = newCount;
            v->unk0 = cap;
        }
    }
}

#pragma dont_inline reset
#define lbl_1_bss_68 (*(f32 *)lbl_1_bss_68)
extern char lbl_1_data_12D[];
/* std::vector<s16>::reserve(n). */
void fn_1_4490(M784S16VEC *v, u32 n)
{
    if (n > (u32)v->unk0) {
        u16 *old;
        u16 *nbuf;

        if (n > 0x7FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_12D);
            fn_800F6464();
        }
        old = v->data;
        nbuf = fn_1_1383C(n * sizeof(u16));
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_113);
            fn_800F6464();
        }
        v->data = nbuf;
        if (old != 0) {
            u16 *dst = v->data;
            u16 *end = old + v->count;
            s32 cnt = end - old;

            memcpy(dst, old, cnt * sizeof(u16));
            fn_1_1393C(old);
        }
        v->unk0 = n;
    }
}

void fn_1_45B8(void){
    lbl_1_bss_50 = fn_1_2208(2);
    lbl_1_bss_54 = (s32)fn_1_2208(3.5);
    lbl_1_bss_58 = (s32)fn_1_2208(3.5);
    lbl_1_bss_68 = 0.27240694f;
    lbl_1_bss_5C = 100.0f;
}
#undef lbl_1_bss_68

f32 fn_1_4674(f32 sec)
{
    return 60.0f * sec;
}

void *fn_1_4688(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_46E0(LNODE *list, void (*volatile func)(M725SHOT2 *)){
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_4740(tmp2, end, func);
}

void fn_1_4740(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *)){
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

#define lbl_1_data_C4 (*(u8 (*)[])lbl_1_data_C4)
#pragma dont_inline off
/* Spawner object (singleton lbl_1_bss_34): creates its actor (fn_1_4938). */
void *fn_1_47A0(u8 *thisP)
{
    u8 *p;
    void *o;

    LstObjCtor((LSTOBJ *)thisP);
    p = thisP + 0x10;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_34 = p;
    *(u8 **)(thisP + 8) = lbl_1_data_150;
    o = fn_1_1383C(0x58);
    if (o != 0) {
        o = fn_1_4938(o);
    }
    return thisP;
}
#pragma dont_inline reset

RING *fn_1_4850(RING *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_150;
        fn_1_4C68();
        if (&thisP->grp != 0) {
            lbl_1_bss_34 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_C4;
            if (thisP != 0) {
                fn_1_1EC74(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_data_C4

#pragma dont_inline off
void fn_1_48F0(){
    fn_1_4D88();
}

#pragma dont_inline reset
void fn_1_4910(M725FIELD *thisP, s32 phase){
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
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

#define lbl_1_bss_90 (*(u8 (*)[])lbl_1_bss_90)
void *fn_1_4938(u8 *thisP)
{
    u8 *base = thisP;
    s32 *vec;
    f32 fr;

    fn_1_1EC68(base);
    vec = (s32 *)(thisP + 8);
    vec[0] = 0;
    vec[1] = 0;
    vec[2] = 0;
    fn_1_205B4(thisP + 0x18, 0x6D000D);
    *(u8 *)(thisP + 0x1B) = 1;
    *(s32 *)(thisP + 0x50) = 0;
    fn_1_1ED2C(thisP, lbl_1_bss_90);
    *(s32 *)(thisP + 0xC) = 0;
    fn_1_4490(thisP + 8, 2);
    fn_1_4BD0(thisP, 0x6D000E);
    fn_1_4BD0(thisP, 0x6D000F);
    *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x24) = 0.0f;
    *(f32 *)(thisP + 0x40) = *(f32 *)(thisP + 0x44) = *(f32 *)(thisP + 0x48) = 0.0f;
    *(s32 *)(thisP + 0x14) = -1;
    fn_1_20DF4(thisP + 0x18, 4);
    fn_1_20E2C(thisP + 0x18, 1);
    fn_1_20A60(thisP + 0x18, 1);
    fn_1_20A60(thisP + 0x18, 0x4000);
    fn_1_20D74(thisP + 0x18, 1.5f);
    fr = (f32)fn_1_28D4(1);
    *(s32 *)(thisP + 0x54) = (s32)(fn_1_4674(fn_1_240F8()) + fr);
    fn_1_4F88(thisP, 0, 0);
    return thisP;
}
#undef lbl_1_bss_90

#pragma dont_inline on
M784SOLVE *fn_1_4AF0(M784SOLVE *s, s16 del){
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_1EC74(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(s);
        }
    }
    return s;
}

#pragma dont_inline reset
s16 fn_1_4BD0(u8 *thisP, s32 volatile dataNum)
{
    s16 model = (s16)(s32)*(s16 *)(thisP + 0x18);
    s16 mot = Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    u16 **dp = (u16 **)(thisP + 0x10);
    u16 *at = *dp + *(s32 *)(thisP + 0xC);

    fn_1_40E0((M784S16VEC *)(thisP + 0x8), at, 1, (u16 *)&mot);
    return mot;
}

void fn_1_4D88(void){
    fn_1_566C(&lbl_1_bss_10, fn_1_75C);
}

void fn_1_4DB8(M784MARK *thisP){
    fn_1_51FC(thisP);
}

void fn_1_4F2C(u8 *thisP)
{
    if ((fn_1_24074() & 1) == 0) {
        fn_1_9F0((Vec *)(thisP + 0x1C), 3);
    }
    fn_1_20C10(thisP + 0x18, thisP + 0x40);
    fn_1_20B80(thisP + 0x18, thisP + 0x1C);
}

#pragma dont_inline off
static void fn_1_20BE8_4F88(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}

void fn_1_4F88(M725PLAYER *thisP, s32 motIdx, u8 volatile loop){
    s16 *m = (s16 *)fn_1_4068(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_20BE8_4F88(&thisP->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

#define lbl_1_bss_90 (*(LNODE *)lbl_1_bss_90)
u8 fn_1_5044(void){
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    M725PLAYER *p;

    tmp = lbl_1_bss_90.next;
    tmp2 = tmp;
    p = (M725PLAYER *)tmp2;
    end = &lbl_1_bss_90;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (*(u8 *)((u8 *)p + 0x1b) != 0) {
            fn_1_50C0(p);
            return 1;
        }
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
    return 0;
}
#undef lbl_1_bss_90

#pragma dont_inline reset
void *fn_1_54A8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_34 = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void *fn_1_5504(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#define lbl_1_bss_90 (*(f32 *)lbl_1_bss_90)
void fn_1_555C(void){
    lbl_1_bss_78 = fn_1_2208(2);
    lbl_1_bss_7C = (s32)fn_1_2208(3.5);
    lbl_1_bss_80 = (s32)fn_1_2208(3.5);
    lbl_1_bss_90 = 0.27240694f;
    lbl_1_bss_84 = 100.0f;
}
#undef lbl_1_bss_90

void *fn_1_5614(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_566C(LNODE *list, void (*volatile func)(M725SHOT2 *)){
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_56CC(tmp2, end, func);
}

void fn_1_56CC(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *)){
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

#define lbl_1_data_C4 (*(u8 (*)[])lbl_1_data_C4)
#pragma dont_inline off
/* Spawner object (singleton lbl_1_bss_2C): creates its actor (fn_1_58C4). */
void *fn_1_572C(u8 *thisP)
{
    u8 *p;
    void *o;

    LstObjCtor((LSTOBJ *)thisP);
    p = thisP + 0x10;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_2C = p;
    *(u8 **)(thisP + 8) = lbl_1_data_210;
    o = fn_1_1383C(0x58);
    if (o != 0) {
        o = fn_1_58C4(o);
    }
    return thisP;
}
#pragma dont_inline reset

RING *fn_1_57DC(RING *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_210;
        fn_1_5B7C();
        if (&thisP->grp != 0) {
            lbl_1_bss_2C = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_C4;
            if (thisP != 0) {
                fn_1_1EC74(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_data_C4

#pragma dont_inline off
void fn_1_587C(){
    fn_1_5C9C();
}

#pragma dont_inline reset
void fn_1_589C(M725FIELD *thisP, s32 phase){
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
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

#define lbl_1_bss_B0 (*(u8 (*)[])lbl_1_bss_B0)
void *fn_1_58C4(u8 *thisP)
{
    u8 *base = thisP;
    s32 *vec;

    fn_1_1EC68(base);
    vec = (s32 *)(thisP + 8);
    vec[0] = 0;
    vec[1] = 0;
    vec[2] = 0;
    fn_1_205B4(thisP + 0x18, 0x6D0007);
    *(u8 *)(thisP + 0x1B) = 1;
    *(s32 *)(thisP + 0x50) = 0;
    fn_1_1ED2C(thisP, lbl_1_bss_B0);
    *(s32 *)(thisP + 0xC) = 0;
    fn_1_4490(thisP + 8, 2);
    fn_1_5AE4(thisP, 0x6D0008);
    fn_1_5AE4(thisP, 0x6D0009);
    *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x24) = *(f32 *)(thisP + 0x28) = 0.0f;
    *(f32 *)(thisP + 0x44) = *(f32 *)(thisP + 0x48) = *(f32 *)(thisP + 0x4C) = 0.0f;
    *(s32 *)(thisP + 0x14) = -1;
    fn_1_20DF4(thisP + 0x18, 2);
    fn_1_20A60(thisP + 0x18, 1);
    fn_1_20A60(thisP + 0x18, 0x4000);
    fn_1_5D34(thisP, 0, 0);
    return thisP;
}
#undef lbl_1_bss_B0

#pragma dont_inline on
M784SOLVE *fn_1_5A04(M784SOLVE *s, s16 del){
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_1EC74(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(s);
        }
    }
    return s;
}

#pragma dont_inline reset
s16 fn_1_5AE4(u8 *thisP, s32 volatile dataNum)
{
    s16 model = (s16)(s32)*(s16 *)(thisP + 0x18);
    s16 mot = Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    u16 **dp = (u16 **)(thisP + 0x10);
    u16 *at = *dp + *(s32 *)(thisP + 0xC);

    fn_1_40E0((M784S16VEC *)(thisP + 0x8), at, 1, (u16 *)&mot);
    return mot;
}

void fn_1_5C9C(void){
    fn_1_6734(&lbl_1_bss_10, fn_1_75C);
}

void fn_1_5CCC(M784MARK *thisP){
    fn_1_5FA4(thisP);
}

void fn_1_5CF4(DEB *thisP){
    fn_1_20C10((u8 *)thisP + 0x18, (u8 *)thisP + 0x44);
    fn_1_20B80((u8 *)thisP + 0x18, (u8 *)thisP + 0x20);
}

#pragma dont_inline off
static void fn_1_20BE8_5D34(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}
void fn_1_5D34(M725PLAYER *thisP, s32 motIdx, u8 volatile loop){
    s16 *m = (s16 *)fn_1_4068(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_20BE8_5D34(&thisP->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

#define lbl_1_bss_B0 (*(LNODE *)lbl_1_bss_B0)
u8 fn_1_5DF0(void){
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    M725PLAYER *p;

    tmp = lbl_1_bss_B0.next;
    tmp2 = tmp;
    p = (M725PLAYER *)tmp2;
    end = &lbl_1_bss_B0;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (((u8 *)p)[0x1B] != 0) {
            fn_1_5E6C(p);
            return 1;
        }
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
    return 0;
}
#undef lbl_1_bss_B0

#pragma dont_inline reset
void *fn_1_659C(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_2C = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void *fn_1_65F8(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

extern s32 lbl_1_bss_98;
extern s32 lbl_1_bss_9C;
extern s32 lbl_1_bss_A0;
extern void *lbl_1_bss_A4;
void fn_1_6650(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_98 = fn_1_28D4(2);
    lbl_1_bss_9C = 210;
    lbl_1_bss_A0 = 210;
    l = (LNODE *)lbl_1_bss_B0;
    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_66DC, &lbl_1_bss_A4);
}

void *fn_1_66DC(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_6734(LNODE *list, void (*volatile func)(M725SHOT2 *)){
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_6794(tmp2, end, func);
}

void fn_1_6794(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *)){
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

#pragma dont_inline off
#define lbl_1_bss_24 (*(M725ITEMS * *)lbl_1_bss_24)
#define lbl_1_data_C4 (*(u8 (*)[16])lbl_1_data_C4)
extern Vec lbl_1_rodata_368[];
void *fn_1_6B58(void *thisP, M784MODELREC *parent, Vec *pos);
#pragma dont_inline off
static void S16VecBase(M784S16VEC *v)
{
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
}

static void S16VecCtor(M784S16VEC *v)
{
    M784S16VEC *self = v;

    S16VecBase(self);
}

static void ModelAttrOn_67F4(s16 model)
{
    s16 m = model;

    Hu3DModelAttrSet(m, 1);
}

/* Stage object (singleton lbl_1_bss_24): model 0x6D0003 with three motions and five child parts. */
void *fn_1_67F4(u8 *thisP)
{
    s32 i;
    u8 *p;
    void *o;

    LstObjCtor((LSTOBJ *)thisP);
    p = thisP + 0x10;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_24 = (void *)p;
    *(void **)(thisP + 8) = lbl_1_data_2D4;
    S16VecCtor((M784S16VEC *)(thisP + 0x10));
    fn_1_205B4(thisP + 0x1C, 0x6D0003);
    ModelAttrOn_67F4((s16)(s32)*(s16 *)(thisP + 0x1C));
    *(s32 *)(thisP + 0x14) = 0;
    fn_1_4490((M784S16VEC *)(thisP + 0x10), 3);
    fn_1_6958(thisP, 0x6D0004);
    fn_1_6958(thisP, 0x6D0005);
    fn_1_6958(thisP, 0x6D0006);
    for (i = 0; i < 5; i++) {
        o = fn_1_1383C(0x38);
        if (o != 0) {
            o = fn_1_6B58(o, (M784MODELREC *)(thisP + 0x1C), &lbl_1_rodata_368[i]);
        }
    }
    return thisP;
}
#pragma dont_inline reset

s16 fn_1_6958(u8 *thisP, s32 volatile dataNum)
{
    s16 model = (s16)(s32)*(s16 *)(thisP + 0x1C);
    s16 mot = Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    u16 **dp = (u16 **)(thisP + 0x18);
    u16 *at = *dp + *(s32 *)(thisP + 0x14);

    fn_1_40E0((M784S16VEC *)(thisP + 0x10), at, 1, (u16 *)&mot);
    return mot;
}

M725ITEMS *fn_1_69F0(M725ITEMS *thisP, s16 del){
    if (thisP != 0) {
        thisP->base.vtbl = lbl_1_data_2D4;
        fn_1_6E20();
        if (&thisP->model != 0) {
            if (&thisP->model != 0) {
                fn_1_20A18(&thisP->model, -1);
            }
        }
        if (&thisP->hook != 0) {
            if (&thisP->hook != 0) {
                fn_1_1393C(&thisP->hook, -1);
            }
        }
        if (&thisP->hook != 0) {
            lbl_1_bss_24 = NULL;
        }
        if (thisP != 0) {
            thisP->base.vtbl = lbl_1_data_C4;
            if (thisP != 0) {
                fn_1_1EC74(&thisP->base.node, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_bss_24
#undef lbl_1_data_C4

void fn_1_6B10(){
    fn_1_6F0C();
}

#pragma dont_inline reset
void fn_1_6B30(M725FIELD *thisP, s32 phase){
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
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

void *fn_1_6CE0(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void *fn_1_6D38(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        if ((M784MODELREC *)(thisP + 0x18) != 0) {
            if ((M784MODELREC *)(thisP + 0x18) != 0) {
                fn_1_20A18((M784MODELREC *)(thisP + 0x18), -1);
            }
        }
        if (thisP != 0) {
            fn_1_1EC74((LNODE *)thisP, 0);
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void fn_1_6DBC(void){
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    M725PLAYER *p;

    tmp = lbl_1_bss_CC.next;
    tmp2 = tmp;
    p = (M725PLAYER *)tmp2;
    end = &lbl_1_bss_CC;

    while ((LNODE *)p != end) {
        LNODE *next;

        fn_1_711C(p);
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
}

#pragma dont_inline reset
#pragma dont_inline off
void fn_1_6E20(void)
{
    while (!ListEmpty(&lbl_1_bss_CC)) {
        LNODE *tmp = lbl_1_bss_CC.prev;
        LNODE *tmp2 = tmp;
        u8 *o = (u8 *)tmp2;

        if (o != 0) {
            if ((M784MODELREC *)(o + 0x18) != 0) {
                if ((M784MODELREC *)(o + 0x18) != 0) {
                    fn_1_20A18((M784MODELREC *)(o + 0x18), -1);
                }
            }
            if (o != 0) {
                fn_1_1EC74((LNODE *)o, 0);
            }
            fn_1_1393C(o);
        }
    }
}
#pragma dont_inline reset

void fn_1_6F0C(void){
    fn_1_769C(&lbl_1_bss_10, fn_1_75C);
}

#pragma dont_inline on
void fn_1_6F3C(register M725ITEM *thisP){
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl fn_1_138F8
        nop
    }
    fn_1_53CC(thisP);
}

void fn_1_6F88(u8 *thisP)
{
    f64 rotY = (f32)(180.0 * (atan2(*(f32 *)(thisP + 0x20), -*(f32 *)(thisP + 0x28)) / M_PI));
    Vec rot;

    rot.x = 0.0f;
    rot.y = -rotY;
    rot.z = 0.0f;
    fn_1_20C10(thisP + 0x18, &rot);
    fn_1_20B80(thisP + 0x18, thisP + 0x20);
}

#pragma dont_inline off
void fn_1_7038(M725PLAYER *thisP, s32 motIdx, u8 volatile loop){
    s16 *m = (s16 *)fn_1_4068(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_21D64(&thisP->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

#pragma dont_inline reset
extern void *lbl_1_bss_C0;
void fn_1_7590(void)
{
    LNODE *l = (LNODE *)&lbl_1_bss_CC;
    LNODE *l2;

    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_75E8, &lbl_1_bss_C0);
}

void *fn_1_75E8(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#define lbl_1_bss_24 (*(void * *)lbl_1_bss_24)
void *fn_1_7640(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_24 = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_bss_24

void fn_1_769C(LNODE *list, void (*volatile func)(M725SHOT2 *)){
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_76FC(tmp2, end, func);
}

void fn_1_76FC(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *)){
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

/* Overlay entry: builds the game object and starts the shell. */
void ObjectSetup(void){
    M725GAME *game = fn_1_1383C(0x3A0);
    GAMESHELL *shell;

    if (game != 0) {
        game = fn_1_2324(game);
    }
    shell = &game->shell;
    fn_1_1FAEC(shell, 1, 0x2000);
}

void fn_1_77BC(void){
    lbl_1_bss_D8 = fn_1_2208(2);
    lbl_1_bss_DC = (s32)fn_1_2208(3.5);
    lbl_1_bss_E0 = (s32)fn_1_2208(3.5);
}

#define lbl_1_data_C4 (*(u8 (*)[])lbl_1_data_C4)
extern M784DELEGATE lbl_1_data_360;
extern M784POSE lbl_1_rodata_3E8[];
#pragma dont_inline off
/* Camera object (singleton lbl_1_bss_40): look-at camera with motion 0x6D0002 and its start poses. */
void *fn_1_783C(u8 *thisP)
{
    u8 *p;

    LstObjCtor((LSTOBJ *)thisP);
    p = thisP + 0x10;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_40 = p;
    *(u8 **)(thisP + 8) = lbl_1_data_3A8;
    *(M784DELEGATE *)(thisP + 0x34) = lbl_1_data_360;
    fn_1_16B04((M784CAMMOTION *)(thisP + 0x40), 0x6D0002, 1);
    fn_1_16E8C(thisP + 0x5C);
    Hu3DCameraCreate(1);
    Hu3DBGColorSet(0, 0, 0);
    fn_1_16780((M784LOOK *)(thisP + 0x10), &lbl_1_rodata_3E8[0]);
    fn_1_16780((M784LOOK *)(thisP + 0x5C), &lbl_1_rodata_3E8[1]);
    return thisP;
}
#pragma dont_inline reset

RING *fn_1_7954(RING *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_3A8;
        fn_1_16B9C((M784CAMMOTION *)((u8 *)thisP + 0x40), -1);
        if (&thisP->grp != 0) {
            lbl_1_bss_40 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_C4;
            if (thisP != 0) {
                fn_1_1EC74(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_data_C4

#define M784_SET_CB(dst, src) \
    do { \
        M784DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
void fn_1_79FC(M725CAMERA *thisP, s32 phase){
    switch (phase) {
        case 0:
            fn_1_7B78(thisP);
            M784_SET_CB(thisP->state, lbl_1_data_36C);
            break;
        case 1:
            thisP->base.phase &= ~(1L << phase);
            break;
        case 2:
            M784_SET_CB(thisP->state, lbl_1_data_378);
            thisP->base.phase &= ~(1L << phase);
            break;
        case 3:
            thisP->base.phase &= ~(1L << phase);
            break;
        case 4:
            M784_SET_CB(thisP->state, lbl_1_data_DC);
            thisP->base.phase &= ~(1L << phase);
            break;
    }
}
#undef M784_SET_CB

void fn_1_7B20(register u8 *c)
{
    asm {
        mr r3, c
        addi r12, c, 0x34
        bl fn_1_137C8
        nop
    }
    fn_1_1449C((M784CAMENT *)(c + 0x10), 1);
    fn_1_16EF0(c + 0x5C, 0, 1);
}

asm void fn_1_7B74()
{
    nofralloc
    blr
}

#pragma dont_inline off
/* Assigning a member function pointer copies it through a temporary. */
#define M730_SET_CB(dst, src) \
    do { \
        M730DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
/* Offset accessor for objects whose layout is only partly known. */
#define M730_AT(T, p, off) (*(T *)((u8 *)(p) + (off)))
extern M784DELEGATE lbl_1_data_384;
#define M784_SET_CB(dst, src) do { M784DELEGATE cbTmp = (src); (dst) = cbTmp; } while (0)
void fn_1_7B78(u8 *thisP)
{
    fn_1_16C2C((M784CAMMOTION *)(thisP + 0x40), 1);
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0x34), lbl_1_data_384);
}
#undef M784_SET_CB

void fn_1_7BE4(u8 *thisP){
    fn_1_144DC((M730CAMENT *)(thisP + 0x10), 1);
    if (!fn_1_16D68((M730CAMMOTION *)(thisP + 0x44))) {
        fn_1_1E3BC(1, 1, 0.0f);
        M730_SET_CB(M730_AT(M730DELEGATE, thisP, 0x38), lbl_1_data_390);
    }
}
#undef M730_SET_CB
#undef M730_AT

#pragma dont_inline reset
asm void fn_1_7C70()
{
    nofralloc
    blr
}

/* Assigning a member function pointer copies it through a temporary. */
#define M784_SET_CB(dst, src) \
    do { \
        M784DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
void fn_1_7C74(M784VIEW *thisP){
    M784_SET_CB(thisP->cb, lbl_1_data_39C);
}
#undef M784_SET_CB

void *fn_1_7CC4(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_40 = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#define lbl_1_data_C4 (*(u8 (*)[])lbl_1_data_C4)
#define lbl_1_bss_1AC (*(LNODE_12 *)lbl_1_bss_1AC)
static void fn_1_2079C_7D20(M748MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}
static void fn_1_207D4_7D20(M748MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}
GLOW *fn_1_7D20(GLOW *thisP){
    u8 *p;
    s16 id;

    fn_1_1EC68(&thisP->node);
    thisP->vtbl = lbl_1_data_C4;
    thisP->flags = 0;
    fn_1_1E6D4(&thisP->node, &lbl_1_bss_1AC);
    p = (u8 *)&thisP->mdl0;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_3C = p;
    thisP->vtbl = lbl_1_data_3C0;
    fn_1_205B4(&thisP->mdl0, 0x7E0000);
    fn_1_205B4(&thisP->mdl1, 0x7E0001);
    id = thisP->mdl0.model;
    Hu3DModelLightInfoSet(id, 1);
    fn_1_2079C_7D20(&thisP->mdl0, 0);
    fn_1_20F18(&thisP->mdl0, 0x40000001);
    fn_1_20DF4(&thisP->mdl0, 0x40000040);
    fn_1_20F18(&thisP->mdl0, 0x4000);
    fn_1_20A60(&thisP->mdl0, 0xF);
    fn_1_2079C_7D20(&thisP->mdl1, 0);
    fn_1_20F18(&thisP->mdl1, 0x4000);
    fn_1_207D4_7D20(&thisP->mdl1, 0xF);
    fn_1_809C(thisP);
    return thisP;
}
#undef lbl_1_data_C4
#undef lbl_1_bss_1AC

void *fn_1_7E74(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(u8 **)(thisP + 8) = lbl_1_data_3C0;
        Hu3DModelKill(*(s16 *)(thisP + 0x12));
        if ((M784MODELREC *)(thisP + 0x10) != 0) {
            if ((M784MODELREC *)(thisP + 0x10) != 0) {
                fn_1_20A18((M784MODELREC *)(thisP + 0x10), -1);
            }
        }
        if ((M784MODELREC *)(thisP + 0x10) != 0) {
            lbl_1_bss_3C = NULL;
        }
        if (thisP != 0) {
            *(u8 **)(thisP + 8) = lbl_1_data_C4;
            if (thisP != 0) {
                fn_1_1EC74((LNODE *)thisP, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_8074(M725FIELD *thisP, s32 phase){
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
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

void fn_1_81FC(HU3D_MODEL *model, Mtx *volatile mtx){
    void *hook;

    Hu3DModelObjDrawInit();
    hook = model->hookData;
    fn_1_8244(hook, (GXTexMapID)(s32)mtx);
}

void fn_1_8244(GXTexObj *obj, GXTexMapID id){
    fn_1_3520(obj, id);
}

void *fn_1_8624(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_3C = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
M702VTBLOBJ8 *fn_1_874C(M702VTBLOBJ8 *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_3EC;
        HuMCClose();
        fn_1_1C6A4(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_E8 = NULL;
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
void fn_1_87CC(M751SPRAY *thisP, s32 cam)
{
    extern void fn_1_8844(MCResponse_s *response);

    HuMCListenerCreate(*(s16 *)((u8 *)thisP + 0x14), fn_1_8844, (u8)*(s32 *)((u8 *)thisP + 0x10));
}

#pragma dont_inline on
void fn_1_880C(void *thisP){
    HuMCSessionClose();
    HuMCListenerKill();
}

#pragma dont_inline reset
s32 fn_1_8830(u8 *p)
{
    return *(s32 *)(p + 0x18);
}

void fn_1_8838(u8 *p)
{
    *(s32 *)(p + 0x18) = -1;
}

#pragma dont_inline off
static u8 *HubGet_8844(void)
{
    return lbl_1_bss_E8;
}

/* Mic listener: stores the recognized word index in the event hub (+0x18), -1 on failure or no words. */
void fn_1_8844(MCResponse_s *response)
{
    u8 *hub = HubGet_8844();

    if (hub != 0) {
        if (response->status != 0 || response->count <= 0) {
            *(s32 *)(hub + 0x18) = -1;
            return;
        }
        *(s32 *)(hub + 0x18) = *response->result;
    }
}
#pragma dont_inline reset

void *fn_1_88A8(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_E8 = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#define lbl_1_data_C4 (*(u8 (*)[16])lbl_1_data_C4)
#define lbl_1_bss_1AC (*(s32 (*)[2])lbl_1_bss_1AC)
M725STAGE *fn_1_8904(M725STAGE *thisP){
    M725LISTENER *base = &thisP->base;
    M725LISTENER *b2 = base;
    LNODE *node = (LNODE *)b2;
    u8 *self;

    fn_1_1EC68((M782LNODE *)node);
    b2->vtbl = lbl_1_data_C4;
    b2->phase = 0;
    fn_1_26D14((M782LNODE *)b2, (M782LNODE *)lbl_1_bss_1AC);
    self = (u8 *)&thisP->shotModel;
    if (self != 0) {
        self -= 0x10;
    }
    lbl_1_bss_28 = self;
    thisP->base.vtbl = lbl_1_data_418;
    fn_1_205B4(&thisP->shotModel, 0x670014);
    fn_1_205B4(&thisP->shot2Model, 0x670015);
    fn_1_20A60(&thisP->shotModel, 1);
    fn_1_20A60(&thisP->shot2Model, 1);
    return thisP;
}
#undef lbl_1_data_C4
#undef lbl_1_bss_1AC

void *fn_1_89C0(u8 *thisP, s16 del)
{
    if (thisP != 0) {
        *(u8 **)(thisP + 8) = lbl_1_data_418;
        fn_1_8CE8();
        if ((M784MODELREC *)(thisP + 0x10) != 0) {
            if ((M784MODELREC *)(thisP + 0x10) != 0) {
                fn_1_20A18((M784MODELREC *)(thisP + 0x10), -1);
            }
        }
        if ((M784MODELREC *)(thisP + 0x10) != 0) {
            lbl_1_bss_28 = NULL;
        }
        if (thisP != 0) {
            *(u8 **)(thisP + 8) = lbl_1_data_C4;
            if (thisP != 0) {
                fn_1_1EC74((LNODE *)thisP, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_8A84(M725STAGE *stage, Vec *pos, f32 rotY, s32 target){
    M725SHOT2 *shot = fn_1_1383C(0x48);
    f32 unused;

    if (shot != 0) {
        shot = fn_1_8B2C(shot, &stage->shotModel, pos, unused, target);
    }
}

#pragma dont_inline off
void fn_1_8AE4(){
    fn_1_8DD4();
}

#pragma dont_inline reset
void fn_1_8B04(M725FIELD *thisP, s32 phase){
    thisP->base.phase &= ~(1L << phase);
    switch (phase) {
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

#define M784_SET_CB(dst, src) \
    do { \
        M784DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
M725SHOT2 *fn_1_8B2C(M725SHOT2 *thisP, M784MODELREC *volatile src, Vec *pos, f32 volatile rotY, s32 volatile target){
    LNODE *node = &thisP->node;

    fn_1_1EC68((M782LNODE *)node);
    thisP->active = 1;
    thisP->dead = 0;
    thisP->pos = *pos;
    thisP->target = target;
    fn_1_208B4(&thisP->model, src);
    fn_1_26D14((M782LNODE *)thisP, (M782LNODE *)&lbl_1_bss_FC);
    fn_1_20DF4(&thisP->model, 2);
    fn_1_20A60(&thisP->model, 0x4000);
    fn_1_20A98(&thisP->model, 1);
    thisP->rot.x = thisP->rot.z = 0.0f;
    thisP->rot.y = rotY;
    fn_1_928C(thisP);
    M784_SET_CB(thisP->state, lbl_1_data_400);
    thisP->sound = fn_1_18AF8(1, 0x5B9, pos);
    return thisP;
}
#undef M784_SET_CB

void *fn_1_8C90(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void fn_1_8CE8(void)
{
    while (!ListEmpty(&lbl_1_bss_FC)) {
        LNODE *tmp = lbl_1_bss_FC.prev;
        LNODE *tmp2 = tmp;
        u8 *o = (u8 *)tmp2;

        if (o != 0) {
            if ((M784MODELREC *)(o + 0x44) != 0) {
                if ((M784MODELREC *)(o + 0x44) != 0) {
                    fn_1_20A18((M784MODELREC *)(o + 0x44), -1);
                }
            }
            if (o != 0) {
                fn_1_1EC74((LNODE *)o, 0);
            }
            fn_1_1393C(o);
        }
    }
}
#pragma dont_inline reset

void fn_1_8DD4(void){
    fn_1_95D0(&lbl_1_bss_10, fn_1_91E8);
}

#pragma dont_inline off
void fn_1_8F00(Vec *pos, Vec *center, Vec *corners){
    s32 i;

    for (i = 0; i < 4; i++) {
        f64 px = pos->x + corners[i].x;
        f64 pz = pos->z + corners[i].z;
        f64 dx = px - center->x;
        f64 dz = pz - center->z;
        f64 d = sqrt(dx * dx + dz * dz);
        f64 dist = d;

        if (dist < 60.0 && dist > 0.0) {
            f64 nx = center->x + 60.0 * dx / dist;
            f64 nz = center->z + 60.0 * dz / dist;

            pos->x += nx - px;
            pos->z += nz - pz;
        }
    }
}

#pragma dont_inline reset
extern M784DELEGATE lbl_1_data_40C;
#define M784_SET_CB(dst, src) do { M784DELEGATE cbTmp = (src); (dst) = cbTmp; } while (0)
void fn_1_91E8(register u8 *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl fn_1_137C8
        nop
    }
    if (*(u8 *)(thisP + 0x15) == 0) {
        fn_1_928C(thisP);
        *(s32 *)(thisP + 0x3C) = *(s32 *)(thisP + 0x3C) + 1;
    } else if (thisP != 0) {
        if ((M784MODELREC *)(thisP + 0x44) != 0) {
            if ((M784MODELREC *)(thisP + 0x44) != 0) {
                fn_1_20A18((M784MODELREC *)(thisP + 0x44), -1);
            }
        }
        if (thisP != 0) {
            fn_1_1EC74((LNODE *)thisP, 0);
        }
        fn_1_1393C(thisP);
    }
}

void fn_1_928C(u8 *thisP)
{
    fn_1_20D74((M784MODELREC *)(thisP + 0x44), *(f32 *)(thisP + 0x40));
    fn_1_20C10(thisP + 0x44, thisP + 0x30);
    fn_1_20B80(thisP + 0x44, thisP + 0x18);
}

void fn_1_9518(u8 *thisP)
{
    *(u8 *)(thisP + 0x14) = 0;
    M784_SET_CB(*(M784DELEGATE *)(thisP + 8), lbl_1_data_40C);
}
#undef M784_SET_CB

void fn_1_9564(u8 *p)
{
    *(p + 0x15) = 1;
}

asm void fn_1_9570()
{
    nofralloc
    blr
}

void *fn_1_9574(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_28 = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_95D0(LNODE *list, void (*volatile func)(M725SHOT2 *)){
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_9630(tmp2, end, func);
}

void fn_1_9630(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *)){
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

extern void *lbl_1_bss_F0;
void fn_1_9690(void)
{
    LNODE *l = (LNODE *)&lbl_1_bss_FC;
    LNODE *l2;

    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_96E8, &lbl_1_bss_F0);
}

void *fn_1_96E8(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void fn_1_9740(void)
{
    while (!ListEmpty(&lbl_1_bss_120)) {
        LNODE *tmp = lbl_1_bss_120.prev;
        LNODE *tmp2 = tmp;

        fn_1_9AB4((M731PLAYER *)tmp2, 1);
    }
}
#pragma dont_inline reset

M731PLAYER *fn_1_9AB4(M731PLAYER *thisP, s16 del){
    if (thisP != 0) {
        if (&thisP->buf != 0) {
            if (&thisP->buf != 0) {
                if (&thisP->buf != 0) {
                    void **q = &thisP->buf.data;

                    if (*q != 0) {
                        void **q2 = &thisP->buf.data;
                        void *d = *q2;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&thisP->marker != 0) {
            if (&thisP->marker != 0) {
                fn_1_20A18(&thisP->marker, -1);
            }
        }
        if (&thisP->body != 0) {
            if (&thisP->body != 0) {
                fn_1_20A18(&thisP->body, -1);
            }
        }
        if (thisP != 0) {
            fn_1_1EC74(&thisP->node, 0);
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

s16 fn_1_9BB8(M725PLAYER *thisP, s32 volatile dataNum){
    s16 mot = CharMotionCreate((s16)fn_1_231C4((s32 *)((u8 *)thisP + 0x8)), dataNum);
    u16 **dp = (u16 **)((u8 *)thisP + 0x40);
    u16 *at = *dp + *(s32 *)((u8 *)thisP + 0x3C);

    fn_1_40E0((M784S16VEC *)((u8 *)thisP + 0x38), at, 1, (u16 *)&mot);
    return mot;
}

void fn_1_9C38(void)
{
    fn_1_A9A8(&lbl_1_bss_120, (void (*)(M725SHOT2 *))fn_1_9FB4);
    fn_1_A9A8(&lbl_1_bss_120, (void (*)(M725SHOT2 *))fn_1_9C7C);
}

void fn_1_9C7C(M784MARK *thisP){
    fn_1_A00C(thisP);
}

#pragma dont_inline off
void fn_1_9CA4(void){
    LNODE *tmp = lbl_1_bss_120.next;
    LNODE *tmp2 = tmp;
    M725PLAYER *p = (M725PLAYER *)tmp2;
    LNODE *end = &lbl_1_bss_120;

    while ((LNODE *)p != end) {
        LNODE *next;

        fn_1_9D28(p);
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
}

#pragma dont_inline reset
extern M784DELEGATE lbl_1_data_444;
#define M784_SET_CB(dst, src) do { M784DELEGATE cbTmp = (src); (dst) = cbTmp; } while (0)
#pragma dont_inline off
static void *HubGet_9D28(void)
{
    return lbl_1_bss_E8;
}

void fn_1_9D28(u8 *thisP)
{
    void *hub;

    if ((u8)fn_1_231FC(thisP + 8) == 0) {
        hub = HubGet_9D28();
        fn_1_880C(hub);
    }
    M784_SET_CB(*(M784DELEGATE *)(thisP + 0xC), lbl_1_data_444);
}
#pragma dont_inline reset
#undef M784_SET_CB

void fn_1_9DC4(M725PLAYER *volatile thisP){
    fn_1_A07C(thisP, 0, 0);
}

#pragma dont_inline off
void fn_1_9DF4(M725PLAYER *thisP){
    if (thisP->team == 0) {
        fn_1_1F8A0(thisP);
    } else {
        fn_1_A134(thisP);
    }
    fn_1_A07C(thisP, 1, 1);
}

void fn_1_9E40(u8 win){
    u8 *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = lbl_1_bss_120.next;
    tmp2 = tmp;
    p = (u8 *)tmp2;
    end = &lbl_1_bss_120;
    while ((LNODE *)p != end) {
        void *view;
        LNODE *next;

        if (win != 0) {
            fn_1_9F10(p);
            view = *(void **)(p + 8);
            fn_1_1FDF8(view);
        } else {
            fn_1_9ECC((M784VIEW *)p);
        }
        next = ((LNODE *)p)->next;
        p = (u8 *)next;
    }
}

#pragma dont_inline reset
/* Assigning a member function pointer copies it through a temporary. */
#define M784_SET_CB(dst, src) \
    do { \
        M784DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
void fn_1_9ECC(M784VIEW *thisP){
    M784DELEGATE tmp;

    tmp = lbl_1_data_450;
    *(M784DELEGATE *)&thisP->padC = tmp;
}
#undef M784_SET_CB

/* Assigning a member function pointer copies it through a temporary. */
#define M784_SET_CB(dst, src) \
    do { \
        M784DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)
void fn_1_9F10(M784VIEW *thisP){
    M784DELEGATE tmp;

    tmp = lbl_1_data_45C;
    *(M784DELEGATE *)&thisP->padC = tmp;
}
#undef M784_SET_CB

void fn_1_9F54(M725PLAYER *volatile thisP){
    fn_1_A07C(thisP, 2, 1);
}

void fn_1_9F84(M725PLAYER *volatile thisP){
    fn_1_A07C(thisP, 3, 1);
}

void fn_1_9FB4(register u8 *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0xc
        bl fn_1_137C8
        nop
    }
    fn_1_1F8A0() == 2; // MATCH HACK
    *(s32 *)(thisP + 0x30) += 1;
}

#pragma dont_inline on
u8 *fn_1_A00C(u8 *thisP){
    *(f32 *)(thisP + 0) = 0.0f;
    *(f32 *)(thisP + 4) = 0.0f;
    *(f32 *)(thisP + 8) = 0.0f;
    fn_1_20C10(thisP, 1, 0.0f);
    return thisP;
}

#pragma dont_inline off
void fn_1_A07C(M725PLAYER *thisP, s32 motIdx, u8 volatile loop){
    s16 *m = (s16 *)fn_1_4068(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_20A98(&thisP->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

#pragma dont_inline reset
void *fn_1_A83C(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void *fn_1_A950(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_A9A8(LNODE *list, void (*volatile func)(M725SHOT2 *)){
    LNODE *end = list;
    LNODE *tmp = list->next;
    LNODE *tmp2 = tmp;

    fn_1_AA08(tmp2, end, func);
}

void fn_1_AA08(LNODE *it, LNODE *end, void (*volatile func)(M725SHOT *)){
    while (it != end) {
        LNODE *next;

        func((M725SHOT *)it);
        next = it->next;
        it = next;
    }
}

#pragma dont_inline off
#define lbl_1_bss_148 (*(LNODE *)lbl_1_bss_148)
void fn_1_AB38(void)
{
    while (!ListEmpty(&lbl_1_bss_148)) {
        LNODE *tmp = lbl_1_bss_148.prev;
        LNODE *tmp2 = tmp;

        fn_1_AFCC((M784SOLVE *)tmp2, 1);
    }
}
#undef lbl_1_bss_148
#pragma dont_inline reset

#pragma dont_inline on
M784SOLVE *fn_1_AFCC(M784SOLVE *s, s16 del){
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_20A18(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(s);
        }
    }
    return s;
}

#pragma dont_inline reset
s16 fn_1_B0AC(M725PLAYER *thisP, s32 volatile dataNum){
    s16 mot = CharMotionCreate((s16)*(s32 *)((u8 *)thisP + 0x18), dataNum);
    u16 **dp = (u16 **)((u8 *)thisP + 0xB4);
    u16 *at = *dp + *(s32 *)((u8 *)thisP + 0xB0);

    fn_1_40E0((M784S16VEC *)((u8 *)thisP + 0xAC), at, 1, (u16 *)&mot);
    return mot;
}

#define lbl_1_bss_148 (*(LNODE *)lbl_1_bss_148)
/* Per-frame player hooks, then the first player moves to the back of the list. */
void fn_1_B128(void)
{
    LNODE *first;
    LNODE *f2;
    LNODE *f3;

    fn_1_D984((u32 *)&lbl_1_bss_148, (void (*)(void *))fn_1_B938);
    fn_1_D984((u32 *)&lbl_1_bss_148, (void (*)(void *))fn_1_B1D4);
    fn_1_D984((u32 *)&lbl_1_bss_148, (void (*)(void *))fn_1_B1FC);
    first = lbl_1_bss_148.next;
    f2 = first;
    f3 = f2;
    if (f3 != &lbl_1_bss_148) {
        fn_1_1ECD8(f3);
        fn_1_1ED2C(f3, &lbl_1_bss_148);
    }
}
#undef lbl_1_bss_148

void fn_1_B1D4(PLAYER *self){
    void fn_1_BA3C(PLAYER *self);
    fn_1_BA3C(self);
}

void fn_1_B1FC(M646ModelCollider *collider){
    fn_1_B9B8(collider);
    PSVECSubtract((Vec *)((u8 *)collider + 0x80), (Vec *)((u8 *)collider + 0x8C), (Vec *)((u8 *)collider + 0x98));
    *(f32 *)((u8 *)collider + 0x8C) = *(f32 *)((u8 *)collider + 0x80);
    *(f32 *)((u8 *)collider + 0x90) = *(f32 *)((u8 *)collider + 0x84);
    *(f32 *)((u8 *)collider + 0x94) = *(f32 *)((u8 *)collider + 0x88);
}

#pragma dont_inline off
#define lbl_1_bss_148 (*(LNODE *)lbl_1_bss_148)
u8 fn_1_B254(void){
    LNODE *tmp = lbl_1_bss_148.next;
    LNODE *tmp2 = tmp;
    M725PLAYER *p = (M725PLAYER *)tmp2;
    LNODE *end = &lbl_1_bss_148;
    u8 draw = 1;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->win != 0) {
            fn_1_A894(p);
            draw = 0;
        } else {
            fn_1_A850(p);
        }
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
    return draw;
}
#undef lbl_1_bss_148

#define lbl_1_bss_148 (*(LNODE *)lbl_1_bss_148)
u8 fn_1_B2D8(void){
    LNODE *tmp = lbl_1_bss_148.next;
    LNODE *tmp2 = tmp;
    M725PLAYER *p = (M725PLAYER *)tmp2;
    LNODE *end = &lbl_1_bss_148;
    u8 draw = 1;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->win != 0) {
            fn_1_A894(p);
            draw = 0;
        } else {
            fn_1_A850(p);
        }
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
    return draw;
}
#undef lbl_1_bss_148

#pragma dont_inline reset
extern M784DELEGATE lbl_1_data_534;
#define M784_SET_CB(dst, src) do { M784DELEGATE cbTmp = (src); (dst) = cbTmp; } while (0)
#define lbl_1_bss_148 (*(LNODE *)lbl_1_bss_148)
/* Switches every live player to the state lbl_1_data_534. */
void fn_1_B364(void)
{
    u8 *it;
    LNODE *end;
    LNODE *first;
    LNODE *f2;

    first = lbl_1_bss_148.next;
    f2 = first;
    it = (u8 *)f2;
    end = &lbl_1_bss_148;

    while ((LNODE *)it != end) {
        if (*(u8 *)(it + 0x5A) == 0) {
            M784_SET_CB(*(M784DELEGATE *)(it + 8), lbl_1_data_534);
        }
        {
            LNODE *next = ((LNODE *)it)->next;

            it = (u8 *)next;
        }
    }
}

/* Position of the first live player (zero vector and FALSE when none). */
u8 fn_1_B404(Vec *out)
{
    u8 *it;
    LNODE *end;
    LNODE *a;
    LNODE *b;

    a = lbl_1_bss_148.next;
    b = a;
    it = (u8 *)b;
    end = &lbl_1_bss_148;
    while ((LNODE *)it != end) {
        LNODE *next;

        if (*(u8 *)(it + 0x5A) == 0) {
            out->x = ((Vec *)(it + 0x80))->x;
            out->y = ((Vec *)(it + 0x80))->y;
            out->z = ((Vec *)(it + 0x80))->z;
            return 1;
        }
        next = ((LNODE *)it)->next;
        it = (u8 *)next;
    }
    out->x = 0.0f;
    out->y = 0.0f;
    out->z = 0.0f;
    return 0;
}
#undef lbl_1_bss_148
#undef M784_SET_CB

asm void fn_1_B4C0()
{
    nofralloc
    blr
}

#pragma dont_inline off
#define lbl_1_bss_148 (*(LNODE *)lbl_1_bss_148)
extern M784DELEGATE lbl_1_data_540;
#define M784_SET_CB(dst, src) do { M784DELEGATE cbTmp = (src); (dst) = cbTmp; } while (0)
void fn_1_B628(u8 *thisP)
{
    if (fn_1_1F8A0() == 2) {
        M784_SET_CB(*(M784DELEGATE *)(thisP + 8), lbl_1_data_540);
    }
    fn_1_BE84((M725PLAYER *)thisP, 0, 0);
}
#undef M784_SET_CB

void fn_1_B6A4(void){
    LNODE *tmp = lbl_1_bss_148.next;
    LNODE *tmp2 = tmp;
    M725PLAYER *p = (M725PLAYER *)tmp2;
    LNODE *end = &lbl_1_bss_148;

    while ((LNODE *)p != end) {
        LNODE *next;

        fn_1_B824(p);
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
}
#undef lbl_1_bss_148

extern M784DELEGATE lbl_1_data_54C;
#define M784_SET_CB(dst, src) do { M784DELEGATE cbTmp = (src); (dst) = cbTmp; } while (0)
void fn_1_B824(u8 *thisP)
{
    fn_1_BE84((M725PLAYER *)thisP, 3, 1);
    M784_SET_CB(*(M784DELEGATE *)(thisP + 8), lbl_1_data_54C);
}
#undef M784_SET_CB

#pragma dont_inline on
void fn_1_B894(M702PCHR *thisP){
    M702DELEGATE tmp;

    if (fn_1_21D64((M702MODELREC *)((u8 *)thisP + 0x58))) {
        fn_1_219BC((M702MODELREC *)((u8 *)thisP + 0x58), 35.0f, 75.0f);
        fn_1_20A60((M702MODELREC *)((u8 *)thisP + 0x58), 0x40000001);
        tmp = *(M702DELEGATE *)lbl_1_data_558;
        *(M702DELEGATE *)((u8 *)thisP + 0x8) = tmp;
    }
}

#pragma dont_inline reset
#define lbl_1_bss_148 (*(f64 *)lbl_1_bss_148)
void fn_1_B938(register u8 *thisP)
{
    asm {
        mr r3, thisP
        addi r12, thisP, 0x8
        bl fn_1_137C8
        nop
    }
    if (fn_1_1F8A0() == 2 && *(s32 *)(thisP + 0xA8) > 0) {
        *(s32 *)(thisP + 0xA8) = *(s32 *)(thisP + 0xA8) - 1;
        omVibrate((s16)*(s32 *)(thisP + 0x14), 20, 20, 0);
    }
    *(s32 *)(thisP + 0x70) = *(s32 *)(thisP + 0x70) + 1;
}

#pragma dont_inline on
void fn_1_B9B8(u8 *thisP)
{
    if (*(u8 *)(thisP + 0xA4) == 0) {
        if (*(u8 *)(thisP + 0x5A) != 0) {
            fn_1_9F0((Vec *)(thisP + 0x80), 3);
        } else if ((fn_1_24074() & 0x1F) == 0) {
            fn_1_9F0((Vec *)(thisP + 0x80), 3);
        }
    }
    fn_1_20C10(thisP + 0x58, thisP + 0x38);
    fn_1_20B80(thisP + 0x58, thisP + 0x80);
}
#pragma dont_inline reset

u8 fn_1_BA3C(PLAYER *self, Vec *a, Vec *b, Vec *outA, Vec *outB){
    f32 dx;
    f32 dz;
    f64 d;
    f64 ux;
    f64 uz;
    f64 mx;
    f64 mz;

    if (lbl_1_bss_148 == 0) {
        lbl_1_bss_148 = 400.0;
        lbl_1_bss_148 = 1;
    }
    dx = b->x - a->x;
    dz = b->z - a->z;
    d = sqrt(dx * dx + dz * dz);
    if (d > lbl_1_bss_148 || d == 0.0) {
        outA->x = 0.0f;
        outA->y = 0.0f;
        outA->z = 0.0f;
        outB->x = 0.0f;
        outB->y = 0.0f;
        outB->z = 0.0f;
        return 0;
    }
    ux = dx * lbl_1_bss_148 / d;
    uz = dz * lbl_1_bss_148 / d;
    mx = 0.5 * (b->x + a->x);
    mz = 0.5 * (b->z + a->z);
    ux = ux * 0.5;
    uz = uz * 0.5;
    outA->x = mx - ux - a->x;
    outA->z = mz - uz - a->z;
    outB->x = mx + ux - b->x;
    outB->z = mz + uz - b->z;
    return 1;
}
#undef lbl_1_bss_148

void fn_1_BDE0(OMOBJ *object){
    if (*(f32 *)((u8 *)object + 0x84) < 0.0f) {
        *(f32 *)((u8 *)object + 0x84) = 0.0f;
    }
    if (*(f32 *)((u8 *)object + 0x84) > 840.0) {
        *(f32 *)((u8 *)object + 0x84) = 840.0f;
    }
    if (*(f32 *)((u8 *)object + 0x80) < -800.0f) {
        *(f32 *)((u8 *)object + 0x80) = -800.0f;
    }
    if (*(f32 *)((u8 *)object + 0x80) > 800.0f) {
        *(f32 *)((u8 *)object + 0x80) = 800.0f;
    }
}

#pragma dont_inline off
void fn_1_BE84(M725PLAYER *thisP, s32 motIdx, u8 volatile loop){
    s16 *m = (s16 *)fn_1_4068(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_20A98(&thisP->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

extern M784DELEGATE lbl_1_data_570;
#define M784_SET_CB(dst, src) do { M784DELEGATE cbTmp = (src); (dst) = cbTmp; } while (0)
void fn_1_C230(u8 *thisP)
{
    fn_1_1049C(1, 0x5F5, (Vec *)(thisP + 0x80));
    *(s32 *)(thisP + 0xA8) = fn_1_4674(0.2f);
    *(u8 *)(thisP + 0x5A) = 1;
    M784_SET_CB(*(M784DELEGATE *)(thisP + 8), lbl_1_data_570);
}
#undef M784_SET_CB

#pragma dont_inline on
void fn_1_C5B8(u8 *thisP){
    *(u8 *)(thisP + 0xA4) = 1;
    fn_1_20A60(thisP + 0x58, 1);
}

#pragma dont_inline reset
void fn_1_C808(PLAYER *thisP, Vec *out){
    f64 x;
    f64 y;

    if (fn_1_1F8A0() == 2) {
        x = 0.0f;
        y = 0.0f;
        if (thisP->pad < 0) {
            fn_1_D5DC(thisP, out);
        } else {
            x = HuPadStkXf[thisP->pad];
            y = HuPadStkYf[thisP->pad];
            out->x = x;
            out->y = y;
            out->z = 0.0f;
        }
    }
}

void *fn_1_D818(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#define lbl_1_bss_148 (*(f32 *)lbl_1_bss_148)
void fn_1_D870(void){
    lbl_1_bss_130 = fn_1_2208(2);
    lbl_1_bss_134 = (s32)fn_1_2208(3.5);
    lbl_1_bss_138 = (s32)fn_1_2208(3.5);
    lbl_1_bss_148 = 0.27240694f;
    lbl_1_bss_13C = 100.0f;
}
#undef lbl_1_bss_148

void *fn_1_D92C(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_D984(u32 *thisP, void (*fn)(void *))
{
    u32 *self = thisP;
    u32 *first = (u32 *)*thisP;
    u32 *p = first;

    fn_1_D9E4(p, self, fn);
}

void fn_1_D9E4(u32 *p, u32 *end, void (*fn)(void *))
{
    while (p != end) {
        u32 *next;

        fn(p);
        next = (u32 *)*p;
        p = next;
    }
}

#define lbl_1_data_C4 (*(u8 (*)[])lbl_1_data_C4)
#pragma dont_inline off
/* Object pool owner (singleton lbl_1_bss_30): creates six fn_1_DBF0 objects. */
void *fn_1_DA44(u8 *thisP)
{
    u8 *p;
    void *o;

    LstObjCtor((LSTOBJ *)thisP);
    p = thisP + 0x10;
    if (p != 0) {
        p -= 0x10;
    }
    lbl_1_bss_30 = p;
    *(u8 **)(thisP + 8) = lbl_1_data_700;
    {
        s32 i;

        for (i = 0; i < 6; i++) {
            o = fn_1_1383C(0x58);
            if (o != 0) {
                o = fn_1_DBF0(o);
            }
        }
    }
    return thisP;
}
#pragma dont_inline reset

RING *fn_1_DB08(RING *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_700;
        fn_1_DEA4();
        if (&thisP->grp != 0) {
            lbl_1_bss_30 = 0;
        }
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_C4;
            if (thisP != 0) {
                fn_1_1EC74(&thisP->node, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_data_C4

#pragma dont_inline off
void fn_1_DBA8(){
    fn_1_DFC4();
}

#pragma dont_inline reset
#define lbl_1_bss_178 (*(u8 (*)[])lbl_1_bss_178)
void fn_1_DBC8(u8 *thisP, s32 bit)
{
    *(u32 *)(thisP + 0xC) = *(u32 *)(thisP + 0xC) & ~(1u << bit);
    if (bit < 5) {
        if (bit == 0) {
        } else {
        }
    }
}

void *fn_1_DBF0(u8 *thisP)
{
    u8 *base = thisP;
    s32 *vec;

    fn_1_1EC68(base);
    vec = (s32 *)(thisP + 8);
    vec[0] = 0;
    vec[1] = 0;
    vec[2] = 0;
    fn_1_205B4(thisP + 0x18, 0x6D000B);
    *(u8 *)(thisP + 0x1B) = 1;
    *(s32 *)(thisP + 0x50) = 0;
    fn_1_1ED2C(thisP, lbl_1_bss_178);
    *(s32 *)(thisP + 0xC) = 0;
    fn_1_4490(thisP + 8, 1);
    fn_1_DE0C(thisP, 0x6D000C);
    *(f32 *)(thisP + 0x1C) = *(f32 *)(thisP + 0x20) = *(f32 *)(thisP + 0x24) = 0.0f;
    *(f32 *)(thisP + 0x40) = *(f32 *)(thisP + 0x44) = *(f32 *)(thisP + 0x48) = 0.0f;
    *(s32 *)(thisP + 0x14) = -1;
    fn_1_20DF4(thisP + 0x18, 2);
    fn_1_20E2C(thisP + 0x18, 1);
    fn_1_20A60(thisP + 0x18, 1);
    fn_1_20A60(thisP + 0x18, 0x4000);
    fn_1_E940(thisP, 0, 0);
    return thisP;
}
#undef lbl_1_bss_178

#pragma dont_inline on
M784SOLVE *fn_1_DD2C(M784SOLVE *s, s16 del){
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_1EC74(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(s);
        }
    }
    return s;
}

s16 fn_1_DE0C(u8 *thisP, s32 volatile dataNum)
{
    s16 model = (s16)(s32)*(s16 *)(thisP + 0x18);
    s16 mot = Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    u16 **dp = (u16 **)(thisP + 0x10);
    u16 *at = *dp + *(s32 *)(thisP + 0xC);

    fn_1_40E0((M784S16VEC *)(thisP + 0x8), at, 1, (u16 *)&mot);
    return mot;
}

void fn_1_DFC4(void)
{
    fn_1_F2D8((u32 *)lbl_1_bss_178, fn_1_E320);
    fn_1_F2D8((u32 *)lbl_1_bss_178, fn_1_E348);
    fn_1_F2D8((u32 *)lbl_1_bss_178, fn_1_E370);
}

#pragma dont_inline off
#pragma inline_max_size(200)
void fn_1_E01C(Vec *pos, Vec *a, Vec *b, Vec *center){
    do {          Vec pa_;          Vec pb_;          Vec near_;          f64 t_;                   PSVECAdd((pos), (a), &pa_);          PSVECAdd((pos), (b), &pb_);          t_ = fn_1_1980(&pa_, &pb_, (center), &near_);          if (!(t_ < 0.0 || t_ > 60.0)) {              f64 dx = near_.x - (center)->x;              f64 dz = near_.z - (center)->z;              f64 d = sqrt(dx * dx + dz * dz);              f64 dist = d;              f64 nx = (center)->x + 60.0 * dx / dist;              f64 nz = (center)->z + 60.0 * dz / dist;                       (pos)->x += nx - near_.x;              (pos)->z += nz - near_.z;          }      } while (0);
}

#pragma dont_inline reset
#pragma inline_max_size(500)
void fn_1_E320(void *obj)
{
    fn_1_EE60(obj);
}

void fn_1_E348(void *obj)
{
    fn_1_E440(obj);
}

void fn_1_E370(void *obj){
    fn_1_E398(obj);
}

void fn_1_E398(u8 *thisP)
{
    Vec pos;

    pos.x = *(f32 *)(thisP + 0x1C);
    pos.y = *(f32 *)(thisP + 0x20);
    pos.z = *(f32 *)(thisP + 0x24);
    pos.y += *(f32 *)(thisP + 0x38);
    fn_1_20C10(thisP + 0x18, thisP + 0x40);
    fn_1_20B80(thisP + 0x18, &pos);
}

void fn_1_E400(f32 *p)
{
    if (p[8] + p[14] > 840.0) {
        p[8] = 840.0 - p[14];
    }
}

#pragma dont_inline off
static void fn_1_20BE8_E940(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}
void fn_1_E940(M725PLAYER *thisP, s32 motIdx, u8 volatile loop){
    s16 *m = (s16 *)fn_1_4068(&thisP->motions, motIdx);
    s16 mot = *m;

    if (thisP->motNo != motIdx) {
        u32 attr;

        fn_1_20BE8_E940(&thisP->model, 0x40000002);
        if (loop == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, attr);
        thisP->motNo = motIdx;
    }
}

#define lbl_1_bss_178 (*(LNODE *)lbl_1_bss_178)
u8 fn_1_EB2C(void){
    LNODE *tmp = lbl_1_bss_178.next;
    LNODE *tmp2 = tmp;
    M725PLAYER *p = (M725PLAYER *)tmp2;
    LNODE *end = &lbl_1_bss_178;
    u8 draw = 1;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->win != 0) {
            fn_1_A894(p);
            draw = 0;
        } else {
            fn_1_A850(p);
        }
        next = p->node.next;
        p = (M725PLAYER *)next;
    }
    return draw;
}
#undef lbl_1_bss_178

#pragma dont_inline reset
void *fn_1_F110(void *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_30 = 0;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void *fn_1_F16C(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#define lbl_1_bss_178 (*(f32 *)lbl_1_bss_178)
void fn_1_F1C4(void){
    lbl_1_bss_160 = fn_1_2208(2);
    lbl_1_bss_164 = (s32)fn_1_2208(3.5);
    lbl_1_bss_168 = (s32)fn_1_2208(3.5);
    lbl_1_bss_178 = 0.27240694f;
    lbl_1_bss_16C = 100.0f;
}
#undef lbl_1_bss_178

void *fn_1_F280(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EC74(thisP, 0);
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_F2D8(u32 *thisP, void (*fn)(void *))
{
    u32 *self = thisP;
    u32 *first = (u32 *)*thisP;
    u32 *p = first;

    fn_1_F338(p, self, fn);
}

void fn_1_F338(u32 *p, u32 *end, void (*fn)(void *))
{
    while (p != end) {
        u32 *next;

        fn(p);
        next = (u32 *)*p;
        p = next;
    }
}

#pragma dont_inline off
HU3D_CAMERA *fn_1_F398(u16 mask){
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

M784SNDVIEW *fn_1_F3FC(u16 mask){
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}

f32 fn_1_F460(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view){
    Vec tmp;
    Mtx m;
    f32 t;
    f32 h;
    f32 w;
    f32 z;

    C_MTXLookAt(m, &cam->pos, &cam->up, &cam->target);
    PSMTXMultVec(m, pos, &tmp);
    t = tan(0.017453292f * (cam->fov / 2));
    z = tmp.z;
    {
        f64 az = fabs(z);

        h = t * az;
    }
    w = h * view->aspect;
    out->x = tmp.x / w;
    out->y = tmp.y / h;
    out->z = -tmp.z;
    PSVECSubtract(pos, &cam->pos, &tmp);
    return PSVECMag(&tmp);
}

s32 fn_1_F5B4(f32 dist){
    M784RANGE *r = &lbl_1_data_848;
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

s16 fn_1_F6A8(f32 *x, s32 *range){
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);
    s32 r;
    s32 r2;

    if (v < range[0]) {
        r = range[0];
    } else {
        if (v > range[1]) {
            r2 = range[1];
        } else {
            r2 = v;
        }
        r = r2;
    }
    return r;
}

#pragma dont_inline reset
void fn_1_F798(s32 id)
{
    HuAudFXPlay(id);
}

void fn_1_F7C0(s32 id)
{
    HuAudFXStop(id);
}

#pragma dont_inline off
void fn_1_F7E8(s32 lo, s32 hi, f32 far, f32 near){
    M784RANGE *r = &lbl_1_data_848;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline reset
asm void fn_1_F814()
{
    nofralloc
    blr
}

#pragma dont_inline off
void fn_1_F818(u16 mask, s32 lo, s32 hi, f32 aspect){
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

static void fn_1_C0D0_F878(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M784SNDVIEW *v;
    s32 i;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}
void fn_1_F878(s32 layout){
    switch (layout) {
    case 0:
        fn_1_C0D0_F878(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_C0D0_F878(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_C0D0_F878(1, 0x30, 0x40, 0.59999996f);
        fn_1_C0D0_F878(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_C0D0_F878(5, 0x30, 0x40, 1.2f);
        fn_1_C0D0_F878(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_C0D0_F878(1, 0x30, 0x38, 0.29999998f);
        fn_1_C0D0_F878(2, 0x38, 0x40, 0.29999998f);
        fn_1_C0D0_F878(4, 0x40, 0x48, 0.29999998f);
        fn_1_C0D0_F878(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

static HU3D_CAMERA *fn_1_BC50_FCA0(u16 mask)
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
s32 fn_1_FCA0(u16 mask, Vec *pos){
    HU3D_CAMERA *cam = fn_1_BC50_FCA0(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_F5B4(PSVECMag(&d));
}

static M784SNDVIEW *fn_1_BCB4_FE24(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static HU3D_CAMERA *fn_1_BC50_FE24(u16 mask)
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
static f32 M784_Proj_FE24(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
s16 fn_1_FE24(u16 mask, Vec *pos){
    M784SNDVIEW *view = fn_1_BCB4_FE24(mask);
    HU3D_CAMERA *cam = fn_1_BC50_FE24(mask);
    Vec out;

    M784_Proj_FE24(pos, &out, cam, view);
    return fn_1_F6A8(&out.x, (s32 *)view);
}

static M784SNDVIEW *fn_1_BCB4_100BC(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static HU3D_CAMERA *CamGet_100BC(u16 mask)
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
static f32 M784_Proj_100BC(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
static s32 fn_1_BE6C_100BC(f32 dist)
{
    M784RANGE *r = &lbl_1_data_848;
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
void fn_1_100BC(u16 mask, Vec *pos, s32 *vol, s32 *pan){
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_BCB4_100BC(mask);
    dist = M784_Proj_100BC(pos, &out, CamGet_100BC(mask), view);
    *vol = fn_1_BE6C_100BC(dist);
    *pan = fn_1_F6A8(&out.x, (s32 *)view);
}

static M784SNDVIEW *fn_1_BCB4_1049C(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static f32 M784_Proj_1049C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
void fn_1_1049C(u16 mask, s32 id, Vec *pos){
    M784SNDVIEW *view;
    M784SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_BCB4_1049C(mask);
    view = v;
    dist = M784_Proj_1049C(pos, &out, CamGet_100BC(mask), view);
    pan = fn_1_F6A8(&out.x, (s32 *)view);
    HuAudFXPlayPan(id, pan);
}

static M784SNDVIEW *fn_1_BCB4_1075C(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static f32 M784_Proj_1075C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
void fn_1_1075C(u16 mask, s32 id, Vec *pos, u16 delay){
    M784SNDVIEW *view;
    M784SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_BCB4_1075C(mask);
    view = v;
    dist = M784_Proj_1075C(pos, &out, CamGet_100BC(mask), view);
    pan = fn_1_F6A8(&out.x, (s32 *)view);
    HuAudFXPlayDelayPan(id, pan, delay);
}

static M784SNDVIEW *fn_1_BCB4_10A24(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static f32 M784_Proj_10A24(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
static s32 fn_1_BE6C_10A24(f32 dist)
{
    M784RANGE *r = &lbl_1_data_848;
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
void fn_1_10A24(u16 mask, s32 id, Vec *pos){
    M784SNDVIEW *view;
    M784SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 vol;
    s32 pan;

    v = fn_1_BCB4_10A24(mask);
    view = v;
    dist = M784_Proj_10A24(pos, &out, CamGet_100BC(mask), view);
    vol = fn_1_BE6C_10A24(dist);
    pan = fn_1_F6A8(&out.x, (s32 *)view);
    HuAudFXPlayVolPan(id, vol, pan);
}

static M784SNDVIEW *fn_1_BCB4_10E1C(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static f32 M784_Proj_10E1C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
static s32 fn_1_BE6C_10E1C(f32 dist)
{
    M784RANGE *r = &lbl_1_data_848;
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
void fn_1_10E1C(u16 mask, s32 id, Vec *pos, u16 delay){
    M784SNDVIEW *view;
    M784SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 vol;
    s32 pan;

    v = fn_1_BCB4_10E1C(mask);
    view = v;
    dist = M784_Proj_10E1C(pos, &out, CamGet_100BC(mask), view);
    vol = fn_1_BE6C_10E1C(dist);
    pan = fn_1_F6A8(&out.x, (s32 *)view);
    HuAudFXPlayDelayVolPan(id, vol, pan, delay);
}

static M784SNDVIEW *fn_1_BCB4_1121C(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static f32 M784_Proj_1121C(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
s16 fn_1_1121C(u16 mask, s32 id, Vec *pos){
    M784SNDVIEW *view;
    M784SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_BCB4_1121C(mask);
    view = v;
    dist = M784_Proj_1121C(pos, &out, CamGet_100BC(mask), view);
    pan = fn_1_F6A8(&out.x, (s32 *)view);
    HuAudFXPanning(id, pan);
    return pan;
}

static M784SNDVIEW *fn_1_BCB4_114EC(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static f32 M784_Proj_114EC(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
void fn_1_114EC(u16 mask, s32 id, Vec *pos){
    M784SNDVIEW *view;
    M784SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;

    v = fn_1_BCB4_114EC(mask);
    view = v;
    dist = M784_Proj_114EC(pos, &out, CamGet_100BC(mask), view);
    pan = fn_1_F6A8(&out.x, (s32 *)view);
    HuAudFXPlayPan(id, pan);
}

static HU3D_CAMERA *fn_1_BC50_117AC(u16 mask)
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
s32 fn_1_117AC(u16 mask, s32 id, Vec *pos){
    HU3D_CAMERA *cam = fn_1_BC50_117AC(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_F5B4(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

static HU3D_CAMERA *fn_1_BC50_1194C(u16 mask)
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
void fn_1_1194C(u16 mask, s32 charNo, Vec *pos){
    HU3D_CAMERA *cam = fn_1_BC50_1194C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_F5B4(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

static M784SNDVIEW *fn_1_BCB4_11AE4(u16 mask)
{
    s32 i;
    M784SNDVIEW *v;

    v = lbl_1_data_788;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_788;
}
static f32 M784_Proj_11AE4(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
static HU3D_CAMERA *fn_1_BC50_11AE4(u16 mask)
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
void fn_1_11AE4(u16 mask, s32 charNo, Vec *pos){
    M784SNDVIEW *view;
    M784SNDVIEW *v;
    Vec out;
    f32 dist;
    s16 pan;
    s16 vol;
    HU3D_CAMERA *cam;
    HU3D_CAMERA *c;
    Vec d;

    v = fn_1_BCB4_11AE4(mask);
    view = v;
    dist = M784_Proj_11AE4(pos, &out, fn_1_BC50_11AE4(mask), view);
    pan = fn_1_F6A8(&out.x, (s32 *)view);
    CharModelVoicePanSet(charNo, pan);
    cam = fn_1_BC50_11AE4(mask);
    c = cam;
    PSVECSubtract(&c->pos, pos, &d);
    vol = fn_1_F5B4(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

#pragma dont_inline on
s32 fn_1_11F30(s32 id, s16 pitch){
    return HuAudFXPitchSet(id, pitch) == 0;
}

void fn_1_11F68(void){
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m = lbl_1_bss_180;
    u8 cmp[2];

    if (m == 0) {
        n = fn_1_1383C(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_180 = self;
            base = self;
            fn_1_12D14(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_11FE8(SPRCACHE *m, s16 del){
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_128A8(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

void fn_1_1206C(void){
    SPRCACHE *t = lbl_1_bss_180;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_128A8(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_180 = NULL;
        }
        fn_1_1393C(m);
    }
}

ANIMDATA *fn_1_12108(s32 id){
    SPRCACHE *a = lbl_1_bss_180;
    SPRCACHE *b = a;
    SPRCACHE *m = b;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;

    fn_1_1279C(&it.n, m, &id);
    cur = it;
    {
        SPRNODE **er = SprRoot(m);

        end.n = (SPRNODE *)er;
    }
    if (cur.n != end.n) {
        return SprDeref(&cur)->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    {
        ANIMDATA **vp = &fn_1_12674(m, &id)->val;

        *vp = anim;
    }
    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline on
void fn_1_121C8(void){
    u8 cmp[2];
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *m;

    m = lbl_1_bss_180;
    if (m == 0) {
        n = fn_1_1383C(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_180 = self;
            base = self;
            fn_1_12D14(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
void fn_1_12248(void){
    SPRCACHE *t = lbl_1_bss_180;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_128A8(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_180 = NULL;
        }
        fn_1_1393C(m);
    }
}

void fn_1_122E4(s32 *ids, s32 count){
    s32 *end = ids + count;

    while (ids != end) {
        SPRITER e;
        SPRITER it;
        SPRITER cur;
        s32 k;
        SPRCACHE *a;
        SPRCACHE *b;
        SPRCACHE *m;
        SPRCACHE *m2;

        k = *ids++;
        a = lbl_1_bss_180;
        b = a;
        m = b;
        m2 = m;
        fn_1_1279C(&it.n, m2, &k);
        cur = it;
        {
            SPRCACHE *em = m;
            SPRNODE **er = SprRoot(em);

            e.n = (SPRNODE *)er;
        }
        if (cur.n != e.n) {
            SPRPAIR *pp = SprDeref(&cur);
        } else {
            ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
            SPRCACHE *m3 = m;
            ANIMDATA **vp = &fn_1_12674(m3, &k)->val;
            ANIMDATA **vp2 = vp;

            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_123D4(s32 id){
    s32 k = id;
    SPRCACHE *a = lbl_1_bss_180;
    SPRCACHE *b = a;
    SPRCACHE *m = b;
    SPRCACHE *m2 = m;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    ANIMDATA *anim;
    ANIMDATA *ret;

    fn_1_1279C(&it.n, m2, &k);
    cur = it;
    {
        SPRCACHE *e = m;
        SPRNODE **er = SprRoot(e);

        end.n = (SPRNODE *)er;
    }
    if (cur.n != end.n) {
        ret = SprDeref(&cur)->val;
    } else {
        SPRCACHE *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = &fn_1_12674(m3, &k)->val;
            ANIMDATA **vp2 = vp;

            *vp2 = anim;
        }
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

void fn_1_124B0(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT){
    SPRCACHE *a;
    SPRCACHE *volatile b;
    SPRCACHE *m;
    SPRCACHE *m2;
    SPRITER cur;
    SPRITER it;
    SPRITER end;
    s32 k;
    ANIMDATA *anim;
    ANIMDATA *ret;
    s32 idx;
    s32 t;
    s32 idx2;

    k = id;
    a = lbl_1_bss_180;
    b = a;
    m = b;
    m2 = m;
    fn_1_1279C(&it.n, m2, &k);
    cur = it;
    {
        SPRCACHE *e = m;
        SPRNODE **volatile er = &e->root;
        SPRNODE **er2 = er;

        end.n = (SPRNODE *)er2;
    }
    if (cur.n != end.n) {
        ret = SprDeref(&cur)->val;
    } else {
        SPRCACHE *m3;

        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **volatile vp = &fn_1_12674(m3, &k)->val;
            ANIMDATA **vp2 = vp;

            *vp2 = anim;
        }
        HuSprAnimLock(anim);
        ret = anim;
    }
    anim = ret;
    if (bmp < 0) {
        idx = 0;
    } else {
        if (bmp >= anim->bmpNum) {
            t = anim->bmpNum - 1;
        } else {
            t = bmp;
        }
        idx = t;
    }
    idx2 = idx;
    HuSprTexLoad(anim, (s16)idx2, (s16)texMap, wrapS, wrapT, 1);
}

SPRCACHE *fn_1_125F8(SPRCACHE *m, s16 del){
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_128A8(m, *q);
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

SPRPAIR *fn_1_12674(SPRCACHE *m, s32 *key){
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (SprLess(&m->cmp, *key, cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLess(&m->cmp, pred->pair.key, *key) != 0) {
        pair.val = NULL;
        pair.key = *key;
        return &fn_1_12D54(m, parent, left, upd, &pair)->pair;
    }
    return &pred->pair;
}

SPRNODE *fn_1_1279C(SPRNODE **out, SPRCACHE *m, s32 *key){
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

#pragma dont_inline on
void fn_1_128A8(SPRCACHE *m, SPRNODE *volatile n){
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_128A8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_128A8(m, (c)->right);      }      fn_1_13518(fn_1_12D10(m), &(c)->pair);      fn_1_134F0(fn_1_12D08((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_128A8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_128A8(m, (c)->right);      }      fn_1_13518(fn_1_12D10(m), &(c)->pair);      fn_1_134F0(fn_1_12D08((SPRCACHE *)m), (c), 1);      }      fn_1_12D10(m);      fn_1_12D08((SPRCACHE *)m);      fn_1_1393C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_128A8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_128A8(m, (c)->right);      }      fn_1_13518(fn_1_12D10(m), &(c)->pair);      fn_1_134F0(fn_1_12D08((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_128A8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_128A8(m, (c)->right);      }      fn_1_13518(fn_1_12D10(m), &(c)->pair);      fn_1_134F0(fn_1_12D08((SPRCACHE *)m), (c), 1);      }      fn_1_12D10(m);      fn_1_12D08((SPRCACHE *)m);      fn_1_1393C(b);      }      fn_1_134EC(m);      fn_1_134E8(&m->root);      fn_1_1393C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_128A8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_128A8(m, (c)->right);      }      fn_1_13518(fn_1_12D10(m), &(c)->pair);      fn_1_134F0(fn_1_12D08((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_128A8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_128A8(m, (c)->right);      }      fn_1_13518(fn_1_12D10(m), &(c)->pair);      fn_1_134F0(fn_1_12D08((SPRCACHE *)m), (c), 1);      }      fn_1_12D10(m);      fn_1_12D08((SPRCACHE *)m);      fn_1_1393C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_128A8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_128A8(m, (c)->right);      }      fn_1_13518(fn_1_12D10(m), &(c)->pair);      fn_1_134F0(fn_1_12D08((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_128A8(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_128A8(m, (c)->right);      }      fn_1_13518(fn_1_12D10(m), &(c)->pair);      fn_1_134F0(fn_1_12D08((SPRCACHE *)m), (c), 1);      }      fn_1_12D10(m);      fn_1_12D08((SPRCACHE *)m);      fn_1_1393C(b);      }      fn_1_134EC(m);      fn_1_134E8(&m->root);      fn_1_1393C(a);
    }
    (void)n;
    fn_1_1393C(n);
}

#pragma dont_inline reset
void *fn_1_12D08(void *p)
{
    return (u8 *)p + 4;
}

asm void * fn_1_12D10()
{
    nofralloc
    blr
}

#pragma dont_inline on
void fn_1_12D14(SPRCACHE *m, u8 *cmp, u8 *cmp2){
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}

SPRNODE *fn_1_12D54(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair){
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_858);
        fn_800F6464();
    }
    n = fn_1_1383C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_873);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

            d2->key = pair->key;
            d2->val = pair->val;
        }
    }
    n3->right = NULL;
    n3->left = NULL;
    n3->parent = (u32)parent | (n3->parent & 1);
    if (left != 0) {
        parent->left = n3;
    } else {
        parent->right = n3;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        SPRNODE **volatile rp = &m->root;

        fn_1_12EBC(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
void fn_1_12EBC(SPRNODE *x, SPRNODE *root){
    x->parent |= 1;
    while (x != root && SprIsRed(SprParentOf(x)) == 1) {
        if (SprParentOf(x) == SprParentOf(SprParentOf(x))->left) {
            SPRNODE *u = SprParentOf(SprParentOf(x))->right;

            if (u != 0 && SprIsRed(u) == 1) {
                SPRNODE *t = SprParentOf(x);

                t->parent &= ~1;
                u->parent &= ~1;
                x = SprParentOf(SprParentOf(x));
                x->parent |= 1;
            } else {
                if (x == SprParentOf(x)->right) {
                    x = SprParentOf(x);
                    fn_1_133C4(x, &root);
                }
                {
                    SPRNODE *t = SprParentOf(x);

                    t->parent &= ~1;
                }
                {
                    SPRNODE *t = SprParentOf(SprParentOf(x));

                    t->parent |= 1;
                }
                fn_1_132FC(SprParentOf(SprParentOf(x)), &root);
            }
        } else {
            SPRNODE *u = SprParentOf(SprParentOf(x))->left;

            if (u != 0 && SprIsRed(u) == 1) {
                SPRNODE *t = SprParentOf(x);

                t->parent &= ~1;
                u->parent &= ~1;
                x = SprParentOf(SprParentOf(x));
                x->parent |= 1;
            } else {
                if (x == SprParentOf(x)->left) {
                    x = SprParentOf(x);
                    fn_1_132FC(x, &root);
                }
                {
                    SPRNODE *t = SprParentOf(x);

                    t->parent &= ~1;
                }
                {
                    SPRNODE *t = SprParentOf(SprParentOf(x));

                    t->parent |= 1;
                }
                fn_1_133C4(SprParentOf(SprParentOf(x)), &root);
            }
        }
    }
    {
        SPRNODE *r = root;

        r->parent &= ~1;
    }
}

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
void fn_1_132FC(SPRNODE *x, SPRNODE **root){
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
#undef SPR_PARR

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))
void fn_1_133C4(SPRNODE *x, SPRNODE **root){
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
#undef SPR_PARR

#pragma dont_inline reset
M784VIEW *fn_1_1348C(M784VIEW *thisP, s16 del){
    if (thisP != 0) {
        lbl_1_bss_180 = NULL;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

asm void fn_1_134E8()
{
    nofralloc
    blr
}

asm void fn_1_134EC()
{
    nofralloc
    blr
}

#pragma dont_inline on
void fn_1_134F0(void *alloc, void *p, s32 n){
    fn_1_1393C(p);
}

#pragma dont_inline reset
asm void fn_1_13518()
{
    nofralloc
    blr
}

#pragma dont_inline on
void *fn_1_1351C(s32 size){
    void *p;

    switch (lbl_1_rodata_C18) {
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

extern s32 lbl_1_rodata_3D0;
extern s32 lbl_1_rodata_828;
#pragma dont_inline on
/* Creates the operator new heap (lbl_1_bss_188) on first use. */
void fn_1_135A0(void)
{
    if (*(OPHEAP **)lbl_1_bss_188 == 0) {
        s32 size = lbl_1_rodata_3D0;
        void *mem;

        switch (lbl_1_rodata_828) {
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
            void *m1;

            m1 = mem;
            m2 = m1;
            *(OPHEAP **)lbl_1_bss_188 = fn_1_13A98(m2, size);
        }
    }
}
#pragma dont_inline reset

#pragma dont_inline off
void fn_1_1366C(void *object, void *dtor, void **regmem){
    regmem[0] = lbl_1_bss_190;
    regmem[1] = dtor;
    regmem[2] = object;
    lbl_1_bss_190 = regmem;
}

void fn_1_13694(void){
    M783CLEANNODE *n;

    while ((n = (M783CLEANNODE *)lbl_1_bss_190) != 0) {
        lbl_1_bss_190 = n->next;
        n->dtor(n->obj, -1);
    }
}

#pragma dont_inline on
#pragma optimization_level 4
u8 fn_1_136F4(M784DELEGATE *m){
    s32 a = m->adj;
    s32 v = m->vidx;
    s32 f = (s32)m->fn;
    u8 r = 1;

    if (a == 0 && v == 0 && f == 0) {
        r = 0;
    }
    return r;
}

u8 fn_1_13724(M784DELEGATE *a, M784DELEGATE *b){
    s32 x0 = a->adj;
    s32 y0 = b->adj;
    s32 x1 = a->vidx;
    s32 y1 = b->vidx;
    s32 x2 = (s32)a->fn;
    s32 y2 = (s32)b->fn;
    u8 r = 1;

    if (x0 != y0 || x1 != y1 || x2 != y2) {
        return r;
    }
    return 0;
}

#pragma optimization_level reset
asm void fn_1_13760(void){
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

asm void fn_1_13794(void){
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

asm void fn_1_137C8(void){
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

asm void fn_1_137F0(void){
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

M784DELEGATE *fn_1_13818(s32 adj, M784DELEGATE *src, M784DELEGATE *dst){
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

void *fn_1_1383C(u32 size){
    extern char lbl_1_data_89C[];
    void *p;

    if (*(void **)lbl_1_bss_188 == 0) {
        fn_1_135A0();
    }
    p = fn_1_13C88(*(OPHEAP **)lbl_1_bss_188, size);
    p != 0 ? (void)0 : __msl_assertion_failed((const char *)&lbl_1_data_890, lbl_1_data_89C, 0x20);
    return p;
}

void *fn_1_138BC(u32 size){
    void *p;
    extern char lbl_1_data_89C[];

    if (*(void **)lbl_1_bss_188 == 0) {
        fn_1_135A0();
    }
    p = fn_1_13C88(*(OPHEAP **)lbl_1_bss_188, size);
    p != 0 ? (void)0 : __msl_assertion_failed((const char *)&lbl_1_data_890, lbl_1_data_89C, 0x20);
    return p;
}

void fn_1_1393C(void *ptr){
    extern char lbl_1_data_8A4[];
    extern char lbl_1_data_89C[];

    *(void **)lbl_1_bss_188 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_8A4, lbl_1_data_89C, 0x26);
    fn_1_13AE8(*(OPHEAP **)lbl_1_bss_188, ptr);
}

void fn_1_139A0(void *ptr){
    (*(void **)lbl_1_bss_188 != 0) ? (void)0 : __msl_assertion_failed("h != 0", "h.c", 0x26);
    fn_1_13AE8(*(void **)lbl_1_bss_188, ptr);
}

void *fn_1_13A04(OPHEAP *h, HEAPBLK *blk, s32 size){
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

OPHEAP *fn_1_13A98(void *mem, s32 size){
    OPHEAP *h;

    h = mem;
    size = size - 0xC;
    fn_1_13C10(h, (u8 *)h + 0xC, size);
    return h;
}

void fn_1_13AE8(OPHEAP *h, void *p){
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
        fn_1_13BCC(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_13BCC(h, blk);
    }
}

void fn_1_13BCC(OPHEAP *h, HEAPBLK *blk){
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

void fn_1_13C10(OPHEAP *h, void *base0, s32 size){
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

void *fn_1_13C88(OPHEAP *h, u32 n){
    u32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_13A04(h, fn_1_13CF0(h, n), n);
}

HEAPBLK *fn_1_13CF0(OPHEAP *h, s32 size){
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

void fn_1_13D48(M784LOOK *look, f32 pitch, f32 yaw){
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_1412C(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
void fn_1_13E0C(M784LOOK *look, f32 pitch){
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_1412C(look, &x, &y, &z);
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
void fn_1_14064(M784LOOK *look, f32 roll){
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

void fn_1_140D0(M784LOOK *look){
    Vec x;
    Vec y;
    Vec z;

    fn_1_1412C(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

void fn_1_1412C(M784LOOK *look, Vec *x, Vec *y, Vec *z){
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

void fn_1_141D4(M784LOOK *look, Mtx m){
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

void fn_1_14228(M784LOOK *look, Vec *v){
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_14290(look, &d);
}

void fn_1_14290(M784LOOK *look, Vec *d){
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

void fn_1_142E4(void *p){
#define LK ((M784LOOK *)p)
    LK->up.x = lbl_1_rodata_CB0;
    LK->up.y = lbl_1_rodata_CB4;
    LK->up.z = lbl_1_rodata_CB0;
    LK->pos.x = lbl_1_rodata_CB0;
    LK->pos.y = lbl_1_rodata_CB0;
    LK->pos.z = lbl_1_rodata_CB8;
    LK->target.x = lbl_1_rodata_CB0;
    LK->target.y = lbl_1_rodata_CB0;
    LK->target.z = lbl_1_rodata_CB0;
#undef LK
}

void fn_1_14378(M784LOOK *look, Vec *pos){
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

void fn_1_143E4(M784LOOK *look, Vec *a, Vec *b, f32 t){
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

void fn_1_1449C(M784CAMENT *e, u16 bit){
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_144DC(M784CAMENT *e, u16 bit){
    Hu3DCameraPosSetV(bit, &e->a, &e->b, &e->c);
}

void fn_1_1451C(M784LOOK *look){
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

f32 fn_1_14554(M784LOOK *look, void *b, M784VEC *list){
    M784SOLVE s;
    M784SOLVE *sp = &s;
    M784VEC *va = &sp->a;
    M784VEC *va2 = va;
    M784VEC *vb;
    M784VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_14A68(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        fn_1_1393C(d);
    }
    fn_1_166DC(&s.a, 0);
    return res;
}

M784SOLVE *fn_1_14620(M784SOLVE *s, s16 del){
    if (s != 0) {
        if (&s->b != 0) {
            if (&s->b != 0) {
                if (&s->b != 0) {
                    void *const *p = &s->b.data;

                    if (*p != 0) {
                        void **q = &s->b.data;
                        void *d = *q;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&s->a != 0) {
            if (&s->a != 0) {
                fn_1_166DC(&s->a, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(s);
        }
    }
    return s;
}

#pragma dont_inline reset
M784INTVEC *fn_1_146EC(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1393C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_14780(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1393C(d);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
typedef struct M731Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M731VEC;
typedef struct M731Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M731VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M731VEC b; /* f32[] sphere radii */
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
} M731SOLVE;
f32 fn_1_1480C(M784LOOK *look, void *b, void *target){
    M731SOLVE s;
    M731VEC list;
    M731VEC *lp = &list;
    M731VEC *lp2;
    M731SOLVE *sp;
    M731VEC *va;
    M731VEC *va2;
    M731VEC *vb;
    M731VEC *vb2;
    f32 ret;
    f32 res2;
    f32 res;
    void *d2;
    void *d;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_15884(lp2, 1, (s32 *)&target);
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
    fn_1_14A68(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;

        fn_1_1393C(d);
    }
    fn_1_166DC(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;

        fn_1_1393C(d2);
    }
    return ret;
}

#pragma dont_inline reset
M784INTVEC *fn_1_14948(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1393C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_149DC(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1393C(d);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
void fn_1_14A68(M784SOLVE *s, M784LOOK *look, void *b, M784VEC *arr){
    if (fn_1_14AF8(s, look, arr) > 0) {
        fn_1_14CC0(s, b);
        fn_1_14E60(s);
        fn_1_15138(s);
        fn_1_1520C(s, b);
        fn_1_1551C(s, look);
    }
}

extern f32 lbl_1_rodata_90C;
typedef struct M731Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M731SPHERE;
typedef struct M731IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M731INTVEC;
s32 fn_1_14AF8(M784SOLVE *s, M784LOOK *look, M784VEC *arr){
    f32 r;
    M731SPHERE **volatile ptmp;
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
    M731SPHERE *sp;
    M731SPHERE ***pd;
    M731SPHERE **pp;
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
    fn_1_16680(&s->a);
    s->b.count = 0;
    fn_1_1645C(&s->a, cnt);
    fn_1_15D34(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M731SPHERE ***)&arr->data;
        ptmp = (M731SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_90C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_15E68(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_1597C((M731INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
void fn_1_14CC0(M784SOLVE *s, void *b){
    M784VPORT *vp = b;
    s32 n = s->a.count;
    s32 cnt = n;
    s32 i;
    f32 *radii = s->b.data;
    Vec *pts = s->a.data;

    s->zmin = pts[0].z - radii[0];
    for (i = 1; i < cnt; i++) {
        f32 t = ((Vec *)s->a.data)[i].z - ((f32 *)s->b.data)[i];
        f32 cur = s->zmin;
        f32 m;

        m = M784_Min2(cur, t);
        s->zmin = m;
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov / 2);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
}

void fn_1_14E60(M784SOLVE *s){
    s32 cnt = s->a.count;
    s32 i;
    Vec *first = s->a.data;

    s->xmin = first->x;
    s->xmax = ((Vec *)s->a.data)->x;
    s->ymax = ((Vec *)s->a.data)->y;
    s->ymin = ((Vec *)s->a.data)->y;
    for (i = 0; i < cnt; i++) {
        Vec *p = (Vec *)s->a.data + i;
        f32 dz = p->z - s->zmin;
        f32 ex;
        f32 ey;
        f32 cur;
        f32 v;
        f32 t1;
        volatile f32 t2;
        volatile f32 t3;

        if (dz < lbl_1_rodata_CFC) {
            continue;
        }
        ex = s->halfW * dz + ((f32 *)s->b.data)[i];
        ey = s->halfH * dz + ((f32 *)s->b.data)[i];
        v = p->x - ex;
        cur = s->xmin;
        t1 = M784_Min2(cur, v);
        t2 = t1;
        t3 = t2;
        s->xmin = t3;
        v = p->x + ex;
        cur = s->xmax;
        t1 = M784_Max2(cur, v);
        t2 = t1;
        t3 = t2;
        s->xmax = t3;
        v = p->y + ey;
        cur = s->ymax;
        t1 = M784_Max2(cur, v);
        t2 = t1;
        t3 = t2;
        s->ymax = t3;
        v = p->y - ey;
        cur = s->ymin;
        t1 = M784_Min2(cur, v);
        t2 = t1;
        t3 = t2;
        s->ymin = t3;
    }
}

void fn_1_15138(M784SOLVE *s){
    f32 sx;
    f32 sy;
    f32 m;

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    sy = s->sy;
    sx = s->sx;
    m = M784_Max2(sx, sy);
    s->result = m;
}

void fn_1_1520C(M784SOLVE *s, void *b){
#define vp ((M784VPORT *)b)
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
        k = M784_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M784_Clamp01(vp->biasX);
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
void fn_1_1551C(M784SOLVE *s, M784LOOK *look){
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

void fn_1_155E4(void *p){
#define LK ((M784LOOK *)p)
    LK->pos.x = lbl_1_rodata_CB0;
    LK->pos.y = lbl_1_rodata_CB4;
    LK->pos.z = lbl_1_rodata_CB8;
    LK->up.x = lbl_1_rodata_CB8;
    LK->up.y = lbl_1_rodata_CFC;
    LK->up.z = lbl_1_rodata_CFC;
    LK->target.x = lbl_1_rodata_D24;
    LK->target.y = lbl_1_rodata_D28;
    LK->target.z = lbl_1_rodata_D28;
#undef LK
}

void fn_1_15678(M784VPORT *v, u16 bit){
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_D24 * v->fov, near, far, v->w / v->h);
}

void fn_1_156F0(M784VPORT *v, u16 bit){
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_D28 * v->fov;
}

#pragma dont_inline reset
M784INTVEC *fn_1_15748(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        s32 *const *p = &thisP->data;

        if (*p != 0) {
            s32 **q = &thisP->data;
            s32 *d = *q;

            fn_1_1393C(d);
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
void *fn_1_157CC(M784VEC *v, s16 del){
    if (v != 0) {
        if (v != 0) {
            fn_1_166DC(v, 0);
        }
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

void *fn_1_1582C(M784VEC *v, s16 del){
    if (v != 0) {
        fn_1_166DC(v, 0);
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

#pragma dont_inline on
void fn_1_15884(M784VEC *v, u32 n, s32 *valp){
    s32 *p;
    u32 k;
    s32 *it;

    if (n != 0) {
        if ((u32)n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_8B8);
            fn_800F6464();
        }
        p = fn_1_1383C(n * 4);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_8CD);
            fn_800F6464();
        }
        v->data = p;
        v->count = n;
        v->unk0 = n;
        k = n;
        it = v->data;
        while (k != 0) {
            *it = *valp;
            it++;
            k--;
        }
    }
}

#pragma dont_inline reset
void fn_1_1597C(M784INTVEC *vec, s32 *pos, s32 n, s32 *val){
    s32 *end;
    s32 *src;
    s32 *dst;
    s32 elemsAfter;
    s32 idx;
    s32 newCount;
    s32 cap;
    s32 *old;
    s32 *buf;
    s32 k;
    u32 max;

    if (n == 0) {
        return;
    }
    max = VecMaxSize(vec);
    if (n > max || vec->count > max - n) {
        fprintf(&__files[2], "vector::insert length error\n");
        fn_800F6464();
    }
    if (vec->count + n <= VecCapacity(vec)) {
        end = VecEnd(vec);
        elemsAfter = end - pos;
        if (end - (elemsAfter - n) <= val && val < end) {
            val += n;
        }
        if (elemsAfter != 0) {
            VecCopyBackward(pos, end, end + n);
        }
        VecFill(pos, n, val);
        vec->count += n;
        return;
    }
    idx = pos - vec->data;
    old = vec->data;
    newCount = vec->count + n;
    cap = (vec->unk0 != 0) ? vec->unk0 : 1;
    while (newCount > cap) {
        if (cap < (max >> 1)) {
            cap <<= 1;
        } else {
            cap = max;
        }
    }
    buf = fn_1_1383C(cap * 4);
    if (buf == 0) {
        fprintf(&__files[2], "Memory allocation failure");
        fn_800F6464();
    }
    vec->data = buf;
    VecFill(buf + idx, n, val);
    if (old != 0) {
        dst = vec->data;
        for (src = old; src < old + idx;) {
            *dst = *src;
            src++;
            dst++;
        }
        dst = vec->data + (idx + n);
        for (src = old + idx; src < old + vec->count;) {
            *dst = *src;
            src++;
            dst++;
        }
        fn_1_1393C(old);
    }
    vec->count = newCount;
    vec->unk0 = cap;
}

#pragma dont_inline on
void fn_1_15D34(M784VEC *v, u32 n){
    s32 *old;
    s32 *nbuf;
    s32 *src;
    s32 *dst;
    s32 *end;
    s32 *nb;

    if (n > (u32)v->unk0) {
        if (n > 0x3FFFFFFF) {
            fprintf(&__files[2], lbl_1_data_904);
            fn_800F6464();
        }
        old = v->data;
        nbuf = fn_1_1383C(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_8CD);
            fn_800F6464();
        }
        v->data = nbuf;
        if (old != 0) {
            nb = v->data;
            end = old + v->count;
            dst = nb;
            for (src = old; src < end; src++) {
                *dst = *src;
                dst++;
            }
            fn_1_1393C(old);
        }
        v->unk0 = n;
    }
}

void fn_1_15E68(M784VEC *v, Vec *pos, u32 n, Vec *val){
    Vec *end;
    Vec *old;
    Vec *nbuf;
    Vec *p;
    Vec *q;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x15555555;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_8E7);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (Vec *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                *p = *val;
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                *p = *val;
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                *p = *q;
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                *p = *q;
            }
            for (p = pos, k = n; k != 0; k--) {
                *p = *val;
                p++;
            }
        }
    } else {
        M784VEC tmp;

        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_1383C(cap * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_8CD);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            *p = *val;
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            *p = *q;
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1393C(tmp.data);
        }
    }
}

void fn_1_1645C(M784VEC *v, u32 n){
    M784VEC tmp;
    Vec *nbuf;
    Vec *src;
    Vec *dst;

    if (n > (u32)v->unk0) {
        if (n > 0x15555555) {
            fprintf(&__files[2], lbl_1_data_904);
            fn_800F6464();
        }
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        nbuf = fn_1_1383C(n * 12);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_8CD);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = n;
        dst = tmp.data;
        for (src = v->data; src < (Vec *)v->data + v->count; src++) {
            *dst = *src;
            dst++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            fn_1_1393C(tmp.data);
        }
    }
}

#pragma dont_inline off
void fn_1_16680(M784VEC *v){
    Vec *it;
    Vec *begin;
    Vec *d;
    void **pd;

    pd = &v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        it--;
        d = M784_VecDtor(it);
    }
    v->count = 0;
}

M784VEC *fn_1_166DC(M784VEC *v, s16 del){
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            --it;
            M784_VecDtor(it);
        }
        v->count = 0;
        {
            void **p2 = &v->data;

            if (*p2 != 0) {
                void **p3 = &v->data;
                void *d = *p3;

                fn_1_1393C(d);
            }
        }
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

#pragma dont_inline on
void fn_1_16780(M784LOOK *look, M784POSE *pose){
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

#pragma dont_inline off
void fn_1_16820(M784LOOK *look, M784POSE *pose){
    Mtx m;

    fn_1_141D4(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}

void fn_1_16884(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t){
    Mtx m;
    Quaternion q;
    Vec p;
    Vec s1;
    Vec s2;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_D6C - t);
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

static void M784_BlendLook_16994(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_D6C - t);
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
extern f32 lbl_1_rodata_97C;
void fn_1_1E398(M784LOOK *look, M784POSE *pose)
{
    Mtx m;

    fn_1_141D4(look, m);
    pose->pos.x = look->pos.x;
    pose->pos.y = look->pos.y;
    pose->pos.z = look->pos.z;
    C_QUATMtx(&pose->q, m);
}
static void M784_BlendLook(M784LOOK *out, M784POSE *a, M784POSE *b, f32 t)
{
    Vec s1;
    Vec s2;
    Vec p;
    Quaternion q;
    Mtx m;

    C_QUATSlerp(&a->q, &b->q, &q, t);
    PSVECScale(&a->pos, &s1, lbl_1_rodata_97C - t);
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
void fn_1_16994(M784LOOK *out, M784LOOK *a, M784LOOK *b, f32 t){
    M784POSE pa;
    M784POSE pb;

    fn_1_1E398(a, &pa);
    fn_1_1E398(b, &pb);
    M784_BlendLook(out, &pa, &pb, t);
}

#pragma dont_inline on
M784CAMMOTION *fn_1_16B04(M784CAMMOTION *thisP, s32 dataNum, u16 bit){
    thisP->model = -1;
    fn_1_1C5C8(thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_928;
    thisP->vtbl = lbl_1_data_928 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_16C2C(thisP, bit);
    fn_1_20A60((M784MODELREC *)thisP, 0x40000002);
    return thisP;
}

M784CAMMOTION *fn_1_16B9C(M784CAMMOTION *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_928;
        thisP->vtbl = lbl_1_data_928 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_1C6A4(thisP->base, 0);
        if (thisP != 0) {
            fn_1_20A18((M784MODELREC *)thisP, -1);
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_16C2C(M784CAMMOTION *thisP, u16 bit){
    s16 m;

    fn_1_20A18((M784MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_20DF4((M784MODELREC *)thisP, 0);
    fn_1_21BBC((M784MODELREC *)thisP, lbl_1_rodata_D70, 1);
}

void fn_1_16CB8(M784CAMMOTION *thisP, u16 bit){
    if ((u8)fn_1_16D68(thisP)) {
        s16 m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_16D14(M784CAMMOTION *thisP){
    if ((u8)fn_1_16D68(thisP)) {
        s16 m = (s16)(s32)thisP->model;

        Hu3DCameraMotionOff(m);
    }
}

s32 fn_1_16D68(M784CAMMOTION *thisP){
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

f32 fn_1_16D9C(M784CAMMOTION *thisP){
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_D74;
    }
    return fn_1_21A34((M784MODELREC *)thisP) / fn_1_20098((M784MODELREC *)thisP);
}

void fn_1_16E14(M784CAMMOTION *thisP){
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_21D64((M784MODELREC *)thisP)) {
        fn_1_20A18((M784MODELREC *)thisP, -1);
    }
}

#pragma dont_inline reset
asm void fn_1_16E74(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16E14
}

asm void fn_1_16E7C(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_16B9C
}

asm void fn_1_16E84()
{
    nofralloc
    blr
}

asm void fn_1_16E88()
{
    nofralloc
    blr
}

#pragma dont_inline on
void *fn_1_16E8C(void *p){
#define P ((M784LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_142E4(p);
    return p;
#undef P
}

#pragma dont_inline reset
asm void fn_1_16EF0()
{
    nofralloc
    blr
}

#pragma dont_inline on
void fn_1_16EF4(M784LOOK *dst, M784LOOK *src){
    M784LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

void *fn_1_16F54(u8 *p){
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    u8 *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_19070(self, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1BFE0((struct M784Vec_s *)(p + 0x10), &t2, &vec);
    fn_1_1B55C(&vec, 0);
    lbl_1_bss_198 = p;
    *(s32 *)(p + 0x20) = 0;
    *(f32 *)(p + 0x24) = lbl_1_rodata_E30;
    return p;
}

#pragma dont_inline off
void *fn_1_1700C(void *p, s16 del){
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1B55C(p, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}

void *fn_1_17074(M784VEC *v, s16 del){
    if (v != 0) {
        if (v != 0) {
            fn_1_1B55C(v, 0);
        }
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

void *fn_1_170D4(M784VEC *v, s16 del){
    if (v != 0) {
        fn_1_1B55C(v, 0);
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

SPRCACHE *fn_1_1712C(SPRCACHE *m, s16 del){
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1873C(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

#pragma dont_inline on
u8 *fn_1_171B0(u8 *p, s16 del){
    if (p != 0) {
        lbl_1_bss_198 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1B55C((M784VEC *)(p + 0x10), 0);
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

                    fn_1_1873C((struct M784EvMap_s *)p, (struct M784EvNode_s *)*q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}

void fn_1_1727C(EVMAP *m, s32 key, M784FUNCTOR *f){
    EVNODE *it;
    EVNODE *tmp;
    EVNODE *end;
    EVNODE *e1;

    fn_1_18578(&tmp, m, &key);
    it = tmp;
    e1 = (EVNODE *)&m->root;
    end = e1;
    if (it == end) {
        u8 cb;
        u8 ca;
        FNSET s;
        EVPAIR p;
        EVPAIR q;
        EVINS res;

        fn_1_19750(&s, &ca, &cb);
        fn_1_1B1AC(&p, key, &s);
        q.key = p.key;
        fn_1_1964C(&q.set, &p.set);
        fn_1_18F1C(&res, m, &q);
        it = res.it;
        {
            FNNODE **rp = &q.set.root;

            if (*rp != 0) {
                FNNODE **rq = &q.set.root;

                fn_1_190B0(&q.set, *rq);
            }
        }
        {
            FNNODE **rp = &p.set.root;

            if (*rp != 0) {
                FNNODE **rq = &p.set.root;

                fn_1_190B0(&p.set, *rq);
            }
        }
        {
            FNNODE **rp = &s.root;

            if (*rp != 0) {
                FNNODE **rq = &s.root;

                fn_1_190B0(&s, *rq);
            }
        }
    }
    {
        EVPAIR *pr = &it->pair;
        FNSET *vs = &pr->set;
        FNINS r;
        FNINS r2;

        fn_1_19510(&r, vs, &f);
        r2 = r;
    }
}

EVPAIR *fn_1_17428(EVPAIR *p, s16 del){
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_190B0(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}

EVPAIR *fn_1_174BC(EVPAIR *p, s16 del){
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_190B0(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}

void fn_1_17550(EVMAP *m, M784FUNCTOR *f){
    EVNODE *it;
    EVNODE *volatile end;
    EVNODE *volatile b;
    EVNODE *volatile e1;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    EVNODE *e0;

    bp = &m->begin;
    b0 = *bp;
    b = b0;
    it = b;
    e0 = (EVNODE *)&m->root;
    e2 = e0;
    e1 = e2;
    end = e1;
    while (it != end) {
        EVPAIR *pr = &it->pair;

        s = &pr->set;
        fn_1_184DC(s, &f);
        fn_1_18684(&it);
    }
}

void *fn_1_175E0(void *self){
    M784EVHUB *hub;

    lbl_1_bss_19C = self;
    hub = fn_1_1383C(sizeof(M784EVHUB));
    if (hub != 0) {
        M784EVHUB *h = hub;
        M784VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M784VEC *v;
        M784VEC *v2;
        M784EVHUB *h2;
        M784EVHUB *h3;

        h2 = h;
        fn_1_19070(h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1BFE0(&h->queue, &t2, &vec);
        fn_1_1B55C(&vec, 0);
        lbl_1_bss_198 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_E30;
        h3 = h;
        hub = h3;
    }
    return self;
}

void *fn_1_176B4(void *self, s16 del){
    if (self != 0) {
        M784EVHUB *tmp = lbl_1_bss_198;
        M784EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_198 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1B55C(&hub->queue, 0);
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

                        fn_1_1873C((struct M784EvMap_s *)hub, *q1);
                    }
                }
            }
            fn_1_1393C(hub);
        }
        if (self != 0) {
            lbl_1_bss_19C = NULL;
        }
        if (del > 0) {
            fn_1_1393C(self);
        }
    }
    return self;
}

void fn_1_177B8(void){
    M784EVHUB *tmp = lbl_1_bss_198;
    M784EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M784VEC *q;

        t = fn_1_1B33C((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M784QENT *e1 = (M784QENT *)*dp;
            M784QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_17888(hub, (M784EVMSG *)e);
            fn_1_1BEC8(q);
        }
    }
}

void fn_1_17888(M784EVHUB *hub, M784EVMSG *msg){
    {          EVNODE *it;          EVNODE *tmp;          EVNODE *end;          EVNODE *e0;                   fn_1_18578(&tmp, &(hub)->map, &(msg)->key);          it = tmp;          e0 = (EVNODE *)&(hub)->map.root;          end = e0;          if (it != end && (it->pair.set.size != 0)) {              FNSET *set = &it->pair.set;              M784CALLER f;              M784CALLER g;              M784CALLER ret;              FNNODE *i;              FNNODE *i0;              FNNODE *last;                           f.fn = (void *)fn_1_17A50;              f.arg = (msg);              g = f;              i0 = set->begin;              i = i0;              last = (FNNODE *)&set->root;              while (i != last) {                  FNNODE **kp = &i;                                   g.fn(i->key, g.arg);                  fn_1_18684(kp);              }              ret = g;          } else {              printf(lbl_1_data_1440, (msg)->key);          }      }
}

s32 fn_1_17A50(M784FUNCTOR *f, void *arg){
    ((void (*)(M784FUNCTOR *, void *))(*(void ***)f)[3])(f, arg);
    return 0;
}

void fn_1_17A90(M784EVMSG *msg, f32 delay){
    M784EVHUB *volatile hubt = lbl_1_bss_198;
    M784EVHUB *hub = hubt;

    if (hub != 0) {
        if (delay > lbl_1_rodata_E30) {
            f32 t = hub->time + delay;
            M784QENT ent;
            M784QENT *volatile qp;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_1BF4C(&hub->queue, qp);
        } else {
            {          EVNODE *it;          EVNODE *tmp;          EVNODE *end;          EVNODE *e0;                   fn_1_18578(&tmp, &(hub)->map, &(msg)->key);          it = tmp;          e0 = (EVNODE *)&(hub)->map.root;          end = e0;          if (it != end && (it->pair.set.size != 0)) {              FNSET *set = &it->pair.set;              M784CALLER f;              M784CALLER g;              M784CALLER ret;              FNNODE *i;              FNNODE *i0;              FNNODE *last;                           f.fn = (void *)fn_1_17A50;              f.arg = (msg);              g = f;              i0 = set->begin;              i = i0;              last = (FNNODE *)&set->root;              while (i != last) {                  FNNODE **kp = &i;                                   g.fn(i->key, g.arg);                  fn_1_18684(kp);              }              ret = g;          } else {              printf(lbl_1_data_1440, (msg)->key);          }      }
        }
    }
}

#pragma dont_inline reset
#define lbl_1_data_990 (*(u8 (*)[])lbl_1_data_990)
#define lbl_1_data_980 (*(u8 (*)[])lbl_1_data_980)
void fn_1_17D0C(void **p)
{
    *p = lbl_1_data_990;
    *p = lbl_1_data_980;
}
#undef lbl_1_data_990
#undef lbl_1_data_980

#pragma dont_inline on
#define lbl_1_data_980 (*(void * *)lbl_1_data_980)
#define lbl_1_data_990 (*(u8 *)lbl_1_data_990)
void *fn_1_17D28(void *p, s16 del){
#define self ((M784FUNCTOR *)p)
    if (self != 0) {
        M784EVHUB *tmp;
        M784EVHUB *hub;

        self->vtbl = &lbl_1_data_980;
        tmp = lbl_1_bss_198;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M784FUNCTOR *fp;
            EVNODE **bp;
            EVNODE *b0;
            EVNODE *e0;
            EVNODE *e2;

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
                EVPAIR *pr = &it->pair;
                FNSET *s = &pr->set;

                fn_1_184DC(s, &fp);
                fn_1_18684(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_990;
        }
        if (del > 0) {
            fn_1_1393C(self);
        }
    }
    return p;
#undef self
}
#undef lbl_1_data_980
#undef lbl_1_data_990

typedef struct M731VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M731VECV;
typedef struct M731EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M731VECV queue; /* heap of M731QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M731EVHUB;
void fn_1_17E14(void *f, s32 key){
    M731EVHUB *hub;
    M731EVHUB *tmp = lbl_1_bss_198;

    hub = tmp;
    fn_1_1727C(&hub->map, key, f);
}

void fn_1_17E68(s32 a, s32 b, s32 *c, f32 delay){
    M784EVMSG msg = { 0, 0, 0 };
    M784EVHUB *volatile hubt;
    M784EVHUB *hub;

    msg.key = a;
    msg.b = b;
    msg.c = c;
    hubt = lbl_1_bss_198;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_E30) {
            f32 t = hub->time + delay;
            M784QENT ent;
            M784QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1BF4C(&hub->queue, qp);
        } else {
            M784EVMSG *mp = &msg;

            {          EVNODE *it;          EVNODE *tmp;          EVNODE *end;          EVNODE *e0;                   fn_1_18578(&tmp, &(hub)->map, &(mp)->key);          it = tmp;          e0 = (EVNODE *)&(hub)->map.root;          end = e0;          if (it != end && (it->pair.set.size != 0)) {              FNSET *set = &it->pair.set;              M784CALLER f;              M784CALLER g;              M784CALLER ret;              FNNODE *i;              FNNODE *i0;              FNNODE *last;                           f.fn = (void *)fn_1_17A50;              f.arg = (mp);              g = f;              i0 = set->begin;              i = i0;              last = (FNNODE *)&set->root;              while (i != last) {                  FNNODE **kp = &i;                                   g.fn(i->key, g.arg);                  fn_1_18684(kp);              }              ret = g;          } else {              printf(lbl_1_data_1440, (mp)->key);          }      }
        }
    }
}

void fn_1_1812C(s32 a, s32 b, f32 delay){
    M784EVMSG msg = { 0, 0, 0 };
    M784EVHUB *volatile hubt;
    M784EVHUB *hub;

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_198;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_E30) {
            f32 t = hub->time + delay;
            M784QENT ent;
            M784QENT *volatile qp;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1BF4C(&hub->queue, qp);
        } else {
            M784EVMSG *mp = &msg;

            {          EVNODE *it;          EVNODE *tmp;          EVNODE *end;          EVNODE *e0;                   fn_1_18578(&tmp, &(hub)->map, &(mp)->key);          it = tmp;          e0 = (EVNODE *)&(hub)->map.root;          end = e0;          if (it != end && (it->pair.set.size != 0)) {              FNSET *set = &it->pair.set;              M784CALLER f;              M784CALLER g;              M784CALLER ret;              FNNODE *i;              FNNODE *i0;              FNNODE *last;                           f.fn = (void *)fn_1_17A50;              f.arg = (mp);              g = f;              i0 = set->begin;              i = i0;              last = (FNNODE *)&set->root;              while (i != last) {                  FNNODE **kp = &i;                                   g.fn(i->key, g.arg);                  fn_1_18684(kp);              }              ret = g;          } else {              printf(lbl_1_data_1440, (mp)->key);          }      }
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_183E4(SPRCACHE *m, s16 del){
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1873C(m, *q);
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_18460(SPRCACHE *m, s16 del){
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_190B0(m, *q);
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

#pragma dont_inline on
u8 fn_1_184DC(FNSET *s, M784FUNCTOR **key){
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_19790(&tmp, s, key);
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

        fn_1_1A290(s, px);
    }
    return 1;
}

#pragma dont_inline off
SPRNODE *fn_1_18578(SPRNODE **out, SPRCACHE *m, s32 *key){
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

#pragma dont_inline on
#define IT ((FNNODE **)itp)
void fn_1_18684(void *itp){
    if ((*IT)->right != 0) {
        FNNODE *x = (*IT)->right;
        FNNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *IT = y;
    } else {
        u32 *pb;
        FNNODE *a;
        FNNODE *b;
        u32 *pq;
        FNNODE *g;
        FNNODE *h;

        goto test;
    body:
        pb = &(*IT)->parent;
        a = (FNNODE *)(*pb & ~1);
        b = a;
        *IT = b;
    test:
        pq = &(*IT)->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*IT != h->left) {
            goto body;
        }
        {
            u32 *pp = &(*IT)->parent;
            FNNODE *e = (FNNODE *)(*pp & ~1);
            FNNODE *f = e;

            *IT = f;
        }
    }
}
#undef IT

#pragma dont_inline reset
void *fn_1_18F04(void *p)
{
    return (u8 *)p + 4;
}

asm void * fn_1_18F0C()
{
    nofralloc
    blr
}

void *fn_1_18F10(void *p)
{
    return (u8 *)p + 4;
}

asm void fn_1_18F18()
{
    nofralloc
    blr
}

#pragma dont_inline off
EVINS *fn_1_18F1C(EVINS *out, EVMAP *m, EVPAIR *pair){
    EVNODE *pred = NULL;
    EVNODE *parent = (EVNODE *)EvRoot(m);
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        EVNODE *nn = fn_1_19878(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_9A2;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_9A3;
    return out;
}

#pragma dont_inline on
void fn_1_19070(SPRCACHE *m, u8 *cmp, u8 *cmp2){
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}

void fn_1_190B0(SPRCACHE *m, SPRNODE *volatile n){
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_190B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_190B0(m, (c)->right);      }      fn_1_1B390(fn_1_18F0C(m), &(c)->pair);      fn_1_1B368(fn_1_18F04((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_190B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_190B0(m, (c)->right);      }      fn_1_1B390(fn_1_18F0C(m), &(c)->pair);      fn_1_1B368(fn_1_18F04((SPRCACHE *)m), (c), 1);      }      fn_1_18F0C(m);      fn_1_18F04((SPRCACHE *)m);      fn_1_1393C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_190B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_190B0(m, (c)->right);      }      fn_1_1B390(fn_1_18F0C(m), &(c)->pair);      fn_1_1B368(fn_1_18F04((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_190B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_190B0(m, (c)->right);      }      fn_1_1B390(fn_1_18F0C(m), &(c)->pair);      fn_1_1B368(fn_1_18F04((SPRCACHE *)m), (c), 1);      }      fn_1_18F0C(m);      fn_1_18F04((SPRCACHE *)m);      fn_1_1393C(b);      }      fn_1_1B358(m);      fn_1_1B354(&m->root);      fn_1_1393C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_190B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_190B0(m, (c)->right);      }      fn_1_1B390(fn_1_18F0C(m), &(c)->pair);      fn_1_1B368(fn_1_18F04((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_190B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_190B0(m, (c)->right);      }      fn_1_1B390(fn_1_18F0C(m), &(c)->pair);      fn_1_1B368(fn_1_18F04((SPRCACHE *)m), (c), 1);      }      fn_1_18F0C(m);      fn_1_18F04((SPRCACHE *)m);      fn_1_1393C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_190B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_190B0(m, (c)->right);      }      fn_1_1B390(fn_1_18F0C(m), &(c)->pair);      fn_1_1B368(fn_1_18F04((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_190B0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_190B0(m, (c)->right);      }      fn_1_1B390(fn_1_18F0C(m), &(c)->pair);      fn_1_1B368(fn_1_18F04((SPRCACHE *)m), (c), 1);      }      fn_1_18F0C(m);      fn_1_18F04((SPRCACHE *)m);      fn_1_1393C(b);      }      fn_1_1B358(m);      fn_1_1B354(&m->root);      fn_1_1393C(a);
    }
    (void)n;
    fn_1_1393C(n);
}

#pragma dont_inline off
FNINS *fn_1_19510(FNINS *out, FNSET *s, M784FUNCTOR **key){
    FNNODE *pred = NULL;
    FNNODE *parent = (FNNODE *)FnRoot(s);
    FNNODE **cr = FnRoot(s);
    FNNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (FnLessR((u8 *)&s->begin, key, &cur->key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || FnLessR((u8 *)&s->begin, &pred->key, key) != 0) {
        FNNODE *nn = fn_1_199B8(s, parent, left, upd, key);

        out->it = nn;
        out->ok = lbl_1_data_9A0;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_9A1;
    return out;
}

#pragma dont_inline on
FNSET *fn_1_1964C(FNSET *dst, FNSET *src){
    dst->size = src->size;
    dst->root = src->root;
    dst->begin = src->begin;
    if (src->root != 0) {
        FNNODE **rp = &dst->root;
        FNNODE *copy;

        copy = fn_1_19B04(dst, src->root);
        *rp = copy;
        {
            FNNODE **pp = &dst->root;
            u32 *par = &(*pp)->parent;

            *par = (u32)&dst->root | (*par & 1);
        }
        {
            FNNODE *x = dst->root;

            while (x->left != 0) {
                x = x->left;
            }
            dst->begin = x;
        }
    } else {
        dst->begin = (FNNODE *)&dst->root;
    }
    return dst;
}

void fn_1_19750(SPRCACHE *m, u8 *cmp, u8 *cmp2){
    m->size = 0;
    m->root = NULL;
    *(u8 *)&m->cmp = *cmp;
    {
        FNNODE *r = (FNNODE *)&m->root;
        FNNODE **bp = &m->cmp;

        *bp = r;
    }
}

#pragma dont_inline off
FNNODE **fn_1_19790(FNNODE **out, FNSET *s, M784FUNCTOR **key){
    FNNODE **cr = FnRoot(s);
    FNNODE *cur = *cr;
    FNNODE *best = (FNNODE *)FnRoot(s);

    while (cur != 0) {
        if (FnLessR((u8 *)&s->begin, &cur->key, key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (FNNODE *)&s->root || FnLessR((u8 *)&s->begin, key, &best->key) != 0) {
        *out = (FNNODE *)&s->root;
    } else {
        *out = best;
    }
    return out;
}

#pragma dont_inline on
EVNODE *fn_1_19878(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair){
    EVNODE *nn;
    EVNODE *nn2;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_9D3);
        fn_800F6464();
    }
    nn = fn_1_1383C(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_9B9);
        fn_800F6464();
    }
    nn2 = nn;
    fn_1_1B3E8(m, &nn2->pair, pair);
    nn2->right = NULL;
    nn2->left = NULL;
    nn2->parent = (u32)parent | (nn2->parent & 1);
    if (left != 0) {
        parent->left = nn2;
    } else {
        parent->right = nn2;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        EVNODE **rp = &m->root;

        fn_1_12EBC((SPRNODE *)nn2, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        EVNODE **bp = &m->begin;

        *bp = nn2;
    }
    return nn2;
}

FNNODE *fn_1_199B8(FNSET *s, FNNODE *parent, u8 left, u8 upd, M784FUNCTOR **key){
    FNNODE *nn;
    FNNODE *nn2;
    s32 maxn = -1;

    if ((u32)s->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_9D3);
        fn_800F6464();
    }
    nn = fn_1_1383C(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_9B9);
        fn_800F6464();
    }
    nn2 = nn;
    {
        M784FUNCTOR **dst = &nn2->key;

        if (dst != 0) {
            *dst = *key;
        }
    }
    nn2->right = NULL;
    nn2->left = NULL;
    nn2->parent = (u32)parent | (nn2->parent & 1);
    if (left != 0) {
        parent->left = nn2;
    } else {
        parent->right = nn2;
    }
    {
        u32 *sp = &s->size;

        (*sp)++;
    }
    {
        FNNODE **rp = &s->root;

        fn_1_12EBC((SPRNODE *)nn2, (SPRNODE *)*rp);
    }
    if (upd != 0) {
        FNNODE **bp = &s->begin;

        *bp = nn2;
    }
    return nn2;
}

typedef struct M731Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M731PTMF;
typedef struct M731Bound_s {
    /* 0x0 */ M731PTMF mfn;
    /* 0xC */ void *obj;
} M731BOUND;
typedef struct M731Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M731BOUND bound;
} M731FUNCTOR;
FNNODE *fn_1_19B04(FNSET *dst, FNNODE *src){
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M731FUNCTOR **volatile vb0;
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
    M731FUNCTOR **volatile v80;
    M731FUNCTOR **volatile v7c;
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
    M731FUNCTOR **volatile v50;
    M731FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M731FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M731FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M731FUNCTOR **volatile v10;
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
    vbc = fn_1_1383C(0x10);
    if (vbc == 0) {
        fprintf(&__files[2], lbl_1_data_9B9);
fn_800F6464();
    }
    vc0 = vbc;
    top = vc0;
    top->left = top->right = 0;
    if (src->left != 0) {
        s2a = src->left;
        v40 = &dst->root;
        va4 = v40;
        v9c = fn_1_1383C(0x10);
        if (v9c == 0) {
            fn_1_1C58C(lbl_1_data_9B9);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1B4F8(fn_1_18F04(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_19B04(dst, ls1->left);
                fn_1_1A27C(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_19B04(dst, ls1->right);
                fn_1_1A27C(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1B4C4(fn_1_18F0C(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1A220(c3a, fn_1_1A24C(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1B4F8(fn_1_18F04(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_19B04(dst, ls2->left);
                fn_1_1A27C(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_19B04(dst, ls2->right);
                fn_1_1A27C(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1B4C4(fn_1_18F0C(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1A220(c3b, fn_1_1A24C(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_18F0C(dst);
        if ((v80 = fn_1_1C584(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M731FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1A24C(s2a);
        v2c = v78 = p2a;
        fn_1_1A1F4(&v78->parent, v0b != 0);
        vac = p2a;
        top->left = vac;
        vb8 = &top->left->parent;
        *vb8 = (u32)top | (*vb8 & 1);
    }
    if (src->right != 0) {
        s2b = src->right;
        v28 = &dst->root;
        v74 = v28;
        v6c = fn_1_1383C(0x10);
        if (v6c == 0) {
            fn_1_1C58C(lbl_1_data_9B9);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1B4F8(fn_1_18F04(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_19B04(dst, ls3->left);
                fn_1_1A27C(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_19B04(dst, ls3->right);
                fn_1_1A27C(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1B4C4(fn_1_18F0C(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1A220(c3c, fn_1_1A24C(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1B4F8(fn_1_18F04(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_19B04(dst, ls4->left);
                fn_1_1A27C(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_19B04(dst, ls4->right);
                fn_1_1A27C(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1B4C4(fn_1_18F0C(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1A220(c3d, fn_1_1A24C(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_18F0C(dst);
        if ((v50 = fn_1_1C584(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M731FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1A24C(s2b);
        v14 = v48 = p2b;
        fn_1_1A1F4(&v48->parent, v0a != 0);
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

void fn_1_1A1F4(u32 *p, u8 red){
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

void fn_1_1A220(u32 *p, u8 red){
    if (red != 0) {
        p[2] |= 1;
    } else {
        p[2] &= ~1;
    }
}

u8 fn_1_1A24C(FNNODE *n){
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

#pragma dont_inline reset
void fn_1_1A27C(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline on
void fn_1_1A290(FNSET *s, FNNODE **it){
    FNNODE *node = *it;
    FNNODE **pb = &s->begin;
    FNNODE *volatile bg = *pb;

    if (*it == bg) {
        FNNODE **pbeg = &s->begin;

        if ((*it)->right != 0) {
            FNNODE *x = (*it)->right;
            FNNODE *y;

            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            u32 *pq;
            FNNODE *g;
            FNNODE *vg;

            pq = &(*it)->parent;
            vg = (FNNODE *)(*pq & ~1);
            g = vg;
            while (*it != g->left) {
                u32 *pp = &(*it)->parent;
                FNNODE *a = (FNNODE *)(*pp & ~1);
                FNNODE *b = a;

                *it = b;
                pq = &(*it)->parent;
                vg = (FNNODE *)(*pq & ~1);
                g = vg;
            }
            {
                u32 *pp = &(*it)->parent;
                FNNODE *e = (FNNODE *)(*pp & ~1);
                FNNODE *f = e;

                *it = f;
            }
        }
        {
            FNNODE **src = it;

            *pb = *src;
        }
    }
    {
        FNNODE **rp = &s->root;

        fn_1_1A3CC((FNNODE *)node, (FNNODE *)*rp);
    }
    fn_1_1393C(node);
    {
        u32 *sp = &s->size;

        (*sp)--;
    }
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
void fn_1_1A3CC(FNNODE *z, FNNODE *root){
    FNNODE *y = z;
    FNNODE *x;
    FNNODE *xp;
    FNNODE *w;
    u8 left;
    u8 black;

    if (z->left != 0 && z->right != 0) {
        y = z->right;
        while (y->left != 0) {
            y = y->left;
        }
    }
    if (y->left != 0) {
        x = y->left;
    } else {
        x = y->right;
    }
    xp = RB_PAR(y);
    if (x != 0) {
        RB_SETPAR(x, xp);
    }
    if (y == RB_PAR(y)->left) {
        RB_PAR(y)->left = x;
        left = 1;
    } else {
        RB_PAR(y)->right = x;
        left = 0;
    }
    black = !RB_RED(y);
    if (y != z) {
        RB_SETPAR(y, RB_PAR(z));
        if (z == RB_PAR(z)->left) {
            RB_PAR(z)->left = y;
        } else {
            RB_PAR(z)->right = y;
        }
        y->left = z->left;
        if (y->left != 0) {
            RB_SETPAR(y->left, y);
        } else {
            xp = y;
        }
        y->right = z->right;
        if (y->right != 0) {
            RB_SETPAR(y->right, y);
        } else {
            xp = y;
        }
        if (RB_RED(z)) {
            RB_SETRED(y);
        } else {
            RB_SETBLK(y);
        }
        if (root == z) {
            root = y;
        }
    } else if (x == 0 && z == root) {
        black = 0;
    }
    if (!black) {
        return;
    }
    while (x != root && (x == 0 || !RB_RED(x))) {
        if (left) {
            w = xp->right;
            if (RB_RED(w)) {
                RB_SETBLK(w);
                RB_SETRED(xp);
                RB_ROTL(xp, w)
                if (root == xp) {
                    root = w;
                }
                w = xp->right;
            }
            if ((w->left == 0 || !RB_RED(w->left)) && (w->right == 0 || !RB_RED(w->right))) {
                RB_SETRED(w);
                x = xp;
                xp = RB_PAR(xp);
                left = (x == xp->left);
            } else {
                if (w->right == 0 || !RB_RED(w->right)) {
                    FNNODE *wl = w->left;

                    RB_SETBLK(wl);
                    RB_SETRED(w);
                    RB_ROTR(w, wl)
                    if (root == w) {
                        root = wl;
                    }
                    w = xp->right;
                }
                if (RB_RED(xp)) {
                    RB_SETRED(w);
                } else {
                    RB_SETBLK(w);
                }
                RB_SETBLK(xp);
                if (w->right != 0) {
                    RB_SETBLK(w->right);
                }
                RB_ROTL(xp, w)
                if (root == xp) {
                    root = w;
                }
                x = root;
                break;
            }
        } else {
            w = xp->left;
            if (RB_RED(w)) {
                RB_SETBLK(w);
                RB_SETRED(xp);
                RB_ROTR(xp, w)
                if (root == xp) {
                    root = w;
                }
                w = xp->left;
            }
            if ((w->right == 0 || !RB_RED(w->right)) && (w->left == 0 || !RB_RED(w->left))) {
                RB_SETRED(w);
                x = xp;
                xp = RB_PAR(xp);
                left = (x == xp->left);
            } else {
                if (w->left == 0 || !RB_RED(w->left)) {
                    FNNODE *wr = w->right;

                    RB_SETBLK(wr);
                    RB_SETRED(w);
                    RB_ROTL(w, wr)
                    if (root == w) {
                        root = wr;
                    }
                    w = xp->left;
                }
                if (RB_RED(xp)) {
                    RB_SETRED(w);
                } else {
                    RB_SETBLK(w);
                }
                RB_SETBLK(xp);
                if (w->left != 0) {
                    RB_SETBLK(w->left);
                }
                RB_ROTR(xp, w)
                if (root == xp) {
                    root = w;
                }
                x = root;
                break;
            }
        }
    }
    if (x != 0) {
        RB_SETBLK(x);
    }
}
#undef RB_PAR
#undef RB_RED
#undef RB_SETPAR
#undef RB_SETRED
#undef RB_SETBLK
#undef RB_ROTL
#undef RB_ROTR

EVPAIR *fn_1_1B1AC(EVPAIR *out, s32 key, FNSET *set){
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1964C(dst, set);
    return self;
}

#pragma dont_inline off
SPRCACHE *fn_1_1B204(SPRCACHE *m, s16 del){
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_190B0(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

#pragma dont_inline reset
M784VIEW *fn_1_1B288(M784VIEW *thisP, s16 del){
    if (thisP != 0) {
        lbl_1_bss_19C = NULL;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
#define lbl_1_data_990 (*(u8 *)lbl_1_data_990)
void *fn_1_1B2E4(void **thisP, s16 del){
    if (thisP != 0) {
        *thisP = &lbl_1_data_990;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef lbl_1_data_990

#pragma dont_inline reset
f32 fn_1_1B33C(f64 x)
{
    return 0.016666666666666666 * x;
}

asm void fn_1_1B354()
{
    nofralloc
    blr
}

asm void fn_1_1B358()
{
    nofralloc
    blr
}

asm void fn_1_1B35C()
{
    nofralloc
    blr
}

asm void fn_1_1B360()
{
    nofralloc
    blr
}

asm void fn_1_1B364()
{
    nofralloc
    blr
}

#pragma dont_inline on
void fn_1_1B368(void *alloc, void *p, s32 n){
    fn_1_1393C(p);
}

#pragma dont_inline reset
asm void fn_1_1B390()
{
    nofralloc
    blr
}

#pragma dont_inline on
void fn_1_1B394(void *alloc, void *p, s32 n){
    fn_1_1393C(p);
}

void fn_1_1B3BC(void *alloc, void *elem){
    fn_1_17428(elem, -1);
}

void fn_1_1B3E8(void *alloc, void *dstv, void *srcv){
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1B43C(p, srcv);
    }
}

EVPAIR *fn_1_1B43C(EVPAIR *dst, EVPAIR *src){
    dst->key = src->key;
    fn_1_1B488(&dst->set, &src->set);
    return dst;
}

FNSET *fn_1_1B488(FNSET *dst, FNSET *src){
    fn_1_1964C(dst, src);
    return dst;
}

void fn_1_1B4C4(void *alloc, s32 *dst, s32 *src){
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

void *fn_1_1B4F8(void *alloc, u32 n, void *hint){
    void *p = fn_1_1383C(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_9B9);
        fn_800F6464();
    }
    return p;
}

M784VEC *fn_1_1B55C(M784VEC *v, s16 del){
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1B5E8(v);
        p2 = &v->data;
        if (*p2 != 0) {
            p3 = &v->data;
            d = *p3;
            fn_1_1393C(d);
        }
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

#pragma dont_inline off
void fn_1_1B5E8(M784VEC *vp){
#define v ((M784VEC *)vp)
    M784QENT *it;
    M784QENT *begin;
    M784QENT *dd;
    M784QENT **pd;

    pd = (M784QENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        --it;
        dd = M784_QEntDtor(it);
    }
    v->count = 0;
#undef v
}

#pragma dont_inline on
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
void fn_1_1B644(M784VEC *qv, M784QENT *first, M784QENT *last, u8 *a){
    M784PQ *q = (M784PQ *)qv;
    u32 n = last - first;
    M784QENT *buf;
    M784QENT *dst;
    s32 maxn = 0x0FFFFFFF;

    if ((u32)q->count > (u32)maxn) {
        fprintf(&__files[2], lbl_1_data_9A4);
        fn_800F6464();
    }
    if (n != 0) {
        buf = fn_1_1383C(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_9B9);
            fn_800F6464();
        }
        q->data = buf;
        q->cap = n;
        dst = q->data;
        for (; first != last; first++) {
            M784QENT *p = dst;

            if (p != 0) {
                QENT_COPY(p, first)
            }
            dst++;
            q->count++;
        }
    }
}
#undef QENT_COPY

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
void fn_1_1B7C4(M784VEC *v, M784QENT *pos, u32 n, M784QENT *val){
    M784QENT *end;
    M784QENT *old;
    M784QENT *nbuf;
    M784QENT *p;
    M784QENT *q;
    M784VEC tmp;
    s32 after;
    u32 cap;
    u32 newCount;
    u32 k;
    u32 maxn;

    if (n == 0) {
        return;
    }
    maxn = 0x0FFFFFFF;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_9EE);
        fn_800F6464();
    }
    if (v->count + n <= (u32)v->unk0) {
        end = (M784QENT *)v->data + v->count;
        after = end - pos;
        if (n > (u32)after) {
            p = end;
            k = n;
            while (k > (u32)after) {
                QENT_COPY(p, val)
                p++;
                k--;
                v->count++;
            }
            for (q = pos; q < end; q++) {
                QENT_COPY(p, q)
                p++;
                v->count++;
            }
            for (p = pos, k = after; k != 0; k--) {
                QENT_COPY(p, val)
                p++;
            }
        } else {
            p = end;
            for (q = end - n; q < end; q++) {
                QENT_COPY(p, q)
                p++;
                v->count++;
            }
            if (end - (after - n) <= val && val < end) {
                val += n;
            }
            p = end;
            q = pos + (after - n);
            while (q > pos) {
                --q;
                --p;
                QENT_COPY(p, q)
            }
            for (p = pos, k = n; k != 0; k--) {
                QENT_COPY(p, val)
                p++;
            }
        }
    } else {
        old = v->data;
        newCount = v->count + n;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        cap = (v->unk0 != 0) ? (u32)v->unk0 : 1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        nbuf = fn_1_1383C(cap << 4);
        if (nbuf == 0) {
            fprintf(&__files[2], lbl_1_data_9B9);
            fn_800F6464();
        }
        tmp.data = nbuf;
        tmp.unk0 = cap;
        p = nbuf;
        for (q = old; q < pos; q++) {
            QENT_COPY(p, q)
            p++;
            tmp.count++;
        }
        for (k = n; k != 0; k--) {
            QENT_COPY(p, val)
            p++;
            tmp.count++;
        }
        for (q = pos; q < old + v->count; q++) {
            QENT_COPY(p, q)
            p++;
            tmp.count++;
        }
        {
            s32 t0 = tmp.unk0;
            void *t1 = tmp.data;
            s32 t2 = tmp.count;

            tmp.unk0 = v->unk0;
            tmp.data = v->data;
            tmp.count = v->count;
            v->unk0 = t0;
            v->data = t1;
            v->count = t2;
        }
        fn_1_1B5E8(&tmp);
        if (tmp.data != 0) {
            fn_1_1393C(tmp.data);
        }
    }
}
#undef QENT_COPY

void fn_1_1BEC8(M784VEC *qv){
#define Q ((M784PQ *)qv)
    u8 c;
    M784QENT *last;
    u8 *pc;
    M784QENT **pd;
    M784QENT *first;
    M784QENT **pd2;
    M784QENT **pd3;
    M784QENT *e;

    c = Q->cmp;
    pc = &c;
    pd = &Q->data;
    last = *pd + Q->count;
    pd2 = &Q->data;
    first = *pd2;
    fn_1_1C1EC(first, last, pc);
    pd3 = &Q->data;
    e = *pd3 + --Q->count;
#undef Q
}

void fn_1_1BF4C(M784VEC *qv, M784QENT *ent){
#define Q ((M784PQ *)qv)
    M784QENT **pd;
    M784QENT *end;
    u8 c;
    u8 *cmp;
    M784QENT **pd2;
    M784QENT *last;
    M784QENT **pd3;
    M784QENT *first;

    pd = &Q->data;
    end = *pd + Q->count;
    fn_1_1B7C4(qv, end, 1, ent);
    c = Q->cmp;
    cmp = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_1C0C4(first, last, cmp);
#undef Q
}

M784VEC *fn_1_1BFE0(M784VEC *v, u8 *cmp, M784VEC *src){
    M784VEC *self = v;
    M784VEC *self2 = self;
    M784VEC *src2 = src;
    u8 c1;
    u8 *pc1;
    u8 c2;
    u8 *pc2;
    M784QENT *last;
    M784QENT *first;
    M784QENT *mfirst;
    M784QENT *mlast;
    M784QENT **pd;

    self2->unk0 = 0;
    self2->count = 0;
    self2->data = 0;
    pc1 = &c1;
    pd = (M784QENT **)&src->data;
    last = *pd + src->count;
    pd = (M784QENT **)&src->data;
    first = *pd;
    fn_1_1B644(self2, first, last, pc1);
    ((M784PQ *)v)->cmp = *cmp;
    c2 = ((M784PQ *)v)->cmp;
    pc2 = &c2;
    pd = (M784QENT **)&v->data;
    mlast = *pd + v->count;
    pd = (M784QENT **)&v->data;
    mfirst = *pd;
    fn_1_1C310(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
void fn_1_1C0C4(M784QENT *first, M784QENT *last, u8 *cmp){
    s32 n = last - first;
    s32 parent;
    M784QENT *pp;
    M784QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt(pp, cp)) {
            M784QENT tmp;

            QENT_TMP(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent = (parent - 1) / 2;
                pp = first + parent;
            } while (QEntGt(pp, &tmp));
            QENT_COPY(cp, &tmp)
        }
    }
}
#undef QENT_COPY
#undef QENT_TMP

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
void fn_1_1C1EC(M784QENT *first, M784QENT *last, u8 *cmp){
    s32 n = last - first;
    u8 c;
    M784QENT t2;
    M784QENT t1;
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
            fn_1_1C498(first, n, 0, &t2);
        }
    }
}
#undef QENT_COPY
#undef QENT_TMP

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;
void fn_1_1C310(M784QENT *first, M784QENT *last, u8 *cmp){
    s32 n = last - first;
    s32 parent;
    M784QENT *pp;
    M784QENT *cr;
    M784QENT *cl;
    s32 child;
    s32 ci;
    M784QENT *cp;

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
                M784QENT tmp;
                u8 c;
                u8 *pc;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                c = *cmp;
                pc = &c;
                fn_1_1C498(first, n, child, &tmp);
            }
            if (parent == 0) {
                break;
            }
            parent--;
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
#undef QENT_COPY
#undef QENT_TMP

#pragma dont_inline on
#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
void fn_1_1C498(M784QENT *first, s32 len, s32 hole, M784QENT *val){
    M784QENT *dst = first + hole;
    s32 child = (hole + 1) * 2;
    M784QENT *cp;

    while (child <= len) {
        cp = first + child;
        if (child == len || QEntGt(cp, cp - 1)) {
            child--;
            cp--;
        }
        if (QEntGt(val, cp)) {
            QENT_COPY(dst, cp)
            dst = cp;
            child = (child + 1) * 2;
        } else {
            break;
        }
    }
    QENT_COPY(dst, val)
}
#undef QENT_COPY

#pragma dont_inline reset
void *fn_1_1C584(void *a, void *b)
{
    return b;
}

#pragma dont_inline on
void fn_1_1C58C(char *msg){
    fprintf(&__files[2], msg);
    fn_800F6464();
}

typedef struct M731Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M731REG;
typedef struct M731Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M731OBJ;
void *fn_1_1C5C8(void *obj, s32 type){
#define o ((M731OBJ *)obj)
    LNODE *self;
    M731REG *reg;
    M731REG *reg2;

    self = (LNODE *)o;
    fn_1_1EC68(self);
    o->vtbl = lbl_1_data_A10;
    o->type = type;
    reg = lbl_1_bss_44;
    reg2 = reg;
    fn_1_1CA4C(reg2, o);
    return obj;
#undef o
}

#pragma dont_inline off
void *fn_1_1C64C(M784VEC *v, s16 del){
    if (v != 0) {
        fn_1_1EC74(v, 0);
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

#pragma dont_inline on
void *fn_1_1C6A4(void *obj, s16 del){
    if (obj != 0) {
        ((M731OBJ *)obj)->vtbl = (void **)lbl_1_data_A10;
        if (obj != 0) {
            fn_1_1EC74((LNODE *)((LNODE *)obj), 0);
        }
        if (del > 0) {
            fn_1_1393C(obj);
        }
    }
    return obj;
}

void *fn_1_1C710(void *obj){
#define reg ((M731REG *)obj)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M731REG *self;
    REGMAP *m2;
    REGMAP *m3;

    lbl_1_bss_44 = reg;
    self = reg;
    fn_1_1DF04((SPRCACHE *)&self->types, (u8 *)&c1[0], (u8 *)&c1[1]);
    m2 = &reg->pre;
    fn_1_1E504((SPRCACHE *)m2, (u8 *)&c2[0], (u8 *)&c2[1]);
    m3 = &reg->post;
    fn_1_1E504((SPRCACHE *)m3, (u8 *)&c3[0], (u8 *)&c3[1]);
    return obj;
#undef reg
}

#pragma dont_inline off
SPRCACHE *fn_1_1C79C(SPRCACHE *m, s16 del){
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1DF44(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

#pragma dont_inline on
void *fn_1_1C820(void *obj, s16 del){
    M784REG *thisP = obj;

    if (thisP != 0) {
        REGNODE *it = thisP->types.begin;
        REGNODE *end = (REGNODE *)&thisP->types.root;

        while (it != end) {
            LNODE *head = (LNODE *)it->pair.val;
            LNODE *h2;

            while (!(head->next == head && head->next == head->prev)) {
                M784OBJ *o = (M784OBJ *)head->prev;

                if (o != 0) {
                    ((void *(*)(M784OBJ *, s32))o->vtbl[2])(o, 1);
                }
            }
            h2 = (LNODE *)it->pair.val;
            if (h2 != 0) {
                fn_1_1EC74((LNODE *)h2, 0);
                fn_1_1393C(h2);
            }
            fn_1_18684(&it);
        }
        if (&thisP->post != 0) {
            if (&thisP->post != 0) {
                REGNODE **volatile p = &thisP->post.root;

                if (*p != 0) {
                    REGNODE **volatile q = &thisP->post.root;

                    fn_1_1DF44(&thisP->post, *q);
                }
            }
        }
        if (&thisP->pre != 0) {
            if (&thisP->pre != 0) {
                REGNODE **volatile p = &thisP->pre.root;

                if (*p != 0) {
                    REGNODE **volatile q = &thisP->pre.root;

                    fn_1_1DF44(&thisP->pre, *q);
                }
            }
        }
        if (thisP != 0) {
            if (thisP != 0) {
                REGNODE **volatile p = &thisP->types.root;

                if (*p != 0) {
                    REGNODE **volatile q = &thisP->types.root;

                    fn_1_1D944(&thisP->types, *q);
                }
            }
        }
        if (thisP != 0) {
            lbl_1_bss_44 = NULL;
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_1CA4C(M784REG *reg, M784OBJ *obj){
    s32 key = obj->type;
    REGNODE *found;
    REGNODE *it;
    REGNODE *end;

    fn_1_1D4C0(&found, &reg->types, &key);
    it = found;
    end = (REGNODE *)&reg->types.root;
    if (it == end) {
        LNODE *head = fn_1_1383C(8);
        REGPAIR pair;
        REGINS ins;

        if (head != 0) {
            LNODE *h2 = head;

            fn_1_1EC68((LNODE *)h2);
            head = h2;
        }
        pair.key = obj->type;
        pair.val = head;
        fn_1_1DDB0(&ins, &reg->types, &pair);
        it = ins.it;
    }
    fn_1_1ED2C((LNODE *)obj, (LNODE *)it->pair.val);
}

void fn_1_1CB34(void *obj){
    ((void (*)(void *))((M784OBJ *)obj)->vtbl[3])(obj);
}

void fn_1_1CCD4(void){
    M784REG *tmp = lbl_1_bss_44;
    M784REG *tmp2 = tmp;
    M784REG *reg = tmp2;
    M784BOUND b;
    REGNODE *it;
    REGNODE *end;

    b.mfn = *(M784PTMF *)&lbl_1_data_A20;
    b.obj = reg;
    it = reg->types.begin;
    end = (REGNODE *)&reg->types.root;
    while (it != end) {
        register void *o = b.obj;
        register REGPAIR *pp = &it->pair;
        register M784PTMF *mp = &b.mfn;

        asm {
            mr r3, o
            mr r4, pp
            mr r12, mp
            bl fn_1_11228
            nop
        }
        fn_1_18684(&it);
    }
}

void fn_1_1CE84(s32 key, void (*fn)(void)){
    M784REG *tmp = lbl_1_bss_44;
    M784REG *tmp2 = tmp;
    M784REG *reg = tmp2;
    REGNODE *found;
    REGNODE *it;
    REGNODE *end;

    if (fn == 0) {
        fn_1_1D6F4(&reg->pre, &key);
    } else {
        fn_1_1D838(&found, &reg->pre, &key);
        it = found;
        end = (REGNODE *)&reg->pre.root;
        if (it == end) {
            REGPAIR pair;
            REGINS ins;

            pair.key = key;
            pair.val = fn;
            fn_1_1E3B0(&ins, &reg->pre, &pair);
        } else {
            fn_1_1D5CC(&reg->pre, &key)->val = fn;
        }
    }
}

void fn_1_1CF8C(s32 key, void (*fn)(void)){
    M784REG *tmp = lbl_1_bss_44;
    M784REG *tmp2 = tmp;
    M784REG *reg = tmp2;
    REGNODE *found;
    REGNODE *it;
    REGNODE *end;

    if (fn == 0) {
        fn_1_1D6F4(&reg->pre, &key);
    } else {
        fn_1_1D838(&found, &reg->pre, &key);
        it = found;
        end = (REGNODE *)&reg->pre.root;
        if (it == end) {
            REGPAIR pair;
            REGINS ins;

            pair.key = key;
            pair.val = fn;
            fn_1_1E3B0(&ins, &reg->pre, &pair);
        } else {
            fn_1_1D5CC(&reg->pre, &key)->val = fn;
        }
    }
}

LNODE *fn_1_1D094(s32 key){
    M784REG *reg;
    REGPAIR *pp;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e0;
    REGNODE *volatile it;
    REGNODE *found;
    REGNODE *volatile end;

    tmp = lbl_1_bss_44;
    tmp2 = tmp;
    reg = tmp2;
    fn_1_1D4C0(&found, reg, &key);
    it = found;
    e0 = (REGNODE *)&reg->types.root;
    e2 = e0;
    end = e2;
    if (it == end) {
        return NULL;
    }
    pp = &it->pair;
    return (LNODE *)pp->val;
}

s32 fn_1_1D120(s32 key){
    REGNODE *volatile end;
    REGNODE *found;
    REGNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    LNODE *volatile hd;
    M784REG *tmp = lbl_1_bss_44;
    M784REG *tmp2 = tmp;
    M784REG *tmp3 = tmp2;
    M784REG *reg = tmp3;
    M784REG *r23;
    REGNODE *e1;
    REGNODE *e2;
    REGPAIR *pp;
    LNODE *head;
    LNODE *p;
    LNODE *p1;
    LNODE *p2;
    s32 n;

    keyc = key;
    fn_1_1D4C0(&found, &reg->types, &keyc);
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
    if (head == 0) {
        return 0;
    }
    n = 0;
    p1 = head->next;
    p2 = p1;
    p = p2;
    hd = head;
    while (p != hd) {
        n++;
        t1 = p->next;
        t2 = t1;
        p = t2;
    }
    return n;
}

void fn_1_1D214(s32 key, M784INTVEC *out){
    M784REG *tmp = lbl_1_bss_44;
    M784REG *tmp2 = tmp;
    M784REG *reg = tmp2;
    REGNODE *found;
    REGNODE *end;
    LNODE *head;
    LNODE *it;

    out->count = 0;
    fn_1_1D4C0(&found, &reg->types, &key);
    end = (REGNODE *)&reg->types.root;
    if (found == end) {
        head = NULL;
    } else {
        head = (LNODE *)found->pair.val;
    }
    if (head != 0) {
        it = head->next;
        while (it != head) {
            fn_1_1597C(out, out->data + out->count, 1, (s32 *)&it);
            it = it->next;
        }
    }
}

#pragma dont_inline off
SPRCACHE *fn_1_1D344(SPRCACHE *m, s16 del){
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1DF44(m, *q);
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1D3C0(SPRCACHE *m, s16 del){
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1D944(m, *q);
            }
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

SPRCACHE *fn_1_1D444(SPRCACHE *m, s16 del){
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1D944(m, *q);
        }
        if (del > 0) {
            fn_1_1393C(m);
        }
    }
    return m;
}

SPRNODE *fn_1_1D4C0(SPRNODE **out, SPRCACHE *m, s32 *key){
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

SPRPAIR *fn_1_1D5CC(SPRCACHE *m, s32 *key){
    SPRNODE *pred = NULL;
    SPRNODE *parent = (SPRNODE *)SprRoot(m);
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;
    SPRPAIR pair;

    while (cur != 0) {
        parent = cur;
        if (SprLess(&m->cmp, *key, cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || SprLess(&m->cmp, pred->pair.key, *key) != 0) {
        pair.val = NULL;
        pair.key = *key;
        return &fn_1_1E6AC(m, parent, left, upd, &pair)->pair;
    }
    return &pred->pair;
}

u8 fn_1_1D6F4(REGMAP *m, s32 *key){
    REGNODE **cr = RegRoot(m);
    REGNODE *cur = *cr;
    REGNODE *best = (REGNODE *)RegRoot(m);
    REGNODE *res;
    REGNODE *it;

    while (cur != 0) {
        if (RegLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (REGNODE *)&m->root || RegLess(&m->cmp, *key, best->pair.key) != 0) {
        res = (REGNODE *)&m->root;
    } else {
        res = best;
    }
    if (res == (REGNODE *)&m->root) {
        return 0;
    }
    it = res;
    fn_1_1E814(m, &it);
    return 1;
}

SPRNODE *fn_1_1D838(SPRNODE **out, SPRCACHE *m, s32 *key){
    SPRNODE **cr = SprRoot(m);
    SPRNODE *cur = *cr;
    SPRNODE *best = (SPRNODE *)SprRoot(m);

    while (cur != 0) {
        if (SprLess(&m->cmp, cur->pair.key, *key) != 0) {
            cur = cur->right;
        } else {
            best = cur;
            cur = cur->left;
        }
    }
    if (best == (SPRNODE *)&m->root || SprLess(&m->cmp, *key, best->pair.key) != 0) {
        *out = (SPRNODE *)&m->root;
    } else {
        *out = best;
    }
    return *out;
}

#pragma dont_inline on
void fn_1_1D944(SPRCACHE *m, SPRNODE *volatile n){
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D944(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D944(m, (c)->right);      }      fn_1_1EB2C(fn_1_1DDAC(m), &(c)->pair);      fn_1_1EB04(fn_1_1DDA4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D944(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D944(m, (c)->right);      }      fn_1_1EB2C(fn_1_1DDAC(m), &(c)->pair);      fn_1_1EB04(fn_1_1DDA4((SPRCACHE *)m), (c), 1);      }      fn_1_1DDAC(m);      fn_1_1DDA4((SPRCACHE *)m);      fn_1_1393C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D944(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D944(m, (c)->right);      }      fn_1_1EB2C(fn_1_1DDAC(m), &(c)->pair);      fn_1_1EB04(fn_1_1DDA4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D944(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D944(m, (c)->right);      }      fn_1_1EB2C(fn_1_1DDAC(m), &(c)->pair);      fn_1_1EB04(fn_1_1DDA4((SPRCACHE *)m), (c), 1);      }      fn_1_1DDAC(m);      fn_1_1DDA4((SPRCACHE *)m);      fn_1_1393C(b);      }      fn_1_1EAF8(m);      fn_1_1EAF4(&m->root);      fn_1_1393C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D944(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D944(m, (c)->right);      }      fn_1_1EB2C(fn_1_1DDAC(m), &(c)->pair);      fn_1_1EB04(fn_1_1DDA4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D944(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D944(m, (c)->right);      }      fn_1_1EB2C(fn_1_1DDAC(m), &(c)->pair);      fn_1_1EB04(fn_1_1DDA4((SPRCACHE *)m), (c), 1);      }      fn_1_1DDAC(m);      fn_1_1DDA4((SPRCACHE *)m);      fn_1_1393C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1D944(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D944(m, (c)->right);      }      fn_1_1EB2C(fn_1_1DDAC(m), &(c)->pair);      fn_1_1EB04(fn_1_1DDA4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1D944(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1D944(m, (c)->right);      }      fn_1_1EB2C(fn_1_1DDAC(m), &(c)->pair);      fn_1_1EB04(fn_1_1DDA4((SPRCACHE *)m), (c), 1);      }      fn_1_1DDAC(m);      fn_1_1DDA4((SPRCACHE *)m);      fn_1_1393C(b);      }      fn_1_1EAF8(m);      fn_1_1EAF4(&m->root);      fn_1_1393C(a);
    }
    (void)n;
    fn_1_1393C(n);
}

#pragma dont_inline reset
void *fn_1_1DDA4(void *p)
{
    return (u8 *)p + 4;
}

asm void * fn_1_1DDAC()
{
    nofralloc
    blr
}

#pragma dont_inline off
EVINS *fn_1_1DDB0(EVINS *out, EVMAP *m, EVPAIR *pair){
    EVNODE *pred = NULL;
    EVNODE *parent = (EVNODE *)EvRoot(m);
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        EVNODE *nn = fn_1_1E544(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_A2E;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_A2F;
    return out;
}

#pragma dont_inline on
void fn_1_1DF04(SPRCACHE *m, u8 *cmp, u8 *cmp2){
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}

void fn_1_1DF44(SPRCACHE *m, SPRNODE *volatile n){
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DF44(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DF44(m, (c)->right);      }      fn_1_1EB58(fn_1_1E3AC(m), &(c)->pair);      fn_1_1EB30(fn_1_1E3A4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DF44(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DF44(m, (c)->right);      }      fn_1_1EB58(fn_1_1E3AC(m), &(c)->pair);      fn_1_1EB30(fn_1_1E3A4((SPRCACHE *)m), (c), 1);      }      fn_1_1E3AC(m);      fn_1_1E3A4((SPRCACHE *)m);      fn_1_1393C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DF44(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DF44(m, (c)->right);      }      fn_1_1EB58(fn_1_1E3AC(m), &(c)->pair);      fn_1_1EB30(fn_1_1E3A4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DF44(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DF44(m, (c)->right);      }      fn_1_1EB58(fn_1_1E3AC(m), &(c)->pair);      fn_1_1EB30(fn_1_1E3A4((SPRCACHE *)m), (c), 1);      }      fn_1_1E3AC(m);      fn_1_1E3A4((SPRCACHE *)m);      fn_1_1393C(b);      }      fn_1_1EB00(m);      fn_1_1EAFC(&m->root);      fn_1_1393C(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DF44(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DF44(m, (c)->right);      }      fn_1_1EB58(fn_1_1E3AC(m), &(c)->pair);      fn_1_1EB30(fn_1_1E3A4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DF44(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DF44(m, (c)->right);      }      fn_1_1EB58(fn_1_1E3AC(m), &(c)->pair);      fn_1_1EB30(fn_1_1E3A4((SPRCACHE *)m), (c), 1);      }      fn_1_1E3AC(m);      fn_1_1E3A4((SPRCACHE *)m);      fn_1_1393C(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1DF44(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DF44(m, (c)->right);      }      fn_1_1EB58(fn_1_1E3AC(m), &(c)->pair);      fn_1_1EB30(fn_1_1E3A4((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1DF44(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1DF44(m, (c)->right);      }      fn_1_1EB58(fn_1_1E3AC(m), &(c)->pair);      fn_1_1EB30(fn_1_1E3A4((SPRCACHE *)m), (c), 1);      }      fn_1_1E3AC(m);      fn_1_1E3A4((SPRCACHE *)m);      fn_1_1393C(b);      }      fn_1_1EB00(m);      fn_1_1EAFC(&m->root);      fn_1_1393C(a);
    }
    (void)n;
    fn_1_1393C(n);
}

#pragma dont_inline reset
void *fn_1_1E3A4(void *p)
{
    return (u8 *)p + 4;
}

asm void * fn_1_1E3AC()
{
    nofralloc
    blr
}

#pragma dont_inline off
EVINS *fn_1_1E3B0(EVINS *out, EVMAP *m, EVPAIR *pair){
    EVNODE *pred = NULL;
    EVNODE *parent = (EVNODE *)EvRoot(m);
    EVNODE **cr = EvRoot(m);
    EVNODE *cur = *cr;
    u8 left = 1;
    u8 upd = 1;

    while (cur != 0) {
        parent = cur;
        if (EvLessR(&m->cmp, &pair->key, &cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || EvLessR(&m->cmp, &pred->pair.key, &pair->key) != 0) {
        EVNODE *nn = fn_1_1E6AC(m, parent, left, upd, pair);

        out->it = nn;
        out->ok = lbl_1_data_A2C;
        return out;
    }
    out->it = pred;
    out->ok = lbl_1_data_A2D;
    return out;
}

#pragma dont_inline on
void fn_1_1E504(SPRCACHE *m, u8 *cmp, u8 *cmp2){
    m->size = 0;
    m->root = NULL;
    m->cmp = *cmp;
    {
        SPRNODE *r = (SPRNODE *)&m->root;
        SPRNODE **bp = &m->begin;

        *bp = r;
    }
}

SPRNODE *fn_1_1E544(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair){
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_A67);
        fn_800F6464();
    }
    n = fn_1_1383C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_A4D);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

            d2->key = pair->key;
            d2->val = pair->val;
        }
    }
    n3->right = NULL;
    n3->left = NULL;
    n3->parent = (u32)parent | (n3->parent & 1);
    if (left != 0) {
        parent->left = n3;
    } else {
        parent->right = n3;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        SPRNODE **volatile rp = &m->root;

        fn_1_12EBC(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

SPRNODE *fn_1_1E6AC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair){
    SPRNODE *n;
    SPRNODE *n2;
    SPRNODE *n3;
    s32 maxn = -1;

    if ((u32)m->size > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_A67);
        fn_800F6464();
    }
    n = fn_1_1383C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_A4D);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        SPRPAIR *volatile dst = &n3->pair;

        if (dst != 0) {
            SPRPAIR *d2 = dst;

            d2->key = pair->key;
            d2->val = pair->val;
        }
    }
    n3->right = NULL;
    n3->left = NULL;
    n3->parent = (u32)parent | (n3->parent & 1);
    if (left != 0) {
        parent->left = n3;
    } else {
        parent->right = n3;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        SPRNODE **volatile rp = &m->root;

        fn_1_12EBC(n3, *rp);
    }
    if (upd != 0) {
        SPRNODE **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

void fn_1_1E814(FNSET *s, FNNODE **it){
    FNNODE *node = *it;
    FNNODE **pb = &s->begin;
    FNNODE *volatile bg = *pb;

    if (*it == bg) {
        FNNODE **pbeg = &s->begin;

        if ((*it)->right != 0) {
            FNNODE *x = (*it)->right;
            FNNODE *y;

            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            u32 *pq;
            FNNODE *g;
            FNNODE *vg;

            pq = &(*it)->parent;
            vg = (FNNODE *)(*pq & ~1);
            g = vg;
            while (*it != g->left) {
                u32 *pp = &(*it)->parent;
                FNNODE *a = (FNNODE *)(*pp & ~1);
                FNNODE *b = a;

                *it = b;
                pq = &(*it)->parent;
                vg = (FNNODE *)(*pq & ~1);
                g = vg;
            }
            {
                u32 *pp = &(*it)->parent;
                FNNODE *e = (FNNODE *)(*pp & ~1);
                FNNODE *f = e;

                *it = f;
            }
        }
        {
            FNNODE **src = it;

            *pb = *src;
        }
    }
    {
        FNNODE **rp = &s->root;

        fn_1_1A3CC((FNNODE *)node, (FNNODE *)*rp);
    }
    fn_1_1393C(node);
    {
        u32 *sp = &s->size;

        (*sp)--;
    }
}

#pragma dont_inline reset
M784VIEW *fn_1_1E950(M784VIEW *thisP, s16 del){
    if (thisP != 0) {
        lbl_1_bss_44 = NULL;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

static u8 LEmpty(LNODE *l)
{
    return l->next == l && l->next == l->prev;
}
void fn_1_1E9AC(LNODE *list, void (*fn)(void *obj)){
    if (!LEmpty(list)) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_1EC68(t);
        fn_1_1ED5C(list, &tmp);
        while (!LEmpty(&tmp)) {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_1ECD8(n);
            fn_1_1ED2C(n, list);
            fn(n);
        }
        fn_1_1EC74((LNODE *)&tmp, 0);
    }
}

#pragma dont_inline off
void *fn_1_1EA9C(M784VEC *v, s16 del){
    if (v != 0) {
        fn_1_1EC74(v, 0);
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

#pragma dont_inline reset
asm void fn_1_1EAF4()
{
    nofralloc
    blr
}

asm void fn_1_1EAF8()
{
    nofralloc
    blr
}

asm void fn_1_1EAFC()
{
    nofralloc
    blr
}

asm void fn_1_1EB00()
{
    nofralloc
    blr
}

#pragma dont_inline on
void fn_1_1EB04(void *alloc, void *p, s32 n){
    fn_1_1393C(p);
}

#pragma dont_inline reset
asm void fn_1_1EB2C()
{
    nofralloc
    blr
}

#pragma dont_inline on
void fn_1_1EB30(void *alloc, void *p, s32 n){
    fn_1_1393C(p);
}

#pragma dont_inline reset
asm void fn_1_1EB58()
{
    nofralloc
    blr
}

void *fn_1_1EB5C(M784HOOK *thisP){

    fn_1_1EC10((M784MODELREC *)thisP, fn_1_1EC24);
    thisP->vtbl = lbl_1_data_A88;
    fn_1_20FA0((M784MODELREC *)thisP, thisP);
    return thisP;
}

void *fn_1_1EBB0(M784HOOK *thisP, s16 del){

    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_A88;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_20A18((M784MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_1EC24(HU3D_MODEL *model, Mtx *volatile mtx){
    ((void (*)(M784HOOK *, Mtx *))((M784HOOK *)*(void **)((u8 *)model + 0x120))->vtbl[3])(*(M784HOOK **)((u8 *)model + 0x120), mtx);
}

void fn_1_1EC68(u32 *p)
{
    p[0] = (u32)p;
    p[1] = (u32)p;
}

void *fn_1_1EC74(LNODE *n, s16 del){
    if (n != 0) {
        n->next->prev = n->prev;
        n->prev->next = n->next;
        if (del > 0) {
            fn_1_1393C(n);
        }
    }
    return n;
}

void fn_1_1ECD8(LNODE *n){
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

void fn_1_1ECFC(LNODE *n, LNODE *pos){
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

void fn_1_1ED2C(LNODE *n, LNODE *pos){
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

void fn_1_1ED5C(LNODE *thisP, LNODE *other){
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

void fn_1_1EDE4(LNODE *thisP, LSNCMP cmp){
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_1EE9C(cmp, (LSN *)thisP->next);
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

LSN *fn_1_1EE9C(LSNCMP cmp, LSN *volatile head){
    LSN *a;
    LSN *second;

    if (head == 0) {
        return NULL;
    }
    if (head->next == 0) {
        return head;
    }
    a = head;
    second = fn_1_1F544(a);
    a = fn_1_1EE9C(cmp, a);
    second = fn_1_1EE9C(cmp, second);
    return fn_1_1F598(cmp, a, second);
}

#pragma dont_inline on
LSN *fn_1_1F544(LSN *a){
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

LSN *fn_1_1F598(LSNCMP cmp, LSN *a, LSN *b){
    LSN *head;
    LSN **tail = &head;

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
    return head;
}

#pragma dont_inline reset
#define lbl_1_bss_1AC (*(LNODE *)lbl_1_bss_1AC)
/* Posts request `bit` to every list object. */
void fn_1_1F644(s32 bit)
{
    LSTOBJ *it;
    LSTOBJ *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = lbl_1_bss_1AC.next;
    tmp2 = tmp;
    it = (LSTOBJ *)tmp2;
    end = (LSTOBJ *)&lbl_1_bss_1AC;
    lbl_1_bss_1B4 = bit;
    while (it != end) {
        LSTOBJ *next;

        it->type |= 1 << bit;
        it->vtbl->request(it, bit);
        next = (LSTOBJ *)it->node.next;
        it = next;
    }
}

/* True when no list object still has the current request bit set. */
u8 fn_1_1F6DC(void)
{
    LSTOBJ *it;
    LSTOBJ *end;
    s32 bit;
    LNODE *tmp;
    LNODE *tmp2;
    LSTOBJ *next;

    tmp = lbl_1_bss_1AC.next;
    tmp2 = tmp;
    it = (LSTOBJ *)tmp2;
    end = (LSTOBJ *)&lbl_1_bss_1AC;
    while (it != end) {
        bit = lbl_1_bss_1B4;
        if ((it->type & (1 << bit)) != 0) {
            return 0;
        }
        next = (LSTOBJ *)it->node.next;
        it = next;
    }
    return 1;
}

void fn_1_1F768(void)
{
    LSTOBJ *it;
    LSTOBJ *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = lbl_1_bss_1AC.next;
    tmp2 = tmp;
    it = (LSTOBJ *)tmp2;
    end = (LSTOBJ *)&lbl_1_bss_1AC;
    while (it != end) {
        LSTOBJ *next;

        it->vtbl->update(it);
        next = (LSTOBJ *)it->node.next;
        it = next;
    }
}

#pragma dont_inline off
/* Deletes every list object (virtual dtor). */
void fn_1_1F7D8(void)
{
    while (!ListEmpty(&lbl_1_bss_1AC)) {
        LNODE *tmp = lbl_1_bss_1AC.prev;
        LNODE *tmp2 = tmp;
        LSTOBJ *o = (LSTOBJ *)tmp2;

        if (o != 0) {
            o = o->vtbl->dtor(o, 1);
        }
    }
}
#pragma dont_inline reset
#undef lbl_1_bss_1AC

s32 fn_1_1F8A0(void)
{
    return lbl_1_bss_1B4;
}

extern void *lbl_1_bss_1A0;
#pragma dont_inline on
void fn_1_1F8B0(void)
{
    LNODE *l = (LNODE *)&lbl_1_bss_1AC;
    LNODE *l2;

    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_1F908, &lbl_1_bss_1A0);
}
#pragma dont_inline reset

#pragma dont_inline off
void *fn_1_1F908(M784VEC *v, s16 del){
    if (v != 0) {
        fn_1_1EC74(v, 0);
        if (del > 0) {
            fn_1_1393C(v);
        }
    }
    return v;
}

#pragma dont_inline reset
GAMESHELL *fn_1_1F960(GAMESHELL *thisP){
    s32 i;

    lbl_1_bss_48 = thisP;
    thisP->vtbl = &lbl_1_data_A98;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

/* m784DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
 * class) runs the game on its own OS thread, and an om object (GameShell_ObjFunc) watches for
 * exit. */

#define GAME_FLAG_BATTLE_MG 0x10010
static GAMESHELL *ShellGet_1F9E4(void)
{
    return lbl_1_bss_48;
}
GAMESHELL *fn_1_1F9E4(GAMESHELL *thisP, s16 del){
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_A98;
        if (MgDataTbl[GwSystem.mgNo].type != MG_TYPE_BATTLE) {
            GAMESHELL *a = lbl_1_bss_48;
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
            lbl_1_bss_48 = NULL;
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}
#undef GAME_FLAG_BATTLE_MG

#pragma dont_inline on
void fn_1_1FAEC(GAMESHELL *shell, s16 objMax, s32 prio){
    OMOBJMAN *objMan = omInitObjMan(objMax, prio);

    omGameSysInit(objMan);
    shell->vtbl->setup(shell, objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}

#pragma dont_inline reset
void fn_1_1FB70(GAMESHELL *shell){
    OMOBJMAN *objMan = MgActorObjectSetup();

    shell->vtbl->setup(shell, objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, GameShell_ObjFunc);
}

void fn_1_1FBD8(void)
{
    lbl_1_bss_1C5 = 1;
}

static GAMESHELL *ShellGet_1FBEC(void)
{
    return lbl_1_bss_48;
}
void fn_1_1FBEC(OMOBJ *obj){
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        fn_1_202A8();
        if (lbl_1_bss_1C5 == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = fn_1_1FCFC;
    } else {
        GAMESHELL *shell = ShellGet_1FBEC();

        fn_1_1FC90(shell);
    }
}

void fn_1_1FC90(GAMESHELL *shell){
    s32 done;

    ((shell)->vtbl->update((shell)));
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
}

static GAMESHELL *ShellGet_1FCFC(void)
{
    return lbl_1_bss_48;
}
void fn_1_1FCFC(OMOBJ *obj){
    GAMESHELL *shell = ShellGet_1FCFC();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        fn_1_1FC90(shell);
        return;
    }
    shell->vtbl->onExit(shell);
    del = shell;
    if (del != 0) {
        del = del->vtbl->dtor(del, 1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_1C4 == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}

static GAMESHELL *ShellGet_1FDF8(void)
{
    return lbl_1_bss_48;
}
void fn_1_1FDF8(s32 player){
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = lbl_1_bss_48;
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

static GAMESHELL *ShellGet_1FE6C(void)
{
    return lbl_1_bss_48;
}
s32 fn_1_1FE6C(s32 player){
    GAMESHELL *shell = ShellGet_1FE6C();
    s32 *winner = shell->winner;
    s32 i;

    for (i = 0; i < 8; i++) {
        if (player == winner[i]) {
            return 1;
        }
    }
    return 0;
}

static GAMESHELL *ShellGet_1FEE0(void)
{
    return lbl_1_bss_48;
}
void fn_1_1FEE0(void){
    GAMESHELL *a = lbl_1_bss_48;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

static GAMESHELL *ShellGet_1FF40(void)
{
    return lbl_1_bss_48;
}
void fn_1_1FF40(void){
    GAMESHELL *a = lbl_1_bss_48;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

static GAMESHELL *ShellGet_1FFA0(void)
{
    return lbl_1_bss_48;
}
u8 fn_1_1FFA0(void){
    GAMESHELL *tmp = ShellGet_1FFA0();
    GAMESHELL *shell = tmp;
    u8 done = 0;

    if (!GMesStatGet(-1)) {
        u8 idle = shell->mode == 0;

        if (idle) {
            done = 1;
        }
    }
    return done;
}

static GAMESHELL *ShellGet_2001C(void)
{
    return lbl_1_bss_48;
}
void fn_1_2001C(void){
    GAMESHELL *shell = ShellGet_2001C();
    s32 *winner = shell->winner;
    s32 chr[8];
    s32 n, i, j, k, m;

    shell->mode = lbl_1_bss_1BC;
    for (n = 0; n < 8; n++) {
        if (winner[n] < 0) {
            break;
        }
        winner[n] = winner[n] | (GwPlayerConf[winner[n]].grp << 16);
    }
    if (n == 0) {
        GMesCreate(2, 2);
        return;
    }
    for (i = 1; i < n; i++) {
        for (j = i; j >= 1; j--) {
            s32 tmp;

            if (winner[j - 1] > winner[j]) {
                tmp = winner[j - 1];
                winner[j - 1] = winner[j];
                winner[j] = tmp;
            } else {
                break;
            }
        }
    }
    for (k = 0; k < n; k++) {
        winner[k] = winner[k] & 0xFFFF;
    }
    for (m = 0; m < 8; m++) {
        if (winner[m] < 0) {
            chr[m] = -1;
        } else {
            chr[m] = GwPlayerConf[winner[m]].charNo;
        }
    }
    GMesCreate(4, 3, chr[0], chr[1], chr[2], chr[3], chr[4], chr[5], chr[6], chr[7]);
}

/* m784DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
 * class) runs the game on its own OS thread, and an om object (GameShell_ObjFunc) watches for
 * exit. */

#define GAME_FLAG_BATTLE_MG 0x10010
static GAMESHELL *ShellGet_201FC(void)
{
    return lbl_1_bss_48;
}
struct M731Game_s;
typedef struct M731GameVt_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 unk4;
    /* 0x8 */ struct M731Game_s *(*dtor)(struct M731Game_s *, s16);
    /* 0xC */ void (*init)(struct M731Game_s *, OMOBJMAN *);
    /* 0x10 */ void (*update)(struct M731Game_s *);
    /* 0x14 */ void (*fini)(struct M731Game_s *);
} M731GAMEVT;
typedef struct M731Game_s {
    /* 0x00 */ M731GAMEVT *vt;
    /* 0x04 */ s32 winner[8];
    /* 0x24 */ s32 exitHis; /* history offset passed to omOvlReturnEx */
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mesTimer; /* frames left on the winners message */
} M731GAME;
void fn_1_201FC(s32 record){
    if (!_CheckFlag(0x10010)) {
        M731GAME *a = lbl_1_bss_48;
        M731GAME *b = a;
        M731GAME *game = b;

        game->mesId = GMesCreate(14, record);
        HuAudJinglePlay(0x67);
    }
}
#undef GAME_FLAG_BATTLE_MG

void fn_1_2027C(void){
    WipeCreate(1, 5, 60);
}

void fn_1_202A8(void){
    WipeCreate(2, 0, 60);
}

void fn_1_202D4(void){
    lbl_1_bss_1C4 = 1;
    omSysExitReq = 1;
}

asm void fn_1_202F8()
{
    nofralloc
    blr
}

void fn_1_202FC(void *thread){
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

extern s32 fn_1_24E90(void *thread, s32 arg);
void fn_1_2035C(void *thread){
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        fn_1_24E90(thread, 0);
    }
}

M784VIEW *fn_1_203BC(M784VIEW *thisP, s16 del){
    if (thisP != 0) {
        lbl_1_bss_48 = NULL;
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_20418(void){
    lbl_1_bss_1B8 = fn_1_2208(2);
    lbl_1_bss_1BC = (s32)fn_1_2208(3.5);
    lbl_1_bss_1C0 = (s32)fn_1_2208(3.5);
}

asm void fn_1_20498()
{
    nofralloc
    blr
}

void fn_1_2049C(M784MODELREC *thisP){
    if (lbl_1_bss_1C8 != 0) {
        fn_1_20A60(thisP, 0x4000);
    }
    if (lbl_1_bss_1C9 != 0) {
        fn_1_20A60(thisP, 0x40000040);
        fn_1_20A60(thisP, 0x40000001);
    }
}

M784MODELREC *fn_1_20518(M784MODELREC *thisP, void *data){
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_20A60(thisP);
    return thisP;
}

M784MODELREC *fn_1_205B4(M784MODELREC *thisP, s32 dataNum){

    thisP->model = -1;
    fn_1_205F8(thisP, dataNum);
    return thisP;
}

void fn_1_28484(M784MODELREC *thisP)
{
    if (lbl_1_bss_1C8 != 0) {
        fn_1_20A60(thisP, 0x4000);
    }
    if (lbl_1_bss_1C9 != 0) {
        fn_1_20A60(thisP, 0x40000040);
        fn_1_20A60(thisP, 0x40000001);
    }
}
void fn_1_205F8(M784MODELREC *thisP, s32 dataNum){
    fn_1_20A18(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_28484(thisP);
}

M784MODELREC *fn_1_20698(M784MODELREC *thisP, void *data){
    s16 id = Hu3DHookFuncCreate(data);

    thisP->model = id;
    fn_1_28484(thisP);
    return thisP;
}

s32 fn_1_20734(s32 n){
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

#pragma dont_inline off
/* Maps a character slot (0..4) to its CharModel flag bit. */
static s32 CharFlag_207A0(s32 n)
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

static void ModelFlags_207A0(M784MODELREC *thisP)
{
    if (lbl_1_bss_1C8 != 0) {
        fn_1_20A60(thisP, 0x4000);
    }
    if (lbl_1_bss_1C9 != 0) {
        fn_1_20A60(thisP, 0x40000040);
        fn_1_20A60(thisP, 0x40000001);
    }
}

M784MODELREC *fn_1_207A0(M784MODELREC *thisP, s32 charNo, s32 kind)
{
    s16 id = CharModelCreate(charNo, CharFlag_207A0(kind));

    thisP->model = id;
    ModelFlags_207A0(thisP);
    return thisP;
}
#pragma dont_inline reset

M784MODELREC *fn_1_208B4(M784MODELREC *thisP, M784MODELREC *volatile src){
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_28484(thisP);
    return thisP;
}

void fn_1_24778(M784MODELREC *thisP)
{
    if (lbl_1_bss_1C8 != 0) {
        fn_1_20A60(thisP, 0x4000);
    }
    if (lbl_1_bss_1C9 != 0) {
        fn_1_20A60(thisP, 0x40000040);
        fn_1_20A60(thisP, 0x40000001);
    }
}
M784MODELREC *fn_1_20964(M784MODELREC *thisP, M784MODELREC *src){
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_24778(thisP);
    return thisP;
}

void fn_1_20A18(M784MODELREC *thisP, s16 id){

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    thisP->model = id;
}

void fn_1_20A60(M784MODELREC *thisP, s32 attr){

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_20A98(M784MODELREC *thisP, s32 attr){

    Hu3DModelAttrSet(thisP->model, attr);
}

u32 fn_1_20AD0(M784MODELREC *thisP){
    return Hu3DModelAttrGet((s16)thisP->model);
}

void fn_1_20B04(M784MODELREC *thisP, f32 *src){
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

void fn_1_20B80(M784MODELREC *thisP, Vec *v){

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_20BC8(M784MODELREC *thisP, Vec *v){
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_20C10(M784MODELREC *thisP, Vec *v){

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_20C58(M784MODELREC *thisP, Vec *v){
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

void fn_1_20CA0(M784MODELREC *thisP, f32 y){
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

f32 fn_1_20CF0(M784MODELREC *thisP){
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

void fn_1_20D2C(M784MODELREC *thisP, Vec *v){

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

void fn_1_20D74(M784MODELREC *thisP, f32 s){
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

void fn_1_20DBC(M784MODELREC *thisP, f32 lvl){
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_20DF4(M784MODELREC *thisP, s16 layer){

    Hu3DModelLayerSet(thisP->model, layer);
}

void fn_1_20E2C(M784MODELREC *thisP, u16 bit){

    Hu3DModelCameraSet(thisP->model, bit);
}

u8 fn_1_20E64(M784MODELREC *thisP, u16 bit){
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

void fn_1_20EB0(M784MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color){
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

void fn_1_20F18(M784MODELREC *thisP, u8 dynamicF){
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

void fn_1_20F5C(M784MODELREC *thisP, Vec *v){
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

void fn_1_20FA0(M784MODELREC *thisP, void *p){

    Hu3DData[thisP->model].hookData = p;
}

Mtx *fn_1_20FC0(M784MODELREC *thisP){
    return &Hu3DData[thisP->model].mtx;
}

void fn_1_20FE0(M784MODELREC *thisP, Mtx src){
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

void fn_1_21048(M784MODELREC *thisP, char *objName, Mtx mtx){
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

M784NODE *fn_1_2108C(M784MODELREC *thisP, const char *name){
    M784NODE *obj = (M784NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

void fn_1_210D8(M784MODELREC *thisP, M784VEC *out){
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_1597C(out, at, 1, (void **)obj);
        }
    }
}

void fn_1_21184(M784MODELREC *thisP, M784VEC *out, char *name){
    M784VEC tmp;
    M784VEC *a = &tmp;
    M784VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_15884(b, 1, (s32 *)&name);
    fn_1_2133C(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        fn_1_1393C(d);
    }
}

M784INTVEC *fn_1_2121C(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            if (thisP != 0) {
                s32 *const *p = &thisP->data;

                if (*p != 0) {
                    s32 **q = &thisP->data;
                    s32 *d = *q;

                    fn_1_1393C(d);
                }
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

M784INTVEC *fn_1_212B0(M784INTVEC *thisP, s16 del){
    if (thisP != 0) {
        if (thisP != 0) {
            s32 *const *p = &thisP->data;

            if (*p != 0) {
                s32 **q = &thisP->data;
                s32 *d = *q;

                fn_1_1393C(d);
            }
        }
        if (del > 0) {
            fn_1_1393C(thisP);
        }
    }
    return thisP;
}

void fn_1_2133C(M784MODELREC *thisP, M784VEC *out, M784VEC *names){
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum; i++, obj++) {
            HSF_OBJECT *o2 = obj;
            void **pd = (void **)&out->data;
            void **at = (void **)((u8 *)*pd + out->count * 4);

            fn_1_1597C(out, at, 1, (void **)o2);
        }
    }
    if ((u32)out->count != 0 && (u32)names->count != 0) {
        u32 i;
        u32 volatile cnt;

        /* the original passes every iterator through stack temps */
        for (i = 0; (cnt = names->count, i < cnt); i++) {
            char **volatile b1;
            char **volatile b2;
            char **volatile e1;
            char **volatile e2;
            void **pe = (void **)&out->data;
            char **volatile pn;
            void **pnd = (void **)&names->data;
            char **volatile er;
            char **it;
            void **pb = (void **)&out->data;

            b1 = *pb;
            b2 = b1;
            it = b2;

            while ((e1 = (char **)((u8 *)*pe + out->count * 4), e2 = e1, it != e2)) {
                pn = (char **)((u8 *)*pnd + i * 4);
                if (strcmp(*pn, *it) == 0) {
                    er = (char **)fn_1_220C4(out, (void **)it);
                    it = er - 1;
                }
                it++;
            }
        }
    }
}

void fn_1_214B8(u8 *obj){
    M784MODELREC *thisP = (M784MODELREC *)obj;

    Hu3DModelShadowSet(thisP->model);
}

void fn_1_214E8(M784MODELREC *thisP, char *objName){
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

void fn_1_2154C(M784MODELREC *thisP, char *objName){
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

void fn_1_215B0(u8 *obj){
    M784MODELREC *thisP = (M784MODELREC *)obj;

    Hu3DModelShadowReset(thisP->model);
}

void fn_1_215E0(u8 *obj){
    M784MODELREC *thisP = (M784MODELREC *)obj;
    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_21610(M784MODELREC *thisP, s32 attr){

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_21648(u8 *obj){
    M784MODELREC *m = (M784MODELREC *)obj;
    Hu3DModelShadowMapReset(m->model);
}

void fn_1_21678(M784MODELREC *thisP, char *objName){
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

void fn_1_216DC(M784MODELREC *thisP, char *objName){
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

void fn_1_2173C(M784MODELREC *thisP, char *objName){
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

void fn_1_2179C(M784MODELREC *thisP, char *objName){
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

void fn_1_21830(M784MODELREC *thisP, char *objName){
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

Vec *fn_1_218C4(M784MODELREC *thisP, char *objName, Vec *out){

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

void fn_1_21914(M784MODELREC *thisP, f32 lvl){
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_2194C(M784MODELREC *thisP, f32 lvl){
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_21984(M784MODELREC *thisP, f32 lvl){
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

void fn_1_219BC(M784MODELREC *thisP, f32 start, f32 end){
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

f32 fn_1_21A34(M784MODELREC *thisP){
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

u32 fn_1_21AB8(M784MODELREC *thisP){
    return Hu3DModelAttrGet((s16)thisP->model);
}

u32 fn_1_21AEC(M784MODELREC *thisP){
    return Hu3DModelAttrGet((s16)thisP->model);
}

u32 fn_1_21B20(M784MODELREC *thisP){
    return Hu3DModelAttrGet((s16)thisP->model);
}

u32 fn_1_21B54(M784MODELREC *thisP){
    return Hu3DModelAttrGet((s16)thisP->model);
}

u32 fn_1_21B88(M784MODELREC *thisP){
    return Hu3DModelAttrGet((s16)thisP->model);
}

void fn_1_21BBC(M784MODELREC *thisP, f32 speed, u8 inFrames){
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

void fn_1_21CC4(M784MODELREC *thisP, f32 speed, u8 inFrames){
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

u8 fn_1_21D64(M784MODELREC *thisP){
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

s32 fn_1_21DCC(M784MODELREC *thisP){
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

u8 fn_1_21EF4(M784MODELREC *thisP){
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

void fn_1_21F38(u8 *obj){
    M784MODELREC *m = (M784MODELREC *)obj;
    Hu3DMotionCalc(m->model);
}

void fn_1_21F68(u8 *obj){
    M784MODELREC *thisP = (M784MODELREC *)obj;
    Hu3DMotionOverlayReset(thisP->model);
}

void fn_1_21F98(M784MODELREC *thisP, char *objName, u32 attr){
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

void fn_1_21FD8(M784MODELREC *thisP, char *objName, s16 hookModel){
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

void fn_1_22018(s16 *model)
{
    Hu3DModelHookReset(*model);
}

void fn_1_22048(M784MODELREC *thisP, char *objName, s16 dst){
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

void fn_1_2209C(void)
{
    lbl_1_bss_1C8 = 1;
}

void fn_1_220B0(void)
{
    lbl_1_bss_1C9 = 1;
}

#pragma dont_inline off
void **fn_1_220C4(M784VEC *v, void **it){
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
void fn_1_22154(M784MT *r, u32 seed){
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

void fn_1_221C8(M784MT *r, u32 *key, u32 len){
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
u32 fn_1_2238C(M784MT *r){
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_B88[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_B88[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_B88[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

u32 fn_1_22518(M784MT *r){
    return fn_1_2238C(r) >> 1;
}

f32 fn_1_226B0(M784MT *r){
    return fn_1_2238C(r) * 2.3283064e-10f;
}

f32 fn_1_22874(M784MT *r){
    return fn_1_2238C(r) * 2.3283064e-10f;
}

f32 fn_1_22A38(M784MT *r){
    return (0.5f + fn_1_2238C(r)) * 2.3283064e-10f;
}

f64 fn_1_22C0C(M784MT *r){
    u32 a = fn_1_2238C(r) >> 5;
    u32 b = fn_1_2238C(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

f32 fn_1_22F84(M784MT *r){
    u32 v = fn_1_2238C(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline reset
void fn_1_23154(s32 *p, s32 v)
{
    *p = v;
}

#pragma dont_inline on
#define CHROBJ ((M784CHROBJ *)p)
s32 fn_1_2315C(void *p){
    s32 pad;

    if ((u8)fn_1_231FC(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
#undef CHROBJ

#pragma dont_inline reset
s16 fn_1_231C4(s32 *p)
{
    return GwPlayerConf[*p].charNo;
}

s16 fn_1_231E0(s32 *p)
{
    return GwPlayerConf[*p].grp;
}

#pragma dont_inline on
#define CHROBJ ((M784CHROBJ *)p)
s32 fn_1_231FC(void *p){
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
#undef CHROBJ

#pragma dont_inline reset
s16 fn_1_23228(s32 *p)
{
    return GwPlayerConf[*p].dif;
}

#pragma dont_inline on
void fn_1_23244(s32 *self, s32 type, s32 time){
    s32 player;

    if (lbl_1_data_B00 != 0) {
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
                break;
            }
        }
    }
}

s32 fn_1_23314(void){
    M784S16VEC v;
    M784S16VEC *pv;
    M784S16VEC *pv2;
    s32 i;
    s32 j;
    s32 n;
    s32 cnt;
    s32 ok;
    u16 *old;
    u16 *old2;
    u16 *at;
    s16 pad;
    s32 t;

    if ((s32)GwCommon.vibrateF == 0) {
        return 0;
    }
    pv = &v;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_23F48(pv2, 4, &lbl_1_data_15FA);
    v.count = 0;
    for (i = 0; i < 4; i++) {
        if (GwPlayerConf[i].iscom == 0) {
            at = v.data + v.count;
            fn_1_40E0(&v, at, 1, (u16 *)&GwPlayerConf[i].padNo);
        }
    }
    t = v.count;
    n = t;
    if (n <= 0) {
        ok = 1;
        if (v.data != 0) {
            old = v.data;
            fn_1_1393C(old);
        }
        return ok;
    }
    cnt = 0;
    for (j = 0; j < n; j++) {
        s16 *pp = (s16 *)(v.data + j);
        s16 *pp2 = pp;

        pad = *pp2;
        if ((s16)HuPadStatGet(pad) == 0) {
            if ((HuPadRumbleGet() & lbl_1_rodata_FF8[(s16)pad]) != 0) {
                cnt++;
            }
        }
    }
    ok = (n - cnt) == 0;
    if (v.data != 0) {
        old2 = v.data;
        fn_1_1393C(old2);
    }
    return ok;
}

#pragma dont_inline off
#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_234CC(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_234CC(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_234CC(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
u16 fn_1_234CC(void *p){
    s32 pad;
    s32 c;
    s32 tmp;
    s32 ret;
    u16 v;

    c = GwPlayerConf[((M784CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M784CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtn[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_2357C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_2357C(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_2357C(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
u16 fn_1_2357C(void *p){
    s32 pad;
    s32 c;
    s32 tmp;
    s32 ret;
    u16 v;

    c = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnDown[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_2362C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_2362C(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_2362C(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
u16 fn_1_2362C(void *p){
    s32 pad;
    s32 c;
    s32 tmp;
    s32 ret;
    u16 v;

    c = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadBtnRep[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_236DC(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_236DC(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_236DC(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
f32 fn_1_236DC(void *p){
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M784CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M784CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_237A4(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_237A4(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_237A4(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
f32 fn_1_237A4(void *p){
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M784CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M784CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_2386C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_2386C(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_2386C(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
f32 fn_1_2386C(void *p){
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M784CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M784CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_23934(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_23934(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_23934(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
f32 fn_1_23934(void *p){
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M784CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M784CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_239FC(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_239FC(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_239FC(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
f32 fn_1_239FC(void *p){
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M784CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M784CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_23AC4(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_23AC4(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_23AC4(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
f32 fn_1_23AC4(void *p){
    s32 pad;
    s32 tmp;
    s32 c;
    s32 ret;
    f32 v;

    c = GwPlayerConf[((M784CHROBJ *)p)->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[((M784CHROBJ *)p)->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0.0f;
    } else {
        v = HuPadStkXf[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_23B8C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_23B8C(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_23B8C(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
u8 fn_1_23B8C(void *p){
    s32 pad;
    s32 c;
    s32 tmp;
    s32 ret;
    u8 v;

    c = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)c) {
        tmp = -1;
    } else {
        tmp = GwPlayerConf[CHROBJ->slot].padNo;
    }
    ret = tmp;
    pad = ret;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStk[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_23C38(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_23C38(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_23C38(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
u8 fn_1_23C38(void *p){
    s32 flag;
    s32 ret;
    s32 rv;
    s32 pad;
    u8 v;

    flag = GwPlayerConf[CHROBJ->slot].iscom != 0;
    if ((u8)flag) {
        ret = -1;
    } else {
        ret = GwPlayerConf[CHROBJ->slot].padNo;
    }
    rv = ret;
    pad = rv;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkRep[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_23CE4(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_23CE4(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_23CE4(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
u8 fn_1_23CE4(void *p){
    s32 com = GwPlayerConf[CHROBJ->slot].iscom != 0;
    s32 ret;
    s32 mid;
    s32 pad;
    u8 v;

    if ((u8)com) {
        ret = -1;
    } else {
        ret = GwPlayerConf[CHROBJ->slot].padNo;
    }
    mid = ret;
    pad = mid;

    if (pad < 0) {
        v = 0;
    } else {
        v = HuPadDStkDown[pad];
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_23D90(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_23D90(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_23D90(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
u16 fn_1_23D90(void *p){
    s32 pad = M784_ChrPad_23D90(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadStkDirGet(pad);
    }

    return v;
}
#undef CHROBJ

#define CHROBJ ((M784CHROBJ *)p)
static s32 M784_ChrIsCom_23E3C(void *p)
{
    return GwPlayerConf[CHROBJ->slot].iscom != 0;
}
static s32 M784_ChrPad_23E3C(void *p)
{
    s32 pad;

    if ((u8)M784_ChrIsCom_23E3C(p)) {
        pad = -1;
    } else {
        pad = GwPlayerConf[CHROBJ->slot].padNo;
    }
    return pad;
}
u16 fn_1_23E3C(void *p){
    s32 pad = M784_ChrPad_23E3C(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadStkDirGet(pad);
    }

    return v;
}
#undef CHROBJ

#pragma dont_inline on
f32 fn_1_23EE8(M784CHROBJ *o){
    s32 ch = GwPlayerConf[o->slot].charNo;

    return CharModelHeightGet(ch);
}

#pragma dont_inline reset
void fn_1_23F38(u8 v)
{
    lbl_1_data_B00 = v;
}

#pragma dont_inline on
void fn_1_23F48(M784S16VEC *v, u32 n, u16 *valp){
    u16 *p;
    u16 **pd;
    M784S16VEC *vv;
    M784S16VEC *v2;
    u32 k;
    u16 *it;
    u16 **pd2;
    u32 a;
    u32 b;
    u32 c;

    if (n != 0) {
        a = 0x7FFFFFFF;
        b = a;
        c = b;
        if (n > c) {
            fprintf(&__files[2], lbl_1_data_B04);
            fn_800F6464();
        }
        pd = &v->data;
        vv = v;
        p = fn_1_1383C(n * 2);
        if (p == 0) {
            fprintf(&__files[2], lbl_1_data_B19);
            fn_800F6464();
        }
        *pd = p;
        v2 = v;
        v->count = n;
        v2->unk0 = n;
        k = n;
        pd2 = &v->data;
        it = *pd2;
        while (k != 0) {
            *it = *valp;
            it++;
            k--;
        }
    }
}

void fn_1_24044(u32 seed){
    fn_1_22154(&lbl_1_bss_108, seed);
}

s32 fn_1_24074(void){
    return fn_1_22518(&lbl_1_bss_108);
}

s32 fn_1_2409C(s32 n){
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_22518(&lbl_1_bss_108) % n;
    }
    return r;
}

s32 fn_1_240F8(void){
    return fn_1_22518(&lbl_1_bss_1D0);
}

f32 fn_1_24120(f32 scale){
    return scale * fn_1_22C0C(&lbl_1_bss_108);
}

f32 fn_1_24158(f32 a, f32 b){
    return a + (b - a) * fn_1_226B0(&lbl_1_bss_108);
}

void fn_1_241A8(void){
    fn_1_22154(&lbl_1_bss_108, 5489);
}

#pragma dont_inline reset
