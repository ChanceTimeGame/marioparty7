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
typedef struct SprNode_s_781 SPRNODE_781;
typedef struct SprPair_s_781 {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} SPRPAIR_781;
struct SprNode_s_781 {
    /* 0x00 */ SPRNODE_781 *left;
    /* 0x04 */ SPRNODE_781 *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ SPRPAIR_781 pair;
};
typedef struct SprCache_s_781 {
    /* 0x00 */ s32 size;
    /* 0x04 */ SPRNODE_781 *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ SPRNODE_781 *begin;
} SPRCACHE_781;
typedef struct M708RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR_708;
typedef struct M708RegNode_s {
    /* 0x0 */ struct M708RegNode_s *left;
    /* 0x4 */ struct M708RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR_708 pair;
} REGNODE_708;
typedef struct M708RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE_708 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE_708 *begin;
} REGMAP_708;
typedef struct M783Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M783VEC;
typedef struct M783Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M783VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M783VEC b; /* f32[] sphere radii */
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
} M783SOLVE;
typedef struct M783Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M783VPORT;
typedef struct M781IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M781INTVEC;
typedef struct M783IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M783INTVEC;
typedef struct M783EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M783EVMSG;
typedef struct M783QEnt_s {
    /* 0x0 */ M783EVMSG msg;
    /* 0xC */ f32 time;
} M783QENT;
typedef struct M783PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M783QENT *data;
    /* 0xC */ u8 cmp;
} M783PQ;
typedef struct M725Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M725VEC;
typedef struct M725EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M725VEC queue; /* heap of M725QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M725EVHUB;
extern f32 lbl_1_rodata_9F8;
typedef struct M708RegIns_s {
    REGNODE_708 *it;
    u8 ok;
} REGINS_725;
typedef struct M781Delegate_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} M781DELEGATE;
typedef struct M781Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M781DELEGATE mfn;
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
typedef struct M781EvPair2_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET_781 set;
} EVPAIR_781;
typedef struct M781EvNode_s {
    /* 0x0 */ struct M781EvNode_s *left;
    /* 0x4 */ struct M781EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR_781 pair;
} EVNODE_781;
typedef struct M781EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE_781 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE_781 *begin;
} EVMAP_781;
typedef struct FunctorVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ void *dtor;
    /* 0xC */ void (*call)(struct Functor_s *f, void *arg);
} FUNCTORVTBL;
typedef struct Functor_s {
    /* 0x0 */ FUNCTORVTBL *vtbl;
} FUNCTOR;
typedef struct FnNode_s {
    /* 0x0 */ struct FnNode_s *left;
    /* 0x4 */ struct FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ FUNCTOR *key;
} FNNODE_716;
typedef struct FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_716 *root;
    /* 0x8 */ FNNODE_716 *begin;
} FNSET_716;
typedef struct EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET_716 set;
} EVPAIR_716;
typedef struct EvNode_s {
    /* 0x0 */ struct EvNode_s *left;
    /* 0x4 */ struct EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR_716 pair;
} EVNODE_716;
typedef struct EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE_716 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE_716 *begin;
} EVMAP_716;
typedef struct TreeNode_s TREENODE;
typedef struct TreePair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} TREEPAIR;
struct TreeNode_s {
    /* 0x00 */ TREENODE *left;
    /* 0x04 */ TREENODE *right;
    /* 0x08 */ u32 parent;
    /* 0x0C */ TREEPAIR pair;
};
typedef struct Tree_s {
    /* 0x00 */ s32 size;
    /* 0x04 */ TREENODE *root;
    /* 0x08 */ u8 cmp;
    /* 0x0C */ TREENODE *begin;
} TREE;
typedef struct FnIns_s {
    FNNODE_716 *it;
    u8 ok;
} FNINS_725;
typedef struct EvIns_s {
    EVNODE_716 *it;
    u8 ok;
} EVINS_725;
typedef struct M781QMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M781QMSG;
typedef struct M781QEnt_s {
    /* 0x0 */ M781QMSG msg;
    /* 0xC */ f32 time;
} M781QENT;
typedef struct M781PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M781QENT *data;
    /* 0xC */ u8 cmp;
} M781PQ;
typedef struct M781EvHub_s {
    /* 0x00 */ EVMAP_781 map;
    /* 0x10 */ M781PQ queue; /* heap of M781QENT, data = top */
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} EVHUB;
typedef struct M781Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M781CALLER;
extern u8 lbl_1_data_948[0x38];
#define M725_EV_POST_STACK_A \
    M781CALLER f; \
    M781CALLER g; \
    M781CALLER ret; \
    s32 (*volatile fnt)(void *f, void *arg); \
    FNNODE_781 *volatile last0; \
    FNNODE_781 *volatile last; \
    FNNODE_781 *volatile i0; \
    FNNODE_781 *volatile i; \
    EVNODE_781 *volatile end; \
    EVNODE_781 *volatile tmp; \
    EVNODE_781 *volatile it; \
    FNSET_781 *volatile set2v; \
    FNNODE_781 *volatile l1; \
    FNSET_781 *volatile setA; \
    FNNODE_781 *volatile b1; \
    FNSET_781 *volatile setB; \
    M781FUNCTOR *volatile key; \
    void *volatile arg; \
    EVNODE_781 *volatile e1; \
    FNNODE_781 *volatile l2; \
    FNNODE_781 *volatile b2;
#define M725_EV_POST_STACK_B \
    EVNODE_781 *volatile e0; \
    EVPAIR_781 *volatile pp; \
    M781CALLER *volatile pf0; \
    FNNODE_781 *volatile l3; \
    FNNODE_781 *volatile *volatile pl0; \
    FNNODE_781 *volatile *volatile pl0b; \
    FNNODE_781 *volatile *volatile pi0; \
    FNNODE_781 *volatile *volatile pi0b; \
    FNNODE_781 *volatile *volatile pi0c; \
    M781FUNCTOR **volatile kp0;
#define M725_EV_POST_REGS \
    FNSET_781 *set; \
    M725_EV_POST_REGS2
#define M725_EV_POST_REGS2 \
    M781FUNCTOR **kp; \
    FNSET_781 *set2; \
    M781CALLER *pf; \
    M781CALLER *pf2; \
    FNNODE_781 *volatile *pl1; \
    FNNODE_781 *volatile *pl; \
    FNNODE_781 *volatile *plb; \
    FNNODE_781 *volatile *pl3; \
    FNNODE_781 **pbeg; \
    FNNODE_781 *volatile *pb1; \
    FNNODE_781 *volatile *pi; \
    FNNODE_781 *volatile *pib;
#define M725_EV_POST_FIRE(hubx, mp) \
        fn_1_18578((EVNODE_781 **)&tmp, (EVMAP_781 *) &(hubx)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE_781 *)&(hubx)->map.root; \
        e1 = e0; \
        end = e1; \
        if (it != end) { \
            pp = &it->pair; \
            set = &pp->set; \
            set2v = set; \
            set2 = set2v; \
            if (set2->size != 0) { \
                fnt = (s32 (*)(void *, void *))fn_1_17A50; \
                f.fn = fnt; \
                pf = &f; \
                f.arg = (mp); \
                pf0 = &f; \
                pf2 = &f; \
                g = *pf2; \
                setA = set; \
                l3 = (FNNODE_781 *)&setA->root; \
                l2 = l3; \
                l1 = l2; \
                pl1 = &l1; \
                last0 = l1; \
                pl0 = &last0; \
                pl = pl0; \
                pl0b = &last0; \
                plb = pl0b; \
                pl3 = &last0; \
                last = *pl3; \
                setB = set; \
                pbeg = &setB->begin; \
                b2 = *pbeg; \
                b1 = b2; \
                pb1 = &b1; \
                i0 = b1; \
                pi0 = &i0; \
                pi = pi0; \
                pi0b = &i0; \
                pib = pi0b; \
                pi0c = &i0; \
                i = *pi0c; \
                (void)pf; /* MATCH HACK */ \
                (void)pf; /* MATCH HACK */ \
                (void)pl1; /* MATCH HACK */ \
                (void)pl1; /* MATCH HACK */ \
                (void)pl; /* MATCH HACK */ \
                (void)pl; /* MATCH HACK */ \
                (void)plb; /* MATCH HACK */ \
                (void)plb; /* MATCH HACK */ \
                (void)pb1; /* MATCH HACK */ \
                (void)pb1; /* MATCH HACK */ \
                (void)pi; /* MATCH HACK */ \
                (void)pib; /* MATCH HACK */ \
                while (i != last) { \
                    kp0 = &i->key; \
                    kp = kp0; \
                    arg = g.arg; \
                    key = *kp; \
                    g.fn(key, arg); \
                    fn_1_18684((FNNODE_781 **)&i); \
                } \
                ret.fn = g.fn; \
                ret.arg = g.arg; \
                return; \
            } \
        }
typedef struct M708Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M708PTMF;
typedef struct M708Bound_s {
    /* 0x0 */ M708PTMF mfn;
    /* 0xC */ void *obj;
} M708BOUND;
typedef struct M708Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M708BOUND bound;
} M708FUNCTOR;
typedef struct M708FnNode_s {
    /* 0x0 */ struct M708FnNode_s *left;
    /* 0x4 */ struct M708FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M708FUNCTOR *key;
} FNNODE_708;
typedef struct M708FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE_708 *root;
    /* 0x8 */ FNNODE_708 *begin;
} FNSET_708;
typedef struct M708EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET_708 set;
} EVPAIR_708;
typedef struct M708EvNode_s {
    /* 0x0 */ struct M708EvNode_s *left;
    /* 0x4 */ struct M708EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR_708 pair;
} EVNODE_708;
typedef struct M708EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE_708 *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE_708 *begin;
} EVMAP_708;
#define QCONS751(a1, a2, a3, a4, d, p, s)     a1 = (p);     a2 = a1;     if (a2 != 0) {         d = a2;         d->msg = (s)->msg;         d->time = (s)->time;         a3 = d;         a4 = a3;         a2 = a4;     }
#define QENT_TMP_725(t, s) \
    (t).msg = (s)->msg; \
    (t).time = (s)->time;
typedef struct M725Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M725OBJ;
typedef struct M725RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;
typedef struct M782RPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} RPAIR;
typedef struct M782RNode_s {
    /* 0x0 */ struct M782RNode_s *left;
    /* 0x4 */ struct M782RNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ RPAIR pair;
} RNODE;
typedef struct M782RMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ RNODE *root; /* also end() */
    /* 0x8 */ u8 cmp;
    /* 0xC */ RNODE *begin;
} RMAP;
typedef struct M784Lsn_s_725 {
    /* 0x0 */ struct M784Lsn_s_725 *next;
    /* 0x4 */ struct M784Lsn_s_725 *prev;
} LSN_725;
typedef u8 (*LSNCMP_725)(LSN_725 *, LSN_725 *);
#pragma cplusplus on
struct M725VFunctor {
    virtual M725VFunctor *Dtor(s16 del);
    virtual void Call(void *arg);
};
#pragma cplusplus off
#pragma cplusplus on
struct M725V8Run {
    /* 0x00 */ s32 link[2];
    virtual M725V8Run *Dtor(s16 del);
    virtual void Run(void);
};
#pragma cplusplus off
#pragma cplusplus on
struct GameShellV {
    virtual GameShellV *Dtor(s16 del);
    virtual void Setup(OMOBJMAN *objMan);
    virtual void Update(void);
    virtual void OnExit(void);
};
#pragma cplusplus off
#define STD_DELETE fn_1_1393C
/* ===== The game's own objects ===== */

/* What every fish starts with; the four kinds differ in what follows the position. */
typedef struct M731Fish_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784S16VEC motions;
    /* 0x14 */ s32 motNo;
    /* 0x18 */ M784MODELREC model;
    /* 0x1A */ u8 right; /* swims to the right */
    /* 0x1B */ u8 idle;
    /* 0x1C */ Vec pos;
    /* 0x28 */ Vec vel;
    /* 0x34 */ Vec ofs;
    /* 0x40 */ Vec rot;
    /* 0x4C */ s32 wait;
    /* 0x50 */ s32 state;
    /* 0x54 */ s32 time;
    /* 0x58 */ s32 rest;
} M731FISH;

/* Comes down from above and drops three shots. */
typedef struct M731Dropper_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784S16VEC motions;
    /* 0x14 */ s32 motNo;
    /* 0x18 */ M784MODELREC model;
    /* 0x1A */ u8 fired;
    /* 0x1B */ u8 idle;
    /* 0x1C */ s32 state;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec vel;
    /* 0x38 */ Vec ofs;
    /* 0x44 */ Vec rot;
    /* 0x50 */ s32 unk50;
    /* 0x54 */ s32 time;
} M731DROPPER;

/* One of the audience. */
typedef struct M731Watcher_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ s32 motNo;
    /* 0x18 */ M784MODELREC model;
    /* 0x1C */ s32 unk1C;
    /* 0x20 */ Vec pos;
    /* 0x2C */ s32 time;
    /* 0x30 */ s32 wait;
    /* 0x34 */ s32 count;
} M731WATCHER;

/* The motions all of the audience use (lbl_1_bss_24). */
typedef struct M731WatcherMgr_s {
    /* 0x00 */ u8 base[0x10];
    /* 0x10 */ M784S16VEC motions;
} M731WATCHERMGR;

typedef struct M731Shot_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ u8 active;
    /* 0x15 */ u8 dead;
    /* 0x18 */ Vec pos;
    /* 0x24 */ Vec vel;
    /* 0x30 */ Vec rot;
    /* 0x3C */ s32 time;
    /* 0x40 */ f32 scale;
    /* 0x44 */ M784MODELREC model;
} M731SHOT;

/* The player who calls the fish. */
typedef struct M731Caller_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ s32 player;
    /* 0x0C */ M784DELEGATE state;
    /* 0x18 */ s32 motNo;
    /* 0x1C */ Vec pos;
    /* 0x28 */ M784MODELREC model;
    /* 0x2A */ M784MODELREC ring;
    /* 0x2C */ s32 wait;
    /* 0x30 */ s32 time;
    /* 0x34 */ u8 calls;
    /* 0x38 */ M784S16VEC motions;
} M731CALLER;

/* A player who has to keep out of the way of the fish. */
typedef struct M731Swimmer_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ M784DELEGATE state;
    /* 0x14 */ s32 player;
    /* 0x18 */ s32 charNo;
    /* 0x1C */ s32 no;
    /* 0x20 */ s32 padNo; /* -1 for a COM */
    /* 0x24 */ s32 motNo;
    /* 0x28 */ s32 dif;
    /* 0x2C */ s32 unk2C[3];
    /* 0x38 */ Vec rot;
    /* 0x44 */ Vec goalRot;
    /* 0x50 */ f32 stick;
    /* 0x54 */ s32 unk54;
    /* 0x58 */ M784MODELREC model;
    /* 0x5A */ u8 caught;
    /* 0x5C */ s32 plan;
    /* 0x60 */ s32 planTime;
    /* 0x64 */ Vec target;
    /* 0x70 */ s32 time;
    /* 0x74 */ Vec vel;
    /* 0x80 */ Vec pos;
    /* 0x8C */ Vec prevPos;
    /* 0x98 */ Vec prevVel;
    /* 0xA4 */ u8 unkA4;
    /* 0xA8 */ s32 vibrate;
    /* 0xAC */ M784S16VEC motions;
} M731SWIMMER;

typedef struct M731Bubble_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
    /* 0x18 */ M783RAMP size;
} M731BUBBLE;

typedef struct M731BubbleNode_s {
    /* 0x00 */ struct M731BubbleNode_s *prev;
    /* 0x04 */ struct M731BubbleNode_s *next;
    /* 0x08 */ M731BUBBLE bubble;
} M731BUBBLENODE;

typedef struct M731BubbleList_s {
    /* 0x0 */ u32 count;
    /* 0x4 */ M731BUBBLENODE *prev;
    /* 0x8 */ M731BUBBLENODE *next;
} M731BUBBLELIST;

typedef struct M731Bubbles_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 type;
    /* 0x10 */ s16 model;
    /* 0x14 */ void *vtbl14;
    /* 0x18 */ M731BUBBLELIST list;
} M731BUBBLES;

typedef struct M731Splash_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 type;
    /* 0x10 */ M784MODELREC model;
} M731SPLASH;

typedef struct M731Mic_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 type;
    /* 0x10 */ s32 padNo;
    /* 0x14 */ s16 context;
    /* 0x18 */ s32 word;
} M731MIC;

/* The sea: its floor and the surface line in front. */
typedef struct M731Sea_s {
    /* 0x0000 */ LNODE node;
    /* 0x0008 */ void *vtbl;
    /* 0x000C */ s32 phase;
    /* 0x0010 */ M784MODELREC model;
    /* 0x0012 */ s16 line;
    /* 0x0014 */ f32 wave[4096];
    /* 0x4014 */ f32 height[16][128];
    /* 0x6014 */ s32 phaseX[128];
    /* 0x6214 */ s32 phaseZ[16];
} M731SEA;

typedef struct M731Camera_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
    /* 0x10 */ u8 look[0x24];
    /* 0x34 */ M784DELEGATE state;
    /* 0x40 */ u8 motion[0x1C];
} M731CAMERA;

#define M731_LIST(sym) (*(LNODE *)&(sym))
extern const Vec lbl_1_rodata_168;
extern const Vec lbl_1_rodata_4C8;
extern const f32 lbl_1_rodata_520[];
extern const Vec lbl_1_rodata_55C;
extern const Vec lbl_1_rodata_568;
extern const Vec lbl_1_rodata_5B8[3];
extern const Vec lbl_1_rodata_690;
extern f32 lbl_1_bss_70;
extern s8 lbl_1_bss_74;
extern s8 lbl_1_bss_B8;
extern s8 lbl_1_bss_128;
extern s8 lbl_1_bss_129;
extern f32 lbl_1_bss_150;
extern s8 lbl_1_bss_154;
extern f32 lbl_1_bss_158;
extern s8 lbl_1_bss_15C;
extern Vec lbl_1_data_1D8;
extern char lbl_1_data_1E4[];
extern char lbl_1_data_1E9[];
extern M784DELEGATE lbl_1_data_298;
extern M784DELEGATE lbl_1_data_2A4;
extern M784DELEGATE lbl_1_data_2B0;
extern M784DELEGATE lbl_1_data_2BC;
extern M784DELEGATE lbl_1_data_2C8;
extern char lbl_1_data_3D8[];
extern M784DELEGATE lbl_1_data_430;
extern char lbl_1_data_43C[];
extern M784DELEGATE lbl_1_data_468;
extern f32 lbl_1_data_474[4];
extern s32 lbl_1_data_484[4];
extern s32 lbl_1_data_494[8];
extern M784DELEGATE lbl_1_data_528;
extern M784DELEGATE lbl_1_data_564;
extern M784DELEGATE lbl_1_data_57C;
extern s32 lbl_1_data_588[4][16];
extern void fn_1_25478(void *timer, s32 time, s32 a, s32 b);
extern void fn_1_25620(void *timer, s32 mode);
extern void fn_1_256D4(void *timer);
u8 fn_1_8E04(Vec *pos, Vec *out);
u8 fn_1_E9FC(Vec *pos, Vec *out);
u8 fn_1_30F0(Vec *pos, Vec *out);
u8 fn_1_4DE0(Vec *pos, Vec *out);
M731MIC *fn_1_8680(M731MIC *p, s32 player, s32 padNo);
void fn_1_B71C(Vec *pos, f32 radius);
void fn_1_C91C(M731SWIMMER *p);
u8 fn_1_C5F4(M731SWIMMER *p, Vec *stick);
s32 fn_1_A61C(M731CALLER *p);
void fn_1_33A0(M731FISH *p, u8 right, s32 no, f32 y);
void fn_1_EC88(M731FISH *p, s32 no);
u8 fn_1_EBA0(void);
u8 fn_1_326C(void);
s32 fn_1_1358(M731BUBBLE *b);
void fn_1_15BC(Vec *pos);
M731BUBBLE *fn_1_114C(M731BUBBLE *b, Vec *pos);
u8 fn_1_CD58(M731SWIMMER *p, Vec *stick);

static inline s16 M731_ModelId(M784MODELREC *m)
{
    return (s32)m->model;
}

static inline u8 M731_ListEmpty(LNODE *l)
{
    u8 empty = 0;

    if (l->next == l && l->next == l->prev) {
        empty = 1;
    }
    return empty;
}

static inline void M731_SetVec(Vec *v, f32 x, f32 y, f32 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void M731_CopyVec(Vec *dst, Vec *src)
{
    dst->x = src->x;
    dst->y = src->y;
    dst->z = src->z;
}
extern s32 lbl_1_bss_10C;
extern s32 lbl_1_bss_110;
extern void *lbl_1_bss_114;
void fn_1_6F88(u8 *thisP);
extern GXVtxDescList lbl_1_rodata_60[];
extern GXVtxAttrFmtList lbl_1_rodata_78[];
extern u8 lbl_1_rodata_C0[];
extern u8 lbl_1_rodata_100[];
/* A place in the list of bubbles. */
typedef struct M731Iter_s {
    M731BUBBLENODE *node;
} M731ITER;
typedef struct M731BubbleHead_s {
    M731BUBBLENODE *prev;
    M731BUBBLENODE *next;
} M731BUBBLEHEAD;
static inline M731ITER *M731_IterEnd(M731ITER *it, M731BUBBLELIST *l)
{
    M731BUBBLEHEAD *head = (M731BUBBLEHEAD *)&l->prev;
    M731BUBBLENODE *n = (M731BUBBLENODE *)head;

    it->node = n;
    return it;
}
#define M731_SET_STATE(dst, src) \
    do { \
        M784DELEGATE state = (src); \
        (dst) = state; \
    } while (0)
#define M731_SPLASHMODEL (*(M731SPLASH **)lbl_1_bss_10)
/* The audience: their model and motions. */
typedef struct M731Watchers_s {
    /* 0x00 */ LNODE node;
    /* 0x08 */ void *vtbl;
    /* 0x0C */ s32 phase;
    /* 0x10 */ M784S16VEC motions;
    /* 0x1C */ M784MODELREC model;
} M731WATCHERS;
#define M725_FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_190B0(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_190B0(s, (c)->right); \
    } \
    fn_1_1B390(fn_1_18F0C(s), &(c)->key); \
    fn_1_1B368(fn_1_18F04(s), (c), 1);
#define M725_EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1873C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1873C(m, (c)->right); \
    } \
    fn_1_1B3BC(fn_1_18F18(m), &(c)->pair); \
    fn_1_1B394(fn_1_18F10(m), (c), 1);
#define M725_EV_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        M725_EV_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        M725_EV_ERASE3(c2) \
    } \
    fn_1_18F18(m); \
    fn_1_17428(&(b)->pair, -1); \
    fn_1_18F10(m); \
    fn_1_1393C(b);
#define M725_EV_ERASE_A(a, b1, c11, c12, b2, c21, c22) \
    if ((a)->left != 0) { \
        b1 = (a)->left; \
        M725_EV_ERASE_B(b1, c11, c12) \
    } \
    if ((a)->right != 0) { \
        b2 = (a)->right; \
        M725_EV_ERASE_B(b2, c21, c22) \
    } \
    fn_1_1B364(m); \
    if (&(a)->pair != 0) { \
        fn_1_1B204(&(a)->pair.set, -1); \
    } \
    fn_1_1B360(&m->root); \
    fn_1_1393C(a);
#define M725_FN_ERASE_B(b, c1, c2) \
    if ((b)->left != 0) { \
        c1 = (b)->left; \
        M725_FN_ERASE3(c1) \
    } \
    if ((b)->right != 0) { \
        c2 = (b)->right; \
        M725_FN_ERASE3(c2) \
    } \
    fn_1_18F0C(s); \
    fn_1_18F04(s); \
    fn_1_1393C(b);
#define M725_FN_ERASE_A(a, b1, c11, c12, b2, c21, c22) \
    if ((a)->left != 0) { \
        b1 = (a)->left; \
        M725_FN_ERASE_B(b1, c11, c12) \
    } \
    if ((a)->right != 0) { \
        b2 = (a)->right; \
        M725_FN_ERASE_B(b2, c21, c22) \
    } \
    fn_1_1B358(s); \
    fn_1_1B354(&s->root); \
    fn_1_1393C(a);
/* ---- shared library types ---- */
void fn_1_1CB68(M784REG *reg, REGPAIR *pair);
void *fn_1_221C(void *p, s16 del);
void fn_1_E28(M731BUBBLES *p);
s32 fn_1_CB00(M731SWIMMER *p, Vec *out);
u8 fn_1_CA10(s32 best, Vec *from, Vec *a, Vec *out);
void fn_1_C2C8(M731SWIMMER *p);
void fn_1_C020(M731SWIMMER *p);
void fn_1_BF40(M731SWIMMER *p);
void fn_1_B4C4(M731SWIMMER *p);
void fn_1_AA68(Vec *out, s32 no);
void fn_1_A43C(M731CALLER *p);
void fn_1_A234(M731CALLER *p);
void fn_1_92D8(M731SHOT *p);
void fn_1_8274(M731SEA *p, Mtx *mtx);
void fn_1_7F3C(M731SEA *p);
void fn_1_74C0(M731WATCHER *p);
void fn_1_7344(M731WATCHER *p);
void fn_1_7228(M731WATCHER *p);
void fn_1_DEA4(void);
void fn_1_5B7C(void);
void fn_1_4C68(void);
void fn_1_2F00(void);
void fn_1_DBC8(M725FIELD *thisP, s32 phase);
extern void fn_1_1D240(LNODE *head, void (*fn)(void *obj));
extern u8 lbl_1_bss_0[];
extern u8 lbl_1_data_0[];
extern u8 lbl_1_bss_10[];
extern s32 lbl_1_bss_108;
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
extern u16 lbl_1_data_B02;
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
extern u32 lbl_1_rodata_BC0[4];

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
f32 fn_1_B8(f32 a, f32 b, f32 limit);
f64 fn_1_21C(Vec *a, Vec *b);
f64 fn_1_24C(Vec *a, Vec *b, Vec *p, Vec *out);
u8 fn_1_39C(Vec *a, Vec *b, Vec *p, Vec *out);
#pragma cplusplus on
extern "C" f64 fn_1_58C(Vec *a, Vec *volatile b, Vec *p, Vec *out);
#pragma cplusplus off
void fn_1_9F0(Vec *pos, s32 n);
M731BUBBLES *fn_1_A78(M731BUBBLES *p);
void *fn_1_B58(M753LIST *thisP, s16 del);
void *fn_1_BF0(M753LIST *thisP, s16 del);
void fn_1_D9C(M731BUBBLES *p, Vec *pos, s32 n);
void fn_1_EEC(M731BUBBLES *p, Mtx *mtx);
void fn_1_FAC(M731BUBBLES *p);
void fn_1_1120();
void fn_1_150C(M702FLAKE *obj, Mtx cam, Mtx base);
M784MODELREC *fn_1_16EC(M784MODELREC *r, s16 del);
CAMOBJ *fn_1_19CC(CAMOBJ *thisP, s16 del);
void *fn_1_1A70(M753LIST *thisP, s16 del);
void fn_1_1AF8();
M731BUBBLENODE **fn_1_1C5C(M731BUBBLENODE **volatile out, M731BUBBLELIST *list, M731BUBBLENODE **volatile pos, M731BUBBLE *val);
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
M731FISH *fn_1_2D88(M731FISH *p, s16 del);
void fn_1_3020(void);
void fn_1_3078(M784MARK *thisP);
void fn_1_30A0(M784MARK *thisP);
void fn_1_30C8(M784MARK *thisP);
s32 fn_1_31F8(void);
void fn_1_3544(u8 *thisP);
void fn_1_35AC(f32 *p);
void fn_1_35D8(M731FISH *p);
void fn_1_39F4(M731FISH *p, s32 no, u8 once);
void fn_1_3AB0(M731FISH *p);
void *fn_1_3E68(void *thisP, s16 del);
void *fn_1_3EC4(void *obj, s16 del);
void *fn_1_3F30(M784VEC *v, s16 del);
M784INTVEC *fn_1_3F8C(M784INTVEC *thisP, s16 del);
void *fn_1_4010(void *thisP, s16 del);
s16 *fn_1_4068(M784S16VEC *thisP, u32 idx);
void fn_1_40E0(M784S16VEC *vec, u16 *pos, u32 n, u16 *volatile val);
void fn_1_45B8(void);
f32 fn_1_4674(f32 sec);
void *fn_1_4688(void *thisP, s16 del);
void fn_1_46E0(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_4740(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
RING *fn_1_4850(RING *thisP, s16 del);
void fn_1_48F0();
void fn_1_4910(M725FIELD *thisP, s32 phase);
void *fn_1_4938(u8 *thisP);
M731FISH *fn_1_4AF0(M731FISH *p, s16 del);
void fn_1_4D88();
void fn_1_4DB8(M784MARK *thisP);
void fn_1_4F88(M731FISH *p, s32 no, u8 once);
u8 fn_1_5044(void);
void fn_1_50C0(M731FISH *p);
void fn_1_51FC(M731FISH *p);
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
M731DROPPER *fn_1_5A04(M731DROPPER *p, s16 del);
void fn_1_5C9C();
void fn_1_5CCC(M784MARK *thisP);
void fn_1_5CF4(DEB *thisP);
void fn_1_5D34(M731DROPPER *p, s32 no, u8 once);
u8 fn_1_5DF0(void);
void fn_1_5E6C(M731DROPPER *p);
void fn_1_5FA4(M731DROPPER *p);
void *fn_1_659C(void *thisP, s16 del);
void *fn_1_65F8(void *thisP, s16 del);
void *fn_1_66DC(void *thisP, s16 del);
void fn_1_6734(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_6794(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
M731WATCHERS *fn_1_69F0(M731WATCHERS *p, s16 del);
void fn_1_6B10();
void fn_1_6B30(M725FIELD *thisP, s32 phase);
void *fn_1_6CE0(void *thisP, s16 del);
void fn_1_6DBC(void);
void fn_1_6E20(void);
void fn_1_E370(void *obj);
void fn_1_9FB4(u8 *thisP);
void fn_1_16EF0();
void fn_1_6F0C();
void fn_1_6F3C(register M731WATCHER *p);
void fn_1_7038(M731WATCHER *p, s32 no, u8 once);
void fn_1_711C(M731WATCHER *p);
void *fn_1_75E8(void *thisP, s16 del);
void *fn_1_7640(void *thisP, s16 del);
void fn_1_769C(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_76FC(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
void fn_1_77BC(void);
RING *fn_1_7954(RING *thisP, s16 del);
void fn_1_79FC(M731CAMERA *p, s32 phase);
void fn_1_7B78(u8 *thisP);
void fn_1_7BE4(M731CAMERA *p);
void fn_1_7C74(M731CAMERA *p);
void *fn_1_7CC4(void *thisP, s16 del);
M731SEA *fn_1_7D20(M731SEA *p);
void *fn_1_783C(u8 *thisP);
void *fn_1_47A0(u8 *thisP);
void *fn_1_67F4(u8 *thisP);
void fn_1_174C(void);
void fn_1_8074(M725FIELD *thisP, s32 phase);
void fn_1_809C(M731SEA *p);
void fn_1_81FC(HU3D_MODEL *model, Mtx *mtx);
void fn_1_8244(M731SEA *p, Mtx *mtx);
void *fn_1_8624(void *thisP, s16 del);
M702VTBLOBJ8 *fn_1_874C(M702VTBLOBJ8 *thisP, s16 del);
void fn_1_87CC(M731MIC *p);
void fn_1_880C(void *thisP);
s32 fn_1_8830(u8 *p);
void fn_1_8838(u8 *p);
void *fn_1_88A8(void *thisP, s16 del);
M731SPLASH *fn_1_8904(M731SPLASH *p);
void fn_1_8A84(M731SPLASH *stage, Vec *pos, Vec *vel);
void fn_1_8AE4();
void fn_1_8B04(M725FIELD *thisP, s32 phase);
M731SHOT *fn_1_8B2C(M731SHOT *p, M784MODELREC *src, Vec *pos, Vec *vel);
void *fn_1_8C90(void *thisP, s16 del);
void fn_1_8DD4();
void fn_1_8F00(Vec *pos);
void fn_1_91E8(u8 *thisP);
void fn_1_928C(u8 *thisP);
void fn_1_9564(u8 *p);
void *fn_1_9574(void *thisP, s16 del);
void fn_1_95D0(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_9630(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
void *fn_1_96E8(void *thisP, s16 del);
void fn_1_9740(void);
M731CALLER *fn_1_97E4(M731CALLER *p, s32 player);
M731PLAYER *fn_1_9AB4(M731PLAYER *thisP, s16 del);
s16 fn_1_9BB8(M725PLAYER *thisP, s32 dataNum);
void fn_1_9C7C(M784MARK *thisP);
void fn_1_9CA4(void);
void fn_1_9D28(u8 *thisP);
void fn_1_9DC4(M725PLAYER *thisP);
void fn_1_9DF4(M731CALLER *p);
void fn_1_9E40(u8 win);
void fn_1_9ECC(M784VIEW *thisP);
void fn_1_9F10();
void fn_1_9F54(M725PLAYER *thisP);
void fn_1_9F84(M725PLAYER *thisP);
void fn_1_A00C(M731CALLER *p);
void fn_1_A07C(M731CALLER *p, s32 no, u8 once);
void fn_1_A134(M731CALLER *p);
void *fn_1_A83C(void *thisP, s16 del);
void fn_1_A894(void);
void *fn_1_A950(void *thisP, s16 del);
void fn_1_A9A8(LNODE *list, void (*func)(M725SHOT2 *));
void fn_1_AA08(LNODE *it, LNODE *end, void (*func)(M725SHOT *));
void fn_1_AB38(void);
M731SWIMMER *fn_1_ABDC(M731SWIMMER *p, s32 player, s32 no);
M731SWIMMER *fn_1_AFCC(M731SWIMMER *p, s16 del);
s16 fn_1_B0AC(M725PLAYER *thisP, s32 dataNum);
void fn_1_B1FC(M646ModelCollider *collider);
void fn_1_B9B8(u8 *thisP);
s32 fn_1_B254(void);
s32 fn_1_B2D8(void);
void fn_1_B6A4(void);
void fn_1_B824(u8 *thisP);
void fn_1_B894(M702PCHR *thisP);
void fn_1_BA3C(M731SWIMMER *p);
void fn_1_BDE0(OMOBJ *object);
void fn_1_BE84(M731SWIMMER *p, s32 no, u8 once);
void fn_1_C5B8(u8 *thisP);
void fn_1_C808(M731SWIMMER *p, Vec *out);
void fn_1_D5DC(M731SWIMMER *p, Vec *stick);
void *fn_1_D818(void *thisP, s16 del);
void fn_1_D870(void);
void *fn_1_D92C(void *thisP, s16 del);
void fn_1_D984(u32 *thisP, void (*fn)(void *));
void fn_1_D9E4(u32 *p, u32 *end, void (*fn)(void *));
void *fn_1_DA44(u8 *thisP);
RING *fn_1_DB08(RING *thisP, s16 del);
void fn_1_DBA8();
void *fn_1_DBF0(u8 *thisP);
M731FISH *fn_1_DD2C(M731FISH *p, s16 del);
void fn_1_DFC4(void);
void fn_1_E01C(Vec *pos);
void fn_1_E320(void *obj);
void fn_1_E348(void *obj);
void fn_1_E400(f32 *p);
void fn_1_E940(M731FISH *p, s32 no, u8 once);
s32 fn_1_EB2C(void);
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
s32 fn_1_10A24(u16 mask, s32 id, Vec *pos);
void fn_1_10E1C(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_1121C(u16 mask, s32 id, Vec *pos);
void fn_1_114EC(u16 mask, s32 charNo, Vec *pos);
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
REGNODE_708 *fn_1_12D54(REGMAP_708 *m, REGNODE_708 *parent, volatile u8 left, volatile u8 upd, REGPAIR_708 *pair);
void fn_1_12EBC(SPRNODE_781 *x, SPRNODE_781 *root);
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
asm int fn_1_136F4(M784DELEGATE *d);
asm int fn_1_13724(void);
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
void fn_1_14CC0(M783SOLVE *s, M783VPORT *vp);
void fn_1_14E60(M783SOLVE *s);
void fn_1_15138(M784SOLVE *s);
void fn_1_1520C(M784SOLVE *s, void *b);
void fn_1_1551C(M784SOLVE *s, M784LOOK *look);
void fn_1_155E4(void *p);
void fn_1_15678(M784VPORT *v, u16 bit);
void fn_1_156F0(M784VPORT *v, u16 bit);
M784INTVEC *fn_1_15748(M784INTVEC *thisP, s16 del);
void *fn_1_157CC(M784VEC *v, s16 del);
void *fn_1_1582C(M784VEC *v, s16 del);
void fn_1_15884(M783VEC *v, u32 n, s32 *valp);
void fn_1_1597C(M781INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);
void fn_1_15D34(M783VEC *v, u32 n);
void fn_1_15E68(M784VEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_1645C(M784VEC *v, u32 n);
void fn_1_16680(M783INTVEC *v);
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
void *fn_1_16F54(M725EVHUB *p);
void *fn_1_1700C(void *p, s16 del);
void *fn_1_17074(M784VEC *v, s16 del);
void *fn_1_170D4(M784VEC *v, s16 del);
SPRCACHE *fn_1_1712C(SPRCACHE *m, s16 del);
u8 *fn_1_171B0(u8 *p, s16 del);
void fn_1_1727C(EVMAP_716 *m, s32 key, FUNCTOR *f);
EVPAIR *fn_1_17428(EVPAIR *p, s16 del);
EVPAIR *fn_1_174BC(EVPAIR *p, s16 del);
void fn_1_17550(EVMAP *m, M784FUNCTOR *f);
void *fn_1_175E0(void *self);
void *fn_1_176B4(void *self, s16 del);
void fn_1_177B8(void);
void fn_1_17888(EVHUB *volatile hub, M781QMSG *msg);
#pragma cplusplus on
extern "C" s32 fn_1_17A50(M781FUNCTOR *volatile f, void *volatile arg);
#pragma cplusplus off
void fn_1_17A90(M781QMSG *msg, f32 delay);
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
void fn_1_1873C(EVMAP *m, EVNODE *n);
void *fn_1_18F04();
void * fn_1_18F0C();
void *fn_1_18F10(void *p);
REGINS_725 *fn_1_18F1C(REGINS_725 *out, REGMAP_708 *m, REGPAIR_708 *pair);
void fn_1_19070();
void fn_1_190B0();
FNINS_725 *fn_1_19510(FNINS_725 *out, FNSET_716 *s, FUNCTOR **key);
FNSET_781 *fn_1_1964C(FNSET_781 *dst, FNSET_781 *src);
void fn_1_19750();
FNNODE **fn_1_19790(FNNODE **out, FNSET *s, M784FUNCTOR **key);
EVNODE_708 *fn_1_19878(EVMAP_708 *m, EVNODE_708 *parent, volatile u8 left, volatile u8 upd, EVPAIR_708 *volatile pair);
FNNODE_716 *fn_1_199B8(FNSET_716 *s, FNNODE_716 *parent, u8 left, u8 upd, FUNCTOR **key);
FNNODE *fn_1_19B04(FNSET *dst, FNNODE *src);
void fn_1_1A1F4(u32 *p, u8 red);
void fn_1_1A220(u32 *p, u8 red);
u8 fn_1_1A24C(FNNODE *n);
void fn_1_1A27C(u32 *p, u32 v);
void fn_1_1A290(FNSET_716 *s, FNNODE_716 **it);
#pragma cplusplus on
extern "C" void fn_1_1A3CC(SPRNODE_781 *z, SPRNODE_781 *root);
#pragma cplusplus off
EVPAIR *fn_1_1B1AC(EVPAIR *out, s32 key, FNSET *set);
SPRCACHE *fn_1_1B204(SPRCACHE *m, s16 del);
M784VIEW *fn_1_1B288(M784VIEW *thisP, s16 del);
void *fn_1_1B2E4(void **thisP, s16 del);
f32 fn_1_1B33C(f64 x);
void fn_1_1B354();
void *fn_1_1B358();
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
void fn_1_1B5E8(M784VEC *vp);
void fn_1_1B644(M783PQ *q, M783QENT *first, M783QENT *volatile last, u8 *a);
void fn_1_1B7C4(M784VEC *v, M783QENT *volatile pos, u32 n, M783QENT *val);
void fn_1_1BEC8(M784VEC *qv);
void fn_1_1BF4C();
void *fn_1_1BFE0(M783PQ *v, u8 *volatile cmp, M783PQ *src);
void fn_1_1C0C4(M783QENT *first, M783QENT *last, u8 *cmp);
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
void fn_1_1CA4C(M784REG *reg, M725OBJ *obj);
#pragma cplusplus on
extern "C" void fn_1_1CB34(void *volatile obj);
#pragma cplusplus off
void fn_1_1CCD4(void);
void fn_1_1CE84(s32 key, void (*fn)(void));
void fn_1_1CF8C(s32 key, void (*fn)(void));
LNODE *fn_1_1D094(s32 key);
s32 fn_1_1D120(s32 key);
void fn_1_1D214(s32 key, M781INTVEC *out);
SPRCACHE *fn_1_1D344(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1D3C0(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_1D444(SPRCACHE *m, s16 del);
SPRNODE *fn_1_1D4C0();
SPRPAIR *fn_1_1D5CC(SPRCACHE *m, s32 *key);
u8 fn_1_1D6F4(REGMAP *m, s32 *key);
SPRNODE *fn_1_1D838();
void fn_1_1D944();
void *fn_1_1DDA4();
void * fn_1_1DDAC();
REGINS_725 *fn_1_1DDB0(REGINS_725 *out, REGMAP_708 *m, REGPAIR_708 *pair);
void fn_1_1DF04();
void fn_1_1DF44();
void *fn_1_1E3A4();
void * fn_1_1E3AC();
REGINS_725 *fn_1_1E3B0(REGINS_725 *out, REGMAP_708 *m, REGPAIR_708 *pair);
void fn_1_1E504();
REGNODE_708 *fn_1_1E544(REGMAP_708 *m, REGNODE_708 *parent, volatile u8 left, volatile u8 upd, REGPAIR_708 *pair);
SPRNODE *fn_1_1E6AC(SPRCACHE *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1E814(REGMAP *s, REGNODE **it);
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
LSN * fn_1_1EE9C(LSNCMP cmp, LSN *head);
LSN *fn_1_1F544(LSN *a);
LSN_725 *fn_1_1F598(LSNCMP_725 cmp, LSN_725 *a, LSN_725 *b);
void fn_1_1F644(s32 bit);
u8 fn_1_1F6DC(void);
void fn_1_1F768(void);
void fn_1_1F7D8(void);
s32 fn_1_1F8A0();
void *fn_1_1F908(M784VEC *v, s16 del);
GAMESHELL *fn_1_1F960(GAMESHELL *thisP);
GAMESHELL *fn_1_1F9E4(GAMESHELL *thisP, s16 del);
#pragma cplusplus on
extern "C" void fn_1_1FAEC(GAMESHELL *volatile shell, s32 objMax, s32 prio);
#pragma cplusplus off
#pragma cplusplus on
extern "C" void fn_1_1FB70(GAMESHELL *volatile shell);
#pragma cplusplus off
void fn_1_1FBD8(void);
void fn_1_1FBEC(OMOBJ *obj);
#pragma cplusplus on
extern "C" void fn_1_1FC90(GAMESHELL *shell);
#pragma cplusplus off
#pragma cplusplus on
extern "C" void fn_1_1FCFC(OMOBJ *obj);
#pragma cplusplus off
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
s16 fn_1_20A18(M784MODELREC *thisP, s16 id);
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
void fn_1_214B8(M784MODELREC *thisP);
void fn_1_214E8(M784MODELREC *thisP, char *objName);
void fn_1_2154C(M784MODELREC *thisP, char *objName);
void fn_1_215B0(M784MODELREC *thisP);
void fn_1_215E0(M784MODELREC *thisP);
void fn_1_21610(M784MODELREC *thisP, s32 attr);
void fn_1_21648(M784MODELREC *thisP);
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
f32 fn_1_21AB8(M784MODELREC *thisP);
f32 fn_1_21AEC(M784MODELREC *thisP);
f32 fn_1_21B20(M784MODELREC *thisP);
f32 fn_1_21B54(M784MODELREC *thisP);
f32 fn_1_21B88(M784MODELREC *thisP);
void fn_1_21BBC(M784MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_21CC4(M784MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_21D64();
s32 fn_1_21DCC(M784MODELREC *thisP);
u8 fn_1_21EF4(M784MODELREC *thisP);
void fn_1_21F38(M784MODELREC *thisP);
void fn_1_21F68(M784MODELREC *thisP);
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
s32 fn_1_231C4(s32 *p);
s16 fn_1_231E0(s32 *p);
s32 fn_1_231FC();
s32 fn_1_23228(s32 *p);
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
f32 fn_1_240F8(void);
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

static s16 M725_SndVol(f32 dist)
{
    M784RANGE *r = &lbl_1_data_848;
    f32 t;
    s16 v;

    if (dist < r->near) {
        dist = r->near;
    }
    if (dist > r->far) {
        dist = r->far;
    }
    t = 1.0 - (dist - r->near) / (r->far - r->near);
    t = t * t;
    v = (s16)((f32)r->lo + t * (f32)(r->hi - r->lo));
    return v;
}

static void M725_SndVolPan(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_F3FC(mask);
    dist = M784_Proj(pos, &out, fn_1_F398(mask), view);
    *vol = M725_SndVol(dist);
    *pan = fn_1_F6A8(&out.x, (s32 *)view);
}

static void M725_VoiceVolSet(s32 charNo, s16 vol)
{
    CharModelVoiceVolSet(charNo, vol);
}

static void M725_VoiceVol(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_F398(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    M725_VoiceVolSet(charNo, M725_SndVol(PSVECMag(&d)));
}

static SPRPAIR *SprPairInit(SPRPAIR *p, s32 *k, ANIMDATA **v)
{
    p->key = *k;
    p->val = *v;
    return p;
}

static SPRNODE_781 *SprParentOf_725(SPRNODE_781 *n)
{
    return (SPRNODE_781 *)(n->parent & ~1);
}

static u8 SprIsRed_725(SPRNODE_781 *n)
{
    return (n->parent & 1) != 0;
}

static SPRNODE_781 *SprWordPtr(u32 *p)
{
    return (SPRNODE_781 *)(*p & ~1);
}

static SPRNODE_781 *SprParent2(u32 *p)
{
    return SprWordPtr(p);
}

static void SprSetRed(SPRNODE_781 *n)
{
    n->parent = n->parent | 1;
}

static void SprSetBlack(SPRNODE_781 *n)
{
    n->parent = n->parent & ~1;
}

static u8 SprIsRedNode(SPRNODE_781 *n)
{
    return (u8)(SprIsRed_725(n) & 0xFF);
}

static u8 SprIsRedOf(SPRNODE_781 *n)
{
    return SprIsRedNode(n);
}

static f32 M783_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M783_Min2(f32 a, f32 b)
{
    return M783_Min1(a, b);
}

static void **M783_VecBegin(M783VEC *v)
{
    return &v->data;
}

static s32 M783_VecSize(M783VEC *v)
{
    return v->count;
}

static Vec *M783_VecIdx(M783VEC *v, s32 i)
{
    return (Vec *)*M783_VecBegin(v) + i;
}

static void *M783_F32Raw(M783VEC *v, s32 i)
{
    return (f32 *)*M783_VecBegin(v) + i;
}

static f32 *M783_F32At(M783VEC *v, s32 i)
{
    return (f32 *)M783_F32Raw(v, i);
}

static f32 M783_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M783_Max2(f32 a, f32 b)
{
    return M783_Max1(a, b);
}

static f32 *M783_F32Ref(f32 *p)
{
    return p;
}

static u8 QEntGt_725(M783QENT *a, M783QENT *b)
{
    s32 r = a->time > b->time;

    return r;
}

static GAMESHELL *ShellGet_702(void)
{
    return lbl_1_bss_48;
}

static inline void M731_FishMotion(M731FISH *p, s32 no, u8 once)
{
    s16 mot;
    s16 *m;
    s16 id;

    id = M731_ModelId(&p->model);
    m = fn_1_4068(&p->motions, no);
    mot = *m;
    if (p->motNo != no) {
        Hu3DModelAttrReset(id, 0x40000002);
        Hu3DMotionShiftSet(id, mot, 0.0f, 8.0f, once == 0 ? 0x40000001 : 0);
        p->motNo = no;
    }
}

static inline s16 *M731_MotionAt(M784S16VEC *v, u32 no)
{
    return fn_1_4068(v, no);
}

static inline void M731_WatcherMotion(M731WATCHER *p, s32 no, u8 once)
{
    s16 *mt;
    M731WATCHERMGR *t2;
    M731WATCHERMGR *t;
    M784S16VEC *v;
    M731WATCHERMGR *mgr;
    s16 mot;
    s16 *m;
    s16 id;

    t = *(M731WATCHERMGR **)lbl_1_bss_24;
    t2 = t;
    mgr = t2;
    id = M731_ModelId(&p->model);
    v = &mgr->motions;
    mt = fn_1_4068(v, no);
    m = mt;
    mot = *m;

    if (fn_1_21D64(&p->model) || p->motNo != no) {
        Hu3DModelAttrReset(id, 0x40000002);
        Hu3DMotionShiftSet(id, mot, 0.0f, 8.0f, once == 0 ? 0x40000001 : 0);
        p->motNo = no;
    }
}

static inline void M731_CallerMotion(M731CALLER *p, s32 no, u8 once)
{
    s16 *m = fn_1_4068(&p->motions, no);
    s16 mot = *m;

    if (p->motNo != no) {
        fn_1_20A98(&p->model, 0x40000002);
        CharMotionShiftSet((s16)fn_1_231C4(&p->player), mot, 0.0f, 8.0f, once == 0 ? 0x40000001 : 0);
        p->motNo = no;
    }
}

static inline void M731_SwimmerMotion(M731SWIMMER *p, s32 no, u8 once)
{
    s16 *m = fn_1_4068(&p->motions, no);
    s16 mot = *m;

    if (p->motNo != no) {
        fn_1_20A98(&p->model, 0x40000002);
        CharMotionShiftSet((s16)p->charNo, mot, 0.0f, fn_1_4674(0.4f), once == 0 ? 0x40000001 : 0);
        p->motNo = no;
    }
}

static inline void M731_CallerWait(M731CALLER *p)
{
    s32 dif;

    if (lbl_1_bss_128 == 0) {
        lbl_1_data_474[0] = fn_1_4674(4.0f);
        lbl_1_data_474[1] = fn_1_4674(3.0f);
        lbl_1_data_474[2] = fn_1_4674(2.0f);
        lbl_1_data_474[3] = fn_1_4674(1.0f);
        lbl_1_bss_128 = 1;
    }
    if (lbl_1_bss_129 == 0) {
        lbl_1_data_484[0] = fn_1_4674(2.0f);
        lbl_1_data_484[1] = fn_1_4674(1.5f);
        lbl_1_data_484[2] = fn_1_4674(1.0f);
        lbl_1_data_484[3] = fn_1_4674(1.0f);
        lbl_1_bss_129 = 1;
    }
    dif = fn_1_23228(&p->player);
    p->wait = lbl_1_data_484[dif] + (s32)(lbl_1_data_474[dif] * fn_1_240F8());
}

static inline void M731_MotionsInit(M784S16VEC *v)
{
    M784S16VEC *v2 = v;
    M784S16VEC *v3 = v2;

    v3->unk0 = 0;
    v3->count = 0;
    v3->data = 0;
}

static inline void M731_SetVecD(Vec *v, f64 x, f64 y, f64 z)
{
    v->x = x;
    v->y = y;
    v->z = z;
}

static inline void M731_StartPos(Vec *out, s32 no)
{
    Vec tbl[3] = { { -400.0f, 400.0f, 0.0f }, { 0.0f, 200.0f, 0.0f }, { 400.0f, 400.0f, 0.0f } };

    M731_SetVecD(out, tbl[no].x, tbl[no].y, tbl[no].z);
}

static inline void M731_SwimmerPlan(M731SWIMMER *p)
{
    p->plan = lbl_1_data_588[p->dif][fn_1_24074() & 15];
    p->planTime = fn_1_4674(0.5f) + fn_1_4674(2.0f) * fn_1_240F8();
    if (p->plan & 1) {
        p->target.x = fn_1_24158(-800.0f, 800.0f);
        p->target.y = fn_1_24158(0.0f, 840.0f);
    }
}

static inline u8 M731_Nearer(s32 best, Vec *from, Vec *a, Vec *out)
{
    u8 set = 0;

    if (best < 0) {
        M731_CopyVec(out, a);
        set = 1;
    } else {
        f64 dx = out->x - from->x;
        f64 dy = out->y - from->y;
        f64 ax = a->x - from->x;
        f64 ay = a->y - from->y;

        if (dx * dx + dy * dy > ax * ax + ay * ay) {
            M731_CopyVec(out, a);
            set = 1;
        }
    }
    return set;
}

static inline s32 M731_NearestDanger(M731SWIMMER *p, Vec *out)
{
    Vec shot;
    Vec fish;
    s32 kind = -1;

    if (fn_1_30F0(&p->pos, out)) {
        kind = 0;
    }
    if (fn_1_8E04(&p->pos, &shot)) {
        if (M731_Nearer(kind, &p->pos, &shot, out)) {
            kind = 1;
        }
    }
    if (fn_1_E9FC(&p->pos, &fish)) {
        if (M731_Nearer(kind, &p->pos, &fish, out)) {
            kind = 2;
        }
    }
    return kind;
}

static inline s32 M731_SwayIdle(void)
{
    LNODE *next2;
    LNODE *next;
    LNODE *tmp2;
    LNODE *tmp;
    LNODE *end;
    M731FISH *q;
    s32 n;
    M731FISH *p;

    tmp = M731_LIST(lbl_1_bss_178).next;
    tmp2 = tmp;
    p = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_178);
    n = 0;
    while ((LNODE *)p != end) {
        if (p->idle != 0) {
            n++;
        }
        q = p;
        next = q->node.next;
        next2 = next;
        p = (M731FISH *)next2;
    }
    return n;
}

static inline s32 M731_JumpIdle(void)
{
    LNODE *next2;
    LNODE *next;
    LNODE *tmp2;
    LNODE *tmp;
    LNODE *end;
    M731FISH *q;
    s32 n;
    M731FISH *p;

    tmp = M731_LIST(lbl_1_bss_68).next;
    tmp2 = tmp;
    p = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_68);
    n = 0;
    while ((LNODE *)p != end) {
        if (p->idle != 0) {
            n++;
        }
        q = p;
        next = q->node.next;
        next2 = next;
        p = (M731FISH *)next2;
    }
    return n;
}

static inline M731SPLASH *M731_SplashModel(M731SPLASH *p)
{
    M731_SPLASHMODEL = p;
    fn_1_1C5C8(p, 1);
    fn_1_205B4(&p->model, 0x6D0014);
    p->vtbl = lbl_1_data_10;
    fn_1_20A60(&p->model, 1);
    return p;
}

static inline M731SPLASH *M731_SplashGet(void)
{
    return M731_SPLASHMODEL;
}

static inline M731SPLASH *M731_SplashInit(M731SPLASH *p, Vec *pos)
{
    M731SPLASH *t = M731_SPLASHMODEL;
    M731SPLASH *t2 = t;

    fn_1_1C5C8(p, 1);
    fn_1_208B4(&p->model, &t2->model);
    p->vtbl = lbl_1_data_0;
    fn_1_20A98(&p->model, 1);
    fn_1_21914(&p->model, 0.0f);
    fn_1_20DF4(&p->model, 5);
    fn_1_20B80(&p->model, pos);
    return p;
}

static inline M731BUBBLES *M731_BubblesInit(M731BUBBLES *p)
{
    M731BUBBLES *b;
    M731BUBBLEHEAD *head;
    M731BUBBLELIST *l;
    M731BUBBLELIST *l2;
    M731BUBBLENODE *n;
    M731BUBBLENODE *tail2;
    M731BUBBLENODE *tail;
    M731ITER *e;
    M731ITER *f;
    M731ITER end;
    M731ITER first;
    M731ITER ret;

    lbl_1_bss_14 = p;
    b = p;
    fn_1_1C5C8(b, 1);
    fn_1_1EB5C(&b->model);
    b->vtbl = lbl_1_data_44;
    b->vtbl14 = &lbl_1_data_44[0x10];
    p->vtbl = lbl_1_data_20;
    p->vtbl14 = &lbl_1_data_20[0x10];
    l = &p->list;
    l2 = l;
    fn_1_1E50(l2);
    fn_1_20DF4((M784MODELREC *)&p->model, 5);
    tail = (M731BUBBLENODE *)&p->list.prev;
    tail2 = tail;
    end.node = tail2;
    e = &end;
    head = (M731BUBBLEHEAD *)&p->list.prev;
    n = head->next;
    first.node = n;
    f = &first;
    fn_1_1AF8(&ret, &p->list, f, e);
    return p;
}

u8 **fn_1_1BD4(u8 **out, u8 *list, u8 **it);
M784MODELREC *fn_1_207A0(M784MODELREC *thisP, s32 charNo, s32 kind);
void fn_1_2798(M725GAME *thisP);
void fn_1_8844(MCResponse_s *response);
u8 fn_1_B404(Vec *out);
void fn_1_C230(u8 *thisP);
/* ---- shared library helpers ---- */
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
void fn_1_267C(M725GAME *p);
M725GAME *fn_1_2398(M725GAME *thisP, s16 del);
void fn_1_4490(M784S16VEC *v, u32 n);
s16 fn_1_2E68(u8 *thisP, s32 volatile dataNum);
s16 fn_1_4BD0(u8 *thisP, s32 volatile dataNum);
s16 fn_1_5AE4(u8 *thisP, s32 volatile dataNum);
s16 fn_1_DE0C(u8 *thisP, s32 volatile dataNum);
void fn_1_EE60(M731FISH *p);
void fn_1_E440(M731FISH *p);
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
f32 fn_1_B8(f32 a, f32 b, f32 limit){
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

#pragma cplusplus on
extern "C" f64 fn_1_58C(Vec *a, Vec *volatile b, Vec *p, Vec *out)
{
    bool onSeg = fn_1_39C(a, b, p, out);

    if (onSeg) {
        f32 dx = p->x - out->x;
        f32 dy = p->y - out->y;
        f32 dz = p->z - out->z;

        return sqrt((f64)dz * (f64)dz + ((f64)dx * (f64)dx + (f64)dy * (f64)dy));
    }
    return -1.0;
}
#pragma cplusplus off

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
#pragma dont_inline off
#pragma auto_inline off
M731BUBBLES *fn_1_A78(M731BUBBLES *p)
{
    M731BUBBLES *b;
    M731BUBBLEHEAD *head;
    M731BUBBLELIST *l;
    M731BUBBLELIST *l2;
    M731BUBBLENODE *n;
    M731BUBBLENODE *tail2;
    M731BUBBLENODE *tail;
    M731ITER *e;
    M731ITER *f;
    M731ITER end;
    M731ITER first;
    M731ITER ret;

    lbl_1_bss_14 = p;
    b = p;
    fn_1_1C5C8(b, 1);
    fn_1_1EB5C(&b->model);
    b->vtbl = lbl_1_data_44;
    b->vtbl14 = &lbl_1_data_44[0x10];
    p->vtbl = lbl_1_data_20;
    p->vtbl14 = &lbl_1_data_20[0x10];
    l = &p->list;
    l2 = l;
    fn_1_1E50(l2);
    fn_1_20DF4((M784MODELREC *)&p->model, 5);
    tail = (M731BUBBLENODE *)&p->list.prev;
    tail2 = tail;
    end.node = tail2;
    e = &end;
    head = (M731BUBBLEHEAD *)&p->list.prev;
    n = head->next;
    first.node = n;
    f = &first;
    fn_1_1AF8(&ret, &p->list, f, e);
    return p;
}
#pragma auto_inline reset
#pragma dont_inline reset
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

#pragma cplusplus on
namespace std {
namespace __fn_1_B08C {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_1AF8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_1AF8(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_1AF8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_BF0(__pointer_list *self, s16 mode)
{
    if (self) {
        if (self) {
            self->clear();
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
#pragma cplusplus off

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_D9C(M731BUBBLES *p, Vec *pos, s32 n)
{
    s32 cnt = fn_1_2409C(n + 1);
    s32 i;

    for (i = 0; i < cnt; i++) {
        M731BUBBLE b;
        M731ITER it;
        M731ITER ret;

        fn_1_114C(&b, pos);
        fn_1_1C5C(&ret, &p->list, M731_IterEnd(&it, &p->list), &b);
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_E28(M731BUBBLES *p)
{
    M731BUBBLELIST *list = &p->list;

    if (list->count != 0) {
        M731ITER it;
        M731ITER first;
        M731ITER ret;
        M731ITER cur;
        M731ITER end;

        M731BUBBLEHEAD *head = (M731BUBBLEHEAD *)&p->list.prev;
        M731BUBBLENODE *n = head->next;

        first.node = n;
        it = first;
        while (it.node != (end.node = (M731BUBBLENODE *)&p->list.prev)) {
            M731BUBBLE *b = &it.node->bubble;

            if (fn_1_1358(b)) {
                M731ITER *c = &cur;

                *c = it;
                fn_1_1BD4(&ret, &p->list, c);
                it = ret;
            } else {
                it.node = it.node->next;
            }
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline off
#pragma auto_inline off
void fn_1_EEC(M731BUBBLES *p, Mtx *mtx)
{
    M731BUBBLELIST *list = &p->list;

    if (list->count != 0) {
        Mtx inv;
        M731ITER it;
        M731ITER end;
        M731ITER first;
        M731ITER last;

        fn_1_FAC(p);
        PSMTXTranspose(*mtx, inv);
        {
            M731BUBBLEHEAD *head = (M731BUBBLEHEAD *)&p->list.prev;
            M731BUBBLENODE *n = head->next;

            first.node = n;
            it = first;
        }
        {
            M731BUBBLEHEAD *head = (M731BUBBLEHEAD *)&p->list.prev;
            M731BUBBLENODE *n = (M731BUBBLENODE *)head;

            last.node = n;
            end = last;
        }
        while (it.node != end.node) {
            M731BUBBLE *b = &it.node->bubble;

            fn_1_150C(b, mtx, inv);
            fn_1_1120(p);
            it.node = it.node->next;
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline reset
#pragma dont_inline off
#pragma auto_inline off
void fn_1_FAC(M731BUBBLES *p)
{
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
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
    GXSetZCompLoc(GX_TRUE);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetAlphaCompare(GX_GREATER, 0, GX_AOP_AND, GX_LEQUAL, 255);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXClearVtxDesc();
    GXSetVtxDescv(lbl_1_rodata_60);
    GXSetVtxAttrFmtv(GX_VTXFMT0, lbl_1_rodata_78);
    GXSetArray(GX_VA_POS, lbl_1_rodata_C0, 3);
    GXSetArray(GX_VA_CLR0, lbl_1_rodata_100, 2);
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline on
extern u8 lbl_1_rodata_120[];
void fn_1_1120(void){
    GXCallDisplayList(lbl_1_rodata_120, 32);
}

#pragma dont_inline off
#pragma auto_inline off
M731BUBBLE *fn_1_114C(M731BUBBLE *b, Vec *pos)
{
    Vec v;
    Mtx m;
    f32 speed;
    f32 r;
    f32 r2;
    f32 size;

    b->pos = *pos;
    fn_1_2010(&b->size, 0.0f, 0);
    r = fn_1_24158(0.02f, 0.08f);
    r2 = 100.0f * r;
    size = r2;
    fn_1_2054(&b->size, (s32)fn_1_2208(0.1), 0.0f, size);
    v.x = 1.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    PSMTXRotRad(m, 'y', fn_1_24120(6.2831855f));
    PSMTXMultVecSR(m, &v, &v);
    PSMTXRotRad(m, 'x', fn_1_24120(6.2831855f));
    PSMTXMultVecSR(m, &v, &v);
    speed = fn_1_21C8(fn_1_24158(0.5f, 1.0f));
    PSVECScale(&v, &b->vel, speed);
    PSVECScale(&v, &v, 40.0f);
    {
        Vec *t = &v;
        Vec *t2 = t;

        PSVECAdd(t2, &b->pos, &b->pos);
    }
    return b;
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
s32 fn_1_1358(M731BUBBLE *b)
{
    Vec v = lbl_1_rodata_168;
    Mtx m;
    f32 ang;
    f32 ang2;
    f64 spread;
    Vec *vel3;
    Vec *vel;
    Vec *vel2;

    v.y = fn_1_21C8(fn_1_24158(1.6f, 2.4f));
    spread = fn_1_21B4(0.3);
    ang = fn_1_24120(spread);
    PSMTXRotRad(m, 'x', ang);
    PSMTXMultVecSR(m, &v, &v);
    ang2 = fn_1_24120(fn_1_2168(2));
    PSMTXRotRad(m, 'y', ang2);
    PSMTXMultVecSR(m, &v, &v);
    PSVECAdd(&v, &b->vel, &b->vel);
    vel = &b->vel;
    vel2 = vel;
    vel3 = vel2;
    PSVECScale(vel3, vel3, 0.5f);
    PSVECAdd(&b->vel, &b->pos, &b->pos);
    fn_1_2088(&b->size);
    return b->pos.y >= 850.0;
}
#pragma auto_inline reset
#pragma dont_inline reset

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
#pragma auto_inline off
void fn_1_15BC(Vec *pos)
{
    M731SPLASH *p;

    if (M731_SplashGet() == 0) {
        M731SPLASH *sp = fn_1_1383C(sizeof(M731SPLASH));

        if (sp != 0) {
            sp = M731_SplashModel(sp);
        }
    }
    p = fn_1_1383C(sizeof(M731SPLASH));
    if (p != 0) {
        p = M731_SplashInit(p, pos);
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_174C(void)
{
    if (lbl_1_bss_14 == 0) {
        M731BUBBLES *p = fn_1_1383C(sizeof(M731BUBBLES));

        if (p != 0) {
            p = M731_BubblesInit(p);
        }
    }
    if (M731_SplashGet() == 0) {
        M731SPLASH *sp = fn_1_1383C(sizeof(M731SPLASH));

        if (sp != 0) {
            sp = M731_SplashModel(sp);
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma cplusplus on
namespace std {
namespace __fn_1_B198 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
extern "C" __list_iterator fn_1_1AF8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __link *begin() { return tail().next; }
    __link *end() { return &tail(); }
    void clear() { fn_1_1AF8(this, tail().next, end()); }
};
extern "C" __list_iterator fn_1_1AF8(__pointer_list *self, const __list_iterator &first, const __list_iterator &last);
extern "C" __pointer_list *fn_1_1A70(__pointer_list *self, s16 mode)
{
    if (self) {
        fn_1_1AF8(self, self->tail().next, self->end());
        if (mode > 0) {
            STD_DELETE(self);
        }
    }
    return self;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus off

#pragma cplusplus on
namespace std {
namespace __fn_1_B220 {
struct __link {
    __link *prev;
    __link *next;
};
struct __list_iterator {
    __link *position;
    __list_iterator(__link *p = 0) : position(p) {}
};
struct __pointer_list;
struct __pointer_list {
    struct node : __link {
        void *value;
    };
    u32 count;
    __link anchor;
    __link &tail() { return anchor; }
    u32 &sz() { return count; }
    void destroy(void **element)
    {
        typedef void *T;
        element->~T();
    }
    __list_iterator begin() { return tail().next; }
    __list_iterator end() { return &tail(); }
};
inline void *&__value_of(const __list_iterator &p) { return static_cast<__pointer_list::node *>(p.position)->value; }
inline void **__value_at(const __list_iterator &p) { return &static_cast<__pointer_list::node *>(p.position)->value; }
extern "C" __list_iterator fn_1_1AF8(__pointer_list *self, __list_iterator first, __list_iterator last)
{
    if (first.position == last.position) {
        return last;
    }
    __link *front;
    __link *back = last.position->prev;
    front = first.position;
    front->prev->next = back->next;
    back->next->prev = front->prev;
    while (first.position != last.position) {
        self->destroy(&__value_of(first));
        __link *old = first.position;
        first.position = first.position->next;
        STD_DELETE(old);
        --self->sz();
    }
    return last;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus off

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
#pragma dont_inline off
#pragma auto_inline off
M731BUBBLENODE **fn_1_1C5C(M731BUBBLENODE **volatile out, M731BUBBLELIST *list, M731BUBBLENODE **volatile pos, M731BUBBLE *val){
    struct {
        u8 c;
        M731BUBBLENODE *node;
        M731BUBBLEHEAD *head;
    } ins;
    M731BUBBLENODE *volatile owned;
    M731BUBBLENODE *n;
    M731BUBBLENODE *n1;
    M731BUBBLENODE *n2;
    M731BUBBLE *volatile dst;
    M731BUBBLEHEAD *volatile h1;
    M731BUBBLEHEAD *volatile h2;
    M731BUBBLENODE *np;
    M731BUBBLENODE *np2;
    M731BUBBLENODE *at;
    M731BUBBLENODE *taken;
    M731BUBBLELIST *l2;
    volatile u8 c0 = lbl_1_bss_E;
    volatile u8 c1 = c0;

    h1 = (M731BUBBLEHEAD *)&list->prev;
    h2 = (M731BUBBLEHEAD *)&list->prev;
    h2 = h2;
    n = fn_1_1383C(sizeof(M731BUBBLENODE));
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_64);
        fn_800F6464();
    }
    n1 = n;
    n2 = n1;
    ins.c = c1;
    ins.node = n2;
    ins.head = (M731BUBBLEHEAD *)h1;
    owned = ins.node;
    dst = &owned->bubble;
    if (dst != 0) {
        M731BUBBLE *d = dst;

        d->pos = val->pos;
        d->vel = val->vel;
        d->size.total = val->size.total;
        d->size.cur = val->size.cur;
        d->size.value = val->size.value;
        d->size.from = val->size.from;
        d->size.to = val->size.to;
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
        M731BUBBLENODE *volatile pp = (M731BUBBLENODE *)&owned;
        M731BUBBLENODE *q = owned;

        fn_1_1393C(q);
    }
    return 0;
}
#pragma auto_inline reset
#pragma dont_inline reset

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
#pragma dont_inline on
f64 fn_1_2208(f64 sec)
{
    return 60.0 * sec;
}
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_221C(void *p, s16 del)
{
    if (p != 0) {
        void **a = (void **)((u8 *)p + 4);
        void **a2 = a;
        void **a3 = a2;
        void **a4 = a3;
        void *data = *a4;

        if (data != 0) {
            void **b = (void **)((u8 *)p + 4);
            void **b2 = b;
            void **b3 = b2;
            void **b4 = b3;
            void *d = *b4;
            void *d2 = d;

            fn_1_1393C(d2);
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}
#pragma dont_inline reset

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

#pragma dont_inline on
void fn_1_267C(M725GAME *p)
{
    s32 stream;

    fn_1_F818(1, 0x30, 0x50, 1.2f);
    fn_1_1F644(0);
    fn_1_2027C();
    while (!fn_1_1F6DC()) {
        fn_1_24E90((u8 *)p + 0x30, 0);
    }
    stream = HuAudBGMPlay(0x33);
    fn_1_1F644(1);
    fn_1_1FEE0();
    while (!fn_1_1FFA0()) {
        fn_1_24E90((u8 *)p + 0x30, 0);
    }
    fn_1_1F644(2);
    fn_1_25478((u8 *)p + 0x398, fn_1_28D4(30), 0, 0);
    fn_1_25620((u8 *)p + 0x398, 1);
    while (!fn_1_2850(p)) {
        fn_1_24E90((u8 *)p + 0x30, 0);
    }
    fn_1_256D4((u8 *)p + 0x398);
    HuAudSStreamFadeOut(stream, 1000);
    fn_1_2798(p);
    fn_1_202D4();
    while (1) {
        fn_1_24E90((u8 *)p + 0x30, -1);
    }
}
#pragma dont_inline reset

/* Game vtable: result phase. Posts request 3, waits, picks the winner, then request 4 and waits again. */
void fn_1_2798(M725GAME *thisP)
{
    s32 win;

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
    if ((u8)win == 0) {
        fn_1_B6A4();
    }
    fn_1_2001C();
    while (fn_1_1FFA0() == 0) {
        fn_1_24E90(thisP->thread, 0);
    }
}

u8 fn_1_2850(M725GAME *volatile thisP){
    u8 done = 1;

    if ((u8)fn_1_2576C(&thisP->timer) == 0 && (u8)fn_1_B254() == 0) {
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
#pragma dont_inline off
#pragma auto_inline off
M731FISH *fn_1_2D88(M731FISH *p, s16 del)
{
    if (p != 0) {
        if (&p->model != 0) {
            if (&p->model != 0) {
                fn_1_20A18(&p->model, -1);
            }
        }
        if (&p->motions != 0) {
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    u16 *const *q = (u16 *const *)&p->motions.data;

                    if (*q != 0) {
                        u16 **q2 = (u16 **)&p->motions.data;
                        u16 *d = *q2;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (p != 0) {
            fn_1_1EC74((LNODE *)p, 0);
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_2F00(void)
{
    while (!M731_ListEmpty(&M731_LIST(lbl_1_bss_68))) {
        u16 *const *q;
        u16 **q2;
        u16 *d;
        LNODE *tmp = M731_LIST(lbl_1_bss_68).prev;
        LNODE *tmp2 = tmp;
        M731FISH *p = (M731FISH *)tmp2;

        if (p != 0) {
            if (&p->model != 0) {
                if (&p->model != 0) {
                    fn_1_20A18(&p->model, -1);
                }
            }
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    if (&p->motions != 0) {
                        q = (u16 *const *)&p->motions.data;

                        if (*q != 0) {
                            q2 = (u16 **)&p->motions.data;
                            d = *q2;

                            fn_1_1393C(d);
                        }
                    }
                }
            }
            if (p != 0) {
                fn_1_1EC74((LNODE *)p, 0);
            }
            fn_1_1393C(p);
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
u8 fn_1_30F0(Vec *pos, Vec *out)
{
    M731FISH *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    u8 found;
    f64 best;
    tmp = M731_LIST(lbl_1_bss_68).next;
    tmp2 = tmp;
    p = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_68);
    found = 0;
    best = 80000.0;
    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->idle == 0) {
            f64 dx = p->pos.x - pos->x;
            f64 dy = p->pos.y - pos->y;
            f64 d = dx * dx + dy * dy;

            if (best > d) {
                best = d;
                out->x = p->pos.x;
                out->y = p->pos.y;
                out->z = p->pos.z;
                found = 1;
            }
        }
        next = p->node.next;
        p = (M731FISH *)next;
    }
    return found;
}
#pragma auto_inline reset
#pragma dont_inline reset
#define lbl_1_bss_68 (*(LNODE *)lbl_1_bss_68)
#pragma dont_inline off
#pragma auto_inline off
s32 fn_1_31F8(void)
{
    M731FISH *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    s32 n;
    tmp = M731_LIST(lbl_1_bss_68).next;
    tmp2 = tmp;
    p = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_68);
    n = 0;

    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->idle != 0) {
            n++;
        }
        next = p->node.next;
        p = (M731FISH *)next;
    }
    return n;
}
#pragma auto_inline reset
#pragma dont_inline reset
#undef lbl_1_bss_68

#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
u8 fn_1_326C(void)
{
    if (M731_JumpIdle() < 3) {
        return 0;
    } else {
        M731FISH *p;
        s32 i;
        LNODE *end;
        s32 right;
        LNODE *tmp;
        LNODE *tmp2;
        f32 y;

        tmp = M731_LIST(lbl_1_bss_68).next;
        tmp2 = tmp;
        p = (M731FISH *)tmp2;
        end = &M731_LIST(lbl_1_bss_68);
        i = 0;
        right = (fn_1_24074() & 1) == 0;
        y = fn_1_24158(300.0f, 540.0f);
        while ((LNODE *)p != end) {
            LNODE *volatile next;

            if (p->idle != 0) {
                fn_1_33A0(p, right, i, y);
                i++;
                if (i > 2) {
                    break;
                }
            }
            next = p->node.next;
            p = (M731FISH *)next;
        }
    }
    return 1;
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_33A0(M731FISH *p, u8 right, s32 no, f32 y)
{
    p->idle = 0;
    if (right != 0) {
        p->right = 1;
        p->pos.x = -1200.0f;
        p->wait = no * fn_1_4674(2.0f);
        fn_1_F798(0x5F1);
    } else {
        p->right = 0;
        p->pos.x = 1200.0f;
        p->wait = no * fn_1_4674(2.0f);
        fn_1_F798(0x5F2);
    }
    p->pos.y = y - 100.0f * (2.5f * no);
    p->pos.z = 0.0f;
    p->vel.x = p->vel.y = p->vel.z = 0.0f;
    p->state = 0;
}
#pragma auto_inline reset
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
#pragma dont_inline off
#pragma auto_inline off
void fn_1_35D8(M731FISH *p)
{
    M731FISH *q;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    if (p->idle != 0) {
        return;
    }
    tmp = M731_LIST(lbl_1_bss_68).next;
    tmp2 = tmp;
    q = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_68);
    while ((LNODE *)q != end) {
        LNODE *next;

        if (p != q && q->idle == 0) {
            f64 dx = q->pos.x - p->pos.x;
            f64 dy = q->pos.y - p->pos.y;
            f64 d = sqrt(dx * dx + dy * dy);

            if (!(d > 100.0 || 0.0 == d)) {
                f64 ux = 100.0 * dx / d;
                f64 uy = 100.0 * dy / d;
                f64 mx = 0.5 * (q->pos.x + p->pos.x);
                f64 my = 0.5 * (q->pos.y + p->pos.y);

                ux *= 0.5;
                uy *= 0.5;
                p->pos.x = mx - ux;
                p->pos.y = my - uy;
                q->pos.x = mx + ux;
                q->pos.y = my + uy;
                if (p->pos.y > 840.0) {
                    p->pos.y = 840.0f;
                }
                if (q->pos.y > 840.0) {
                    q->pos.y = 840.0f;
                }
            }
        }
        next = q->node.next;
        q = (M731FISH *)next;
    }
    fn_1_8F00(&p->pos);
    fn_1_E01C(&p->pos);
    if (p->pos.y > 840.0) {
        p->pos.y = 840.0f;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset
#undef lbl_1_bss_68

#pragma dont_inline off
static void fn_1_20BE8_39F4(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}
#pragma dont_inline off
#pragma auto_inline off
void fn_1_39F4(M731FISH *p, s32 no, u8 once)
{
    s16 id = M731_ModelId(&p->model);
    s16 *m = fn_1_4068(&p->motions, no);
    s16 mot = *m;

    if (p->motNo != no) {
        s32 attr;

        Hu3DModelAttrReset(id, 0x40000002);
        if (once == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(id, mot, 0.0f, 8.0f, attr);
        p->motNo = no;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_3AB0(M731FISH *p)
{
    if (p->idle != 0) {
        fn_1_20A60(&p->model, 1);
        return;
    }
    if (--p->wait > 0) {
        return;
    }
    fn_1_20A98(&p->model, 1);
    if (lbl_1_bss_74 == 0) {
        lbl_1_bss_70 = 100.0f / fn_1_4674(1.0f);
        lbl_1_bss_74 = 1;
    }
    switch (p->state) {
        case 0:
            p->vel.y = 6.0 * lbl_1_bss_70;
            p->state = 1;
        case 1:
            p->vel.y -= 0.1f * lbl_1_bss_70;
            if (p->vel.y < 0.0f) {
                p->vel.y = -1.0 * lbl_1_bss_70;
                p->state = 2;
                p->rest = 0;
            }
            M731_FishMotion(p, 1, 0);
            break;
        case 2:
            p->rest++;
            if (p->rest > fn_1_4674(3.0f)) {
                p->state = 0;
            }
            M731_FishMotion(p, 0, 0);
            break;
    }
    p->pos.y += p->vel.y;
    if (p->vel.y > 0.0f) {
        p->vel.x = p->vel.y;
    } else {
        p->vel.x = -p->vel.y;
    }
    if (p->right != 0) {
        p->pos.x += p->vel.x;
        if (p->pos.x > 1000.0f) {
            p->idle = 1;
        }
    } else {
        p->pos.x -= p->vel.x;
        if (p->pos.x < -1000.0f) {
            p->idle = 1;
        }
    }
    if (p->pos.y > 840.0) {
        p->pos.y = 840.0f;
    }
    fn_1_B71C(&p->pos, 30.0f);
    p->time++;
}
#pragma auto_inline reset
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
void fn_1_40E0(M784S16VEC *vec, u16 *pos, u32 n, u16 *volatile val)
{
    u16 *old;
    u32 cap;
    u16 *vl;
    u16 *end;
    s32 idx;
    u32 max;
    u16 *dst;
    u16 *fill;
    u32 k;
    u32 kk;
    u16 *mdst;
    u32 elemsAfter;
    volatile u32 newCount;
    u16 **volatile apd;
    M784S16VEC *volatile av;
    u16 *volatile ap2;
    u16 *volatile ap;
    u16 *volatile nd;
    u16 *volatile oldEnd;
    u16 *volatile nd2;
    volatile s32 c1v;
    volatile s32 c1;
    volatile s32 c2;

    if (n == 0) {
        return;
    }
    {
        M784S16VEC *volatile vt = vec;
        volatile u32 m1 = 0x7FFFFFFF;
        volatile u32 m2 = m1;
        volatile u32 m3 = m2;

        max = m3;
    }
    if (n > max || (u32)vec->count > max - n) {
        fprintf(&__files[2], lbl_1_data_F6);
        fn_800F6464();
    }
    {
        M784S16VEC *volatile cv = vec;
        volatile u32 vcap = cv->unk0;

        if (vec->count + n <= vcap) {
            {
                u16 **volatile epd = &vec->data;
                u16 *volatile ev = *epd + vec->count;

                end = ev;
            }
            elemsAfter = end - pos;
            vl = val;
            if (end - (elemsAfter - n) <= vl && vl < end) {
                vl += n;
            }
            if (elemsAfter != 0) {
                mdst = end + n;
                c1v = end - pos;
                mdst = mdst - c1v;
                memmove(mdst, pos, c1v * 2);
            }
            k = n;
            dst = pos;
            while (k != 0) {
                *dst = (u16)*vl; /* MATCH HACK */
                dst++;
                k--;
            }
            vec->count += n;
            return;
        }
    }
    {
        u16 **volatile bpd = &vec->data;
        u16 *volatile bv = *bpd;

        idx = pos - bv;
    }
    {
        u16 **volatile opd = &vec->data;

        old = *opd;
    }
    newCount = vec->count + n;
    {
        M784S16VEC *volatile ca = vec;
        M784S16VEC *volatile cb;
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
        M784S16VEC *volatile av0 = vec;

        av = av0;
    }
    ap = fn_1_1383C(cap * 2);
    if (ap == 0) {
        fprintf(&__files[2], lbl_1_data_113);
        fn_800F6464();
    }
    ap2 = ap;
    *apd = ap2;
    kk = n;
    {
        u16 **volatile fpd = &vec->data;

        fill = *fpd + idx;
    }
    while (kk != 0) {
        *fill = (u16)*val; /* MATCH HACK */
        fill++;
        kk--;
    }
    if (old != 0) {
        {
            u16 **volatile pd = &vec->data;

            nd = *pd;
        }
        c1 = (old + idx) - old;
        memcpy(nd, old, c1 * 2);
        {
            u16 **volatile pd2 = &vec->data;

            nd2 = *pd2 + idx + n;
        }
        oldEnd = old + vec->count;
        c2 = oldEnd - (old + idx);
        memcpy(nd2, old + idx, c2 * 2);
        fn_1_1393C(old);
    }
    vec->count = newCount;
    {
        M784S16VEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

#pragma dont_inline reset
#define lbl_1_bss_68 (*(f32 *)lbl_1_bss_68)
extern char lbl_1_data_12D[];
/* std::vector<s16>::reserve(n). */
void fn_1_4490(M784S16VEC *v, u32 n)
{
    M784S16VEC *volatile al;
    u32 volatile max1;
    u32 volatile max2;
    M784S16VEC *volatile al0;
    u16 *old;
    u16 **pd2;
    u16 *nbuf;
    M784S16VEC *v2;
    u16 **pd;
    u16 **pd3;
    M784S16VEC *v3;
    u16 *nb2;
    u16 *end;
    u16 *nb;
    s32 cnt;
    M784S16VEC *v1;
    u32 max0;

    v2 = v;
    if (n > (u32)v2->unk0) {
        v1 = v;
        max0 = 0x7FFFFFFF;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], "vector::reserve length error\n");
            fn_800F6464();
        }
        pd = &v->data;
        old = *pd;
        pd2 = &v->data;
        al0 = v;
        al = al0;
        nbuf = fn_1_1383C(n * sizeof(u16));
        if (nbuf == 0) {
            fprintf(&__files[2], "Memory allocation failure");
            fn_800F6464();
        }
        nb2 = nbuf;
        *pd2 = nb2;
        if (old != 0) {
            pd3 = &v->data;
            nb = *pd3;
            end = old + v->count;
            cnt = end - old;
            memcpy(nb, old, cnt * sizeof(u16));
            fn_1_1393C(old);
        }
        v3 = v;
        v3->unk0 = n;
        (void)v1; /* MATCH HACK */
    }
}

#pragma dont_inline on
void fn_1_45B8(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_50 = fn_1_28D4(2);
    lbl_1_bss_54 = (s32)fn_1_2208(3.5);
    lbl_1_bss_58 = (s32)fn_1_2208(3.5);
    l = &M731_LIST(lbl_1_bss_68);
    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_4688, (void **)&lbl_1_bss_5C);
}
#pragma dont_inline reset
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
#pragma dont_inline on
M731FISH *fn_1_4AF0(M731FISH *p, s16 del)
{
    if (p != 0) {
        if (&p->model != 0) {
            if (&p->model != 0) {
                fn_1_20A18(&p->model, -1);
            }
        }
        if (&p->motions != 0) {
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    u16 *const *q = (u16 *const *)&p->motions.data;

                    if (*q != 0) {
                        u16 **q2 = (u16 **)&p->motions.data;
                        u16 *d = *q2;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (p != 0) {
            fn_1_1EC74((LNODE *)p, 0);
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_4C68(void)
{
    while (!M731_ListEmpty(&M731_LIST(lbl_1_bss_90))) {
        u16 *const *q;
        u16 **q2;
        u16 *d;
        LNODE *tmp = M731_LIST(lbl_1_bss_90).prev;
        LNODE *tmp2 = tmp;
        M731FISH *p = (M731FISH *)tmp2;

        if (p != 0) {
            if (&p->model != 0) {
                if (&p->model != 0) {
                    fn_1_20A18(&p->model, -1);
                }
            }
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    if (&p->motions != 0) {
                        q = (u16 *const *)&p->motions.data;

                        if (*q != 0) {
                            q2 = (u16 **)&p->motions.data;
                            d = *q2;

                            fn_1_1393C(d);
                        }
                    }
                }
            }
            if (p != 0) {
                fn_1_1EC74((LNODE *)p, 0);
            }
            fn_1_1393C(p);
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

void fn_1_4D88(void){
    fn_1_566C(&M731_LIST(lbl_1_bss_90), fn_1_4DB8);
}

void fn_1_4DB8(M784MARK *thisP){
    fn_1_51FC(thisP);
}

#pragma dont_inline off
#pragma auto_inline off
u8 fn_1_4DE0(Vec *pos, Vec *out)
{
    M731FISH *p;
    u8 found;
    f64 best;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = M731_LIST(lbl_1_bss_90).next;
    tmp2 = tmp;
    p = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_90);
    found = 0;
    best = 980000.0;
    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->idle == 0) {
            f64 dx = p->pos.x - pos->x;
            f64 dy = p->pos.y - pos->y;

            if ((dy < 0.0 ? -dy : dy) < 200.0) {
                f64 d = dx * dx + dy * dy;

                if (best > d) {
                    best = d;
                    out->x = p->pos.x;
                    out->y = p->pos.y;
                    out->z = p->pos.z;
                    found = 1;
                }
            }
        }
        next = p->node.next;
        p = (M731FISH *)next;
    }
    return found;
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_4F88(M731FISH *p, s32 no, u8 once)
{
    s16 id = M731_ModelId(&p->model);
    s16 *m = fn_1_4068(&p->motions, no);
    s16 mot = *m;

    if (p->motNo != no) {
        s32 attr;

        Hu3DModelAttrReset(id, 0x40000002);
        if (once == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(id, mot, 0.0f, 8.0f, attr);
        p->motNo = no;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#define lbl_1_bss_90 (*(LNODE *)lbl_1_bss_90)
#pragma dont_inline on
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
#pragma dont_inline reset
#undef lbl_1_bss_90

#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_50C0(M731FISH *p)
{
    Vec v;

    p->idle = 0;
    if (fn_1_24074() & 1) {
        p->right = 1;
        p->pos.x = -1200.0f;
        fn_1_F798(0x5F3);
    } else {
        p->right = 0;
        p->pos.x = 1200.0f;
        fn_1_F798(0x5F4);
    }
    if (fn_1_B404(&v) && (fn_1_24074() & 7) == 0) {
        p->pos.y = v.y;
    } else {
        p->pos.y = fn_1_24158(0.0f, 840.0f);
    }
    p->pos.z = 0.0f;
    p->ofs.x = p->ofs.y = p->ofs.z = 0.0f;
    p->vel.y = p->vel.z = 0.0f;
    p->wait = 0;
    p->vel.x = 500.0f / fn_1_4674(1.0f);
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_51FC(M731FISH *p)
{
    s16 id;
    s16 *m;
    s16 mot;
    s16 id2;

    if (p->idle != 0) {
        fn_1_20A60(&p->model, 1);
        return;
    }
    fn_1_20A98(&p->model, 1);
    p->vel.x += 10.0f / fn_1_4674(2.0f);
    if (p->right != 0) {
        p->pos.x += p->vel.x;
        if (p->pos.x > 1200.0f) {
            p->idle = 1;
        }
        p->rot.y = 90.0f;
    } else {
        p->pos.x -= p->vel.x;
        if (p->pos.x < -1200.0f) {
            p->idle = 1;
        }
        p->rot.y = -90.0f;
    }
    if (fn_1_1F8A0() == 2) {
        Vec v;

        fn_1_B71C(&p->pos, 50.0f);
        v.x = p->pos.x;
        v.y = p->pos.y;
        v.z = p->pos.z;
        v.x += 100.0f;
        fn_1_B71C(&v, 50.0f);
        v.x -= 200.0f;
        fn_1_B71C(&v, 50.0f);
    } else {
        p->pos.z -= 100.0f / fn_1_4674(1.0f);
        if (p->pos.z < -50.0f) {
            p->pos.z = -50.0f;
        }
    }
    id2 = p->model.model;
    id = id2;
    m = fn_1_4068(&p->motions, 1);
    mot = *m;
    if (p->motNo != 1) {
        Hu3DModelAttrReset(id, 0x40000002);
        Hu3DMotionShiftSet(id, mot, 0.0f, 8.0f, 0x40000001);
        p->motNo = 1;
    }
    if ((fn_1_24074() & 1) == 0) {
        fn_1_9F0(&p->pos, 3);
    }
    fn_1_20C10(&p->model, &p->rot);
    fn_1_20B80(&p->model, &p->pos);
    p->state++;
}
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
#pragma dont_inline on
void fn_1_555C(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_78 = 120;
    lbl_1_bss_7C = (s32)fn_1_2208(3.5);
    lbl_1_bss_80 = (s32)fn_1_2208(3.5);
    l = &M731_LIST(lbl_1_bss_90);
    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_5614, (void **)&lbl_1_bss_84);
}
#pragma dont_inline reset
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
#pragma dont_inline on
M731DROPPER *fn_1_5A04(M731DROPPER *p, s16 del)
{
    if (p != 0) {
        if (&p->model != 0) {
            if (&p->model != 0) {
                fn_1_20A18(&p->model, -1);
            }
        }
        if (&p->motions != 0) {
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    u16 *const *q = (u16 *const *)&p->motions.data;

                    if (*q != 0) {
                        u16 **q2 = (u16 **)&p->motions.data;
                        u16 *d = *q2;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (p != 0) {
            fn_1_1EC74((LNODE *)p, 0);
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_5B7C(void)
{
    while (!M731_ListEmpty(&M731_LIST(lbl_1_bss_B0))) {
        u16 *const *q;
        u16 **q2;
        u16 *d;
        LNODE *tmp = M731_LIST(lbl_1_bss_B0).prev;
        LNODE *tmp2 = tmp;
        M731DROPPER *p = (M731DROPPER *)tmp2;

        if (p != 0) {
            if (&p->model != 0) {
                if (&p->model != 0) {
                    fn_1_20A18(&p->model, -1);
                }
            }
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    if (&p->motions != 0) {
                        q = (u16 *const *)&p->motions.data;

                        if (*q != 0) {
                            q2 = (u16 **)&p->motions.data;
                            d = *q2;

                            fn_1_1393C(d);
                        }
                    }
                }
            }
            if (p != 0) {
                fn_1_1EC74((LNODE *)p, 0);
            }
            fn_1_1393C(p);
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

void fn_1_5C9C(void){
    fn_1_6734(&M731_LIST(lbl_1_bss_B0), fn_1_5CCC);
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
#pragma dont_inline off
#pragma auto_inline off
void fn_1_5D34(M731DROPPER *p, s32 no, u8 once)
{
    s16 id = M731_ModelId(&p->model);
    s16 *m = fn_1_4068(&p->motions, no);
    s16 mot = *m;

    if (p->motNo != no) {
        s32 attr;

        Hu3DModelAttrReset(id, 0x40000002);
        if (once == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(id, mot, 0.0f, 8.0f, attr);
        p->motNo = no;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#define lbl_1_bss_B0 (*(LNODE *)lbl_1_bss_B0)
#pragma dont_inline on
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
#pragma dont_inline reset
#undef lbl_1_bss_B0

#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_5E6C(M731DROPPER *p)
{
    p->idle = 0;
    p->pos.x = fn_1_24158(800.0f, 1500.0f);
    if ((fn_1_24074() & 1) == 0) {
        p->pos.x = -p->pos.x;
    }
    p->pos.z = -50.0f;
    p->pos.y = 1500.0f;
    p->state = 0;
    fn_1_1049C(1, 0x343, &p->pos);
    p->vel.x = 0.0f;
    p->vel.y = 0.0f;
    p->vel.z = 0.0f;
    if (p->pos.x > 0.0f) {
        p->vel.x = -500.0f / fn_1_4674(1.0f);
    } else {
        p->vel.x = 500.0f / fn_1_4674(1.0f);
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_5FA4(M731DROPPER *p)
{
    f32 speed;

    if (p->idle != 0) {
        fn_1_20A60(&p->model, 1);
        return;
    }
    fn_1_20A98(&p->model, 1);
    if (fn_1_1F8A0() != 2) {
        p->state = 7;
    }
    switch (p->state) {
        case 0:
            p->vel.y = (880.0 - p->pos.y) / fn_1_4674(0.25f);
            p->pos.y += p->vel.y;
            speed = p->vel.y;
            if ((speed < 0.0f ? -speed : speed) < 1.0f) {
                p->state = 1;
                p->time = 0;
                p->fired = 0;
            }
            M731_FishMotion((M731FISH *)p, 0, 0);
            break;
        case 1:
        case 3:
        case 5:
            p->time++;
            if (p->time > 0.5833333f * fn_1_4674(1.0f) && p->fired == 0) {
                Vec a;
                Vec b;
                Vec pos;
                void *mgr;
                void *volatile mgr2;

                p->fired = 1;
                fn_1_21F38(&p->model);
                fn_1_218C4(&p->model, lbl_1_data_1E4, &a);
                fn_1_218C4(&p->model, lbl_1_data_1E9, &b);
                pos.x = 0.5f * (a.x + b.x);
                pos.y = 0.5f * (a.y + b.y);
                pos.z = 50.0 + 0.5f * (a.z + b.z);
                if (lbl_1_bss_B8 == 0) {
                    lbl_1_data_1D8.y = 0.27240694444444447 * fn_1_4674(0.5f);
                    lbl_1_bss_B8 = 1;
                }
                fn_1_1049C(1, 0x5F6, &pos);
                mgr = lbl_1_bss_28;
                mgr2 = mgr;
                fn_1_8A84(mgr2, &pos, &lbl_1_data_1D8);
            }
            if (p->time > fn_1_2208(0.66)) {
                p->time = 0;
                p->state++;
            }
            M731_FishMotion((M731FISH *)p, 1, 1);
            break;
        case 2:
        case 4:
        case 6:
            if (fn_1_4674(0.15f) < ++p->time) {
                p->state++;
                p->time = 0;
                p->fired = 0;
            }
            M731_FishMotion((M731FISH *)p, 0, 0);
            break;
        case 7:
            p->vel.y += 100.0f / fn_1_4674(1.0f);
            p->pos.y += p->vel.y;
            if (p->pos.y > 1500.0f) {
                p->state = -1;
                p->idle = 1;
            }
            M731_FishMotion((M731FISH *)p, 0, 0);
            break;
    }
    p->pos.x += p->vel.x;
    fn_1_20C10(&p->model, &p->rot);
    fn_1_20B80(&p->model, &p->pos);
}
#pragma auto_inline reset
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
M731WATCHER *fn_1_6B58(M731WATCHER *p, M784MODELREC *src, Vec *pos);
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

#pragma dont_inline on
M731WATCHERS *fn_1_69F0(M731WATCHERS *p, s16 del)
{
    if (p != 0) {
        p->vtbl = lbl_1_data_2D4;
        fn_1_6E20();
        if (&p->model != 0) {
            if (&p->model != 0) {
                fn_1_20A18(&p->model, -1);
            }
        }
        if (&p->motions != 0) {
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    u16 *const *q = (u16 *const *)&p->motions.data;

                    if (*q != 0) {
                        u16 **q2 = (u16 **)&p->motions.data;
                        u16 *d = *q2;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&p->motions != 0) {
            lbl_1_bss_24 = 0;
        }
        if (p != 0) {
            p->vtbl = lbl_1_data_C4;
            if (p != 0) {
                fn_1_1EC74((LNODE *)p, 0);
            }
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}
#pragma dont_inline reset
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

#pragma dont_inline off
#pragma auto_inline off
M731WATCHER *fn_1_6B58(M731WATCHER *p, M784MODELREC *src, Vec *pos)
{
    LNODE *n = &p->node;
    s16 id;

    fn_1_1EC68(n);
    fn_1_208B4(&p->model, src);
    p->pos = *pos;
    p->time = 0;
    fn_1_1ED2C(p, &lbl_1_bss_CC);
    p->motNo = -1;
    id = M731_ModelId(&p->model);
    Hu3DModelAttrReset(id, 1);
    Hu3DModelAttrSet(id, 0x4000);
    Hu3DModelLayerSet(id, 0);
    Hu3DModelScaleSet(id, 1.2f, 1.2f, 1.2f);
    p->wait = fn_1_4674(fn_1_240F8()) + fn_1_28D4(1);
    fn_1_7038(p, 0, 0);
    M731_SET_STATE(p->state, lbl_1_data_298);
    return p;
}
#pragma auto_inline reset
#pragma dont_inline reset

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
#pragma dont_inline on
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
    fn_1_769C(&lbl_1_bss_CC, fn_1_6F3C);
}

#pragma dont_inline on
#pragma dont_inline on
void fn_1_6F3C(register M731WATCHER *p)
{
    asm {
        mr r3, p
        addi r12, p, 0x8
        bl fn_1_137C8
        nop
    }
    fn_1_6F88(p);
    p->time++;
}
#pragma dont_inline reset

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
#pragma dont_inline off
#pragma auto_inline off
void fn_1_7038(M731WATCHER *p, s32 no, u8 once)
{
    s16 id;
    s16 *m;
    M731WATCHERMGR *mgr;
    s16 mot;
    M731WATCHERMGR *t;
    M731WATCHERMGR *t2;

    t = *(M731WATCHERMGR **)lbl_1_bss_24;
    t2 = t;
    mgr = t2;
    id = M731_ModelId(&p->model);
    m = fn_1_4068(&mgr->motions, no);
    mot = *m;

    if (fn_1_21D64(&p->model) || p->motNo != no) {
        s32 attr;

        Hu3DModelAttrReset(id, 0x40000002);
        if (once == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(id, mot, 0.0f, 8.0f, attr);
        p->motNo = no;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_711C(M731WATCHER *p)
{
    p->count = 0;
    M731_WatcherMotion(p, 1, 1);
    M731_SET_STATE(p->state, lbl_1_data_2A4);
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_7228(M731WATCHER *p)
{
    s32 phase = fn_1_1F8A0();

    if (phase == 3) {
        M731_SET_STATE(p->state, lbl_1_data_2B0);
    } else {
        M731_WatcherMotion(p, 0, 0);
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_7344(M731WATCHER *p)
{
    s32 phase = fn_1_1F8A0();

    if (phase == 3) {
        M731_SET_STATE(p->state, lbl_1_data_2BC);
    } else if (fn_1_21D64(&p->model)) {
        if (++p->count >= 3) {
            M731_SET_STATE(p->state, lbl_1_data_2C8);
        } else {
            M731_WatcherMotion(p, 1, 1);
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_74C0(M731WATCHER *p)
{
    M731_WatcherMotion(p, 2, 0);
}
#pragma auto_inline reset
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

void fn_1_77BC(void)
{
    lbl_1_bss_D8 = fn_1_28D4(2);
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
#pragma dont_inline off
#pragma auto_inline off
void fn_1_79FC(M731CAMERA *p, s32 phase)
{
    switch (phase) {
        case 0:
            fn_1_7B78(p);
            break;
        case 1:
            p->phase &= ~(1L << phase);
            break;
        case 2:
            M731_SET_STATE(p->state, lbl_1_data_36C);
            p->phase &= ~(1L << phase);
            break;
        case 3:
            M731_SET_STATE(p->state, lbl_1_data_378);
            break;
        case 4:
            p->phase &= ~(1L << phase);
            break;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset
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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_7BE4(M731CAMERA *p)
{
    fn_1_144DC(p->look, 1);
    if (!(u8)fn_1_16D68(p->motion)) {
        p->phase &= ~1;
        M731_SET_STATE(p->state, *(M784DELEGATE *)&lbl_1_data_390);
    }
}
#pragma auto_inline reset
#pragma dont_inline reset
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
#pragma dont_inline on
void fn_1_7C74(M731CAMERA *p)
{
    p->phase &= ~8;
    M731_SET_STATE(p->state, lbl_1_data_39C);
}
#pragma dont_inline reset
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
#pragma dont_inline off
#pragma auto_inline off
M731SEA *fn_1_7D20(M731SEA *p)
{
    M731SEA *b = p;
    LNODE *n = &b->node;
    M731SEA *self;
    M731SEA **data;

    fn_1_1EC68(n);
    b->vtbl = lbl_1_data_C4;
    b->phase = 0;
    fn_1_1ED2C(b, &M731_LIST(lbl_1_bss_1AC));
    self = (M731SEA *)&p->model;
    if (self != 0) {
        self = (M731SEA *)((u8 *)self - 0x10);
    }
    lbl_1_bss_3C = self;
    p->vtbl = lbl_1_data_3C0;
    fn_1_205B4(&p->model, 0x6D0000);
    fn_1_20DF4(&p->model, 1);
    fn_1_20F18(&p->model, 0);
    fn_1_20A60(&p->model, 0x40000040);
    p->line = Hu3DHookFuncCreate(fn_1_81FC);
    Hu3DModelLayerSet(p->line, 6);
    Hu3DModelCameraSet(p->line, 1);
    Hu3DModelPosSet(p->line, 0.0f, 0.0f, 0.0f);
    {
        HU3D_MODEL *m = &Hu3DData[p->line];

        m->hookData = p;
    }
    fn_1_809C(p);
    Hu3DZClearLayerSet(2);
    Hu3DZClearLayerSet(3);
    Hu3DZClearLayerSet(4);
    return p;
}
#pragma auto_inline reset
#pragma dont_inline reset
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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_7F3C(M731SEA *p)
{
    s32 i;
    s32 j;
    s32 x;
    s32 z;
    u32 ph;
    u32 ph2;

    for (i = 0; i < 16; i++) {
        ph = p->phaseZ[i];
        for (x = 0; x < 128; x++) {
            p->height[i][x] = 850.0 + p->wave[ph & 0xFFF];
            ph += 0x100;
        }
        p->phaseZ[i] += 0x20;
    }
    for (j = 0; j < 128; j++) {
        ph2 = p->phaseX[j];
        for (z = 0; z < 16; z++) {
            p->height[z][j] += p->wave[ph2 & 0xFFF] / 2.0f;
            ph2 += 0x80;
        }
        p->phaseX[j] += 0x20;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_809C(M731SEA *p)
{
    s32 i;
    s32 j;
    s32 k;

    for (j = 0; j < 128; j++) {
        p->phaseX[j] = fn_1_24074() & 0xFFF;
    }
    for (k = 0; k < 16; k++) {
        p->phaseZ[k] = fn_1_24074() & 0xFFF;
    }
    for (i = 0; i < 4096; i++) {
        f32 ang = 360.0f * i / 4096.0 - 180.0;

        p->wave[i] = 100.0 * (0.05f * sin(M_PI * ang / 180.0));
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

void fn_1_81FC(HU3D_MODEL *model, Mtx *volatile mtx){
    void *hook;

    Hu3DModelObjDrawInit();
    hook = model->hookData;
    fn_1_8244(hook, mtx);
}

#pragma dont_inline on
void fn_1_8244(M731SEA *p, Mtx *mtx)
{
    fn_1_8274(p, mtx);
}
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_8274(M731SEA *p, Mtx *mtx)
{
    f32 x;
    f32 z;
    s32 i;
    s32 j;

    GXLoadPosMtxImm(*mtx, GX_PNMTX0);
    GXSetZCompLoc(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetNumTevStages(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    GXSetNumChans(1);
    GXSetNumTexGens(0);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD_NULL, GX_TEXMAP_NULL, GX_COLOR0A0);
    GXSetTevOp(GX_TEVSTAGE0, GX_PASSCLR);
    GXSetCullMode(GX_CULL_NONE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_CLEAR);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
    z = -1350.0f;
    z += 1500.0;
    x = -1270.0f;
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 256);
    for (i = 0; i < 128; i++) {
        GXPosition3f32(x, p->height[15][i], z);
        GXColor4u8(255, 255, 255, 192);
        GXPosition3f32(x, p->height[15][i] - 20.0, z);
        GXColor4u8(128, 192, 255, 64);
        x += 20.0f;
    }
    x = -1270.0f;
    GXBegin(GX_TRIANGLESTRIP, GX_VTXFMT0, 256);
    for (j = 0; j < 128; j++) {
        GXPosition3f32(x, p->height[15][j] - 20.0, z);
        GXColor4u8(128, 192, 255, 64);
        GXPosition3f32(x, -500.0f, z);
        GXColor4u8(0, 0, 255, 32);
        x += 20.0f;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
M731MIC *fn_1_8680(M731MIC *p, s32 player, s32 padNo)
{
    char *path;

    lbl_1_bss_E8 = p;
    fn_1_1C5C8(p, 0);
    p->vtbl = lbl_1_data_3EC;
    p->padNo = padNo;
    p->word = -1;
    HuMCInit(0);
    path = lbl_1_data_3D8;
    p->context = HuMCContextCreate(path);
    HuMCSessionSet(player);
    HuMCSelWinCreate(-10000.0f, -10002.0f);
    HuMCSelWinItemSet(0x2D0015, 4, padNo);
    return p;
}
#pragma auto_inline reset
#pragma dont_inline reset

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
#pragma dont_inline off
#pragma auto_inline off
void fn_1_87CC(M731MIC *p)
{
    extern void fn_1_8844(MCResponse_s *response);

    HuMCListenerCreate(p->context, fn_1_8844, p->padNo);
}
#pragma auto_inline reset
#pragma dont_inline reset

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
#pragma dont_inline off
#pragma auto_inline off
M731SPLASH *fn_1_8904(M731SPLASH *p)
{
    M731SPLASH *b = p;
    LNODE *n = (LNODE *)b;
    M731SPLASH *self;

    fn_1_1EC68(n);
    b->vtbl = lbl_1_data_C4;
    b->type = 0;
    fn_1_1ED2C(b, lbl_1_bss_1AC);
    self = (M731SPLASH *)&p->model;
    if (self != 0) {
        self = (M731SPLASH *)((u8 *)self - 0x10);
    }
    lbl_1_bss_28 = self;
    p->vtbl = lbl_1_data_418;
    fn_1_205B4(&p->model, 0x6D000A);
    fn_1_20A60(&p->model, 1);
    return p;
}
#pragma auto_inline reset
#pragma dont_inline reset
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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_8A84(M731SPLASH *stage, Vec *pos, Vec *vel)
{
    M731SHOT *shot = fn_1_1383C(sizeof(M731SHOT));

    if (shot != 0) {
        shot = fn_1_8B2C(shot, &stage->model, pos, vel);
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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
#pragma dont_inline off
#pragma auto_inline off
M731SHOT *fn_1_8B2C(M731SHOT *p, M784MODELREC *src, Vec *pos, Vec *vel)
{
    LNODE *n = &p->node;

    fn_1_1EC68(n);
    p->active = 1;
    p->dead = 0;
    p->pos = *pos;
    p->vel = *vel;
    p->time = 0;
    p->scale = 0.0f;
    fn_1_208B4(&p->model, src);
    fn_1_1ED2C(p, &lbl_1_bss_FC);
    fn_1_20DF4(&p->model, 2);
    fn_1_20A60(&p->model, 0x4000);
    fn_1_20A98(&p->model, 1);
    p->rot.x = 0.0f;
    p->rot.y = 0.0f;
    p->rot.z = 0.0f;
    fn_1_928C(p);
    M731_SET_STATE(p->state, lbl_1_data_400);
    return p;
}
#pragma auto_inline reset
#pragma dont_inline reset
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
    fn_1_95D0(&lbl_1_bss_FC, fn_1_91E8);
}

#pragma dont_inline off
#pragma auto_inline off
u8 fn_1_8E04(Vec *pos, Vec *out)
{
    M731SHOT *p;
    u8 found;
    f64 best;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = lbl_1_bss_FC.next;
    tmp2 = tmp;
    p = (M731SHOT *)tmp2;
    end = &lbl_1_bss_FC;
    found = 0;
    best = 80000.0;
    while ((LNODE *)p != end) {
        LNODE *next;

        f64 dx = p->pos.x - pos->x;
        f64 dy = p->pos.y - pos->y;
        f64 d = dx * dx + dy * dy;

        if (best > d) {
            best = d;
            out->x = p->pos.x;
            out->y = p->pos.y;
            out->z = p->pos.z;
            found = 1;
        }
        next = p->node.next;
        p = (M731SHOT *)next;
    }
    return found;
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma dont_inline off
#pragma auto_inline off
void fn_1_8F00(Vec *pos)
{
    M731SHOT *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    tmp = lbl_1_bss_FC.next;
    tmp2 = tmp;
    p = (M731SHOT *)tmp2;
    end = &lbl_1_bss_FC;

    while ((LNODE *)p != end) {
        LNODE *next;
        f64 dx = pos->x - p->pos.x;
        f64 dy = pos->y - p->pos.y;
        f64 d = sqrt(dx * dx + dy * dy);

        if (!(d > 100.0 || 0.0 == d)) {
            f64 ux = 100.0 * dx / d;
            f64 uy = 100.0 * dy / d;

            pos->x = ux + p->pos.x;
            pos->y = uy + p->pos.y;
        }
        next = p->node.next;
        p = (M731SHOT *)next;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline on
void fn_1_92D8(M731SHOT *p)
{
    f32 old;
    f32 surface;

    p->vel.y -= 0.27240694444444447;
    old = p->pos.y;
    if (p->pos.y < 850.0) {
        p->vel.y -= 0.05 * p->vel.y;
    }
    PSVECAdd(&p->pos, &p->vel, &p->pos);
    surface = 950.0f;
    if (old > surface && p->pos.y <= surface) {
        Vec v = lbl_1_rodata_4C8;

        v.x = p->pos.x;
        v.z = p->pos.z;
        fn_1_1049C(1, 0x5EE, &v);
        fn_1_15BC(&v);
    }
    if (old > 850.0 && p->pos.y <= 850.0) {
        p->vel.y *= 0.1;
    }
    if (p->pos.y > 0.0f) {
        fn_1_9F0(&p->pos, 1);
    }
    fn_1_B71C(&p->pos, 30.0f);
    p->scale = 0.5 + p->time / fn_1_2208(0.1);
    if (p->scale > 1.0f) {
        p->scale = 1.0f;
    }
    if (p->pos.y < -500.0f) {
        p->dead = 1;
    }
}
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
M731CALLER *fn_1_97E4(M731CALLER *p, s32 player)
{
    M784NODE *obj;
    LNODE *n = &p->node;

    fn_1_1EC68(n);
    fn_1_23154(&p->player, player);
    fn_1_207A0(&p->model, fn_1_231C4(&p->player), 1);
    fn_1_205B4(&p->ring, 0x6D0013);
    p->wait = 0;
    p->time = 0;
    p->calls = 0;
    M731_MotionsInit(&p->motions);
    fn_1_1ED2C(p, &lbl_1_bss_120);
    p->motNo = -1;
    p->motions.count = 0;
    fn_1_4490(&p->motions, 4);
    fn_1_9BB8(p, 0xB00000);
    fn_1_9BB8(p, 0xAA007B);
    fn_1_9BB8(p, 0xB0001F);
    fn_1_9BB8(p, 0xAA0031);
    CharMotionDataClose((s16)fn_1_231C4(&p->player));
    p->pos.x = 965.0f;
    p->pos.y = 1006.0f;
    p->pos.z = -831.0f;
    fn_1_20DF4(&p->model, 1);
    fn_1_20E2C(&p->model, 1);
    fn_1_20B80(&p->model, &p->pos);
    fn_1_20D74(&p->model, 1.2f);
    fn_1_20DF4(&p->ring, 1);
    fn_1_20E2C(&p->ring, 1);
    fn_1_20A98(&p->ring, 0x40000001);
    fn_1_20A98(&p->ring, 0x40000040);
    fn_1_20A60(&p->ring, 0x40000002);
    fn_1_20A60(&p->ring, 0x40000080);
    obj = fn_1_2108C(&p->ring, lbl_1_data_43C);
    *(f32 *)((u8 *)obj + 0x20) = lbl_1_rodata_520[fn_1_231C4(&p->player)];
    fn_1_20B80(&p->ring, &lbl_1_rodata_55C);
    fn_1_20D74(&p->ring, 1.2f);
    fn_1_20C10(&p->ring, &lbl_1_rodata_568);
    if (!(u8)fn_1_231FC(&p->player)) {
        M731MIC *mic = fn_1_1383C(sizeof(M731MIC));

        if (mic != 0) {
            s32 pl = p->player;

            mic = fn_1_8680(mic, pl, fn_1_2315C(&p->player));
        }
    }
    M731_SET_STATE(p->state, lbl_1_data_430);
    return p;
}
#pragma auto_inline reset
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
#pragma dont_inline on
void fn_1_9CA4(void)
{
    M731CALLER *p;
    M731MIC *mic;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    M731MIC *t;

    tmp = lbl_1_bss_120.next;
    tmp2 = tmp;
    p = (M731CALLER *)tmp2;
    end = &lbl_1_bss_120;
    while ((LNODE *)p != end) {
        LNODE *next;

        fn_1_9D28(p);
        next = p->node.next;
        p = (M731CALLER *)next;
    }
    t = lbl_1_bss_E8;
    mic = t;
    if (mic != 0) {
        fn_1_880C(mic);
    }
}
#pragma dont_inline reset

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
#pragma dont_inline on
void fn_1_9DF4(M731CALLER *p)
{
    if (fn_1_1F8A0() == 2) {
        fn_1_A134(p);
    }
    fn_1_A07C(p, 0, 0);
}
#pragma dont_inline reset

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
#pragma dont_inline off
#pragma auto_inline off
void fn_1_A00C(M731CALLER *p)
{
    Vec rot;

    M731_SetVec(&rot, 0.0f, -45.0f, 0.0f);
    fn_1_20C10(&p->model, &rot);
    fn_1_20B80(&p->model, &p->pos);
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma dont_inline off
#pragma auto_inline off
void fn_1_A07C(M731CALLER *p, s32 no, u8 once)
{
    s16 *m = fn_1_4068(&p->motions, no);
    s16 mot = *m;

    if (p->motNo != no) {
        s32 attr;

        fn_1_20A98(&p->model, 0x40000002);
        if (once == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet((s16)fn_1_231C4(&p->player), mot, 0.0f, 8.0f, attr);
        p->motNo = no;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_A134(M731CALLER *p)
{
    if (!(u8)fn_1_231FC(&p->player)) {
        M731MIC *t = lbl_1_bss_E8;
        M731MIC *t2 = t;

        fn_1_87CC(t2);
    }
    M731_CallerMotion(p, 0, 0);
    M731_SET_STATE(p->state, lbl_1_data_468);
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_A234(M731CALLER *p)
{
    s32 kind = -1;

    if (p->calls != 0) {
        if (fn_1_21D64(&p->model)) {
            p->calls = 0;
            M731_CallerMotion(p, 0, 0);
        }
    } else {
        if ((u8)fn_1_231FC(&p->player)) {
            kind = fn_1_A61C(p);
        } else {
            M731MIC *t = lbl_1_bss_E8;
            M731MIC *t2 = t;

            kind = fn_1_8830(t2);
        }
        if (kind >= 0) {
            p->calls = 1;
            M731_CallerMotion(p, 1, 1);
            fn_1_21914(&p->ring, 0.0f);
            fn_1_20A98(&p->ring, 0x40000002);
            fn_1_20A98(&p->ring, 0x40000080);
            switch (kind) {
                case 0:
                    fn_1_5DF0();
                    break;
                case 1:
                    fn_1_EBA0();
                    break;
                case 2:
                    fn_1_326C();
                    break;
                case 3:
                    fn_1_5044();
                    break;
                case 4:
                    fn_1_6DBC();
                    break;
            }
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_A43C(M731CALLER *p)
{
    M731_CallerWait(p);
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
s32 fn_1_A61C(M731CALLER *p)
{
    s32 kind = -1;

    if (--p->wait < 0) {
        M731_CallerWait(p);
        kind = lbl_1_data_494[fn_1_24074() & 7];
    }
    return kind;
}
#pragma auto_inline reset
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

#pragma dont_inline on
void fn_1_A894(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_108 = fn_1_28D4(2);
    lbl_1_bss_10C = (s32)fn_1_2208(3.5);
    lbl_1_bss_110 = (s32)fn_1_2208(3.5);
    l = &M731_LIST(lbl_1_bss_120);
    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_A950, (void **)&lbl_1_bss_114);
}
#pragma dont_inline reset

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
#pragma auto_inline off
void fn_1_AA68(Vec *out, s32 no)
{
    Vec tbl[3] = { { -400.0f, 400.0f, 0.0f }, { 0.0f, 200.0f, 0.0f }, { 400.0f, 400.0f, 0.0f } };

    M731_SetVecD(out, tbl[no].x, tbl[no].y, tbl[no].z);
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
M731SWIMMER *fn_1_ABDC(M731SWIMMER *p, s32 player, s32 no)
{
    LNODE *n = &p->node;

    fn_1_1EC68(n);
    p->player = player;
    p->no = no;
    p->unk54 = 0;
    fn_1_207A0(&p->model, GwPlayerConf[player].charNo, 1);
    p->caught = 0;
    p->planTime = 0;
    p->time = 0;
    p->unkA4 = 0;
    p->vibrate = 0;
    M731_MotionsInit(&p->motions);
    fn_1_1ED2C(p, &M731_LIST(lbl_1_bss_148));
    p->charNo = GwPlayerConf[player].charNo;
    p->dif = GwPlayerConf[player].dif;
    p->padNo = GwPlayerConf[player].iscom != 0 ? -1 : GwPlayerConf[player].padNo;
    p->motNo = 0;
    p->motions.count = 0;
    fn_1_4490(&p->motions, 4);
    fn_1_B0AC(p, 0xAA0020);
    fn_1_B0AC(p, 0xAA0021);
    fn_1_B0AC(p, 0xB0001B);
    fn_1_B0AC(p, 0xAA0022);
    CharMotionDataClose((s16)p->charNo);
    M731_StartPos(&p->pos, p->no);
    fn_1_20DF4(&p->model, 3);
    fn_1_20E2C(&p->model, 1);
    fn_1_20B80(&p->model, &p->pos);
    fn_1_20D74(&p->model, 1.2f);
    fn_1_20A60(&p->model, 0x40000001);
    M731_CopyVec(&p->prevPos, &p->pos);
    M731_SetVec(&p->rot, 0.0f, 0.0f, 0.0f);
    M731_SetVec(&p->goalRot, 0.0f, 0.0f, 0.0f);
    M731_SetVec(&p->vel, 0.0f, 0.0f, 0.0f);
    M731_SetVec(&p->prevVel, 0.0f, 0.0f, 0.0f);
    fn_1_C91C(p);
    M731_SET_STATE(p->state, lbl_1_data_528);
    CharMotionSet((s16)p->charNo, *M731_MotionAt(&p->motions, 0));
    return p;
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline on
#pragma dont_inline on
M731SWIMMER *fn_1_AFCC(M731SWIMMER *p, s16 del)
{
    if (p != 0) {
        if (&p->motions != 0) {
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    u16 *const *q = (u16 *const *)&p->motions.data;

                    if (*q != 0) {
                        u16 **q2 = (u16 **)&p->motions.data;
                        u16 *d = *q2;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (&p->model != 0) {
            if (&p->model != 0) {
                fn_1_20A18(&p->model, -1);
            }
        }
        if (p != 0) {
            fn_1_1EC74((LNODE *)p, 0);
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}
#pragma dont_inline reset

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
#pragma dont_inline off
#pragma auto_inline off
s32 fn_1_B254(void)
{
    M731SWIMMER *p;
    s32 n;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = M731_LIST(lbl_1_bss_148).next;
    tmp2 = tmp;
    p = (M731SWIMMER *)tmp2;
    end = &M731_LIST(lbl_1_bss_148);
    n = 0;
    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->caught != 0) {
            n++;
        }
        next = p->node.next;
        p = (M731SWIMMER *)next;
    }
    return n >= 3;
}
#pragma auto_inline reset
#pragma dont_inline reset
#undef lbl_1_bss_148

#define lbl_1_bss_148 (*(LNODE *)lbl_1_bss_148)
#pragma dont_inline off
#pragma auto_inline off
s32 fn_1_B2D8(void)
{
    M731SWIMMER *p;
    s32 n;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = M731_LIST(lbl_1_bss_148).next;
    tmp2 = tmp;
    p = (M731SWIMMER *)tmp2;
    end = &M731_LIST(lbl_1_bss_148);
    n = 0;
    while ((LNODE *)p != end) {
        M731SWIMMER *q;
        LNODE *next;
        LNODE *next2;

        if (p->caught != 0) {
            n++;
        }
        q = p;
        next = q->node.next;
        next2 = next;
        p = (M731SWIMMER *)next2;
    }
    return n >= 3;
}
#pragma auto_inline reset
#pragma dont_inline reset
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

#pragma dont_inline on
void fn_1_B4C4(M731SWIMMER *p)
{
    f32 dy;
    f32 dx;

    dy = fn_1_B8(0.0, p->rot.y, 5.3333335f);
    p->rot.y += dy;
    dx = fn_1_B8(0.0, p->rot.x, 5.3333335f);
    p->rot.x += dx;
    if ((dy < 0.0f ? -dy : dy) < 0.01f && (dx < 0.0f ? -dx : dx) < 0.01f) {
        fn_1_BE84(p, 0, 0);
    } else {
        fn_1_BE84(p, 1, 0);
    }
    p->stick = 0.0f;
}
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_B6A4(void)
{
    M731SWIMMER *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = M731_LIST(lbl_1_bss_148).next;
    tmp2 = tmp;
    p = (M731SWIMMER *)tmp2;
    end = &M731_LIST(lbl_1_bss_148);
    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->caught == 0) {
            fn_1_B824(p);
        }
        fn_1_1FDF8(p->player);
        next = p->node.next;
        p = (M731SWIMMER *)next;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset
#undef lbl_1_bss_148

#pragma dont_inline off
#pragma auto_inline off
void fn_1_B71C(Vec *pos, f32 radius)
{
    if (fn_1_1F8A0() == 2) {
        M731SWIMMER *p;
        LNODE *end;
        LNODE *tmp;
        LNODE *tmp2;
        f64 reach;

        tmp = M731_LIST(lbl_1_bss_148).next;
        tmp2 = tmp;
        p = (M731SWIMMER *)tmp2;
        end = &M731_LIST(lbl_1_bss_148);
        reach = 35.0 + radius;
        while ((LNODE *)p != end) {
            LNODE *next;

            if (p->caught == 0) {
                f64 dx = pos->x - p->pos.x;
                f64 dy = pos->y - p->pos.y;
                f64 d = dx * dx + dy * dy;

                if (d < reach * reach) {
                    fn_1_C230(p);
                }
            }
            next = p->node.next;
            p = (M731SWIMMER *)next;
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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

#pragma dont_inline off
#pragma auto_inline off
void fn_1_BA3C(M731SWIMMER *p)
{
    M731SWIMMER *q;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    if (p->caught != 0) {
        return;
    }
    tmp = M731_LIST(lbl_1_bss_148).next;
    tmp2 = tmp;
    q = (M731SWIMMER *)tmp2;
    end = &M731_LIST(lbl_1_bss_148);
    while ((LNODE *)q != end) {
        LNODE *next;

        if (p != q && q->caught == 0) {
            f64 dx = q->pos.x - p->pos.x;
            f64 dy = q->pos.y - p->pos.y;
            f64 d = sqrt(dx * dx + dy * dy);

            if (!(d > 200.0 || 0.0 == d)) {
                f64 ux = 200.0 * dx / d;
                f64 uy = 200.0 * dy / d;
                f64 mx = 0.5 * (q->pos.x + p->pos.x);
                f64 my = 0.5 * (q->pos.y + p->pos.y);

                ux *= 0.5;
                uy *= 0.5;
                p->pos.x = mx - ux;
                p->pos.y = my - uy;
                q->pos.x = mx + ux;
                q->pos.y = my + uy;
                fn_1_BDE0(p);
                fn_1_BDE0(q);
            }
        }
        next = q->node.next;
        q = (M731SWIMMER *)next;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset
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
#pragma dont_inline off
#pragma auto_inline off
void fn_1_BE84(M731SWIMMER *p, s32 no, u8 once)
{
    s16 *m = fn_1_4068(&p->motions, no);
    s16 mot = *m;

    if (p->motNo != no) {
        s32 attr;

        fn_1_20A98(&p->model, 0x40000002);
        if (once == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        CharMotionShiftSet((s16)p->charNo, mot, 0.0f, fn_1_4674(0.4f), attr);
        p->motNo = no;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_BF40(M731SWIMMER *p)
{
    M731_SwimmerMotion(p, 0, 0);
    M731_SET_STATE(p->state, lbl_1_data_564);
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_C020(M731SWIMMER *p)
{
    Vec stick;
    volatile u8 unused = 0;

    fn_1_C808(p, &stick);
    if (fn_1_C5F4(p, &stick)) {
        if (CharMotionShiftIDGet((s16)p->charNo) < 0) {
            M731_SwimmerMotion(p, 1, 0);
        }
    } else if (CharMotionShiftIDGet((s16)p->charNo) < 0) {
        M731_SwimmerMotion(p, 0, 0);
    }
    if (p->pos.y < 0.0f) {
        p->pos.y = 0.0f;
    }
    if (p->pos.y > 840.0) {
        p->pos.y = 840.0f;
    }
    if (p->pos.x < -800.0f) {
        p->pos.x = -800.0f;
    }
    if (p->pos.x > 800.0f) {
        p->pos.x = 800.0f;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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
void fn_1_C2C8(M731SWIMMER *p)
{
    f32 side;
    s16 *m;
    s16 mot;

    p->rot.x += fn_1_B8(0.0, p->rot.x, 2.0);
    p->rot.y += 320.0 / fn_1_4674(1.0f);
    if (p->rot.y > 180.0) {
        p->rot.y -= 360.0f;
    }
    if (lbl_1_bss_154 == 0) {
        lbl_1_bss_150 = 20.0 / fn_1_4674(1.0f);
        lbl_1_bss_154 = 1;
    }
    side = 1.0f;
    if (p->pos.x < 0.0f) {
        side = -side;
    }
    p->vel.x = p->prevVel.x + lbl_1_bss_150 * side;
    p->vel.y = p->prevVel.y - lbl_1_bss_150;
    p->vel.x -= 0.05 * p->prevVel.x;
    p->vel.y -= 0.05 * p->prevVel.y;
    p->pos.x += p->vel.x;
    p->pos.y += p->vel.y;
    if (p->pos.y < -500.0) {
        p->pos.y = -500.0f;
    }
    if (p->pos.x > 1100.0f || p->pos.x < -1100.0f) {
        M731_SET_STATE(p->state, lbl_1_data_57C);
    }
    m = fn_1_4068(&p->motions, 2);
    mot = *m;
    if (p->motNo != 2) {
        fn_1_20A98(&p->model, 0x40000002);
        CharMotionShiftSet((s16)p->charNo, mot, 0.0f, fn_1_4674(0.4f), 0x40000001);
        p->motNo = 2;
    }
}
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_C5B8(u8 *thisP){
    *(u8 *)(thisP + 0xA4) = 1;
    fn_1_20A60(thisP + 0x58, 1);
}

#pragma dont_inline reset

#pragma dont_inline on
u8 fn_1_C5F4(M731SWIMMER *p, Vec *stick)
{
    f32 rate;

    p->stick = PSVECMag(stick);
    rate = 2.0f;
    p->goalRot.x = -50.0f * stick->y;
    if (stick->y < 0.01f) {
        rate = 2.0f;
    }
    p->rot.x += fn_1_B8(p->goalRot.x, p->rot.x, rate);
    p->goalRot.y = 90.0f * stick->x;
    p->rot.y += fn_1_B8(p->goalRot.y, p->rot.y, 2.0);
    if (lbl_1_bss_15C == 0) {
        lbl_1_bss_158 = 20.0 / fn_1_4674(1.0f);
        lbl_1_bss_15C = 1;
    }
    p->vel.x = p->prevVel.x + lbl_1_bss_158 * stick->x;
    p->vel.y = p->prevVel.y + lbl_1_bss_158 * stick->y;
    p->vel.x -= 0.05 * p->prevVel.x;
    p->vel.y -= 0.05 * p->prevVel.y;
    p->pos.x += p->vel.x;
    p->pos.y += p->vel.y;
    if (p->stick < 0.01f) {
        return 0;
    }
    return 1;
}
#pragma dont_inline reset
#pragma dont_inline off
#pragma auto_inline off
void fn_1_C808(M731SWIMMER *p, Vec *out)
{
    M731_SetVec(out, 0.0f, 0.0f, 0.0f);
    if (fn_1_1F8A0() == 2) {
        f32 x = 0.0f;
        f32 y = 0.0f;

        if (p->padNo < 0) {
            fn_1_D5DC(p, out);
        } else {
            x = HuPadStkXf[p->padNo];
            y = HuPadStkYf[p->padNo];
            out->x = x;
            out->y = y;
            out->z = 0.0f;
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_C91C(M731SWIMMER *p)
{
    M731_SwimmerPlan(p);
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
u8 fn_1_CA10(s32 best, Vec *from, Vec *a, Vec *out)
{
    u8 set = 0;

    if (best < 0) {
        out->x = a->x;
        out->y = a->y;
        out->z = a->z;
        set = 1;
    } else {
        f64 dx = out->x - from->x;
        f64 dy = out->y - from->y;
        f64 ax = a->x - from->x;
        f64 ay = a->y - from->y;

        if (dx * dx + dy * dy > ax * ax + ay * ay) {
            out->x = a->x;
            out->y = a->y;
            out->z = a->z;
            set = 1;
        }
    }
    return set;
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
s32 fn_1_CB00(M731SWIMMER *p, Vec *out)
{
    Vec shot;
    Vec fish;
    s32 kind = -1;

    if (fn_1_30F0(&p->pos, out)) {
        kind = 0;
    }
    if (fn_1_8E04(&p->pos, &shot)) {
        if (M731_Nearer(kind, &p->pos, &shot, out)) {
            kind = 1;
        }
    }
    if (fn_1_E9FC(&p->pos, &fish)) {
        if (M731_Nearer(kind, &p->pos, &fish, out)) {
            kind = 2;
        }
    }
    return kind;
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
u8 fn_1_CD58(M731SWIMMER *p, Vec *stick)
{
    if (p->plan >= 2) {
        Vec danger = lbl_1_rodata_690;
        s32 kind = M731_NearestDanger(p, &danger);

        if (kind >= 0) {
            stick->x = p->pos.x - danger.x;
            stick->y = p->pos.y - danger.y;
            if (fabs(stick->x) < 0.1 && fabs(stick->y) < 0.1) {
                Mtx m;
                Vec up;

                M731_SetVec(&up, 0.0f, 1.0f, 0.0f);
                PSMTXRotRad(m, 'z', MTXDegToRad(360.0f * fn_1_240F8() - 180.0f));
                PSMTXMultVec(m, &up, stick);
            } else {
                PSVECNormalize(stick, stick);
            }
            p->target.x = p->pos.x + 200.0 * stick->x;
            p->target.y = p->pos.y + 200.0 * stick->y;
            if (p->target.x < -800.0f) {
                p->target.x = 100.0f + danger.x;
            }
            if (p->target.x > 800.0f) {
                p->target.x = danger.x - 100.0f;
            }
            if (p->target.y < 0.0f) {
                p->target.y = 0.0f;
            }
            if (p->target.y > 840.0) {
                p->target.y = 840.0f;
            }
            p->plan = 3;
        }
    }
    if (p->dif > 0) {
        Vec cross;

        if (fn_1_4DE0(&p->pos, &cross)) {
            f32 dy = cross.y - p->pos.y;

            if ((dy < 0.0f ? -dy : dy) < 150.0) {
                if (cross.y - p->pos.y > 0.0f) {
                    p->target.y = cross.y - 200.0f;
                    if (p->target.y < 0.0f) {
                        p->target.y = 200.0f + cross.y;
                    }
                } else {
                    p->target.y = 200.0f + cross.y;
                    if (p->target.y > 840.0) {
                        p->target.y = cross.y - 200.0f;
                    }
                }
            }
        }
    }
    stick->x = p->target.x - p->pos.x;
    stick->y = p->target.y - p->pos.y;
    stick->z = 0.0f;
    if (fabs(stick->x) < 10.0 && fabs(stick->y) < 10.0) {
        stick->x = 0.0f;
        stick->y = 0.0f;
        stick->z = 0.0f;
        return 1;
    } else {
        f64 d = sqrt(stick->x * stick->x + stick->y * stick->y);

        PSVECNormalize(stick, stick);
        if (d < 25.0) {
            d /= 25.0;
            stick->x *= d;
            stick->y *= d;
        }
    }
    return 0;
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_D5DC(M731SWIMMER *p, Vec *stick)
{
    if (--p->planTime < 0) {
        M731_SwimmerPlan(p);
    }
    switch (p->plan) {
        case 0:
        case 2:
            p->target.x = p->pos.x;
            p->target.y = p->pos.y;
            p->target.z = p->pos.z;
            fn_1_CD58(p, stick);
            break;
        case 1:
        case 3:
            if (fn_1_CD58(p, stick)) {
                M731_SwimmerPlan(p);
            }
            break;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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
#pragma dont_inline on
void fn_1_D870(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_130 = fn_1_28D4(2);
    lbl_1_bss_134 = (s32)fn_1_2208(3.5);
    lbl_1_bss_138 = (s32)fn_1_2208(3.5);
    l = &M731_LIST(lbl_1_bss_148);
    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_D92C, (void **)&lbl_1_bss_13C);
}
#pragma dont_inline reset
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
void fn_1_DBC8(M725FIELD *thisP, s32 phase)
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
            break;
        case 4:
            break;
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
#pragma dont_inline on
M731FISH *fn_1_DD2C(M731FISH *p, s16 del)
{
    if (p != 0) {
        if (&p->model != 0) {
            if (&p->model != 0) {
                fn_1_20A18(&p->model, -1);
            }
        }
        if (&p->motions != 0) {
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    u16 *const *q = (u16 *const *)&p->motions.data;

                    if (*q != 0) {
                        u16 **q2 = (u16 **)&p->motions.data;
                        u16 *d = *q2;

                        fn_1_1393C(d);
                    }
                }
            }
        }
        if (p != 0) {
            fn_1_1EC74((LNODE *)p, 0);
        }
        if (del > 0) {
            fn_1_1393C(p);
        }
    }
    return p;
}
#pragma dont_inline reset

s16 fn_1_DE0C(u8 *thisP, s32 volatile dataNum)
{
    s16 model = (s16)(s32)*(s16 *)(thisP + 0x18);
    s16 mot = Hu3DJointMotion(model, HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    u16 **dp = (u16 **)(thisP + 0x10);
    u16 *at = *dp + *(s32 *)(thisP + 0xC);

    fn_1_40E0((M784S16VEC *)(thisP + 0x8), at, 1, (u16 *)&mot);
    return mot;
}

#pragma dont_inline off
#pragma auto_inline off
void fn_1_DEA4(void)
{
    while (!M731_ListEmpty(&M731_LIST(lbl_1_bss_178))) {
        u16 *const *q;
        u16 **q2;
        u16 *d;
        LNODE *tmp = M731_LIST(lbl_1_bss_178).prev;
        LNODE *tmp2 = tmp;
        M731FISH *p = (M731FISH *)tmp2;

        if (p != 0) {
            if (&p->model != 0) {
                if (&p->model != 0) {
                    fn_1_20A18(&p->model, -1);
                }
            }
            if (&p->motions != 0) {
                if (&p->motions != 0) {
                    if (&p->motions != 0) {
                        q = (u16 *const *)&p->motions.data;

                        if (*q != 0) {
                            q2 = (u16 **)&p->motions.data;
                            d = *q2;

                            fn_1_1393C(d);
                        }
                    }
                }
            }
            if (p != 0) {
                fn_1_1EC74((LNODE *)p, 0);
            }
            fn_1_1393C(p);
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

void fn_1_DFC4(void)
{
    fn_1_F2D8((u32 *)lbl_1_bss_178, fn_1_E320);
    fn_1_F2D8((u32 *)lbl_1_bss_178, fn_1_E348);
    fn_1_F2D8((u32 *)lbl_1_bss_178, fn_1_E370);
}

#pragma dont_inline off
#pragma inline_max_size(200)
#pragma dont_inline off
#pragma auto_inline off
void fn_1_E01C(Vec *pos)
{
    M731FISH *p;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;
    tmp = M731_LIST(lbl_1_bss_178).next;
    tmp2 = tmp;
    p = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_178);

    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->idle == 0) {
            f64 dx = pos->x - p->pos.x;
            f64 dy = pos->y - (p->pos.y + p->ofs.y);
            f64 d = sqrt(dx * dx + dy * dy);

            if (!(d > 100.0 || 0.0 == d)) {
                f64 ux = 100.0 * dx / d;
                f64 uy = 100.0 * dy / d;

                pos->x = ux + p->pos.x;
                pos->y = uy + (p->pos.y + p->ofs.y);
            }
        }
        next = p->node.next;
        p = (M731FISH *)next;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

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
#pragma auto_inline off
void fn_1_E440(M731FISH *p)
{
    M731FISH *q;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    if (p->idle != 0) {
        return;
    }
    tmp = M731_LIST(lbl_1_bss_178).next;
    tmp2 = tmp;
    q = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_178);
    while ((LNODE *)q != end) {
        LNODE *next;

        if (p != q && q->idle == 0) {
            f64 qy = q->pos.y + q->ofs.y;
            f64 py = p->pos.y + p->ofs.y;
            f64 dx = q->pos.x - p->pos.x;
            f64 dy = qy - py;
            f64 d = sqrt(dx * dx + dy * dy);

            if (!(d > 100.0 || 0.0 == d)) {
                f64 ux = 100.0 * dx / d;
                f64 uy = 100.0 * dy / d;
                f64 mx = 0.5 * (q->pos.x + p->pos.x);
                f64 my = 0.5 * (qy + py);

                ux *= 0.5;
                uy *= 0.5;
                p->pos.x = mx - ux;
                p->pos.y += my - uy - py;
                q->pos.x = mx + ux;
                q->pos.y += my + uy - qy;
                if (p->pos.y + p->ofs.y > 840.0) {
                    p->pos.y = 840.0 - p->ofs.y;
                }
                if (q->pos.y + q->ofs.y > 840.0) {
                    q->pos.y = 840.0 - q->ofs.y;
                }
            }
        }
        next = q->node.next;
        q = (M731FISH *)next;
    }
    {
        Vec old;
        Vec pos;

        M731_CopyVec(&pos, &p->pos);
        pos.y += p->ofs.y;
        M731_CopyVec(&old, &pos);
        fn_1_8F00(&pos);
        p->pos.x += pos.x - old.x;
        p->pos.y += pos.y - old.y;
        if (p->pos.y + p->ofs.y > 840.0) {
            p->pos.y = 840.0 - p->ofs.y;
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
static void fn_1_20BE8_E940(M784MODELREC *thisP, s32 attr)
{

    Hu3DModelAttrReset(thisP->model, attr);
}
#pragma dont_inline off
#pragma auto_inline off
void fn_1_E940(M731FISH *p, s32 no, u8 once)
{
    s16 id = M731_ModelId(&p->model);
    s16 *m = fn_1_4068(&p->motions, no);
    s16 mot = *m;

    if (p->motNo != no) {
        s32 attr;

        Hu3DModelAttrReset(id, 0x40000002);
        if (once == 0) {
            attr = 0x40000001;
        } else {
            attr = 0;
        }
        Hu3DMotionShiftSet(id, mot, 0.0f, 8.0f, attr);
        p->motNo = no;
    }
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
u8 fn_1_E9FC(Vec *pos, Vec *out)
{
    M731FISH *p;
    u8 found;
    f64 best;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = M731_LIST(lbl_1_bss_178).next;
    tmp2 = tmp;
    p = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_178);
    found = 0;
    best = 80000.0;
    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->idle == 0) {
            Vec v;
            f64 dx;
            f64 dy;
            f64 d;

            M731_CopyVec(&v, &p->pos);
            v.y += p->ofs.y;
            dx = v.x - pos->x;
            dy = v.y - pos->y;
            d = dx * dx + dy * dy;
            if (best > d) {
                best = d;
                M731_CopyVec(out, &v);
                found = 1;
            }
        }
        next = p->node.next;
        p = (M731FISH *)next;
    }
    return found;
}
#pragma auto_inline reset
#pragma dont_inline reset

#define lbl_1_bss_178 (*(LNODE *)lbl_1_bss_178)
#pragma dont_inline off
#pragma auto_inline off
s32 fn_1_EB2C(void)
{
    M731FISH *p;
    s32 n;
    LNODE *end;
    LNODE *tmp;
    LNODE *tmp2;

    tmp = M731_LIST(lbl_1_bss_178).next;
    tmp2 = tmp;
    p = (M731FISH *)tmp2;
    end = &M731_LIST(lbl_1_bss_178);
    n = 0;
    while ((LNODE *)p != end) {
        LNODE *next;

        if (p->idle != 0) {
            n++;
        }
        next = p->node.next;
        p = (M731FISH *)next;
    }
    return n;
}
#pragma auto_inline reset
#pragma dont_inline reset
#undef lbl_1_bss_178

#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
u8 fn_1_EBA0(void)
{
    if (M731_SwayIdle() < 3) {
        return 0;
    } else {
        M731FISH *p;
        s32 i;
        LNODE *end;
        LNODE *tmp;
        LNODE *tmp2;

        tmp = M731_LIST(lbl_1_bss_178).next;
        tmp2 = tmp;
        p = (M731FISH *)tmp2;
        end = &M731_LIST(lbl_1_bss_178);
        i = 0;
        while ((LNODE *)p != end) {
            LNODE *next;

            if (p->idle != 0) {
                fn_1_EC88(p, i);
                i++;
                if (i > 2) {
                    break;
                }
            }
            next = p->node.next;
            p = (M731FISH *)next;
        }
    }
    return 1;
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_EC88(M731FISH *p, s32 no)
{
    p->idle = 0;
    if (fn_1_24074() & 1) {
        p->right = 1;
        p->pos.x = -1000.0 - 100.0 * (1.5 * no);
        fn_1_F798(0x5EF);
    } else {
        p->right = 0;
        p->pos.x = 1000.0 + 100.0 * (1.5 * no);
        fn_1_F798(0x5F0);
    }
    p->pos.y = fn_1_24158(100.0f, 740.0f);
    p->pos.z = 0.0f;
    p->ofs.x = p->ofs.y = p->ofs.z = 0.0f;
    p->vel.y = p->vel.z = 0.0f;
    p->wait = 0;
    p->vel.x = 350.0f / fn_1_4674(1.0f);
    p->time = fn_1_4674(2.0f * fn_1_240F8());
}
#pragma auto_inline reset
#pragma dont_inline reset

#pragma dont_inline off
#pragma auto_inline off
void fn_1_EE60(M731FISH *p)
{
    if (p->idle != 0) {
        fn_1_20A60(&p->model, 1);
        return;
    }
    fn_1_20A98(&p->model, 1);
    if (p->right != 0) {
        p->pos.x += p->vel.x;
        if (p->pos.x > 1000.0f) {
            p->idle = 1;
        }
        p->rot.y = 90.0f;
    } else {
        p->pos.x -= p->vel.x;
        if (p->pos.x < -1000.0f) {
            p->idle = 1;
        }
        p->rot.y = -90.0f;
    }
    p->time++;
    if (p->time > fn_1_4674(2.0f)) {
        p->time = 0;
    }
    {
        f64 t = p->time / fn_1_4674(2.0f);
        f32 ang = 360.0 * (t - 0.5);
        Vec v;

        p->ofs.y = 100.0 * sin(M_PI * ang / 180.0);
        M731_FishMotion(p, 0, 0);
        M731_CopyVec(&v, &p->pos);
        v.y += p->ofs.y;
        fn_1_B71C(&v, 30.0f);
    }
    p->state++;
}
#pragma auto_inline reset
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
#pragma dont_inline on
void fn_1_F1C4(void)
{
    LNODE *l;
    LNODE *l2;

    lbl_1_bss_160 = fn_1_28D4(2);
    lbl_1_bss_164 = (s32)fn_1_2208(3.5);
    lbl_1_bss_168 = (s32)fn_1_2208(3.5);
    l = &M731_LIST(lbl_1_bss_178);
    fn_1_1EC68(l);
    l2 = l;
    fn_1_1366C(l2, fn_1_F280, (void **)&lbl_1_bss_16C);
}
#pragma dont_inline reset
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

f32 fn_1_F460(Vec *pos, Vec *out, HU3D_CAMERA *cam, M784SNDVIEW *view)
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
s16 fn_1_FE24(u16 mask, Vec *pos)
{
    M784SNDVIEW *view = fn_1_F3FC(mask);
    Vec out;

    M784_Proj(pos, &out, fn_1_F398(mask), view);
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
void fn_1_100BC(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M784SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_F3FC(mask);
    dist = M784_Proj(pos, &out, fn_1_F398(mask), view);
    *vol = (s16)fn_1_F5B4(dist);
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
void fn_1_1049C(u16 mask, s32 id, Vec *pos)
{
    HuAudFXPlayPan(id, fn_1_FE24(mask, pos));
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
void fn_1_1075C(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_FE24(mask, pos), delay);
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
#pragma cplusplus on
namespace std {
namespace __fn_1_157D8 {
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
extern "C" CameraSoundParam lbl_1_data_788[16];
extern "C" SoundVolumeCurve lbl_1_data_848;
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
    CameraSoundParam *param = lbl_1_data_788;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_788;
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
    SoundVolumeCurve *param = &lbl_1_data_848;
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
extern "C" void fn_1_10A24(u16 mask, s32 id, const Vec *source)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayVolPan(id, volume, pan);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus off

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
#pragma cplusplus on
namespace std {
namespace __fn_1_15BD0 {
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
extern "C" CameraSoundParam lbl_1_data_788[16];
extern "C" SoundVolumeCurve lbl_1_data_848;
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
    CameraSoundParam *param = lbl_1_data_788;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_788;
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
    SoundVolumeCurve *param = &lbl_1_data_848;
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
extern "C" void fn_1_10E1C(u16 mask, s32 id, const Vec *source, u16 delay)
{
    s16 volume;
    s32 pan;
    soundVolumeAndPan(mask, source, &volume, &pan);
    HuAudFXPlayDelayVolPan(id, volume, pan, delay);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus off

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
s16 fn_1_1121C(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_FE24(mask, pos);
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
void fn_1_114EC(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_FE24(mask, pos));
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
#pragma cplusplus on
namespace std {
namespace __fn_1_16898 {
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
extern "C" CameraSoundParam lbl_1_data_788[16];
extern "C" SoundVolumeCurve lbl_1_data_848;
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
    CameraSoundParam *param = lbl_1_data_788;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_788;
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
    SoundVolumeCurve *param = &lbl_1_data_848;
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
extern "C" void fn_1_11AE4(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus off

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

ANIMDATA *fn_1_12108(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_180;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    fn_1_1279C((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = &fn_1_12674(m, &id)->val;
    *vp = anim;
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

void fn_1_122E4(s32 *ids, s32 count)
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
        a = lbl_1_bss_180;
        b = a;
        m = b;
        m2 = m;
        fn_1_1279C((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m2, &k);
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
            vp = &fn_1_12674(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

ANIMDATA *fn_1_123D4(s32 id)
{
    SPRITER end;
    SPRITER it;
    SPRITER cur;
    s32 k = id;
    ANIMDATA *anim;
    SPRCACHE *m;
    ANIMDATA *ret;
    SPRPAIR *pp;
    ANIMDATA **vp2;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *e;
    SPRNODE *en;

    {
        SPRCACHE *a = lbl_1_bss_180;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    fn_1_1279C((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m2, &k);
    cur = it;
    e = m;
    {
        SPRNODE **er = &e->root;

        en = (SPRNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = &fn_1_12674(m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}

void fn_1_124B0(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT)
{
    SPRITER end;
    SPRITER it;
    SPRITER cur;
    s32 k;
    SPRCACHE *volatile b;
    SPRNODE **volatile er;
    ANIMDATA **volatile vp;
    ANIMDATA *anim2;
    ANIMDATA *anim;
    SPRCACHE *m;
    ANIMDATA *ret;
    SPRPAIR *pp;
    ANIMDATA **vp2;
    s32 idx;
    s32 t;
    s32 idx2;
    SPRCACHE *m3;
    SPRCACHE *m2;
    SPRCACHE *e;
    SPRNODE **er2;
    SPRCACHE *a;

    k = id;
    a = lbl_1_bss_180;
    b = a;
    m = b;
    m2 = m;
    fn_1_1279C((SPRNODE_781 **)&it.n, (SPRCACHE_781 *)m2, &k);
    cur = it;
    e = m;
    er = &e->root;
    er2 = er;
    end.n = (SPRNODE *)er2;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        vp = &fn_1_12674(m3, &k)->val;
        vp2 = vp;
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    anim2 = ret;
    if (bmp < 0) {
        idx = 0;
    } else {
        if (bmp >= anim2->bmpNum) {
            t = anim2->bmpNum - 1;
        } else {
            t = bmp;
        }
        idx = t;
    }
    idx2 = idx;
    HuSprTexLoad(anim2, (s16)idx2, (s16)texMap, wrapS, wrapT, 1);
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

SPRPAIR *fn_1_12674(SPRCACHE *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE **ra = &m->root;
    SPRNODE *parent = (SPRNODE *)ra;
    u8 left;
    u8 upd;
    SPRNODE **cr = &m->root;
    SPRNODE **cr2 = cr;
    SPRNODE *cur = *cr2;
    ANIMDATA *volatile nv; /* MATCH HACK */
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;
    SPRPAIR pair;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(*key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < *key) != 0)) {
        nv = NULL;
        return (SPRPAIR *)&fn_1_12D54((REGMAP_708 *)m, (REGNODE_708 *)parent, left, upd,
                                    (REGPAIR_708 *)SprPairInit(&pair, key, (ANIMDATA **)&nv))->pair;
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

REGNODE_708 *fn_1_12D54(REGMAP_708 *m, REGNODE_708 *parent, volatile u8 left, volatile u8 upd, REGPAIR_708 *pair)
{
    REGNODE_708 *n;
    REGNODE_708 *n2;
    REGNODE_708 *n3;
    REGMAP_708 *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_858);
        fn_800F6464();
    }
    {
        REGNODE_708 **ra = &m->root;
        REGNODE_708 **volatile rv = ra;
    }
    n = fn_1_1383C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_873);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR_708 *volatile dst = &n3->pair;
        REGPAIR_708 *d = dst;

        if (d != 0) {
            REGPAIR_708 *d2 = d;
            REGPAIR_708 *volatile r1;
            REGPAIR_708 *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
            (void)d; /* MATCH HACK */
        }
    }
    n3->left = n3->right = NULL;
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
        REGNODE_708 **volatile rp = &m->root;
        REGNODE_708 **r = rp;

        fn_1_12EBC((SPRNODE_781 *)(SPRNODE *)n3, (SPRNODE_781 *)(SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE_708 **bp = &m->begin;

        *bp = n3;
    }
    return n3;
}

#pragma dont_inline off
void fn_1_12EBC(SPRNODE_781 *x, SPRNODE_781 *root)
{
    x->parent |= 1;
    while (x != root && SprIsRedOf(SprParentOf_725(x)) == 1) {
        if (SprParentOf_725(x) == SprParent2(&SprParentOf_725(x)->parent)->left) {
            SPRNODE_781 *u = SprParent2(&SprParentOf_725(x)->parent)->right;

            if (u != 0 && SprIsRedNode(u) == 1) {
                SprSetBlack(SprParentOf_725(x));
                u->parent &= ~1;
                x = SprParent2(&SprParentOf_725(x)->parent);
                x->parent |= 1;
            } else {
                if (x == SprParentOf_725(x)->right) {
                    x = SprParentOf_725(x);
                    fn_1_133C4(x, &root);
                }
                SprSetBlack(SprParentOf_725(x));
                SprSetRed(SprParent2(&SprParentOf_725(x)->parent));
                fn_1_132FC(SprParent2(&SprParentOf_725(x)->parent), &root);
            }
        } else {
            SPRNODE_781 *u = SprParent2(&SprParentOf_725(x)->parent)->left;

            if (u != 0 && SprIsRedNode(u) == 1) {
                SprSetBlack(SprParentOf_725(x));
                u->parent &= ~1;
                x = SprParent2(&SprParentOf_725(x)->parent);
                x->parent |= 1;
            } else {
                if (x == SprParentOf_725(x)->left) {
                    x = SprParentOf_725(x);
                    fn_1_132FC(x, &root);
                }
                SprSetBlack(SprParentOf_725(x));
                SprSetRed(SprParent2(&SprParentOf_725(x)->parent));
                fn_1_133C4(SprParent2(&SprParentOf_725(x)->parent), &root);
            }
        }
    }
    {
        SPRNODE_781 *r = root;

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
#pragma dont_inline off
asm int fn_1_136F4(M784DELEGATE *d)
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
#pragma dont_inline on

#pragma dont_inline off
asm int fn_1_13724(void)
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
#pragma dont_inline on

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
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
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
void fn_1_14CC0(M783SOLVE *s, M783VPORT *vp)
{
    s32 cnt = M783_VecSize(&s->a);
    s32 i;

    s->zmin = M783_VecIdx(&s->a, 0)->z - *M783_F32At(&s->b, 0);
    for (i = 1; i < cnt; i++) {
        s->zmin = M783_Min2(s->zmin, M783_VecIdx(&s->a, i)->z - *M783_F32At(&s->b, i));
    }
    s->aspect = vp->w / vp->h;
    s->tanHalf = (f32)tan(vp->fov / 2);
    s->halfW = s->aspect * (s->tanHalf * ((vp->w - (vp->mLeft + vp->mRight)) / vp->w));
    s->halfH = s->tanHalf * ((vp->h - (vp->mTop + vp->mBottom)) / vp->h);
}

void fn_1_14E60(M783SOLVE *s)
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
        if (dz < lbl_1_rodata_90C) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M783_F32Ref(qv);
        qv2 = (f32 *)*M783_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M783_F32Ref(qv2);
        s->xmin = M783_Min2(s->xmin, p->x - ex);
        s->xmax = M783_Max2(s->xmax, p->x + ex);
        s->ymax = M783_Max2(s->ymax, p->y + ey);
        s->ymin = M783_Min2(s->ymin, p->y - ey);
    }
}

void fn_1_15138(M784SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M784_Max2(s->sx, s->sy);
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
void fn_1_15884(M783VEC *v, u32 n, s32 *valp)
{
    M783VEC *al;
    s32 *it;
    u32 k;
    void **pd;
    s32 *p;
    M783VEC *v3;
    void **pd2;
    s32 *p2;
    M783VEC *v1;
    u32 max0;
    u32 max1;
    u32 max2;
    M783VEC *al0;

    if (n != 0) {
        v1 = v;
        max0 = 0x3FFFFFFF;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], lbl_1_data_8B8);
            fn_800F6464();
        }
        pd = &v->data;
        al0 = v;
        al = al0;
        p = fn_1_1383C(n * 4);
        if (p == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_8CD);
            fn_800F6464();
        }
        p2 = p;
        *pd = p2;
        v3 = v;
        v->count = n;
        v3->unk0 = n;
        k = n;
        pd2 = &v->data;
        it = *pd2;
        while (k != 0) {
            *it = *valp;
            it++;
            k--;
        }
        (void)it; /* MATCH HACK */
        (void)v1; /* MATCH HACK */
    }
}

#pragma dont_inline reset
void fn_1_1597C(M781INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M781INTVEC *volatile av;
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
        M781INTVEC *volatile vt = vec;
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
        M781INTVEC *volatile cv = vec;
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
        M781INTVEC *volatile ca = vec;
        M781INTVEC *volatile cb;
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
        M781INTVEC *volatile av0 = vec;

        av = av0;
    }
    ap = fn_1_1383C(cap * 4);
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
        fn_1_1393C(old);
    }
    vec->count = newCount;
    {
        M781INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}

#pragma dont_inline on
#pragma dont_inline off
void fn_1_15D34(M783VEC *v, u32 n)
{
    M783VEC *volatile al;
    u32 volatile max0;
    u32 volatile max1;
    u32 volatile max2;
    M783VEC *volatile al0;
    s32 *src;
    s32 *old;
    s32 *dst;
    void **pd2;
    s32 *nbuf;
    M783VEC *v2;
    void **pd;
    void **pd3;
    M783VEC *v3;
    s32 *nb2;
    s32 *end;
    s32 *nb;
    M783VEC *v1;

    v2 = v;
    if (n > (u32)v2->unk0) {
        v1 = v;
        max0 = 0x3FFFFFFF;
        max1 = max0;
        max2 = max1;
        if (n > max2) {
            fprintf(&__files[2], lbl_1_data_904);
            fn_800F6464();
        }
        pd = &v->data;
        old = *pd;
        pd2 = &v->data;
        al0 = v;
        al = al0;
        nbuf = fn_1_1383C(n * 4);
        if (nbuf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_8CD);
            fn_800F6464();
        }
        nb2 = nbuf;
        *pd2 = nb2;
        if (old != 0) {
            pd3 = &v->data;
            nb = *pd3;
            end = old + v->count;
            dst = nb;
            src = old;
            while (src < end) {
                *dst = *src;
                src++;
                dst++;
            }
            fn_1_1393C(old);
        }
        v3 = v;
        v3->unk0 = n;
        (void)v1; /* MATCH HACK */
    }
}
#pragma dont_inline on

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
void fn_1_16680(M783INTVEC *v)
{
    Vec *it;
    Vec *begin;
    Vec *pe;
    Vec **pd;

    pd = (Vec **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        pe = --it;
        (void)pe; /* MATCH HACK */
        (void)pe; /* MATCH HACK */
    }
    v->count = 0;
}

M784VEC *fn_1_166DC(M784VEC *v, s16 del)
{
    if (v != 0) {
        Vec *it;
        Vec *begin;
        Vec *pe;
        Vec **pd;

        pd = (Vec **)&v->data;
        begin = *pd;
        it = begin + v->count;
        while (it > begin) {
            pe = --it;
            (void)pe; /* MATCH HACK */
            (void)pe; /* MATCH HACK */
        }
        v->count = 0;

        {
            void *const *p = &v->data;

            if (*p != 0) {
                void **q = &v->data;
                void *d = *q;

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

void fn_1_16CB8(M784CAMMOTION *thisP, u16 bit)
{
    if ((u8)fn_1_16D68(thisP)) {
        s16 m = (s16)(s32)((M784MODELREC *)thisP)->model;

        Hu3DCameraMotionOn(m, bit);
    }
}

void fn_1_16D14(M784CAMMOTION *thisP)
{
    if ((u8)fn_1_16D68(thisP)) {
        s16 m = (s16)(s32)((M784MODELREC *)thisP)->model;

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
        return 0.0f;
    }
    return fn_1_21A34((M784MODELREC *)thisP) / fn_1_21B20((M784MODELREC *)thisP);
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

void *fn_1_16F54(M725EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M725EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_19070(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1BFE0((M783PQ *)&p->queue, (u8 *)&t2, (M783PQ *)&vec);
    fn_1_1B55C(&vec, 0);
    lbl_1_bss_198 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_9F8;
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

void fn_1_1727C(EVMAP_716 *m, s32 key, FUNCTOR *f)
{
    FNSET_716 s;
    EVPAIR_716 p;
    EVPAIR_716 q;
    EVINS_725 res;
    FNINS_725 r3;
    FNINS_725 r;
    FNINS_725 r2;
    EVNODE_716 *volatile it;
    EVNODE_716 *tmp;
    EVNODE_716 *volatile end;
    FNNODE_716 *volatile t30;
    FNNODE_716 **volatile rp0;
    FNNODE_716 **volatile rq0;
    FNNODE_716 **volatile rp1;
    FNNODE_716 **volatile rq1;
    FNNODE_716 **volatile rp2;
    FNNODE_716 **volatile rq2;
    EVPAIR_716 *volatile pr0;
    u8 cb;
    u8 ca;
    EVPAIR_716 *pq;
    EVINS_725 *pres2;
    FNNODE_716 **rpa;
    FNNODE_716 **rqa;
    FNNODE_716 **rpb;
    FNNODE_716 **rqb;
    FNNODE_716 **rpc;
    FNNODE_716 **rqc;
    FNSET_716 *ps;
    FNSET_716 *vs;
    FNSET_716 *pqs;
    EVNODE_716 *e1;
    EVNODE_716 *e0;
    EVINS_725 *pres;

    fn_1_18578((EVNODE_781 **)&tmp, (EVMAP_781 *)m, &key);
    it = tmp;
    e0 = (EVNODE_716 *)&m->root;
    e1 = e0;
    end = e1;
    if (it == end) {
        ps = &s;
        fn_1_19750(ps, &ca, &cb);
        fn_1_1B1AC(&p, key, &s);
        pq = &q;
        pq->key = p.key;
        pqs = &pq->set;
        fn_1_1964C((FNSET_781 *)pqs, (FNSET_781 *)&p.set);
        fn_1_18F1C((REGINS_725 *)&res, (REGMAP_708 *)m, (REGPAIR_708 *)&q);
        pres = &res;
        pres2 = pres;
        it = pres2->it;
        rp0 = &q.set.root;
        rpa = rp0;
        if (*rpa != 0) {
            rq0 = &q.set.root;
            rqa = rq0;
            fn_1_190B0((FNSET *)(TREE *)&q.set, (FNNODE *)(TREENODE *)*rqa);
        }
        rp1 = &p.set.root;
        rpb = rp1;
        if (*rpb != 0) {
            rq1 = &p.set.root;
            rqb = rq1;
            fn_1_190B0((FNSET *)(TREE *)&p.set, (FNNODE *)(TREENODE *)*rqb);
        }
        rp2 = &s.root;
        rpc = rp2;
        if (*rpc != 0) {
            rq2 = &s.root;
            rqc = rq2;
            fn_1_190B0((FNSET *)(TREE *)&s, (FNNODE *)(TREENODE *)*rqc);
        }
    }
    pr0 = &it->pair;
    vs = &pr0->set;
    fn_1_19510(&r, vs, &f);
    r2.it = r.it;
    r2.ok = r.ok;
    t30 = r2.it;
    r3.it = t30;
    r3.ok = (u8)(r2.ok & 0xFF);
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

void *fn_1_175E0(void *self)
{
    M784EVHUB *hub;

    lbl_1_bss_19C = self;
    hub = fn_1_1383C(sizeof(M784EVHUB));
    if (hub != 0) {
        M784EVHUB *h = hub;
        M784VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M784EVHUB *h3;
        M784EVHUB *h2;
        M784VEC *v;
        M784VEC *v2;

        h2 = h;
        fn_1_19070(h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1BFE0((M783PQ *)&h->queue, (u8 *)&t2, (M783PQ *)&vec);
        fn_1_1B55C(&vec, 0);
        lbl_1_bss_198 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_9F8;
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

#pragma dont_inline off
void fn_1_17888(EVHUB *volatile hub, M781QMSG *msg)
{
    M781CALLER ret;
    M781CALLER g;
    M781CALLER f;
    EVNODE_781 *volatile it;
    EVNODE_781 *volatile tmp;
    EVNODE_781 *volatile end;
    FNNODE_781 *volatile i;
    FNNODE_781 *volatile i0;
    FNNODE_781 *volatile last;
    FNNODE_781 *volatile last0;
    s32 (*volatile fnt)(void *f, void *arg);
    FNNODE_781 *volatile l1;
    FNNODE_781 *volatile b1;
    M781FUNCTOR *volatile key;
    void *volatile arg;
    EVNODE_781 *volatile e1;
    FNNODE_781 *volatile l2;
    FNNODE_781 *volatile b2;
    EVNODE_781 *volatile e0;
    EVPAIR_781 *volatile pp;
    M781CALLER *volatile pf0;
    FNNODE_781 *volatile l3;
    FNNODE_781 *volatile *volatile pl0;
    FNNODE_781 *volatile *volatile pi0;
    M781FUNCTOR **volatile kp0;
    FNSET_781 *set;
    M781FUNCTOR **kp;
    FNSET_781 *set2;
    M781CALLER *pf;
    M781CALLER *pf2;
    FNNODE_781 *volatile *pl1;
    FNNODE_781 *volatile *pl;
    FNNODE_781 *volatile *pl2;
    FNNODE_781 *volatile *pl3;
    FNNODE_781 **pbeg;
    FNNODE_781 *volatile *pb1;
    FNNODE_781 *volatile *pi;
    FNNODE_781 *volatile *pi2;
    FNNODE_781 *volatile *pi3;

    fn_1_18578((EVNODE_781 **)&tmp, (EVMAP_781 *) &hub->map, &msg->key);
    it = tmp;
    e0 = (EVNODE_781 *)&hub->map.root;
    e1 = e0;
    end = e1;
    if (it != end) {
        pp = &it->pair;
        set = &pp->set;
        set2 = set;
        if (set2->size != 0) {
            fnt = (s32 (*)(void *, void *))fn_1_17A50;
            f.fn = fnt;
            pf = &f;
            f.arg = msg;
            pf0 = &f;
            pf2 = &f;
            g = *pf2;
            l3 = (FNNODE_781 *)&set->root;
            l2 = l3;
            l1 = l2;
            pl1 = &l1;
            last0 = l1;
            pl0 = &last0;
            pl = pl0;
            pl2 = &last0;
            pl3 = &last0;
            last = *pl3;
            pbeg = &set->begin;
            b2 = *pbeg;
            b1 = b2;
            pb1 = &b1;
            i0 = b1;
            pi0 = &i0;
            pi = pi0;
            pi2 = &i0;
            pi3 = &i0;
            i = *pi3;
            (void)pf; /* MATCH HACK */
            (void)pf; /* MATCH HACK */
            (void)pl1; /* MATCH HACK */
            (void)pl1; /* MATCH HACK */
            (void)pl; /* MATCH HACK */
            (void)pl; /* MATCH HACK */
            (void)pl2; /* MATCH HACK */
            (void)pl2; /* MATCH HACK */
            (void)pb1; /* MATCH HACK */
            (void)pb1; /* MATCH HACK */
            (void)pi; /* MATCH HACK */
            (void)pi; /* MATCH HACK */
            (void)pi2; /* MATCH HACK */
            (void)pi2; /* MATCH HACK */
            while (i != last) {
                kp0 = &i->key;
                kp = kp0;
                arg = g.arg;
                key = *kp;
                g.fn(key, arg);
                fn_1_18684((FNNODE_781 **)&i);
            }
            ret.fn = g.fn;
            ret.arg = g.arg;
            return;
        }
    }
    printf((char *)lbl_1_data_948, msg->key);
}
#pragma dont_inline on

#pragma dont_inline off
#pragma cplusplus on
s32 fn_1_17A50(M781FUNCTOR *volatile f, void *volatile arg)
{
    ((M725VFunctor *)f)->Call(arg);
    return 0;
}
#pragma cplusplus off
#pragma dont_inline on

#pragma dont_inline off
void fn_1_17A90(M781QMSG *msg, f32 delay)
{
    M781QENT ent;
    M725_EV_POST_STACK_A
    EVHUB *volatile hubt;
    M781QENT *volatile qp;
    M725_EV_POST_STACK_B
    EVHUB *hub;
    M725_EV_POST_REGS

    hubt = lbl_1_bss_198;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_9F8) {
            f32 t = hub->time + delay;

            ent.msg = *msg;
            ent.time = t;
            qp = &ent;
            fn_1_1BF4C((M783PQ *)&hub->queue, (M783QENT *)qp);
        } else {
            M725_EV_POST_FIRE(hub, msg)
            printf((char *)lbl_1_data_948, msg->key);
        }
    }
}
#pragma dont_inline on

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
void *fn_1_17D28(void *p, s16 del)
{
#define self ((M784FUNCTOR *)p)
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;

    if (self != 0) {

        self->vtbl = (void *)&lbl_1_data_980;
        tmp = lbl_1_bss_198;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M784FUNCTOR *fp;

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
                fn_1_184DC(s, &fp);
                fn_1_18684(&it);
            }
        }
        if (self != 0) {
            self->vtbl = (void *)&lbl_1_data_990;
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

#pragma dont_inline off
void fn_1_17E68(s32 a, s32 b, s32 *c, f32 delay)
{
    M781QMSG msg = { 0, 0, 0 };
    M781QENT ent;
    M725_EV_POST_STACK_A
    EVHUB *volatile hubt;
    M781QENT *volatile qp;
    M725_EV_POST_STACK_B
    EVHUB *hub;
    FNSET_781 *set;
    EVHUB *hub2;
    M725_EV_POST_REGS2

    msg.key = a;
    msg.b = b;
    msg.c = c;
    hubt = lbl_1_bss_198;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_9F8) {
            f32 t = hub->time + delay;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1BF4C((M783PQ *)&hub->queue, (M783QENT *)qp);
        } else {
            hub2 = hub;
            M725_EV_POST_FIRE(hub2, &msg)
            printf((char *)lbl_1_data_948, msg.key);
        }
    }
}
#pragma dont_inline on

#pragma dont_inline off
void fn_1_1812C(s32 a, s32 b, f32 delay)
{
    M781QMSG msg = { 0, 0, 0 };
    M781QENT ent;
    M725_EV_POST_STACK_A
    EVHUB *volatile hubt;
    M781QENT *volatile qp;
    M725_EV_POST_STACK_B
    EVHUB *hub;
    FNSET_781 *set;
    EVHUB *hub2;
    M725_EV_POST_REGS2

    msg.key = a;
    msg.b = b;
    hubt = lbl_1_bss_198;
    hub = hubt;
    if (hub != 0) {
        if (delay > lbl_1_rodata_9F8) {
            f32 t = hub->time + delay;

            ent.msg = msg;
            ent.time = t;
            qp = &ent;
            fn_1_1BF4C((M783PQ *)&hub->queue, (M783QENT *)qp);
        } else {
            hub2 = hub;
            M725_EV_POST_FIRE(hub2, &msg)
            printf((char *)lbl_1_data_948, msg.key);
        }
    }
}
#pragma dont_inline on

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
#pragma dont_inline off
void fn_1_18684(void *itp)
{
    if ((*(SPRNODE_781 **)itp)->right != 0) {
        SPRNODE_781 *x = (*(SPRNODE_781 **)itp)->right;
        SPRNODE_781 *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *(SPRNODE_781 **)itp = y;
    } else {
        u32 *pp;
        SPRNODE_781 *a;
        SPRNODE_781 *b;
        u32 *pq;
        SPRNODE_781 *g;
        u32 *pe;
        SPRNODE_781 *h;
        SPRNODE_781 *e;
        SPRNODE_781 *f;

        goto test;
    body:
        pp = &(*(SPRNODE_781 **)itp)->parent;
        a = (SPRNODE_781 *)(*pp & ~1);
        b = a;
        *(SPRNODE_781 **)itp = b;
    test:
        pq = &(*(SPRNODE_781 **)itp)->parent;
        g = (SPRNODE_781 *)(*pq & ~1);
        h = g;
        if (*(SPRNODE_781 **)itp != h->left) {
            goto body;
        }
        pe = &(*(SPRNODE_781 **)itp)->parent;
        e = (SPRNODE_781 *)(*pe & ~1);
        f = e;
        *(SPRNODE_781 **)itp = f;
    }
}
#pragma dont_inline on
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

asm void *fn_1_18F18()
{
    nofralloc
    blr
}

#pragma dont_inline off
REGINS_725 *fn_1_18F1C(REGINS_725 *out, REGMAP_708 *m, REGPAIR_708 *pair)
{
    REGNODE_708 *pred = NULL;
    REGNODE_708 **ra = &m->root;
    REGNODE_708 *parent = (REGNODE_708 *)ra;
    u8 left;
    u8 upd;
    REGNODE_708 **cr = &m->root;
    REGNODE_708 **cr2 = cr;
    REGNODE_708 *cur = *cr2;
    REGNODE_708 *volatile vt;
    REGNODE_708 *volatile vp;
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(pair->key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < pair->key) != 0)) {
        cur = (REGNODE_708 *)fn_1_19878((EVMAP_708 *)m, (EVNODE_708 *)parent, left, upd, (EVPAIR_708 *)pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_9A2 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_9A3 & 0xFF); /* MATCH HACK */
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
FNINS_725 *fn_1_19510(FNINS_725 *out, FNSET_716 *s, FUNCTOR **key)
{
    FNNODE_716 *pred = NULL;
    FNNODE_716 **ra = &s->root;
    FNNODE_716 *parent = (FNNODE_716 *)ra;
    u8 left;
    u8 upd;
    FNNODE_716 **cr = &s->root;
    FNNODE_716 **cr2 = cr;
    FNNODE_716 *cur = *cr2;
    FNNODE_716 *volatile vt;
    FNNODE_716 *volatile vp;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        if ((u8)((u32)*key < (u32)cur->key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (u8)((u32)pred->key < (u32)*key) != 0) {
        cur = fn_1_199B8(s, parent, left, upd, key);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_9A0 & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_9A1 & 0xFF); /* MATCH HACK */
    return out;
}

#pragma dont_inline on
FNSET_781 *fn_1_1964C(FNSET_781 *dst, FNSET_781 *src)
{
    FNNODE_781 **volatile tr;
    u32 volatile t18;
    FNNODE_781 **volatile t14;
    FNNODE_781 **volatile t10;
    FNNODE_781 **volatile tx;
    u32 volatile t8;
    FNNODE_781 *x;
    u32 *par;
    FNNODE_781 **pbeg;
    FNNODE_781 **xr;
    FNNODE_781 **sc;
    FNNODE_781 **sp;
    FNNODE_781 **rp;
    FNNODE_781 **pp;
    FNNODE_781 **pb;
    u32 rv;
    FNNODE_781 *y;
    FNNODE_781 *cr;
    FNNODE_781 *sroot;

    dst->size = src->size;
    dst->root = src->root;
    dst->begin = src->begin;
    sc = &src->root;
    cr = *sc;
    if (cr != 0) {
        sp = &src->root;
        sroot = *sp;
        tr = &dst->root;
        rp = tr;
        *rp = (FNNODE_781 *)fn_1_19B04((FNSET *)dst, (FNNODE *)sroot);
        t18 = (u32)&dst->root;
        rv = t18;
        t14 = &dst->root;
        pp = t14;
        par = &(*pp)->parent;
        *par = rv | (*par & 1);
        t10 = &dst->begin;
        pbeg = t10;
        tx = &dst->root;
        xr = tx;
        x = *xr;
        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *pbeg = y;
    } else {
        t8 = (u32)&dst->root;
        pb = &dst->begin;
        *pb = (FNNODE_781 *)t8;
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
EVNODE_708 *fn_1_19878(EVMAP_708 *m, EVNODE_708 *parent, volatile u8 left, volatile u8 upd, EVPAIR_708 *volatile pair) /* MATCH HACK */
{
    EVNODE_708 *nn;
    EVNODE_708 *nn2;
    EVNODE_708 *nn3;
    s32 maxn = -1;
    EVMAP_708 *ms = m;
    u32 sz = ms->size;

    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_9D3);
        fn_800F6464();
    }
    {
        EVNODE_708 **ra = &m->root;
        EVNODE_708 **volatile rp0 = ra; // MATCH HACK
    }
    nn = fn_1_1383C(0x1C);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_9B9);
        fn_800F6464();
    }
    nn2 = nn;
    nn3 = nn2;
    {
        EVMAP_708 *ma = m;

        fn_1_1B3E8(ma, &nn3->pair, pair);
    }
    nn3->left = nn3->right = NULL;
    nn3->parent = (u32)parent | (nn3->parent & 1);
    if (left != 0) {
        parent->left = nn3;
    } else {
        parent->right = nn3;
    }
    {
        s32 *sp = &m->size;

        (*sp)++;
    }
    {
        EVNODE_708 **ra2 = &m->root;
        EVNODE_708 **rp = ra2;

        fn_1_12EBC((SPRNODE_781 *)nn3, (SPRNODE_781 *)*rp);
    }
    if (upd != 0) {
        EVNODE_708 **bp = &m->begin;

        *bp = nn3;
    }
    return nn3;
}

FNNODE_716 *fn_1_199B8(FNSET_716 *s, FNNODE_716 *parent, u8 left, u8 upd, FUNCTOR **key)
{
    FNNODE_716 *nn;
    FNNODE_716 *nn2;
    FNSET_716 *sc;
    FNSET_716 *sp;
    FNNODE_716 **rp;
    FNNODE_716 **bp;
    FNNODE_716 *nt;
    s32 maxn = -1;
    u32 sz;
    FNNODE_716 **t0;
    FUNCTOR **dst;
    FNNODE_716 **rq;
    FNNODE_716 **volatile tv;
    FUNCTOR **volatile dv;

    sc = s;
    sz = sc->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_9D3);
        fn_800F6464();
    }
    t0 = (FNNODE_716 **)&s->root;
    tv = t0;
    nn = fn_1_1383C(0x10);
    if (nn == 0) {
        fprintf(&__files[2], lbl_1_data_9B9);
        fn_800F6464();
    }
    nt = nn;
    nn2 = nt;
    dst = &nn2->key;
    (dv = dst) != 0 ? (void)(*dv = *key) : (void)0;
    nn2->left = nn2->right = NULL;
    nn2->parent = (u32)parent | (nn2->parent & 1);
    if (left != 0) {
        parent->left = nn2;
    } else {
        parent->right = nn2;
    }
    sp = s;
    sp->size++;
    rq = &s->root;
    rp = rq;
    fn_1_12EBC((SPRNODE_781 *)(SPRNODE *)nn2, (SPRNODE_781 *)(SPRNODE *)*rp);
    if (upd != 0) {
        bp = &s->begin;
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
void fn_1_1A290(FNSET_716 *s, FNNODE_716 **it)
{
    FNNODE_716 *volatile bg;
    FNNODE_716 *volatile a;
    FNNODE_716 *volatile b;
    FNNODE_716 *volatile g;
    FNNODE_716 *volatile a2;
    FNNODE_716 *volatile b2;
    FNNODE_716 **volatile rp;
    FNNODE_716 *x;
    FNNODE_716 *node;
    FNNODE_716 **pbeg;
    FNNODE_716 **src;
    u32 *pq;
    u32 *pp;
    u32 *pq2;
    FNNODE_716 **pb;
    FNNODE_716 *g2;
    FNNODE_716 **r;
    u32 *sp;
    FNNODE_716 *b0;
    FNNODE_716 *y;

    node = *it;
    pb = &s->begin;
    b0 = *pb;
    bg = b0;
    if (*it == bg) {
        /* ++begin: the in-order successor of the erased node */
        pbeg = &s->begin;
        if ((*it)->right != 0) {
            x = (*it)->right;
            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            goto climb; /* MATCH HACK */
            do {
                pq = &(*it)->parent;
                a = (FNNODE_716 *)(*pq & ~1);
                b = a;
                *it = b;
            climb:
                pp = &(*it)->parent;
                g = (FNNODE_716 *)(*pp & ~1);
                g2 = g;
            } while (*it != g2->left);
            pq2 = &(*it)->parent;
            a2 = (FNNODE_716 *)(*pq2 & ~1);
            b2 = a2;
            *it = b2;
        }
        src = it;
        *pbeg = *src;
    }
    rp = &s->root;
    r = rp;
    fn_1_1A3CC((SPRNODE_781 *)node, (SPRNODE_781 *)*r);
    fn_1_1393C((void *)node);
    (void)node; /* MATCH HACK */
    sp = &s->size;
    (*sp)--;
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
#pragma dont_inline off
#pragma cplusplus on
void fn_1_1A3CC(SPRNODE_781 *z, SPRNODE_781 *root)
{
    u32 *volatile s184;
    u32 *volatile s180;
    u32 *volatile s17c;
    u32 *volatile s178;
    SPRNODE_781 *volatile s174;
    u32 *volatile s170;
    u32 *volatile s16c;
    u32 *volatile s168;
    u32 *volatile s164;
    u32 *volatile s160;
    SPRNODE_781 *volatile s15c;
    u32 *volatile s158;
    SPRNODE_781 *volatile s154;
    SPRNODE_781 *volatile s150;
    SPRNODE_781 *volatile s14c;
    SPRNODE_781 *volatile s148;
    SPRNODE_781 *volatile s144;
    SPRNODE_781 *volatile s140;
    SPRNODE_781 *volatile s13c;
    SPRNODE_781 *volatile s138;
    SPRNODE_781 *volatile s134;
    SPRNODE_781 *volatile s130;
    SPRNODE_781 *volatile s12c;
    SPRNODE_781 *volatile s128;
    u32 *volatile s124;
    u32 *volatile s120;
    u32 *volatile s11c;
    u32 *volatile s118;
    u32 *volatile s114;
    SPRNODE_781 *volatile s110;
    u32 *volatile s10c;
    u32 *volatile s108;
    SPRNODE_781 *volatile s104;
    u32 *volatile s100;
    u32 *volatile sfc;
    SPRNODE_781 *volatile sf8;
    u32 *volatile sf4;
    u32 *volatile sf0;
    SPRNODE_781 *volatile sec;
    u32 *volatile se8;
    u32 *volatile se4;
    SPRNODE_781 *volatile se0;
    u32 *volatile sdc;
    u32 *volatile sd8;
    SPRNODE_781 *volatile sd4;
    SPRNODE_781 *volatile sd0;
    SPRNODE_781 *volatile scc;
    SPRNODE_781 *volatile sc8;
    SPRNODE_781 *volatile sc4;
    SPRNODE_781 *volatile sc0;
    SPRNODE_781 *volatile sbc;
    SPRNODE_781 *volatile sb8;
    SPRNODE_781 *volatile sb4;
    SPRNODE_781 *volatile sb0;
    SPRNODE_781 *volatile sac;
    SPRNODE_781 *volatile sa8;
    SPRNODE_781 *volatile sa4;
    SPRNODE_781 *volatile sa0;
    SPRNODE_781 *volatile s9c;
    SPRNODE_781 *volatile s98;
    SPRNODE_781 *volatile s94;
    SPRNODE_781 *volatile s90;
    SPRNODE_781 *volatile s8c;
    SPRNODE_781 *volatile s88;
    SPRNODE_781 *volatile s84;
    SPRNODE_781 *volatile s80;
    SPRNODE_781 *volatile s7c;
    SPRNODE_781 *volatile s78;
    SPRNODE_781 *volatile s74;
    SPRNODE_781 *volatile s70;
    SPRNODE_781 *volatile s6c;
    SPRNODE_781 *volatile s68;
    SPRNODE_781 *volatile s64;
    SPRNODE_781 *volatile s60;
    SPRNODE_781 *volatile s5c;
    SPRNODE_781 *volatile s58;
    SPRNODE_781 *volatile s54;
    SPRNODE_781 *volatile s50;
    SPRNODE_781 *volatile s4c;
    SPRNODE_781 *volatile s48;
    SPRNODE_781 *volatile s44;
    SPRNODE_781 *volatile s40;
    SPRNODE_781 *volatile s3c;
    SPRNODE_781 *volatile s38;
    SPRNODE_781 *volatile s34;
    SPRNODE_781 *volatile s30;
    bool volatile left;
    bool volatile black;
    u8 volatile b2b;
    u8 volatile b2a;
    u8 volatile b29;
    u8 volatile b28;
    u8 volatile b27;
    u8 volatile b26;
    u8 volatile b25;
    u8 volatile b24;
    u8 volatile b23;
    u8 volatile b22;
    u8 volatile b21;
    u8 volatile b20;
    u8 volatile b1f;
    u8 volatile b1e;
    u8 volatile b1d;
    u8 volatile b1c;
    u8 volatile b1b;
    u8 volatile b1a;
    u8 volatile b19;
    u8 volatile b18;
    u8 volatile b17;
    u8 volatile b16;
    u8 volatile b15;
    u8 volatile b14;
    u8 volatile b13;
    u8 volatile b12;
    u8 volatile b11;
    u8 volatile b10;
    u8 volatile bf;
    u8 volatile be;
    u8 volatile bd;
    u8 volatile bc;
    u8 volatile bb;
    u8 volatile ba;
    u8 volatile b9;
    u8 volatile b8;
    SPRNODE_781 *xp;
    SPRNODE_781 *w;
    SPRNODE_781 *w2;
    SPRNODE_781 *y;
    SPRNODE_781 *x;
    SPRNODE_781 *r26;
    SPRNODE_781 *r25;
    SPRNODE_781 *r24;
    SPRNODE_781 *r23;
    SPRNODE_781 *r22;
    SPRNODE_781 *r21;
    SPRNODE_781 *n20;
    SPRNODE_781 *wl;

    y = z;
    if (z->left != 0 && z->right != 0) {
        /* ++iterator: the in-order successor */
        if (y->right != 0) {
            s128 = y->right;
            while (s128->left != 0) {
                s128 = s128->left;
            }
            s12c = s128;
            y = s12c;
        } else {
            goto climb; /* MATCH HACK */
            do {
                s124 = &y->parent;
                sd0 = (SPRNODE_781 *)(*s124 & ~1);
                scc = sd0;
                y = scc;
            climb:
                s120 = &y->parent;
                sc8 = (SPRNODE_781 *)(*s120 & ~1);
                sc4 = sc8;
            } while (y != sc4->left);
            s11c = &y->parent;
            sc0 = (SPRNODE_781 *)(*s11c & ~1);
            sbc = sc0;
            y = sbc;
        }
    }
    if (y->left != 0) {
        sb8 = y->left;
    } else {
        sb8 = y->right;
    }
    x = sb8;
    s184 = &y->parent;
    sb4 = (SPRNODE_781 *)(*s184 & ~1);
    sb0 = sb4;
    xp = sb0;
    if (x != 0) {
        x->parent = (u32)xp | (x->parent & 1);
    }
    s180 = &y->parent;
    sac = (SPRNODE_781 *)(*s180 & ~1);
    sa8 = sac;
    if (y == sa8->left) {
        s17c = &y->parent;
        sa4 = (SPRNODE_781 *)(*s17c & ~1);
        sa0 = sa4;
        sa0->left = x;
        left = 1;
    } else {
        s178 = &y->parent;
        s9c = (SPRNODE_781 *)(*s178 & ~1);
        s98 = s9c;
        s98->right = x;
        left = 0;
    }
    s174 = y;
    b28 = (u8)((s174->parent & 1) != 0);
    b27 = (u8)(b28 & 0xFF);
    b26 = b27;
    black = b26 == 0;
    if (y != z) {
        s170 = &y->parent;
        *s170 = (z->parent & ~1) | (*s170 & 1);
        s16c = &y->parent;
        s94 = (SPRNODE_781 *)(*s16c & ~1);
        s90 = s94;
        if (z == s90->left) {
            s168 = &y->parent;
            s8c = (SPRNODE_781 *)(*s168 & ~1);
            s88 = s8c;
            s88->left = y;
        } else {
            s164 = &y->parent;
            s84 = (SPRNODE_781 *)(*s164 & ~1);
            s80 = s84;
            s80->right = y;
        }
        y->left = z->left;
        if (y->left != 0) {
            s15c = y;
            s160 = &y->left->parent;
            *s160 = (u32)s15c | (*s160 & 1);
        } else {
            xp = y;
        }
        y->right = z->right;
        if (y->right != 0) {
            s154 = y;
            s158 = &y->right->parent;
            *s158 = (u32)s154 | (*s158 & 1);
        } else {
            xp = y;
        }
        b25 = (u8)((z->parent & 1) != 0);
        b24 = (u8)(b25 & 0xFF);
        b2b = b24;
        n20 = y;
        if (b2b != 0) {
            n20->parent |= 1;
        } else {
            n20->parent &= ~1;
        }
        if (root == z) {
            root = y;
        }
    } else if (x == 0 && z == root) {
        black = 0;
    }
    if (black != 0) {
        goto test; /* MATCH HACK */
    body:
        if (left != 0) {
            w = xp->right;
            b23 = (u8)((w->parent & 1) != 0);
            b22 = (u8)(b23 & 0xFF);
            if (b22 == 1) {
                w->parent &= ~1;
                xp->parent |= 1;
                r26 = xp->right;
                if (root == xp) {
                    root = r26;
                }
                xp->right = r26->left;
                if (r26->left != 0) {
                    s118 = &r26->left->parent;
                    *s118 = (u32)xp | (*s118 & 1);
                }
                s114 = &r26->parent;
                *s114 = (xp->parent & ~1) | (*s114 & 1);
                s7c = (SPRNODE_781 *)(xp->parent & ~1);
                if (xp == s7c->left) {
                    s78 = (SPRNODE_781 *)(xp->parent & ~1);
                    s78->left = r26;
                } else {
                    s74 = (SPRNODE_781 *)(xp->parent & ~1);
                    s74->right = r26;
                }
                r26->left = xp;
                s110 = r26;
                xp->parent = (u32)s110 | (xp->parent & 1);
                w = xp->right;
            }
            if (w->left != 0) {
                s150 = w->left;
                b21 = (u8)((s150->parent & 1) != 0);
                b20 = (u8)(b21 & 0xFF);
                b1f = b20;
                if (b1f != 0) {
                    goto farL;
                }
            }
            if (w->right != 0) {
                s14c = w->right;
                b1e = (u8)((s14c->parent & 1) != 0);
                b1d = (u8)(b1e & 0xFF);
                b1c = b1d;
                if (b1c != 0) {
                    goto farL;
                }
            }
            {
                w->parent |= 1;
                x = xp;
                s70 = (SPRNODE_781 *)(x->parent & ~1);
                xp = s70;
                left = x == xp->left;
                goto test;
            }
            farL:
            {
                if (w->right != 0) {
                    s148 = w->right;
                    b1b = (u8)((s148->parent & 1) != 0);
                    b1a = (u8)(b1b & 0xFF);
                    b19 = b1a;
                    if (b19 != 0) {
                        goto skipL;
                    }
                }
                {
                    wl = w->left;
                    wl->parent &= ~1;
                    w->parent |= 1;
                    r25 = w->left;
                    if (root == w) {
                        root = r25;
                    }
                    w->left = r25->right;
                    if (r25->right != 0) {
                        s10c = &r25->right->parent;
                        *s10c = (u32)w | (*s10c & 1);
                    }
                    s108 = &r25->parent;
                    *s108 = (w->parent & ~1) | (*s108 & 1);
                    s6c = (SPRNODE_781 *)(w->parent & ~1);
                    if (w == s6c->left) {
                        s68 = (SPRNODE_781 *)(w->parent & ~1);
                        s68->left = r25;
                    } else {
                        s64 = (SPRNODE_781 *)(w->parent & ~1);
                        s64->right = r25;
                    }
                    r25->right = w;
                    s104 = r25;
                    w->parent = (u32)s104 | (w->parent & 1);
                    w = xp->right;
                }
            skipL:
                b18 = (u8)((xp->parent & 1) != 0);
                b17 = (u8)(b18 & 0xFF);
                b2a = b17;
                if (b2a != 0) {
                    w->parent |= 1;
                } else {
                    w->parent &= ~1;
                }
                xp->parent &= ~1;
                s144 = w->right;
                s144->parent = s144->parent & ~1;
                r24 = xp->right;
                if (root == xp) {
                    root = r24;
                }
                xp->right = r24->left;
                if (r24->left != 0) {
                    s100 = &r24->left->parent;
                    *s100 = (u32)xp | (*s100 & 1);
                }
                sfc = &r24->parent;
                *sfc = (xp->parent & ~1) | (*sfc & 1);
                s60 = (SPRNODE_781 *)(xp->parent & ~1);
                if (xp == s60->left) {
                    s5c = (SPRNODE_781 *)(xp->parent & ~1);
                    s5c->left = r24;
                } else {
                    s58 = (SPRNODE_781 *)(xp->parent & ~1);
                    s58->right = r24;
                }
                r24->left = xp;
                sf8 = r24;
                xp->parent = (u32)sf8 | (xp->parent & 1);
                x = root;
            }
        } else {
            w2 = xp->left;
            b16 = (u8)((w2->parent & 1) != 0);
            b15 = (u8)(b16 & 0xFF);
            if (b15 == 1) {
                w2->parent &= ~1;
                xp->parent |= 1;
                r23 = xp->left;
                if (root == xp) {
                    root = r23;
                }
                xp->left = r23->right;
                if (r23->right != 0) {
                    sf4 = &r23->right->parent;
                    *sf4 = (u32)xp | (*sf4 & 1);
                }
                sf0 = &r23->parent;
                *sf0 = (xp->parent & ~1) | (*sf0 & 1);
                s54 = (SPRNODE_781 *)(xp->parent & ~1);
                if (xp == s54->left) {
                    s50 = (SPRNODE_781 *)(xp->parent & ~1);
                    s50->left = r23;
                } else {
                    s4c = (SPRNODE_781 *)(xp->parent & ~1);
                    s4c->right = r23;
                }
                r23->right = xp;
                sec = r23;
                xp->parent = (u32)sec | (xp->parent & 1);
                w2 = xp->left;
            }
            if (w2->left != 0) {
                s140 = w2->left;
                b14 = (u8)((s140->parent & 1) != 0);
                b13 = (u8)(b14 & 0xFF);
                b12 = b13;
                if (b12 != 0) {
                    goto farR;
                }
            }
            if (w2->right != 0) {
                s13c = w2->right;
                b11 = (u8)((s13c->parent & 1) != 0);
                b10 = (u8)(b11 & 0xFF);
                bf = b10;
                if (bf != 0) {
                    goto farR;
                }
            }
            {
                w2->parent |= 1;
                x = xp;
                s48 = (SPRNODE_781 *)(x->parent & ~1);
                xp = s48;
                left = x == xp->left;
                goto test;
            }
            farR:
            {
                if (w2->left != 0) {
                    s138 = w2->left;
                    be = (u8)((s138->parent & 1) != 0);
                    bd = (u8)(be & 0xFF);
                    bc = bd;
                    if (bc != 0) {
                        goto skipR;
                    }
                }
                {
                    s134 = w2->right;
                    s134->parent = s134->parent & ~1;
                    w2->parent |= 1;
                    r22 = w2->right;
                    if (root == w2) {
                        root = r22;
                    }
                    w2->right = r22->left;
                    if (r22->left != 0) {
                        se8 = &r22->left->parent;
                        *se8 = (u32)w2 | (*se8 & 1);
                    }
                    se4 = &r22->parent;
                    *se4 = (w2->parent & ~1) | (*se4 & 1);
                    s44 = (SPRNODE_781 *)(w2->parent & ~1);
                    if (w2 == s44->left) {
                        s40 = (SPRNODE_781 *)(w2->parent & ~1);
                        s40->left = r22;
                    } else {
                        s3c = (SPRNODE_781 *)(w2->parent & ~1);
                        s3c->right = r22;
                    }
                    r22->left = w2;
                    se0 = r22;
                    w2->parent = (u32)se0 | (w2->parent & 1);
                    w2 = xp->left;
                }
            skipR:
                bb = (u8)((xp->parent & 1) != 0);
                ba = (u8)(bb & 0xFF);
                b29 = ba;
                if (b29 != 0) {
                    w2->parent |= 1;
                } else {
                    w2->parent &= ~1;
                }
                xp->parent &= ~1;
                s130 = w2->left;
                s130->parent = s130->parent & ~1;
                r21 = xp->left;
                if (root == xp) {
                    root = r21;
                }
                xp->left = r21->right;
                if (r21->right != 0) {
                    sdc = &r21->right->parent;
                    *sdc = (u32)xp | (*sdc & 1);
                }
                sd8 = &r21->parent;
                *sd8 = (xp->parent & ~1) | (*sd8 & 1);
                s38 = (SPRNODE_781 *)(xp->parent & ~1);
                if (xp == s38->left) {
                    s34 = (SPRNODE_781 *)(xp->parent & ~1);
                    s34->left = r21;
                } else {
                    s30 = (SPRNODE_781 *)(xp->parent & ~1);
                    s30->right = r21;
                }
                r21->right = xp;
                sd4 = r21;
                xp->parent = (u32)sd4 | (xp->parent & 1);
                x = root;
            }
        }
    test:
        if (x != root) {
            if (x == 0) {
                goto body;
            }
            b9 = (u8)((x->parent & 1) != 0);
            b8 = (u8)(b9 & 0xFF);
            if (b8 == 0) {
                goto body;
            }
        }
        if (x != 0) {
            x->parent &= ~1;
        }
    }
}
#pragma cplusplus off
#pragma dont_inline on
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

asm void *fn_1_1B358()
{
    nofralloc
    blr
}

asm void *fn_1_1B35C()
{
    nofralloc
    blr
}

asm void fn_1_1B360()
{
    nofralloc
    blr
}

asm void *fn_1_1B364()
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
void fn_1_1B5E8(M784VEC *vp)
{
#define v ((M784VEC *)vp)
    M784QENT *it;
    M784QENT *begin;
    M784QENT *pe;
    M784QENT **pd;

    pd = (M784QENT **)&v->data;
    begin = *pd;
    it = begin + v->count;
    while (it > begin) {
        pe = --it;
        (void)pe; /* MATCH HACK */
        (void)pe; /* MATCH HACK */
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
#pragma dont_inline off
void fn_1_1B644(M783PQ *q, M783QENT *first, M783QENT *volatile last, u8 *a)
{
    M783PQ *volatile qb;
    volatile s32 m0;
    volatile s32 m1;
    volatile s32 m2;
    M783PQ *volatile qa;
    M783QENT *volatile dv;
    M783QENT *volatile dst;
    M783QENT *volatile r1;
    M783QENT *volatile r2;
    u8 al;
    u8 al2;
    M783QENT *d2;
    M783QENT *p;
    u32 n;
    M783QENT *cur;
    M783QENT **pd;
    M783QENT *buf;
    M783PQ *qc;
    M783QENT **pd2;
    M783QENT *b2;
    s32 n0;
    s32 n1;
    s32 n2;
    M783PQ *qq;

    al2 = al; /* MATCH HACK */
    n0 = last - first;
    n1 = n0;
    n2 = n1;
    n = n2;
    qq = q;
    (void)qq; /* MATCH HACK */
    m0 = 0x0FFFFFFF;
    m1 = m0;
    m2 = m1;
    if ((u32)q->count > (u32)m2) {
        fprintf(&__files[2], lbl_1_data_9A4);
        fn_800F6464();
    }
    if (n != 0) {
        pd = &q->data;
        qa = q;
        qb = qa;
        buf = fn_1_1383C(n << 4);
        if (buf == 0) {
            fprintf(&__files[2], lbl_1_data_9B9);
            fn_800F6464();
        }
        b2 = buf;
        *pd = b2;
        qc = q;
        qc->cap = n;
        pd2 = &q->data;
        dv = *pd2;
        cur = dv;
        for (; first != last; first++) {
            dst = cur;
            p = dst;
            if (p != 0) {
                d2 = p;
                d2->msg = first->msg;
                d2->time = first->time;
                r1 = d2;
                r2 = r1;
                p = r2;
            }
            cur++;
            q->count++;
        }
    }
}
#pragma dont_inline on
#undef QENT_COPY

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;
#pragma dont_inline off
void fn_1_1B7C4(M784VEC *v, M783QENT *volatile pos, u32 n, M783QENT *val)
{
    M784VEC tmp;
    volatile u32 maxn;
    volatile s32 after;
    M783QENT *volatile p3;
    volatile u32 newCount;
    M783QENT *volatile oldEnd;
    volatile u32 k;
    M784VEC *volatile vv4;
    M784VEC *volatile tpx;
    M783QENT *volatile nb2;
    M783QENT *volatile nbuf;
    M783QENT *volatile dB1;
    M783QENT *volatile dB2;
    M783QENT *volatile qb;
    M783QENT *volatile pb;
    M783QENT *volatile dR1;
    M783QENT *volatile dR2;
    M783QENT *volatile dR3;
    M783QENT *volatile e;
    M783QENT *volatile b0;
    M783QENT *volatile dd;
    volatile s32 sw2;
    volatile s32 sw3;
    M783QENT *volatile itt;
    volatile s32 sw1;
    M784VEC *volatile vv;
    volatile u32 m0;
    volatile u32 m1;
    volatile u32 m2;
    M784VEC *volatile v2;
    volatile u32 cap0;
    void **volatile pd;
    M783QENT *volatile t;
    M783QENT *volatile a1;
    M783QENT *volatile a2;
    M783QENT *volatile a3;
    M783QENT *volatile a4;
    M783QENT *volatile b1;
    M783QENT *volatile b2;
    M783QENT *volatile b3;
    M783QENT *volatile b4;
    M783QENT *volatile c1;
    M783QENT *volatile c2;
    M783QENT *volatile c3;
    M783QENT *volatile c4;
    M784VEC *volatile v3;
    M784VEC *volatile vv4a;
    M784VEC *volatile v5;
    M784VEC *volatile v6;
    volatile u32 cp1;
    M784VEC *volatile tp;
    void **volatile pd2;
    M783QENT *volatile old0;
    void **volatile pd3;
    M783QENT *volatile t3;
    M783QENT *volatile r1;
    M783QENT *volatile r2;
    M783QENT *volatile r3;
    M783QENT *volatile r4;
    M783QENT *volatile s1;
    M783QENT *volatile s2;
    M783QENT *volatile s3;
    M783QENT *volatile s4;
    M783QENT *volatile u1;
    M783QENT *volatile u2;
    M783QENT *volatile u3;
    M783QENT *volatile u4;
    M783QENT *end;
    M783QENT *p;
    M783QENT *q;
    M783QENT *q2;
    M783QENT *val2;
    M783QENT *d1;
    M783QENT *pn;
    M783QENT *dst24;
    M783QENT *src23;
    M783QENT *tailp;
    M783QENT *q3;
    u32 cap;

    if (n == 0) {
        return;
    }
    vv = v;
    m0 = 0x0FFFFFFF;
    m1 = m0;
    m2 = m1;
    maxn = m2;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], (char *)lbl_1_data_9EE);
        fn_800F6464();
    }
    v2 = v;
    cap0 = v2->unk0;
    if (v->count + n <= cap0) {
        pd = &v->data;
        t = (M783QENT *)*pd + v->count;
        end = t;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                QCONS751(a1, a2, a3, a4, d1, p, val)
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                QCONS751(b1, b2, b3, b4, dB1, p, q)
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            p3 = end;
            while (q2 < end) {
                QCONS751(c1, c2, c3, c4, dB2, p3, q2)
                q2++;
                p3++;
                v->count++;
            }
            if (end - (after - n) <= val2 && val2 < end) {
                val2 += n;
            }
            pb = end;
            qb = pos + (after - n);
            while (qb > pos) {
                src23 = qb - 1;
                qb = src23;
                dst24 = pb - 1;
                pb = dst24;
                QENT_COPY(dst24, src23)
            }
        }
        k = n;
        tailp = pos;
        while (k != 0) {
            QENT_COPY(tailp, val2)
            tailp++;
            k--;
        }
    } else {
        vv4a = v;
        vv4 = vv4a;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = 0;
        newCount = v->count + n;
        v5 = v;
        if ((u32)v5->unk0 != 0) {
            v6 = v;
            cp1 = v6->unk0;
        } else {
            cp1 = 1;
        }
        cap = cp1;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        tpx = &tmp;
        nbuf = fn_1_1383C(cap << 4);
        if (nbuf == 0) {
            fprintf(&__files[2], (char *)lbl_1_data_9B9);
            fn_800F6464();
        }
        nb2 = nbuf;
        tmp.data = nb2;
        tp = &tmp;
        tp->unk0 = cap;
        pn = tmp.data;
        pd2 = &v->data;
        old0 = *pd2;
        q3 = old0;
        pd3 = &v->data;
        t3 = (M783QENT *)*pd3 + v->count;
        oldEnd = t3;
        while (q3 < pos) {
            QCONS751(r1, r2, r3, r4, dR1, pn, q3)
            q3++;
            pn++;
            tmp.count++;
        }
        while (n != 0) {
            QCONS751(s1, s2, s3, s4, dR2, pn, val)
            pn++;
            n--;
            tmp.count++;
        }
        while (q3 < oldEnd) {
            QCONS751(u1, u2, u3, u4, dR3, pn, q3)
            q3++;
            pn++;
            tmp.count++;
        }
        if (&tmp != v) {
            sw1 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = sw1;
            sw2 = (s32)tmp.data;
            tmp.data = v->data;
            v->data = (void *)sw2;
            sw3 = tmp.count;
            tmp.count = v->count;
            v->count = sw3;
        }
        b0 = (M783QENT *)tmp.data;
        e = b0 + tmp.count;
        while (e > b0) {
            itt = e = e - 1;
            itt; // MATCH HACK
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            dd = (M783QENT *)tmp.data;
            fn_1_1393C(dd);
        }
    }
}
#pragma dont_inline on
#undef QENT_COPY

void fn_1_1BEC8(M784VEC *qv)
{
#define q ((M783PQ *)qv)
    M783QENT *e;
    M783QENT **pd;
    M783QENT **pd2;
    M783QENT **pd3;
    u8 *pc;
    M783QENT *last;
    M783QENT *first;
    u8 c;

    c = q->cmp;
    pc = &c;
    pd = &q->data;
    last = *pd + q->count;
    pd2 = &q->data;
    first = *pd2;
    fn_1_1C1EC(first, last, pc);
    pd3 = &q->data;
    e = *pd3 + --q->count;
    e = e; // MATCH HACK
#undef q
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

void *fn_1_1BFE0(M783PQ *v, u8 *volatile cmp, M783PQ *src)
{
    M783QENT **pd1;
    M783QENT **pd2;
    M783QENT **pd3;
    M783QENT **pd4;
    M783PQ *self = v;
    M783PQ *self2 = self;
    M783PQ *srcv = src;
    M783PQ *volatile src2 = srcv;
    u8 *pc1;
    M783QENT *last;
    M783QENT *first;
    u8 *pc2;
    M783QENT *mlast;
    M783QENT *mfirst;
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
    fn_1_1B644(self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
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
void fn_1_1C0C4(M783QENT *first, M783QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M783QENT *pp;
    M783QENT *cp;

    if (n >= 2) {
        n--;
        parent = (n - 1) / 2;
        pp = first + parent;
        cp = first + n;
        if (QEntGt_725(pp, cp)) {
            M783QENT tmp;

            QENT_TMP_725(tmp, cp)
            do {
                QENT_COPY(cp, pp)
                cp = pp;
                if (cp == first) {
                    break;
                }
                parent--;
                parent /= 2;
                pp = first + parent;
            } while (QEntGt_725(pp, &tmp));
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

void fn_1_1CA4C(M784REG *reg, M725OBJ *obj)
{
    REGINS_725 ins;
    REGPAIR pair;
    REGITER it;
    REGITER found;
    s32 key;
    REGNODE *volatile end;
    volatile s32 tmpk;
    LNODE *volatile hv;
    REGINS_725 *pi;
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
    fn_1_1D4C0((SPRNODE_781 **)&found.n, (SPRCACHE_781 *)&reg->types, (s32 *)&key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = fn_1_1383C(8);
        if (head != 0) {
            h2 = head;
            fn_1_1EC68((M782LNODE *)h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_1DDB0((REGINS_725 *)&ins, (REGMAP_708 *)&reg->types, (REGPAIR_708 *)&pair);
        pi = &ins;
        it.n = (REGNODE *)pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; /* MATCH HACK */
    fn_1_1ED2C((M782LNODE *)(LNODE *)obj, (M782LNODE *)lst);
}

#pragma cplusplus on
void fn_1_1CB34(void *volatile obj)
{
    ((M725V8Run *)obj)->Run();
}

#pragma dont_inline off
#pragma auto_inline off
void fn_1_1CB68(M784REG *reg, REGPAIR *pair)
{
    s32 key;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *volatile end2;
    REGNODE *volatile it2;
    REGNODE *tmp;
    REGNODE *tmp2;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    REGNODE *volatile *pf;
    REGNODE *volatile *pj;
    void **pw;
    REGNODE *e1;
    REGNODE *f1;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    bool eq;
    bool eq2;
    u32 ne;
    REGNODE *f0;
    REGNODE *volatile *pj2;
    bool eqb;
    bool eqb2;
    u32 neb;

    key = pair->key;
    if (fn_1_1D120(key) != 0) {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_1D838((void *)&tmp, (void *)&reg->pre, (s32 *)&key);
        it = tmp;
        pi = &it;
        pi2 = &it;
        eq = it == end;
        eq2 = eq;
        ne = (u8)!eq2;
        if (ne != 0) {
            pv = (void **)&fn_1_1D5CC((SPRCACHE *)&reg->pre, (s32 *)&key)->val;
            ((void (*)(void))*pv)();
        }
        fn_1_1E9AC((LNODE *)pair->val, fn_1_1CB34);
        f0 = (REGNODE *)&reg->post.root;
        f1 = f0;
        end2 = f1;
        pf = &end2;
        fn_1_1D838((void *)&tmp2, (void *)&reg->post, (s32 *)&key);
        it2 = tmp2;
        pj = &it2;
        pj2 = &it2;
        eqb = it2 == end2;
        eqb2 = eqb;
        neb = (u8)!eqb2;
        if (neb != 0) {
            pw = (void **)&fn_1_1D5CC((SPRCACHE *)&reg->post, (s32 *)&key)->val;
            ((void (*)(void))*pw)();
        }
    }
}
#pragma auto_inline reset
#pragma dont_inline reset
#pragma cplusplus off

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
            bl fn_1_137C8
            nop
        }
        fn_1_18684(&it);
    }
}

void fn_1_1CE84(s32 key, void (*fn)(void))
{
    REGINS_725 res;
    REGPAIR p2;
    REGPAIR p1;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *tmp;
    M784REG *reg;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    s32 k;
    void (*f)(void);
    REGNODE *e1;
    M784REG *r1;
    M784REG *r2;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    s32 eq;
    s32 eq2;
    u8 ne;

    r1 = lbl_1_bss_44;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_1D6F4((REGMAP *)&reg->pre, (s32 *)&key);
    } else {
        e0 = (REGNODE *)&reg->pre.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_1D838((SPRNODE_781 **)&tmp, (SPRCACHE_781 *)&reg->pre, (s32 *)&key);
        it = tmp;
        pi = &it;
        pi2 = &it;
        (void)pe;  /* MATCH HACK */
        (void)pi;  /* MATCH HACK */
        (void)pe;  /* MATCH HACK */
        (void)pi;  /* MATCH HACK */
        (void)pi2; /* MATCH HACK */
        eq = it == end;
        eq2 = eq;
        ne = !(u8)eq2;
        if (ne == 0) {
            f = fn;
            k = key;
            p1.key = k;
            p1.val = f;
            p2.key = p1.key;
            p2.val = p1.val;
            fn_1_1E3B0((REGINS_725 *)&res, (REGMAP_708 *)&reg->pre, (REGPAIR_708 *)&p2);
        } else {
            pv = (void **)&fn_1_1D5CC((RMAP *)&reg->pre, (s32 *)&key)->val;
            *pv = fn;
        }
    }
}

void fn_1_1CF8C(s32 key, void (*fn)(void))
{
    REGINS_725 res;
    REGPAIR p2;
    REGPAIR p1;
    REGNODE *volatile end;
    REGNODE *volatile it;
    REGNODE *tmp;
    M784REG *reg;
    REGNODE *volatile *pe;
    REGNODE *volatile *pi;
    void **pv;
    s32 k;
    void (*f)(void);
    REGNODE *e1;
    M784REG *r1;
    M784REG *r2;
    REGNODE *e0;
    REGNODE *volatile *pi2;
    s32 eq;
    s32 eq2;
    u8 ne;

    r1 = lbl_1_bss_44;
    r2 = r1;
    reg = r2;
    if (fn == 0) {
        fn_1_1D6F4((REGMAP *)&reg->post, (s32 *)&key);
    } else {
        e0 = (REGNODE *)&reg->post.root;
        e1 = e0;
        end = e1;
        pe = &end;
        fn_1_1D838((SPRNODE_781 **)&tmp, (SPRCACHE_781 *)&reg->post, (s32 *)&key);
        it = tmp;
        pi = &it;
        pi2 = &it;
        (void)pe;  /* MATCH HACK */
        (void)pi;  /* MATCH HACK */
        (void)pe;  /* MATCH HACK */
        (void)pi;  /* MATCH HACK */
        (void)pi2; /* MATCH HACK */
        eq = it == end;
        eq2 = eq;
        ne = !(u8)eq2;
        if (ne == 0) {
            f = fn;
            k = key;
            p1.key = k;
            p1.val = f;
            p2.key = p1.key;
            p2.val = p1.val;
            fn_1_1E3B0((REGINS_725 *)&res, (REGMAP_708 *)&reg->post, (REGPAIR_708 *)&p2);
        } else {
            pv = (void **)&fn_1_1D5CC((RMAP *)&reg->post, (s32 *)&key)->val;
            *pv = fn;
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

s32 fn_1_1D120(s32 key)
{
    REGNODE *volatile end;
    REGNODE *found;
    REGNODE *volatile it;
    s32 keyc;
    LNODE *volatile t1;
    LNODE *volatile t2;
    struct { LNODE *n; } hd;
    LNODE *lst;
    LNODE *p;
    s32 n;
    LNODE *head;
    M784REG *tmp3;
    LNODE *q;
    REGPAIR *pp;
    M784REG *reg;
    M784REG *r23;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e1;
    LNODE *p1;
    LNODE *p2;

    keyc = key;
    tmp = lbl_1_bss_44;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1D4C0((SPRNODE_781 **)&found, (SPRCACHE_781 *)&reg->types, (s32 *)&keyc);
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
    if (lst == 0) {
        return 0;
    }
    n = 0;
    p1 = lst->next;
    p2 = p1;
    p = p2;
    /* for (p = begin(); p != end(); ++p) n++; the end() iterator temporary of the test needs a statement */
    goto test; /* MATCH HACK */
    do {
        n++;
        q = p;
        t1 = q->next;
        t2 = t1;
        p = t2;
    test:
        hd.n = lst;
    } while (p != hd.n);
    return n;
}

void fn_1_1D214(s32 key, M781INTVEC *out)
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
    M784REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M784REG *reg;
    M784REG *r23;
    REGNODE *e2;
    M784REG *tmp;
    M784REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_44;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_1D4C0((SPRNODE_781 **)&found, (SPRCACHE_781 *)&reg->types, (s32 *)&keyc);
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
            fn_1_1597C((M781INTVEC *)out, (s32 *)pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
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

SPRPAIR *fn_1_1D5CC(SPRCACHE *m, s32 *key)
{
    SPRNODE *pred = NULL;
    SPRNODE **ra = &m->root;
    SPRNODE *parent = (SPRNODE *)ra;
    u8 left;
    u8 upd;
    SPRNODE **cr = &m->root;
    SPRNODE **cr2 = cr;
    SPRNODE *cur = *cr2;
    ANIMDATA *volatile nv; /* MATCH HACK */
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;
    SPRPAIR pair;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(*key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < *key) != 0)) {
        nv = NULL;
        return (SPRPAIR *)&fn_1_1E6AC((REGMAP_708 *)m, (REGNODE_708 *)parent, left, upd,
                                    (REGPAIR_708 *)SprPairInit(&pair, key, (ANIMDATA **)&nv))->pair;
    }
    return &pred->pair;
}

u8 fn_1_1D6F4(REGMAP *m, s32 *key)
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
    fn_1_1E814((REGMAP *)m, (REGNODE **)&pit->n);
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
REGINS_725 *fn_1_1DDB0(REGINS_725 *out, REGMAP_708 *m, REGPAIR_708 *pair)
{
    REGNODE_708 *pred = NULL;
    REGNODE_708 **ra = &m->root;
    REGNODE_708 *parent = (REGNODE_708 *)ra;
    u8 left;
    u8 upd;
    REGNODE_708 **cr = &m->root;
    REGNODE_708 **cr2 = cr;
    REGNODE_708 *cur = *cr2;
    REGNODE_708 *volatile vt;
    REGNODE_708 *volatile vp;
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(pair->key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < pair->key) != 0)) {
        cur = (REGNODE_708 *)fn_1_1E544((EVMAP_708 *)m, (EVNODE_708 *)parent, left, upd, (EVPAIR_708 *)pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_A2E & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_A2F & 0xFF); /* MATCH HACK */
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
REGINS_725 *fn_1_1E3B0(REGINS_725 *out, REGMAP_708 *m, REGPAIR_708 *pair)
{
    REGNODE_708 *pred = NULL;
    REGNODE_708 **ra = &m->root;
    REGNODE_708 *parent = (REGNODE_708 *)ra;
    u8 left;
    u8 upd;
    REGNODE_708 **cr = &m->root;
    REGNODE_708 **cr2 = cr;
    REGNODE_708 *cur = *cr2;
    REGNODE_708 *volatile vt;
    REGNODE_708 *volatile vp;
    u8 *cp;
    u8 *volatile c;
    u8 *cp2;
    u8 *volatile c2;

    left = 1;
    upd = 1;
    while (cur != 0) {
        parent = cur;
        cp = &m->cmp;
        c = cp;
        if ((u8)(pair->key < cur->pair.key) != 0) {
            cur = cur->left;
            left = 1;
        } else {
            pred = parent;
            cur = cur->right;
            left = 0;
            upd = 0;
        }
    }
    if (pred == 0 || (cp2 = &m->cmp, c2 = cp2, (u8)(pred->pair.key < pair->key) != 0)) {
        cur = (REGNODE_708 *)fn_1_1E6AC((EVMAP_708 *)m, (EVNODE_708 *)parent, left, upd, (EVPAIR_708 *)pair);
        vt = cur;
        out->it = vt;
        out->ok = (u8)(lbl_1_data_A2C & 0xFF); /* MATCH HACK */
        return out;
    }
    vp = pred;
    out->it = vp;
    out->ok = (u8)(lbl_1_data_A2D & 0xFF); /* MATCH HACK */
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

REGNODE_708 *fn_1_1E544(REGMAP_708 *m, REGNODE_708 *parent, volatile u8 left, volatile u8 upd, REGPAIR_708 *pair)
{
    REGNODE_708 *n;
    REGNODE_708 *n2;
    REGNODE_708 *n3;
    REGMAP_708 *ms;
    s32 maxn = -1;
    u32 sz;

    ms = m;
    sz = ms->size;
    if (sz > (u32)(maxn - 1)) {
        fprintf(&__files[2], lbl_1_data_A67);
        fn_800F6464();
    }
    {
        REGNODE_708 **ra = &m->root;
        REGNODE_708 **volatile rv = ra;
    }
    n = fn_1_1383C(0x14);
    if (n == 0) {
        fprintf(&__files[2], lbl_1_data_A4D);
        fn_800F6464();
    }
    n2 = n;
    n3 = n2;
    {
        REGPAIR_708 *volatile dst = &n3->pair;
        REGPAIR_708 *d = dst;

        if (d != 0) {
            REGPAIR_708 *d2 = d;
            REGPAIR_708 *volatile r1;
            REGPAIR_708 *volatile r2;

            d2->key = pair->key;
            d2->val = pair->val;
            r1 = d2;
            r2 = r1;
            d = r2;
            (void)d; /* MATCH HACK */
        }
    }
    n3->left = n3->right = NULL;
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
        REGNODE_708 **volatile rp = &m->root;
        REGNODE_708 **r = rp;

        fn_1_12EBC((SPRNODE_781 *)(SPRNODE *)n3, (SPRNODE_781 *)(SPRNODE *)*r);
    }
    if (upd != 0) {
        REGNODE_708 **bp = &m->begin;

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

void fn_1_1E814(REGMAP *s, REGNODE **it)
{
    REGNODE *volatile bg;
    REGNODE *volatile a;
    REGNODE *volatile b;
    REGNODE *volatile g;
    REGNODE *volatile a2;
    REGNODE *volatile b2;
    REGNODE **volatile rp;
    REGNODE *x;
    REGNODE *node;
    REGNODE **pbeg;
    REGNODE **src;
    u32 *pq;
    u32 *pp;
    u32 *pq2;
    REGNODE **pb;
    REGNODE *g2;
    REGNODE **r;
    u32 *sp;
    REGNODE *b0;
    REGNODE *y;

    node = *it;
    pb = &s->begin;
    b0 = *pb;
    bg = b0;
    if (*it == bg) {
        /* ++begin: the in-order successor of the erased node */
        pbeg = &s->begin;
        if ((*it)->right != 0) {
            x = (*it)->right;
            while (x->left != 0) {
                x = x->left;
            }
            y = x;
            *it = y;
        } else {
            goto climb; /* MATCH HACK */
            do {
                pq = &(*it)->parent;
                a = (REGNODE *)(*pq & ~1);
                b = a;
                *it = b;
            climb:
                pp = &(*it)->parent;
                g = (REGNODE *)(*pp & ~1);
                g2 = g;
            } while (*it != g2->left);
            pq2 = &(*it)->parent;
            a2 = (REGNODE *)(*pq2 & ~1);
            b2 = a2;
            *it = b2;
        }
        src = it;
        *pbeg = *src;
    }
    rp = &s->root;
    r = rp;
    fn_1_1A3CC((SPRNODE_781 *)node, (SPRNODE_781 *)*r);
    fn_1_1393C((void *)node);
    (void)node; /* MATCH HACK */
    sp = (u32 *)&s->size;
    (*sp)--;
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

    fn_1_20698((M784MODELREC *)thisP, fn_1_1EC24);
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

#pragma cplusplus on
namespace std {
namespace __fn_1_237E4 {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_1EC24(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus off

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

LSN * fn_1_1EE9C(LSNCMP cmp, LSN *head)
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
    second = fn_1_1F544(first);
    first = fn_1_1EE9C(cmp, first);
    second = fn_1_1EE9C(cmp, second);
    return fn_1_1F598(cmp, first, second);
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

LSN_725 *fn_1_1F598(LSNCMP_725 cmp, LSN_725 *a, LSN_725 *b)
{
    LSN_725 head;
    LSN_725 **tail = &head.next;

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
#pragma dont_inline on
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

#pragma dont_inline reset
GAMESHELL *fn_1_1F960(GAMESHELL *thisP){
    s32 i;

    lbl_1_bss_48 = thisP;
    thisP->vtbl = &lbl_1_data_A98;
    thisP->mode = 0;
    thisP->retHis = 1;
    fn_1_24CBC();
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
#pragma cplusplus on
void fn_1_1FAEC(GAMESHELL *volatile shell, s32 objMax, s32 prio)
{
    OMOBJMAN *objMan = omInitObjMan((s16)objMax, prio);

    omGameSysInit(objMan);
    ((GameShellV *)shell)->Setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, fn_1_1FBEC);
}
#pragma cplusplus off

#pragma dont_inline reset
#pragma dont_inline on
#pragma cplusplus on
void fn_1_1FB70(GAMESHELL *volatile shell)
{
    OMOBJMAN *objMan = MgActorObjectSetup();

    ((GameShellV *)shell)->Setup(objMan);
    omAddObjEx(objMan, 0, 0, 0, -1, fn_1_1FBEC);
}
#pragma cplusplus off
#pragma dont_inline reset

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

#pragma cplusplus on
void fn_1_1FC90(GAMESHELL *shell)
{
    s32 done;

    ((GameShellV *)shell)->Update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
    (void)done; /* MATCH HACK */
    (void)done;
}
#pragma cplusplus off

static GAMESHELL *ShellGet_1FCFC(void)
{
    return lbl_1_bss_48;
}
#pragma cplusplus on
void fn_1_1FCFC(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet_702();
    GAMESHELL *del;
    s32 ret;

    if (WipeCheckEnd()) {
        fn_1_1FC90(shell);
        return;
    }
    ((GameShellV *)shell)->OnExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((GameShellV *)del)->Dtor(1);
    }
    CharModelKill(-1);
    if (lbl_1_bss_1C4 == 0) {
        ret = 1;
    } else {
        ret = shell->retHis;
    }
    omOvlReturnEx(ret, 1);
}
#pragma cplusplus off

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
s32 fn_1_1FE6C(s32 player)
{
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
u8 fn_1_1FFA0(void)
{
    GAMESHELL *a = lbl_1_bss_48;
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

static GAMESHELL *ShellGet_2001C(void)
{
    return lbl_1_bss_48;
}
#pragma dont_inline on
void fn_1_2001C(void)
{
    GAMESHELL *shell;
    s32 *winner;
    s32 chr[8];
    s32 n, i, j, k, m;
    s32 tmp;
    GAMESHELL *a = lbl_1_bss_48;
    GAMESHELL *b = a;

    shell = b;
    shell->mode = lbl_1_bss_1BC;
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
#pragma dont_inline reset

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
        fn_1_24E90(thread, 0);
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

#pragma dont_inline on
void fn_1_20418(void)
{
    lbl_1_bss_1B8 = fn_1_28D4(2);
    lbl_1_bss_1BC = (s32)fn_1_2208(3.5);
    lbl_1_bss_1C0 = (s32)fn_1_2208(3.5);
}
#pragma dont_inline reset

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

M784MODELREC *fn_1_20518(M784MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_2049C(thisP);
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

s16 fn_1_20A18(M784MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

void fn_1_20A60(M784MODELREC *thisP, s32 attr){

    Hu3DModelAttrSet(thisP->model, attr);
}

void fn_1_20A98(M784MODELREC *thisP, s32 attr){

    Hu3DModelAttrReset(thisP->model, attr);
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

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

Vec *fn_1_20C58(M784MODELREC *thisP, Vec *v){
    Hu3DModelRotGet((s16)thisP->model, v);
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

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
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

void fn_1_2133C(M784MODELREC *thisP, M784VEC *out, M784VEC *names)
{
    char **volatile b1;
    char **volatile b2;
    char **volatile pn0;
    char **volatile er;
    char **volatile e1;
    char **volatile e2;
    u32 volatile cnt;
    char **it;
    u32 k;
    HSF_DATA *hsf;
    s32 i;
    HSF_OBJECT *obj;
    void **pd;
    void **pb;
    void **pnd;
    char **pn;
    void **pe;
    HSF_OBJECT *o2;
    void **at;

    out->count = 0;
    if (thisP->model >= 0) {
        hsf = Hu3DData[thisP->model].hsf;
        obj = hsf->object;
        i = 0;
        while (i < hsf->objectNum) {
            o2 = obj;
            pd = (void **)&out->data;
            at = (void **)((u8 *)*pd + out->count * 4);
            fn_1_1597C((M781INTVEC *)out, (s32 *)at, 1, (s32 *)o2);
            i++;
            obj++;
        }
    }
    if ((u32)out->count != 0 && (u32)names->count != 0) {
        k = 0;
        goto testK; /* MATCH HACK */
        do {
            pb = (void **)&out->data;
            b1 = (char **)*pb;
            b2 = b1;
            it = b2;
            goto testIt; /* MATCH HACK */
            do {
                pnd = (void **)&names->data;
                pn0 = (char **)((u8 *)*pnd + k * 4);
                pn = pn0;
                if (strcmp(*pn, *it) == 0) {
                    er = (char **)fn_1_220C4(out, (void **)it);
                    it = er - 1;
                }
                it++;
            testIt:
                pe = (void **)&out->data;
                e1 = (char **)((u8 *)*pe + out->count * 4);
                e2 = e1;
            } while (it != e2);
            k++;
        testK:
            cnt = names->count;
        } while (k < cnt);
    }
}

void fn_1_214B8(M784MODELREC *thisP)
{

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

void fn_1_215B0(M784MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

void fn_1_215E0(M784MODELREC *thisP)
{

    Hu3DModelShadowMapSet(thisP->model);
}

void fn_1_21610(M784MODELREC *thisP, s32 attr){

    Hu3DModelShadowMapObjSet(thisP->model, (char *)attr);
}

void fn_1_21648(M784MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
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
    Hu3DMotionTimeSet(thisP->model, lvl);
}

void fn_1_2194C(M784MODELREC *thisP, f32 lvl){
    Hu3DMotionOverlayTimeSet(thisP->model, lvl);
}

void fn_1_21984(M784MODELREC *thisP, f32 lvl){
    Hu3DMotionShapeTimeSet(thisP->model, lvl);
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

f32 fn_1_21AB8(M784MODELREC *thisP){
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

f32 fn_1_21AEC(M784MODELREC *thisP){
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

f32 fn_1_21B20(M784MODELREC *thisP){
    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

f32 fn_1_21B54(M784MODELREC *thisP){
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

f32 fn_1_21B88(M784MODELREC *thisP){
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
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

void fn_1_21F38(M784MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

void fn_1_21F68(M784MODELREC *thisP)
{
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
s32 fn_1_231C4(s32 *p)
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
s32 fn_1_23228(s32 *p)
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
    fn_1_23F48(pv2, 4, &lbl_1_data_B02);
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
            if ((HuPadRumbleGet() & lbl_1_rodata_BC0[(s16)pad]) != 0) {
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
        v = HuPadStkYf[pad];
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
        v = HuPadSubStkXf[pad];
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
        v = HuPadSubStkYf[pad];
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
        v = HuPadTrigLf[pad];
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
        v = HuPadTrigRf[pad];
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
#pragma dont_inline off
#pragma auto_inline off
u16 fn_1_23E3C(void *p){
    s32 pad = M784_ChrPad_23E3C(p);
    u16 v;

    if (pad < 0) {
        v = 0;
    } else {
        v = (u16)(s32)HuPadSubStkDirGet(pad);
    }

    return v;
}
#pragma auto_inline reset
#pragma dont_inline reset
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
    fn_1_22154(&lbl_1_bss_1D0, seed);
}

s32 fn_1_24074(void){
    return fn_1_22518(&lbl_1_bss_1D0);
}

s32 fn_1_2409C(s32 n){
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_22518(&lbl_1_bss_1D0) % n;
    }
    return r;
}

#pragma dont_inline on
f32 fn_1_240F8(void)
{
    return fn_1_22F84(&lbl_1_bss_1D0);
}
#pragma dont_inline reset

f32 fn_1_24120(f32 scale){
    return scale * fn_1_22C0C(&lbl_1_bss_1D0);
}

f32 fn_1_24158(f32 a, f32 b){
    return a + (b - a) * fn_1_226B0(&lbl_1_bss_1D0);
}

void fn_1_241A8(void){
    fn_1_22154(&lbl_1_bss_1D0, 5489);
}

#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1873C(EVMAP *m, EVNODE *n)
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
        M725_EV_ERASE_A(a1, b11, c111, c112, b12, c121, c122)
    }
    if (n->right != 0) {
        a2 = n->right;
        M725_EV_ERASE_A(a2, b21, c211, c212, b22, c221, c222)
    }
    mc = m;
    if (&n->pair != 0) {
        if (&n->pair.set != 0) {
            if (&n->pair.set != 0) {
#define s (&n->pair.set)
                rp0 = &s->root;
                rp = rp0;
                if (*rp != 0) {
                    rr0 = (FNNODE **)fn_1_1B35C(&s->root);
                    rr = rr0;
                    root = *rr;
                    M725_FN_ERASE_A(root, sb1, sc11, sc12, sb2, sc21, sc22)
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
    fn_1_1393C(n);
}
#pragma dont_inline reset
