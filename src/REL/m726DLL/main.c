#define M726DLL_IMPL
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
#include "game/misc.h"
#include "game/animdata.h"
#include "game/memory.h"
#include "game/mic.h"
#include "humath.h"
#include "game/mgseq.h"
#include "game/sprite.h"
#include "game/frand.h"
#include "game/process.h"
#define STD_DELETE OpDelete
#define STD_NEW OpNew
#include "REL/std_views.h"

/* Small vector of ints used to pick a random slot (fn_1_4B94 inserts). */
typedef struct M726IntVec_s {
    /* 0x00 */ s32 unk0;
    /* 0x04 */ s32 count;
    /* 0x08 */ s32 *data;
} M726INTVEC;

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];

extern int fprintf(FILESTUB *file, const char *fmt, ...);

extern void fn_800F6464(void); /* abort */

/* One entry per camera bit: the range a sound pans over. */
typedef struct M726SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} M726SNDVIEW;

extern M726SNDVIEW lbl_1_data_750[16];

/* Value range lo..hi, distance range near..far. */
typedef struct M726Range_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} M726RANGE;

extern M726RANGE lbl_1_data_810;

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

extern void OpDelete(void *ptr);

extern void OpDelete(void *obj); /* operator delete */

extern SPRCACHE *lbl_1_bss_58;

extern s32 lbl_1_rodata_B30;

extern s32 lbl_1_rodata_8D0;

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

extern OPHEAP *lbl_1_bss_60;

extern OPHEAP *fn_1_170C4(void *mem, s32 size);

typedef struct M726Delegate_s {
    /* 0x00 */ s32 adj;
    /* 0x04 */ s32 vidx;
    /* 0x08 */ void *fn;
} M726DELEGATE;

extern char lbl_1_data_858[];

extern char lbl_1_data_864[];

extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);

extern void *fn_1_172B4(OPHEAP *h, u32 n);

extern void fn_1_16C54(void);

extern char lbl_1_data_86C[];

extern void fn_1_17114(OPHEAP *h, void *p);

extern void fn_1_1723C(OPHEAP *h, void *base, s32 size);

extern void *fn_1_17030(OPHEAP *h, HEAPBLK *blk, s32 size);

extern HEAPBLK *fn_1_1731C(OPHEAP *h, s32 size);

struct M726Look_s;

struct M726Pose_s;

extern void fn_1_13DA4(struct M726Look_s *look, struct M726Pose_s *pose);

typedef struct M726Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M726LOOK;

extern void fn_1_18214(M726LOOK *look, Vec *x, Vec *y, Vec *z);

/* ---- Camera pose / camera motion wrappers ---- */
/* Camera pose: position and orientation quaternion. */
typedef struct M726Pose_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Quaternion q;
} M726POSE;

extern void fn_1_18378(M726LOOK *look, Vec *d);

extern f32 lbl_1_rodata_C20;

extern f32 lbl_1_rodata_C24;

extern f32 lbl_1_rodata_C28;

struct M726Vec_s;

extern void fn_1_1A874(M726LOOK *dst, M726LOOK *src);

/* ===== Slice 0x1186C-0x146FC: camera look helpers, camera solver, vector templates (same code as m782DLL) ===== */
/* std::vector<T> layout used by the camera solver: capacity, size, buffer. */
typedef struct M726Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M726VEC;

/* Camera solver object (0x78): result, view matrix, two vectors. Built by fn_1_18B50. */
typedef struct M726Solve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ M726VEC a; /* Vec[] sphere centers */
    /* 0x40 */ M726VEC b; /* f32[] sphere radii */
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
} M726SOLVE;

extern s32 fn_1_18BE0(M726SOLVE *s, M726LOOK *look, M726VEC *arr);

extern void fn_1_18DA8(M726SOLVE *s, void *b);

extern void fn_1_18F48(M726SOLVE *s);

extern void fn_1_19220(M726SOLVE *s);

extern void fn_1_192F4(M726SOLVE *s, void *b);

extern void fn_1_19604(M726SOLVE *s, M726LOOK *look);

struct M726Vec_s;

extern struct M726Vec_s *fn_1_15630(struct M726Vec_s *v, s16 del);

static f32 M726_Max1(f32 a, f32 b)
{
    return (a > b) ? a : b;
}

static f32 M726_Max2(f32 a, f32 b)
{
    return M726_Max1(a, b);
}

/* Screen layout the solver fits into: size, margins (left, right, top, bottom), fov and two bias values. */
typedef struct M726Vport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} M726VPORT;

static f32 M726_Clamp01(f32 x)
{
    if (x < 0.0f) {
        return 0.0f;
    }
    if (x > 1.0f) {
        return 1.0f;
    }
    return x;
}

extern f32 lbl_1_rodata_C70;

extern f32 lbl_1_rodata_C80;

extern f32 lbl_1_rodata_C84;

extern f32 lbl_1_rodata_C88;

extern f32 lbl_1_rodata_C8C;

extern f32 lbl_1_rodata_C90;

extern f32 lbl_1_rodata_C94;

extern f32 lbl_1_rodata_C98;

/* Element destructor of a trivial type: nothing to do, but the original keeps the pointer in a register. */
static Vec *M726_VecDtor(Vec *x)
{
    return x;
}

/* Camera motion object: a model record (s16 handle at +0) with a base object at +4 and a camera motion id. */
typedef struct M726CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} M726CAMMOTION;

extern s32 fn_1_1A690(M726CAMMOTION *thisP);

/* ===== Slice 0x146FC-0x16FD0: char motion cache, event hub (same code as m782DLL, shifted by 0x2948) ===== */
/* C++ pointer-to-member-function: this adjustment, vtable offset (-1 = non-virtual), function. */
typedef struct M726Ptmf_s {
    /* 0x0 */ s32 delta;
    /* 0x4 */ s32 vtOff;
    /* 0x8 */ void *fn;
} M726PTMF;

/* A ptmf bound to an object (what a member-function functor stores). */
typedef struct M726Bound_s {
    /* 0x0 */ M726PTMF mfn;
    /* 0xC */ void *obj;
} M726BOUND;

/* Functor node (new'd, 0x14 bytes): calls obj->*mfn(arg). */
typedef struct M726Functor_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ M726BOUND bound;
} M726FUNCTOR;

extern void *lbl_1_data_948;

extern u8 lbl_1_data_214;

struct M726EvMap_s;

struct M726EvNode_s;

extern void fn_1_16FD0(struct M726EvMap_s *m, struct M726EvNode_s *n);

extern void *lbl_1_bss_68;

/* Listener set node (std::set<M726FUNCTOR *>, 0x10 bytes). */
typedef struct M726FnNode_s {
    /* 0x0 */ struct M726FnNode_s *left;
    /* 0x4 */ struct M726FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ M726FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct M726FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct M726EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct M726EvNode_s {
    /* 0x0 */ struct M726EvNode_s *left;
    /* 0x4 */ struct M726EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct M726EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* The event hub (0x28 bytes, singleton lbl_1_bss_68). */
typedef struct M726EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M726VEC queue; /* heap of M726QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M726EVHUB;

extern void fn_1_1ABFC(EVMAP *m, s32 key, M726FUNCTOR *f);

extern void fn_1_1DC10(FNSET *s, FNNODE **it);

extern FNNODE **fn_1_1D110(FNNODE **out, FNSET *s, M726FUNCTOR **key);

extern FNSET *fn_1_1CFCC(FNSET *dst, FNSET *src);

extern f64 lbl_1_rodata_D40;

extern EVPAIR *fn_1_1ED64(EVPAIR *dst, EVPAIR *src);

extern FNSET *fn_1_1EDB0(FNSET *dst, FNSET *src);

/* An event: key plus two payload words. */
typedef struct M726EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} M726EVMSG;

/* A queued event: due time follows the message. */
typedef struct M726QEnt_s {
    /* 0x0 */ M726EVMSG msg;
    /* 0xC */ f32 time;
} M726QENT;

static M726QENT *M726_QEntDtor(M726QENT *x)
{
    return x;
}

/* ---- engine object registry: per type a list of live objects, plus per-type pre/post tick hooks ---- */
/* Circular list node at +0 of every registered object (sentinel heads are bare 8 byte nodes). */
typedef struct M726LNode_s {
    /* 0x0 */ struct M726LNode_s *next;
    /* 0x4 */ struct M726LNode_s *prev;
} LNODE;

/* Base of every engine object (see fn_1_20BC0): list node, vtable (+8 dtor, +0xC update) and the type key. */
typedef struct M726Obj_s {
    /* 0x0 */ LNODE node;
    /* 0x8 */ void **vtbl;
    /* 0xC */ s32 type;
} M726OBJ;

typedef struct M726RegPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} REGPAIR;

/* std::map node (0x14 bytes). */
typedef struct M726RegNode_s {
    /* 0x0 */ struct M726RegNode_s *left;
    /* 0x4 */ struct M726RegNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ REGPAIR pair;
} REGNODE;

typedef struct M726RegIter_s {
    /* 0x0 */ REGNODE *n;
} REGITER;

/* std::map<s32, T>: size, root (+4, also end()), comparator byte, begin. */
typedef struct M726RegMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ REGNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ REGNODE *begin;
} REGMAP;

/* Registry singleton (bss_14, built by fn_1_20D08): type -> list head, type -> pre hook, type -> post hook. */
typedef struct M726Reg_s {
    /* 0x00 */ REGMAP types;
    /* 0x10 */ REGMAP pre;
    /* 0x20 */ REGMAP post;
} M726REG;

extern M726REG *lbl_1_bss_4;

extern u8 lbl_1_data_A10[];

extern void fn_1_23260(LNODE *node);

extern void fn_1_21044(M726REG *reg, M726OBJ *obj);

extern void fn_1_22AFC(REGMAP *m, u8 *a, u8 *b);

extern void fn_1_224FC(REGMAP *m, u8 *cmp, u8 *cmp2);

extern void *fn_1_23154(struct M726Hook_s *obj);

extern void *fn_1_1D444(struct M726Hook_s *obj, s16 del);

/* Hook object (the sub10 secondary base): Hu3D hook model id at +0, vtable at +4 (+8 dtor, +0xC draw). */
typedef struct M726Hook_s {
    /* 0x0 */ s16 model;
    /* 0x4 */ void **vtbl;
} M726HOOK;

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct M726Lsn_s {
    struct M726Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

extern LSN *fn_1_23494(LSNCMP cmp, LSN *head);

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

void GameShell_ObjFunc(OMOBJ *obj);

extern u8 ShellNoFade;

extern GAMESHELL *ShellInst;

GAMESHELL *ShellGet(void)
{
    return ShellInst;
}

void GameShell_IsFinal(GAMESHELL *shell);

void GameShell_ExitObjFunc(OMOBJ *obj);

void WipeFadeOut(void);

/* Virtual call that loads the vtable through the object pointer register. */
#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

/* m784DLL is a C++ minigame built on a small engine: a game shell object (derived from a thread
 * class) runs the game on its own OS thread, and an om object (GameShell_ObjFunc) watches for
 * exit. */
#define GAME_FLAG_BATTLE_MG 0x10010

extern u8 ShellExitNormal;

extern void fn_1_250D0(struct M726ModelRec_s *obj, s16 n);

extern void fn_1_25108(struct M726ModelRec_s *obj, u16 bit);

extern u8 fn_1_26040(struct M726ModelRec_s *obj);

typedef struct M726ModelRec_s {
    /* 0x00 */ s16 model;
} M726MODELREC;

extern void fn_1_24D3C(M726MODELREC *rec, s32 flags);

extern u8 lbl_1_bss_80;

extern u8 lbl_1_bss_81;

extern void fn_1_248D4(M726MODELREC *thisP, s32 dataNum);

s16 fn_1_24CF4(M726MODELREC *thisP, s16 id);

/* Scale node of a cell model (fn_1_25368 returns it): only the scale vector is touched. */
typedef struct M726Node_s {
    /* 0x00 */ u8 pad0[0x28];
    /* 0x28 */ f32 sx;
    /* 0x2C */ f32 sy;
    /* 0x30 */ f32 sz;
} M726NODE;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct M726MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M726MOTENT;

static M726MOTENT *M726_MotDtor(M726MOTENT *x)
{
    return x;
}

/* Mersenne twister state: 624 words and the index. */
typedef struct M726MT_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} M726MT;

extern u32 lbl_1_rodata_1008[2];
extern u32 lbl_1_rodata_EF0[2]; /* Mersenne twister mag01 {0, 0x9908B0DF} */

extern s32 lbl_1_bss_18;

extern s32 lbl_1_bss_1C;

extern s32 lbl_1_bss_20;

extern s32 SecToFrames(s32 sec);

extern f64 SecToFramesF(f64 sec);

/* for_each: calls f on every element (f is passed and returned by value, hence the copies). */
void (*M726Vec_ForEach(void **first, void **last, void (*f)(ANIMDATA *)))(ANIMDATA *)
{
    for (; first != last; first++) {
        f(*(ANIMDATA **)first);
    }
    return f;
}

void fn_1_11F44(s32 *first, s32 *last);

extern EVPAIR *fn_1_1ADA8(EVPAIR *p, s16 del);

/* Event broadcaster (8 bytes): vtable data_1288, pointer to a tree of functors (key -> functor). */
typedef struct M726Broadcaster_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ void *tree;
} M726BCAST;

typedef struct M726BcPair_s {
    s32 key;
    M726FUNCTOR *f;
} BCPAIR;

/* Broadcaster map: std::map<s32, M726FUNCTOR *>. Node 0x14: left, right, parent|red, pair. */
typedef struct M726BcNode_s {
    /* 0x0 */ struct M726BcNode_s *left;
    /* 0x4 */ struct M726BcNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ BCPAIR pair;
} BCNODE;

typedef struct M726BcMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ BCNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ BCNODE *begin;
} BCMAP;

extern void fn_1_2093C(BCNODE **out, BCMAP *m, BCPAIR *pair);

void fn_1_17924(struct M726Wrap_s *w, f32 t);

f32 fn_1_17960(struct M726Wrap_s *w, f32 d);

void fn_1_1799C(struct M726Wrap_s *w, f32 target, f64 rate);

f32 fn_1_17A10(struct M726Wrap_s *w, f32 t);

struct M726Wrap_s *fn_1_17AB4(struct M726Wrap_s *r, f32 a, f32 b, f32 v);

f32 fn_1_17C18(struct M726Wrap_s *w, f32 a, f32 b);

/* Wrapped range: [min, max) with length len; val is the input wrapped into it. */
typedef struct M726Wrap_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} M726WRAP;

f32 fn_1_17C18(M726WRAP *w, f32 a, f32 b);

extern f32 lbl_1_rodata_B78;

extern f32 lbl_1_rodata_B88;

#define M726_WRAP(out, w, t) \
    do { \
        if ((t) < (w)->min) { \
            (out) = (w)->max - (f32)fmod((w)->min - (t), (w)->len); \
        } else if ((t) >= (w)->max) { \
            (out) = (w)->min + (f32)fmod((t) - (w)->max, (w)->len); \
        } else { \
            (out) = (t); \
        } \
    } while (0)

extern f32 lbl_1_rodata_B88;

typedef struct M726Model_s {
    /* 0x0 */ s16 id;
} M726MODEL;

/* Vector with a raw buffer pointer (void *data), as the char motion cache and event queue use it. */
typedef struct M726VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M726VECV;

struct M726Model2_s;

extern void *fn_1_1E8E8(struct M726Model2_s *p, s16 del);

extern struct M726VecV_s *fn_1_174E0(struct M726VecV_s *v, s16 del);

extern struct M726Model2_s *fn_1_1E758(struct M726Model2_s *m, u32 id);

extern void fn_1_1E974(struct M726Model2_s *m, u32 id);

extern void fn_1_1EBC8(struct M726Model2_s *m, u32 id, f32 a, f32 b, u32 attr);

extern void fn_1_1EAD4(struct M726Model2_s *m, u32 id, s32 flag);

typedef struct M726Model2_s {
    /* 0x00 */ M726MODEL m;
    /* 0x04 */ M726VECV motions;
    /* 0x10 */ f32 unk10;
} M726MODEL2;

extern void fn_1_1C330(void *obj, ANIMDATA *src, struct M726VecV_s *buf, s32 aniso);

extern struct M726Model_s *fn_1_24A7C(struct M726Model_s *c, s32 id, s32 arg);

/* ===== Slice 0x1E758-0x2161C: joint motion cache on a model, vector helpers, MT19937, pad/rumble helpers ===== */
extern f32 lbl_1_rodata_EB0;

extern s16 fn_1_26B90(M726MODEL2 *c, u32 key);

typedef struct M726CtrlHolder_s {
    struct M726Ctrl_s *ctrl;
} M726CTRLHOLDER;

typedef struct M726S16Vec_s {
    /* 0x0 */ s32 unk0; /* capacity */
    /* 0x4 */ s32 count;
    /* 0x8 */ u16 *data;
} M726S16VEC;

/* Controller input snapshot, filled by the controller's getInput slot each frame (size 0x14). */
typedef struct M726Input_s {
    /* 0x00 */ f32 x; /* stick, -72 .. 72 */
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 mag;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} M726INPUT;

/* Virtual pad fed to MgPlayerPadSet: a camera-relative steering angle plus stick and button state (size 0x24). */
typedef struct M726VPad_s {
    /* 0x00 */ u16 camBit;
    /* 0x04 */ M726WRAP angle; /* heading in [-pi, pi) */
    /* 0x14 */ f32 stickX; /* -10 .. 10 */
    /* 0x18 */ f32 stickY;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} M726VPAD;

typedef struct M726CtrlVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ struct M726Ctrl_s *(*dtor)(struct M726Ctrl_s *ctrl, s16 del);
    /* 0x0C */ void (*getInput)(struct M726Ctrl_s *ctrl, M726INPUT *in);
    /* 0x10 */ void (*unk10)(void);
} M726CTRLVTBL;

/* Controller base (size 0x48): human (data_11C) and COM (data_F4) derive from it (vtable data_130). */
typedef struct M726Ctrl_s {
    /* 0x00 */ M726CTRLVTBL *vtbl;
    /* 0x04 */ M726INPUT in;
    /* 0x18 */ u8 pad18[4];
    /* 0x1C */ MGPLAYER *mgp; /* owner->mgp */
    /* 0x20 */ struct M726Player_s *owner;
    /* 0x24 */ M726VPAD vpad;
} M726CTRL;

/* Player object (size 0x88, vtable data_6C4): character model, MgPlayer, controller and a state delegate. */
typedef struct M726Player_s {
    /* 0x00 */ M726OBJ base;
    /* 0x10 */ void *lsn; /* event listener sub-object */
    /* 0x14 */ s16 model;
    /* 0x16 */ s16 charNo;
    /* 0x18 */ s32 idx; /* player index 0-3 */
    /* 0x1C */ s32 grp;
    /* 0x20 */ u8 pad20[4];
    /* 0x24 */ s32 unk24;
    /* 0x28 */ u8 pad28[8];
    /* 0x30 */ f32 rotY;
    /* 0x34 */ u8 unk34;
    /* 0x35 */ u8 iscom;
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ Vec pos;
    /* 0x44 */ Vec unk44;
    /* 0x50 */ u8 pad50[0xC];
    /* 0x5C */ MGPLAYER *mgp;
    /* 0x60 */ M726CTRL *ctrl;
    /* 0x64 */ s32 mot; /* current motion slot, -1 = none */
    /* 0x68 */ M726S16VEC motions;
    /* 0x74 */ u8 unk74;
    /* 0x75 */ u8 pad75[3];
    /* 0x78 */ s32 counter;
    /* 0x7C */ M726DELEGATE cb;
} M726PLAYER;

void fn_1_178D8(M726VPAD *vp);

typedef struct M726CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} M726CAMENT;

u32 fn_1_27664(M726MT *r);

extern M726MT lbl_1_bss_88;

void fn_1_2742C(M726MT *r, u32 seed);

u32 fn_1_277F0(M726MT *r);

f32 fn_1_2825C(M726MT *r);

f64 fn_1_27EE4(M726MT *r);

f32 fn_1_27988(M726MT *r);

typedef struct M726Mark_s {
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
    /* 0x6C */ M726DELEGATE cb;
} M726MARK;

M726MARK *fn_1_5450(M726MARK *thisP, s16 del);

/* GameShell_ExitObjFunc (m784 twin GameShell_ExitObjFunc) */
static GAMESHELL *ShellGet_26354(void)
{
    return ShellInst;
}

/* GameShell_WinnerAdd (m784 twin GameShell_WinnerAdd) */
static GAMESHELL *ShellGet_26450(void)
{
    return ShellInst;
}

/* GameShell_IsWinner (m784 twin GameShell_IsWinner) */
static GAMESHELL *ShellGet_264C4(void)
{
    return ShellInst;
}

/* GameShell_MesDone (m784 twin GameShell_MesDone) */
static GAMESHELL *ShellGet_265F8(void)
{
    return ShellInst;
}

extern s32 lbl_1_bss_74;

/* GameShell_ShowResult (m784 twin GameShell_ShowResult) */
static GAMESHELL *ShellGet_26674(void)
{
    return ShellInst;
}

extern u8 lbl_1_data_188[];

extern u8 lbl_1_data_174[];

M726VPAD *fn_1_17374(M726VPAD *vp, u16 camBit, f32 start);

extern void *OpNew(u32 size);

extern void *OpNew(u32 size); /* operator new */

#define M726_VEC_MAX 0x3FFFFFFF

static u32 VecAllocMax(void)
{
    return M726_VEC_MAX;
}

static u32 VecMaxSize2(M726INTVEC *vec)
{
    return VecAllocMax();
}

static u32 VecMaxSize(M726INTVEC *vec)
{
    return VecMaxSize2(vec);
}

static u32 VecCapacity(M726INTVEC *vec)
{
    return vec->unk0;
}

static s32 *VecEnd(M726INTVEC *vec)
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

extern void __ptmf_scall(void);

extern void *fn_1_20C9C(void *obj, s16 del);

extern void *fn_1_231A8(void *obj, s16 del);

extern u8 lbl_1_data_228[];

extern u8 lbl_1_data_24C[]; /* base class vtable of the view */

/* View (size >= 0x20C): the 4 split-screen cameras, their viewport slide-in and a state delegate. */
typedef struct M726View_s {
    /* 0x000 */ u8 base[8];
    /* 0x008 */ void *vtbl;
    /* 0x00C */ u8 padC[4];
    /* 0x010 */ u8 hook10[4]; /* M726HOOK sub-object (fn_1_23154 / fn_1_231A8); its vtable is vtbl14 */
    /* 0x014 */ void *vtbl14;
    /* 0x018 */ u8 pad18[0x1B4 - 0x18];
    /* 0x1B4 */ u8 sub1B4[0x1DC - 0x1B4];
    /* 0x1DC */ s32 timer; /* frames until the slide-out starts */
    /* 0x1E0 */ s32 vals[4]; /* camera viewport widths that shrink to targets */
    /* 0x1F0 */ u8 pad1F0[0x1FC - 0x1F0];
    /* 0x1FC */ u8 movieActive;
    /* 0x1FD */ u8 pad1FD[3];
    /* 0x200 */ M726DELEGATE cb;
} M726VIEW;

/* Resource holder (singleton bss_C, built by fn_1_5110): sprite animations loaded at setup. */
typedef struct M726Res_s {
    /* 0x00 */ void *vtbl; /* listener, data_130 */
    /* 0x04 */ M726INTVEC anims; /* ANIMDATA *, see fn_1_5110 */
    /* 0x10 */ M726INTVEC models;
} M726RES;

/* Event delivered to listeners: key (0 setup, 2 go, ...), sub type and value. */
typedef struct M726Event_s {
    /* 0x00 */ s32 key;
    /* 0x04 */ s32 type;
    /* 0x08 */ s32 value;
} M726EVENT;

void fn_1_6818(M726RES *thisP, M726EVENT *ev);

extern struct M726Res_s *lbl_1_bss_C;

void fn_1_65EC(struct M726Res_s *thisP, struct M726Event_s *ev);

/* Timer wrapper object (bss_58): fn_1_B798 builds it with a 0x708 frame MgTimer. */
typedef struct M726Timer_s M726TIMER; /* defined after M726DELEGATE */

extern M726TIMER *lbl_1_bss_14;

/* Timer wrapper object (bss_58, size 0x2C). The broadcaster base is at +0, the engine base object at +4. */
struct M726Timer_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl0C;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ MGTIMER *timer;
    /* 0x18 */ u8 started; /* set once elapsed passes 270 (the MgTimer is then switched on) */
    /* 0x19 */ u8 unk19;
    /* 0x1C */ f32 elapsed; /* frames/60 since the state started (compared with 270) */
    /* 0x20 */ M726DELEGATE cb;
};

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

typedef struct Registry_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ TREE *map;
} REGISTRY;

typedef struct ModelRef_s {
    /* 0x0 */ s16 id;
} MODELREF;

typedef struct PtrVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void **data;
} PTRVEC;

typedef struct View_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ struct ModelRef_s *bg;
    /* 0x08 */ struct ModelRef_s *bg2;
    /* 0x0C */ PTRVEC anims;
    /* 0x18 */ PTRVEC models;
} VIEW;

typedef struct EngReg_s {
    /* 0x00 */ TREE types;
    /* 0x10 */ TREE pre;
    /* 0x20 */ TREE post;
} ENGREG;

typedef struct GameSub_s {
    /* 0x00 */ u8 hubHolder[4];
    /* 0x04 */ ENGREG reg;
    /* 0x34 */ VIEW view;
} GAMESUB;

typedef struct GameObj_s {
    /* 0x000 */ void **vtbl;
    /* 0x004 */ u8 pad4[0x2C];
    /* 0x030 */ void **thrVtbl;
    /* 0x034 */ u8 pad34[0x334];
    /* 0x368 */ u8 anyFlag; /* any player flag set: picks the jingle */
    /* 0x369 */ u8 pad369[3];
    /* 0x36C */ s32 bgm; /* BGM stream handle */
    /* 0x370 */ MODELREF **modelHolder;
    /* 0x374 */ GAMESUB *sub;
    /* 0x378 */ REGISTRY events;
} GAMEOBJ;

void fn_1_1B138(void);

s32 ThreadResume(struct CThread_s *thread, s32 arg);

void fn_1_212CC(void);

/* Resource holder (singleton bss_14, built by fn_1_551C): sprite animations and models loaded at setup. */
typedef struct M726GameData_s {
    /* 0x00 */ void *vtbl; /* data_290 */
    /* 0x04 */ u8 pad4[8];
    /* 0x0C */ M726INTVEC anims; /* ANIMDATA * */
    /* 0x18 */ M726INTVEC models;
} M726GAMEDATA;

extern void *fn_1_20E18(M726REG *thisP, s16 del);

extern void *fn_1_1B034(void *obj, s16 del);

extern M726GAMEDATA *fn_1_5ACC(M726GAMEDATA *thisP, s16 del);

extern M726TIMER *Timer_dtor(void *p, s32 del);

MODELREF ** fn_1_F390(void *self, s16 del);

extern void *lbl_1_bss_0;

void fn_1_9B60(struct M726Board_s *thisP);

void fn_1_9C60(struct M726Board_s *thisP);

extern M726VEC *fn_1_BA8C(M726VEC *v, s16 del);

/* Assigning a member function pointer copies it through a temporary. */
#define M726_SET_CB(dst, src) \
    do { \
        M726DELEGATE cbTmp = (src); \
        (dst) = cbTmp; \
    } while (0)

extern M726DELEGATE lbl_1_data_480;

extern M726TIMER *lbl_1_bss_10;

extern s32 lbl_1_bss_30;

extern s32 lbl_1_bss_34;

extern s32 lbl_1_bss_38;

/* m764: 4 player minigame on a stage with a scene model and a camera. Work structs are guesses
 * from field use. The game work lives in lbl_1_bss_0 and is 0x104C bytes. */

/* Camera work (game->cam), 0xA4 bytes. */
typedef struct M726Cam_s {
    /* 0x00 */ u8 unk0[4];
    /* 0x04 */ s32 cameraBit;
    /* 0x08 */ s16 enabled;
    /* 0x0A */ u8 unkA[2];
    /* 0x0C */ Vec pos;
    /* 0x18 */ Vec target;
    /* 0x24 */ Vec posBase;
    /* 0x30 */ Vec targetBase;
    /* 0x3C */ Vec posGoal;
    /* 0x48 */ Vec targetGoal;
    /* 0x54 */ u8 unk54[0x24];
    /* 0x78 */ f32 fov;
    /* 0x7C */ u8 unk7C[0x10];
    /* 0x8C */ s16 moveOn;
    /* 0x8E */ u8 unk8E[2];
    /* 0x90 */ s32 moveTime;
    /* 0x94 */ Vec moveOfs;
    /* 0xA0 */ f32 moveSpeed;
} M726CAM; /* size 0xA4 */

/* Camera object (type 8, 0x98 bytes): main camera 1 plus a mirrored camera 2 for the water reflection. */
typedef struct M726CamObj_s {
    /* 0x00 */ M726OBJ base;
    /* 0x10 */ M726MODELREC mdl;
    /* 0x14 */ u8 pad14[4];
    /* 0x18 */ M726CAMENT cam;
    /* 0x54 */ u8 pad54[0x94]; /* 0x68: saved camera block, 0xE8: state delegate (see fn_1_C0CC) */
} M726CAMOBJ;

void fn_1_F8A8(M726S16VEC *v, u16 *pos, u32 n, u16 *val);

extern char lbl_1_data_6D7[];

extern char lbl_1_data_6BA[];

static u16 *S16V_Begin(M726S16VEC *v)
{
    u16 **p = &v->data;

    return *p;
}

/* Panel (0x2C bytes, virtual dtor in slot 2). */
typedef struct M726PanelVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ void *(*dtor)(void *p, s16 del);
} M726PANELVTBL;

typedef struct M726Panel_s {
    /* 0x0 */ M726PANELVTBL *vtbl;
} M726PANEL;

extern M726TIMER *lbl_1_bss_8;

extern s32 lbl_1_bss_40;

extern s32 lbl_1_bss_44;

extern s32 lbl_1_bss_48;

/* Blob shadow decal (engine object, type 6; vtable data_A8): flat textured square under a character. */
typedef struct M726Shadow_s {
    /* 0x00 */ M726OBJ obj;
    /* 0x10 */ M726MODELREC rec;
    /* 0x14 */ ANIMDATA *anim;
    /* 0x18 */ Vec pos;
    /* 0x24 */ f32 size; /* half width */
} M726SHADOW;

void fn_1_10338(M726SHADOW *thisP, Mtx cam);

extern u8 lbl_1_data_730[];

/* Particle effect base (size 0x40): one Hu3D particle model; +0x18 is its HU3D_PARTICLE. */
typedef struct M726Particle_s {
    /* 0x00 */ u8 base[8];
    /* 0x08 */ void *vtbl;
    /* 0x0C */ u8 padC[4];
    /* 0x10 */ s16 model;
    /* 0x12 */ u8 pad12[6];
    /* 0x18 */ HU3D_PARTICLE *particle;
    /* 0x1C */ Vec vel;
    /* 0x28 */ Vec pos;
    /* 0x34 */ u8 unk34;
    /* 0x35 */ u8 pad35[3];
    /* 0x38 */ f32 unk38;
    /* 0x3C */ s32 unk3C;
} M726PARTICLE;

void fn_1_10F78(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);

extern u8 lbl_1_data_720[];

void fn_1_11798(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);

extern s32 lbl_1_bss_50;

extern s8 lbl_1_bss_54;

/* ===== Sort of s32 arrays (introsort-like quicksort, selection sort below 21): job r1p4 ===== */
/* Comparator functor: compares against the pivot the pointer refers to. */
typedef struct M726Cmp_s {
    /* 0x0 */ u8 pad;
    /* 0x4 */ s32 *piv;
} M726CMP;

void fn_1_121A8(s32 *a, s32 *b, s32 *c);

s32 *fn_1_12298(s32 *first, s32 *last, M726CMP *cmp);

s32 *fn_1_125C4(s32 *first, s32 *last, M726CMP *cmp);

void fn_1_129AC(s32 *first, s32 *last);

#define M726_SWAP(a, b)     \
    {                       \
        s32 swapTmp = *(a); \
        *(a) = *(b);        \
        *(b) = swapTmp;     \
    }

static u8 M726_Lt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M726_Lt1(M726CMP *c, s32 *a)
{
    return M726_Lt0(a, c->piv);
}

static u8 M726_Gt0(s32 *a, s32 *b)
{
    return *a < *b;
}

static u8 M726_Gt1(M726CMP *c, s32 *a)
{
    return M726_Gt0(c->piv, a);
}

extern void fn_1_12ECC(u16 a, s32 b, s32 c, f32 d);

f32 M726_Proj(Vec *pos, Vec *out, HU3D_CAMERA *cam, M726SNDVIEW *view)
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

extern void fn_1_163C8(SPRCACHE *m, u8 *cmp, u8 *cmp2);

extern void fn_1_15F5C(SPRCACHE *m, SPRNODE *n);

static SPRNODE **SprRoot(SPRCACHE *m)
{
    return &m->root;
}

extern SPRNODE *fn_1_15E50(SPRNODE **out, SPRCACHE *m, s32 *key);

extern SPRPAIR *fn_1_15D28(SPRCACHE *m, s32 *key);

/* Iterator of the sprite cache (std::map::iterator, by value). */
typedef struct SprIter_s {
    SPRNODE *n;
} SPRITER;

static SPRPAIR *SprDeref(SPRITER *it)
{
    return &it->n->pair;
}

extern void fn_1_16570(SPRNODE *x, SPRNODE *root);

extern void fn_1_16570(SPRNODE *x, SPRNODE *root);

extern char lbl_1_data_820[];
extern char lbl_1_data_9D8[];
extern char lbl_1_data_9F3[];

extern char lbl_1_data_83B[];

extern void fn_1_169B0(SPRNODE *x, SPRNODE **root);

extern void fn_1_16A78(SPRNODE *x, SPRNODE **root);

static SPRNODE *SprParentOf(SPRNODE *n)
{
    return (SPRNODE *)(n->parent & ~1);
}

/* Red-black insert fixup. */
static u8 SprIsRed(SPRNODE *n)
{
    return (n->parent & 1) != 0;
}

#define SPR_PARR(n) ((SPRNODE *)((n)->parent & ~1))

extern void fn_1_171F8(OPHEAP *h, HEAPBLK *blk);

extern M726VEC *fn_1_1A388(M726VEC *vec, s16 del);

extern void fn_1_18B50(M726SOLVE *s, M726LOOK *look, void *b, M726VEC *arr);

extern void fn_1_198E8(M726VEC *v, u32 n, s32 *valp);

extern void fn_1_4B94(M726VEC *v, void **pos, u32 n, void **val);

extern void fn_1_1A32C(M726VEC *v);

extern void fn_1_1A108(M726VEC *v, u32 n);

extern void fn_1_199E0(M726VEC *v, u32 n);

extern void fn_1_19B14(M726VEC *v, Vec *pos, u32 n, Vec *val);

/* ---- Slice 0x103CC-0x131C8: camera solver passes, vector templates, char motion wrapper ---- */
extern f32 lbl_1_rodata_C6C;

/* A sphere the camera solver has to keep in view: center and radius. */
typedef struct M726Sphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} M726SPHERE;

static f32 M726_Min1(f32 a, f32 b)
{
    return (a < b) ? a : b;
}

static f32 M726_Min2(f32 a, f32 b)
{
    return M726_Min1(a, b);
}

extern char lbl_1_data_880[];

extern char lbl_1_data_895[];

extern char lbl_1_data_8CC[];

extern char lbl_1_data_8AF[];

extern void *fn_1_20BC0(M726OBJ *thisP, s32 type);

extern char lbl_1_data_8F0[];

extern void fn_1_1A554(M726CAMMOTION *thisP, u16 bit);

extern f32 lbl_1_rodata_CA0;

extern void fn_1_25E98(M726MODELREC *obj, f32 v, u8 n);

extern f32 lbl_1_rodata_CA4;

extern f32 fn_1_25DFC(M726MODELREC *obj);

extern f32 fn_1_25D10(M726MODELREC *obj);

/* Camera look with the bit flags the world class keeps behind it. */
typedef struct M726LookEx_s {
    /* 0x00 */ M726LOOK look;
    /* 0x24 */ u8 f0 : 1;
    u8 f1 : 1;
    u8 f2 : 1;
} M726LOOKEX;

extern f32 lbl_1_rodata_D18;

void fn_1_1C9F0(void *pv, u8 *a, u8 *b);

M726VEC *fn_1_1EE84(M726VEC *v, s16 del);

void *fn_1_1F908(struct M726PQ_s *v, u8 *cmp, M726VEC *src);

extern void fn_1_1C0BC(EVMAP *m, EVNODE *n);

/* Result of set::insert: iterator and "inserted" flag. */
typedef struct M726FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct M726EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

extern EVPAIR *fn_1_1EB2C(EVPAIR *out, s32 key, FNSET *set);

extern void fn_1_1D0D0(FNSET *s, u8 *a, u8 *b);

extern void fn_1_1CA30(FNSET *s, FNNODE *n);

extern EVNODE **fn_1_1BEF8(EVNODE **out, EVMAP *m, s32 *key);

extern EVINS *fn_1_1C89C(EVINS *out, EVMAP *m, EVPAIR *pair);
extern u8 lbl_1_data_95A;
extern u8 lbl_1_data_95B;

extern FNINS *fn_1_1CE90(FNINS *out, FNSET *s, M726FUNCTOR **key);

extern void fn_1_1C004(void *itp);

extern u8 fn_1_1BE5C(FNSET *s, M726FUNCTOR **key);

extern f32 fn_1_1EC64(f32 x);

extern void fn_1_1F7F0(M726VEC *q);

extern void fn_1_1B208(M726EVHUB *hub, M726EVMSG *msg);

/* Base class constructors/destructors (other slices). */
extern int printf(const char *fmt, ...);

/* for_each functor: calls fn(element, arg). */
typedef struct M726Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} M726CALLER;

extern char lbl_1_data_910[];

extern s32 fn_1_1B3D0(M726FUNCTOR *f, void *arg);

/* Fire an event now: call every functor registered for its key. */
#define EV_FIRE(hub, mp) \
    { \
        EVNODE *it; \
        EVNODE *tmp; \
        EVNODE *end; \
        EVNODE *e0; \
        \
        fn_1_1BEF8(&tmp, &(hub)->map, &(mp)->key); \
        it = tmp; \
        e0 = (EVNODE *)&(hub)->map.root; \
        end = e0; \
        if (it != end && (it->pair.set.size != 0)) { \
            FNSET *set = &it->pair.set; \
            M726CALLER f; \
            M726CALLER g; \
            M726CALLER ret; \
            FNNODE *i; \
            FNNODE *i0; \
            FNNODE *last; \
            \
            f.fn = (void *)fn_1_1B3D0; \
            f.arg = (mp); \
            g = f; \
            i0 = set->begin; \
            i = i0; \
            last = (FNNODE *)&set->root; \
            while (i != last) { \
                FNNODE **kp = &i; \
                \
                g.fn(i->key, g.arg); \
                fn_1_1C004(kp); \
            } \
            ret = g; \
        } else { \
            printf(lbl_1_data_910, (mp)->key); \
        } \
    }

extern void fn_1_1F874(M726VEC *q, M726QENT *ent);

static FNNODE **FnRoot(FNSET *s)
{
    return &s->root;
}

extern FNNODE *fn_1_1D338(FNSET *s, FNNODE *parent, u8 left, u8 upd, M726FUNCTOR **key);

static u8 FnLessR(u8 *self, M726FUNCTOR **a, M726FUNCTOR **b)
{
    return (u32)*a < (u32)*b;
}

extern u8 lbl_1_data_958;

extern u8 lbl_1_data_959;

extern FNNODE *fn_1_1D484(FNSET *dst, FNNODE *src);

extern void fn_1_1ED10(void *alloc, void *dst, void *src);

extern char lbl_1_data_971[];

extern char lbl_1_data_98B[];

extern void *fn_1_1C884(void *p);

extern void *fn_1_1C88C(void *p);

extern void fn_1_1DB74(u32 *p, u8 red);

extern void fn_1_1DBA0(FNNODE *n, u8 red);

extern u8 fn_1_1DBCC(FNNODE *n);

extern void fn_1_1DBFC(u32 *p, u32 v);

extern void *fn_1_1EE20(void *alloc, u32 n, void *hint);

extern void fn_1_1EDEC(void *alloc, s32 *dst, s32 *src);

extern void *fn_1_1FEAC(s32 size, void *p);

extern void fn_1_1FEB4(char *msg);

#define FN_COPY3(c, s, par, fld) \
    c = fn_1_1EE20(fn_1_1C884(dst), 1, 0); \
    c->right = c->left = 0; \
    if ((s)->left != 0) { \
        c->left = fn_1_1D484(dst, (s)->left); \
        fn_1_1DBFC(&c->left->parent, (u32)c); \
    } \
    if ((s)->right != 0) { \
        c->right = fn_1_1D484(dst, (s)->right); \
        fn_1_1DBFC(&c->right->parent, (u32)c); \
    } \
    fn_1_1EDEC(fn_1_1C88C(dst), (s32 *)&c->key, (s32 *)&(s)->key); \
    fn_1_1DBA0(c, fn_1_1DBCC(s)); \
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
            fn_1_1FEB4(lbl_1_data_971); \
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
        M726FUNCTOR **kp = &p->key; \
        fn_1_1C88C(dst); \
        kp = fn_1_1FEAC(4, kp); \
        if (kp != 0) { \
            *kp = (s)->key; \
        } \
    } \
    { \
        u8 red = fn_1_1DBCC(s); \
        fn_1_1DB74(&p->parent, red != 0); \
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

extern void fn_1_1EF10(M726VEC *v);

/* Delayed event queue: vector<M726QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct M726PQ_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ M726QENT *data;
    /* 0xC */ u8 cmp;
} M726PQ;

extern char lbl_1_data_95C[];

#define QENT_COPY(d, s) \
    (d)->msg.key = (s)->msg.key; \
    (d)->msg.b = (s)->msg.b; \
    (d)->msg.c = (s)->msg.c; \
    (d)->time = (s)->time;

extern char lbl_1_data_9A6[];

extern void fn_1_1FB14(M726QENT *first, M726QENT *last, u8 *cmp);

extern void fn_1_1F0EC(M726VEC *q, M726QENT *pos, u32 n, M726QENT *val);

extern void fn_1_1F9EC(M726QENT *first, M726QENT *last, u8 *cmp);

void fn_1_1EF6C(M726VEC *qv, M726QENT *first, M726QENT *last, u8 *a);

void fn_1_1FC38(M726QENT *first, M726QENT *last, u8 *cmp);

/* greater<>: the entry due earlier is the top. */
static u8 QEntGt(M726QENT *a, M726QENT *b)
{
    u32 r = a->time > b->time;

    return r;
}

/* Copy an entry to a stack temporary (message as a block, time as a float). */
#define QENT_TMP(t, s)     (t).msg = (s)->msg;     (t).time = (s)->time;

extern void fn_1_1FDC0(M726QENT *first, s32 len, s32 hole, M726QENT *val, u8 *cmp);

extern void fn_1_1B68C(void *p);

extern void fn_1_1B794(void *p, s32 arg);

extern u8 lbl_1_data_9C8;

extern void fn_1_20A10(BCMAP *m, u8 *a, u8 *b);

extern void *fn_1_1B6A8(void *p, s16 del);

extern void fn_1_204D0(BCMAP *m, BCNODE *n);

typedef struct M726FVtbl_s {
    /* 0x0 */ void *rtti[2];
    /* 0x8 */ M726FUNCTOR *(*dtor)(M726FUNCTOR *f, s16 del);
    /* 0xC */ void (*call)(M726FUNCTOR *f, s32 *ev);
} M726FVTBL;

static BCNODE **BcRoot(BCMAP *m)
{
    return &m->root;
}

extern void fn_1_203A0(BCNODE **out, BCMAP *m, s32 *key);

extern void fn_1_20438(BCNODE **out, BCMAP *m, s32 *key);

/* std::less through a spilled `this`. */
static u8 MapLess(u8 *self, s32 *a, s32 *b)
{
    u8 *volatile s = self;

    return *a < *b;
}

extern BCNODE *fn_1_20A50(BCMAP *m, BCNODE *parent, u8 left, u8 upd, BCPAIR *pair);

extern void *fn_1_2326C(LNODE *node, s16 del);

extern void fn_1_2253C(SPRCACHE *m, SPRNODE *n);

typedef struct M726RegIns_s {
    REGNODE *it;
    u8 ok;
} REGINS;

extern void fn_1_23324(LNODE *obj, LNODE *head);

extern void fn_1_21AB8(REGNODE **out, REGMAP *m, s32 *key);

extern REGINS *fn_1_223A8(REGINS *out, REGMAP *m, REGPAIR *pair);

extern void fn_1_22FA4(LNODE *head, void (*fn)(void *obj));

extern void fn_1_21E30(REGNODE **out, REGMAP *m, s32 *key);

extern REGPAIR *fn_1_21BC4(REGMAP *m, s32 *key);

extern s32 fn_1_21718(s32 key);

extern void fn_1_2112C(void *obj);

extern REGINS *fn_1_229A8(REGINS *out, REGMAP *m, REGPAIR *pair);

extern u8 fn_1_21CEC(REGMAP *m, s32 *key);

void fn_1_44A4(M726INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val);

extern void fn_1_21F3C(SPRCACHE *m, SPRNODE *n);

static REGNODE **RegRoot(REGMAP *m)
{
    return &m->root;
}

/* std::less<s32>. */
static u8 RegLess(u8 *self, s32 a, s32 b)
{
    return a < b;
}

extern REGNODE *fn_1_1CDD8(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);

extern void fn_1_22E0C(REGMAP *m, REGNODE **it);

extern REGNODE *fn_1_22B3C(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);

extern u8 lbl_1_data_A2E;

extern u8 lbl_1_data_A2F;

static u8 RegLessR2(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}

extern REGNODE *fn_1_22CA4(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);

extern u8 lbl_1_data_A2C;

extern u8 lbl_1_data_A2D;

extern char lbl_1_data_A67[];

extern char lbl_1_data_A4D[];

extern void fn_1_1DD4C(FNNODE *z, FNNODE *root);

extern void fn_1_232D0(LNODE *n);

extern void fn_1_23354(LNODE *thisP, LNODE *other);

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

extern GAMESHELLVTBL lbl_1_data_A98;

extern void ThreadBaseNop(void);

extern s32 ThreadYield(void *thread, s32 arg);
u8 GameShell_MesDone(void);

extern s32 lbl_1_bss_70;

extern s32 lbl_1_bss_78;

/* Same list minus every name in `names`. */
void fn_1_25618(M726MODELREC *thisP, M726VEC *out, M726VEC *names);

extern void **fn_1_263A0(M726VEC *v, void **it);

extern M726VEC *fn_1_27344(M726VEC *v, s16 del);

/* Model with a motion list (0x10 bytes): model record and the loaded motion ids (fn_1_26430). */
typedef struct M726MotMdl_s {
    /* 0x00 */ M726MODELREC rec;
    /* 0x04 */ M726INTVEC motions;
} M726MOTMDL;

void fn_1_26D0C(M726VEC *v, M726MOTENT *volatile pos, u32 n, M726MOTENT *val);

extern char lbl_1_data_B00[];

extern char lbl_1_data_B1D[];

extern void fn_1_273D0(M726VEC *v);

extern char lbl_1_data_580[];

/* Spray particle effect (0x28 bytes, res anim 6, 0x40 particles). */
typedef struct M726Spray_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ ANIMDATA *anim;
    /* 0x08 */ HU3D_PARTICLE *particle;
    /* 0x0C */ Vec pos;
    /* 0x8 */ Vec vel;
    /* 0x24 */ u8 active;
    /* 0x25 */ u8 stop;
} M726SPRAY;

void fn_1_F234(M726SPRAY *thisP, Mtx mtx);

extern char lbl_1_data_4FB[];

extern char lbl_1_data_4DE[];

void fn_1_13DA4(M726LOOK *look, M726POSE *pose);
M726VEC *fn_1_15630(M726VEC *v, s16 del);
void fn_1_1A874(M726LOOK *dst, M726LOOK *src);
void fn_1_16FD0(EVMAP *m, EVNODE *n);
void fn_1_1DC10(FNSET *s, FNNODE **it);
void *fn_1_1D444(M726HOOK *thisP, s16 del);
void *fn_1_23154(M726HOOK *thisP);
LSN *fn_1_23494(LSNCMP cmp, LSN *volatile head);
void fn_1_24D3C(M726MODELREC *thisP, s32 attr);
s16 fn_1_26B90(M726MODEL2 *c, u32 key);
void fn_1_1EAD4(M726MODEL2 *c, u32 key, s32 attr);
void fn_1_1EBC8(M726MODEL2 *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_1E974(M726MODEL2 *c, u32 key);
M726MODEL2 *fn_1_1E758(M726MODEL2 *m, u32 id);
void *fn_1_1E8E8(M726MODEL2 *m, s16 del);
void fn_1_1C330(void *obj, ANIMDATA *src, M726VECV *buf, s32 aniso);
M726VECV *fn_1_174E0(M726VECV *v, s16 del);
M726MODEL *fn_1_24A7C(M726MODEL *m, s32 id, s32 arg);
M726MARK *fn_1_5450(M726MARK *thisP, s16 del);
M726VPAD *fn_1_17374(M726VPAD *vp, u16 camBit, f32 start);
void *fn_1_231A8(void *p, s16 del);
void fn_1_6818(M726RES *thisP, M726EVENT *ev);
void fn_1_65EC(struct M726Res_s *thisP, struct M726Event_s *ev);
void fn_1_212CC(void);
void *fn_1_20E18(M726REG *thisP, s16 del);
void *fn_1_1B034(void *self, s16 del);
M726GAMEDATA *fn_1_5ACC(M726GAMEDATA *thisP, s16 del);
void fn_1_9B60(struct M726Board_s *thisP);
void fn_1_9C60(struct M726Board_s *thisP);
void fn_1_10338(M726SHADOW *thisP, Mtx cam);
void fn_1_10F78(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
void fn_1_11798(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
s16 fn_1_BF60(f32 *x, s32 *range);
void fn_1_15F5C(SPRCACHE *m, SPRNODE *n);
SPRPAIR *fn_1_15D28(SPRCACHE *m, s32 *key);
SPRNODE *fn_1_15E50(SPRNODE **out, SPRCACHE *m, s32 *key);
void fn_1_1C0BC(EVMAP *m, EVNODE *n);
EVNODE **fn_1_1BEF8(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_1CA30(FNSET *s, FNNODE *n);
EVINS *fn_1_1C89C(EVINS *out, EVMAP *m, EVPAIR *pair);
void *fn_1_1C88C(void *p);
void *fn_1_1C884(void *p);
void *fn_1_1B6A8(void *p, s16 del);
void fn_1_204D0(BCMAP *m, BCNODE *n);
BCNODE *fn_1_20A50(BCMAP *m, BCNODE *parent, u8 left, u8 upd, BCPAIR *pair);
void fn_1_2253C(SPRCACHE *m, SPRNODE *n);
void fn_1_21F3C(SPRCACHE *m, SPRNODE *n);
REGNODE *fn_1_1CDD8(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
void fn_1_F234(M726SPRAY *thisP, Mtx mtx);

void fn_1_10CC(void);
void fn_1_1304(void);
void fn_1_1BF0(void);
void fn_1_240C(void);
void fn_1_26A8(void);
void fn_1_432C(void);
void fn_1_656C(void *g);
void fn_1_6570(void *g);
void fn_1_712C(void);
s32 fn_1_7130(void);
void fn_1_7B84(void);
void fn_1_AD64(void);
void fn_1_AD68(void);
void fn_1_B128(void);
void fn_1_D7AC(void);
void fn_1_E130(void);
void fn_1_F224(u8 *p);
void fn_1_10F24(void);
void fn_1_11744(void);
void fn_1_12EC8(void);
void fn_1_16B9C(void *p);
void fn_1_16BA0(SPRCACHE *m);
void fn_1_16BCC(SPRCACHE *m, SPRPAIR *p);
void fn_1_1A804(void);
void fn_1_1A808(void);
void fn_1_1A870(void);
void *fn_1_1C890(void *p);
void *fn_1_1C898(void *p);
void fn_1_1EC7C(void *p);
void fn_1_1EC80(FNSET *m);
void *fn_1_1EC84(void *p);
void fn_1_1EC88(void *p);
void fn_1_1EC8C(void *p);
void fn_1_1ECB8(FNSET *m, void *p);
void fn_1_20320(BCMAP *m, void *p);
void fn_1_20BB8(void *p);
void fn_1_20BBC(BCMAP *m);
void *fn_1_2239C(void *p);
void fn_1_223A4(SPRCACHE *m);
void *fn_1_2299C(void *p);
void fn_1_229A4(SPRCACHE *m);
void fn_1_230EC(void *p);
void fn_1_230F0(SPRCACHE *m);
void fn_1_230F4(void *p);
void fn_1_230F8(SPRCACHE *m);
void fn_1_23124(SPRCACHE *m, void *p);
void fn_1_23150(SPRCACHE *m, void *p);
void fn_1_245D4(void);
void fn_1_24774(void);


f32 fn_1_17AAC(f32 *obj);

#define REGB_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_15F5C(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_15F5C(m, (c)->right); \
    } \
    fn_1_163C4(m); \
    fn_1_16BCC(m, &(c)->pair); \
    fn_1_16BA4(fn_1_163BC(m), (c), 1);

#define REGB_ERASE2(b) \
    if ((b)->left != 0) { \
        SPRNODE *c = (b)->left; \
        REGB_ERASE3(c) \
    } \
    if ((b)->right != 0) { \
        SPRNODE *c = (b)->right; \
        REGB_ERASE3(c) \
    } \
    fn_1_163C4(m); \
    fn_1_163BC(m); \
    OpDelete(b);

#define REGB_ERASE1(a) \
    if ((a)->left != 0) { \
        SPRNODE *b = (a)->left; \
        REGB_ERASE2(b) \
    } \
    if ((a)->right != 0) { \
        SPRNODE *b = (a)->right; \
        REGB_ERASE2(b) \
    } \
    fn_1_16BA0(m); \
    fn_1_16B9C(&m->root); \
    OpDelete(a);

void *fn_1_163C4(void *a);
void *fn_1_163BC(SPRCACHE *m);
void fn_1_16BA4(void *alloc, void *p, s32 n);

s32 fn_1_52C(f32 *cur, f32 *tgt, f32 *rate);
struct M726CtrlOwner_s;
u8 *fn_1_8E8(u8 *thisP, struct M726CtrlOwner_s *owner);
void fn_1_26AC(s32 id);
void fn_1_3E90(void *thisP);
void *fn_1_49E4(void **thisP, s16 del);
u8 **fn_1_7200(u8 **thisP, s16 del);
void *fn_1_728C(void **p, s16 del);
void *fn_1_72E4(void **p, s16 del);
void fn_1_733C(void);
void *fn_1_A3FC(void *p, s16 del);
void *fn_1_A45C(void *p, s16 del);
void fn_1_BE68(void);
void *fn_1_C954(void *p, s16 del);
/* Player object (0x9C): model handles and the motion list used by the mode handlers. */
typedef struct M726PlayerObj_s {
    /* 0x00 */ M726OBJ base;
    /* 0x10 */ s16 model;
    /* 0x12 */ s16 charNo;
    /* 0x14 */ s32 id; /* player number */
    /* 0x18 */ s32 kind; /* 0: chaser, else runner (fn_1_CAD4) */
    /* 0x1C */ s32 slot;
    /* 0x20 */ u8 f20;
    /* 0x21 */ u8 pad21[3];
    /* 0x24 */ MGPLAYER *mgp;
    /* 0x28 */ void *ctrl;
    /* 0x2C */ Vec pos;
    /* 0x38 */ Vec rot;
    /* 0x44 */ u8 active;
    /* 0x45 */ u8 pad45[3];
    /* 0x48 */ s32 field48;
    /* 0x4C */ s32 f4C;
    /* 0x50 */ s32 f50;
    /* 0x54 */ s32 f54;
    /* 0x58 */ M726MODELREC *rec;
    /* 0x5C */ Vec recPos;
    /* 0x68 */ u8 f68;
    /* 0x69 */ u8 f69;
    /* 0x6A */ u8 pad6A[2];
    /* 0x6C */ f32 f6C;
    /* 0x70 */ s32 score;
    /* 0x74 */ void *fx;
    /* 0x78 */ M726BCAST bcast;
    /* 0x80 */ M726DELEGATE cb;
    /* 0x8C */ u32 mode;
    /* 0x90 */ M726S16VEC motions;
} M726PLAYEROBJ;
/* Event delivered to the player handlers: the payload pointer is at +8. */
typedef struct M726PlEvent_s {
    /* 0x0 */ s32 f0;
    /* 0x4 */ s32 f4;
    /* 0x8 */ void *data;
} M726PLEVENT;
typedef struct M726Board_s {
    /* 0x00 */ M726OBJ base;
    /* 0x10 */ M726INTVEC players; /* data = array of player object pointers */
    /* 0x1C */ Vec pos[4];
    /* 0x4C */ f32 rot[4];
    /* 0x5C */ s32 id[4];
    /* 0x6C */ u8 flag[4];
    /* 0x70 */ M726INTVEC vec70;
    /* 0x7C */ Vec pos2[3]; /* fn_1_9A28 / fn_1_9C60 copies of three objects' positions */
    /* 0xA0 */ u8 flag2[4];
    /* 0xA4 */ s32 val2[3];
    /* 0xB0 */ u8 padB0[0x104C - 0xB0];
} M726BOARD;
typedef struct M726Com_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ M726PLAYEROBJ *owner;
    /* 0x20 */ u8 pad20[0x24];
    /* 0x44 */ s32 level; /* difficulty index, 0..3 */
    /* 0x48 */ Vec pos;
    /* 0x54 */ Vec dir;
    /* 0x60 */ u8 pad60[0xC];
    /* 0x6C */ Vec goal;
    /* 0x78 */ Vec toGoal;
    /* 0x84 */ s32 slot; /* player slot of the nearest rival */
    /* 0x88 */ s32 node; /* current waypoint */
    /* 0x8C */ s32 prevNode;
    /* 0x90 */ f32 timer;
    /* 0x94 */ u8 moving;
    /* 0x95 */ u8 pad95[0xB];
    /* 0xA0 */ f32 minDist;
    /* 0xA4 */ s32 rivalIdx;
    /* 0xA8 */ f32 waitAC;
    /* 0xAC */ u8 flagAC;
    /* 0xAD */ u8 padAD[3];
    /* 0xB0 */ f32 repathWait;
    /* 0xB4 */ u8 flagB4; /* 1 = walking to the next point */
    /* 0xB5 */ u8 padB5[7];
    /* 0xBC */ u8 mode; /* 1 = edge placement */
    /* 0xBD */ u8 padBD[3];
    /* 0xC0 */ s32 stepsLeft;
    /* 0xC4 */ s32 lastNode;
    /* 0xC8 */ u8 padC8[0x14];
    /* 0xDC */ M726DELEGATE delegateDC; /* current state callback */
} M726COM;
void fn_1_E3E0(M726PLAYEROBJ *thisP, s32 dataNum);
void fn_1_FF90(void);
void fn_1_11B40(s32 *arr, s32 n);
void fn_1_11BF4(s32 *out);
void fn_1_11CD0(s32 *out);
void fn_1_11DAC(s32 *out);
void fn_1_11E88(s32 *out);
s32 fn_1_12C68(f32 dist);
s16 fn_1_12D5C(f32 *x, s32 *range);
void fn_1_12E4C(s32 id);
void fn_1_12E74(s32 id);
void fn_1_12E9C(s32 lo, s32 hi, f32 far, f32 near);
void fn_1_12F2C(s32 layout);
s32 fn_1_155E4(s32 id, s16 pitch);
void fn_1_1561C(void);
void fn_1_15720(void);
void fn_1_1587C(void);
void fn_1_158FC(void);
void fn_1_15998(s32 *ids, s32 count);
void fn_1_15B64(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
void *fn_1_16BD0(s32 size);
void *fn_1_16EE8(u32 size);
void OpDeleteArr(void *ptr);
void *fn_1_17408(void *thisP, s16 del);
void fn_1_183CC(void *p);
void *fn_1_1A80C(void *p);
typedef struct M784Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M784VEC;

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

struct M725EvHub_s;

struct M725Vec_s;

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

void * fn_1_1A8D4(M725EVHUB *p);
void *fn_1_1A98C(void *p, s16 del);
void *fn_1_1A9F4(void *p, s16 del);
void *fn_1_1AF60(void *self);
void fn_1_1B7E8(s32 a, s32 b, s32 *c, f32 delay);
void fn_1_1BAAC(s32 a, s32 b, f32 delay);
void *fn_1_1EB84(void *sv, s16 del);
void fn_1_1ECE4(void *alloc, void *elem);
void *fn_1_201D4(void **pp, s16 del);
void *fn_1_20930(void *p);
void *fn_1_20938(void *p);
void *fn_1_20C44(void *obj, s16 del);
void *fn_1_20D08(void *obj);
void *fn_1_22F48(void *obj, s16 del);
void *fn_1_23094(void *obj, s16 del);
void GameShell_SetNoFade(void);
void GameShell_MesStart(void);
void GameShell_MesFinish(void);
void GameShell_ShowRecord(s32 record);
void WipeFadeIn(void);
void GameShell_Finish(void);
void GameShell_ShowResult(void);
void fn_1_245D8(void *thread);
void fn_1_24638(void *thread);
void fn_1_246F4(void);
s32 fn_1_24A10(s32 n);
void fn_1_25794(M726MODELREC *thisP);
void fn_1_2588C(M726MODELREC *thisP);
void fn_1_258BC(M726MODELREC *thisP);
void fn_1_26214(M726MODELREC *thisP);
void fn_1_26244(M726MODELREC *thisP);
void fn_1_26378(void);
void fn_1_2638C(void);
void *fn_1_2649C(void *p, s16 del);
void *fn_1_264FC(void *p, s16 del);
void RandSeed(u32 seed);
s32 fn_1_2845C(void);
f32 fn_1_284E0(void);
f32 fn_1_28508(f32 scale);
f32 fn_1_28540(f32 a, f32 b);
void fn_1_28590(void);

f32 fn_1_C0(Vec *v);
void fn_1_878(M726CTRL *thisP);
M726INTVEC *fn_1_2AB8(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_2B4C(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_43A8(M726INTVEC *thisP, s16 del);
s32 *fn_1_442C(M726INTVEC *thisP, u32 idx);
void fn_1_4AEC(register M726FUNCTOR *fp, register void *ap);
void fn_1_4B38(register M726FUNCTOR *fp, register void *ap);
ANIMDATA *fn_1_4B84(s32 dataNum);
M726VIEW *fn_1_4D3C(M726VIEW *thisP, s16 del);
ANIMDATA *fn_1_54D0(s32 dataNum);
M726INTVEC *fn_1_588C(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_5920(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_59AC(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_5A40(M726INTVEC *thisP, s16 del);
void fn_1_6574(M726RES *thisP, M726EVENT *ev);
M726TIMER *fn_1_681C(M726TIMER *thisP, s16 del);
void fn_1_6BB4(GAMEOBJ *thisP);
M726INTVEC *fn_1_700C(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_70A0(M726INTVEC *thisP, s16 del);
void fn_1_9428(register M726FUNCTOR *fp, register void *ap);
M726INTVEC *fn_1_95A0(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_9634(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_96C0(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_9754(M726INTVEC *thisP, s16 del);
struct M726Board_s *fn_1_97E0(struct M726Board_s *thisP, s16 del);
void fn_1_9B28(OMOBJ *obj);
M726GAMEDATA *fn_1_9DA0(M726GAMEDATA *thisP, s16 del);
void fn_1_B1F4(M726VIEW *thisP);
M726TIMER *fn_1_B238(M726TIMER *thisP, s16 del);
s32 *fn_1_B294(M726INTVEC *thisP, u32 idx);
void fn_1_B30C(M726VEC *v, struct M726Seg_s *pos, u32 n, struct M726Seg_s *volatile val);
s32 *fn_1_B9B8(M726INTVEC *thisP, u32 idx);
void fn_1_BA30(M726VEC *v);
void fn_1_BD68(register M726FUNCTOR *fp, register void *ap);
void fn_1_BDB4(register M726FUNCTOR *fp, register void *ap);
void fn_1_C2E0(M726CAM *cam);
void fn_1_C388(M726CAMOBJ *thisP, f32 t);
void fn_1_C5EC(register M726FUNCTOR *fp, register void *ap);
M726MODELREC *fn_1_C6FC(M726MODELREC *r, s16 del);
void *fn_1_C75C(void *thisP, s16 del);
void fn_1_F120(Mtx mtx, HU3D_PARTICLE *volatile particle);
M726INTVEC *fn_1_F68C(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_F720(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_F7AC(M726INTVEC *thisP, s16 del);
u16 *fn_1_F830(M726S16VEC *v, u32 i);
M726PANEL **fn_1_FCC4(M726PANEL **h, s16 del);
typedef struct M701CtrlHolder_s {
    struct M701Ctrl_s *ctrl;
} M701CTRLHOLDER;

#pragma cplusplus on
/* C++ views for dispatch: a member-function pointer with no argument, and the engine object (M726OBJ layout, vptr at +8,
   deleting destructor first). */
struct M726Cls;
typedef void (M726Cls::*M726PMF0)();
class M726ObjV {
public:
    LNODE node;
    virtual M726ObjV *vdtor(s16 del);
    virtual void update();
};
/* Any class whose vptr is at +0 and whose first virtual is the deleting destructor. */
class M726DtorV {
public:
    virtual M726DtorV *vdtor(s16 del);
};
class M726CtrlV {
public:
    virtual ~M726CtrlV();
};
#pragma cplusplus reset

M701CTRLHOLDER * fn_1_FDBC(M701CTRLHOLDER *self, s16 del);
M726TIMER *fn_1_FE38(M726TIMER *thisP, s16 del);
void fn_1_FF44(register M726FUNCTOR *fp, register void *ap);
void fn_1_10300(HU3D_MODEL *model, Mtx mtx);
M726PARTICLE *fn_1_10EAC(M726PARTICLE *thisP, s16 del);
void fn_1_10F28(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
M726PARTICLE *fn_1_116CC(M726PARTICLE *thisP, s16 del);
void fn_1_11748(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx);
HU3D_CAMERA *fn_1_12A4C(u16 mask);
M726SNDVIEW *fn_1_12AB0(u16 mask);
f32 fn_1_12B14(Vec *pos, Vec *out, HU3D_CAMERA *cam, M726SNDVIEW *view);
s32 fn_1_13354(u16 mask, Vec *pos);
s16 fn_1_134D8(u16 mask, Vec *pos);
void fn_1_13770(u16 mask, Vec *pos, s32 *vol, s32 *pan);
void fn_1_13B50(u16 mask, s32 charNo, Vec *pos);
void fn_1_13E10(u16 mask, s32 id, Vec *pos, u16 delay);
void fn_1_140D8(u16 mask, s32 id, Vec *pos);
void fn_1_144D0(u16 mask, s32 id, Vec *pos, u16 delay);
s16 fn_1_148D0(u16 mask, s32 id, Vec *pos);
void fn_1_14BA0(u16 mask, s32 charNo, Vec *pos);
s32 fn_1_14E60(u16 mask, s32 id, Vec *pos);
void fn_1_15000(u16 mask, s32 charNo, Vec *pos);
void fn_1_15198(u16 mask, s32 charNo, Vec *pos);
SPRCACHE *fn_1_1569C(SPRCACHE *m, s16 del);
ANIMDATA *fn_1_157BC(s32 id);
ANIMDATA *fn_1_15A88(s32 id);
SPRCACHE *fn_1_15CAC(SPRCACHE *m, s16 del);
REGNODE *fn_1_16408(REGMAP *m, REGNODE *parent, u8 left, u8 upd, REGPAIR *pair);
SPRCACHE *fn_1_16B40(SPRCACHE *m, s16 del);
s32 fn_1_16D20(M726DELEGATE *m);
u8 fn_1_16D50(M726DELEGATE *a, M726DELEGATE *b);
M726DELEGATE *fn_1_16E44(s32 adj, M726DELEGATE *src, M726DELEGATE *dst);
void fn_1_17454(M726VPAD *vp, f32 angle);
void fn_1_174BC(M726VPAD *vp, u32 bits);
void fn_1_174CC(M726VPAD *vp, u32 bits);
void fn_1_174DC(M726VPAD *vp);
void fn_1_174EC(M726VPAD *vp);
void fn_1_174FC(M726VPAD *vp);
void fn_1_1773C(M726VPAD *vp, MGPLAYER *player);
void fn_1_17E30(M726LOOK *look, f32 pitch, f32 yaw);
void fn_1_17EF4(M726LOOK *look, f32 pitch);
void fn_1_1814C(M726LOOK *look, f32 roll);
void fn_1_181B8(M726LOOK *look);
void fn_1_182BC(M726LOOK *look, Mtx m);
void fn_1_18310(M726LOOK *look, Vec *v);
void fn_1_18460(M726LOOK *look, Vec *pos);
void fn_1_184CC(M726LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_185C4(M726CAMENT *e, u16 bit);
void fn_1_18604(M726LOOK *look);
f32 fn_1_1863C(M726LOOK *look, void *b, M726VEC *list);
M726SOLVE *fn_1_18708(M726SOLVE *s, s16 del);
M726INTVEC *fn_1_187D4(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_18868(M726INTVEC *thisP, s16 del);
f32 fn_1_188F4(M726LOOK *look, void *b, void *target);
M726INTVEC *fn_1_18A30(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_18AC4(M726INTVEC *thisP, s16 del);
void fn_1_196CC(M726VPORT *v);
void fn_1_19760(M726VPORT *v, u16 bit);
void fn_1_197D8(M726VPORT *v, u16 bit);
void *fn_1_19830(M726VEC *v, s16 del);
void *fn_1_19890(M726VEC *v, s16 del);
M726CAMMOTION *fn_1_1A42C(M726CAMMOTION *thisP, s32 dataNum, u16 bit);
M726CAMMOTION *fn_1_1A4C4(M726CAMMOTION *thisP, s16 del);
void fn_1_1A5E0(M726CAMMOTION *thisP, u16 bit);
void fn_1_1A63C(M726CAMMOTION *thisP);
f32 fn_1_1A6C4(M726CAMMOTION *thisP);
void fn_1_1A73C(M726CAMMOTION *thisP);
M726MODELREC *fn_1_1A7AC(M726MODELREC *thisP, s16 del);
SPRCACHE *fn_1_1AAAC(SPRCACHE *m, s16 del);
EVPAIR *fn_1_1AE3C(EVPAIR *p, s16 del);
void fn_1_1AED0(EVMAP *m, M726FUNCTOR *f);
void fn_1_1B410(M726EVMSG *msg, f32 delay);
SPRCACHE *fn_1_1BD64(SPRCACHE *m, s16 del);
FNSET *fn_1_1BDE0(FNSET *s, s16 del);
EVNODE *fn_1_1D1F8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
M726TIMER *fn_1_1EC08(M726TIMER *thisP, s16 del);
void fn_1_1EC90(void *alloc, FNNODE *n, s32 cnt);
M726BCAST *fn_1_1FEF0(M726BCAST *b, s32 arg);
M726BCAST *fn_1_1FF84(M726BCAST *b, s16 del);
void fn_1_200C4(M726BCAST *b, M726FUNCTOR *f, s32 key);
void fn_1_2012C(M726BCAST *b, s32 *ev);
void fn_1_202F8(void *alloc, BCNODE *n, s32 cnt);
SPRCACHE *fn_1_20D94(SPRCACHE *m, s16 del);
void fn_1_21160(M726REG *reg, REGPAIR *pair);
void fn_1_2147C(s32 key, void (*fn)(void));
void fn_1_21584(s32 key, void (*fn)(void));
LNODE *fn_1_2168C(s32 key);
void fn_1_2180C(s32 key, M726INTVEC *out);
SPRCACHE *fn_1_2193C(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_219B8(SPRCACHE *m, s16 del);
SPRCACHE *fn_1_21A3C(SPRCACHE *m, s16 del);
void fn_1_230FC(void *alloc, SPRNODE *n, s32 cnt);
void fn_1_23128(void *alloc, SPRNODE *n, s32 cnt);
void fn_1_2321C(HU3D_MODEL *model, Mtx *mtx);
void fn_1_232F4(LNODE *n, LNODE *pos);
void fn_1_233DC(LNODE *thisP, LSNCMP cmp);
LSN *fn_1_23B3C(LSN *a);
LSN *fn_1_23B90(LSNCMP cmp, LSN *a, LSN *b);
GAMESHELL *fn_1_23C3C(GAMESHELL *thisP);
GAMESHELL *fn_1_23CC0(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
M726TIMER *fn_1_24698(M726TIMER *thisP, s16 del);
void fn_1_24778(M726MODELREC *thisP);
M726MODELREC *fn_1_247F4(M726MODELREC *thisP, void *data);
M726MODELREC *fn_1_24890(M726MODELREC *thisP, s32 dataNum);
void *fn_1_24974(M726MODELREC *thisP, void *fn);
M726MODELREC *fn_1_24B90(M726MODELREC *thisP, M726MODELREC *volatile src);
M726MODELREC *fn_1_24C40(M726MODELREC *thisP, M726MODELREC *src);
u32 fn_1_24DAC(M726MODELREC *thisP);
void fn_1_24DE0(M726MODELREC *thisP, f32 *src);
void fn_1_24E5C(M726MODELREC *thisP, Vec *v);
Vec *fn_1_24EA4(M726MODELREC *thisP, Vec *v);
void fn_1_24EEC(M726MODELREC *thisP, Vec *v);
Vec *fn_1_24F34(M726MODELREC *thisP, Vec *v);
void fn_1_24F7C(M726MODELREC *thisP, f32 y);
f32 fn_1_24FCC(M726MODELREC *thisP);
void fn_1_25008(M726MODELREC *thisP, Vec *v);
void fn_1_25050(M726MODELREC *thisP, f32 s);
void fn_1_25098(M726MODELREC *thisP, f32 lvl);
u8 fn_1_25140(M726MODELREC *thisP, u16 bit);
void fn_1_251F4(M726MODELREC *thisP, u8 dynamicF);
void fn_1_25238(M726MODELREC *thisP, Vec *v);
void fn_1_2527C(M726MODELREC *thisP, void *p);
Mtx *fn_1_2529C(M726MODELREC *thisP);
void fn_1_252BC(M726MODELREC *thisP, Mtx src);
void fn_1_25324(M726MODELREC *thisP, char *objName, Mtx mtx);
M726NODE *fn_1_25368(M726MODELREC *thisP, const char *name);
void fn_1_253B4(M726MODELREC *thisP, M726VEC *out);
void fn_1_25460(M726MODELREC *thisP, M726VEC *out, char *name);
M726INTVEC *fn_1_254F8(M726INTVEC *thisP, s16 del);
M726INTVEC *fn_1_2558C(M726INTVEC *thisP, s16 del);
void fn_1_257C4(M726MODELREC *thisP, char *objName);
void fn_1_25828(M726MODELREC *thisP, char *objName);
void fn_1_258EC(M726MODELREC *thisP, char *objName);
void fn_1_25924(M726MODELREC *thisP);
void fn_1_25954(M726MODELREC *thisP, char *objName);
void fn_1_259B8(M726MODELREC *thisP, char *objName);
void fn_1_25A18(M726MODELREC *thisP, char *objName);
void fn_1_25A78(M726MODELREC *thisP, char *objName);
void fn_1_25B0C(M726MODELREC *thisP, char *objName);
Vec *fn_1_25BA0(M726MODELREC *thisP, char *objName, Vec *out);
void fn_1_25BF0(M726MODELREC *thisP, f32 t);
void fn_1_25C28(M726MODELREC *thisP, f32 t);
void fn_1_25C60(M726MODELREC *thisP, f32 t);
void fn_1_25C98(M726MODELREC *thisP, f32 start, f32 end);
f32 fn_1_25D94(M726MODELREC *thisP);
f32 fn_1_25DC8(M726MODELREC *thisP);
f32 fn_1_25E30(M726MODELREC *thisP);
f32 fn_1_25E64(M726MODELREC *thisP);
void fn_1_25FA0(M726MODELREC *thisP, f32 speed, u8 inFrames);
s32 fn_1_260A8(M726MODELREC *thisP);
u8 fn_1_261D0(M726MODELREC *thisP);
void fn_1_26274(M726MODELREC *thisP, char *objName, u32 attr);
void fn_1_262B4(M726MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_262F4(M726MODELREC *thisP);
void fn_1_26324(M726MODELREC *thisP, char *objName, s16 dst);
struct M727Vec_s;

typedef struct M727Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M727VEC;

typedef struct M727MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M727MOTENT;

typedef struct M727Model_s {
    /* 0x0 */ s16 id;
} M727MODEL;

typedef struct M727VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M727VECV;

struct M727Model2_s;

typedef struct M727Model2_s {
    /* 0x00 */ M727MODEL m;
    /* 0x04 */ M727VECV motions;
    /* 0x10 */ f32 unk10;
} M727MODEL2;

void fn_1_2664C(M727MODEL2 *c, u32 key);
typedef struct M737Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M737VEC;

struct M737Vec_s;

typedef struct M737MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} M737MOTENT;

typedef struct M737ModelRec_s {
    /* 0x00 */ s16 model;
} M737MODELREC;

typedef struct M737Char_s {
    /* 0x00 */ M737MODELREC m;
    /* 0x04 */ M737VEC motions;
} M737CHAR;

void fn_1_266E8(M737CHAR *c, const u32 *keys, s32 n);
void fn_1_269B4(M726MODEL2 *c, u32 key);
void fn_1_26AFC(M726MODEL2 *c, u32 key, u16 attr);
s32 fn_1_26B38(M726MODEL2 *volatile c);
u32 fn_1_26B7C(M726MOTENT *e, u32 key);
void fn_1_274A0(M726MT *r, u32 *key, u32 len);
f32 fn_1_27B4C(M726MT *r);
f32 fn_1_27D10(M726MT *r);

u8 fn_1_0(Vec *v);
f32 fn_1_84(Vec *a, Vec *b);
f32 fn_1_118(Vec *v);

void fn_1_21C(Vec *out, f32 *ang);
void fn_1_3A4(Vec *out, f32 *ang);

typedef struct M726PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ s32 btnDown;
    /* 0x10 */ s32 btn;
} M726PADIN;

void fn_1_984(void *thisP, M726PADIN *out);
void *fn_1_FC8(void *thisP, s16 del);
void fn_1_104C(register u8 *thisP, void *arg);
void *fn_1_2308(void *thisP, s16 del);
void fn_1_238C(register u8 *thisP, void *arg);

extern u8 lbl_1_data_160[];
extern u8 lbl_1_data_14C[];

#define M726F(p, off, T) (*(T *)((u8 *)(p) + (off)))
extern u8 lbl_1_data_54[];
extern u8 lbl_1_data_60[];

void fn_1_10D0(void *thisP);
void fn_1_1234(Vec *out, M726COM *thisP);
void fn_1_1E1C(void *thisP);

void fn_1_18BC(M726COM *thisP);

void fn_1_1A10(M726COM *thisP);

extern u8 lbl_1_data_204[];
extern u8 lbl_1_data_1F4[];
extern u8 lbl_1_data_3C4[];
extern u8 lbl_1_data_528[];
extern u8 lbl_1_data_518[];
extern u8 lbl_1_data_56C[];
extern u8 lbl_1_data_6F4[];

void *fn_1_485C(void *thisP, s16 del);
void *fn_1_48C8(void *thisP, s16 del);
void fn_1_4934(void *bc, M726BOUND *bound, s32 key);
void fn_1_4A3C(void *bc, M726BOUND *bound, s32 key);
void fn_1_9378(void *bc, M726BOUND *bound, s32 key);
void *fn_1_9484(void *thisP, s16 del);
void *fn_1_BB30(void *thisP, s16 del);
void *fn_1_BB9C(void *thisP, s16 del);
void fn_1_BC08(void *bc, M726BOUND *bound, s32 key);
void fn_1_BCB8(void *bc, M726BOUND *bound, s32 key);
void fn_1_C4D0(void *bc, M726BOUND *bound, s32 key);
void *fn_1_C580(void *thisP, s16 del);
void *fn_1_FC58(void *thisP, s16 del);
void fn_1_FE94(void *bc, M726BOUND *bound, s32 key);

typedef struct M726GameObj_s {
    /* 0x000 */ GAMESHELL shell;
    /* 0x030 */ u8 thread[0x368 - 0x30]; /* thread wrapper: vtable at +0x30, OSThread at +0x38 */
    /* 0x368 */ void *state;
    /* 0x36C */ void *timer;
    /* 0x370 */ void *world;
    /* 0x374 */ u8 pad374[4];
} M726GAMEOBJ;
extern u8 lbl_1_data_2D8[];
extern void *ThreadCtor(void *t, u32 stack);
extern void *Timer_ctor(void *t, s32 type);
extern void *ThreadDtor(void *t, s32 del);
extern void *fn_1_551C(M726GAMEDATA *thisP);
extern void fn_1_6914_dummy(void);

M726GAMEOBJ *fn_1_6914(M726GAMEOBJ *thisP);
M726GAMEOBJ *fn_1_6A10(M726GAMEOBJ *thisP, s16 del);
void ObjectSetup(void);

extern u8 lbl_1_data_538[];
extern u8 lbl_1_data_544[];
extern u8 lbl_1_data_55C[];
extern u8 lbl_1_data_384[];

struct M726MotModel_s;
void fn_1_7A04(struct M726MotModel_s *thisP, u32 mode, u8 flag, f32 t);
void *fn_1_7A94(void *thisP, s16 del);
void fn_1_7B3C(void *thisP);
void *fn_1_BEE8(void *thisP);

void fn_1_268A0(void *thisP, u32 mode, f32 t, f32 w, u32 attr);
void * fn_1_265C0(M727MODEL2 *m, s16 del);

extern u8 lbl_1_data_3D8[];

void *fn_1_94F0(struct M726Board_s *thisP);
void fn_1_98F0(struct M726Board_s *thisP);
void fn_1_9A28(struct M726Board_s *thisP);
s32 fn_1_9D60(void *thisP, s32 id);

extern Vec lbl_1_rodata_5F0[];

void fn_1_53C4(void *thisP);
void fn_1_6448(void *thisP);
void fn_1_64D0(void *thisP);
void fn_1_6878(M726VEC *v);

M726PLAYEROBJ *fn_1_CAD4(M726PLAYEROBJ *thisP, s32 kind, Vec *pos, s32 playerNo);
struct M726Dolly_s;
void *fn_1_73E8(struct M726Dolly_s *thisP, s32 dataNum, s32 n);
void *fn_1_C638(void *p, s32 dataNum);


void fn_1_C0CC(register void *this_);
void fn_1_C310(void *thisP);
void *fn_1_C460(void *thisP, s16 del);
void *fn_1_C8D0(void *thisP, s32 dataNum);


extern u8 lbl_1_data_68C[];

void fn_1_C7EC(void *thisP);
void *fn_1_C9CC(M726PLAYEROBJ *game, s32 idx);
void *fn_1_D4BC(M726PLAYEROBJ *thisP, s16 del);


void *fn_1_BE8(u8 *thisP, void *game, s32 dif);
void *fn_1_1E98(u8 *thisP, void *game, s32 dif, s32 idx);

void fn_1_E0D0(void *thisP);
void fn_1_E454(M726PLAYEROBJ *thisP, u32 mot, u8 loop, f32 blend);
struct M726PlMsg_s;
s32 fn_1_F09C(void *unused, struct M726PlMsg_s *msg);
void fn_1_F15C(M726PLAYEROBJ *thisP, Vec *out);
void fn_1_F1CC(M726PLAYEROBJ *thisP, Vec *out);

extern u8 lbl_1_data_67C[];

void *fn_1_F2B0(void *thisP);
f32 fn_1_F42C(M726MODELREC **h);
u8 fn_1_F478(M726MODELREC **thisP, s32 which, Vec *a, Vec *b);

extern void *lbl_1_data_A88[];

/* Character model: model record, motion table {key, motion id} and a motion speed. */
typedef struct M726Char_s {
    /* 0x00 */ M726MODELREC m;
    /* 0x04 */ M726VEC motions;
} M726CHAR;

extern M726DELEGATE lbl_1_data_A20;


M726CHAR *fn_1_26430(M726CHAR *m, s32 key);
M726CHAR *fn_1_26554(M726CHAR *m, M726CHAR *src);
s32 RandMod(s32 n);

extern Vec lbl_1_rodata_B7C;

void fn_1_1750C(M726VPAD *vp, Vec *dir, f32 power);

extern u8 lbl_1_data_11C[];
extern u8 lbl_1_data_128[];
extern u8 lbl_1_data_134[];
extern u8 lbl_1_data_140[];
extern f32 lbl_1_rodata_480[];
extern f32 lbl_1_rodata_440[];
extern f32 lbl_1_rodata_470[];
extern s32 lbl_1_rodata_3C8[5][6];
extern Vec lbl_1_rodata_510;

void fn_1_3F00(void *thisP);
void fn_1_3FD4(void *thisP);
s32 fn_1_4050(void *thisP);
void *fn_1_42C8(void *thisP, s16 del);
void *fn_1_4330(void *thisP, s16 del);

s32 fn_1_4110(void *thisP, Vec *v);

extern u8 lbl_1_data_740[];

void fn_1_E134(void *thisP);
void *fn_1_FD40(void **thisP, s16 del);
void *fn_1_11AB8(void *thisP, s16 del);

void fn_1_10150(void *thisP);

void *fn_1_1AA54(void *thisP, s16 del);

void fn_1_18584(void *thisP, u16 bit);

void *fn_1_20274(void *thisP, s16 del);
void *fn_1_20324(void *thisP, s16 del);
void fn_1_24D74(M726MODELREC *thisP, u32 attr);

typedef struct M730ModelRec_s {
    /* 0x00 */ s16 model;
} M730MODELREC;

typedef struct M730Vec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} M730VEC;

typedef struct M730Char_s {
    /* 0x00 */ s16 model;
    /* 0x04 */ s32 id;
    /* 0x08 */ M730VEC motions;
} M730CHAR;

struct M730Vec_s;

typedef struct M730Model_s {
    /* 0x0 */ s16 id;
} M730MODEL;

typedef struct M730VecV_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ u32 count;
    /* 0x8 */ void *data;
} M730VECV;

struct M730Model2_s;

typedef struct M730Model2_s {
    /* 0x00 */ M730MODEL m;
    /* 0x04 */ M730VECV motions;
    /* 0x10 */ f32 unk10;
} M730MODEL2;

void fn_1_267AC(M730CHAR *c, u32 key, u32 attr);

void fn_1_26A2C(M726MODEL2 *c, u32 key, u32 attr);

typedef struct M726Bind_s {
    /* 0x0 */ u8 (*fn)(M726MOTENT *, u32);
    /* 0x4 */ u32 arg;
} M726BIND;

extern Vec lbl_1_rodata_58[];
extern u8 lbl_1_data_A8[];
extern u8 lbl_1_data_B4[];

void fn_1_2BD8(void *thisP);

struct M726Com_s;
void fn_1_26D4(struct M726Com_s *c);

void fn_1_2410(void *thisP);
void fn_1_256C(Vec *out, M726COM *self);

#define M726_NEAREST_LOOP(thisP) \
    do { \
        u8 *game_ = lbl_1_bss_0; \
        f32 best_ = 5000.0f; \
        s32 i_; \
        for (i_ = 0; i_ < 4; i_++) { \
            u8 *pl_ = *(u8 **)fn_1_442C((M726INTVEC *)(game_ + 0x10), i_); \
            u8 *owner_ = M726F(thisP, 0x1C, u8 *); \
            if (M726F(pl_, 0x14, s32) != M726F(owner_, 0x14, s32) && M726F(pl_, 0x44, u8) != 0) { \
                Vec p_ = M726F(game_, 0x1C + i_ * 0xC, Vec); \
                Vec d_; \
                f32 dist_; \
                p_.y = 0.0f; \
                PSVECSubtract(&p_, &M726F(thisP, 0x48, Vec), &d_); \
                dist_ = PSVECMag(&d_); \
                if (dist_ <= best_) { \
                    best_ = PSVECMag(&d_); \
                    M726F(thisP, 0x84, s32) = i_; \
                } \
            } \
        } \
    } while (0)
extern u8 lbl_1_data_3C[];
extern u8 lbl_1_data_48[];

void fn_1_1BF4(M726COM *thisP);

struct M726Com_s;
void fn_1_1308(struct M726Com_s *c);

extern u8 lbl_1_data_450[];
extern u8 lbl_1_data_48C[];

void fn_1_ACB4(void *thisP);
void fn_1_ACF0(void *thisP);
struct M726Chain_s;
void fn_1_AD6C(Vec *out, struct M726Chain_s *src, s32 idx);
void *fn_1_AFF4(void *thisP, s16 del);
void fn_1_B06C(void *thisP);

extern u8 lbl_1_data_474[];

void fn_1_6B0C(void);
s32 fn_1_7138(void *unused);
void fn_1_B12C(void *thisP);
void fn_1_E2FC(void *thisP);
void fn_1_1ECBC(void *alloc, void *p, s32 cnt);

extern u8 lbl_1_data_49C[];
extern u8 lbl_1_data_630[];

void *fn_1_A4B4(void *thisP, s16 del);
void fn_1_DFE8(void *thisP);
void fn_1_E8F4(M726PLAYEROBJ *thisP, M726PLEVENT *msg);

extern u8 lbl_1_data_654[];

void fn_1_EF7C(M726PLAYEROBJ *thisP, M726PLEVENT *msg);
f32 fn_1_F558(Vec *a, Vec *p, Vec *b);

void GameShell_WinnerAdd(s32 player);

void *fn_1_10010(void *thisP, s32 spr0, s32 spr1);
struct M726Capture_s;
void fn_1_101C0(struct M726Capture_s *thisP, Mtx view);

void *fn_1_4BD0(void *thisP);
void fn_1_4DE0(void *thisP);

extern f32 lbl_1_bss_24;
extern s8 lbl_1_bss_28;
extern u8 Timer_DoneCheck(void *timer);
extern u8 lbl_1_data_290[];

struct M726GameObj_s;
u8 fn_1_6E94(struct M726GameObj_s *game);

void fn_1_D620(M726PLAYEROBJ *thisP);
void fn_1_E194(void *thisP);

extern u8 lbl_1_rodata_A44[4][4];
extern u8 lbl_1_data_63C[];
extern u8 lbl_1_data_618[];
extern u8 lbl_1_data_624[];

void fn_1_E9F4(M726PLAYEROBJ *thisP);
void fn_1_10A10(void *unused, void *p);

void fn_1_4F7C(void *thisP, Mtx mtx);
void *fn_1_6BF0(M726GAMEOBJ *game);
void fn_1_A8C8(void *thisP, Mtx mtx);

void fn_1_5440(void);
void fn_1_5448(void);
void fn_1_73D8(void);
void fn_1_73E0(void);
void fn_1_9474(void);
void fn_1_947C(void);
void fn_1_BE00(void);
void fn_1_BE08(void);
void fn_1_C9BC(void);
void fn_1_C9C4(void);

extern u8 lbl_1_rodata_620[4];
extern Vec lbl_1_rodata_624;
extern Vec lbl_1_rodata_630;
extern char lbl_1_data_27B[];

extern u8 lbl_1_data_354[];

struct M726Dolly_s;
void fn_1_89BC(struct M726Dolly_s *thisP);

extern u8 lbl_1_data_550[];
extern u8 lbl_1_data_45C[];
extern u8 lbl_1_data_468[];
extern u8 lbl_1_data_708[];
extern u8 lbl_1_data_0[];
extern u8 lbl_1_data_C[];
extern u8 lbl_1_data_18[];
extern u8 lbl_1_data_24[];
extern u8 lbl_1_data_30[];
extern GXColor lbl_1_rodata_8A8;
extern Vec lbl_1_rodata_8AC;
typedef struct M726Blk_s {
    /* 0x00 */ u8 b[0x4D];
} M726BLK;

void *fn_1_ADFC(void *thisP);
struct M726IntroCam_s;
void fn_1_C114(struct M726IntroCam_s *thisP);
void fn_1_2518C(M726MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);

#pragma dont_inline on
/* fn_1_0 0x0: hand */
u8 fn_1_0(Vec *v)
{
    u8 ret = 0;
    u8 ok = 0;

    if (0.0f == v->x && 0.0f == v->y) {
        ok = 1;
    }
    if (ok != 0 && 0.0f == v->z) {
        ret = 1;
    }
    return ret;
}

#pragma dont_inline on
/* fn_1_84 0x84: hand */
f32 fn_1_84(Vec *a, Vec *b)
{
    Vec d;

    PSVECSubtract(a, b, &d);
    return PSVECMag(&d);
}

#pragma dont_inline on
/* Yaw angle in degrees of a direction vector (atan2(x, z)). */
f32 fn_1_C0(Vec *v)
{
    return 180.0 * atan2(v->x, v->z) / 3.141592653589793;
}

#pragma dont_inline on
/* fn_1_118 0x118: hand */
f32 fn_1_118(Vec *v)
{
    Vec a;
    Vec b;
    f64 x;
    f64 z;
    f64 y;
    f64 mag;
    f32 mag0;

    z = v->z;
    x = v->x;
    a.x = x;
    a.y = 0.0f;
    a.z = z;
    mag0 = PSVECMag(&a);
    mag = mag0;
    y = v->y;
    b.x = 0.0f;
    b.y = y;
    b.z = mag;
    return atan2(b.z, b.y) * 180.0 / 3.141592653589793;
}

#pragma dont_inline on
/* fn_1_21C 0x21C: hand */
#pragma dont_inline off
void fn_1_21C(Vec *out, f32 *ang)
{
    f32 a = *ang;
    s32 k = 1;
    Vec d;

    if (a < 0.0f) {
        k *= -1;
    }
    while (fabs(a) > 180.0 || fabs(a) <= -180.0) {
        a -= 360.0f * k;
    }
    d.x = sin(3.141592653589793 * a / 180.0);
    d.y = 0.0f;
    d.z = cos(3.141592653589793 * a / 180.0);
    PSVECNormalize(&d, &d);
    *out = d;
}
#pragma dont_inline on

#pragma dont_inline on
/* fn_1_3A4 0x3A4: hand */
#pragma dont_inline off
void fn_1_3A4(Vec *out, f32 *ang)
{
    f32 a = *ang;
    s32 k = 1;
    Vec d;

    if (a < 0.0f) {
        k *= -1;
    }
    while (fabs(a) > 180.0 || fabs(a) <= -180.0) {
        a -= 360.0f * k;
    }
    d.x = 0.0f;
    d.y = cos(3.141592653589793 * a / 180.0);
    d.z = sin(3.141592653589793 * a / 180.0);
    PSVECNormalize(&d, &d);
    *out = d;
}
#pragma dont_inline on

#pragma dont_inline off
/* Turns `*cur` (degrees) toward `*tgt` by at most rate * (distance / 180, min 0.2) degrees.
 * Returns 1 once the target angle is reached. */
extern f32 lbl_1_rodata_4C;
extern f32 lbl_1_rodata_28;
extern f32 lbl_1_rodata_48;
s32 fn_1_52C(f32 *cur, f32 *tgt, f32 *rate)
{
    f32 t;
    f32 ad;
    f32 k;
    f32 step;
    s32 dir;

    *cur = fmod(*cur, 360.0);
    if (*cur > lbl_1_rodata_48) {
        *cur = *cur - lbl_1_rodata_28;
    } else if (*cur <= lbl_1_rodata_4C) {
        *cur = *cur + lbl_1_rodata_28;
    }
    t = fmod(*tgt, 360.0);
    if (t > lbl_1_rodata_48) {
        t = t - lbl_1_rodata_28;
    } else if (t <= lbl_1_rodata_4C) {
        t = t + lbl_1_rodata_28;
    }
    if (*cur == t) {
        return 1;
    }
    ad = fabs(*cur - t);
    dir = 1;
    if (*cur < t) {
        dir *= -1;
    }
    if (ad > lbl_1_rodata_48) {
        dir *= -1;
    }
    k = 0.0f;
    if (ad > lbl_1_rodata_48) {
        k = (360.0 - fabs(*cur - t)) / 180.0;
    } else {
        k = fabs(*cur - t) / 180.0;
    }
    if (k < 0.2f) {
        k = 0.2f;
    }
    step = *rate * k;
    if (ad > step) {
        *cur = *cur - step * dir;
    } else {
        *cur = t;
        return 1;
    }
    return 0;
}

#pragma dont_inline reset
#pragma auto_inline off
/* Polls the controller into its input snapshot (getInput slot). */
#pragma cplusplus on
class M726CtrlInV {
public:
    virtual ~M726CtrlInV() = 0;
    virtual void getInput(M726INPUT *in) = 0;
};
#pragma cplusplus reset

#pragma cplusplus on
extern "C" void fn_1_878(M726CTRL *self)
{
    self->in.x = 0.0f;
    self->in.y = 0.0f;
    self->in.mag = 0.0f;
    ((M726CtrlInV *)self)->getInput(&self->in);
}
#pragma cplusplus off

#pragma dont_inline off
/* fn_1_8E8 0x8E8: from near 1.00 m735DLL:fn_1_70 */
/* fn_1_8E8 @ 0x70 */
/* Per-player controller constructor: owner at +0x20, angle tracker at +0x24, pad number from GwPlayerConf. */
/* Player that owns a controller: its index at 0x14. */
struct M726CtrlOwner_s {
    /* 0x00 */ u8 pad0[0x14];
    /* 0x14 */ s32 idx;
};

u8 *fn_1_8E8(u8 *thisP, struct M726CtrlOwner_s *owner)
{
    u8 *base = thisP;
    s32 idx;

    *(void **)base = lbl_1_data_188;
    *(struct M726CtrlOwner_s **)(base + 0x1C) = owner;
    fn_1_17374((M726VPAD *)(base + 0x20), 1, 0.0f);
    *(void **)thisP = lbl_1_data_174;
    idx = owner->idx;
    *(s32 *)(thisP + 0x44) = GwPlayerConf[idx].padNo;
    return thisP;
}

#pragma dont_inline off
/* fn_1_984 0x984: hand */
void fn_1_984(void *thisP, M726PADIN *out)
{
    s32 pad = *(s32 *)((u8 *)thisP + 0x44);
    f32 x = HuPadStkXf[pad];
    f32 y = HuPadStkYf[pad];
    f64 len = sqrt(x * x + y * y);

    out->x = x;
    out->y = y;
    out->len = len;
    out->btnDown = HuPadBtnDown[pad];
    out->btn = HuPadBtn[pad];
}

#pragma dont_inline off
/* fn_1_BE8 0xBE8: from near 0.84 m737DLL:fn_1_380 */
/* COM controller constructor (size 0xB8): skill tables by difficulty, three event bindings, two state delegates. */
#define M726_BIND(bc, tbl, key)                 \
    {                                           \
        M726PTMF a = *(M726PTMF *)&(tbl);       \
        M726PTMF b = a;                         \
        M726PTMF c = b;                         \
        M726PTMF *pc;                           \
        M726BOUND bd;                           \
        M726BOUND *p1;                          \
        M726BOUND *p2;                          \
        M726BOUND *p3;                          \
        pc = &c;                                \
        bd.mfn = *pc;                           \
        p1 = &bd;                               \
        bd.obj = thisP;                          \
        p2 = &bd;                               \
        p3 = &bd;                               \
        fn_1_4934((bc), p3, (key));             \
    }

void *fn_1_BE8(u8 *thisP, void *game, s32 dif)
{
    M726BOUND bd1;
    M726PTMF c1;
    M726PTMF a1;
    M726BOUND bd2;
    M726PTMF c2;
    M726PTMF a2;
    M726BOUND bd3;
    M726PTMF c3;
    M726PTMF a3;
    M726DELEGATE cb1;
    M726DELEGATE cb2;
    M726PTMF b1;
    M726PTMF b2;
    M726PTMF b3;
    u8 *base = thisP;
    M726BOUND *p1_1;
    M726BOUND *p1_2;
    M726BOUND *p1_3;
    M726PTMF *pc1;
    M726BOUND *p2_1;
    M726BOUND *p3_1;
    M726PTMF *pc2;
    M726BOUND *p2_2;
    M726BOUND *p3_2;
    M726PTMF *pc3;
    M726BOUND *p2_3;
    M726BOUND *p3_3;

    *(void **)base = lbl_1_data_188;
    *(void **)(base + 0x1C) = game;
    fn_1_17374((M726VPAD *)(base + 0x20), 1, 0.0f);
    *(void **)thisP = lbl_1_data_160;
    M726F(thisP, 0x44, s32) = dif;
    M726F(thisP, 0x78, f32) = 0.0f;
    M726F(thisP, 0x7C, f32) = lbl_1_rodata_440[dif];
    M726F(thisP, 0x84, s32) = 0;
    M726F(thisP, 0x88, s32) = -1;
    M726F(thisP, 0x8C, s32) = -1;
    M726F(thisP, 0x90, f32) = lbl_1_rodata_470[M726F(thisP, 0x44, s32)] * fn_1_28540(0.8f, 1.2f);
    M726F(thisP, 0x94, u8) = 0;
    fn_1_1FEF0((M726BCAST *)(thisP + 0x98), 0);
    a1 = *(M726PTMF *)&lbl_1_data_0;
    b1 = a1;
    c1 = b1;
    pc1 = &c1;
    (void)pc1; // MATCH HACK
    bd1.mfn = c1;
    p1_1 = &bd1;
    (void)p1_1; // MATCH HACK
    bd1.obj = thisP;
    p2_1 = &bd1;
    (void)p2_1; // MATCH HACK
    p3_1 = &bd1;
    fn_1_4934(thisP + 0x98, p3_1, 0);
    a2 = *(M726PTMF *)&lbl_1_data_C;
    b2 = a2;
    c2 = b2;
    pc2 = &c2;
    (void)pc2; // MATCH HACK
    bd2.mfn = c2;
    p1_2 = &bd2;
    (void)p1_2; // MATCH HACK
    bd2.obj = thisP;
    p2_2 = &bd2;
    (void)p2_2; // MATCH HACK
    p3_2 = &bd2;
    fn_1_4934(thisP + 0x98, p3_2, 2);
    a3 = *(M726PTMF *)&lbl_1_data_18;
    b3 = a3;
    c3 = b3;
    pc3 = &c3;
    (void)pc3; // MATCH HACK
    bd3.mfn = c3;
    p1_3 = &bd3;
    (void)p1_3; // MATCH HACK
    bd3.obj = thisP;
    p2_3 = &bd3;
    (void)p2_3; // MATCH HACK
    p3_3 = &bd3;
    fn_1_4934(thisP + 0x98, p3_3, 4);
    M726F(thisP, 0x48, f32) = 0.0f;
    M726F(thisP, 0x4C, f32) = 0.0f;
    M726F(thisP, 0x50, f32) = 0.0f;
    M726F(thisP, 0x54, f32) = 0.0f;
    M726F(thisP, 0x58, f32) = 0.0f;
    M726F(thisP, 0x5C, f32) = 0.0f;
    M726F(thisP, 0x60, f32) = 0.0f;
    M726F(thisP, 0x64, f32) = 0.0f;
    M726F(thisP, 0x68, f32) = 0.0f;
    M726F(thisP, 0x6C, f32) = 0.0f;
    M726F(thisP, 0x70, f32) = 0.0f;
    M726F(thisP, 0x74, f32) = 0.0f;
    cb1 = *(M726DELEGATE *)lbl_1_data_24;
    M726F(thisP, 0xA0, M726DELEGATE) = cb1;
    cb2 = *(M726DELEGATE *)lbl_1_data_30;
    M726F(thisP, 0xAC, M726DELEGATE) = cb2;
    return thisP;
}
#undef M726_BIND
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_FC8 0xFC8: hand */
void *fn_1_FC8(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_160;
        fn_1_1FF84((M726BCAST *)((u8 *)thisP + 0x98), -1);
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_188;
            fn_1_17408((u8 *)thisP + 0x20, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_104C 0x104C: hand */
void fn_1_104C(register u8 *thisP, void *arg)
{
    u8 *owner = *(u8 **)(thisP + 0x1C);
    void *player = *(void **)(owner + 0x24);
    void *p2 = player;

    fn_1_1773C((M726VPAD *)(thisP + 0x20), p2);
    if (fn_1_16D20((M726DELEGATE *)(thisP + 0xA0))) {
        asm {
            mr r3, thisP
            lwz r4, arg
            addi r12, thisP, 0xa0
            bl __ptmf_scall
            nop
        }
    }
}

#pragma dont_inline on
/* fn_1_10CC 0x10CC: hand */
void fn_1_10CC(void)
{
}

#pragma dont_inline off
/* fn_1_10D0 0x10D0: hand */
void fn_1_10D0(void *thisP)
{
    Vec t;
    Vec r;
    f32 speed;

    t.x = 0.0f;
    t.y = 0.0f;
    t.z = 0.0f;
    fn_1_1234(&r, (M726COM *)thisP);
    t.x = r.x;
    t.y = r.y;
    t.z = r.z;
    if (!fn_1_0(&t)) {
        PSVECNormalize(&t, &M726F(thisP, 0x60, Vec));
        M726F(thisP, 0x78, f32) = 10.0f;
    } else if (!fn_1_0(&M726F(thisP, 0x60, Vec))) {
        PSVECNormalize(&M726F(thisP, 0x60, Vec), &M726F(thisP, 0x60, Vec));
        M726F(thisP, 0x78, f32) += -M726F(thisP, 0x78, f32) / 12.0f;
        if (M726F(thisP, 0x78, f32) <= 1.0f) {
            M726F(thisP, 0x78, f32) = 0.0f;
        }
    } else {
        return;
    }
    speed = M726F(thisP, 0x78, f32);
    PSVECScale(&M726F(thisP, 0x60, Vec), &M726F(thisP, 0x60, Vec), speed);
    fn_1_1750C((M726VPAD *)((u8 *)thisP + 0x20), &M726F(thisP, 0x60, Vec), 0.1f);
}

#pragma dont_inline off
/* fn_1_1234 0x1234: hand */
#pragma cplusplus on
extern "C" void fn_1_1234(Vec *out, M726COM *self)
{
    M726PLAYEROBJ *owner;

    self->dir.x = 0.0f;
    self->dir.y = 0.0f;
    self->dir.z = 0.0f;
    owner = self->owner;
    self->pos.x = owner->pos.x;
    self->pos.y = owner->pos.y;
    self->pos.z = owner->pos.z;
    self->pos.y = 0.0f;
    if (fn_1_16D20(&M726F(self, 0xAC, M726DELEGATE)) != 0) {
        (((M726Cls *)self)->*M726F(self, 0xAC, M726PMF0))();
    }
    *out = self->dir;
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_1304 0x1304: hand */
void fn_1_1304(void)
{
}

extern s32 lbl_1_rodata_160[][7];
extern s32 lbl_1_rodata_450[];
extern f32 lbl_1_rodata_4A0;
extern f32 lbl_1_rodata_4C0;
extern f32 lbl_1_rodata_4C4;
extern f32 lbl_1_rodata_4D0;
extern f32 lbl_1_rodata_4D8;
extern f32 lbl_1_rodata_4DC;
extern f32 lbl_1_rodata_4E0;
extern f32 lbl_1_rodata_4E4;
extern f32 lbl_1_rodata_4E8;

/* Waypoint steering for a COM player (this: AI object; 0x1C owner, 0x44 level, 0x48 pos, 0x6C
 * target, 0x84 nearest player, 0x88/0x8C last two waypoint keys, 0x90 timer, 0x94 flag). */
typedef struct M726ComChar_s {
    /* 0x00 */ u8 pad00[0x14];
    /* 0x14 */ s32 id;
    /* 0x18 */ u8 pad18[0x14];
    /* 0x2C */ Vec pos;
    /* 0x38 */ Vec rot;
    /* 0x44 */ u8 alive;
    /* 0x45 */ u8 pad45[0x2B];
    /* 0x70 */ s32 score;
} M726COMCHAR;

/* Absolute value with the shape of MSL's fabsl: the result is copied once more than plain fabs(). */
static inline long double M726Abs(f64 x)
{
    return (long double)fabs(x);
}

/* A Vec passed by reference through an untyped pointer (the copy is read back through the pointer). */
static inline void *M726AddrOf(void *p)
{
    return p;
}

static inline Vec *M726VecRef(Vec *v)
{
    return (Vec *)M726AddrOf(v);
}

/* The game object singleton (lbl_1_bss_14) and its light bits. */
static inline void *M726GameInst(void)
{
    return lbl_1_bss_14;
}

typedef struct M726GameLights_s {
    /* 0x00 */ u8 pad0[0x24];
    /* 0x24 */ s16 lightBit[2];
} M726GAMELIGHTS;

static inline M726GAMELIGHTS *M726GameGet(void)
{
    return (M726GAMELIGHTS *)M726GameInst();
}

static inline s16 M726GameLightBit(M726GAMELIGHTS *game, s32 no)
{
    return game->lightBit[no];
}

/* Model id of a model record (the getter returns int, so the s16 result is extended again). */
static inline s16 M726ModelId(M726MODELREC *rec)
{
    return (s16)(s32)rec->model;
}

static inline M726MODELREC *M726PlayerRec(void *pl)
{
    return ((M726PLAYEROBJ *)pl)->rec;
}

static inline void *M726BoardInst(void)
{
    return lbl_1_bss_0;
}

static inline M726BOARD *M726BoardGet(void)
{
    return (M726BOARD *)M726BoardInst();
}

static inline f32 M726VecMag(Vec *v)
{
    return PSVECMag(v);
}

static inline M726PLAYEROBJ **M726BoardPlayerRef(M726BOARD *board, s32 no)
{
    return (M726PLAYEROBJ **)fn_1_442C(&board->players, no);
}

static inline M726PLAYEROBJ *M726BoardPlayer(M726BOARD *board, s32 no)
{
    return *M726BoardPlayerRef(board, no);
}

static inline Vec M726BoardPos(M726BOARD *board, s32 no)
{
    return board->pos[no];
}

static inline f32 M726BoardRot(M726BOARD *board, s32 no)
{
    return board->rot[no];
}

static inline s32 M726BoardVal2(M726BOARD *board, s32 no)
{
    return board->val2[no];
}

static inline s32 M726PlayerId(M726PLAYEROBJ *pl)
{
    return pl->id;
}

static inline u8 M726PlayerActive(M726PLAYEROBJ *pl)
{
    return pl->active;
}

static inline s32 M726ComCharScore(M726COMCHAR *pl)
{
    return pl->score;
}

static inline M726COMCHAR *M726BoardComChar(M726BOARD *board, s32 no)
{
    return (M726COMCHAR *)M726BoardPlayer(board, no);
}

#pragma dont_inline off
/* fn_1_1308 0x1308: hand */
struct M726Com_s;
struct M726Com_s;
void fn_1_1308(M726COM *c)
{
    Vec nearA;
    Vec nearB;
    Vec tgt;
    Vec d1;
    Vec d2;
    Vec wv;
    Vec d3;
    Vec tmp;
    M726BOARD *game;
    s32 n1;
    s32 cnt;
    s32 k;
    s32 i;
    M726COMCHAR *pl;
    s32 r;
    s32 sc;
    s32 r2;
    s32 n2;
    s32 id;
    s32 slot;
    f32 best;
    f32 base;

    game = M726BoardGet();
    slot = c->slot;
    tmp = M726BoardPos(game, slot);
    tgt.x = tmp.x;
    tgt.y = tmp.y;
    tgt.z = tmp.z;
    nearA.x = 0.0f;
    nearA.y = 0.0f;
    nearA.z = 0.0f;
    nearB.x = 0.0f;
    nearB.y = 0.0f;
    nearB.z = 0.0f;
    n1 = fn_1_4110(&c->pos, &nearA);
    n2 = fn_1_4110(&tgt, &nearB);
    PSVECSubtract(&tgt, &c->pos, &d1);
    if (M726VecMag(&d1) <= 150.0f) {
        c->goal.x = tgt.x;
        c->goal.y = tgt.y;
        c->goal.z = tgt.z;
        return;
    }
    base = 180.0f + fn_1_C0(&d1);
    best = 180.0f;
    cnt = 0;
    i = 0;
    while (lbl_1_rodata_160[n1][i] != -1) {
        cnt++;
        i++;
    }
    if (c->moving == 1) {
        PSVECSubtract(&c->goal, &c->pos, &d2);
        if (M726VecMag(&d2) > 100.0f) {
            return;
        }
        r = fn_1_2845C() % 10;
        if (r > lbl_1_rodata_450[c->level]) {
            c->moving = 0;
            c->timer = lbl_1_rodata_470[c->level] * fn_1_28540(0.8f, 1.2f);
        } else {
            Vec *w = &lbl_1_rodata_58[lbl_1_rodata_160[n1][RandMod(cnt)]];

            c->goal.x = w->x;
            c->goal.y = w->y;
            c->goal.z = w->z;
        }
    }
    for (k = 0; lbl_1_rodata_160[n1][k] != -1; k++) {
        Vec *w = &lbl_1_rodata_58[lbl_1_rodata_160[n1][k]];
        f32 diff;
        f32 ang;

        wv.x = w->x;
        wv.y = w->y;
        wv.z = w->z;
        PSVECSubtract(&wv, &c->pos, &d3);
        ang = 180.0f + fn_1_C0(&d3);
        diff = fabs(base - ang);
        if (diff > 180.0f) {
            diff = 360.0f - diff;
        }
        if (!(best <= diff) && c->prevNode != lbl_1_rodata_160[n1][k]) {
            best = diff;
            c->goal.x = wv.x;
            c->goal.y = wv.y;
            c->goal.z = wv.z;
        }
    }
    id = M726PlayerId(c->owner);
    pl = M726BoardComChar(game, id);
    sc = M726ComCharScore(pl);
    if ((f32)sc > 72.0f) {
        r2 = fn_1_2845C() % cnt;
        (void)lbl_1_rodata_160[n1][r2];
    }
    if (c->node != n1) {
        c->prevNode = c->node;
        c->node = n1;
    }
    if (c->moving != 1) {
        if (!(c->timer-- >= 0.0f)) {
            Vec *w;

            c->moving = 1;
            w = &lbl_1_rodata_58[lbl_1_rodata_160[n1][RandMod(cnt)]];
            c->goal.x = w->x;
            c->goal.y = w->y;
            c->goal.z = w->z;
        }
    }
}

#pragma auto_inline reset
#pragma dont_inline off
/* fn_1_18BC 0x18BC: hand */
/* Stands for a C++ reference that is passed through and often dropped (operator= results, by-value functor copies). */
void fn_1_18BC(M726COM *thisP)
{
    M726BOARD *game;
    f32 best;
    s32 i;

    game = M726BoardGet();
    best = 5000.0f;
    for (i = 0; i < 4; i++) {
        M726PLAYEROBJ *pl = M726BoardPlayer(game, i);

        if (M726PlayerId(pl) != M726PlayerId(thisP->owner) && M726PlayerActive(pl)) {
            Vec p;
            Vec d;
            Vec src;

            src = M726BoardPos(game, i);
            p.x = src.x;
            p.y = src.y;
            p.z = src.z;
            p.y = 0.0f;
            PSVECSubtract(&p, &thisP->pos, &d);
            if (!(M726VecMag(&d) > best)) {
                best = M726VecMag(&d);
                thisP->slot = i;
            }
        }
    }
}

#pragma dont_inline off
/* fn_1_1A10 0x1A10: hand */
void fn_1_1A10(M726COM *thisP)
{
    Vec d;
    M726BOARD *game = M726BoardGet(); /* unused in the original too: its dead store is in the target */

    fn_1_18BC(thisP);
    fn_1_1308(thisP);
    PSVECSubtract(&M726F(thisP, 0x6C, Vec), &M726F(thisP, 0x48, Vec), &d);
    if (fn_1_0(&d) == 0) {
        PSVECNormalize(&d, &M726F(thisP, 0x54, Vec));
    }
}

#pragma dont_inline on
/* fn_1_1BF0 0x1BF0: hand */
void fn_1_1BF0(void)
{
}

#pragma dont_inline off
/* fn_1_1BF4 0x1BF4: hand */
void fn_1_1BF4(M726COM *thisP)
{
    M726PLAYEROBJ *owner = thisP->owner;
    M726DELEGATE cb1;
    M726DELEGATE cb2;

    thisP->pos.x = owner->pos.x;
    thisP->pos.y = owner->pos.y;
    thisP->pos.z = owner->pos.z;
    fn_1_18BC(thisP);
    fn_1_1308(thisP);
    cb1 = *(M726DELEGATE *)lbl_1_data_3C;
    M726F(thisP, 0xA0, M726DELEGATE) = cb1;
    cb2 = *(M726DELEGATE *)lbl_1_data_48;
    M726F(thisP, 0xAC, M726DELEGATE) = cb2;
}
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_1E1C 0x1E1C: hand */
void fn_1_1E1C(void *thisP)
{
    M726DELEGATE a = *(M726DELEGATE *)lbl_1_data_54;
    M726DELEGATE b;

    M726F(thisP, 0xA0, M726DELEGATE) = a;
    b = *(M726DELEGATE *)lbl_1_data_60;
    M726F(thisP, 0xAC, M726DELEGATE) = b;
}

extern u8 lbl_1_data_6C[];
extern u8 lbl_1_data_78[];
extern u8 lbl_1_data_84[];
extern u8 lbl_1_data_90[];
extern u8 lbl_1_data_9C[];
extern f32 lbl_1_rodata_490[];

/* Same bind block as M726_BIND (fn_1_BE8) but registers with fn_1_4A3C. */
#define M726_BIND_ADD(bc, tbl, key)                 {                                                   M726PTMF a = *(M726PTMF *)&(tbl);               M726PTMF b = a;                                 M726PTMF c = b;                                 M726PTMF *pc;                                   M726BOUND bd;                                   M726BOUND *p1;                                  M726BOUND *p2;                                  M726BOUND *p3;                                  pc = &c;                                        bd.mfn = *pc;                                   p1 = &bd;                                       bd.obj = thisP;                                  p2 = &bd;                                       p3 = &bd;                                       fn_1_4A3C((bc), p3, (key));                 }

/* COM steering object constructor (dtor fn_1_2308): steering state 0x44..0xC4, bindings at 0xC8,
 * delegates at 0xD0 and 0xDC. */
/* fn_1_1E98 0x1E98: hand */
void *fn_1_1E98(u8 *thisP, void *game, s32 dif, s32 idx)
{
    M726BOUND bd1;
    M726PTMF c1;
    M726PTMF a1;
    M726BOUND bd2;
    M726PTMF c2;
    M726PTMF a2;
    M726BOUND bd3;
    M726PTMF c3;
    M726PTMF a3;
    M726DELEGATE cb1;
    M726DELEGATE cb2;
    M726PTMF b1;
    M726PTMF b2;
    M726PTMF b3;
    u8 *base = thisP;
    M726BOUND *p1_1;
    M726BOUND *p1_2;
    M726BOUND *p1_3;
    M726PTMF *pc1;
    M726BOUND *p2_1;
    M726BOUND *p3_1;
    M726PTMF *pc2;
    M726BOUND *p2_2;
    M726BOUND *p3_2;
    M726PTMF *pc3;
    M726BOUND *p2_3;
    M726BOUND *p3_3;

    *(void **)base = lbl_1_data_188;
    *(void **)(base + 0x1C) = game;
    fn_1_17374((M726VPAD *)(base + 0x20), 1, lbl_1_rodata_4A0);
    *(void **)thisP = lbl_1_data_14C;
    M726F(thisP, 0x44, s32) = dif;
    M726F(thisP, 0x9C, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0xA0, f32) = lbl_1_rodata_490[dif];
    M726F(thisP, 0xA4, s32) = -1;
    M726F(thisP, 0xA8, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0xAC, u8) = 0;
    M726F(thisP, 0xB0, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0xB4, u8) = 0;
    M726F(thisP, 0xB8, s32) = idx;
    M726F(thisP, 0xBC, u8) = 1;
    M726F(thisP, 0xC0, s32) = 0;
    M726F(thisP, 0xC4, s32) = 0;
    fn_1_1FEF0((M726BCAST *)(thisP + 0xC8), 0);
    a1 = *(M726PTMF *)&lbl_1_data_6C;
    b1 = a1;
    c1 = b1;
    pc1 = &c1;
    (void)pc1; // MATCH HACK
    bd1.mfn = c1;
    p1_1 = &bd1;
    (void)p1_1; // MATCH HACK
    bd1.obj = thisP;
    p2_1 = &bd1;
    (void)p2_1; // MATCH HACK
    p3_1 = &bd1;
    fn_1_4A3C(thisP + 0xC8, p3_1, 0);
    a2 = *(M726PTMF *)&lbl_1_data_78;
    b2 = a2;
    c2 = b2;
    pc2 = &c2;
    (void)pc2; // MATCH HACK
    bd2.mfn = c2;
    p1_2 = &bd2;
    (void)p1_2; // MATCH HACK
    bd2.obj = thisP;
    p2_2 = &bd2;
    (void)p2_2; // MATCH HACK
    p3_2 = &bd2;
    fn_1_4A3C(thisP + 0xC8, p3_2, 2);
    a3 = *(M726PTMF *)&lbl_1_data_84;
    b3 = a3;
    c3 = b3;
    pc3 = &c3;
    (void)pc3; // MATCH HACK
    bd3.mfn = c3;
    p1_3 = &bd3;
    (void)p1_3; // MATCH HACK
    bd3.obj = thisP;
    p2_3 = &bd3;
    (void)p2_3; // MATCH HACK
    p3_3 = &bd3;
    fn_1_4A3C(thisP + 0xC8, p3_3, 4);
    M726F(thisP, 0x48, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x4C, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x50, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x54, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x58, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x5C, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x60, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x64, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x68, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x6C, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x70, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x74, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x78, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x7C, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x80, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x84, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x88, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x8C, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x90, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x94, f32) = lbl_1_rodata_4A0;
    M726F(thisP, 0x98, f32) = lbl_1_rodata_4A0;
    cb1 = *(M726DELEGATE *)lbl_1_data_90;
    M726F(thisP, 0xD0, M726DELEGATE) = cb1;
    cb2 = *(M726DELEGATE *)lbl_1_data_9C;
    M726F(thisP, 0xDC, M726DELEGATE) = cb2;
    return thisP;
}
#undef M726_BIND_ADD

#pragma dont_inline off
/* fn_1_2308 0x2308: hand */
void *fn_1_2308(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_14C;
        fn_1_1FF84((M726BCAST *)((u8 *)thisP + 0xC8), -1);
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_188;
            fn_1_17408((u8 *)thisP + 0x20, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_238C 0x238C: hand */
void fn_1_238C(register u8 *thisP, void *arg)
{
    u8 *owner;
    void *player;
    void *p2;

    if (fn_1_16D20((M726DELEGATE *)(thisP + 0xD0))) {
        asm {
            mr r3, thisP
            lwz r4, arg
            addi r12, thisP, 0xd0
            bl __ptmf_scall
            nop
        }
    }
    owner = *(u8 **)(thisP + 0x1C);
    player = *(void **)(owner + 0x24);
    p2 = player;
    fn_1_1773C((M726VPAD *)(thisP + 0x20), p2);
}

#pragma dont_inline on
/* fn_1_240C 0x240C: hand */
void fn_1_240C(void)
{
}

#pragma dont_inline off
/* fn_1_2410 0x2410: hand */
void fn_1_2410(void *thisP)
{
    Vec t;
    Vec r;
    f32 speed;

    t.x = 0.0f;
    t.y = 0.0f;
    t.z = 0.0f;
    fn_1_256C(&r, (M726COM *)thisP);
    t.x = r.x;
    t.y = r.y;
    t.z = r.z;
    if (fn_1_0(&t) == 0) {
        PSVECNormalize(&t, &M726F(thisP, 0x60, Vec));
        M726F(thisP, 0x9C, f32) = 10.0f;
    } else if (fn_1_0(&M726F(thisP, 0x60, Vec)) == 0) {
        PSVECNormalize(&M726F(thisP, 0x60, Vec), &M726F(thisP, 0x60, Vec));
        M726F(thisP, 0x9C, f32) += -M726F(thisP, 0x9C, f32) / 12.0f;
        if (M726F(thisP, 0x9C, f32) <= 1.0f) {
            M726F(thisP, 0x9C, f32) = 0.0f;
        }
    }
    speed = M726F(thisP, 0x9C, f32);
    PSVECScale(&M726F(thisP, 0x60, Vec), &M726F(thisP, 0x60, Vec), speed);
    fn_1_1750C((M726VPAD *)((u8 *)thisP + 0x20), &M726F(thisP, 0x60, Vec), 0.1f);
}

#pragma dont_inline off
/* fn_1_256C 0x256C: hand */
#pragma cplusplus on
extern "C" void fn_1_256C(Vec *out, M726COM *self)
{
    Vec src;
    M726PLAYEROBJ *owner;
    M726BOARD *game;
    s32 idx;
    M726BOARD *g0;
    M726BOARD *g1;

    g0 = (M726BOARD *)lbl_1_bss_0;
    g1 = g0;
    game = g1;
    owner = self->owner;
    self->pos.x = owner->pos.x;
    self->pos.y = owner->pos.y;
    self->pos.z = owner->pos.z;
    idx = self->rivalIdx;
    src = game->pos[idx];
    self->goal.x = src.x;
    self->goal.y = src.y;
    self->goal.z = src.z;
    self->pos.y = 0.0f;
    self->goal.y = 0.0f;
    PSVECSubtract(&self->pos, &self->goal, &self->toGoal);
    self->dir.x = 0.0f;
    self->dir.y = 0.0f;
    self->dir.z = 0.0f;
    if (fn_1_16D20(&self->delegateDC) != 0) {
        (((M726Cls *)self)->*(*(M726PMF0 *)&self->delegateDC))();
    }
    *out = self->dir;
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_26A8 0x26A8: hand */
void fn_1_26A8(void)
{
}

#pragma dont_inline off
/* fn_1_26AC 0x26AC: from near 1.00 m784DLL:fn_1_C078 */
void fn_1_26AC(s32 id)
{
    RandMod(id);
}

/* fn_1_26D4 0x26D4: hand */
#define M726COM_DEST(c) (*(Vec *)&(c)->slot)
void fn_1_26D4(M726COM *c)
{
    M726INTVEC vec;
    Vec q;
    Vec d;
    Vec p;
    s32 i;
    s32 volatile z2;
    M726INTVEC *volatile vp;
    s32 volatile rn;
    s32 volatile swp;
    s32 volatile delp;
    M726BOARD *volatile t1;
    M726BOARD *volatile t2;
    s32 *volatile cur;
    s32 *volatile last0;
    s32 *volatile last1;
    s32 *volatile first0;
    s32 *volatile first1;
    s32 volatile ra;
    s32 volatile rb;
    s32 *volatile cur2;
    s32 *volatile ent;
    s32 **volatile pe;
    M726PLAYEROBJ *volatile pl1;
    s32 volatile idv1;
    s32 volatile idv2;
    s32 volatile plid;
    Vec *volatile pp;
    s32 *first;
    Vec *w;
    M726INTVEC *v0;
    s32 j;
    s32 k;
    M726PLAYEROBJ *pl;
    s32 n;
    s32 *last;
    s32 *other;
    M726BOARD *game;
    s32 zone;
    u8 found;
    M726PLAYEROBJ *ow;
    M726PLAYEROBJ *ow2;
    f32 dist;

    t1 = lbl_1_bss_0;
    t2 = t1;
    game = t2;
    vp = &vec;
    v0 = vp;
    v0->unk0 = 0;
    v0->count = 0;
    v0->data = 0;
    for (i = 0; i < 22; i++) {
        cur = vec.data + vec.count;
        fn_1_44A4(&vec, (s32 *)cur, 1, &i);
    }
    last0 = vec.data + vec.count;
    last1 = last0;
    last = last1;
    first0 = vec.data;
    first1 = first0;
    first = first1;
    n = last - first;
    if (n > 1) {
        last--;
        for (; first < last; first++, n--) {
            rn = n;
            ra = RandMod(rn);
            rb = ra;
            other = first + rb;
            swp = *first;
            *first = *other;
            *other = swp;
        }
    }
    for (j = 0; j < 22; j++) {
        cur2 = vec.data + j;
        ent = cur2;
        w = &lbl_1_rodata_58[*ent];
        M726COM_DEST(c).x = w->x;
        M726COM_DEST(c).y = w->y;
        M726COM_DEST(c).z = w->z;
        zone = fn_1_4050(&M726COM_DEST(c));
        found = 0;
        if (c->mode == 1) {
            if (c->pos.x < 0.0f) {
                M726COM_DEST(c).x = lbl_1_rodata_58[4].x;
                M726COM_DEST(c).y = lbl_1_rodata_58[4].y;
                M726COM_DEST(c).z = lbl_1_rodata_58[4].z;
                break;
            }
            if (c->pos.x > 0.0f) {
                M726COM_DEST(c).x = lbl_1_rodata_58[5].x;
                M726COM_DEST(c).y = lbl_1_rodata_58[5].y;
                M726COM_DEST(c).z = lbl_1_rodata_58[5].z;
                break;
            }
            if (zone == 1 || zone == 2) {
                break;
            }
        } else {
            for (k = 0; k < 4; k++) {
                pe = (s32 **)fn_1_442C(&game->players, k);
                pl1 = (M726PLAYEROBJ *)*pe;
                pl = pl1;
                ow = c->owner;
                idv1 = ow->id;
                idv2 = idv1;
                plid = pl->id;
                if (plid != idv2 && pl->active != 0) {
                    p = game->pos[k];
                    pp = &p;
                    q = *pp;
                    z2 = fn_1_4050(&q);
                    if (z2 == zone) {
                        found = 1;
                        break;
                    }
                }
            }
            if (found != 1) {
                PSVECSubtract(&M726COM_DEST(c), &c->goal, &d);
                dist = PSVECMag(&d);
                if (!(dist < c->minDist)) {
                    break;
                }
            }
        }
    }
    if (j == 22) {
        M726COM_DEST(c).x = c->pos.x;
        M726COM_DEST(c).y = c->pos.y;
        M726COM_DEST(c).z = c->pos.z;
    }
    ow2 = c->owner;
    ow2->field48 = 0;
    c->flagAC = 0;
    if (vec.data != 0) {
        delp = (s32)vec.data;
        OpDelete((void *)delp);
    }
}

#pragma dont_inline reset
/* fn_1_2AB8 0x2AB8: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_2AB8(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_2B4C 0x2B4C: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_2B4C(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline off
/* fn_1_2BD8 0x2BD8: hand */
void fn_1_2BD8(void *thisP)
{
    f32 mag = PSVECMag(&M726F(thisP, 0x78, Vec));
    M726DELEGATE cb1;
    M726DELEGATE cb2;

    if (mag < M726F(thisP, 0xA0, f32)) {
        cb1 = *(M726DELEGATE *)lbl_1_data_A8;
        M726F(thisP, 0xDC, M726DELEGATE) = cb1;
    } else {
        if (!(M726F(thisP, 0xA8, f32)-- > 0.0f)) {
            fn_1_26D4(thisP);
            cb2 = *(M726DELEGATE *)lbl_1_data_B4;
            M726F(thisP, 0xDC, M726DELEGATE) = cb2;
        }
    }
}

extern u8 lbl_1_data_C0[];
extern u8 lbl_1_data_CC[];
extern f32 lbl_1_rodata_4FC;
extern f32 lbl_1_rodata_500;
extern f32 lbl_1_rodata_504;

/* fn_1_2CD0 0x2CD0: hand */
static inline s32 M726PlayerField48(M726PLAYEROBJ *pl)
{
    return pl->field48;
}

void fn_1_2CD0(void *thisP)
{
    Vec za;
    Vec d;
    Vec zb;
    Vec q;
    Vec d2;
    Vec d3;
    Vec tv;
    Vec tv2;
    s32 zone;
    s32 zone2;
    s32 j;
    s32 v;
    f32 len;
    f32 best;
    f32 l;
    f32 diff;
    f32 m;
    Vec *p;

    za.x = lbl_1_rodata_4A0;
    za.y = lbl_1_rodata_4A0;
    za.z = lbl_1_rodata_4A0;
    zb.x = lbl_1_rodata_4A0;
    zb.y = lbl_1_rodata_4A0;
    zb.z = lbl_1_rodata_4A0;
    zone = fn_1_4110((u8 *)thisP + 0x48, &za);
    zone2 = fn_1_4110((u8 *)thisP + 0x6C, &zb);
    m = PSVECMag((Vec *)((u8 *)thisP + 0x78));
    if (m < M726F(thisP, 0xA0, f32) && (M726F(thisP, 0xBC, u8) == 0 || zone2 == 0xF || zone2 == 0x12)) {
        M726F(thisP, 0xBC, u8) = 0;
        tv = (*(Vec *)lbl_1_data_C0);
        M726F(thisP, 0xDC, Vec) = tv;
        return;
    }
    if ((f32)M726PlayerField48(M726F(thisP, 0x1C, M726PLAYEROBJ *)) >= lbl_1_rodata_4FC) {
        fn_1_26D4(thisP);
        M726F(thisP, 0xAC, u8) = 0;
        return;
    }
    PSVECSubtract((Vec *)((u8 *)thisP + 0x84), (Vec *)((u8 *)thisP + 0x48), &d);
    len = lbl_1_rodata_4DC + fn_1_C0(&d);
    best = lbl_1_rodata_4DC;
    if (M726F(thisP, 0xAC, u8) == 0) {
        for (j = 0; lbl_1_rodata_160[zone][j] != -1; j++) {
            p = &lbl_1_rodata_58[lbl_1_rodata_160[zone][j]];
            q.x = p->x;
            q.y = p->y;
            q.z = p->z;
            PSVECSubtract(&q, (Vec *)((u8 *)thisP + 0x48), &d2);
            l = lbl_1_rodata_4DC + fn_1_C0(&d2);
            diff = fabs(len - l);
            if (diff > lbl_1_rodata_4DC) {
                diff = lbl_1_rodata_4E4 - diff;
            }
            if (!(best <= diff)) {
                best = diff;
                M726F(thisP, 0x90, f32) = q.x;
                M726F(thisP, 0x94, f32) = q.y;
                M726F(thisP, 0x98, f32) = q.z;
                M726F(thisP, 0xAC, u8) = 1;
            }
        }
    }
    PSVECSubtract((Vec *)((u8 *)thisP + 0x90), (Vec *)((u8 *)thisP + 0x48), &d3);
    if (M726VecMag(&d3) < lbl_1_rodata_4E0) {
        M726F(thisP, 0xAC, u8) = 0;
    }
    if (fn_1_0(&d3) == 0) {
        PSVECNormalize(&d3, (Vec *)((u8 *)thisP + 0x54));
    }
    if (!(M726VecMag(&d) > lbl_1_rodata_4E0)) {
        M726F(thisP, 0xAC, u8) = 0;
        M726F(thisP, 0xA8, f32) = fn_1_28540(lbl_1_rodata_500, lbl_1_rodata_504);
        tv2 = (*(Vec *)lbl_1_data_CC);
        M726F(thisP, 0xDC, Vec) = tv2;
        if (M726F(thisP, 0xBC, u8) != 0) {
            M726F(thisP, 0xBC, u8) = 0;
        }
    }
}

s32 fn_1_3554(void *thisP, s32 id, s32 kind);
s32 fn_1_38B0(void *thisP, s32 id, s32 kind);

/* COM waypoint step: 0x0B4 mode (1 = heading to the picked waypoint, 0 = waiting), 0x0B0 wait
 * timer, 0x0C0 frames left when far from the target, 0x0C4 last key. */
/* fn_1_30FC 0x30FC: hand */
void fn_1_30FC(void *thisP)
{
    Vec o1;
    Vec o2;
    Vec d;
    Vec np;
    Vec dd;
    s32 cur;
    s32 i;
    Vec *pn;
    Vec *pn2;
    s32 dst;
    s32 n;
    s32 found;
    f32 best;
    f32 ang;
    f32 a2;
    f32 da;

    o1.x = lbl_1_rodata_4A0;
    o1.y = lbl_1_rodata_4A0;
    o1.z = lbl_1_rodata_4A0;
    o2.x = lbl_1_rodata_4A0;
    o2.y = lbl_1_rodata_4A0;
    o2.z = lbl_1_rodata_4A0;
    if (M726F(thisP, 0xB4, u8) == 1) {
        PSVECSubtract(&M726F(thisP, 0x90, Vec), &M726F(thisP, 0x48, Vec), &d);
        if (M726VecMag(&d) > lbl_1_rodata_4E0) {
            if ((f32)--M726F(thisP, 0xC0, s32) > lbl_1_rodata_4A0) {
                return;
            }
        }
        M726F(thisP, 0xB4, u8) = 0;
        M726F(thisP, 0xB0, f32) = lbl_1_rodata_480[M726F(thisP, 0x44, s32)] * fn_1_28540(lbl_1_rodata_4C0, lbl_1_rodata_4C4);
    }
    cur = fn_1_4110((u8 *)thisP + 0x48, &o1);
    dst = fn_1_4110((u8 *)thisP + 0x6C, &o2);
    ang = lbl_1_rodata_4DC + fn_1_C0(&M726F(thisP, 0x78, Vec));
    best = lbl_1_rodata_4DC;
    n = 0;
    for (i = 0; lbl_1_rodata_160[cur][i] != -1; i++) {
        n++;
        pn = &lbl_1_rodata_58[lbl_1_rodata_160[cur][i]];
        np.x = pn->x;
        np.y = pn->y;
        np.z = pn->z;
        PSVECSubtract(&np, &M726F(thisP, 0x48, Vec), &dd);
        a2 = lbl_1_rodata_4DC + fn_1_C0(&dd);
        da = fabs(ang - a2);
        if (da > lbl_1_rodata_4DC) {
            da = lbl_1_rodata_4E4 - da;
        }
        if (dst != lbl_1_rodata_160[cur][i]) {
            if (M726F(thisP, 0x44, s32) == 2 || M726F(thisP, 0x44, s32) == 3) {
                found = fn_1_3554(thisP, cur, dst);
                if ((u8)found == 0) {
                    found = fn_1_38B0(thisP, cur, dst);
                }
                if ((u8)found != 0) {
                    break;
                }
            } else if (cur == 6 || cur == 11 || cur == 16 || cur == 21) {
                if (M726F(thisP, 0xC4, s32) == lbl_1_rodata_160[cur][i]) {
                    continue;
                }
            }
            if (!(best <= da)) {
                best = da;
                M726F(thisP, 0x90, f32) = np.x;
                M726F(thisP, 0x94, f32) = np.y;
                M726F(thisP, 0x98, f32) = np.z;
            }
        }
    }
    M726F(thisP, 0xC4, s32) = cur;
    if (M726F(thisP, 0xB4, u8) != 1) {
        if (!(M726F(thisP, 0xB0, f32)-- >= lbl_1_rodata_4A0)) {
            M726F(thisP, 0xB4, u8) = 1;
            pn2 = &lbl_1_rodata_58[lbl_1_rodata_160[cur][RandMod(n - 1)]];
            M726F(thisP, 0x90, f32) = pn2->x;
            M726F(thisP, 0x94, f32) = pn2->y;
            M726F(thisP, 0x98, f32) = pn2->z;
            M726F(thisP, 0xC0, s32) = 60;
        }
    }
}

/* fn_1_3554 0x3554: hand. Picks a waypoint target (this+0x90) by kind and id; returns 1 if one
 * matched. */
s32 fn_1_3554(void *thisP, s32 id, s32 kind)
{
    s32 ok = 0;

    switch (kind) {
    case 9:
        if (id == 8 || id == 7) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[6].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[6].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[6].z;
            ok = 1;
        }
        break;
    case 8:
        if (id == 6) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[7].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[7].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[7].z;
            ok = 1;
        }
        break;
    case 7:
        if (id == 6) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[8].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[8].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[8].z;
            ok = 1;
        }
        break;
    case 12:
        if (id == 10 || id == 13) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[11].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[11].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[11].z;
            ok = 1;
        }
        break;
    case 10:
        if (id == 11) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[13].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[13].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[13].z;
            ok = 1;
        }
        break;
    case 13:
        if (id == 11) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[10].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[10].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[10].z;
            ok = 1;
        }
        break;
    case 15:
        if (id == 14 || id == 17) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[16].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[16].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[16].z;
            ok = 1;
        }
        break;
    case 14:
        if (id == 16) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[17].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[17].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[17].z;
            ok = 1;
        }
        break;
    case 17:
        if (id == 16) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[14].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[14].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[14].z;
            ok = 1;
        }
        break;
    case 18:
        if (id == 19 || id == 20) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[21].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[21].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[21].z;
            ok = 1;
        }
        break;
    case 19:
        if (id == 21) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[20].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[20].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[20].z;
            ok = 1;
        }
        break;
    case 20:
        if (id == 21) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[19].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[19].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[19].z;
            ok = 1;
        }
        break;
    default:
        break;
    }
    return ok;
}

/* fn_1_38B0 0x38B0: hand. Same shape as fn_1_3554: id picks a group, kind picks the waypoint Vec
 * into this+0x90; returns 1 on match. */
s32 fn_1_38B0(void *thisP, s32 id, s32 kind)
{
    s32 ok = 0;

    if (id == 9) {
        if (kind == 1 || kind == 0 || kind == 7) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[4].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[4].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[4].z;
            ok = 1;
        }
        else if (kind == 4 || kind == 8) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[0].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[0].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[0].z;
            ok = 1;
        }
    }
    else if (id == 12) {
        if (kind == 1 || kind == 0 || kind == 10) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[5].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[5].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[5].z;
            ok = 1;
        }
        else if (kind == 5 || kind == 13) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[0].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[0].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[0].z;
            ok = 1;
        }
    }
    else if (id == 15) {
        if (kind == 1 || kind == 2 || kind == 17) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[4].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[4].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[4].z;
            ok = 1;
        }
        else if (kind == 4 || kind == 14) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[2].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[2].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[2].z;
            ok = 1;
        }
    }
    else if (id == 18) {
        if (kind == 1 || kind == 2 || kind == 20) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[5].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[5].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[5].z;
            ok = 1;
        }
        else if (kind == 5 || kind == 19) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[2].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[2].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[2].z;
            ok = 1;
        }
    }
    else if (id == 4) {
        if (kind == 9 || kind == 8) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[15].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[15].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[15].z;
            ok = 1;
        }
        else if (kind == 14 || kind == 15) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[9].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[9].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[9].z;
            ok = 1;
        }
    }
    else if (id == 5) {
        if (kind == 13 || kind == 12) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[18].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[18].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[18].z;
            ok = 1;
        }
        else if (kind == 18 || kind == 19) {
            M726F(thisP, 0x90, f32) = lbl_1_rodata_58[12].x;
            M726F(thisP, 0x94, f32) = lbl_1_rodata_58[12].y;
            M726F(thisP, 0x98, f32) = lbl_1_rodata_58[12].z;
            ok = 1;
        }
    }
    return ok;
}

extern u8 lbl_1_data_110[];
extern f32 lbl_1_rodata_508;
extern f32 lbl_1_rodata_50C;
extern f32 lbl_1_rodata_4E8;
extern f32 lbl_1_rodata_500;

/* COM steering update: 0x0A0 arrival radius, 0x0A4 player index, 0x0A8 f32 timer, 0x0B0 wait
 * timer, 0x0DC delegate. Far from the target it steers (fn_1_30FC, heading from the velocity);
 * when the velocity is below the radius it resets the delegate and timers. */
/* fn_1_3C78 0x3C78: hand */
#define M726COM_BASE \
    /* 0x00 */ void *vtbl; \
    /* 0x04 */ u8 pad04[0x18]; \
    /* 0x1C */ M726COMCHAR *owner; \
    /* 0x20 */ M726VPAD vpad; \
    /* 0x44 */ s32 level; /* difficulty 0-3 */ \
    /* 0x48 */ Vec pos; \
    /* 0x54 */ Vec dir; \
    /* 0x60 */ Vec vel; \
    /* 0x6C */ Vec target;
typedef struct M726ComB_s {
    M726COM_BASE
    /* 0x78 */ Vec move;
    /* 0x84 */ Vec dest;
    /* 0x90 */ Vec wp; /* current waypoint */
    /* 0x9C */ f32 unk9C;
    /* 0xA0 */ f32 radius;
    /* 0xA4 */ s32 victim; /* player index whose score is watched */
    /* 0xA8 */ f32 timer;
    /* 0xAC */ u8 hasWp;
    /* 0xAD */ u8 padAD[3];
    /* 0xB0 */ f32 wait;
    /* 0xB4 */ u8 walking;
    /* 0xB5 */ u8 padB5[3];
    /* 0xB8 */ s32 unkB8;
    /* 0xBC */ u8 flag;
    /* 0xBD */ u8 padBD[3];
    /* 0xC0 */ s32 counter;
    /* 0xC4 */ s32 prevNode;
    /* 0xC8 */ M726BCAST bc;
    /* 0xD0 */ M726DELEGATE prevState;
    /* 0xDC */ M726DELEGATE state;
} M726COMB;
void fn_1_3C78(M726COMB *thisP)
{
    Vec d;
    f32 moveLen = PSVECMag(&thisP->move);

    if (moveLen >= thisP->radius) {
        M726_SET_CB(thisP->state, *(M726DELEGATE *)lbl_1_data_110);
        thisP->wait = lbl_1_rodata_480[thisP->level] * fn_1_28540(0.8f, 1.2f);
        thisP->timer = fn_1_28540(30.0f, 90.0f);
    } else {
        M726BOARD *game;
        M726COMCHAR *pl;
        s32 score;

        fn_1_30FC(thisP);
        PSVECSubtract(&thisP->wp, &thisP->pos, &d);
        if (fn_1_0(&d) == 0) {
            PSVECNormalize(&d, &thisP->dir);
        }
        game = M726BoardGet();
        pl = (M726COMCHAR *)M726BoardPlayer(game, thisP->victim);
        score = M726ComCharScore(pl);
        if ((f32)score > 72.0f) {
            thisP->dir.x = 0.0f;
            thisP->dir.y = 0.0f;
            thisP->dir.z = 0.0f;
        } else if ((f32)score > 60.0f) {
            PSVECNormalize(&thisP->move, &thisP->dir);
        }
    }
}

#pragma dont_inline reset
/* fn_1_3E90 0x3E90: from near 0.91 m741DLL:GameShell_WinnerAdd */
void fn_1_3E90(void *thisP)
{
    M726BOARD *a = lbl_1_bss_0;
    M726BOARD *b = a;
    M726BOARD *board = b;
    s32 i;

    for (i = 0; i < 4; i++) {
        s32 id = board->id[i];
        if (id == 0) {
            M726F(thisP, 0xA4, s32) = i;
            break;
        }
    }
}

#pragma dont_inline off
/* fn_1_3F00 0x3F00: hand */
void fn_1_3F00(void *thisP)
{
    M726DELEGATE a = *(M726DELEGATE *)lbl_1_data_11C;
    M726DELEGATE b;

    M726F(thisP, 0xD0, M726DELEGATE) = a;
    b = *(M726DELEGATE *)lbl_1_data_128;
    M726F(thisP, 0xDC, M726DELEGATE) = b;
    M726F(thisP, 0xB0, f32) = lbl_1_rodata_480[M726F(thisP, 0x44, s32)] * fn_1_28540(0.8f, 1.2f);
}

#pragma dont_inline off
/* fn_1_3FD4 0x3FD4: hand */
void fn_1_3FD4(void *thisP)
{
    M726DELEGATE a = *(M726DELEGATE *)lbl_1_data_134;
    M726DELEGATE b;

    M726F(thisP, 0xD0, M726DELEGATE) = a;
    b = *(M726DELEGATE *)lbl_1_data_140;
    M726F(thisP, 0xDC, M726DELEGATE) = b;
}

#pragma dont_inline off
/* fn_1_4050 0x4050: hand */
s32 fn_1_4050(void *thisP)
{
    Vec v = lbl_1_rodata_510;
    s32 best = 0;
    s32 key = fn_1_4110(thisP, &v);
    s32 n = 5;
    s32 i;
    s32 j;

    for (i = 0; i < n; i++) {
        for (j = 0; j < 6; j++) {
            if (key == lbl_1_rodata_3C8[i][j]) {
                best = i;
                break;
            }
        }
    }
    return best;
}

#pragma dont_inline off
/* fn_1_4110 0x4110: hand */
s32 fn_1_4110(void *pos, Vec *out)
{
    Vec d2;
    Vec d;
    f32 m1;
    f32 m2;
    s32 idx;
    s32 i;

    out->x = 5000.0f;
    out->y = 0.0f;
    out->z = 5000.0f;
    PSVECSubtract(pos, out, &d);
    for (i = 0; i < 22; i++) {
        PSVECSubtract(pos, &lbl_1_rodata_58[i], &d2);
        m1 = PSVECMag(&d);
        m2 = PSVECMag(&d2);
        if (!(m2 > m1)) {
            out->x = lbl_1_rodata_58[i].x;
            out->y = lbl_1_rodata_58[i].y;
            out->z = lbl_1_rodata_58[i].z;
            idx = i;
            PSVECSubtract(pos, out, &d);
        }
    }
    if (5000.0f == out->x && 5000.0f == out->z) {
        out->x = lbl_1_rodata_58[1].x;
        out->y = lbl_1_rodata_58[1].y;
        out->z = lbl_1_rodata_58[1].z;
        idx = 1;
    }
    return idx;
}

#pragma dont_inline off
/* fn_1_42C8 0x42C8: hand */
void *fn_1_42C8(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_188;
        fn_1_17408((u8 *)thisP + 0x20, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_432C 0x432C: hand */
void fn_1_432C(void)
{
}

#pragma dont_inline off
/* fn_1_4330 0x4330: hand */
void *fn_1_4330(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_174;
        if (thisP != 0) {
            *(void **)thisP = lbl_1_data_188;
            fn_1_17408((u8 *)thisP + 0x20, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_43A8 0x43A8: from near 1.00 m784DLL:fn_1_4B10 */
M726INTVEC *fn_1_43A8(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
s32 *fn_1_442C(M726INTVEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        s32 **dp = &thisP->data;

        return *dp + idx;
    }
}

#pragma dont_inline reset
/* fn_1_44A4 0x44A4: from near 1.00 m784DLL:VecInsert */
/* std::vector<int>::insert(pos, n, value): +0 capacity, +4 size, +8 buffer. Errors print to stderr and abort. */
#pragma auto_inline reset
void fn_1_44A4(M726INTVEC *vec, s32 *volatile pos, u32 n, s32 *volatile val)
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
    M726INTVEC *volatile av;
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
        M726INTVEC *volatile vt = vec;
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
        M726INTVEC *volatile cv = vec;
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
        M726INTVEC *volatile ca = vec;
        M726INTVEC *volatile cb;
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
        M726INTVEC *volatile av0 = vec;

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
        M726INTVEC *volatile cp = vec;

        cp->unk0 = cap;
    }
}
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_485C 0x485C: hand */
void *fn_1_485C(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_1F4;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_214;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_48C8 0x48C8: hand */
void *fn_1_48C8(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_204;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_214;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_4934 0x4934: hand */
void fn_1_4934(void *bc, M726BOUND *bound, s32 key)
{
    M726FUNCTOR *f = OpNew(0x14);
    M726FUNCTOR *a;
    M726FUNCTOR *b;

    if (f != 0) {
        a = f;
        a->vtbl = &lbl_1_data_214;
        a->vtbl = lbl_1_data_204;
        a->bound.mfn = bound->mfn;
        a->bound.obj = bound->obj;
        b = a;
        f = b;
    }
    fn_1_200C4(bc, f, key);
}

#pragma dont_inline on
#pragma optimization_level reset
/* fn_1_49E4 0x49E4: from near 1.00 m784DLL:fn_1_19B78 */
/* Functor base dtor: restores the base vtable. */
void *fn_1_49E4(void **thisP, s16 del)
{
    if (thisP != 0) {
        *thisP = &lbl_1_data_214;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_4A3C 0x4A3C: hand */
void fn_1_4A3C(void *bc, M726BOUND *bound, s32 key)
{
    M726FUNCTOR *f = OpNew(0x14);
    M726FUNCTOR *a;
    M726FUNCTOR *b;

    if (f != 0) {
        a = f;
        a->vtbl = &lbl_1_data_214;
        a->vtbl = lbl_1_data_1F4;
        a->bound.mfn = bound->mfn;
        a->bound.obj = bound->obj;
        b = a;
        f = b;
    }
    fn_1_200C4(bc, f, key);
}

#pragma dont_inline on
/* fn_1_4AEC 0x4AEC: from near 1.00 m782DLL:fn_1_8AEC */
void fn_1_4AEC(register M726FUNCTOR *fp, register void *ap)
{
    register M726FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl __ptmf_scall
        nop
    }
}

#pragma dont_inline on
/* fn_1_4B38 0x4B38: from near 1.00 m782DLL:fn_1_8AEC */
void fn_1_4B38(register M726FUNCTOR *fp, register void *ap)
{
    register M726FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl __ptmf_scall
        nop
    }
}

#pragma dont_inline off
ANIMDATA *fn_1_4B84(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

#pragma dont_inline off
/* fn_1_4BD0 0x4BD0: hand */
void *fn_1_4BD0(void *thisP)
{
    void *base;
    ANIMDATA *spr;
    ANIMDATA *spr1;
    ANIMDATA *spr2;

    base = thisP;
    fn_1_20BC0(base, 3);
    fn_1_23154((M726HOOK *)((u8 *)base + 0x10));
    M726F(base, 0x8, void *) = &lbl_1_data_24C;
    M726F(base, 0x14, void *) = (u8 *)&lbl_1_data_24C + 0x10;
    M726F(thisP, 0x8, void *) = lbl_1_data_228;
    M726F(thisP, 0x14, void *) = lbl_1_data_228 + 0x10;
    spr = HuSprAnimRead(HuDataSelHeapReadNum(0x680014, 0x10000000, 2));
    HuSprAnimLock(spr);
    spr1 = spr;
    spr2 = spr1;
    M726F(thisP, 0x18, ANIMDATA *) = spr2;
    M726F(thisP, 0x34, f32) = 0.0f;
    M726F(thisP, 0x38, u8) = 0;
    M726F(thisP, 0x3C, f32) = 0.0f;
    M726F(thisP, 0x40, s32) = 0;
    M726F(thisP, 0x44, f32) = 0.0f;
    M726F(thisP, 0x1C, f32) = 0.0f;
    M726F(thisP, 0x20, f32) = 0.0f;
    M726F(thisP, 0x24, f32) = 0.0f;
    M726F(thisP, 0x28, f32) = 0.0f;
    M726F(thisP, 0x2C, f32) = 0.0f;
    M726F(thisP, 0x30, f32) = 0.0f;
    fn_1_24D3C((M726MODELREC *)((u8 *)thisP + 0x10), 1);
    fn_1_250D0((M726MODELREC *)((u8 *)thisP + 0x10), 5);
    return thisP;
}

#pragma dont_inline off
/* fn_1_4D3C 0x4D3C: from near 0.93 m784DLL:fn_1_173C */
M726VIEW *fn_1_4D3C(M726VIEW *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_228;
        thisP->vtbl14 = lbl_1_data_228 + 0x10;
        if (thisP != 0) {
            thisP->vtbl = lbl_1_data_24C;
            thisP->vtbl14 = lbl_1_data_24C + 0x10;
            fn_1_231A8(thisP->hook10, 0);
            fn_1_20C9C(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_4DE0 0x4DE0: hand */
void fn_1_4DE0(void *thisP)
{
    if (M726F(thisP, 0x38, u8) != 0) {
        switch (M726F(thisP, 0x40, s32)) {
            case 0:
                if (M726F(thisP, 0x34, f32) <= 1.0f) {
                    M726F(thisP, 0x34, f32) += 0.08333333333333333;
                    if (M726F(thisP, 0x44, f32) <= 100.0f) {
                        M726F(thisP, 0x44, f32) += 50.0;
                    }
                } else {
                    M726F(thisP, 0x34, f32) = 1.0f;
                    M726F(thisP, 0x40, s32) += 1;
                }
                break;
            case 1:
                if ((M726F(thisP, 0x3C, f32) += 1.0f) > 24.0f) {
                    M726F(thisP, 0x40, s32) += 1;
                }
                break;
            case 2:
                if (M726F(thisP, 0x34, f32) >= 0.0f) {
                    M726F(thisP, 0x34, f32) -= 0.16666666666666666;
                } else {
                    fn_1_24D3C((M726MODELREC *)((u8 *)thisP + 0x10), 1);
                    M726F(thisP, 0x34, f32) = 0.0f;
                    M726F(thisP, 0x3C, f32) = 0.0f;
                    M726F(thisP, 0x38, u8) = 0;
                }
                break;
        }
    }
}

#pragma dont_inline off
/* fn_1_4F7C 0x4F7C: from near 0.92 m732DLL:fn_1_684C */
/* Draw hook of a billboard sprite effect: one textured 100x100 quad at the object position, facing the camera. */
void fn_1_4F7C(void *thisP, Mtx mtx)
{
    Mtx mView;
    Mtx mTrans;
    Mtx mScale;
    Mtx mRes;
    Vec pos;
    f64 x;
    f64 y;
    f64 z;

    PSMTXTranspose(mtx, mView);
    GXLoadPosMtxImm(mtx, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
    HuSprTexLoad(M726F(thisP, 0x18, ANIMDATA *), 0, 0, 1, 1, 1);
    GXSetNumTevStages(1);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_TEXA);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_FALSE, GX_TEVPREV);
    GXSetCullMode(GX_CULL_BACK);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_TRUE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetZCompLoc(GX_TRUE);
    GXSetNumTexGens(1);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_IDENTITY, GX_FALSE, GX_PTIDENTITY);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXSetZMode(GX_FALSE, GX_ALWAYS, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    z = M726F(thisP, 0x24, f32);
    y = M726F(thisP, 0x20, f32) + M726F(thisP, 0x44, f32);
    x = M726F(thisP, 0x1C, f32);
    pos.x = x;
    pos.y = y;
    pos.z = z;
    PSMTXScale(mScale, M726F(thisP, 0x34, f32), M726F(thisP, 0x34, f32), 1.0f);
    PSMTXTrans(mTrans, pos.x, pos.y, pos.z);
    PSMTXConcat(mtx, mTrans, mRes);
    PSMTXConcat(mRes, mView, mRes);
    PSMTXConcat(mRes, mScale, mRes);
    GXLoadPosMtxImm(mRes, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(-50.0f, 50.0f, 0.0f);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(50.0f, 50.0f, 0.0f);
    GXTexCoord2f32(1.0f, 0.0f);
    GXPosition3f32(50.0f, -50.0f, 0.0f);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(-50.0f, -50.0f, 0.0f);
    GXTexCoord2f32(0.0f, 1.0f);
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_53C4 0x53C4: hand */
void fn_1_53C4(void *thisP)
{
    M726F(thisP, 0x44, f32) = 0.0f;
    M726F(thisP, 0x34, f32) = 0.5f;
    fn_1_24D74((M726MODELREC *)((u8 *)thisP + 0x10), 1);
    M726F(thisP, 0x40, s32) = 0;
    M726F(thisP, 0x3C, f32) = 0.0f;
    M726F(thisP, 0x38, u8) = 1;
}

#pragma dont_inline off
asm void fn_1_5438(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_5450
}

#pragma dont_inline on
/* fn_1_5440 0x5440: hand */
asm void fn_1_5440(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4F7C
}

#pragma dont_inline on
/* fn_1_5448 0x5448: hand */
asm void fn_1_5448(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_4D3C
}

#pragma dont_inline off
/* fn_1_5450 0x5450: hand */
M726MARK *fn_1_5450(M726MARK *thisP, s16 del)
{
    if (thisP != 0) {
        M726F(thisP, 0x8, void *) = &lbl_1_data_24C;
        M726F(thisP, 0x14, void *) = (u8 *)&lbl_1_data_24C + 0x10;
        fn_1_231A8((u8 *)thisP + 0x10, 0);
        fn_1_20C9C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_54D0 0x54D0: from near 1.00 m784DLL:fn_1_4594 */
/* Sprite load (+lock). */
ANIMDATA *fn_1_54D0(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));

    HuSprAnimLock(anim);
    return anim;
}

#pragma auto_inline reset
#pragma dont_inline off
/* Loads and locks the sprite animation of a data number. */
static ANIMDATA *M726_LoadAnim(s32 dataNum)
{
    ANIMDATA *anim = HuSprAnimRead(HuDataSelHeapReadNum(dataNum, 0x10000000, HEAP_DATA));

    HuSprAnimLock(anim);
    return anim;
}

/* push_back of a pointer into a M726INTVEC. */
static M726INTVEC *M726_VecRef(M726INTVEC *v)
{
    return v;
}

static s32 **M726_VecData(M726INTVEC *v)
{
    return &v->data;
}

static s32 *M726_VecEnd(M726INTVEC *v)
{
    return *M726_VecData(v) + v->count;
}

static void M726_PushPtr(M726INTVEC *v, void *val)
{
    fn_1_44A4(v, M726_VecEnd(v), 1, (s32 *)&val);
}

static s32 M726_VecCount(M726INTVEC *v)
{
    return v->count;
}

static s32 *M726_VecAt(M726INTVEC *v, s32 i)
{
    return *M726_VecData(v) + i;
}

/* The same element seen as a model record pointer slot (the vector holds M726MODELREC pointers). */
static M726MODELREC **M726_VecRecAt(M726INTVEC *v, s32 i)
{
    return (M726MODELREC **)M726_VecAt(v, i);
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_551C 0x551C: hand */
/* Resource holder constructor (singleton bss_14): loads six sprite anims, then shows every model and listens for events 0 and 2. */
void *fn_1_551C(M726GAMEDATA *thisP)
{
    s32 n;
    s32 i;

    lbl_1_bss_14 = (M726TIMER *)thisP;
    fn_1_1B68C(thisP);
    M726F(thisP, 0x0, void *) = lbl_1_data_290;
    {
        M726INTVEC *v = M726_VecRef(&M726F(thisP, 0xC, M726INTVEC));

        v->unk0 = 0;
        v->count = 0;
        v->data = NULL;
    }
    {
        M726INTVEC *v = M726_VecRef(&M726F(thisP, 0x18, M726INTVEC));

        v->unk0 = 0;
        v->count = 0;
        v->data = NULL;
    }
    M726_PushPtr(&M726F(thisP, 0xC, M726INTVEC), M726_LoadAnim(0x68000D));
    M726_PushPtr(&M726F(thisP, 0xC, M726INTVEC), M726_LoadAnim(0x68000E));
    M726_PushPtr(&M726F(thisP, 0xC, M726INTVEC), M726_LoadAnim(0x68000F));
    M726_PushPtr(&M726F(thisP, 0xC, M726INTVEC), M726_LoadAnim(0x680010));
    M726_PushPtr(&M726F(thisP, 0xC, M726INTVEC), M726_LoadAnim(0x680011));
    M726_PushPtr(&M726F(thisP, 0xC, M726INTVEC), M726_LoadAnim(0x680013));
    n = M726_VecCount(&M726F(thisP, 0x18, M726INTVEC));
    for (i = 0; i < n; i++) {
        fn_1_24D3C(*M726_VecRecAt(&M726F(thisP, 0x18, M726INTVEC), i), 1);
    }
    fn_1_1B794(thisP, 0);
    fn_1_1B794(thisP, 2);
    return thisP;
}

/* fn_1_5C58 0x5C58: hand */
/* Stage setup: the five stage models (two kept in the holder, three local), the stage light object, the shadow
   camera, the collision map from two of the models, the fire particles, the screen capture and the point light. */
typedef struct M726GameModels_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ M726MODELREC *stage;
    /* 0x08 */ M726MODELREC *sky;
    /* 0x0C */ M726INTVEC anims;
    /* 0x18 */ M726INTVEC models;
} M726GAMEMODELS; /* typed view of M726GAMEDATA */
typedef struct M726Vec2_s {
    Vec v[2];
} M726VEC2;
typedef struct M726Ids_s {
    s16 id[2];
} M726IDS;
extern Vec lbl_1_rodata_560;
extern Vec lbl_1_rodata_56C;
extern u8 lbl_1_rodata_578[];
extern u8 lbl_1_rodata_57C[];
extern u8 lbl_1_rodata_580[];
extern u8 lbl_1_rodata_598[];
extern u8 lbl_1_rodata_5B0[];
extern char lbl_1_data_270[];
extern char lbl_1_data_275[];
void *fn_1_9DFC(void *thisP);
M726PARTICLE *fn_1_10BC0(M726PARTICLE *thisP, ANIMDATA *anim, Vec *pos, Vec *rot);
M726PARTICLE *fn_1_1142C(M726PARTICLE *thisP, ANIMDATA *anim, HuVecF *pos);

static ANIMDATA **M726_VecAnimAt(M726INTVEC *v, s32 i)
{
    return (ANIMDATA **)M726_VecAt(v, i);
}

void fn_1_5C58(M726GAMEMODELS *thisP)
{
    COL_ATTRPARAM param;
    M726VEC2 posA;
    M726VEC2 rotA;
    M726VEC2 posB;
    Vec from;
    Vec to;
    Vec dir;
    Vec off;
    Vec up;
    M726MODELREC *wall;
    M726MODELREC *deco;
    M726MODELREC *floor;
    GXColor col;
    M726IDS ids;
    s32 i;
    s32 j;
    s32 k;
    M726MODELREC *stage;
    M726MODELREC *wall0;
    M726MODELREC *sky;
    M726MODELREC *deco0;
    M726MODELREC *floor0;
    void *light;
    M726PARTICLE *fireA;
    M726PARTICLE *fireB;
    void *capture;
    void *glight;

    stage = OpNew(2);
    if (stage != 0) {
        stage = fn_1_24890(stage, 0x680002);
    }
    thisP->stage = stage;
    wall0 = OpNew(2);
    if (wall0 != 0) {
        wall0 = fn_1_24890(wall0, 0x680000);
    }
    wall = wall0;
    sky = OpNew(2);
    if (sky != 0) {
        sky = fn_1_24890(sky, 0x680005);
    }
    thisP->sky = sky;
    deco0 = OpNew(2);
    if (deco0 != 0) {
        deco0 = fn_1_24890(deco0, 0x680003);
    }
    deco = deco0;
    floor0 = OpNew(2);
    if (floor0 != 0) {
        floor0 = fn_1_24890(floor0, 0x680001);
    }
    floor = floor0;
    light = OpNew(0x80);
    if (light != 0) {
        light = fn_1_9DFC(light);
    }
    fn_1_250D0(thisP->stage, 2);
    fn_1_24D3C(thisP->stage, 0x40000001);
    fn_1_258EC(thisP->stage, lbl_1_data_270);
    fn_1_258EC(thisP->stage, lbl_1_data_275);
    fn_1_24D3C(wall, 1);
    fn_1_24D3C(floor, 1);
    fn_1_25794(thisP->sky);
    fn_1_250D0(deco, 0);
    fn_1_25108(thisP->stage, 1);
    fn_1_25108(thisP->sky, 1);
    fn_1_25108(deco, 1);
    fn_1_44A4(&thisP->models, M726_VecEnd(&thisP->models), 1, (s32 *)&thisP->stage);
    fn_1_44A4(&thisP->models, M726_VecEnd(&thisP->models), 1, (s32 *)&wall);
    fn_1_44A4(&thisP->models, M726_VecEnd(&thisP->models), 1, (s32 *)&thisP->sky);
    fn_1_44A4(&thisP->models, M726_VecEnd(&thisP->models), 1, (s32 *)&deco);
    fn_1_44A4(&thisP->models, M726_VecEnd(&thisP->models), 1, (s32 *)&floor);
    Hu3DBGColorSet(0, 0, 0);
    Hu3DModelAmbSet(M726ModelId(thisP->stage), 0.6f, 0.7f, 0.9f);
    Hu3DModelAmbSet(M726ModelId(thisP->sky), 0.6f, 0.7f, 0.9f);
    Hu3DModelAmbSet(M726ModelId(deco), 0.6f, 0.7f, 0.9f);
    from = lbl_1_rodata_560;
    to = lbl_1_rodata_56C;
    col = *(GXColor *)lbl_1_rodata_578;
    PSVECSubtract(&to, &from, &dir);
    PSVECNormalize(&dir, &dir);
    Hu3DShadowMultiCreate(30.0f, 1000.0f, 8000.0f, 1);
    PSVECScale(&dir, &off, -4000.0f);
    PSVECAdd(&off, &to, &off);
    up.x = 0.0f;
    up.y = 1.0f;
    up.z = 0.0f;
    Hu3DShadowMultiPosSet(&off, &up, &to, 1);
    Hu3DShadowMultiColSet(0, 0, 0x40, 1);
    Hu3DShadowMultiTPLvlSet(0.4f, 1);
    Hu3DShadowMultiSizeSet(0x80, 1);
    ids = *(M726IDS *)lbl_1_rodata_57C;
    ids.id[0] = M726ModelId(wall);
    ids.id[1] = M726ModelId(floor);
    MgActorColMapInit(ids.id, 2, 0x28);
    for (i = 0; i < 2; i++) {
        MgActorColMapMaskSet(i, 1 << i);
    }
    param.type = 1;
    param.speed = 1.0f;
    param.yDeviate = 0.0f;
    param.maxDot = 1.0f;
    param.attr = 0;
    MgActorColMapAttrParamSet(&param, 2);
    posA = *(M726VEC2 *)lbl_1_rodata_580;
    rotA = *(M726VEC2 *)lbl_1_rodata_598;
    for (j = 0; j < 2; j++) {
        fireA = OpNew(0x1C);
        if (fireA != 0) {
            fireA = fn_1_10BC0(fireA, *M726_VecAnimAt(&thisP->anims, 4), &posA.v[j], &rotA.v[j]);
        }
    }
    posB = *(M726VEC2 *)lbl_1_rodata_5B0;
    for (k = 0; k < 2; k++) {
        fireB = OpNew(0x1C);
        if (fireB != 0) {
            fireB = fn_1_1142C(fireB, *M726_VecAnimAt(&thisP->anims, 3), &posB.v[k]);
        }
    }
    capture = OpNew(0x96060);
    if (capture != 0) {
        capture = fn_1_10010(capture, (s32)*M726_VecAnimAt(&thisP->anims, 0), (s32)*M726_VecAnimAt(&thisP->anims, 1));
    }
    glight = OpNew(0x3C);
    if (glight != 0) {
        glight = fn_1_ADFC(glight);
    }
}
#pragma dont_inline reset
#pragma auto_inline off

#pragma dont_inline reset
/* fn_1_588C 0x588C: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_588C(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_5920 0x5920: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_5920(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_59AC 0x59AC: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_59AC(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_5A40 0x5A40: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_5A40(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline off
/* fn_1_5ACC 0x5ACC: hand */
extern M726GAMEDATA *fn_1_5ACC(M726GAMEDATA *thisP, s16 del)
{
    if (thisP != 0) {
        void (*volatile fret)(ANIMDATA *);
        void (**pf)(ANIMDATA *);
        void (*volatile f)(ANIMDATA *);
        void (*volatile fslot)(ANIMDATA *);
        ANIMDATA **volatile t1;
        ANIMDATA **volatile t2;
        ANIMDATA **it;
        ANIMDATA **end;
        ANIMDATA *a;
        void *buf;
        void *buf2;
        ANIMDATA **e0;
        ANIMDATA **e1;
        ANIMDATA **pd1;
        ANIMDATA **pd;

        thisP->vtbl = lbl_1_data_290;
        fslot = HuSprAnimKill;
        pf = (void (**)(ANIMDATA *))&fslot;
        f = *pf;
        pd1 = (ANIMDATA **)&thisP->anims.data;
        e0 = (ANIMDATA **)((u8 *)*pd1 + thisP->anims.count * 4);
        e1 = e0;
        end = e1;
        pd = (ANIMDATA **)&thisP->anims.data;
        t1 = (ANIMDATA **)*pd;
        t2 = t1;
        it = t2;
        for (; it != end; it++) {
            a = *it;
            f(a);
        }
        fret = f;
        fn_1_6878((M726VEC *)&thisP->models);
        if (&thisP->models != 0) {
            if (&thisP->models != 0) {
                if (&thisP->models != 0) {
                    s32 **pd2 = &thisP->models.data;

                    if (*pd2 != 0) {
                        s32 **pd3 = &thisP->models.data;

                        buf = *pd3;
                        OpDelete(buf);
                    }
                }
            }
        }
        if (&thisP->anims != 0) {
            if (&thisP->anims != 0) {
                if (&thisP->anims != 0) {
                    s32 **pd2 = &thisP->anims.data;

                    if (*pd2 != 0) {
                        s32 **pd3 = &thisP->anims.data;

                        buf2 = *pd3;
                        OpDelete(buf2);
                    }
                }
            }
        }
        fn_1_1B6A8(thisP, 0);
        if (thisP != 0) {
            lbl_1_bss_14 = 0;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_6448 0x6448: hand */
void fn_1_6448(void *thisP)
{
    s32 arr[4];
    s32 i;
    void *o;

    fn_1_11CD0(arr);
    for (i = 0; i < 4; i++) {
        o = OpNew(0x9C);
        if (o != 0) {
            o = fn_1_CAD4(o, i, &lbl_1_rodata_5F0[i], arr[i]);
        }
    }
}

#pragma dont_inline off
/* fn_1_64D0 0x64D0: hand */
void fn_1_64D0(void *thisP)
{
    s32 i;
    void *dolly;
    void *cam;

    for (i = 0; i < 3; i++) {
        dolly = OpNew(0xD0);
        if (dolly != 0) {
            dolly = fn_1_73E8(dolly, 0x680009, i + 1);
        }
    }
    cam = OpNew(0x2C);
    if (cam != 0) {
        cam = fn_1_C638(cam, 0x680006);
    }
}

#pragma dont_inline on
/* fn_1_656C 0x656C: hand */
void fn_1_656C(void *g)
{
}

#pragma dont_inline on
/* fn_1_6570 0x6570: hand */
void fn_1_6570(void *g)
{
}

#pragma dont_inline on
/* fn_1_6574 0x6574: from near 1.00 m751DLL:fn_1_5F98 */
/* Resource holder event handler. */
void fn_1_6574(M726RES *thisP, M726EVENT *ev)
{
    switch (ev->key) {
        case 0:
            fn_1_65EC(thisP, ev);
            break;
        case 2:
            fn_1_6818(thisP, ev);
            break;
    }
}

#pragma dont_inline off
/* fn_1_65EC 0x65EC: hand */
void fn_1_65EC(struct M726Res_s *thisP, struct M726Event_s *msg)
{
    Vec off;
    Vec up;
    Vec src;
    Vec dst;
    Vec dir;
    GXColor col;
    s16 lid;
    M726MODELREC *m1;
    M726MODELREC *m2;
    s32 rank;
    s16 ida1;
    s16 idb1;
    s16 ida2;
    s16 idb2;

    col = *(GXColor *)lbl_1_rodata_620;
    if (msg->type == 5) {
        fn_1_250D0(M726F(thisP, 0x4, M726MODELREC *), 6);
        fn_1_250D0(M726F(thisP, 0x8, M726MODELREC *), 6);
        rank = *(s32 *)msg->value;
        if (rank >= 3) {
            fn_1_251F4(M726F(thisP, 0x4, M726MODELREC *), 0);
            m1 = M726F(thisP, 0x4, M726MODELREC *);
            ida1 = (s16)(s32)m1->model;
            idb1 = ida1;
            Hu3DModelAmbSet(idb1, 0.9f, 0.9f, 0.9f);
            m2 = M726F(thisP, 0x4, M726MODELREC *);
            ida2 = (s16)(s32)m2->model;
            idb2 = ida2;
            lid = Hu3DModelLightIdGet(idb2, lbl_1_data_27B);
            Hu3DGLightColorSet(lid, col.r, col.g, col.b, col.a);
            Hu3DGLightPosSet(lid, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, -1.0f);
            src = lbl_1_rodata_624;
            dst = lbl_1_rodata_630;
            PSVECSubtract(&dst, &src, &dir);
            PSVECNormalize(&dir, &dir);
            PSVECScale(&dir, &off, -2500.0f);
            PSVECAdd(&off, &dst, &off);
            up.x = 0.0f;
            up.y = 1.0f;
            up.z = 0.0f;
            Hu3DShadowMultiPosSet((HuVecF *)&off, (HuVecF *)&up, (HuVecF *)&dst, 1);
        }
    }
}

#pragma dont_inline on
/* fn_1_6818 0x6818: hand */
void fn_1_6818(M726RES *thisP, M726EVENT *ev)
{
}

#pragma dont_inline reset
/* fn_1_681C 0x681C: from near 1.00 m784DLL:fn_1_BBB0 */
/* Timer base release: clears the singleton. */
M726TIMER *fn_1_681C(M726TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_14 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_6878 0x6878: hand */
inline void **M726Vec_Begin(M726VEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd;
}

inline void **M726Vec_End(M726VEC *v)
{
    void **pd = (void **)&v->data;

    return (void **)*pd + v->count;
}

void fn_1_6878(M726VEC *v)
{
    void **it;
    void **end;

    it = M726Vec_Begin(v);
    end = M726Vec_End(v);
    (void)v; // MATCH HACK

    while (it != end) {
        void *p = *it;

        it++;
        if (p != 0) {
            if (p != 0) {
                fn_1_24CF4(p, -1);
            }
            (void)p; // MATCH HACK
            (void)p;
            OpDelete(p);
        }
    }
    v->count = 0;
}

#pragma dont_inline on
/* fn_1_6914 0x6914: hand */
M726GAMEOBJ *fn_1_6914(M726GAMEOBJ *thisP)
{
    void *wi;
    void *t;
    void *w;
    void *t2;
    void *w3;
    void *w2;

    fn_1_23C3C(&thisP->shell);
    ThreadCtor(thisP->thread, 0x10000);
    *(void **)thisP = lbl_1_data_2D8;
    *(void **)thisP->thread = lbl_1_data_2D8 + 0x18;
    thisP->state = 0;
    t = OpNew(4);
    if (t != 0) {
        t = Timer_ctor(t, 0);
    }
    t2 = t;
    thisP->timer = t2;
    w = OpNew(0x5C);
    if (w != 0) {
        wi = w;
        fn_1_1AF60(wi);
        fn_1_20D08((u8 *)wi + 4);
        fn_1_551C((M726GAMEDATA *)((u8 *)wi + 0x34));
        w2 = wi;
        w = w2;
    }
    w3 = w;
    thisP->world = w3;
    RandSeed(OSGetTick());
    fn_1_12ECC(1, 0x30, 0x50, 1.2f);
    return thisP;
}

#pragma dont_inline off
/* fn_1_6A10 0x6A10: hand */
M726GAMEOBJ *fn_1_6A10(M726GAMEOBJ *thisP, s16 del)
{
    u8 *w;

    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_2D8;
        *(void **)thisP->thread = lbl_1_data_2D8 + 0x18;
        if (&thisP->world != 0) {
            w = thisP->world;
            if (w != 0) {
                fn_1_5ACC((M726GAMEDATA *)(w + 0x34), -1);
                fn_1_20E18((M726REG *)(w + 4), -1);
                fn_1_1B034(w, -1);
                OpDelete(w);
            }
        }
        if (&thisP->timer != 0) {
            Timer_dtor(thisP->timer, 1);
        }
        if (&thisP->state != 0) {
            fn_1_F390(thisP->state, 1);
        }
        ThreadDtor(thisP->thread, 0);
        fn_1_23CC0(&thisP->shell, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_6B0C 0x6B0C: hand */
void fn_1_6B0C(void)
{
    void *a = OpNew(0xF4);
    void *g0;
    void *g1;
    void *g;
    void *c;

    if (a != 0) {
        a = fn_1_BEE8(a);
    }
    g0 = lbl_1_bss_14;
    g1 = g0;
    g = g1;
    fn_1_5C58(g);
    fn_1_6448(g);
    fn_1_64D0(g);
    fn_1_656C(g);
    fn_1_6570(g);
    c = OpNew(0xB0);
    if (c != 0) {
        c = fn_1_94F0(c);
    }
}

#pragma dont_inline on
/* fn_1_6BB4 0x6BB4: from near 1.00 m725DLL:fn_1_20B0 */
/* fn_1_6BB4 <- m716DLL:fn_1_1DDC (100%) */
/* Game update (vtable data_120 +0x10): runs the script thread, the event hub and the engine objects. */
void fn_1_6BB4(GAMEOBJ *thisP)
{
    ThreadResume((struct CThread_s *)&thisP->thrVtbl, 0);
    fn_1_1B138();
    fn_1_212CC();
    MgActorExec();
}

#pragma auto_inline reset
#pragma dont_inline off
/* Replaces the state holder (deleting the old one). */
static void M726_StateSet(M726GAMEOBJ *game, void *h)
{
    if (game->state != h) {
        fn_1_F390(game->state, 1);
        game->state = h;
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_6BF0 0x6BF0: hand */
/* Game thread main: intro, countdown, play loop, result. */
void *fn_1_6BF0(M726GAMEOBJ *game)
{
    s32 bgm;
    s32 cnt;
    s32 i;
    s32 j;
    s32 k;
    void *h;
    void *h2;
    void *t1;
    void *t2;
    void *t3;
    u8 *th1;
    u8 *th2;

    h = OpNew(4);
    if (h != 0) {
        h = fn_1_F2B0(h);
    }
    h2 = h;
    M726_StateSet(game, h2);
    WipeFadeIn();
    fn_1_1BAAC(0, 0, 0.0f);
    for (i = 0; i < 180; i++) {
        ThreadYield(game->thread, 0);
    }
    Hu3DZClearLayerSet(5);
    bgm = HuAudBGMPlay(0x39);
    GameShell_MesStart();
    fn_1_1BAAC(0, 1, 0.0f);
    while (!(u8)GameShell_MesDone()) {
        ThreadYield(game->thread, 0);
    }
    fn_1_1BAAC(0, 2, 0.0f);
    t1 = game->timer;
    Timer_ParamSet(t1, 0x708, 0, 0);
    t2 = game->timer;
    Timer_ModeOn(t2, 1);
    M726_StateSet(game, NULL);
    while (!fn_1_6E94(game)) {
        ThreadYield(game->thread, 0);
    }
    HuAudSStreamFadeOut(bgm, 1000);
    fn_1_1BAAC(0, 4, 0.0f);
    t3 = game->timer;
    Timer_Start(t3);
    GameShell_MesFinish();
    cnt = fn_1_7138(game);
    for (j = 0; (f64)j < 120.0; j++) {
        ThreadYield(game->thread, 0);
    }
    th1 = (u8 *)game;
    if (th1 != 0) {
        th1 += 0x30;
    }
    fn_1_245D8(th1);
    fn_1_1B7E8(0, 5, &cnt, 0.0f);
    th2 = (u8 *)game;
    if (th2 != 0) {
        th2 += 0x30;
    }
    fn_1_24638(th2);
    HuAudJinglePlay(0x68);
    fn_1_1B7E8(0, 6, &cnt, 0.0f);
    GameShell_ShowResult();
    for (k = 0; k < 240; k++) {
        ThreadYield(game->thread, 0);
    }
    GameShell_Finish();
    while (1) {
        ThreadYield(game->thread, -1);
    }
}
#pragma dont_inline reset
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_6E94 0x6E94: hand */
u8 fn_1_6E94(M726GAMEOBJ *game)
{
    M726VEC vec;
    M726VEC *pv;
    s32 i;
    s32 n;
    M726PLAYEROBJ *o;
    M726PLAYEROBJ **e;
    s32 count;
    u8 ret1;
    u8 ret0;
    M726VEC *pv0;
    void *data1;
    void *data0;
    void *timer;
    s32 count0;
    M726PLAYEROBJ **e0;

    if (lbl_1_bss_28 == 0) {
        lbl_1_bss_24 = 0.0f;
        lbl_1_bss_28 = 1;
    }
    lbl_1_bss_24 += 0.016666666666666666;
    timer = game->timer;
    if (Timer_DoneCheck(timer) != 0) {
        return 1;
    }
    pv0 = &vec;
    pv = pv0;
    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_2180C(1, (M726INTVEC *)&vec);
    count0 = vec.count;
    count = count0;
    n = 0;
    for (i = 0; i < count; i++) {
        e0 = &((M726PLAYEROBJ **)vec.data)[i];
        e = e0;
        o = *e;
        if (o->active == 0) {
            n++;
        }
    }
    if (n == 3) {
        ret1 = 1;
        if (vec.data != 0) {
            data1 = vec.data;
            OpDelete(data1);
        }
        return ret1;
    }
    ret0 = 0;
    if (vec.data != 0) {
        data0 = vec.data;
        OpDelete(data0);
    }
    return ret0;
}

#pragma dont_inline reset
/* fn_1_700C 0x700C: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_700C(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_70A0 0x70A0: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_70A0(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* fn_1_712C 0x712C: hand */
void fn_1_712C(void)
{
}

#pragma dont_inline on
/* fn_1_7130 0x7130: hand */
s32 fn_1_7130(void)
{
    return 1;
}

#pragma dont_inline off
/* fn_1_7138 0x7138: hand */
s32 fn_1_7138(void *unused)
{
    M726VEC vec;
    M726VEC *pv;
    s32 i;
    M726PLAYEROBJ *o;
    s32 n;
    M726PLAYEROBJ **e;
    s32 count;
    s32 kind;
    s32 ret;
    M726VEC *pv0;
    void *data;
    s32 count0;
    M726PLAYEROBJ **e0;

    pv0 = &vec;
    pv = pv0;
    pv->unk0 = 0;
    pv->count = 0;
    pv->data = 0;
    fn_1_2180C(1, (M726INTVEC *)&vec);
    count0 = vec.count;
    count = count0;
    n = 0;
    for (i = 0; i < count; i++) {
        e0 = &((M726PLAYEROBJ **)vec.data)[i];
        e = e0;
        o = *e;
        kind = o->kind;
        if (kind != 0 && o->active == 0) {
            n++;
        }
    }
    ret = n;
    if (vec.data != 0) {
        data = vec.data;
        OpDelete(data);
    }
    return ret;
}

#pragma dont_inline reset
/* fn_1_7200 0x7200: from near 1.00 m784DLL:fn_1_5EB8 */
/* Holder pointer wrapper destructor: tears down the game data holder it points to. */
u8 **fn_1_7200(u8 **thisP, s16 del)
{
    u8 *holder;

    if (thisP != 0) {
        holder = *thisP;
        if (holder != 0) {
            fn_1_5ACC((M726GAMEDATA *)(holder + 0x34), -1);
            fn_1_20E18((M726REG *)(holder + 4), -1);
            fn_1_1B034(holder, -1);
            OpDelete(holder);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_728C 0x728C: from near 1.00 m782DLL:fn_1_2240 */
void *fn_1_728C(void **p, s16 del)
{
    if (p != 0) {
        Timer_dtor(*p, 1);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* fn_1_72E4 0x72E4: from near 1.00 m782DLL:fn_1_2240 */
void *fn_1_72E4(void **p, s16 del)
{
    if (p != 0) {
        fn_1_F390(*p, 1);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline on
void fn_1_733C(void)
{
    lbl_1_bss_18 = SecToFrames(2);
    lbl_1_bss_1C = (s32)SecToFramesF(3.5);
    lbl_1_bss_20 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline on
/* SecToFramesF 0x73BC: from m784DLL */
f64 SecToFramesF(f64 sec)
{
    return 60.0 * sec;
}

#pragma dont_inline on
/* SecToFrames 0x73D0: from m784DLL */
s32 SecToFrames(s32 sec)
{
    return sec * 60;
}

#pragma dont_inline on
/* fn_1_73D8 0x73D8: hand */
asm void fn_1_73D8(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_6BF0
}

#pragma dont_inline on
/* fn_1_73E0 0x73E0: hand */
asm void fn_1_73E0(void)
{
    nofralloc
    subi r3, r3, 0x30
    b fn_1_6A10
}

/* Camera dolly object (ctor fn_1_73E8, update fn_1_7B88): follows the player picked by id at +0x98. */
typedef struct M726Dolly_s {
    /* 0x00 */ M726MODELREC mdl;
    /* 0x02 */ u8 pad2[0xE];
    /* 0x10 */ M726OBJ base;
    /* 0x20 */ Vec pos;
    /* 0x2C */ Vec f2C;
    /* 0x38 */ Vec rot;
    /* 0x44 */ Vec rot2;
    /* 0x50 */ f32 speed;
    /* 0x54 */ f32 rateX;
    /* 0x58 */ f32 rateY;
    /* 0x5C */ f32 f5C;
    /* 0x60 */ f32 decay;
    /* 0x64 */ s32 slot;
    /* 0x68 */ Vec home;
    /* 0x74 */ Vec f74;
    /* 0x80 */ Vec target;
    /* 0x8C */ f32 f8C;
    /* 0x90 */ f32 goalYaw;
    /* 0x94 */ f32 f94;
    /* 0x98 */ s32 id;
    /* 0x9C */ s32 state;
    /* 0xA0 */ u32 motion;
    /* 0xA4 */ u8 active;
    /* 0xA5 */ u8 padA5;
    /* 0xA6 */ s16 light;
    /* 0xA8 */ f32 fA8;
    /* 0xAC */ f32 fAC;
    /* 0xB0 */ f32 fB0;
    /* 0xB4 */ f32 yaw;
    /* 0xB8 */ void *vtbl2;
    /* 0xBC */ M726BCAST bcast;
    /* 0xC4 */ M726DELEGATE cb;
} M726DOLLY;

extern u8 lbl_1_data_308[];
extern u8 lbl_1_data_314[];
extern u8 lbl_1_data_320[];
extern const u32 lbl_1_rodata_678[];
extern const Vec lbl_1_rodata_708;
extern const Vec lbl_1_rodata_714;
extern const GXColor lbl_1_rodata_720;
extern const Vec lbl_1_rodata_724;

#pragma dont_inline off
/* fn_1_73E8 0x73E8: hand */
/* Dolly ctor: char model, two message handlers, start pose, a local light on the model. */
void *fn_1_73E8(M726DOLLY *thisP, s32 dataNum, s32 n)
{
    Vec lp;
    Vec ld;
    Vec sc;
    M726BOUND bd1;
    M726PTMF x1;
    M726PTMF a1;
    M726BOUND bd2;
    M726PTMF x2;
    M726PTMF a2;
    M726DELEGATE dl;
    M726PTMF c1;
    M726PTMF c2;
    GXColor col;
    s32 i;
    s16 mdl;
    M726GAMELIGHTS *g;
    M726BOUND *p11;
    M726BOUND *p12;
    M726PTMF *px1;
    M726BOUND *p21;
    M726BOUND *p31;
    M726PTMF *px2;
    M726BOUND *p22;
    M726BOUND *p32;

    fn_1_26430((M726CHAR *)thisP, dataNum);
    fn_1_20BC0(&thisP->base, 2);
    thisP->vtbl2 = lbl_1_data_384;
    thisP->base.vtbl = (void **)(lbl_1_data_384 + 8);
    thisP->speed = 16.666666f;
    thisP->decay = 1.01f;
    thisP->slot = -1;
    thisP->id = n;
    thisP->state = 0;
    thisP->motion = -1;
    thisP->active = 0;
    thisP->yaw = 0.0f;
    fn_1_1FEF0(&thisP->bcast, 0);
    a1 = *(M726PTMF *)lbl_1_data_308;
    c1 = a1;
    x1 = c1;
    px1 = &x1;
    (void)px1; // MATCH HACK
    bd1.mfn = x1;
    p11 = &bd1;
    (void)p11; // MATCH HACK
    bd1.obj = thisP;
    p21 = &bd1;
    (void)p21; // MATCH HACK
    p31 = &bd1;
    fn_1_9378(&thisP->bcast, p31, 7);
    a2 = *(M726PTMF *)lbl_1_data_314;
    c2 = a2;
    x2 = c2;
    px2 = &x2;
    (void)px2; // MATCH HACK
    bd2.mfn = x2;
    p12 = &bd2;
    (void)p12; // MATCH HACK
    bd2.obj = thisP;
    p22 = &bd2;
    (void)p22; // MATCH HACK
    p32 = &bd2;
    fn_1_9378(&thisP->bcast, p32, 5);
    thisP->pos.x = 0.0f;
    thisP->pos.y = 0.0f;
    thisP->pos.z = 0.0f;
    thisP->f2C.x = 0.0f;
    thisP->f2C.y = 0.0f;
    thisP->f2C.z = 0.0f;
    thisP->rot.x = 0.0f;
    thisP->rot.y = 0.0f;
    thisP->rot.z = 0.0f;
    thisP->rateX = 0.0f;
    thisP->rateY = 0.0f;
    thisP->f5C = 0.0f;
    thisP->home.x = 0.0f;
    thisP->home.y = 0.0f;
    thisP->home.z = 0.0f;
    thisP->f74.x = 0.0f;
    thisP->f74.y = 0.0f;
    thisP->f74.z = 0.0f;
    thisP->target.x = 0.0f;
    thisP->target.y = 0.0f;
    thisP->target.z = 0.0f;
    thisP->f8C = 0.0f;
    thisP->goalYaw = 0.0f;
    thisP->f94 = 0.0f;
    thisP->rateX = 12.0f;
    thisP->rateY = 12.0f;
    fn_1_24D3C(&thisP->mdl, 1);
    fn_1_25794(&thisP->mdl);
    fn_1_250D0(&thisP->mdl, 6);
    fn_1_24E5C(&thisP->mdl, &thisP->pos);
    fn_1_24EEC(&thisP->mdl, &thisP->rot);
    fn_1_24EEC(&thisP->mdl, &thisP->rot2);
    thisP->fA8 = 0.0f;
    switch (thisP->id) {
    case 1:
        thisP->fAC = 48.0f;
        break;
    case 2:
        thisP->fAC = 78.0f;
        break;
    case 3:
        thisP->fAC = 90.0f;
        break;
    default:
        thisP->fAC = 0.0f;
        break;
    }
    thisP->fB0 = 1.6666666f;
    dl = *(M726DELEGATE *)lbl_1_data_320;
    thisP->cb = dl;
    fn_1_266E8((M737CHAR *)thisP, lbl_1_rodata_678, 3);
    fn_1_7A04((struct M726MotModel_s *)thisP, 0x68000A, 1, 8.0f);
    thisP->motion = -1;
    fn_1_7A04((struct M726MotModel_s *)thisP, 0x68000A, 1, 8.0f);
    g = M726GameGet();
    for (i = 0; i < 2; i++) {
        Hu3DModelLightBitReset(M726ModelId(&thisP->mdl), M726GameLightBit(g, i));
    }
    lp = lbl_1_rodata_708;
    ld = lbl_1_rodata_714;
    col = lbl_1_rodata_720;
    mdl = M726ModelId(&thisP->mdl);
    thisP->light = Hu3DLLightCreateV(mdl, &lp, &ld, &col);
    Hu3DLLightStaticSet(mdl, thisP->light, 1);
    Hu3DLLightInfinitytSet(mdl, thisP->light);
    sc = lbl_1_rodata_724;
    fn_1_25238(&thisP->mdl, &sc);
    return thisP;
}

#pragma dont_inline off
/* fn_1_7A04 0x7A04: hand */
/* Character model with a current motion id at 0xA0 (fn_1_268A0 sets the motion). */
struct M726MotModel_s {
    /* 0x00 */ u8 pad0[0xA0];
    /* 0xA0 */ u32 mot;
};

void fn_1_7A04(struct M726MotModel_s *thisP, u32 mode, u8 flag, f32 t)
{
    u32 attr;

    if (thisP->mot != mode) {
        if (flag == 0) {
            attr = 0;
        } else {
            attr = 0x40000001;
        }
        fn_1_268A0(thisP, mode, t, 0.0f, attr);
        thisP->mot = mode;
    }
}

#pragma dont_inline off
/* fn_1_7A94 0x7A94: hand */
void *fn_1_7A94(void *thisP, s16 del)
{
    s16 mdl;

    if (thisP != 0) {
        M726F(thisP, 0xB8, void *) = lbl_1_data_384;
        M726F(thisP, 0x18, void *) = lbl_1_data_384 + 8;
        mdl = (s16)(s32)((M726MODELREC *)thisP)->model; // MATCH HACK
        Hu3DLLightKill(mdl, M726F(thisP, 0xA6, s16));
        fn_1_1FF84((M726BCAST *)((u8 *)thisP + 0xBC), -1);
        fn_1_20C9C((u8 *)thisP + 0x10, 0);
        fn_1_265C0(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_7B3C 0x7B3C: hand */
void fn_1_7B3C(register void *thisP)
{
    if (fn_1_16D20((M726DELEGATE *)((u8 *)thisP + 0xC4)) != 0) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xc4
            bl __ptmf_scall
            nop
        }
    }
}

#pragma dont_inline on
/* fn_1_7B84 0x7B84: hand */
void fn_1_7B84(void)
{
}


extern u8 lbl_1_data_32C[];


#pragma dont_inline off
/* fn_1_7B88 0x7B88: hand */
/* Per-frame dolly update: steer toward the target, carry the player model along, then step the state (0..6). */
/* The dolly's position clamped to the play area, keeping the sign. */
static inline f64 M726DollyClampZ(M726DOLLY *thisP)
{
    if (fabs(thisP->pos.z) > 500.0) {
        return 500.0 * (thisP->pos.z / fabs(thisP->pos.z));
    }
    return thisP->pos.z;
}

static inline f64 M726DollyClampX(M726DOLLY *thisP)
{
    if (fabs(thisP->pos.x) > 675.0) {
        return 675.0 * (thisP->pos.x / fabs(thisP->pos.x));
    }
    return thisP->pos.x;
}

void fn_1_7B88(M726DOLLY *thisP)
{
    Mtx mX;
    Mtx mY;
    Mtx m6;
    Mtx m3;
    Vec rot;
    Vec d;
    Vec t;
    Vec r;
    Vec v;
    Vec n4;
    Vec a4;
    Vec hook4;
    Vec a6;
    Vec b6;
    Vec hook6;
    Vec r6;
    Vec e1;
    Vec hook2;
    Vec a2;
    Vec plpos;
    Vec sum;
    Vec dir;
    Vec n2;
    Vec a3;
    Vec hook3;
    Vec avg;
    Vec q;
    Vec e4;
    Vec p;
    M726DELEGATE dl;
    u8 *pl;
    s32 j;
    M726BOARD *gc;
    s32 cnt;
    s32 idx;
    f32 step;
    f32 ratio;
    f32 len;
    f64 sp;
    f32 s4;
    f64 sp6;
    f32 ax;
    f32 az;
    f64 tx;
    f64 tz;
    f64 xr2;
    f64 zr2;
    f32 zero;
    f32 m1;
    f32 m2;
    f32 m3d;
    f32 m4;
    f64 cx;
    f64 cz;

    gc = M726BoardGet();
    idx = fn_1_9D60(gc, thisP->id);
    pl = (u8 *)M726BoardPlayer(gc, idx);
    PSVECSubtract(&thisP->target, &thisP->pos, &d);
    t = thisP->target;
    if (thisP->state == 0 || thisP->state == 1) {
        r.x = 0.0f;
        r.y = 0.0f;
        r.z = 0.0f;
        r.y = fn_1_C0(&d);
        len = fn_1_118(&d);
        r.x = M726Abs(len) - 90.0;
        if ((u8)fn_1_52C(&thisP->rot.y, &r.y, &thisP->rateY) == 0) {
            thisP->rateY = thisP->rateY * thisP->decay;
        }
        fn_1_52C(&thisP->rot.x, &r.x, &thisP->rateX);
        sp = thisP->speed;
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = sp;
        MTXRotDeg(mY, 'y', thisP->rot.y);
        MTXRotDeg(mX, 'x', thisP->rot.x);
        PSMTXConcat(mY, mX, mY);
        PSMTXMultVec(mY, &v, &v);
        PSVECAdd(&thisP->pos, &v, &thisP->pos);
    }
    if (thisP->state == 4) {
        if (fn_1_0(&d) == 0) {
            PSVECNormalize(&d, &n4);
        }
        s4 = thisP->speed;
        PSVECScale(&n4, &n4, s4);
        PSVECAdd(&thisP->pos, &n4, &thisP->pos);
        a4.x = 0.0f;
        a4.y = 0.0f;
        a4.z = 0.0f;
        a4.y -= 100.0f;
        fn_1_F15C((M726PLAYEROBJ *)pl, &hook4);
        PSVECAdd(&thisP->pos, &a4, &a4);
        PSVECSubtract(&a4, &hook4, &a4);
        M726F(pl, 0x2C, f32) = a4.x;
        M726F(pl, 0x30, f32) = a4.y;
        M726F(pl, 0x34, f32) = a4.z;
    }
    if (thisP->state == 6) {
        sp6 = thisP->speed;
        a6.x = 0.0f;
        a6.y = 0.0f;
        a6.z = sp6;
        MTXRotDeg(m6, 'y', thisP->rot.y);
        PSMTXMultVec(m6, &a6, &a6);
        PSVECAdd(&thisP->pos, &a6, &thisP->pos);
        b6.x = 0.0f;
        b6.y = 0.0f;
        b6.z = 0.0f;
        b6.y -= 100.0f;
        PSMTXMultVec(m6, &b6, &b6);
        fn_1_F15C((M726PLAYEROBJ *)pl, &hook6);
        PSVECAdd(&thisP->pos, &b6, &b6);
        PSVECSubtract(&b6, &hook6, &b6);
        r6.x = thisP->rot.x;
        r6.y = thisP->rot.y;
        r6.z = thisP->rot.z;
        r6.x = 0.0f;
        M726F(pl, 0x2C, f32) = b6.x;
        M726F(pl, 0x30, f32) = b6.y;
        M726F(pl, 0x34, f32) = b6.z;
        M726F(pl, 0x38, f32) = r6.x;
        M726F(pl, 0x3C, f32) = r6.y;
        M726F(pl, 0x40, f32) = r6.z;
    }
    switch (thisP->state) {
    case 0: {
        ax = thisP->pos.x;
        if (M726Abs(ax) <= 675.0) {
            az = thisP->pos.z;
            if (M726Abs(az) <= 500.0) {
                thisP->target.x = thisP->home.x;
                thisP->target.y = thisP->home.y;
                thisP->target.z = thisP->home.z;
                thisP->home.y = 170.0f;
                thisP->state++;
            }
        }
        break;
    }
    case 1:
        thisP->home.x = M726F(pl, 0x2C, f32);
        thisP->home.y = M726F(pl, 0x30, f32);
        thisP->home.z = M726F(pl, 0x34, f32);
        tz = thisP->home.z;
        tx = thisP->home.x;
        thisP->target.x = tx;
        thisP->target.y = 170.0f;
        thisP->target.z = tz;
        PSVECSubtract(&thisP->pos, &thisP->target, &e1);
        if (thisP->speed > 8.333333333333334) {
            m1 = PSVECMag(&e1);
            if (m1 <= 1000.0f) {
                m2 = PSVECMag(&e1);
                ratio = m2 / 1000.0f;
                thisP->speed = 16.666666666666668 * ratio;
            }
        }
        m3d = PSVECMag(&d);
        if (m3d <= 30.000002f) {
            thisP->rateY = 12.0f;
            thisP->state++;
            thisP->speed = 16.666666f;
            fn_1_1B7E8(0, 8, &thisP->id, 0.0f);
        }
        break;
    case 2:
        if ((u8)fn_1_52C(&thisP->rot.y, &thisP->goalYaw, &thisP->rateY) != 0) {
            a2.x = 0.0f;
            a2.y = 0.0f;
            a2.z = 0.0f;
            fn_1_F15C((M726PLAYEROBJ *)pl, &hook2);
            plpos.x = M726F(pl, 0x2C, f32);
            plpos.y = M726F(pl, 0x30, f32);
            plpos.z = M726F(pl, 0x34, f32);
            PSVECAdd(&plpos, &hook2, &sum);
            a2.y -= 100.0f;
            PSVECAdd(&a2, &thisP->pos, &a2);
            PSVECSubtract(&a2, &sum, &dir);
            if (fn_1_0(&dir) == 0) {
                PSVECNormalize(&dir, &n2);
            }
            step = 5.0f;
            PSVECScale(&n2, &n2, step);
            PSVECAdd(&plpos, &n2, &plpos);
            M726F(pl, 0x2C, f32) = plpos.x;
            M726F(pl, 0x30, f32) = plpos.y;
            M726F(pl, 0x34, f32) = plpos.z;
            m4 = PSVECMag(&dir);
            if (!(m4 > step)) {
                if (thisP->motion != 0x68000C) {
                    fn_1_268A0(thisP, 0x68000C, 8.0f, 0.0f, 0x40000001);
                    thisP->motion = 0x68000C;
                }
                thisP->state++;
            }
        }
        break;
    case 3:
        zero = 0.0f;
        if (thisP->rot.x > 30.0f) {
            thisP->rot.x = 30.0f;
        }
        if (thisP->rot.x < -30.0f) {
            thisP->rot.x = -30.0f;
        }
        if ((u8)fn_1_52C(&thisP->rot.x, &zero, &thisP->rateX) != 0) {
            a3.x = 0.0f;
            a3.y = 0.0f;
            a3.z = 0.0f;
            a3.y -= 100.0f;
            MTXRotDeg(m3, 'y', thisP->rot.y);
            PSMTXMultVec(m3, &a3, &a3);
            fn_1_F15C((M726PLAYEROBJ *)pl, &hook3);
            PSVECAdd(&thisP->pos, &a3, &a3);
            PSVECSubtract(&a3, &hook3, &a3);
            M726F(pl, 0x2C, f32) = a3.x;
            M726F(pl, 0x30, f32) = a3.y;
            M726F(pl, 0x34, f32) = a3.z;
            zr2 = M726DollyClampZ(thisP);
            xr2 = M726DollyClampX(thisP);
            thisP->target.x = xr2;
            thisP->target.y = 1500.0f;
            thisP->target.z = zr2;
            thisP->state++;
        }
        break;
    case 4:
        if (thisP->pos.y >= 1500.0f) {
            avg.x = 0.0f;
            avg.y = 0.0f;
            avg.z = 0.0f;
            cnt = 0;
            for (j = 1; j < 4; j++) {
                if (thisP->id != j && gc->flag2[j - 1] != 0) {
                    p = gc->pos2[j - 1];
                    q = *M726VecRef(&p);
                    PSVECAdd(&avg, &q, &avg);
                    cnt++;
                }
            }
            if (cnt > 0) {
                cz = avg.z / cnt;
                cx = avg.x / cnt;
                avg.x = cx;
                avg.y = 1500.0f;
                avg.z = cz;
            } else {
                avg.x = 0.0f;
                avg.y = 1500.0f;
                avg.z = 0.0f;
            }
            PSVECSubtract(&thisP->pos, &avg, &e4);
            thisP->yaw = fn_1_C0(&e4);
            thisP->state++;
        }
        break;
    case 5:
        if ((u8)fn_1_52C(&thisP->rot.y, &thisP->yaw, &thisP->rateY) == 0) {
            M726F(pl, 0x38, f32) = thisP->rot.x;
            M726F(pl, 0x3C, f32) = thisP->rot.y;
            M726F(pl, 0x40, f32) = thisP->rot.z;
        } else {
            thisP->state++;
        }
        break;
    case 6:
        if (fabs(thisP->pos.x) >= 1500.0 || fabs(thisP->pos.z) >= 1500.0) {
            dl = *(M726DELEGATE *)lbl_1_data_32C;
            thisP->cb = dl;
            fn_1_24D3C(&thisP->mdl, 1);
            thisP->active = 0;
        }
        break;
    }
    rot.x = thisP->rot.x;
    rot.y = thisP->rot.y;
    rot.z = thisP->rot.z;
    if (rot.x > 30.0f) {
        rot.x = 30.0f;
    }
    if (rot.x < -30.0f) {
        rot.x = -30.0f;
    }
    fn_1_24E5C(&thisP->mdl, &thisP->pos);
    fn_1_24EEC(&thisP->mdl, &rot);
}

#pragma dont_inline off
/* fn_1_89BC 0x89BC: hand */
void fn_1_89BC(M726DOLLY *thisP)
{
    Vec v;
    Vec hook;
    M726DELEGATE cb;
    M726BOARD *game = M726BoardGet();
    s32 idx = fn_1_9D60(game, thisP->id);
    M726PLAYEROBJ *pl = M726BoardPlayer(game, idx);

    if (thisP->fA8 > thisP->fAC) {
        if (thisP->pos.y <= 700.0f) {
            thisP->pos.y += thisP->fB0;
            fn_1_24E5C(&thisP->mdl, &thisP->pos);
            if (thisP->fB0 <= 10.0) {
                thisP->fB0 *= 1.1f;
            }
        } else {
            cb = *(M726DELEGATE *)lbl_1_data_354;
            thisP->cb = cb;
            fn_1_24D3C(&thisP->mdl, 1);
        }
    } else {
        thisP->fA8 += 1.0f;
    }
    v.x = 0.0f;
    v.y = 0.0f;
    v.z = 0.0f;
    v.z += 20.0f;
    v.y -= 20.0f;
    fn_1_F15C(pl, &hook);
    PSVECAdd(&thisP->pos, &v, &v);
    PSVECSubtract(&v, &hook, &v);
    pl->pos.x = v.x;
    pl->pos.y = v.y;
    pl->pos.z = v.z;
}

extern f32 lbl_1_rodata_7A8;
extern f32 lbl_1_rodata_7DC;
extern f32 lbl_1_rodata_778;
extern f32 lbl_1_rodata_7E0;
extern f32 lbl_1_rodata_7E4;
extern f32 lbl_1_rodata_748;
extern f32 lbl_1_rodata_7E8;
extern f32 lbl_1_rodata_738;
extern f32 lbl_1_rodata_750;
extern f64 lbl_1_rodata_770;
extern f64 lbl_1_rodata_768;
extern Vec lbl_1_rodata_684[];
extern u8 lbl_1_data_360[];

#pragma dont_inline off
/* fn_1_8BAC 0x8BAC: hand */
void fn_1_8BAC(M726DOLLY *thisP, M726PLEVENT *msg)
{
    Vec d;
    Vec t;
    M726DELEGATE dl;
    u8 free;
    M726BOARD *gc;
    s32 id;
    s32 idx;
    s32 i;
    s32 j;
    f32 best;
    f64 xr2;
    f64 yv;
    f64 zr2;

    id = *(s32 *)msg->data;
    if (thisP->id == id) {
        gc = M726BoardGet();
        idx = fn_1_9D60(gc, thisP->id);
        t = M726BoardPos(gc, idx);
        thisP->home.x = t.x;
        thisP->home.y = t.y;
        thisP->home.z = t.z;
        thisP->goalYaw = M726BoardRot(gc, idx);
        thisP->home.y = 1500.0f;
        best = 5000.0f;
        for (i = 0; i < 11; i++) {
            free = 1;
            PSVECSubtract(&thisP->home, &lbl_1_rodata_684[i], &d);
            if (!(M726VecMag(&d) > best)) {
                for (j = 1; j < 4; j++) {
                    if (thisP->id != j) {
                        if (i == M726BoardVal2(gc, j - 1)) {
                            break;
                        }
                    }
                }
                if (j == 4) {
                    best = M726VecMag(&d);
                    thisP->pos.x = lbl_1_rodata_684[i].x;
                    thisP->pos.y = lbl_1_rodata_684[i].y;
                    thisP->pos.z = lbl_1_rodata_684[i].z;
                    thisP->slot = i;
                }
            }
        }
        zr2 = M726DollyClampZ(thisP);
        yv = thisP->pos.y;
        xr2 = M726DollyClampX(thisP);
        thisP->f74.x = xr2;
        thisP->f74.y = yv;
        thisP->f74.z = zr2;
        thisP->home.y = 170.0f;
        if (thisP->pos.x >= 1500.0f) {
            thisP->rot.y = -90.0f;
        } else if (thisP->pos.x <= -1500.0f) {
            thisP->rot.y = 90.0f;
        } else if (thisP->pos.z >= 1500.0f) {
            thisP->rot.y = 180.0f;
        } else {
            thisP->rot.y = 0.0f;
        }
        thisP->target.x = thisP->f74.x;
        thisP->target.y = thisP->f74.y;
        thisP->target.z = thisP->f74.z;
        fn_1_24E5C(&thisP->mdl, &thisP->pos);
        fn_1_24EEC(&thisP->mdl, &thisP->rot);
        thisP->active = 1;
        fn_1_24D74(&thisP->mdl, 1);
        dl = *(M726DELEGATE *)lbl_1_data_360;
        thisP->cb = dl;
        if (thisP->motion != 0x68000B) {
            fn_1_268A0((void *)thisP, 0x68000B, 8.0f, 0.0f, 0x40000001);
            thisP->motion = 0x68000B;
        }
    }
}

extern f32 lbl_1_rodata_764;
extern f32 lbl_1_rodata_7EC;
extern f32 lbl_1_rodata_7F0;
extern f32 lbl_1_rodata_7D8;
extern u8 lbl_1_data_36C[];
extern u8 lbl_1_data_378[];

#pragma dont_inline off
/* fn_1_90A4 0x90A4: hand */
void fn_1_90A4(M726DOLLY *thisP, M726PLEVENT *msg)
{
    Vec v;
    Vec tmp;
    M726DELEGATE dl1;
    M726DELEGATE dl2;
    f64 x;
    s32 st = *(s32 *)msg->data;
    M726BOARD *game = M726BoardGet();
    s32 idx = fn_1_9D60(game, thisP->id);
    M726PLAYEROBJ *pl = M726BoardPlayer(game, idx);

    if (st == 3) {
        x = 100.0f * (2.0f * (f32)(M726F(thisP, 0x98, s32) - 2));
        M726F(thisP, 0x20, f32) = x;
        M726F(thisP, 0x24, f32) = 170.0f;
        M726F(thisP, 0x28, f32) = -460.0f;
        M726F(thisP, 0x38, f32) = 0.0f;
        M726F(thisP, 0x3C, f32) = 0.0f;
        M726F(thisP, 0x40, f32) = 0.0f;
        fn_1_24E5C((M726MODELREC *)thisP, &M726F(thisP, 0x20, Vec));
        fn_1_24EEC((M726MODELREC *)thisP, &M726F(thisP, 0x38, Vec));
        if (M726F(thisP, 0xA0, s32) != 0x68000C) {
            fn_1_268A0((void *)thisP, 0x68000C, 0.0f, 0.0f, 0x40000001);
            M726F(thisP, 0xA0, s32) = 0x68000C;
        }
        fn_1_24D74((M726MODELREC *)thisP, 1);
        v.x = 0.0f;
        v.y = 0.0f;
        v.z = 0.0f;
        v.z += 20.0f;
        v.y -= 20.0f;
        fn_1_F15C(pl, &tmp);
        PSVECAdd(&M726F(thisP, 0x20, Vec), &v, &v);
        PSVECSubtract(&v, &tmp, &v);
        M726F(pl, 0x2C, f32) = v.x;
        M726F(pl, 0x30, f32) = v.y;
        M726F(pl, 0x34, f32) = v.z;
        dl1 = *(M726DELEGATE *)lbl_1_data_36C;
        M726F(thisP, 0xC4, M726DELEGATE) = dl1;
    } else {
        fn_1_24D3C((M726MODELREC *)thisP, 1);
        fn_1_250D0((M726MODELREC *)thisP, 6);
        dl2 = *(M726DELEGATE *)lbl_1_data_378;
        M726F(thisP, 0xC4, M726DELEGATE) = dl2;
    }
}

#pragma dont_inline off
/* fn_1_9378 0x9378: hand */
void fn_1_9378(void *bc, M726BOUND *bound, s32 key)
{
    M726FUNCTOR *f = OpNew(0x14);
    M726FUNCTOR *a;
    M726FUNCTOR *b;

    if (f != 0) {
        a = f;
        a->vtbl = &lbl_1_data_214;
        a->vtbl = lbl_1_data_3C4;
        a->bound.mfn = bound->mfn;
        a->bound.obj = bound->obj;
        b = a;
        f = b;
    }
    fn_1_200C4(bc, f, key);
}

#pragma dont_inline on
/* fn_1_9428 0x9428: from near 1.00 m782DLL:fn_1_8AEC */
void fn_1_9428(register M726FUNCTOR *fp, register void *ap)
{
    register M726FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl __ptmf_scall
        nop
    }
}

#pragma dont_inline on
/* fn_1_9474 0x9474: hand */
asm void fn_1_9474(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_7B3C
}

#pragma dont_inline on
/* fn_1_947C 0x947C: hand */
asm void fn_1_947C(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_7A94
}

#pragma dont_inline off
/* fn_1_9484 0x9484: hand */
void *fn_1_9484(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_3C4;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_214;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_94F0 0x94F0: hand */
void *fn_1_94F0(M726BOARD *thisP)
{
    M726INTVEC *pa2;
    M726INTVEC *pb2;
    u8 *base;
    M726INTVEC *pa;
    M726INTVEC *pb;

    fn_1_20BC0((M726OBJ *)thisP, 4);
    base = (u8 *)&thisP->players;
    if (base != 0) {
        base -= 0x10;
    }
    lbl_1_bss_0 = base;
    thisP->base.vtbl = (void **)lbl_1_data_3D8;
    pa = &thisP->players;
    pa2 = pa;
    pa2->unk0 = 0;
    pa2->count = 0;
    pa2->data = 0;
    pb = &thisP->vec70;
    pb2 = pb;
    pb2->unk0 = 0;
    pb2->count = 0;
    pb2->data = 0;
    fn_1_98F0(thisP);
    return thisP;
}

#pragma dont_inline reset
/* fn_1_95A0 0x95A0: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_95A0(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_9634 0x9634: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_9634(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_96C0 0x96C0: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_96C0(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_9754 0x9754: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_9754(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* fn_1_97E0 0x97E0: from near 0.92 m784DLL:fn_1_52A4 */
M726BOARD *fn_1_97E0(M726BOARD *thisP, s16 del)
{
    if (thisP != 0) {
        M726F(thisP, 0x8, void *) = lbl_1_data_3D8;
        if (&thisP->vec70 != 0) {
            if (&thisP->vec70 != 0) {
                if (&thisP->vec70 != 0) {
                    s32 **p = &thisP->vec70.data;

                    if (*p != 0) {
                        s32 **q = &thisP->vec70.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->players != 0) {
            if (&thisP->players != 0) {
                if (&thisP->players != 0) {
                    s32 **p = &thisP->players.data;

                    if (*p != 0) {
                        s32 **q = &thisP->players.data;
                        s32 *d = *q;

                        OpDelete(d);
                    }
                }
            }
        }
        if (&thisP->players != 0) {
            lbl_1_bss_0 = NULL;
        }
        fn_1_20C9C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_98F0 0x98F0: hand */
void fn_1_98F0(M726BOARD *thisP)
{
    struct M726PlayerSrc2_s {
        /* 0x00 */ u8 pad0[0x18];
        /* 0x18 */ s32 id;
        /* 0x1C */ u8 pad1C[0x2C - 0x1C];
        /* 0x2C */ Vec pos;
        /* 0x38 */ u8 pad38[4];
        /* 0x3C */ f32 rot;
    } *p;
    s32 i;
    M726INTVEC *pv2;
    struct M726PlayerSrc2_s *p2;
    struct M726PlayerSrc2_s *p3;
    struct M726PlayerSrc2_s **ref;
    s32 **pdata;
    M726INTVEC vec;
    M726INTVEC *pv;
    void *d;
    struct M726PlayerSrc2_s **pref;
    s32 *end;
    struct M726PlayerSrc2_s *item;

    pv = &vec;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_2180C(1, &vec);
    for (i = 0; i < 4; i++) {
        pref = (struct M726PlayerSrc2_s **)vec.data + i;
        ref = pref;
        item = *ref;
        p = item;
        thisP->pos[i].x = p->pos.x;
        ((f32 *)&thisP->pos[i])[1] = p->pos.y;
        ((f32 *)&thisP->pos[i])[2] = p->pos.z;
        p2 = item;
        thisP->rot[i] = p2->rot;
        p3 = item;
        thisP->id[i] = p3->id;
        thisP->flag[i] = 1;
        pdata = &thisP->players.data;
        end = *pdata + thisP->players.count;
        fn_1_44A4(&thisP->players, end, 1, (s32 *)&item);
    }
    if (vec.data != 0) {
        d = vec.data;
        OpDelete(d);
    }
}

#pragma dont_inline off
/* fn_1_9A28 0x9A28: hand */
void fn_1_9A28(M726BOARD *thisP)
{
    s32 i;
    struct M726Obj30_s { u8 pad[0x20]; Vec pos; u8 pad2C[0x64 - 0x2C]; s32 val; u8 pad68[0xA4 - 0x68]; u8 flag; } *pobj;
    M726INTVEC *pv2;
    u8 *item;
    u8 **ref;
    M726INTVEC vec;
    M726INTVEC *pv;
    s32 v;
    void *d;
    u8 **pref;

    pv = &vec;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_2180C(2, &vec);
    for (i = 3; i < 3; i++) {
        pref = (u8 **)vec.data + i;
        ref = pref;
        if ((item = *ref) != 0) {
            item -= 0x10;
        }
        pobj = (void *)item;
        thisP->pos2[i].x = pobj->pos.x;
        ((f32 *)&thisP->pos2[i])[1] = pobj->pos.y;
        ((f32 *)&thisP->pos2[i])[2] = pobj->pos.z;
        thisP->flag2[i] = pobj->flag;
        v = thisP->val2[i]; /* the original copies the slot by value, so this store never reaches this */
        v = pobj->val;
    }
    if (vec.data != 0) {
        d = vec.data;
        OpDelete(d);
    }
}

#pragma dont_inline reset
/* fn_1_9B28 0x9B28: from near 1.00 m774Dll:fn_1_D1C4 */
void fn_1_9B28(OMOBJ *obj)
{
    fn_1_9B60((struct M726Board_s *)obj);
    fn_1_9C60((struct M726Board_s *)obj);
}

#pragma dont_inline off
/* fn_1_9B60 0x9B60: hand */
void fn_1_9B60(M726BOARD *thisP)
{
    struct M726PlayerSrc_s {
        /* 0x00 */ u8 pad0[0x18];
        /* 0x18 */ s32 id;
        /* 0x1C */ u8 pad1C[0x2C - 0x1C];
        /* 0x2C */ Vec pos;
        /* 0x38 */ u8 pad38[4];
        /* 0x3C */ f32 rot;
        /* 0x40 */ u8 pad40[4];
        /* 0x44 */ u8 flag;
    } *item;
    s32 i;
    M726INTVEC *pv2;
    struct M726PlayerSrc_s **ref;
    M726INTVEC vec;
    M726INTVEC *pv;
    void *d;
    struct M726PlayerSrc_s **pref;
    u8 f;

    pv = &vec;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_2180C(1, &vec);
    for (i = 0; i < 4; i++) {
        pref = (struct M726PlayerSrc_s **)vec.data + i;
        ref = pref;
        item = *ref;
        ((f32 *)&thisP->pos[i])[0] = item->pos.x;
        ((f32 *)&thisP->pos[i])[1] = item->pos.y;
        ((f32 *)&thisP->pos[i])[2] = item->pos.z;
        thisP->rot[i] = item->rot;
        thisP->id[i] = item->id;
        f = item->flag;
        thisP->flag[i] = f;
    }
    if (vec.data != 0) {
        d = vec.data;
        OpDelete(d);
    }
}

#pragma dont_inline off
/* fn_1_9C60 0x9C60: hand */
void fn_1_9C60(M726BOARD *thisP)
{
    s32 i;
    struct M726Obj30b_s { u8 pad[0x20]; Vec pos; u8 pad2C[0x64 - 0x2C]; s32 val; u8 pad68[0xA4 - 0x68]; u8 flag; } *pobj;
    M726INTVEC *pv2;
    u8 *item;
    u8 **ref;
    M726INTVEC vec;
    M726INTVEC *pv;
    s32 v;
    void *d;
    u8 **pref;

    pv = &vec;
    pv2 = pv;
    pv2->unk0 = 0;
    pv2->count = 0;
    pv2->data = 0;
    fn_1_2180C(2, &vec);
    for (i = 0; i < 3; i++) {
        pref = (u8 **)vec.data + i;
        ref = pref;
        if ((item = *ref) != 0) {
            item -= 0x10;
        }
        pobj = (void *)item;
        thisP->pos2[i].x = pobj->pos.x;
        ((f32 *)&thisP->pos2[i])[1] = pobj->pos.y;
        ((f32 *)&thisP->pos2[i])[2] = pobj->pos.z;
        thisP->flag2[i] = pobj->flag;
        v = thisP->val2[i]; /* the original copies the slot by value, so this store never reaches this */
        v = pobj->val;
    }
    if (vec.data != 0) {
        d = vec.data;
        OpDelete(d);
    }
}

#pragma dont_inline off
/* fn_1_9D60 0x9D60: hand */
s32 fn_1_9D60(void *thisP, s32 id)
{
    s32 i;

    for (i = 0; i < 4; i++) {
        if (((M726BOARD *)thisP)->id[i] == id) {
            break;
        }
    }
    return i;
}

#pragma dont_inline reset
/* fn_1_9DA0 0x9DA0: from near 1.00 m784DLL:fn_1_55A8 */
/* Game data destructor (trivial variant): clears the singleton. */
M726GAMEDATA *fn_1_9DA0(M726GAMEDATA *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_0 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

typedef struct M726Seg_s {
    /* 0x00 */ Vec a;
    /* 0x0C */ Vec b;
} M726SEG;

extern u8 lbl_1_data_24C[];
extern u8 lbl_1_data_49C[];
extern u8 lbl_1_data_420[];
extern u8 lbl_1_data_42C[];
extern u8 lbl_1_data_438[];
extern const GXColor lbl_1_rodata_804;
extern const Vec lbl_1_rodata_808;
extern const Vec lbl_1_rodata_7F8;

#pragma dont_inline off
/* fn_1_9DFC 0x9DFC: hand */
/* Stage light object ctor (singleton bss_10): point light, two message handlers, then a 16-point ring of segments. */
static inline s32 *M726IntVecAt(M726INTVEC *v, s32 no)
{
    return fn_1_442C(v, no);
}

static inline s32 M726IntVecGet(M726INTVEC *v, s32 no)
{
    return *M726IntVecAt(v, no);
}

/* The light object's segment vector (at +0x58): data pointer reference and end(). */
static inline M726SEG **M726LightSegData(void *light)
{
    return (M726SEG **)((u8 *)light + 0x60);
}

static inline M726SEG *M726LightSegEnd(void *light)
{
    return *M726LightSegData(light) + M726F(light, 0x5C, s32);
}

/* Object with a hook base (fn_1_20BC0 + fn_1_23154): the two vtable slots the base constructor fills. */
typedef struct M726HookObj_s {
    /* 0x00 */ M726OBJ base;
    /* 0x10 */ void *hook;
    /* 0x14 */ void *vtbl2;
} M726HOOKOBJ;

void *fn_1_9DFC(void *thisP)
{
    M726SEG seg;
    Vec aim;
    Vec t;
    M726BOUND bd1;
    M726PTMF x1;
    M726PTMF a1;
    M726BOUND bd2;
    M726PTMF x2;
    M726PTMF a2;
    M726DELEGATE dl;
    M726PTMF c1;
    M726PTMF c2;
    GXColor col;
    M726HOOKOBJ *b;
    M726VEC *v;
    s32 i;
    void *p;
    M726BOUND *p12;
    M726BOUND *p22;
    M726GAMELIGHTS *g;
    M726VEC *v0;
    M726PTMF *px1;
    M726BOUND *p21;
    M726BOUND *p31;
    M726PTMF *px2;
    M726BOUND *p2b;
    M726BOUND *p32;
    f32 ang;
    f32 step;
    f64 px;
    f64 py;
    f64 pz;

    b = thisP;
    fn_1_20BC0(&b->base, 0);
    fn_1_23154((struct M726Hook_s *)&b->hook);
    b->base.vtbl = (void **)lbl_1_data_24C;
    b->vtbl2 = lbl_1_data_24C + 0x10;
    p = (u8 *)thisP + 0x18;
    if (p != 0) {
        p = (u8 *)p - 0x18;
    }
    lbl_1_bss_10 = p;
    M726F(thisP, 0x8, void *) = lbl_1_data_49C;
    M726F(thisP, 0x14, void *) = lbl_1_data_49C + 0x10;
    M726F(thisP, 0x40, u8) = 1;
    M726F(thisP, 0x54, u8) = 0;
    v0 = (M726VEC *)((u8 *)thisP + 0x58);
    v = v0;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    fn_1_1FEF0((M726BCAST *)((u8 *)thisP + 0x70), 0);
    fn_1_1FEF0((M726BCAST *)((u8 *)thisP + 0x78), 1);
    col = lbl_1_rodata_804;
    aim = lbl_1_rodata_808;
    M726F(thisP, 0x1C, f32) = 0.0f;
    M726F(thisP, 0x20, f32) = 0.0f;
    M726F(thisP, 0x24, f32) = 0.0f;
    M726F(thisP, 0x48, f32) = 0.0f;
    M726F(thisP, 0x4C, f32) = 0.0f;
    M726F(thisP, 0x50, f32) = 0.0f;
    M726F(thisP, 0x18, s16) = Hu3DGLightCreateV(&M726F(thisP, 0x1C, HuVecF), &aim, &col);
    Hu3DGLightPointSet(M726F(thisP, 0x18, s16), 100.0f, 0.6f, 3);
    Hu3DGLightPosAimSetV(M726F(thisP, 0x18, s16), &M726F(thisP, 0x1C, HuVecF), &aim);
    Hu3DGLightStaticSet(M726F(thisP, 0x18, s16), 1);
    a1 = *(M726PTMF *)lbl_1_data_420;
    c1 = a1;
    x1 = c1;
    px1 = &x1;
    (void)px1; // MATCH HACK
    bd1.mfn = x1;
    p12 = &bd1;
    (void)p12; // MATCH HACK
    (void)p12; // MATCH HACK
    bd1.obj = thisP;
    p21 = &bd1;
    (void)p21; // MATCH HACK
    p31 = &bd1;
    fn_1_BC08((u8 *)thisP + 0x70, p31, 5);
    a2 = *(M726PTMF *)lbl_1_data_42C;
    c2 = a2;
    x2 = c2;
    px2 = &x2;
    (void)px2; // MATCH HACK
    bd2.mfn = x2;
    p22 = &bd2;
    (void)p22; // MATCH HACK
    (void)p22; // MATCH HACK
    bd2.obj = thisP;
    p2b = &bd2;
    (void)p2b; // MATCH HACK
    p32 = &bd2;
    fn_1_BC08((u8 *)thisP + 0x70, p32, 2);
    M726F(thisP, 0x30, f32) = 0.0f;
    M726F(thisP, 0x34, s32) = 0;
    M726F(thisP, 0x38, s32) = 0;
    M726F(thisP, 0x28, f32) = 0.0f;
    t = lbl_1_rodata_7F8;
    M726F(thisP, 0x2C, f32) = fn_1_118(&t) - 90.0f;
    g = M726GameGet();
    M726F(thisP, 0x44, s32) = M726IntVecGet((M726INTVEC *)((u8 *)g + 0xC), 5);
    fn_1_BA30((M726VEC *)((u8 *)thisP + 0x58));
    seg.b.x = 0.0f;
    seg.b.y = 0.0f;
    seg.b.z = 0.0f;
    seg.a.x = seg.b.x;
    seg.a.y = seg.b.y;
    seg.a.z = seg.b.z;
    fn_1_B30C((M726VEC *)((u8 *)thisP + 0x58), M726LightSegEnd(thisP), 1, &seg);
    step = 12.0f;
    for (i = 0; i < 16; i++) {
        ang = 3.141592653589793 * (step * i) / 180.0;
        pz = 200.0 + 100.0 * sin(ang);
        py = 100.0 * (0.7f * sin(ang));
        px = 100.0 * (1.4f * cos(ang));
        seg.b.x = px;
        seg.b.y = py;
        seg.b.z = pz;
        seg.a.x = seg.b.x;
        seg.a.y = seg.b.y;
        seg.a.z = seg.b.z;
        fn_1_B30C((M726VEC *)((u8 *)thisP + 0x58), M726LightSegEnd(thisP), 1, &seg);
    }
    fn_1_250D0((M726MODELREC *)((u8 *)thisP + 0x10), 7);
    dl = *(M726DELEGATE *)lbl_1_data_438;
    M726F(thisP, 0x64, M726DELEGATE) = dl;
    return thisP;
}

#pragma dont_inline off
/* fn_1_A3FC 0xA3FC: from near 1.00 m784DLL:fn_1_15908 */
void *fn_1_A3FC(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_BA8C(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline off
/* fn_1_A45C 0xA45C: from near 1.00 m784DLL:fn_1_15968 */
void *fn_1_A45C(void *p, s16 del)
{
    if (p != 0) {
        fn_1_BA8C(p, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline off
/* fn_1_A4B4 0xA4B4: hand */
void *fn_1_A4B4(void *thisP, s16 del)
{
    if (thisP != 0) {
        M726F(thisP, 0x8, void *) = lbl_1_data_49C;
        M726F(thisP, 0x14, void *) = lbl_1_data_49C + 0x10;
        fn_1_BA30((M726VEC *)((u8 *)thisP + 0x58));
        Hu3DGLightKill(M726F(thisP, 0x18, s16));
        fn_1_1FF84((M726BCAST *)((u8 *)thisP + 0x78), -1);
        fn_1_1FF84((M726BCAST *)((u8 *)thisP + 0x70), -1);
        if ((u8 *)thisP + 0x58 != 0) {
            if ((u8 *)thisP + 0x58 != 0) {
                fn_1_BA8C((M726VEC *)((u8 *)thisP + 0x58), 0);
            }
        }
        if ((u8 *)thisP + 0x18 != 0) {
            lbl_1_bss_10 = 0;
        }
        if (thisP != 0) {
            M726F(thisP, 0x8, void *) = &lbl_1_data_24C;
            M726F(thisP, 0x14, void *) = (u8 *)&lbl_1_data_24C + 0x10;
            fn_1_231A8((u8 *)thisP + 0x10, 0);
            fn_1_20C9C(thisP, 0);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

extern Vec lbl_1_rodata_860;
extern Vec lbl_1_data_444;
extern f32 lbl_1_rodata_814;
extern f32 lbl_1_rodata_878;
extern f32 lbl_1_rodata_87C;
extern f32 lbl_1_rodata_880;
extern f32 lbl_1_rodata_898;
extern f32 lbl_1_rodata_89C;
extern f64 lbl_1_rodata_888;
extern f64 lbl_1_rodata_890;

#pragma dont_inline off
/* fn_1_A5C0 0xA5C0: hand */
extern Vec lbl_1_rodata_86C;
#pragma cplusplus on
extern "C" void fn_1_A5C0(u8 *self)
{
    Vec b;
    Vec a;
    Vec c;
    Vec tmp;
    MGACTOR_COLMAP_POLY poly;
    Mtx rotYb;
    Mtx trans;
    Mtx rotY;
    Mtx rotX;
    s32 i;
    u8 *e;
    u8 *e2;
    double px;
    double pz;

    if (self[0x40] != 0) {
        if (fn_1_16D20((M726DELEGATE *)(self + 0x64)) != 0) {
            (((M726Cls *)self)->*M726F(self, 0x64, M726PMF0))();
        }
        a = lbl_1_rodata_860;
        pz = M726F(self, 0x24, f32);
        px = M726F(self, 0x1C, f32);
        b.x = px;
        b.y = lbl_1_rodata_878;
        b.z = pz;
        PSMTXRotRad(rotYb, 'y', lbl_1_rodata_87C * M726F(self, 0x28, f32));
        PSMTXMultVec(rotYb, &a, &a);
        PSVECAdd(&b, &a, &b);
        Hu3DGLightPosSetV(M726F(self, 0x18, s16), &b, &lbl_1_data_444);
        c = lbl_1_rodata_86C;
        if (M726F(self, 0x48, f32) > lbl_1_rodata_880) {
            M726F(self, 0x48, f32) = lbl_1_rodata_814;
        } else {
            M726F(self, 0x48, f32) = M726F(self, 0x48, f32) + lbl_1_rodata_888;
        }
        if (M726F(self, 0x4C, f32) > lbl_1_rodata_880) {
            M726F(self, 0x4C, f32) = lbl_1_rodata_814;
        } else {
            M726F(self, 0x4C, f32) = M726F(self, 0x4C, f32) + lbl_1_rodata_890;
        }
        for (i = 0; i < 17; i++) {
            e2 = (u8 *)fn_1_B294((M726INTVEC *)(self + 0x58), i);
            e = e2;
            PSMTXTrans(trans, lbl_1_rodata_814, lbl_1_rodata_898, lbl_1_rodata_89C);
            PSMTXRotRad(rotY, 'x', lbl_1_rodata_87C * M726F(self, 0x2C, f32));
            PSMTXRotRad(rotX, 'y', lbl_1_rodata_87C * M726F(self, 0x28, f32));
            PSMTXConcat(trans, rotY, rotY);
            PSMTXConcat(rotX, rotY, rotY);
            PSMTXMultVec(rotY, (Vec *)(e + 0xC), (Vec *)e);
            PSVECAdd((Vec *)e, &M726F(self, 0x1C, Vec), &tmp);
            if (MgActorColMapPolyGet(&M726F(self, 0x1C, Vec), &tmp, 2, &poly) == 1 && self[0x54] == 1) {
                tmp.x = poly.pos.x;
                tmp.y = poly.pos.y;
                tmp.z = poly.pos.z;
                PSVECSubtract(&tmp, &M726F(self, 0x1C, Vec), (Vec *)e);
            }
        }
        M726F(self, 0x38, s32)++;
    }
}
#pragma cplusplus reset

extern f32 lbl_1_rodata_8A0;
extern f32 lbl_1_rodata_8A4;

#pragma dont_inline off
/* fn_1_A8C8 0xA8C8: hand */
/* Fan of 17 vertices drawn with direct FIFO writes: a textured, colored sprite fan at the object position. */
typedef struct M726TrailPt_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec vel;
} M726TRAILPT;
void fn_1_A8C8(void *thisP, Mtx mtx)
{
    M726TIMER *t;
    M726TIMER *t2;
    M726TIMER *t3;
    Mtx tm;
    Mtx m;
    M726TRAILPT cur;
    M726TRAILPT *pp;
    s32 i;

    if (M726F(thisP, 0x40, u8) != 0) {
        t = lbl_1_bss_14;
        t2 = t;
        t3 = t2;
        GXSetNumChans(1);
        GXSetChanCtrl(GX_COLOR0A0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, 0, GX_DF_NONE, GX_AF_NONE);
        HuSprTexLoad(M726F(thisP, 0x44, ANIMDATA *), 0, 0, GX_REPEAT, GX_REPEAT, GX_LINEAR);
        GXSetNumTexGens(1);
        PSMTXTrans(tm, M726F(thisP, 0x48, f32), M726F(thisP, 0x4C, f32), M726F(thisP, 0x50, f32));
        GXLoadTexMtxImm(tm, GX_TEXMTX1, GX_MTX2x4);
        GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
        GXSetNumTevStages(1);
        GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0A0);
        GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_RASC);
        GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_TEXA, GX_CA_RASA, GX_CA_ZERO);
        GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
        GXSetCullMode(GX_CULL_BACK);
        GXSetColorUpdate(GX_TRUE);
        GXSetAlphaUpdate(GX_FALSE);
        GXSetZCompLoc(GX_TRUE);
        GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
        GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
        GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
        GXClearVtxDesc();
        GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
        GXSetVtxDesc(GX_VA_CLR0, GX_DIRECT);
        GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_CLR0, GX_CLR_RGBA, GX_RGBA8, 0);
        GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
        PSMTXTrans(m, M726F(thisP, 0x1C, f32), M726F(thisP, 0x20, f32), M726F(thisP, 0x24, f32));
        PSMTXConcat(mtx, m, m);
        GXLoadPosMtxImm(m, 0);
        GXBegin(GX_TRIANGLEFAN, GX_VTXFMT0, 17);
        for (i = 0; i < 17; i++) {
            pp = (M726TRAILPT *)fn_1_B9B8((M726INTVEC *)((u8 *)thisP + 0x58), i);
            cur = *pp;
            GXPosition3f32(cur.pos.x, cur.pos.y, cur.pos.z);
            if (i == 0) {
                GXColor4u8(0xFF, 0xFF, 0xC4, 0xFF);
                GXTexCoord2f32(0.0f, 0.0f);
            } else {
                GXColor4u8(0xE0, 0xE0, 0x80, 0x00);
                GXTexCoord2f32(0.0125f * i, 0.2f);
            }
        }
    }
}

#pragma dont_inline off
/* fn_1_ACB4 0xACB4: hand */
void fn_1_ACB4(void *thisP)
{
    M726F(thisP, 0x54, u8) = 1;
    fn_1_250D0((M726MODELREC *)((u8 *)thisP + 0x10), 2);
}

#pragma dont_inline off
/* fn_1_ACF0 0xACF0: hand */
void fn_1_ACF0(void *thisP)
{
    M726DELEGATE cb;

    Hu3DGLightKill(M726F(thisP, 0x18, s16));
    cb = *(M726DELEGATE *)lbl_1_data_450;
    M726F(thisP, 0x64, M726DELEGATE) = cb;
    fn_1_250D0((M726MODELREC *)((u8 *)thisP + 0x10), 7);
}

#pragma dont_inline on
/* fn_1_AD64 0xAD64: hand */
void fn_1_AD64(void)
{
}

#pragma dont_inline on
/* fn_1_AD68 0xAD68: hand */
void fn_1_AD68(void)
{
}

#pragma dont_inline off
/* fn_1_AD6C 0xAD6C: hand */
/* Segment chain (fn_1_A5C0): anchor position at 0x1C, segment vector at 0x58. */
struct M726Chain_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ Vec pos;
    /* 0x28 */ u8 pad28[0x58 - 0x28];
    /* 0x58 */ M726INTVEC segs;
};

void fn_1_AD6C(Vec *out, struct M726Chain_s *src, s32 idx)
{
    Vec *p;
    Vec *t;

    if (idx > 0x10 || idx < 0) {
        *out = src->pos;
    } else {
        t = (Vec *)fn_1_B294(&src->segs, idx);
        p = t;
        *out = *p;
    }
}

#pragma dont_inline off
/* fn_1_ADFC 0xADFC: hand */
void *fn_1_ADFC(void *thisP)
{
    Vec dir;
    M726BOUND bd;
    M726PTMF c;
    M726PTMF a;
    M726DELEGATE cb;
    M726PTMF b;
    GXColor col;
    M726BOUND *p1;
    M726PTMF *pc;
    M726BOUND *p2;
    M726BOUND *p3;

    fn_1_20BC0(thisP, 0);
    M726F(thisP, 0x8, void *) = lbl_1_data_48C;
    fn_1_1FEF0((M726BCAST *)((u8 *)thisP + 0x34), 0);
    col = lbl_1_rodata_8A8;
    dir = lbl_1_rodata_8AC;
    M726F(thisP, 0x14, f32) = 0.0f;
    M726F(thisP, 0x18, f32) = 200.0f;
    M726F(thisP, 0x1C, f32) = 1200.0f;
    M726F(thisP, 0x20, f32) = 1.0f;
    M726F(thisP, 0x24, s32) = 0;
    M726F(thisP, 0x10, s16) = Hu3DGLightCreateV(&M726F(thisP, 0x14, HuVecF), (HuVecF *)&dir, &col);
    Hu3DGLightPointSet(M726F(thisP, 0x10, s16), 500.0f, M726F(thisP, 0x20, f32), 2);
    Hu3DGLightPosAimSetV(M726F(thisP, 0x10, s16), &M726F(thisP, 0x14, HuVecF), (HuVecF *)&dir);
    Hu3DGLightStaticSet(M726F(thisP, 0x10, s16), 1);
    a = *(M726PTMF *)lbl_1_data_45C;
    b = a;
    c = b;
    pc = &c;
    (void)pc; // MATCH HACK
    bd.mfn = c;
    p1 = &bd;
    (void)p1; // MATCH HACK
    bd.obj = thisP;
    p2 = &bd;
    (void)p2; // MATCH HACK
    p3 = &bd;
    fn_1_BCB8((u8 *)thisP + 0x34, p3, 0);
    cb = *(M726DELEGATE *)lbl_1_data_468;
    M726F(thisP, 0x28, M726DELEGATE) = cb;
    return thisP;
}

#pragma dont_inline off
/* fn_1_AFF4 0xAFF4: hand */
void *fn_1_AFF4(void *thisP, s16 del)
{
    if (thisP != 0) {
        M726F(thisP, 0x8, void *) = lbl_1_data_48C;
        Hu3DGLightKill(M726F(thisP, 0x10, s16));
        fn_1_1FF84((M726BCAST *)((u8 *)thisP + 0x34), -1);
        fn_1_20C9C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_B06C 0xB06C: hand */
#pragma cplusplus on
extern "C" void fn_1_B06C(void *self)
{
    M726ObjV *p;

    if (fn_1_16D20(&M726F(self, 0x28, M726DELEGATE)) != 0) {
        (((M726Cls *)self)->*M726F(self, 0x28, M726PMF0))();
    }
    if (M726F(self, 0x20, f32) > 0.0f) {
        Hu3DGLightPointSet(M726F(self, 0x10, s16), 500.0f, M726F(self, 0x20, f32), GX_DA_MEDIUM);
        M726F(self, 0x24, s32) += 1;
    } else {
        p = (M726ObjV *)self;
        if (p != 0) {
            p = p->vdtor(1);
        }
    }
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_B128 0xB128: hand */
void fn_1_B128(void)
{
}

#pragma dont_inline off
/* fn_1_B12C 0xB12C: hand */
void fn_1_B12C(void *thisP)
{
    M726DELEGATE cb;

    if (!((f32)M726F(thisP, 0x24, s32) <= 180.0f)) {
        M726F(thisP, 0x20, f32) = M726F(thisP, 0x20, f32) - 0.05;
        if (!(M726F(thisP, 0x20, f32) > 0.0f)) {
            M726F(thisP, 0x20, f32) = 0.0f;
            cb = *(M726DELEGATE *)lbl_1_data_474;
            M726F(thisP, 0x28, M726DELEGATE) = cb;
        }
    }
}

#pragma dont_inline off
/* fn_1_B1F4 0xB1F4: from near 1.00 m784DLL:fn_1_1824 */
/* Sets the state delegate (lbl_1_data_480 is the no-op state). */
void fn_1_B1F4(M726VIEW *thisP)
{
    M726_SET_CB(M726F(thisP, 0x28, M726DELEGATE), lbl_1_data_480);
}

#pragma dont_inline reset
/* fn_1_B238 0xB238: from near 1.00 m784DLL:fn_1_BBB0 */
/* Timer base release: clears the singleton. */
M726TIMER *fn_1_B238(M726TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_10 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_B294 0xB294: from near 0.97 m784DLL:fn_1_6C50 */
s32 *fn_1_B294(M726INTVEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        s32 **dp = &thisP->data;

        return (s32 *)((u8 *)*dp + idx * 0x18);
    }
}

#pragma dont_inline on
/* fn_1_B30C 0xB30C: from near 0.90 m784DLL:fn_1_1348C */
/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
/* Wall segment (0x18): two points. */

/* vector<M726SEG>::insert(pos, n, value), ported from m749DLL fn_1_7C60. */
void fn_1_B30C(M726VEC *v, M726SEG *pos, u32 n, M726SEG *volatile val)
{
    struct {
        s32 unk0;
        s32 count;
        void *data;
    } tmp;
    M726SEG *volatile pp;
    u32 volatile newCount;
    M726SEG *volatile eb8;
    M726SEG *volatile b1;
    M726SEG *volatile b2;
    M726SEG *volatile b3;
    u32 volatile k;
    M726VEC *volatile owner;
    void *volatile thisp;
    void *volatile n9c;
    void *volatile n98;
    M726SEG *volatile b4;
    M726SEG *volatile b5;
    M726SEG *volatile b6;
    M726SEG *volatile it88;
    M726SEG *volatile it84;
    M726SEG *volatile e84;
    M726SEG *volatile it80;
    M726SEG *volatile b7c;
    void *volatile d78;
    M726SEG *volatile s;
    void *volatile s74;
    s32 volatile s70;
    M726SEG *volatile dd6c;
    s32 volatile s68;
    M726VEC *volatile v64;
    u32 volatile m60;
    u32 volatile m5c;
    u32 volatile m58;
    M726VEC *volatile v54;
    u32 volatile cap50;
    M726SEG **volatile p4c;
    M726SEG *volatile p48;
    M726SEG *volatile a44;
    M726SEG *volatile a40;
    M726SEG *volatile a3c;
    M726VEC *volatile o38;
    M726VEC *volatile v34;
    M726VEC *volatile v30;
    u32 volatile c2c;
    s32 *volatile p28;
    M726SEG **volatile pd24;
    M726SEG *volatile t20;
    M726SEG **volatile pd1c;
    M726SEG *volatile t18;
    M726SEG *volatile a14;
    M726SEG *volatile a10;
    M726SEG *volatile a0c;
    u32 maxn;
    M726SEG *vl;
    M726SEG *src;
    M726SEG *end;
    M726SEG *dst;
    u32 cap;
    M726SEG *p;
    M726SEG *pf;
    s32 after;
    M726SEG *d;
    M726SEG *q;
    M726SEG *q2;

    if (n == 0) {
        return;
    }
    v64 = v;
    m60 = 0xAAAAAAA;
    m5c = m60;
    m58 = m5c;
    maxn = m58;
    if (n > maxn || (u32)v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_4DE);
        fn_800F6464();
    }
    v54 = v;
    cap50 = v54->unk0;
    if ((u32)v->count + n <= cap50) {
        p4c = (M726SEG **)&v->data;
        p48 = *p4c + v->count;
        end = p48;
        after = end - pos;
        vl = val;
        if (n > (u32)after) {
            p = end;
            while (n > (u32)after) {
                a44 = p;
                (b1 = a44) != 0 ? (void)(*b1 = *val) : (void)0;
                p++;
                n--;
                v->count++;
            }
            q = pos;
            while (q < end) {
                a40 = p;
                (b2 = a40) != 0 ? (void)(*b2 = *q) : (void)0;
                q++;
                p++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pp = end;
            while (q2 < end) {
                a3c = pp;
                (b3 = a3c) != 0 ? (void)(*b3 = *q2) : (void)0;
                q2++;
                pp++;
                v->count++;
            }
            if (end - (after - n) <= vl && vl < end) {
                vl += n;
            }
            it84 = end;
            it88 = pos + (after - n);
            while (it88 > pos) {
                s = it88 = it88 - 1;
                it84 = d = it84 - 1;
                d->a = s->a;
                d->b = s->b;
            }
        }
        k = n;
        pf = pos;
        while (k != 0) {
            pf->a = vl->a;
            pf->b = vl->b;
            pf++;
            k--;
        }
    } else {
        o38 = v;
        owner = o38;
        tmp.unk0 = 0;
        tmp.count = 0;
        tmp.data = NULL;
        newCount = v->count + n;
        v34 = v;
        if ((u32)v34->unk0 != 0) {
            v30 = v;
            c2c = v30->unk0;
        } else {
            c2c = 1;
        }
        cap = c2c;
        while (newCount > cap) {
            if (cap < maxn / 2) {
                cap = cap * 2;
            } else {
                cap = maxn;
            }
        }
        thisp = &tmp;
        n98 = OpNew(cap * 0x18);
        if (n98 == 0) {
            fprintf(&__files[2], lbl_1_data_4FB);
            fn_800F6464();
        }
        n9c = n98;
        tmp.data = n9c;
        p28 = &tmp.unk0;
        *p28 = cap;
        dst = tmp.data;
        pd24 = (M726SEG **)&v->data;
        t20 = *pd24;
        src = t20;
        pd1c = (M726SEG **)&v->data;
        t18 = *pd1c + v->count;
        eb8 = t18;
        while (src < pos) {
            a14 = dst;
            (b4 = a14) != 0 ? (void)(*b4 = *src) : (void)0;
            src++;
            dst++;
            tmp.count++;
        }
        while (n != 0) {
            a10 = dst;
            (b5 = a10) != 0 ? (void)(*b5 = *val) : (void)0;
            dst++;
            n--;
            tmp.count++;
        }
        while (src < eb8) {
            a0c = dst;
            (b6 = a0c) != 0 ? (void)(*b6 = *src) : (void)0;
            src++;
            dst++;
            tmp.count++;
        }
        if ((M726VEC *)&tmp != v) {
            s68 = tmp.unk0;
            tmp.unk0 = v->unk0;
            v->unk0 = s68;
            s74 = tmp.data;
            tmp.data = v->data;
            v->data = s74;
            s70 = tmp.count;
            tmp.count = v->count;
            v->count = s70;
        }
        it80 = tmp.data;
        e84 = it80 + tmp.count;
        while (e84 > it80) {
            dd6c = e84 = e84 - 1;
            (void)dd6c; /* MATCH HACK */
        }
        tmp.count = 0;
        if (tmp.data != 0) {
            b7c = tmp.data;
            OpDelete(b7c);
        }
    }
}

#pragma dont_inline reset
/* fn_1_B9B8 0xB9B8: from near 0.97 m784DLL:fn_1_6C50 */
s32 *fn_1_B9B8(M726INTVEC *thisP, u32 idx)
{
    if (idx >= thisP->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        s32 **dp = &thisP->data;

        return (s32 *)((u8 *)*dp + idx * 24);
    }
}

#pragma dont_inline off
/* fn_1_BA30 0xBA30: from near 1.00 m784DLL:fn_1_13CA4 */
/* vector<Vec>::clear (Vec has no destructor). */
#pragma cplusplus on
namespace std {
namespace __fn_1_BA30 {
extern "C" void fn_1_BA30(__vector<__words<6> > *self)
{
    __words<6> *first = self->storage_ref();
    __words<6> *last = first + self->size_;
    while (last > first) {
        self->allocator_ref().destroy(--last);
    }
    self->size_ = 0;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_BA8C 0xBA8C: from near 1.00 m784DLL:fn_1_13D00 */
/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_BA8C {
extern "C" __vector<__words<6> > *fn_1_BA8C(__vector<__words<6> > *self, s16 flags)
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

#pragma dont_inline off
/* fn_1_BB30 0xBB30: hand */
void *fn_1_BB30(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_518;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_214;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_BB9C 0xBB9C: hand */
void *fn_1_BB9C(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_528;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_214;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_BC08 0xBC08: hand */
void fn_1_BC08(void *bc, M726BOUND *bound, s32 key)
{
    M726FUNCTOR *f = OpNew(0x14);
    M726FUNCTOR *a;
    M726FUNCTOR *b;

    if (f != 0) {
        a = f;
        a->vtbl = &lbl_1_data_214;
        a->vtbl = lbl_1_data_528;
        a->bound.mfn = bound->mfn;
        a->bound.obj = bound->obj;
        b = a;
        f = b;
    }
    fn_1_200C4(bc, f, key);
}

#pragma dont_inline off
/* fn_1_BCB8 0xBCB8: hand */
void fn_1_BCB8(void *bc, M726BOUND *bound, s32 key)
{
    M726FUNCTOR *f = OpNew(0x14);
    M726FUNCTOR *a;
    M726FUNCTOR *b;

    if (f != 0) {
        a = f;
        a->vtbl = &lbl_1_data_214;
        a->vtbl = lbl_1_data_518;
        a->bound.mfn = bound->mfn;
        a->bound.obj = bound->obj;
        b = a;
        f = b;
    }
    fn_1_200C4(bc, f, key);
}

#pragma dont_inline on
/* fn_1_BD68 0xBD68: from near 1.00 m782DLL:fn_1_8AEC */
void fn_1_BD68(register M726FUNCTOR *fp, register void *ap)
{
    register M726FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl __ptmf_scall
        nop
    }
}

#pragma dont_inline on
/* fn_1_BDB4 0xBDB4: from near 1.00 m782DLL:fn_1_8AEC */
void fn_1_BDB4(register M726FUNCTOR *fp, register void *ap)
{
    register M726FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl __ptmf_scall
        nop
    }
}

#pragma dont_inline on
/* fn_1_BE00 0xBE00: hand */
asm void fn_1_BE00(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A8C8
}

#pragma dont_inline on
/* fn_1_BE08 0xBE08: hand */
asm void fn_1_BE08(void)
{
    nofralloc
    subi r3, r3, 0x10
    b fn_1_A4B4
}

#pragma dont_inline off
/* ObjectSetup 0xBE10: hand */
void ObjectSetup(void)
{
    M726GAMEOBJ *game = OpNew(0x378);
    M726GAMEOBJ *g2;

    if (game != 0) {
        game = fn_1_6914(game);
    }
    g2 = game;
    GameShell_StartActor((GAMESHELL *)g2);
}

#pragma dont_inline reset
/* fn_1_BE68 0xBE68: from near 1.00 m784DLL:fn_1_6FA8 */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_BE68(void)
{
    lbl_1_bss_30 = SecToFrames(2);
    lbl_1_bss_34 = (s32)SecToFramesF(3.5);
    lbl_1_bss_38 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline off
/* fn_1_BEE8 0xBEE8: hand */
void *fn_1_BEE8(void *thisP)
{
    M726BOUND bd;
    M726PTMF c;
    M726PTMF a;
    M726DELEGATE cb;
    M726PTMF b;
    s16 mot;
    M726BOUND *p1;
    M726PTMF *pc;
    M726BOUND *p2;
    M726BOUND *p3;

    fn_1_20BC0(thisP, 4);
    M726F(thisP, 0x8, void *) = lbl_1_data_55C;
    fn_1_1A80C((u8 *)thisP + 0xB8);
    fn_1_1FEF0((M726BCAST *)((u8 *)thisP + 0xE0), 0);
    a = *(M726PTMF *)lbl_1_data_538;
    b = a;
    c = b;
    pc = &c;
    (void)pc; // MATCH HACK
    bd.mfn = c;
    p1 = &bd;
    (void)p1; // MATCH HACK
    bd.obj = thisP;
    p2 = &bd;
    (void)p2; // MATCH HACK
    p3 = &bd;
    fn_1_C4D0((u8 *)thisP + 0xE0, p3, 5);
    Hu3DCameraCreate(1);
    Hu3DCameraViewportSet(1, 0.0f, 0.0f, 640.0f, 480.0f, 0.0f, 1.0f);
    Hu3DCameraScissorSet(1, 0, 0, 0x280, 0x1E0);
    mot = Hu3DMotionCreate(HuDataSelHeapReadNum(0x680004, 0x10000000, 2));
    M726F(thisP, 0x14, s32) = Hu3DModelCameraCreate(mot, 1);
    Hu3DCameraMotionStart(M726F(thisP, 0x14, s32), 1);
    M726F(thisP, 0x10, s32) = mot;
    fn_1_183CC((u8 *)thisP + 0xB8);
    cb = *(M726DELEGATE *)lbl_1_data_544;
    M726F(thisP, 0xE8, M726DELEGATE) = cb;
    return thisP;
}

#pragma dont_inline off
/* fn_1_C0CC 0xC0CC: hand */
void fn_1_C0CC(register void *thisP)
{
    if (fn_1_16D20((M726DELEGATE *)((u8 *)thisP + 0xE8)) != 0) {
        asm {
            mr r3, thisP
            addi r12, thisP, 0xe8
            bl __ptmf_scall
            nop
        }
    }
}

#pragma dont_inline off
/* fn_1_C114 0xC114: hand */
/* Intro camera object (0xF4, ctor fn_1_BEE8): when the camera motion ends, the live camera is captured into `cur`
   and copied to `saved`. */
typedef struct M726CamView_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} M726CAMVIEW;
typedef struct M726CamState_s {
    /* 0x00 */ M726CAMVIEW view;
    /* 0x24 */ Vec pos;
    /* 0x30 */ Vec target;
    /* 0x3C */ Vec f3C;
    /* 0x48 */ s32 f48;
    /* 0x4C */ u8 f4C;
} M726CAMSTATE;
typedef struct M726IntroCam_s {
    /* 0x00 */ M726OBJ base;
    /* 0x10 */ s32 model;
    /* 0x14 */ s32 motion;
    /* 0x18 */ M726CAMSTATE cur;
    /* 0x68 */ M726CAMSTATE saved;
    /* 0xB8 */ u8 padB8[0x28];
    /* 0xE0 */ M726BCAST bcast;
    /* 0xE8 */ M726DELEGATE cb;
} M726INTROCAM; /* typed view of M726CAMOBJ for the capture state */

void fn_1_C114(M726INTROCAM *thisP)
{
    M726DELEGATE cb;
    M726CAMSTATE *e;
    HU3D_CAMERA *cam;
    Vec *p2;
    Vec *q2;
    Vec *p;
    Vec *p1;
    Vec *q;
    Vec *q1;

    if (Hu3DMotionEndCheck(thisP->motion)) {
        cam = Hu3DCamera;
        e = &thisP->cur;
        e->pos.x = cam->pos.x;
        e->pos.y = cam->pos.y;
        e->pos.z = cam->pos.z;
        p = &e->pos;
        p1 = p;
        p2 = p1;
        e->view.pos.x = p2->x;
        e->view.pos.y = p2->y;
        e->view.pos.z = p2->z;
        e->view.up.x = cam->up.x;
        e->view.up.y = cam->up.y;
        e->view.up.z = cam->up.z;
        e->target.x = cam->target.x;
        e->target.y = cam->target.y;
        e->target.z = cam->target.z;
        q = &e->target;
        q1 = q;
        q2 = q1;
        e->view.target.x = q2->x;
        e->view.target.y = q2->y;
        e->view.target.z = q2->z;
        e->f4C = 0;
        thisP->saved.view = thisP->cur.view;
        thisP->saved.pos = thisP->cur.pos;
        thisP->saved.target = thisP->cur.target;
        thisP->saved.f3C = thisP->cur.f3C;
        thisP->saved.f48 = thisP->cur.f48;
        thisP->saved.f4C = thisP->cur.f4C;
        Hu3DModelKill(thisP->model);
        cb = *(M726DELEGATE *)lbl_1_data_550;
        thisP->cb = cb;
    }
}

#pragma dont_inline off
/* fn_1_C2E0 0xC2E0: hand */
void fn_1_C2E0(M726CAM *cam)
{
    fn_1_18584((u8 *)cam + 0x18, 1);
}

#pragma dont_inline off
/* fn_1_C310 0xC310: hand */
void fn_1_C310(void *thisP)
{
    u8 *p = (u8 *)thisP + 0x18;

    M726F(p, 0x0, f32) = 0.0f;
    M726F(p, 0x4, f32) = 350.0f;
    M726F(p, 0x8, f32) = 800.0f;
    M726F(p, 0x18, f32) = 0.0f;
    M726F(p, 0x1C, f32) = 50.0f;
    M726F(p, 0x20, f32) = 0.0f;
}

#pragma dont_inline on
/* fn_1_C388 0xC388: from near 1.00 m737DLL:fn_1_846C */
/* Move position and target a fraction t toward their goals. */
void fn_1_C388(M726CAMOBJ *thisP, f32 t)
{
    M726CAMENT *e = &thisP->cam;
    Vec *a = &e->a;
    Vec *c = &e->c;

    a->x += t * (e->d.x - a->x);
    a->y += t * (e->d.y - a->y);
    a->z += t * (e->d.z - a->z);
    c->x += t * (e->e.x - c->x);
    c->y += t * (e->e.y - c->y);
    c->z += t * (e->e.z - c->z);
}

#pragma dont_inline off
/* fn_1_C460 0xC460: hand */
void *fn_1_C460(void *thisP, s16 del)
{
    if (thisP != 0) {
        M726F(thisP, 0x8, void *) = lbl_1_data_55C;
        fn_1_1FF84((M726BCAST *)((u8 *)thisP + 0xE0), -1);
        fn_1_20C9C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_C4D0 0xC4D0: hand */
void fn_1_C4D0(void *bc, M726BOUND *bound, s32 key)
{
    M726FUNCTOR *f = OpNew(0x14);
    M726FUNCTOR *a;
    M726FUNCTOR *b;

    if (f != 0) {
        a = f;
        a->vtbl = &lbl_1_data_214;
        a->vtbl = lbl_1_data_56C;
        a->bound.mfn = bound->mfn;
        a->bound.obj = bound->obj;
        b = a;
        f = b;
    }
    fn_1_200C4(bc, f, key);
}

#pragma dont_inline off
/* fn_1_C580 0xC580: hand */
void *fn_1_C580(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_56C;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_214;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_C5EC 0xC5EC: from near 1.00 m782DLL:fn_1_8AEC */
void fn_1_C5EC(register M726FUNCTOR *fp, register void *ap)
{
    register M726FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl __ptmf_scall
        nop
    }
}

#pragma dont_inline off
/* fn_1_C638 0xC638: hand */
void *fn_1_C638(void *thisP, s32 dataNum)
{
    fn_1_24890((M726MODELREC *)thisP, dataNum);
    fn_1_20BC0((M726OBJ *)((u8 *)thisP + 4), 0);
    M726F(thisP, 0x28, void *) = lbl_1_data_580;
    M726F(thisP, 0xC, void *) = lbl_1_data_580 + 8;
    M726F(thisP, 0x20, s32) = 0;
    M726F(thisP, 0x24, u8) = 0;
    M726F(thisP, 0x25, u8) = 0;
    M726F(thisP, 0x14, f32) = 0.0f;
    M726F(thisP, 0x18, f32) = 0.0f;
    M726F(thisP, 0x1C, f32) = 0.0f;
    fn_1_24E5C((M726MODELREC *)thisP, (Vec *)((u8 *)thisP + 0x14));
    fn_1_250D0((M726MODELREC *)thisP, 4);
    return thisP;
}

#pragma dont_inline off
/* fn_1_C6FC 0xC6FC: from near 1.00 m784DLL:fn_1_14644 */
M726MODELREC *fn_1_C6FC(M726MODELREC *r, s16 del)
{
    if (r != 0) {
        if (r != 0) {
            fn_1_24CF4((M726MODELREC *)r, -1);
        }
        if (del > 0) {
            OpDelete(r);
        }
    }
    return r;
}

#pragma dont_inline on
/* fn_1_C75C 0xC75C: twin of m732 fn_1_D57C (dtor of the fn_1_C638 object) */
void *fn_1_C75C(void *thisP, s16 del)
{
    if (thisP != 0) {
        M726F(thisP, 0x28, void *) = lbl_1_data_580;
        M726F(thisP, 0xC, void *) = lbl_1_data_580 + 8;
        fn_1_20C9C((u8 *)thisP + 4, 0);
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_24CF4((M726MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_C7EC 0xC7EC: hand */
void fn_1_C7EC(void *thisP)
{
    M726F(thisP, 0x20, s32) += 1;
    if ((f32)M726F(thisP, 0x20, s32) > 6.0f && M726F(thisP, 0x24, u8) == 0) {
        HuAudFXPlay(0x5BD);
        M726F(thisP, 0x24, u8) = 1;
    }
    if ((f32)M726F(thisP, 0x20, s32) > 195.0f && M726F(thisP, 0x25, u8) == 0) {
        HuAudFXPlay(0x5C0);
        M726F(thisP, 0x25, u8) = 1;
    }
}

#pragma dont_inline off
/* fn_1_C8D0 0xC8D0: hand */
void *fn_1_C8D0(void *thisP, s32 dataNum)
{
    fn_1_24890((M726MODELREC *)thisP, dataNum);
    M726F(thisP, 0x4, f32) = 0.0f;
    M726F(thisP, 0x8, f32) = 0.0f;
    M726F(thisP, 0xC, f32) = 0.0f;
    fn_1_24E5C((M726MODELREC *)thisP, (Vec *)((u8 *)thisP + 4));
    fn_1_250D0((M726MODELREC *)thisP, 4);
    return thisP;
}

#pragma dont_inline off
/* fn_1_C954 0xC954: near 1.00 m784DLL:fn_1_158A0 + */
void *fn_1_C954(void *p, s16 del)
{
    if (((void *)p) != 0) {
        if (((void *)p) != 0) {
            if (((void *)p) != 0) {
                fn_1_24CF4(((void *)p), -1);
            }
        }
        if (del > 0) {
            OpDelete(((void *)p));
        }
    }
    return ((void *)p);
}

#pragma dont_inline on
/* fn_1_C9BC 0xC9BC: hand */
asm void fn_1_C9BC(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_C7EC
}

#pragma dont_inline on
/* fn_1_C9C4 0xC9C4: hand */
asm void fn_1_C9C4(void)
{
    nofralloc
    subi r3, r3, 0x4
    b fn_1_C75C
}

#pragma dont_inline off
/* fn_1_C9CC 0xC9CC: hand */
void *fn_1_C9CC(M726PLAYEROBJ *game, s32 idx)
{
    void *chaser;
    void *runner;
    void *human;

    if (GwPlayerConf[idx].iscom != 0) {
        if (game->kind == 0) {
            chaser = OpNew(0xB8);
            if (chaser != 0) {
                chaser = fn_1_BE8(chaser, game, GwPlayerConf[idx].dif);
            }
            return chaser;
        }
        runner = OpNew(0xE8);
        if (runner != 0) {
            runner = fn_1_1E98(runner, game, GwPlayerConf[idx].dif, idx);
        }
        return runner;
    }
    human = OpNew(0x48);
    if (human != 0) {
        human = fn_1_8E8(human, (struct M726CtrlOwner_s *)game);
    }
    return human;
}

extern u8 lbl_1_data_5A0[];
extern u8 lbl_1_data_5AC[];
extern u8 lbl_1_data_5B8[];
extern u8 lbl_1_data_5C4[];
extern u8 lbl_1_data_5D0[];
extern u8 lbl_1_data_5DC[];
extern u8 lbl_1_data_5E8[];
extern const u8 lbl_1_rodata_B20[];

#define M726_PLAYER_BIND(a, c, x, px, bd, p1, p2, p3, data, key) \
    a = *(M726PTMF *)data;                                         \
    c = a;                                                         \
    x = c;                                                         \
    px = &x;                                                       \
    bd.mfn = x;                                                    \
    p1 = &bd;                                                      \
    (void)p1; /* MATCH HACK */ \
    bd.obj = self;                                                 \
    p2 = &bd;                                                      \
    p3 = &bd;                                                      \
    fn_1_FE94(&self->bcast, p3, key)

#pragma dont_inline off
/* fn_1_CAD4 0xCAD4: hand */
/* Player object ctor: message handlers, controller (pad or COM by GwPlayerConf), MgPlayer, model and start pose. */
#pragma cplusplus on
extern "C" M726PLAYEROBJ *fn_1_CAD4(M726PLAYEROBJ *self, s32 kind, Vec *pos, s32 playerNo)
{
    MGACTOR_PARAM param;
    M726BOUND bd0;
    M726PTMF x0;
    M726PTMF a0;
    M726BOUND bd1;
    M726PTMF x1;
    M726PTMF a1;
    M726BOUND bd2;
    M726PTMF x2;
    M726PTMF a2;
    M726BOUND bd3;
    M726PTMF x3;
    M726PTMF a3;
    M726BOUND bd4;
    M726PTMF x4;
    M726PTMF a4;
    M726BOUND bd5;
    M726PTMF x5;
    M726PTMF a5;
    M726DELEGATE dl;
    M726PTMF c0;
    M726PTMF c1;
    M726PTMF c2;
    M726PTMF c3;
    M726PTMF c4;
    M726PTMF c5;
    M726S16VEC *volatile v0;
    M726PTMF *volatile px0;
    M726BOUND *volatile p10;
    M726BOUND *volatile p20;
    M726BOUND *volatile p30;
    M726PTMF *volatile px1;
    M726BOUND *volatile p11;
    M726BOUND *volatile p21;
    M726BOUND *volatile p31;
    M726PTMF *volatile px2;
    M726BOUND *volatile p12;
    M726BOUND *volatile p22;
    M726BOUND *volatile p32;
    M726PTMF *volatile px3;
    M726BOUND *volatile p13;
    M726BOUND *volatile p23;
    M726BOUND *volatile p33;
    M726PTMF *volatile px4;
    M726BOUND *volatile p14;
    M726BOUND *volatile p24;
    M726BOUND *volatile p34;
    M726PTMF *volatile px5;
    M726BOUND *volatile p15;
    M726BOUND *volatile p25;
    M726BOUND *volatile p35;
    M726MODELREC *volatile r0;
    M726MODELREC *volatile r1;
    M726MODELREC *volatile r2;
    M726MODELREC *volatile r3;
    M726S16VEC *v;
    M726MODELREC *old58;
    s32 pn;
    void *com;
    void *com2;
    u8 *pad;
    M726MODELREC *rec;
    void *fx;
    void *ctrl;
    void *oldCtrl;
    void *oldFx;
    void *c;
    M726MODELREC *rec2;
    void *fx2;

    fn_1_20BC0(&self->base, 1);
    self->base.vtbl = (void **)lbl_1_data_68C;
    self->id = playerNo;
    self->kind = kind;
    self->f20 = 0;
    self->ctrl = 0;
    self->active = 1;
    self->field48 = 0;
    self->f4C = 0;
    self->f50 = 0;
    self->rec = 0;
    self->f68 = 0;
    self->f69 = 0;
    self->f6C = 0.0f;
    self->score = 0;
    self->fx = 0;
    {


        fn_1_1FEF0(&self->bcast, 0);
    }
    self->cb = *(M726DELEGATE *)lbl_1_rodata_B20;
    self->mode = -1;
    v0 = &self->motions;
    v = v0;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    M726_PLAYER_BIND(a0, c0, x0, px0, bd0, p10, p20, p30, lbl_1_data_5A0, 0);
    M726_PLAYER_BIND(a1, c1, x1, px1, bd1, p11, p21, p31, lbl_1_data_5AC, 2);
    M726_PLAYER_BIND(a2, c2, x2, px2, bd2, p12, p22, p32, lbl_1_data_5B8, 8);
    M726_PLAYER_BIND(a3, c3, x3, px3, bd3, p13, p23, p33, lbl_1_data_5C4, 4);
    M726_PLAYER_BIND(a4, c4, x4, px4, bd4, p14, p24, p34, lbl_1_data_5D0, 5);
    M726_PLAYER_BIND(a5, c5, x5, px5, bd5, p15, p25, p35, lbl_1_data_5DC, 6);
    pn = self->id;
    if (GwPlayerConf[pn].iscom != 0) {
        if (self->kind == 0) {
            com = OpNew(0xB8);
            if (com != 0) {
                com = fn_1_BE8((u8 *)com, self, GwPlayerConf[pn].dif);
            }
            ctrl = com;
        } else {
            com2 = OpNew(0xE8);
            if (com2 != 0) {
                com2 = fn_1_1E98((u8 *)com2, self, GwPlayerConf[pn].dif, pn);
            }
            ctrl = com2;
        }
    } else {
        pad = (u8 *)OpNew(0x48);
        if (pad != 0) {
            pad = fn_1_8E8(pad, (struct M726CtrlOwner_s *)self);
        }
        ctrl = pad;
    }
    c = ctrl;
    if (self->ctrl != c) {
        oldCtrl = self->ctrl;
        if (oldCtrl != 0) {
            oldCtrl = ((M726DtorV *)oldCtrl)->vdtor(1);
        }
        self->ctrl = c;
    }
    param.height = 150.0f;
    param.radius = 60.000004f;
    param.param = self->id;
    param.type = 0;
    param.attr = 0;
    param.correctHookParam = (int)self;
    param.narrowHook = (COL_NARROW_HOOK)fn_1_F09C;
    param.correctHook = (MGACTOR_CORRECT_HOOK)fn_1_F120;
    {
        s32 mot[17] = { 0xAA0070, 0xAA0071, 0xAA0072, 0xB00003, 0xB00004, 0xB00006, 0xB00007, 0xB00008, 0xB0000A,
            0xB00009, 0xB0000D, 0xB0000E, 0xB00010, 0xB00011, 0xB00015, 0xB00015, 0 };

        if (self->kind != 0) {
            mot[0] = 0xB00000;
            mot[1] = 0xB00001;
            mot[2] = 0xB00002;
        }
        self->mgp = MgPlayerCreate(self->id, &param, 8, 1, 1, (u32 *)mot);
        self->model = self->mgp->actor->mdlId;
        self->charNo = self->mgp->charNo;
        CharEffectLayerSet(4);
        CharModelStepSet(self->charNo, 2);
        MgActorColMaskSet(self->mgp->actor, 1);
        Hu3DModelShadowSet(self->model);
        Hu3DModelLayerSet(self->model, 4);
        MgPlayerAttrSet(self->mgp, 1);
        self->pos.x = 0.0f;
        self->pos.y = 0.0f;
        self->pos.z = 2000.0f;
        self->rot.x = 0.0f;
        self->rot.y = 0.0f;
        self->rot.z = 0.0f;
        self->recPos.x = 0.0f;
        self->recPos.y = 0.0f;
        self->recPos.z = 0.0f;
        fn_1_E2FC(self);
        if (self->kind == 0) {
            self->rot.y = 180.0f;
            self->f54 = 0x8C;
            fn_1_E454(self, 5, 1, 8.0f);
            self->f68 = 1;
            rec = (M726MODELREC *)OpNew(2);
            if (rec != 0) {
                rec = fn_1_24890(rec, 0x680012);
            }
            rec2 = rec;
            if (self->rec != rec2) {
                old58 = self->rec;
                if (old58 != 0) {
                    if (old58 != 0) {
                        fn_1_24CF4(old58, -1);
                    }
                    OpDelete(old58);
                }
                self->rec = rec2;
            }
            fn_1_250D0(M726PlayerRec(self), 2);
            fn_1_24D3C(M726PlayerRec(self), 1);
            fn_1_24E5C(M726PlayerRec(self), &self->recPos);
            fn_1_24EEC(M726PlayerRec(self), &self->rot);
        } else {
            self->f54 = 0xD2;
            fn_1_E454(self, 1, 1, 8.0f);
            fx = OpNew(0x48);
            if (fx != 0) {
                fx = fn_1_4BD0(fx);
            }
            fx2 = fx;
            if (self->fx != fx2) {
                oldFx = self->fx;
                if (oldFx != 0) {
                    oldFx = ((M726ObjV *)oldFx)->vdtor(1);
                }
                self->fx = fx2;
            }
        }
        CharMotionUpdateSet(self->charNo, 0xB00018, 0);
        Hu3DModelPosSetV(self->model, &self->pos);
        Hu3DModelRotSet(self->model, 0.0f, self->rot.y, 0.0f);
        MgActorPosSet(self->mgp->actor, &self->pos);
        MgActorRotYSet(self->mgp->actor, self->rot.y);
        dl = *(M726DELEGATE *)lbl_1_data_5E8;
        self->cb = dl;
    }
    return self;
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_D4BC 0xD4BC: hand */
#pragma cplusplus on
extern "C" void *fn_1_D4BC(M726PLAYEROBJ *self, s16 del)
{
    M726MODELREC *rec;
    M726ObjV *fx;
    M726DtorV *ctrl;
    u16 **pd;
    u16 **pd2;
    u16 *data;

    if (self != 0) {
        self->base.vtbl = (void **)lbl_1_data_68C;
        MgPlayerColDisable(self->mgp->actor);
        if (&self->motions != 0) {
            if (&self->motions != 0) {
                if (&self->motions != 0) {
                    pd = &self->motions.data;
                    if (*pd != 0) {
                        pd2 = &self->motions.data;
                        data = *pd2;
                        OpDelete(data);
                    }
                }
            }
        }
        fn_1_1FF84(&self->bcast, -1);
        if (&self->fx != 0) {
            fx = (M726ObjV *)self->fx;
            if (fx != 0) {
                fx = fx->vdtor(1);
            }
        }
        if (&self->rec != 0) {
            rec = self->rec;
            if (rec != 0) {
                if (rec != 0) {
                    fn_1_24CF4(rec, -1);
                }
                OpDelete(rec);
            }
        }
        if (&self->ctrl != 0) {
            ctrl = (M726DtorV *)self->ctrl;
            if (ctrl != 0) {
                ctrl = ctrl->vdtor(1);
            }
        }
        fn_1_20C9C(self, 0);
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_D620 0xD620: hand */
#pragma cplusplus on
extern "C" void fn_1_D620(M726PLAYEROBJ *self)
{
    f32 h;
    f64 x;
    f64 y;
    f64 z;
    f32 ry;
    Vec v;
    u8 *gs;
    u8 *obj;
    void *ctrl;
    void *ctrl0;
    u8 *obj0;
    M726MODELREC *rec1;
    M726MODELREC *rec2;
    u8 *gs0;
    u8 *gs1;

    ctrl0 = self->ctrl;
    ctrl = ctrl0;
    fn_1_878((M726CTRL *)ctrl);
    if (fn_1_16D20(&self->cb) != 0) {
        (((M726Cls *)self)->*(*(M726PMF0 *)&self->cb))();
    }
    if (self->kind != 0) {
        h = 50.0f + CharModelHeightGet(self->charNo);
        z = self->pos.z;
        y = self->pos.y + h;
        x = self->pos.x;
        v.x = x;
        v.y = y;
        v.z = z;
        obj0 = (u8 *)self->fx;
        obj = obj0;
        M726F(obj, 0x1C, f32) = v.x;
        M726F(obj, 0x20, f32) = v.y;
        M726F(obj, 0x24, f32) = v.z;
    } else if (self->f68 != 0) {
        fn_1_F1CC(self, &self->recPos);
        rec1 = self->rec;
        fn_1_24E5C(rec1, &self->recPos);
        rec2 = self->rec;
        fn_1_24EEC(rec2, &self->rot);
        gs0 = (u8 *)lbl_1_bss_10;
        gs1 = gs0;
        gs = gs1;
        ry = self->rot.y;
        M726F(gs, 0x28, f32) = ry;
        M726F(gs, 0x1C, f32) = self->recPos.x;
        M726F(gs, 0x20, f32) = self->recPos.y;
        M726F(gs, 0x24, f32) = self->recPos.z;
    }
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_D7AC 0xD7AC: hand */
void fn_1_D7AC(void)
{
}

extern f32 lbl_1_rodata_964;
extern f32 lbl_1_rodata_978;
extern f32 lbl_1_rodata_998;
extern f64 lbl_1_rodata_980;
extern f64 lbl_1_rodata_988;
extern f64 lbl_1_rodata_990;
extern Vec lbl_1_data_5F4;
extern Vec lbl_1_data_600;

#pragma dont_inline off
/* fn_1_D7B0 0xD7B0: hand */
void fn_1_D7B0(void *thisP)
{
    Vec pos;
    Vec rot;
    f32 stepA;
    f32 stepB;
    M726TIMER *g1;
    M726TIMER *g2;
    M726TIMER *g3;

    MgActorPosGet(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), &pos);
    MgActorRotYGet(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), &rot.y);
    if (M726F(thisP, 0x4C, s32) == 0) {
        g1 = lbl_1_bss_8;
        g2 = g1;
        g3 = g2;
        if (fn_1_F42C((M726MODELREC **)g3) < (f32)M726F(thisP, 0x54, s32)) {
            fn_1_F478((M726MODELREC **)g3, M726F(thisP, 0x18, s32), &pos, &rot);
            if (M726F(thisP, 0x18, s32) == 0 || M726F(thisP, 0x18, s32) == 2) {
                CharModelStepSet(M726F(thisP, 0x12, s16), 0);
            } else if ((fabs(pos.z) < 520.0 && fabs(pos.z) > 380.0) || fabs(pos.z) < 250.0) {
                CharModelStepSet(M726F(thisP, 0x12, s16), 0);
            } else {
                CharModelStepSet(M726F(thisP, 0x12, s16), 2);
            }
        } else if (M726F(thisP, 0x18, s32) == 0) {
            fn_1_E454(thisP, 3, 1, 8.0f);
            M726_SET_CB(M726F(thisP, 0x80, M726DELEGATE), *(M726DELEGATE *)((u8 *)&lbl_1_data_5F4));
        } else {
            fn_1_E454(thisP, 1, 1, 8.0f);
            M726F(thisP, 0x4C, s32) = 1;
        }
    } else if (M726F(thisP, 0x4C, s32) == 1) {
        stepA = 0.0f;
        stepB = 12.0f;
        rot.x = M726F(thisP, 0x38, f32);
        rot.y = M726F(thisP, 0x3C, f32);
        rot.z = M726F(thisP, 0x40, f32);
        if ((u8)fn_1_52C(&rot.y, &stepA, &stepB) != 0) {
            fn_1_E454(thisP, 0, 1, 8.0f);
            M726_SET_CB(M726F(thisP, 0x80, M726DELEGATE), *(M726DELEGATE *)((u8 *)&lbl_1_data_600));
        }
    }
    M726F(thisP, 0x2C, f32) = pos.x;
    M726F(thisP, 0x30, f32) = pos.y;
    M726F(thisP, 0x34, f32) = pos.z;
    rot.x = rot.z = 0.0f;
    M726F(thisP, 0x38, f32) = rot.x;
    M726F(thisP, 0x3C, f32) = rot.y;
    M726F(thisP, 0x40, f32) = rot.z;
    MgActorPosSetRaw(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), (HuVecF *)&pos);
    MgActorRotYSet(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), rot.y);
    Hu3DModelPosSetV(M726F(thisP, 0x10, s16), (HuVecF *)&pos);
    Hu3DModelRotSetV(M726F(thisP, 0x10, s16), (HuVecF *)&rot);
}

extern f32 lbl_1_rodata_96C;
extern f32 lbl_1_rodata_9A8;
extern f32 lbl_1_rodata_9AC;
extern f32 lbl_1_rodata_9B0;
extern f32 lbl_1_rodata_9B4;
extern f64 lbl_1_rodata_9B8;
extern Vec lbl_1_data_60C;

#pragma dont_inline off
/* fn_1_DB70 0xDB70: hand */
static inline void *M726StageInst(void)
{
    return lbl_1_bss_10;
}

/* The object behind lbl_1_bss_10 as the player handlers use it (the carried item: position, yaw, a "held" flag). */
typedef struct M726Stage_s {
    /* 0x00 */ u8 pad0[0x1C];
    /* 0x1C */ Vec pos;
    /* 0x28 */ f32 rotY;
    /* 0x2C */ u8 pad2C[0x14];
    /* 0x40 */ u8 held;
} M726STAGE;

static inline M726STAGE *M726StageGet(void)
{
    return (M726STAGE *)M726StageInst();
}

static inline void *M726PlayerFx(M726PLAYEROBJ *pl)
{
    return pl->fx;
}

void fn_1_DB70(M726PLAYEROBJ *thisP)
{
    Vec pos;
    Vec rot;
    Vec opos;
    Vec cp;
    Vec c1;
    Vec c2;
    Vec t;
    Vec d;
    Vec c0;
    Vec tmp;
    M726DELEGATE cb;
    M726COMCHAR *pl;
    s32 i;
    M726STAGE *stage;
    u8 hit;
    f32 da;
    f32 r;
    f32 oy;
    f32 ang;
    f32 dang;

    MgActorPosGet(thisP->mgp->actor, &pos);
    MgActorRotYGet(thisP->mgp->actor, &rot.y);
    if (thisP->kind != 0) {
        M726BOARD *game;

        game = M726BoardGet();
        thisP->pos.x = pos.x;
        thisP->pos.y = pos.y;
        thisP->pos.z = pos.z;
        thisP->rot.y = rot.y;
        pl = (M726COMCHAR *)M726BoardPlayer(game, thisP->slot);
        opos.x = pl->pos.x;
        opos.y = pl->pos.y;
        opos.z = pl->pos.z;
        oy = pl->rot.y;
        if (fn_1_84(&opos, &pos) >= 300.0f) {
            return;
        }
        PSVECSubtract(&pos, &opos, &opos);
        cp = *M726VecRef(&opos);
        ang = fn_1_C0(&cp);
        dang = ang - oy;
        da = M726Abs(dang);
        if (da > 20.0f && da < 340.0f) {
            return;
        }
        stage = M726StageGet();
        c0 = stage->pos;
        c1 = *M726VecRef(&c0);
        c2 = pos;
        c2.y = c1.y = 0.0f;
        hit = 0;
        for (i = 0; i < 16; i++) {
            fn_1_AD6C(&tmp, (struct M726Chain_s *)stage, i);
            t = tmp;
            PSVECAdd(&c1, &t, &t);
            t.y = 0.0f;
            r = fn_1_F558(&c2, &c1, &t);
            if (-1.0f != r && !(r > 60.000004f)) {
                hit = 1;
                break;
            }
        }
        if (hit == 0) {
            return;
        }
        omVibrate(thisP->id, 0x2D, 7, 3);
        CharFXPlay(thisP->charNo, 0x203);
        fn_1_13B50(1, 0x5BE, &pos);
        MgPlayerAttrSet(thisP->mgp, 1);
        thisP->active = 0;
        fn_1_1B7E8(0, 7, &thisP->kind, 0.0f);
        cb = *(M726DELEGATE *)((u8 *)&lbl_1_data_60C);
        thisP->cb = cb;
        fn_1_53C4(M726PlayerFx(thisP));
    } else {
        PSVECSubtract(&pos, &thisP->pos, &d);
        if (M726VecMag(&d) < 0.16666666666666666) {
            thisP->score++;
        } else {
            thisP->score = 0;
        }
    }
    thisP->pos.x = pos.x;
    thisP->pos.y = pos.y;
    thisP->pos.z = pos.z;
    rot.x = rot.z = 0.0f;
    thisP->rot.x = rot.x;
    thisP->rot.y = rot.y;
    thisP->rot.z = rot.z;
    MgActorPosSetRaw(thisP->mgp->actor, &pos);
    MgActorRotYSet(thisP->mgp->actor, rot.y);
    Hu3DModelPosSetV(thisP->model, &pos);
    Hu3DModelRotSetV(thisP->model, &rot);
}

#pragma dont_inline off
/* fn_1_DFE8 0xDFE8: hand */
void fn_1_DFE8(void *thisP)
{
    Vec pos;

    MgActorPosGet(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), &pos);
    switch (M726F(thisP, 0x50, s32)) {
        case 0:
            fn_1_E454(thisP, 6, 0, 8.0f);
            if (CharMotionEndCheck(M726F(thisP, 0x12, s16)) == 0) {
                break;
            }
            M726F(thisP, 0x50, s32) += 1;
            /* falls through: the second motion starts on the frame the first one ends */
        case 1:
            fn_1_E454(thisP, 7, 1, 8.0f);
            M726F(thisP, 0x50, s32) += 1;
            break;
    }
    M726F(thisP, 0x2C, f32) = pos.x;
    M726F(thisP, 0x30, f32) = pos.y;
    M726F(thisP, 0x34, f32) = pos.z;
    MgActorPosSetRaw(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), (HuVecF *)&pos);
    Hu3DModelPosSetV(M726F(thisP, 0x10, s16), (HuVecF *)&pos);
}

#pragma dont_inline off
/* fn_1_E0D0 0xE0D0: hand */
void fn_1_E0D0(void *thisP)
{
    MgActorPosSetRaw(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), (HuVecF *)((u8 *)thisP + 0x2C));
    MgActorRotYSet(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), M726F(thisP, 0x3C, f32));
    Hu3DModelPosSetV(M726F(thisP, 0x10, s16), (HuVecF *)((u8 *)thisP + 0x2C));
    Hu3DModelRotSetV(M726F(thisP, 0x10, s16), (HuVecF *)((u8 *)thisP + 0x38));
}

#pragma dont_inline on
/* fn_1_E130 0xE130: hand */
void fn_1_E130(void)
{
}

#pragma dont_inline off
/* fn_1_E134 0xE134: hand */
void fn_1_E134(void *thisP)
{
    MgActorPosSetRaw(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), (HuVecF *)((u8 *)thisP + 0x2C));
    MgActorRotYSet(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), M726F(thisP, 0x3C, f32));
    Hu3DModelPosSetV(M726F(thisP, 0x10, s16), (HuVecF *)((u8 *)thisP + 0x2C));
    Hu3DModelRotSetV(M726F(thisP, 0x10, s16), (HuVecF *)((u8 *)thisP + 0x38));
}

#pragma dont_inline off
/* fn_1_E194 0xE194: hand */
void fn_1_E194(void *thisP)
{
    if (M726F(thisP, 0x6C, f32) >= 60.0f) {
        if (M726F(thisP, 0x18, s32) == 0 && M726F(thisP, 0x69, u8) == 0) {
            M726F(thisP, 0x34, f32) += 2.5;
        }
    } else {
        M726F(thisP, 0x6C, f32) += 1.0f;
        if (M726F(thisP, 0x6C, f32) >= 60.0f) {
            if (M726F(thisP, 0x18, s32) == 0) {
                if (M726F(thisP, 0x69, u8) != 0) {
                    fn_1_E454(thisP, 9, 0, 8.0f);
                } else {
                    fn_1_E454(thisP, 4, 1, 8.0f);
                }
            } else if (M726F(thisP, 0x69, u8) != 0) {
                fn_1_E454(thisP, 9, 0, 8.0f);
            }
        }
    }
    MgActorPosSetRaw(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), (HuVecF *)((u8 *)thisP + 0x2C));
    MgActorRotYSet(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), M726F(thisP, 0x3C, f32));
    Hu3DModelPosSetV(M726F(thisP, 0x10, s16), (HuVecF *)((u8 *)thisP + 0x2C));
    Hu3DModelRotSetV(M726F(thisP, 0x10, s16), (HuVecF *)((u8 *)thisP + 0x38));
}

#pragma dont_inline off
/* fn_1_E2FC 0xE2FC: hand */
void fn_1_E2FC(void *thisP)
{
    M726F(thisP, 0x94, s32) = 0;
    fn_1_E3E0(thisP, 0xB00000);
    fn_1_E3E0(thisP, 0xB00001);
    fn_1_E3E0(thisP, 0xB00002);
    fn_1_E3E0(thisP, 0xAA0070);
    fn_1_E3E0(thisP, 0xAA0071);
    fn_1_E3E0(thisP, 0xAA0072);
    fn_1_E3E0(thisP, 0xB00018);
    fn_1_E3E0(thisP, 0xAA003C);
    fn_1_E3E0(thisP, 0xB00022);
    fn_1_E3E0(thisP, 0xB00006);
    fn_1_E3E0(thisP, 0xB00007);
    CharMotionDataClose(M726F(thisP, 0x12, s16));
}

#pragma dont_inline reset
/* fn_1_E3E0 0xE3E0: from near 1.00 m735DLL:fn_1_C770 */
/* fn_1_E3E0 @ 0xC770 */
/* Creates a character motion for the character at +0x12 and appends its id to the s16 vector at +0x90. */
void fn_1_E3E0(M726PLAYEROBJ *thisP, s32 dataNum)
{
    s16 mot = CharMotionCreate(thisP->charNo, dataNum);
    u16 **pdata = &thisP->motions.data;
    u16 *end = *pdata + thisP->motions.count;

    fn_1_F8A8(&thisP->motions, end, 1, (u16 *)&mot);
}

#pragma dont_inline off
/* fn_1_E454 0xE454: hand */
void fn_1_E454(M726PLAYEROBJ *thisP, u32 mot, u8 loop, f32 blend)
{
    s16 *p;
    s16 id;

    if (thisP->mode != mot) {
        p = (s16 *)fn_1_F830(&thisP->motions, mot);
        id = *p;
        Hu3DModelAttrSet(thisP->model, 0x40000002);
        CharMotionShiftSet(thisP->charNo, id, 0.0f, blend, loop ? 0x40000001 : 0);
        CharMotionSpeedSet(thisP->charNo, 1.0f);
        thisP->mode = mot;
    }
}

#pragma dont_inline off
/* fn_1_E8F4 0xE8F4: hand */
void fn_1_E8F4(M726PLAYEROBJ *thisP, M726PLEVENT *msg)
{
    s32 id = *(s32 *)msg->data;
    s16 *e;
    s16 mot;
    M726DELEGATE cb;

    if (id == thisP->kind) {
        MgPlayerDespawn(thisP->mgp);
        if (thisP->mode != 8) {
            e = (s16 *)fn_1_F830(&thisP->motions, 8);
            mot = *e;
            Hu3DModelAttrSet(thisP->model, 0x40000002);
            CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, 0x40000001);
            CharMotionSpeedSet(thisP->charNo, 1.0f);
            thisP->mode = 8;
        }
        cb = *(M726DELEGATE *)lbl_1_data_630;
        thisP->cb = cb;
    }
}

#pragma auto_inline reset
#pragma dont_inline off
static inline s32 M726BoardId(M726BOARD *board, s32 no)
{
    return board->id[no];
}

/* fn_1_E514 0xE514: hand */
void fn_1_E514(void *thisP)
{
    M726BOARD *game = M726BoardGet();
    s32 i;
    u16 *e;
    u16 *e2;
    s16 mot;
    s16 mot2;

    if (M726F(thisP, 0x18, s32) == 0) {
        M726F(thisP, 0x1C, s32) = M726F(thisP, 0x14, s32);
        if (M726F(thisP, 0x8C, u32) != 5) {
            e = fn_1_F830((M726S16VEC *)((u8 *)thisP + 0x90), 5);
            mot = *(s16 *)e;
            Hu3DModelAttrSet(M726F(thisP, 0x10, s16), 0x40000002);
            CharMotionShiftSet(M726F(thisP, 0x12, s16), mot, 0.0f, 8.0f, 0x40000001);
            CharMotionSpeedSet(M726F(thisP, 0x12, s16), 1.0f);
            M726F(thisP, 0x8C, s32) = 5;
        }
        fn_1_F1CC((M726PLAYEROBJ *)thisP, &M726F(thisP, 0x5C, Vec));
        fn_1_24E5C(M726PlayerRec(thisP), &M726F(thisP, 0x5C, Vec));
        fn_1_24EEC(M726PlayerRec(thisP), &M726F(thisP, 0x38, Vec));
        fn_1_24D74(M726PlayerRec(thisP), 1);
    } else {
        for (i = 0; i < 4; i++) {
            if (M726BoardId(game, i) == 0) {
                M726F(thisP, 0x1C, s32) = i;
            }
            if (M726F(thisP, 0x8C, u32) != 2) {
                e2 = fn_1_F830((M726S16VEC *)((u8 *)thisP + 0x90), 2);
                mot2 = *(s16 *)e2;
                Hu3DModelAttrSet(M726F(thisP, 0x10, s16), 0x40000002);
                CharMotionShiftSet(M726F(thisP, 0x12, s16), mot2, 0.0f, 8.0f, 0x40000001);
                CharMotionSpeedSet(M726F(thisP, 0x12, s16), 1.0f);
                M726F(thisP, 0x8C, s32) = 2;
            }
        }
    }
    MgPlayerDespawn(M726F(thisP, 0x24, MGPLAYER *));
    M726_SET_CB(M726F(thisP, 0x80, M726DELEGATE), *(M726DELEGATE *)lbl_1_data_618);
}

/* fn_1_E708 0xE708: hand */
#define M726_MOTION_SET(thisP, motIdx, tmp_e, tmp_m, tmp_s) \
    do { \
        s16 *tmp_e = (s16 *)fn_1_F830((M726S16VEC *)((u8 *)(thisP) + 0x90), (motIdx)); \
        s16 tmp_m = *tmp_e; \
        Hu3DModelAttrSet(M726F(thisP, 0x10, s16), 0x40000002); \
        CharMotionShiftSet(M726F(thisP, 0x12, s16), tmp_m, 0.0f, 8.0f, 0x40000001); \
        CharMotionSpeedSet(M726F(thisP, 0x12, s16), 1.0f); \
        M726F(thisP, 0x8C, s32) = (motIdx); \
    } while (0)
void fn_1_E708(void *thisP, s32 arg1)
{
    Vec pos;
    Vec rot;

    pos.x = M726F(thisP, 0x2C, f32);
    pos.y = M726F(thisP, 0x30, f32);
    pos.z = M726F(thisP, 0x34, f32);
    rot.x = M726F(thisP, 0x38, f32);
    rot.y = M726F(thisP, 0x3C, f32);
    rot.z = M726F(thisP, 0x40, f32);
    MgPlayerSpawn(M726F(thisP, 0x24, MGPLAYER *), (HuVecF *)&pos);
    MgActorPosSetHit(M726F(thisP, 0x24, MGPLAYER *), (HuVecF *)&pos);
    MgActorRotYSet(M726F(M726F(thisP, 0x24, u8 *), 0x3C, MGACTOR *), rot.y);
    Hu3DModelPosSetV(M726F(thisP, 0x10, s16), (HuVecF *)&pos);
    Hu3DModelRotSetV(M726F(thisP, 0x10, s16), (HuVecF *)&rot);
    MgPlayerAttrReset(M726F(thisP, 0x24, MGPLAYER *), 1);
    M726F(thisP, 0x8C, s32) = -1;
    if (M726F(thisP, 0x18, s32) == 0) {
        if (M726F(thisP, 0x8C, u32) != 3) {
            M726_MOTION_SET(thisP, 3, e0, m0, s0);
        }
    } else if (M726F(thisP, 0x8C, u32) != 0) {
        M726_MOTION_SET(thisP, 0, e1, m1, s1);
    }
    {
        M726DELEGATE d = *(M726DELEGATE *)lbl_1_data_624;
        M726F(thisP, 0x80, M726DELEGATE) = d;
    }
}

/* fn_1_E9F4 0xE9F4: hand */
void fn_1_E9F4(M726PLAYEROBJ *thisP)
{
    s16 *e1;
    s16 *e2;
    s16 mot1;
    s16 mot2;
    M726DELEGATE cb;

    MgPlayerAttrSet(thisP->mgp, 1);
    if (thisP->active != 0) {
        MgActorPosSetHit(thisP->mgp, &thisP->pos);
        if (thisP->kind == 0) {
            if (thisP->mode != 3) {
                e1 = (s16 *)fn_1_F830(&thisP->motions, 3);
                mot1 = *e1;
                Hu3DModelAttrSet(thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->charNo, mot1, 0.0f, 8.0f, 0x40000001);
                CharMotionSpeedSet(thisP->charNo, 1.0f);
                thisP->mode = 3;
            }
        } else if (thisP->mode != 0) {
            e2 = (s16 *)fn_1_F830(&thisP->motions, 0);
            mot2 = *e2;
            Hu3DModelAttrSet(thisP->model, 0x40000002);
            CharMotionShiftSet(thisP->charNo, mot2, 0.0f, 8.0f, 0x40000001);
            CharMotionSpeedSet(thisP->charNo, 1.0f);
            thisP->mode = 0;
        }
        cb = *(M726DELEGATE *)lbl_1_data_63C;
        thisP->cb = cb;
    }
}
#pragma auto_inline off

extern f32 lbl_1_rodata_9D4;
extern f32 lbl_1_rodata_9D8;
extern f32 lbl_1_rodata_9DC;
extern u8 lbl_1_data_648[];

/* fn_1_EB80 0xEB80: hand */
void fn_1_EB80(M726PLAYEROBJ *thisP, M726PLEVENT *msg)
{
    M726DELEGATE cb;
    s32 id = *(s32 *)msg->data;
    M726STAGE *stage;
    s16 *e1;
    s16 *e2;
    s16 *e3;
    s16 *e4;
    s16 mot1;
    s16 mot2;
    s16 mot3;
    s16 mot4;
    f64 x;

    MgPlayerDespawn(thisP->mgp);
    if (thisP->kind == 0) {
        thisP->pos.x = lbl_1_rodata_964;
        thisP->pos.y = lbl_1_rodata_964;
        thisP->pos.z = lbl_1_rodata_9A8;
        if (id == 3) {
            if (thisP->mode != 0) {
                e1 = (s16 *)fn_1_F830(&thisP->motions, 0);
                mot1 = *e1;
                Hu3DModelAttrSet(thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->charNo, mot1, 0.0f, 0.0f, 0x40000001);
                CharMotionSpeedSet(thisP->charNo, 1.0f);
                thisP->mode = 0;
            }
            thisP->f68 = 0;
            fn_1_24D3C(M726PlayerRec(thisP), 1);
            stage = M726StageGet();
            stage->held = 0;
            thisP->f69 = 1;
        } else {
            if (thisP->mode != 3) {
                e2 = (s16 *)fn_1_F830(&thisP->motions, 3);
                mot2 = *e2;
                Hu3DModelAttrSet(thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->charNo, mot2, 0.0f, 0.0f, 0x40000001);
                CharMotionSpeedSet(thisP->charNo, 1.0f);
                thisP->mode = 3;
            }
            fn_1_250D0(M726PlayerRec(thisP), 6);
        }
    } else {
        x = lbl_1_rodata_9D4 * (lbl_1_rodata_9D8 * (f32)(thisP->kind - 2));
        thisP->pos.x = x;
        thisP->pos.y = lbl_1_rodata_964;
        thisP->pos.z = lbl_1_rodata_9DC;
        if (id < 3) {
            if (thisP->mode != 0) {
                e3 = (s16 *)fn_1_F830(&thisP->motions, 0);
                mot3 = *e3;
                Hu3DModelAttrSet(thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->charNo, mot3, 0.0f, 0.0f, 0x40000001);
                CharMotionSpeedSet(thisP->charNo, 1.0f);
                thisP->mode = 0;
            }
        } else {
            if (thisP->mode != 8) {
                e4 = (s16 *)fn_1_F830(&thisP->motions, 8);
                mot4 = *e4;
                Hu3DModelAttrSet(thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->charNo, mot4, 0.0f, 0.0f, 0x40000001);
                CharMotionSpeedSet(thisP->charNo, 1.0f);
                thisP->mode = 8;
            }
        }
    }
    cb = *(M726DELEGATE *)lbl_1_data_648;
    thisP->cb = cb;
    thisP->rot.x = lbl_1_rodata_964;
    thisP->rot.y = lbl_1_rodata_964;
    thisP->rot.z = lbl_1_rodata_964;
    Hu3DModelLayerSet(thisP->model, 6);
    MgActorPosSetRaw(thisP->mgp->actor, &thisP->pos);
    MgActorRotYSet(thisP->mgp->actor, thisP->rot.y);
    Hu3DModelPosSetV(thisP->model, &thisP->pos);
    Hu3DModelRotSetV(thisP->model, &thisP->rot);
}

#pragma dont_inline off
/* fn_1_EF7C 0xEF7C: hand */
void fn_1_EF7C(M726PLAYEROBJ *thisP, M726PLEVENT *msg)
{
    s32 id = *(s32 *)msg->data;
    s16 *e;
    s16 mot;
    M726DELEGATE cb;

    cb = *(M726DELEGATE *)lbl_1_data_654;
    thisP->cb = cb;
    if (thisP->kind == 0) {
        if (id == 3) {
            GameShell_WinnerAdd(thisP->id);
            if (thisP->mode != 9) {
                e = (s16 *)fn_1_F830(&thisP->motions, 9);
                mot = *e;
                Hu3DModelAttrSet(thisP->model, 0x40000002);
                CharMotionShiftSet(thisP->charNo, mot, 0.0f, 8.0f, 0);
                CharMotionSpeedSet(thisP->charNo, 1.0f);
                thisP->mode = 9;
            }
        }
    } else if (id < 3) {
        thisP->f69 = 1;
        GameShell_WinnerAdd(thisP->id);
    }
}

#pragma dont_inline off
/* fn_1_F09C 0xF09C: hand */
/* Event message: kind, player index, payload. */
struct M726PlMsg_s {
    /* 0x0 */ s32 kind;
    /* 0x4 */ s32 player;
    /* 0x8 */ s32 arg;
};

s32 fn_1_F09C(void *unused, struct M726PlMsg_s *msg)
{
    u8 **ref;
    u8 *game;
    u8 *pl;
    s32 idx;
    u8 *g0;
    u8 *g1;
    u8 *p0;
    u8 *p1;

    if (msg->arg != 0) {
        return 0;
    }
    g0 = lbl_1_bss_0;
    g1 = g0;
    game = g1;
    idx = msg->player;
    ref = (u8 **)fn_1_442C((M726INTVEC *)(game + 0x10), idx);
    p0 = *ref;
    p1 = p0;
    pl = p1;
    fn_1_F224(pl);
    return 1;
}

#pragma dont_inline reset
/* fn_1_F120 0xF120: from near 0.94 m751DLL:fn_1_3FE0 */
/* Spray: particle hook trampoline. */
void fn_1_F120(Mtx mtx, HU3D_PARTICLE *volatile particle) // MATCH HACK
{
    M726SPRAY *fx = (M726SPRAY *)particle;

    fn_1_F234(fx, mtx);
}

#pragma dont_inline off
/* fn_1_F15C 0xF15C: hand */
void fn_1_F15C(M726PLAYEROBJ *thisP, Vec *out)
{
    char *hook = CharModelItemHookGet(thisP->charNo, 0x10, 4);

    Hu3DModelObjPosGet(thisP->model, hook, (HuVecF *)out);
    PSVECSubtract(out, &thisP->pos, out);
}

#pragma dont_inline off
/* fn_1_F1CC 0xF1CC: hand */
void fn_1_F1CC(M726PLAYEROBJ *thisP, Vec *out)
{
    char *hook = CharModelItemHookGet(thisP->charNo, 0x10, 0);

    Hu3DModelObjPosGet(thisP->model, hook, (HuVecF *)out);
}

#pragma dont_inline on
/* fn_1_F224 0xF224: hand */
void fn_1_F224(u8 *p)
{
    *(s32 *)(p + 0x48) += 1;
}

#pragma dont_inline off
/* fn_1_F234 0xF234: hand */
void fn_1_F234(M726SPRAY *thisP, Mtx m)
{
    u32 code = 0;

    MgActorColCodeSet((MGACTOR *)m, &code);
    if ((code & 1) != 0) {
        CharModelStepSet(M726F(thisP, 0x12, s16), 2);
    } else if ((code & 2) != 0) {
        CharModelStepSet(M726F(thisP, 0x12, s16), 0);
    }
}

#pragma dont_inline off
/* fn_1_F2B0 0xF2B0: hand */
void *fn_1_F2B0(void *thisP)
{
    M726MODELREC *old;
    M726MODELREC *rec;
    s16 id;
    M726MODELREC *rec2;
    M726MODELREC *m0;
    M726MODELREC *m1;
    s16 ida;
    s16 idb;

    lbl_1_bss_8 = thisP;
    *(void **)thisP = 0;
    rec = OpNew(2);
    if (rec != 0) {
        rec = fn_1_24890(rec, 0x680007);
    }
    rec2 = rec;
    if (*(void **)thisP != rec2) {
        old = *(M726MODELREC **)thisP;
        if (old != 0) {
            if (old != 0) {
                fn_1_24CF4(old, -1);
            }
            OpDelete(old);
        }
        *(M726MODELREC **)thisP = rec2;
    }
    m0 = *(M726MODELREC **)thisP;
    m1 = m0;
    ida = (s16)(s32)m1->model;
    idb = ida;
    id = idb;
    Hu3DMotionCalc(id);
    Hu3DModelTPLvlSet(id, 0.0f);
    return thisP;
}

#pragma dont_inline off
/* fn_1_F390 0xF390: hand */
#pragma dont_inline on
#pragma auto_inline reset
MODELREF ** fn_1_F390(void *self, s16 del)
{
    if (((MODELREF * *)self) != 0) {
        if (((MODELREF * *)self) != 0) {
            MODELREF *m = *((MODELREF * *)self);

            if (m != 0) {
                if (m != 0) {
                    fn_1_24CF4((M726MODELREC *)m, -1);
                }
                OpDelete(m);
            }
        }
        if (((MODELREF * *)self) != 0) {
            lbl_1_bss_8 = 0;
        }
        if (del > 0) {
            OpDelete(((MODELREF * *)self));
        }
    }
    return ((MODELREF * *)self);
}
#pragma auto_inline off
#pragma dont_inline off

#pragma dont_inline off
/* fn_1_F42C 0xF42C: hand */
f32 fn_1_F42C(M726MODELREC **h)
{
    M726MODELREC *m0 = *h;
    M726MODELREC *m1 = m0;
    s16 ida = (s16)(s32)m1->model;
    s16 idb = ida;

    return Hu3DMotionTimeGet(idb);
}

#pragma dont_inline off
/* fn_1_F478 0xF478: hand */
u8 fn_1_F478(M726MODELREC **thisP, s32 which, Vec *a, Vec *b)
{
    s16 id;
    M726MODELREC *m1;
    M726MODELREC *m0;
    s16 ida;
    s16 idb;
    u8 *obj;

    m0 = *thisP;
    m1 = m0;
    ida = (s16)(s32)m1->model;
    idb = ida;
    id = idb;
    obj = (u8 *)Hu3DModelObjPtrGet(id, ((char **)lbl_1_data_67C)[which]);

    if (obj != 0) {
        a->x = M726F(obj, 0x40, f32);
        a->y = M726F(obj, 0x44, f32);
        a->z = M726F(obj, 0x48, f32);
        b->x = M726F(obj, 0x4C, f32);
        b->y = M726F(obj, 0x50, f32);
        b->z = M726F(obj, 0x54, f32);
        b->y += 90.0f;
    }
    return Hu3DMotionEndCheck(id) != 0;
}

#pragma dont_inline off
/* fn_1_F558 0xF558: hand */
f32 fn_1_F558(Vec *a, Vec *p, Vec *b)
{
    Vec d;
    Vec e;
    Vec t;
    Vec r;
    f32 s;
    f32 dist = -1.0f;
    f32 dd;
    f32 de;
    f32 mag;

    PSVECSubtract(b, p, &d);
    PSVECSubtract(a, p, &e);
    dd = PSVECDotProduct(&d, &d);
    de = PSVECDotProduct(&d, &e);
    s = de / dd;
    if (s < 0.0 || s > 1.0) {
        return dist;
    }
    PSVECScale(&d, &t, s);
    PSVECSubtract(&t, &e, &r);
    mag = PSVECMag(&r);
    dist = mag;
    return dist;
}

#pragma dont_inline reset
/* fn_1_F68C 0xF68C: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_F68C(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_F720 0xF720: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_F720(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_F7AC 0xF7AC: from near 1.00 m784DLL:fn_1_4B10 */
M726INTVEC *fn_1_F7AC(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* vector<s16>::at */
u16 *fn_1_F830(M726S16VEC *v, u32 i)
{
    if (i >= v->count) {
        fprintf(&__files[2], "vector::at index out of range");
        fn_800F6464();
    }
    {
        u16 **dp = &v->data;

        return &(*dp)[i];
    }
}

#pragma dont_inline off
/* fn_1_F8A8 0xF8A8: from near 1.00 m784DLL:fn_1_22820 */
/* vector<s16>::insert(pos, n, value). */
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_F8A8 {
extern "C" char lbl_1_data_6D7[];
extern "C" char lbl_1_data_6BA[];
extern "C" void fn_1_F8A8(__vector<u16, lbl_1_data_6D7> *self, u16 *position, u32 count, const u16 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_6BA);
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
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_FC58 0xFC58: hand */
void *fn_1_FC58(void *thisP, s16 del)
{
    if (thisP != 0) {
        *(void **)thisP = lbl_1_data_6F4;
        if (thisP != 0) {
            *(void **)thisP = &lbl_1_data_214;
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_FCC4 0xFCC4: from near 1.00 m782DLL:fn_1_8954 */
/* Deletes the panel object held in the first member, then itself (twin of fn_1_7450). */
#pragma dont_inline off
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_FCC4 {
struct ScoreDisplay {
    void *link[2];
    virtual ~ScoreDisplay();
};
struct ScoreDisplaySlot {
    ScoreDisplay *display;
};
extern "C" ScoreDisplaySlot *fn_1_FCC4(ScoreDisplaySlot *self, s16 mode)
{
    if (self) {
        delete self->display;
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
#pragma auto_inline off
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_FD40 0xFD40: hand */
void *fn_1_FD40(void **self, s16 del)
{
    void *p;

    if (self != 0) {
        p = *self;
        if (p != 0) {
            if (p != 0) {
                fn_1_24CF4(p, -1);
            }
            OpDelete(p);
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}

#pragma dont_inline on
/* fn_1_FDBC 0xFDBC: from near 1.00 m782DLL:fn_1_8954 */
/* Deletes the panel object held in the first member, then itself (twin of fn_1_7450). */
#pragma dont_inline off
#pragma cplusplus on
extern "C" M701CTRLHOLDER * fn_1_FDBC(M701CTRLHOLDER *self, s16 del)
{
    if (self != 0) {
        delete (M726CtrlV *)self->ctrl;
        if (del > 0) {
            OpDelete(self);
        }
    }
    return self;
}
#pragma cplusplus off
#pragma dont_inline on

#pragma dont_inline reset
/* fn_1_FE38 0xFE38: from near 1.00 m784DLL:fn_1_BBB0 */
/* Timer base release: clears the singleton. */
M726TIMER *fn_1_FE38(M726TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_8 = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_FE94 0xFE94: hand */
void fn_1_FE94(void *bc, M726BOUND *bound, s32 key)
{
    M726FUNCTOR *f = OpNew(0x14);
    M726FUNCTOR *a;
    M726FUNCTOR *b;

    if (f != 0) {
        a = f;
        a->vtbl = &lbl_1_data_214;
        a->vtbl = lbl_1_data_6F4;
        a->bound.mfn = bound->mfn;
        a->bound.obj = bound->obj;
        b = a;
        f = b;
    }
    fn_1_200C4(bc, f, key);
}

#pragma dont_inline on
/* fn_1_FF44 0xFF44: from near 1.00 m782DLL:fn_1_8AEC */
void fn_1_FF44(register M726FUNCTOR *fp, register void *ap)
{
    register M726FUNCTOR *f = fp;
    void *arg = ap;
    register void *obj = f->bound.obj;

    asm {
        mr r3, obj
        lwz r4, arg
        addi r12, f, 4
        bl __ptmf_scall
        nop
    }
}

#pragma dont_inline reset
/* fn_1_FF90 0xFF90: from near 1.00 m784DLL:fn_1_6FA8 */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_FF90(void)
{
    lbl_1_bss_40 = SecToFrames(2);
    lbl_1_bss_44 = (s32)SecToFramesF(3.5);
    lbl_1_bss_48 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline off
/* fn_1_10010 0x10010: hand */
void *fn_1_10010(void *thisP, s32 spr0, s32 spr1)
{
    fn_1_20BC0(thisP, 3);
    fn_1_24974((M726MODELREC *)((u8 *)thisP + 0x10), (void *)fn_1_10300);
    M726F(thisP, 0x8, void *) = lbl_1_data_740;
    M726F(thisP, 0x96040, s32) = spr0;
    M726F(thisP, 0x96044, s32) = spr1;
    M726F(thisP, 0x96054, f32) = 0.0f;
    fn_1_2527C((M726MODELREC *)((u8 *)thisP + 0x10), (M726MODELREC *)thisP);
    fn_1_250D0((M726MODELREC *)((u8 *)thisP + 0x10), 1);
    GXInitTexObj((GXTexObj *)((u8 *)thisP + 0x14), (u8 *)thisP + 0x40, 0x280, 0x1E0, 4, 0, 0, 0);
    GXInitTexObjLOD((GXTexObj *)((u8 *)thisP + 0x14), 1, 1, 0.0f, 0.0f, 0.0f, 0, 0, 0);
    M726F(thisP, 0x96048, f32) = 0.0f;
    M726F(thisP, 0x9604C, f32) = 0.0f;
    M726F(thisP, 0x96050, f32) = 0.0f;
    return thisP;
}

#pragma dont_inline off
/* fn_1_10150 0x10150: hand */
void fn_1_10150(void *thisP)
{
    M726F(thisP, 0x9604C, f32) += 0.001f;
    if (M726F(thisP, 0x9604C, f32) > 1.0f) {
        M726F(thisP, 0x9604C, f32) = 0.0f;
    }
    M726F(thisP, 0x96054, f32) += 0.016666666666666666;
}

#pragma dont_inline off
/* fn_1_101C0 0x101C0: hand */
/* Screen capture effect: the frame is copied into `buf` and drawn back through `tex`. */
typedef struct M726Capture_s {
    /* 0x00000 */ u8 pad0[0x14];
    /* 0x00014 */ GXTexObj tex;
    /* 0x00034 */ u8 pad34[0xC];
    /* 0x00040 */ u8 buf[0x96000];
    /* 0x96040 */ ANIMDATA *anim[2];
} M726CAPTURE;

void fn_1_101C0(M726CAPTURE *thisP, Mtx view)
{
    Mtx cat;
    Mtx proj;
    HU3D_CAMERA *cam = Hu3DCamera;

    GXSetNumTexGens(2);
    C_MTXLightPerspective(proj, cam->fov, cam->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, view, cat);
    GXLoadTexMtxImm(cat, 30, 0);
    GXSetTexCoordGen2(0, 0, 0, 30, 0, 125);
    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(640, 480, 4, 0);
    GXCopyTex(thisP->buf, 0);
    GXLoadTexObj(&thisP->tex, 0);
    HuSprTexLoad(thisP->anim[0], 0, 1, 1, 1, 1);
    HuSprTexLoad(thisP->anim[1], 0, 2, 1, 1, 1);
}

#pragma dont_inline reset
/* fn_1_10300 0x10300: from near 1.00 m751DLL:fn_1_4A04 */
/* Shadow: model hook trampoline. */
void fn_1_10300(HU3D_MODEL *model, Mtx mtx)
{
    fn_1_10338(model->hookData, mtx);
}

#pragma dont_inline off
/* fn_1_10338 0x10338: from near 0.95 m720DLL:fn_1_8D08 */
/* Draw hook of the screen capture object: projects the captured frame (texture 0) onto the ground with an
 * indirect warp texture (stage 1, scrolled by the two floats at +0x96048/+0x9604C) and draws one big quad. */
void fn_1_10338(M726SHADOW *thisP, Mtx cam)
{
    Mtx scroll;
    Mtx proj;
    Mtx texMtx;
    HU3D_CAMERA *camp;
    static const f32 v[6] = { -1200.0f, -40.0f, -150.0f, 1200.0f, -40.0f, 150.0f };
    static const GXColor tint = { 0x28, 0x28, 0x50, 0xE0 };

    GXLoadPosMtxImm(cam, 0);
    camp = Hu3DCamera;
    GXSetNumTexGens(2);
    C_MTXLightPerspective(proj, camp->fov, camp->aspect, 0.5f, -0.5f, 0.5f, 0.5f);
    PSMTXConcat(proj, cam, texMtx);
    GXLoadTexMtxImm(texMtx, GX_TEXMTX0, GX_MTX3x4);
    GXSetTexCoordGen2(GX_TEXCOORD0, GX_TG_MTX3x4, GX_TG_POS, GX_TEXMTX0, GX_FALSE, GX_PTIDENTITY);
    GXSetTexCopySrc(0, 0, 640, 480);
    GXSetTexCopyDst(640, 480, GX_TF_RGB565, GX_FALSE);
    GXCopyTex((u8 *)thisP + 0x40, GX_FALSE);
    GXLoadTexObj((GXTexObj *)((u8 *)thisP + 0x14), GX_TEXMAP0);
    HuSprTexLoad(M726F(thisP, 0x96040, ANIMDATA *), 0, 1, 1, 1, 1);
    HuSprTexLoad(M726F(thisP, 0x96044, ANIMDATA *), 0, 2, 1, 1, 1);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXSetBlendMode(GX_BM_BLEND, GX_BL_SRCALPHA, GX_BL_INVSRCALPHA, GX_LO_NOOP);
    GXSetZCompLoc(GX_TRUE);
    GXSetColorUpdate(GX_TRUE);
    GXSetAlphaUpdate(GX_FALSE);
    GXSetAlphaCompare(GX_ALWAYS, 0, GX_AOP_OR, GX_ALWAYS, 0);
    GXSetNumChans(1);
    GXSetChanCtrl(GX_COLOR0, GX_FALSE, GX_SRC_VTX, GX_SRC_VTX, GX_LIGHT0, GX_DF_CLAMP, GX_AF_SPOT);
    GXSetNumTevStages(2);
    GXSetTevColor(GX_TEVREG0, tint);
    GXSetTevOrder(GX_TEVSTAGE0, GX_TEXCOORD0, GX_TEXMAP0, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE0, GX_CC_ZERO, GX_CC_ZERO, GX_CC_ZERO, GX_CC_TEXC);
    GXSetTevColorOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE0, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE0, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevOrder(GX_TEVSTAGE1, GX_TEXCOORD1, GX_TEXMAP2, GX_COLOR0);
    GXSetTevColorIn(GX_TEVSTAGE1, GX_CC_ZERO, GX_CC_TEXC, GX_CC_C0, GX_CC_CPREV);
    GXSetTevColorOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    GXSetTevAlphaIn(GX_TEVSTAGE1, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO, GX_CA_ZERO);
    GXSetTevAlphaOp(GX_TEVSTAGE1, GX_TEV_ADD, GX_TB_ZERO, GX_CS_SCALE_1, GX_TRUE, GX_TEVPREV);
    PSMTXTrans(scroll, M726F(thisP, 0x96048, f32), M726F(thisP, 0x9604C, f32), 0.0f);
    GXLoadTexMtxImm(scroll, GX_TEXMTX1, GX_MTX2x4);
    GXSetTexCoordGen2(GX_TEXCOORD1, GX_TG_MTX2x4, GX_TG_TEX0, GX_TEXMTX1, GX_FALSE, GX_PTIDENTITY);
    GXSetNumIndStages(1);
    GXSetIndTexOrder(GX_INDTEXSTAGE0, GX_TEXCOORD1, GX_TEXMAP1);
    GXSetIndTexCoordScale(GX_INDTEXSTAGE0, GX_ITS_1, GX_ITS_1);
    GXSetTevIndWarp(GX_TEVSTAGE0, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetTevIndWarp(GX_TEVSTAGE1, GX_INDTEXSTAGE0, GX_TRUE, GX_FALSE, GX_ITM_1);
    GXSetIndTexMtx(GX_ITM_1, (f32 (*)[3])lbl_1_data_708, 0);
    GXSetBlendMode(GX_BM_NONE, GX_BL_ONE, GX_BL_ZERO, GX_LO_COPY);
    GXSetZMode(GX_TRUE, GX_LEQUAL, GX_FALSE);
    GXClearVtxDesc();
    GXSetVtxDesc(GX_VA_POS, GX_DIRECT);
    GXSetVtxDesc(GX_VA_TEX0, GX_DIRECT);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_POS, GX_POS_XYZ, GX_F32, 0);
    GXSetVtxAttrFmt(GX_VTXFMT0, GX_VA_TEX0, GX_TEX_ST, GX_F32, 0);
    GXBegin(GX_QUADS, GX_VTXFMT0, 4);
    GXPosition3f32(v[0], v[1], v[2]);
    GXTexCoord2f32(0.0f, 0.0f);
    GXPosition3f32(v[3], v[1], v[2]);
    GXTexCoord2f32(0.0f, 1.0f);
    GXPosition3f32(v[3], v[4], v[5]);
    GXTexCoord2f32(1.0f, 1.0f);
    GXPosition3f32(v[0], v[4], v[5]);
    GXTexCoord2f32(1.0f, 0.0f);
    GXSetNumIndStages(0);
    GXSetTevDirect(GX_TEVSTAGE0);
    GXSetTevDirect(GX_TEVSTAGE1);
    GXSetTevDirect(GX_TEVSTAGE2);
    GXSetTexCoordScaleManually(GX_TEXCOORD0, GX_FALSE, 0, 0);
    GXSetTexCoordScaleManually(GX_TEXCOORD1, GX_FALSE, 0, 0);
    GXSetTexCoordScaleManually(GX_TEXCOORD2, GX_FALSE, 0, 0);
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_10A10 0x10A10: hand */
void fn_1_10A10(void *unused, void *p)
{
    u8 *c;

    M726F(p, 0x0, s16) = 0;
    M726F(p, 0x8, f32) = 0.016666666666666666 * fn_1_28540(-20.0f, 20.0f);
    M726F(p, 0xC, f32) = 0.016666666666666666 * -(20.0f + fn_1_28508(180.0f));
    M726F(p, 0x10, f32) = 0.016666666666666666 * (100.0f * (0.5f + fn_1_28508(0.5f)));
    M726F(p, 0x38, f32) = 0.0f;
    M726F(p, 0x3C, f32) = 0.0f;
    M726F(p, 0x40, f32) = 0.0f;
    M726F(p, 0x2C, f32) = 100.0f * (0.2f + fn_1_28508(0.1f));
    M726F(p, 0x34, f32) = 0.017453292f * fn_1_28508(360.0f);
    c = lbl_1_rodata_A44[fn_1_2845C() & 3];
    M726F(p, 0x44, u8) = c[0];
    M726F(p, 0x45, u8) = c[1];
    M726F(p, 0x46, u8) = c[2];
    M726F(p, 0x47, u8) = c[3];
}

extern f32 lbl_1_rodata_A08;
extern f32 lbl_1_rodata_A10;
extern f64 lbl_1_rodata_A18;
extern f32 lbl_1_rodata_A20;
extern f32 lbl_1_rodata_A54;
extern f32 lbl_1_rodata_A58;
extern f32 lbl_1_rodata_A5C;
extern f32 lbl_1_rodata_A60;
extern f32 lbl_1_rodata_A64;
extern f32 lbl_1_rodata_A68;
extern f32 lbl_1_rodata_A6C;
extern f32 lbl_1_rodata_A70;
extern f32 lbl_1_rodata_A74;
extern f64 lbl_1_rodata_A78;
extern f32 lbl_1_rodata_A80;
extern f32 lbl_1_rodata_A84;

/* Fire particle spawn: creates the Hu3D particle for this effect (anim, 0x40 entries, hook
 * fn_1_10F28), places the model at pos/rot and gives each entry a random start (same respawn as
 * fn_1_10F78, plus a per-index height). */
/* fn_1_10BC0 0x10BC0: hand */
M726PARTICLE *fn_1_10BC0(M726PARTICLE *thisP, ANIMDATA *anim, Vec *pos, Vec *rot)
{
    s32 mdl;
    u8 *p;
    u8 *end;
    s32 i;
    u8 *c;

    fn_1_20BC0((M726OBJ *)thisP, 3);
    thisP->vtbl = lbl_1_data_730;
    mdl = Hu3DParticleCreate(anim, 0x40);
    thisP->particle = (HU3D_PARTICLE *)Hu3DData[(s16)mdl].hookData;
    thisP->particle->work = thisP;
    Hu3DParticleHookSet(mdl, fn_1_10F28);
    Hu3DParticleColSet(mdl, 0xD0, 0xFF, 0xFF);
    Hu3DParticleBlendModeSet(mdl, 0);
    Hu3DModelLayerSet(mdl, 2);
    Hu3DModelCameraSet(mdl, 1);
    Hu3DModelPosSetV(mdl, pos);
    Hu3DModelRotSetV(mdl, rot);
    thisP->model = mdl;
    p = (u8 *)thisP->particle->data;
    end = (u8 *)thisP->particle->data + thisP->particle->maxCnt * 0x48;
    for (i = 0; p != end; p += 0x48, i++) {
        M726F(p, 0x0, s16) = 0;
        M726F(p, 0x8, f32) = 0.016666666666666666 * fn_1_28540(-20.0f, 20.0f);
        M726F(p, 0xC, f32) = 0.016666666666666666 * -(20.0f + fn_1_28508(180.0f));
        M726F(p, 0x10, f32) = 0.016666666666666666 * (100.0f * (0.5f + fn_1_28508(0.5f)));
        M726F(p, 0x38, f32) = 0.0f;
        M726F(p, 0x3C, f32) = 0.0f;
        M726F(p, 0x40, f32) = 0.0f;
        M726F(p, 0x2C, f32) = 100.0f * (0.2f + fn_1_28508(0.1f));
        M726F(p, 0x34, f32) = 0.017453292f * fn_1_28508(360.0f);
        c = lbl_1_rodata_A44[fn_1_2845C() & 3];
        M726F(p, 0x44, u8) = c[0];
        M726F(p, 0x45, u8) = c[1];
        M726F(p, 0x46, u8) = c[2];
        M726F(p, 0x47, u8) = c[3];
        M726F(p, 0x3C, f32) = 12.0f * -i;
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_10EAC 0x10EAC: from near 1.00 m784DLL:fn_1_27AC */
M726PARTICLE *fn_1_10EAC(M726PARTICLE *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = lbl_1_data_730;
        thisP->particle->work = NULL;
        Hu3DModelKill(thisP->model);
        fn_1_20C9C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_10F24 0x10F24: hand */
void fn_1_10F24(void)
{
}

#pragma dont_inline on
/* fn_1_10F28 0x10F28: from near 1.00 m737DLL:fn_1_38AC */
/* Fire particle hook. */
void fn_1_10F28(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    void *work = pt->work;

    fn_1_10F78(work, model, pt, mtx);
}


/* Fire particle update: walks pt->data (maxCnt entries of HU3D_PARTICLE_DATA, 0x48 bytes): time 0
 * falls under gravity until the particle is below the floor line, time 1 fades alpha, anything
 * else respawns the entry with random velocity, scale, rotation and colour. */
/* fn_1_10F78 0x10F78: hand */
#pragma push
#pragma cplusplus reset
#pragma dont_inline off
void fn_1_10F78(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d = pt->data;
    HU3D_PARTICLE_DATA *end = pt->data + pt->maxCnt;
    f32 oldVy;
    f32 dy;
    s32 a;
    GXColor *col;

    for (; d != end; d++) {
        if (d->time == 0) {
            if (d->pos.y > -300.0f) {
                oldVy = d->vel.y;
                d->vel.y += -0.27240694f;
                dy = 0.5f * (oldVy + d->vel.y);
                d->zRot += 0.017453292f;
                d->scale += 1.0f;
                d->pos.x += d->vel.x;
                d->pos.y += dy;
                d->pos.z += d->vel.z;
            } else {
                d->time++;
            }
        } else if (d->time == 1) {
            a = d->color.a;
            a -= 16;
            if (a < 0) {
                a = 0;
                d->time++;
            }
            d->color.a = a;
        } else {
            d->time = 0;
            d->vel.x = (1.0 / 60.0) * fn_1_28540(-20.0f, 20.0f);
            d->vel.y = (1.0 / 60.0) * -(20.0f + fn_1_28508(180.0f));
            d->vel.z = (1.0 / 60.0) * (100.0f * (0.5f + fn_1_28508(0.5f)));
            d->pos.x = 0.0f;
            d->pos.y = 0.0f;
            d->pos.z = 0.0f;
            d->scale = 100.0f * (0.2f + fn_1_28508(0.1f));
            d->zRot = 0.017453292f * fn_1_28508(360.0f);
            col = (GXColor *)lbl_1_rodata_A44[fn_1_2845C() & 3];
            d->color.r = col->r;
            d->color.g = col->g;
            d->color.b = col->b;
            d->color.a = col->a;
        }
    }
    DCStoreRangeNoSync(pt->data, pt->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}
#pragma pop

extern f32 lbl_1_rodata_A98;
extern f32 lbl_1_rodata_A9C;
extern f32 lbl_1_rodata_AA0;
extern u8 lbl_1_rodata_A88[4][4];

/* fn_1_1127C 0x1127C: hand */
void fn_1_1127C(void *unused, HU3D_PARTICLE_DATA *p)
{
    f64 vy;
    f64 r2;
    f64 r1;
    u8 *c;

    p->time = 0;
    vy = lbl_1_rodata_A18 * (lbl_1_rodata_A58 + fn_1_28508(lbl_1_rodata_A5C));
    p->vel.x = lbl_1_rodata_A08;
    p->vel.y = vy;
    p->vel.z = lbl_1_rodata_A08;
    r1 = fn_1_28540(lbl_1_rodata_A98, lbl_1_rodata_A9C);
    r2 = fn_1_28540(lbl_1_rodata_A98, lbl_1_rodata_A9C);
    p->pos.x = r2;
    p->pos.y = lbl_1_rodata_A08;
    p->pos.z = r1;
    p->scale = lbl_1_rodata_A60 * (lbl_1_rodata_AA0 + fn_1_28508(lbl_1_rodata_A64));
    p->zRot = lbl_1_rodata_A6C * fn_1_28508(lbl_1_rodata_A70);
    c = lbl_1_rodata_A88[fn_1_2845C() & 3];
    p->color.r = c[0];
    p->color.g = c[1];
    p->color.b = c[2];
    p->color.a = c[3];
}

/* Fire particle spawn (variant of fn_1_10BC0): creates the Hu3D particle with hook fn_1_11748 and
 * places the model at pos; every entry is respawned as in fn_1_11798. */
/* fn_1_1142C 0x1142C: hand */
M726PARTICLE *fn_1_1142C(M726PARTICLE *this, ANIMDATA *anim, HuVecF *pos)
{
    HU3D_PARTICLE_DATA *p;
    HU3D_PARTICLE_DATA *end;
    s32 id;
    s32 i;

    fn_1_20BC0((M726OBJ *)this, 3);
    this->vtbl = lbl_1_data_720;
    id = Hu3DParticleCreate(anim, 0x40);
    this->particle = M726F(&Hu3DData[(HU3D_MODELID)id], 0x120, HU3D_PARTICLE *);
    this->particle->work = this;
    Hu3DParticleHookSet((HU3D_MODELID)id, fn_1_11748);
    Hu3DParticleColSet((HU3D_MODELID)id, 0xFF, 0xFF, 0xFF);
    Hu3DParticleBlendModeSet((HU3D_MODELID)id, 0);
    Hu3DModelLayerSet((HU3D_MODELID)id, 2);
    Hu3DModelCameraSet((HU3D_MODELID)id, 1);
    Hu3DModelPosSetV((HU3D_MODELID)id, pos);
    this->model = id;

    p = this->particle->data;
    end = this->particle->data + this->particle->maxCnt;
    i = 0;
    while (p != end) {
        u8 *c;
        f64 vy;
        f64 r2;
        f64 r1;

        p->time = 0;
        vy = lbl_1_rodata_A18 * (lbl_1_rodata_A58 + fn_1_28508(lbl_1_rodata_A5C));
        p->vel.x = lbl_1_rodata_A08;
        p->vel.y = vy;
        p->vel.z = lbl_1_rodata_A08;
        r1 = fn_1_28540(lbl_1_rodata_A98, lbl_1_rodata_A9C);
        r2 = fn_1_28540(lbl_1_rodata_A98, lbl_1_rodata_A9C);
        p->pos.x = r2;
        p->pos.y = lbl_1_rodata_A08;
        p->pos.z = r1;
        p->scale = lbl_1_rodata_A60 * (lbl_1_rodata_AA0 + fn_1_28508(lbl_1_rodata_A64));
        p->zRot = lbl_1_rodata_A6C * fn_1_28508(lbl_1_rodata_A70);
        c = lbl_1_rodata_A88[fn_1_2845C() & 3];
        p->color.r = c[0];
        p->color.g = c[1];
        p->color.b = c[2];
        p->color.a = c[3];
        p++;
        i++;
    }
    return this;
}

#pragma dont_inline reset
/* fn_1_116CC 0x116CC: from near 1.00 m784DLL:fn_1_27AC */
M726PARTICLE *fn_1_116CC(M726PARTICLE *this, s16 del)
{
    if (this != 0) {
        this->vtbl = lbl_1_data_720;
        this->particle->work = NULL;
        Hu3DModelKill(this->model);
        fn_1_20C9C(this, 0);
        if (del > 0) {
            OpDelete(this);
        }
    }
    return this;
}

#pragma dont_inline on
/* fn_1_11744 0x11744: hand */
void fn_1_11744(void)
{
}

#pragma dont_inline on
/* fn_1_11748 0x11748: from near 1.00 m737DLL:fn_1_38AC */
/* Fire particle hook. */
void fn_1_11748(HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    void *work = pt->work;

    fn_1_11798(work, model, pt, mtx);
}

extern f32 lbl_1_rodata_A98;
extern f32 lbl_1_rodata_A9C;
extern f32 lbl_1_rodata_AA0;
extern f32 lbl_1_rodata_AA4;
extern f32 lbl_1_rodata_AA8;
extern f32 lbl_1_rodata_AAC;
extern u8 lbl_1_rodata_A88[4][4];

/* Fire particle update (variant of fn_1_10F78): an entry above the floor line (pos.y < AA4) falls
 * under gravity and fades in (alpha +8, capped at 0xA0); otherwise it waits. Time 1 fades out,
 * anything else respawns it at the origin with random velocity, scale, rotation and colour. */
/* fn_1_11798 0x11798: hand */
#pragma push
#pragma cplusplus reset
#pragma dont_inline off
void fn_1_11798(void *work, HU3D_MODEL *model, HU3D_PARTICLE *pt, Mtx mtx)
{
    HU3D_PARTICLE_DATA *d = pt->data;
    HU3D_PARTICLE_DATA *end = pt->data + pt->maxCnt;
    f32 oldVy;
    f32 dy;
    s32 a;
    s32 b;
    f64 spd;
    f64 rx;
    f64 rz;
    u8 *col;

    for (; d != end; d++) {
        if (d->time == 0) {
            if (d->pos.y < 40.0f) {
                oldVy = d->vel.y;
                d->vel.y += 0.27240694f;
                dy = 0.5f * (oldVy + d->vel.y);
                d->zRot += 0.017453292f;
                d->scale += 2.0f;
                d->pos.x += d->vel.x;
                d->pos.y += dy;
                d->pos.z += d->vel.z;
                a = d->color.a;
                a += 8;
                if (a > 0xA0) {
                    a = 0xA0;
                }
                d->color.a = a;
            } else {
                d->time++;
            }
        } else if (d->time == 1) {
            b = d->color.a;
            b -= 16;
            if (b < 0) {
                b = 0;
                d->time++;
            }
            d->color.a = b;
        } else {
            d->time = 0;
            spd = (1.0 / 60.0) * (20.0f + fn_1_28508(180.0f));
            d->vel.x = 0.0f;
            d->vel.y = spd;
            d->vel.z = 0.0f;
            rz = fn_1_28540(-50.0f, 50.0f);
            rx = fn_1_28540(-50.0f, 50.0f);
            d->pos.x = rx;
            d->pos.y = 0.0f;
            d->pos.z = rz;
            d->scale = 100.0f * (0.4f + fn_1_28508(0.2f));
            d->zRot = 0.017453292f * fn_1_28508(360.0f);
            col = lbl_1_rodata_A88[fn_1_2845C() & 3];
            d->color.r = col[0];
            d->color.g = col[1];
            d->color.b = col[2];
            d->color.a = col[3];
        }
    }
    DCStoreRangeNoSync(pt->data, pt->maxCnt * sizeof(HU3D_PARTICLE_DATA));
}
#pragma pop

#pragma dont_inline off
/* fn_1_11AB8 0x11AB8: hand */
void *fn_1_11AB8(void *thisP, s16 del)
{
    if (thisP != 0) {
        M726F(thisP, 0x8, void *) = lbl_1_data_740;
        if ((u8 *)thisP + 0x10 != 0) {
            if ((u8 *)thisP + 0x10 != 0) {
                fn_1_24CF4((M726MODELREC *)((u8 *)thisP + 0x10), -1);
            }
        }
        fn_1_20C9C(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_11B40 0x11B40: from near 1.00 m783DLL:fn_1_E4AC */
/* Player order by group: ids sorted by (group << 16 | id), keeps the low 3 bits (the ids). */
void fn_1_11B40(s32 *arr, s32 n)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < n; i++) {
        arr[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_11F44(arr, arr + n);
    for (j = 0; j < n; j++) {
        arr[j] &= 7;
    }
    for (k = 0; k < n; k++) {
    }
}

#pragma dont_inline off
/* fn_1_11BF4 0x11BF4: from near 1.00 m783DLL:fn_1_E718 */
void fn_1_11BF4(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_11F44(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 2; l++) {
        out[l] = tmp[l];
    }
}

#pragma dont_inline off
/* fn_1_11CD0 0x11CD0: from near 1.00 m783DLL:fn_1_E718 */
void fn_1_11CD0(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_11F44(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

#pragma dont_inline off
/* fn_1_11DAC 0x11DAC: from near 1.00 m783DLL:fn_1_E718 */
void fn_1_11DAC(s32 *out)
{
    s32 tmp[4];
    s32 i;
    s32 j;
    s32 k;
    s32 l;

    for (i = 0; i < 4; i++) {
        tmp[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_11F44(tmp, tmp + 4);
    for (j = 0; j < 4; j++) {
        tmp[j] &= 7;
    }
    for (k = 0; k < 4; k++) {
    }
    for (l = 0; l < 4; l++) {
        out[l] = tmp[l];
    }
}

#pragma dont_inline on
/* Sorts all 8 board players in place (called by the world init to get the slot order). */
void fn_1_11E88(s32 *out)
{
    s32 i;
    s32 j;
    s32 k;

    for (i = 0; i < 8; i++) {
        out[i] = i | (GwPlayerConf[i].grp << 16);
    }
    fn_1_11F44(out, out + 8);
    for (j = 0; j < 8; j++) {
        out[j] &= 7;
    }
    for (k = 0; k < 8; k++) {
    }
}

#pragma dont_inline on
/* fn_1_11F44 0x11F44: from near 1.00 m783DLL:fn_1_E8B0 */
/* Quicksort (n <= 20: selection sort); the pivot offset cycles through bss_150. */
#pragma dont_inline off
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_11F44 {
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
extern "C" void fn_1_129AC(s32 *first, s32 *last);
extern "C" void fn_1_121A8(s32 *first, s32 *second, s32 *third);
extern "C" s32 *fn_1_12298(s32 *first, s32 *last, const before_pivot &pred);
extern "C" s32 *fn_1_125C4(s32 *first, s32 *last, const not_after_pivot &pred);
extern "C" s32 lbl_1_bss_50;
extern "C" s8 lbl_1_bss_54;
extern "C" void fn_1_11F44(s32 *first, s32 *last)
{
    for (;;) {
        s32 length = last - first;
        if (length <= 1) {
            return;
        }
        if (length <= 20) {
            fn_1_129AC(first, last);
            return;
        }
        if (!lbl_1_bss_54) { /* the static sample offset is set on the first use */
            lbl_1_bss_50 = -4;
            lbl_1_bss_54 = 1;
        }
        s32 *left = first + (length / 4 + lbl_1_bss_50 % 5);
        if (++lbl_1_bss_50 >= 5) {
            lbl_1_bss_50 = -4;
        }
        const s32 cycle = 5;
        s32 *right = first + (length * 3 / 4 + lbl_1_bss_50 % cycle);
        if (++lbl_1_bss_50 >= 5) {
            lbl_1_bss_50 = -4;
        }
        s32 *pivot = last - 1;
        fn_1_121A8(left, right, pivot);
        sort_less before;
        left = fn_1_12298(first, pivot, before_pivot(before, *pivot));
        if (left == first) {
            iter_swap(left, pivot);
            ++left;
            sort_less after;
            left = fn_1_125C4(left, last, not1(after_pivot(after, *first)));
            first = left;
        } else if (left - first < last - left) {
            fn_1_11F44(first, left);
            first = left;
        } else {
            fn_1_11F44(left, last);
            last = left;
        }
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma auto_inline off
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_121A8 0x121A8: from near 1.00 m783DLL:fn_1_EB14 */
/* Median of three: orders a, b, c around the pivot c. */
void fn_1_121A8(s32 *a, s32 *b, s32 *c)
{
    s32 ac;
    s32 cb;

    ac = !(*c < *a);
    cb = !(*b < *c);
    if ((u8)ac == 0 || (u8)cb == 0) {
        if ((u8)ac == 0 && (u8)cb == 0) {
            M726_SWAP(a, b);
        } else {
            if (*b < *a) {
                M726_SWAP(a, b);
            }
            if ((u8)ac) {
                M726_SWAP(b, c);
            } else {
                M726_SWAP(a, c);
            }
        }
    }
}

#pragma dont_inline off
/* fn_1_12298 0x12298: from near 1.00 m783DLL:fn_1_EC04 */
/* Partition with the predicate x < *piv. */
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_12298 {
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
extern "C" s32 *fn_1_12298(s32 *first, s32 *last, const before_pivot &pred)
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
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_125C4 0x125C4: from near 1.00 m783DLL:fn_1_EF30 */
/* Same partition with the predicate !(*piv < x). */
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_125C4 {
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
extern "C" s32 *fn_1_125C4(s32 *first, s32 *last, const not_after_pivot &pred)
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
#pragma auto_inline off

#pragma dont_inline on
/* fn_1_129AC 0x129AC: from near 1.00 m783DLL:fn_1_F318 */
/* Selection sort. */
void fn_1_129AC(s32 *first, s32 *last)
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
                M726_SWAP(m3, first);
            }
            first++;
        }
    }
}

#pragma dont_inline off
#pragma auto_inline reset
/* First camera whose bit is set in mask. */
HU3D_CAMERA *fn_1_12A4C(u16 mask)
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

#pragma dont_inline off
M726SNDVIEW *fn_1_12AB0(u16 mask)
{
    s32 i;
    M726SNDVIEW *v;

    v = lbl_1_data_750;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            return v;
        }
    }
    return lbl_1_data_750;
}

#pragma dont_inline off
/* Projects a world position into the camera: out = (x / (tan * z * aspect), y / (tan * z), -z), returns the distance. */
f32 fn_1_12B14(Vec *pos, Vec *out, HU3D_CAMERA *cam, M726SNDVIEW *view)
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

#pragma dont_inline off
/* Distance to a position -> an eased value in [lo, hi] (squared falloff between near and far). */
s32 fn_1_12C68(f32 dist)
{
    M726RANGE *r = &lbl_1_data_810;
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

#pragma dont_inline off
/* fn_1_12D5C 0x12D5C: from near 1.00 m784DLL:fn_1_BF60 */
/* Maps a -1..1 screen position to lo..hi, clamped. */
s16 fn_1_12D5C(f32 *x, s32 *range)
{
    s32 mid = (range[1] + range[0]) / 2;
    s32 half = (range[1] - range[0]) / 2;
    s32 v = (s32)((f32)mid + (f32)half * *x);

    return v < range[0] ? range[0] : (v > range[1] ? range[1] : v);
}

#pragma auto_inline off

#pragma dont_inline off
/* fn_1_12E4C 0x12E4C: from near 1.00 m784DLL:fn_1_C078 */
void fn_1_12E4C(s32 id)
{
    HuAudFXPlay(id);
}

#pragma dont_inline off
/* fn_1_12E74 0x12E74: from near 1.00 m784DLL:fn_1_C078 */
void fn_1_12E74(s32 id)
{
    HuAudFXStop(id);
}

#pragma dont_inline off
/* Sets the distance range table (data_710). */
void fn_1_12E9C(s32 lo, s32 hi, f32 far, f32 near)
{
    M726RANGE *r = &lbl_1_data_810;

    r->lo = lo;
    r->hi = hi;
    r->near = near;
    r->far = far;
}

#pragma dont_inline on
/* fn_1_12EC8 0x12EC8: hand */
void fn_1_12EC8(void)
{
}

#pragma dont_inline off
#pragma auto_inline reset
/* Sets the view entries of every camera bit in mask. */
void fn_1_12ECC(u16 mask, s32 lo, s32 hi, f32 aspect)
{
    M726SNDVIEW *v;
    s32 i;

    v = lbl_1_data_750;
    for (i = 0; i < 16; i++, v++) {
        if (mask & (1u << i)) {
            v->lo = lo;
            v->hi = hi;
            v->aspect = aspect;
        }
    }
}

#pragma dont_inline off
/* fn_1_12F2C 0x12F2C: from near 1.00 m784DLL:fn_1_C130 */
/* View layouts by player count / split mode. */
void fn_1_12F2C(s32 layout)
{
    switch (layout) {
    case 0:
        fn_1_12ECC(1, 0x30, 0x50, 1.2f);
        break;
    case 1:
        fn_1_12ECC(3, 0x30, 0x50, 2.3999999f);
        break;
    case 2:
        fn_1_12ECC(1, 0x30, 0x40, 0.59999996f);
        fn_1_12ECC(2, 0x40, 0x50, 0.59999996f);
        break;
    case 3:
        fn_1_12ECC(5, 0x30, 0x40, 1.2f);
        fn_1_12ECC(0xA, 0x40, 0x50, 1.2f);
        break;
    case 4:
        fn_1_12ECC(1, 0x30, 0x38, 0.29999998f);
        fn_1_12ECC(2, 0x38, 0x40, 0.29999998f);
        fn_1_12ECC(4, 0x40, 0x48, 0.29999998f);
        fn_1_12ECC(8, 0x48, 0x50, 0.29999998f);
        break;
    }
}

#pragma auto_inline off

#pragma dont_inline off
/* fn_1_13354 0x13354: from near 1.00 m784DLL:fn_1_C558 */
/* Volume of a sound for a position seen by the cameras in mask. */
s32 fn_1_13354(u16 mask, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_12A4C(mask);
    Vec d;

    PSVECSubtract(&cam->pos, pos, &d);
    return fn_1_12C68(PSVECMag(&d));
}

#pragma dont_inline off
#pragma auto_inline reset
/* fn_1_134D8 0x134D8: from near 1.00 m784DLL:fn_1_C6DC */
s16 fn_1_134D8(u16 mask, Vec *pos)
{
    M726SNDVIEW *view = fn_1_12AB0(mask);
    Vec out;

    M726_Proj(pos, &out, fn_1_12A4C(mask), view);
    return fn_1_12D5C(&out.x, (s32 *)view);
}

#pragma auto_inline off

#pragma dont_inline off
/* fn_1_13770 0x13770: from near 1.00 m784DLL:fn_1_C974 */
/* Volume and pan of a sound at a position, written to *vol and *pan. */
void fn_1_13770(u16 mask, Vec *pos, s32 *vol, s32 *pan)
{
    M726SNDVIEW *view;
    Vec out;
    f32 dist;

    view = fn_1_12AB0(mask);
    dist = M726_Proj(pos, &out, fn_1_12A4C(mask), view);
    *vol = (s16)fn_1_12C68(dist);
    *pan = fn_1_12D5C(&out.x, (s32 *)view);
}

#pragma dont_inline off
/* fn_1_13B50 0x13B50: from near 1.00 m784DLL:fn_1_DDA4 */
void fn_1_13B50(u16 mask, s32 charNo, Vec *pos)
{
    HuAudFXPlayPan(charNo, fn_1_134D8(mask, pos));
}

#pragma dont_inline off
/* fn_1_13E10 0x13E10: from near 1.00 m784DLL:fn_1_D014 */
void fn_1_13E10(u16 mask, s32 id, Vec *pos, u16 delay)
{
    HuAudFXPlayDelayPan(id, fn_1_134D8(mask, pos), delay);
}

#pragma dont_inline off
/* fn_1_140D8 0x140D8: from near 1.00 m784DLL:fn_1_D2DC */
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_140D8 {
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
extern "C" CameraSoundParam lbl_1_data_750[16];
extern "C" SoundVolumeCurve lbl_1_data_810;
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
    CameraSoundParam *param = lbl_1_data_750;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_750;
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
    SoundVolumeCurve *param = &lbl_1_data_810;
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
extern "C" void fn_1_140D8(u16 mask, s32 id, const Vec *source)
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
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_144D0 0x144D0: from near 1.00 m784DLL:fn_1_D6D4 */
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_144D0 {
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
extern "C" CameraSoundParam lbl_1_data_750[16];
extern "C" SoundVolumeCurve lbl_1_data_810;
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
    CameraSoundParam *param = lbl_1_data_750;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_750;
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
    SoundVolumeCurve *param = &lbl_1_data_810;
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
extern "C" void fn_1_144D0(u16 mask, s32 id, const Vec *source, u16 delay)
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
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_148D0 0x148D0: from near 1.00 m784DLL:fn_1_DAD4 */
s16 fn_1_148D0(u16 mask, s32 id, Vec *pos)
{
    s32 pan;

    pan = fn_1_134D8(mask, pos);
    HuAudFXPanning(id, pan);
    return pan;
}

#pragma dont_inline off
/* fn_1_14BA0 0x14BA0: from near 1.00 m784DLL:fn_1_DDA4 */
void fn_1_14BA0(u16 mask, s32 charNo, Vec *pos)
{
    CharModelVoicePanSet(charNo, fn_1_134D8(mask, pos));
}

#pragma dont_inline off
/* fn_1_14E60 0x14E60: from near 1.00 m784DLL:fn_1_E064 */
s32 fn_1_14E60(u16 mask, s32 id, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_12A4C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_12C68(PSVECMag(&d));
    return HuAudFXVolSet(id, vol) == 0;
}

#pragma dont_inline off
/* fn_1_15000 0x15000: from near 1.00 m784DLL:fn_1_E204 */
void fn_1_15000(u16 mask, s32 charNo, Vec *pos)
{
    HU3D_CAMERA *cam = fn_1_12A4C(mask);
    Vec d;
    s32 vol;

    PSVECSubtract(&cam->pos, pos, &d);
    vol = fn_1_12C68(PSVECMag(&d));
    CharModelVoiceVolSet(charNo, vol);
}

#pragma dont_inline off
/* fn_1_15198 0x15198: from near 1.00 m784DLL:fn_1_E39C */
/* Pan and volume of a character voice at a position. */
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_15198 {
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
extern "C" CameraSoundParam lbl_1_data_750[16];
extern "C" SoundVolumeCurve lbl_1_data_810;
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
    CameraSoundParam *param = lbl_1_data_750;
    for (i = 0; i < 16; i++, param++) {
        if (mask & (1U << i)) {
            return param;
        }
    }
    return lbl_1_data_750;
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
    SoundVolumeCurve *param = &lbl_1_data_810;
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
extern "C" void fn_1_15198(u16 mask, s32 character, const Vec *source)
{
    CharModelVoicePanSet(character, soundPanAt(mask, source));
    CharModelVoiceVolSet(character, soundVolumeAt(mask, source));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma auto_inline off

#pragma dont_inline on
s32 fn_1_155E4(s32 id, s16 pitch)
{
    return HuAudFXPitchSet(id, pitch) == 0;
}

#pragma dont_inline on
/* fn_1_1561C 0x1561C: from near 1.00 m784DLL:fn_1_FCB0 */
void fn_1_1561C(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_58;
    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_58 = self;
            base = self;
            fn_1_163C8(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_1569C 0x1569C: from near 1.00 m784DLL:fn_1_FAD0 */
SPRCACHE *fn_1_1569C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_15F5C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline off
/* fn_1_15720 0x15720: from near 1.00 m784DLL:fn_1_FD30 */
void fn_1_15720(void)
{
    SPRCACHE *t = lbl_1_bss_58;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_15F5C(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_58 = NULL;
        }
        OpDelete(m);
    }
}

#pragma dont_inline off
/* fn_1_157BC 0x157BC: from near 1.00 m784DLL:fn_1_FBF0 */
/* Returns the cached sprite for a data number, loading and locking it on first use. */
#pragma auto_inline reset
ANIMDATA *fn_1_157BC(s32 id)
{
    SPRCACHE *m;
    ANIMDATA *anim;
    SPRPAIR *pr;
    ANIMDATA **vp;
    SPRNODE **er;
    SPRCACHE *a = lbl_1_bss_58;
    SPRCACHE *b = a;
    SPRITER cur;
    SPRITER it;
    SPRITER end;

    m = b;
    (SPRNODE *)fn_1_15E50(&it.n, m, &id);
    cur = it;
    er = SprRoot(m);
    end.n = (SPRNODE *)er;
    if (cur.n != end.n) {
        pr = &cur.n->pair;
        return pr->val;
    }
    anim = HuSprAnimRead(HuDataSelHeapReadNum(id, 0x10000000, HEAP_DATA));
    vp = (ANIMDATA **)&(REGPAIR *)fn_1_15D28((SPRCACHE *)((REGMAP *)m), (s32 *)&id)->val;
    *vp = anim;
    HuSprAnimLock(anim);
    return anim;
}
#pragma auto_inline off

#pragma dont_inline on
/* fn_1_1587C 0x1587C: from near 1.00 m784DLL:fn_1_FCB0 */
void fn_1_1587C(void)
{
    SPRCACHE *res;
    SPRCACHE *base;
    SPRCACHE *self;
    SPRCACHE *n;
    SPRCACHE *m;

    m = lbl_1_bss_58;
    if (m == 0) {
        u8 cmp[2];

        n = OpNew(0x10);
        if (n != 0) {
            self = n;
            lbl_1_bss_58 = self;
            base = self;
            fn_1_163C8(base, &cmp[0], &cmp[1]);
            res = self;
            n = res;
        }
    }
}

#pragma dont_inline off
/* fn_1_158FC 0x158FC: from near 1.00 m784DLL:fn_1_FD30 */
void fn_1_158FC(void)
{
    SPRCACHE *t = lbl_1_bss_58;
    SPRCACHE *m = t;

    if (m != 0) {
        if (m != 0) {
            if (m != 0) {
                SPRNODE **p = SprRoot(m);

                if (*p != 0) {
                    SPRNODE **q = SprRoot(m);

                    fn_1_15F5C(m, *q);
                }
            }
        }
        if (m != 0) {
            lbl_1_bss_58 = NULL;
        }
        OpDelete(m);
    }
}

#pragma dont_inline off
/* fn_1_15998 0x15998: from near 1.00 m784DLL:fn_1_FDCC */
typedef struct M783TIter_s {
    SPRNODE *n;
} M726TIT;

void fn_1_15998(s32 *ids, s32 volatile count) /* MATCH HACK */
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
        a = lbl_1_bss_58;
        b = a;
        m = b;
        m2 = m;
        fn_1_15E50(&it.n, m2, &k);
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
            vp = &fn_1_15D28(m3, &k)->val;
            vp2 = vp;
            *vp2 = anim;
            HuSprAnimLock(anim);
        }
    }
}

#pragma dont_inline off
/* fn_1_15A88 0x15A88: from near 1.00 m784DLL:fn_1_FEBC */
#pragma auto_inline reset
ANIMDATA *fn_1_15A88(s32 id)
{
    M726TIT end;
    M726TIT it;
    M726TIT cur;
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
        SPRCACHE *a = lbl_1_bss_58;
        SPRCACHE *b = a;

        m = b;
    }
    m2 = m;
    (struct M783TNode_s *)fn_1_15E50((SPRNODE * *)(&it.n), (SPRCACHE *)m2, &k);
    cur = it;
    e = m;
    {
        SPRNODE **er = &e->root;

        en = (SPRNODE *)er;
    }
    end.n = en;
    if (cur.n != end.n) {
        pp = &cur.n->pair;
        ret = (ANIMDATA *)pp->val;
    } else {
        anim = HuSprAnimRead(HuDataSelHeapReadNum(k, 0x10000000, HEAP_DATA));
        m3 = m;
        {
            ANIMDATA **vp = (ANIMDATA **)&(struct M783TPair_s *)fn_1_15D28((SPRCACHE *)m3, &k)->val;

            vp2 = vp;
        }
        *vp2 = anim;
        HuSprAnimLock(anim);
        ret = anim;
    }
    return ret;
}
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_15B64 0x15B64: from near 1.00 m784DLL:fn_1_FF98 */
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_15B64 {
struct ANIMDATA {
    s16 bankNum;
    s16 patNum;
    s16 bmpNum;
};
typedef pair<const s32, ANIMDATA *> __anim_entry;
typedef __tree<__anim_entry, __map_compare<s32, __anim_entry> > __anim_map;
extern "C" __iterator fn_1_15E50(__anim_map *self, const s32 &key);
extern "C" __anim_entry &fn_1_15D28(__anim_map *self, const s32 &key);
void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" ANIMDATA *HuSprAnimRead(void *data);
extern "C" void HuSprAnimLock(ANIMDATA *anim);
extern "C" void HuSprTexLoad(ANIMDATA *anim, s16 bmp, s16 texMap, s32 wrapS, s32 wrapT, s32 filter);
struct AnimCache {
    __anim_map entries;
    __iterator find(const s32 &key) { return fn_1_15E50(&entries, key); }
    __iterator end() { return entries.end(); }
    ANIMDATA *&operator[](const s32 &key) { return fn_1_15D28(&entries, key).second; }
};
extern "C" AnimCache *lbl_1_bss_58;
inline AnimCache *animCache()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_58;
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
extern "C" void fn_1_15B64(s32 id, s32 bitmap, s32 texMap, s32 wrapS, s32 wrapT)
{
    ANIMDATA *anim = readAnim(id);
    s32 index = bitmap < 0 ? 0 : (bitmap >= anim->bmpNum ? anim->bmpNum - 1 : bitmap);
    HuSprTexLoad(anim, index, texMap, wrapS, wrapT, 1);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_15CAC 0x15CAC: from near 1.00 m784DLL:fn_1_100E0 */
SPRCACHE *fn_1_15CAC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_15F5C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}


#pragma auto_inline reset
/* Key comparator (std::less<int>). */
#pragma dont_inline off
static u8 SprLess(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline reset

#pragma dont_inline off
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_15D28 {
extern "C" __int_map::node *fn_1_16408(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_15D28(__int_map *self, const s32 &key)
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
        return fn_1_16408(self, parent, left, first, __int_pair(key, 0))->value;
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
namespace __fn_1_15E50 {
extern "C" __iterator fn_1_15E50(__int_map *self, const s32 &key)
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
#pragma auto_inline off
#pragma dont_inline on
/* fn_1_15F5C 0x15F5C: near 1.00 m784DLL:fn_1_1C7D8 + */
/* Frees a subtree (post order). The caller checks for null. */
void fn_1_15F5C(SPRCACHE *m, SPRNODE *volatile n)
{
    if (n->left != 0) {
        SPRNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_15F5C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_15F5C(m, (c)->right);      }      fn_1_16BCC((SPRCACHE *)(fn_1_163C4(m)), (SPRPAIR *)(&(c)->pair));      fn_1_16BA4(fn_1_163BC((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_15F5C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_15F5C(m, (c)->right);      }      fn_1_16BCC((SPRCACHE *)(fn_1_163C4(m)), (SPRPAIR *)(&(c)->pair));      fn_1_16BA4(fn_1_163BC((SPRCACHE *)m), (c), 1);      }      fn_1_163C4(m);      fn_1_163BC((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_15F5C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_15F5C(m, (c)->right);      }      fn_1_16BCC((SPRCACHE *)(fn_1_163C4(m)), (SPRPAIR *)(&(c)->pair));      fn_1_16BA4(fn_1_163BC((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_15F5C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_15F5C(m, (c)->right);      }      fn_1_16BCC((SPRCACHE *)(fn_1_163C4(m)), (SPRPAIR *)(&(c)->pair));      fn_1_16BA4(fn_1_163BC((SPRCACHE *)m), (c), 1);      }      fn_1_163C4(m);      fn_1_163BC((SPRCACHE *)m);      OpDelete(b);      }      fn_1_16BA0((SPRCACHE *)m);      fn_1_16B9C(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        SPRNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          SPRNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_15F5C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_15F5C(m, (c)->right);      }      fn_1_16BCC((SPRCACHE *)(fn_1_163C4(m)), (SPRPAIR *)(&(c)->pair));      fn_1_16BA4(fn_1_163BC((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_15F5C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_15F5C(m, (c)->right);      }      fn_1_16BCC((SPRCACHE *)(fn_1_163C4(m)), (SPRPAIR *)(&(c)->pair));      fn_1_16BA4(fn_1_163BC((SPRCACHE *)m), (c), 1);      }      fn_1_163C4(m);      fn_1_163BC((SPRCACHE *)m);      OpDelete(b);      }      if ((a)->right != 0) {          SPRNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          SPRNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_15F5C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_15F5C(m, (c)->right);      }      fn_1_16BCC((SPRCACHE *)(fn_1_163C4(m)), (SPRPAIR *)(&(c)->pair));      fn_1_16BA4(fn_1_163BC((SPRCACHE *)m), (c), 1);      }      if ((b)->right != 0) {          SPRNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_15F5C(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_15F5C(m, (c)->right);      }      fn_1_16BCC((SPRCACHE *)(fn_1_163C4(m)), (SPRPAIR *)(&(c)->pair));      fn_1_16BA4(fn_1_163BC((SPRCACHE *)m), (c), 1);      }      fn_1_163C4(m);      fn_1_163BC((SPRCACHE *)m);      OpDelete(b);      }      fn_1_16BA0((SPRCACHE *)m);      fn_1_16B9C(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline on
void *fn_1_163BC(SPRCACHE *m)
{
    return &m->root;
}

#pragma dont_inline on
void *fn_1_163C4(void *a)
{
    return a;
}

#pragma dont_inline on
void fn_1_163C8(SPRCACHE *m, u8 *cmp, u8 *cmp2)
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

#pragma dont_inline reset
/* fn_1_16408 0x20A50: from near 1.00 m784DLL:fn_1_1CF40 */
#pragma dont_inline off
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_16408 {
extern "C" char lbl_1_data_83B[];
extern "C" void fn_1_16570(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_820[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_83B> __map_lbl_1_data_83B;
extern "C" __map_lbl_1_data_83B::node *fn_1_16408(__map_lbl_1_data_83B *self, __map_lbl_1_data_83B::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_820);
    }
    __map_lbl_1_data_83B::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16570(added, self->root());
    if (first) {
        self->ordering_first.second() = added;
    }
    return added;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma auto_inline off
#pragma dont_inline reset


#pragma dont_inline off
/* fn_1_16570 0x16570: from near 1.00 m784DLL:fn_1_109A4 */
#pragma auto_inline reset
#pragma cplusplus on
namespace std {
namespace __fn_1_16570 {
extern "C" void fn_1_16A78(__node_base *p, __node_base *&root);
extern "C" void fn_1_169B0(__node_base *p, __node_base *&root);
extern "C" void fn_1_16570(__node_base *p, __node_base *root)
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
                    fn_1_16A78(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_169B0(p->parent->parent, root);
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
                    fn_1_169B0(p, root);
                }
                p->parent->set_color(black);
                p->parent->parent->set_color(red);
                fn_1_16A78(p->parent->parent, root);
            }
        }
    }
    root->set_color(black);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma auto_inline off

#pragma dont_inline off
/* fn_1_169B0 0x169B0: from near 1.00 m784DLL:fn_1_10EAC */
/* Left rotation: the right child moves up. */
void fn_1_169B0(SPRNODE *x, SPRNODE **root)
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

#pragma dont_inline off
/* fn_1_16A78 0x16A78: from near 1.00 m784DLL:fn_1_10EAC */
/* Left rotation: the right child moves up. */
void fn_1_16A78(SPRNODE *x, SPRNODE **root)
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
/* Sprite cache holder release: clears the singleton. */
SPRCACHE *fn_1_16B40(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        lbl_1_bss_58 = NULL;
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* fn_1_16B9C 0x16B9C: hand */
void fn_1_16B9C(void *p)
{
}

#pragma dont_inline on
/* fn_1_16BA0 0x16BA0: hand */
void fn_1_16BA0(SPRCACHE *m)
{
}

#pragma dont_inline on
/* operator delete(allocator, ptr). */
void fn_1_16BA4(void *alloc, void *p, s32 n)
{
    OpDelete(p);
}

#pragma dont_inline on
/* fn_1_16BCC 0x16BCC: hand */
void fn_1_16BCC(SPRCACHE *m, SPRPAIR *p)
{
}

#pragma dont_inline on
/* operator new: heap 0 for mode 0, otherwise heap 2. */
void *fn_1_16BD0(s32 size)
{
    void *p;

    switch (lbl_1_rodata_B30) {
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

#pragma dont_inline on
/* Creates the operator new heap (0x20000 bytes) on first use. */
void fn_1_16C54(void)
{
    if (lbl_1_bss_60 == 0) {
        s32 size = lbl_1_rodata_8D0;
        void *mem;

        switch (lbl_1_rodata_B30) {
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

            lbl_1_bss_60 = fn_1_170C4(m2, size);
        }
    }
}

#pragma optimization_level 4
#pragma dont_inline on
#pragma dont_inline off
#pragma auto_inline reset
/* MSL __ptmf_test. */
asm s32 fn_1_16D20(M726DELEGATE *m)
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
#pragma auto_inline off
#pragma dont_inline reset

#pragma dont_inline on
#pragma auto_inline reset
/* MSL __ptmf_cmpr. */
asm u8 fn_1_16D50(M726DELEGATE *a, M726DELEGATE *b)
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
#pragma auto_inline off

#pragma optimization_level reset
#pragma dont_inline on
/* Member call thunks. */
asm void fn_1_16D8C(void)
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

#pragma dont_inline on
asm void fn_1_16DC0(void)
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

#pragma dont_inline on
/* __ptmf_scall 0x16DF4: from m784DLL */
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

#pragma dont_inline on
asm void fn_1_16E1C(void)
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
/* Binds a ptmf to an object adjustment. */
M726DELEGATE *fn_1_16E44(s32 adj, M726DELEGATE *src, M726DELEGATE *dst)
{
    dst->adj = src->adj + adj;
    dst->vidx = src->vidx;
    dst->fn = src->fn;
    return dst;
}

#pragma dont_inline on
/* OpNew 0x16E68: from m784DLL */
/* ---- operator new / delete on the free-list heap ---- */
void *OpNew(u32 size)
{
    void *p;

    if (lbl_1_bss_60 == 0) {
        fn_1_16C54();
    }
    p = fn_1_172B4(lbl_1_bss_60, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_858, lbl_1_data_864, 0x20);
    return p;
}

#pragma dont_inline on
void *fn_1_16EE8(u32 size)
{
    void *p;

    if (lbl_1_bss_60 == 0) {
        fn_1_16C54();
    }
    p = fn_1_172B4(lbl_1_bss_60, size);
    p != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_858, lbl_1_data_864, 0x20);
    return p;
}

#pragma dont_inline on
/* OpDelete 0x16F68: from m784DLL */
void OpDelete(void *ptr)
{
    lbl_1_bss_60 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_86C, lbl_1_data_864, 0x26);
    fn_1_17114(lbl_1_bss_60, ptr);
}

#pragma dont_inline on
/* OpDeleteArr 0x16FCC: from m784DLL */
void OpDeleteArr(void *ptr)
{
    lbl_1_bss_60 != 0 ? (void)0 : __msl_assertion_failed(lbl_1_data_86C, lbl_1_data_864, 0x26);
    fn_1_17114(lbl_1_bss_60, ptr);
}

#pragma dont_inline on
/* Takes a block from the free list: splits it when the remainder can hold a header. */
void *fn_1_17030(OPHEAP *h, HEAPBLK *blk, s32 size)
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

#pragma dont_inline on
OPHEAP *fn_1_170C4(void *mem, s32 size)
{
    OPHEAP *h = mem;

    size -= 0xC;
    fn_1_1723C(h, (u8 *)h + 0xC, size);
    return h;
}

#pragma dont_inline on
/* fn_1_17114 0x17114: from near 1.00 m784DLL:fn_1_11548 */
/* Frees a block and merges it with free neighbours. */
void fn_1_17114(OPHEAP *h, void *p)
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
        fn_1_171F8(h, prev);
    }
    next = blk->next;
    if (next->size > 0 && next < blk) {
        next->size += blk->size;
        next->prev = blk->prev;
        next->prev->next = next;
        fn_1_171F8(h, blk);
    }
}

#pragma dont_inline on
/* Unlinks a block from the free list. */
void fn_1_171F8(OPHEAP *h, HEAPBLK *blk)
{
    HEAPBLK **link;

    h->count--;
    link = &h->freeHead;
    while (*link != blk) {
        link = &(*link)->nextFree;
    }
    *link = blk->nextFree;
}

#pragma dont_inline on
void fn_1_1723C(OPHEAP *h, void *base0, s32 size)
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

#pragma dont_inline on
void *fn_1_172B4(OPHEAP *h, u32 n)
{
    s32 t = ((n + 0x1F) & ~0x1F) + 0x20;

    n = t;
    return fn_1_17030(h, fn_1_1731C(h, n), n);
}

#pragma dont_inline on
/* First fit search of the free list. */
HEAPBLK *fn_1_1731C(OPHEAP *h, s32 size)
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

#pragma dont_inline off
/* fn_1_17374 0x17374: hand */
M726VPAD *fn_1_17374(M726VPAD *vp, u16 camBit, f32 start)
{
    vp->camBit = (u16)camBit;
    fn_1_17AB4(&vp->angle, -3.1415927f, 3.1415927f, start);
    vp->stickX = 0.0f;
    vp->stickY = 0.0f;
    vp->btnDown = 0;
    vp->btn = 0;
    return vp;
}

#pragma dont_inline on
void *fn_1_17408(void *thisP, s16 del)
{
    if (thisP != 0) {
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* Resets the pad to a heading with no input. */
void fn_1_17454(M726VPAD *vp, f32 angle)
{
    fn_1_17924(&vp->angle, angle);
    vp->stickX = 0.0f;
    vp->stickY = 0.0f;
    vp->btnDown = 0;
    vp->btn = 0;
}

#pragma dont_inline reset
#pragma auto_inline reset
#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
void fn_1_174BC(M726VPAD *vp, u32 bits)
{
    vp->btn |= bits;
}
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2

#pragma dont_inline reset
#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
void fn_1_174CC(M726VPAD *vp, u32 bits)
{
    vp->btnDown |= bits;
}
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2

#pragma dont_inline reset
#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
/* Press B (PAD_BUTTON_B) this frame. */
void fn_1_174DC(M726VPAD *vp)
{
    vp->btnDown |= PAD_BUTTON_B;
}
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2

#pragma dont_inline reset
#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
/* Press A this frame. */
void fn_1_174EC(M726VPAD *vp)
{
    vp->btnDown |= PAD_BUTTON_A;
}
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2

#pragma dont_inline reset
#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
/* Hold A. */
void fn_1_174FC(M726VPAD *vp)
{
    vp->btn |= PAD_BUTTON_A;
}
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2

#pragma dont_inline off
/* fn_1_1750C 0x1750C: hand */
typedef struct M726Head_s M726HEAD;

struct M726Head_s {
    /* 0x00 */ u16 id;
    /* 0x04 */ f32 ang[4];
    /* 0x14 */ f32 stkX;
    /* 0x18 */ f32 stkY;
    /* 0x1C */ s32 btnDown;
    /* 0x20 */ s32 btn;
};

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1750C {
struct Vec {
    f32 x, y, z;
};
extern "C" double atan2(double y, double x);
extern "C" double sin(double x);
extern "C" double cos(double x);
extern "C" void Hu3DCameraPosGet(u16 camera, Vec *position, Vec *up, Vec *target);
extern "C" void C_MTXLookAt(f32 (*matrix)[4], const Vec *position, const Vec *up, const Vec *target);
extern "C" void PSMTXMultVecSR(f32 (*matrix)[4], const Vec *in, Vec *out);
extern "C" f32 PSVECMag(const Vec *v);
struct Heading;
extern "C" f32 fn_1_17960(Heading *self, f32 angle);
extern "C" void fn_1_1799C(Heading *self, f32 angle, f32 rate);
extern "C" f32 fn_1_17AAC(Heading *self);
struct Heading {
    f32 angle;
};
struct PadControl {
    u16 camera;
    Heading heading;
    f32 pad[3];
    f32 stickX;
    f32 stickY;
};
inline double magnitude(double value) { return __fabs(value); }
inline f32 clampRate(f32 rate)
{
    if (rate < 0.1f) {
        return 0.1f;
    }
    if (rate > 1.0f) {
        return 1.0f;
    }
    return rate;
}
extern "C" void fn_1_1750C(PadControl *self, const Vec *direction, f32 rate)
{
    Vec movement = {0.0f, 0.0f, 0.0f};
    movement.x = direction->x;
    movement.z = direction->z;
    f32 view[3][4];
    Vec position;
    Vec up;
    Vec target;
    f32 angle;
    f32 angleFactor;
    f32 radius;
    f32 adjustedAmount;
    f32 halfAngle;
    f32 absoluteAngle;
    f64 absoluteAngleDouble;
    f32 movementLength;
    Hu3DCameraPosGet(self->camera, &position, &up, &target);
    target.y = position.y;
    C_MTXLookAt(view, &position, &up, &target);
    PSMTXMultVecSR(view, &movement, &movement);
    angle = atan2(movement.x, movement.z);
    halfAngle = fn_1_17960(&self->heading, angle) / 2.0f;
    absoluteAngle = __fabsf(halfAngle);
    absoluteAngleDouble = absoluteAngle;
    angleFactor = 1.0 - (absoluteAngleDouble / 3.141592653589793);
    movementLength = PSVECMag(&movement);
    radius = angleFactor * movementLength;
    if (rate < 0.1f) {
        adjustedAmount = 0.1f;
    } else if (rate > 1.0f) {
        adjustedAmount = 1.0f;
    } else {
        adjustedAmount = rate;
    }
    fn_1_1799C(&self->heading, angle, adjustedAmount);
    self->stickX = radius * sin(fn_1_17AAC(&self->heading));
    self->stickY = -radius * cos(fn_1_17AAC(&self->heading));
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline reset
#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
/* Sends the pad state to the player (stick scaled to +-56) and decays it for the next frame. */
#pragma dont_inline on
void fn_1_1773C(M726VPAD *vp, MGPLAYER *player)
{
    f32 cx;
    f32 x;
    f32 cy;
    f32 y;
    s32 ix;
    s32 iy;

    x = vp->stickX / 10.0f;
    if (x < -1.0f) {
        cx = -1.0f;
    } else if (x > 1.0f) {
        cx = 1.0f;
    } else {
        cx = x;
    }
    ix = 56.0f * cx;
    y = vp->stickY / 10.0f;
    if (y < -1.0f) {
        cy = -1.0f;
    } else if (y > 1.0f) {
        cy = 1.0f;
    } else {
        cy = y;
    }
    iy = 56.0f * cy;
    MgPlayerPadSet(player, ix, iy, vp->btnDown, vp->btn | vp->btnDown);
    fn_1_178D8(vp);
}
#pragma dont_inline off
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2

#pragma dont_inline reset
#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
void fn_1_178D8(M726VPAD *vp)
{
    vp->stickX *= 0.9;
    vp->stickY *= 0.9;
    vp->btnDown = 0;
    vp->btn = 0;
}
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2

#pragma dont_inline on
void fn_1_17924(M726WRAP *w, f32 t)
{
    w->val = fn_1_17A10(w, t);
}

#pragma dont_inline on
f32 fn_1_17960(M726WRAP *w, f32 d)
{
    return fn_1_17C18(w, w->val, d);
}

#pragma dont_inline on
/* Moves the wrapped angle toward `target` by rate * shortest distance. */
void fn_1_1799C(M726WRAP *w, f32 target, f64 rate)
{
    f32 d = fn_1_17C18(w, w->val, target);

    w->val = fn_1_17A10(w, w->val + rate * d);
}

#pragma dont_inline on
/* Wraps t into [min, max). */
f32 fn_1_17A10(M726WRAP *w, f32 t)
{
    if (t < w->min) {
        return w->max - (f32)fmod(w->min - t, w->len);
    } else if (t >= w->max) {
        return w->min + (f32)fmod(t - w->max, w->len);
    }
    return t;
}

#pragma dont_inline reset
f32 fn_1_17AAC(f32 *obj)
{
    return obj[3];
}

#pragma dont_inline on
M726WRAP *fn_1_17AB4(M726WRAP *r, f32 a, f32 b, f32 v)
{
    f32 lo = a < b ? a : b;
    f32 hi;
    f32 val;

    r->min = lo;
    hi = a > b ? a : b;
    r->max = hi;
    r->len = r->max - r->min;
    if (v < r->min) {
        val = r->max - (f32)fmod(r->min - v, r->len);
    } else if (v >= r->max) {
        val = r->min + (f32)fmod(v - r->max, r->len);
    } else {
        val = v;
    }
    r->val = val;
    return r;
}

#pragma dont_inline on
/* Shortest signed distance from a to b on the wrapped range (|d| < len / 2 stays, else goes the other way round). */
f32 fn_1_17C18(M726WRAP *w, f32 a, f32 b)
{
    f32 d;
    f32 x;
    f32 y;
    f32 ad;
    f32 t;
    f32 r;

    do {          if ((b) < (w)->min) {              (x) = (w)->max - (f32)fmod((w)->min - (b), (w)->len);          } else if ((b) >= (w)->max) {              (x) = (w)->min + (f32)fmod((b) - (w)->max, (w)->len);          } else {              (x) = (b);          }      } while (0);
    do {          if ((a) < (w)->min) {              (y) = (w)->max - (f32)fmod((w)->min - (a), (w)->len);          } else if ((a) >= (w)->max) {              (y) = (w)->min + (f32)fmod((a) - (w)->max, (w)->len);          } else {              (y) = (a);          }      } while (0);
    d = x - y;
    if (d < lbl_1_rodata_B78) {
        t = -d;
    } else {
        t = d;
    }
    ad = t;
    if (ad < w->len * lbl_1_rodata_B88) {
        r = d;
    } else {
        r = (w->len - ad) * ((d < lbl_1_rodata_B78) ? 1 : -1);
    }
    return r;
}

#pragma dont_inline on
/* ---- Camera look-at helpers (M726LOOK: pos, up, target) ---- */
/* Orbits: pitch around the camera's right axis, then yaw around world Y. */
void fn_1_17E30(M726LOOK *look, f32 pitch, f32 yaw)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx mp;
    Mtx my;
    Mtx m;

    fn_1_18214(look, &x, &y, &z);
    PSMTXRotAxisRad(mp, &x, 0.017453292f * pitch);
    PSMTXRotRad(my, 'Y', 0.017453292f * yaw);
    PSMTXConcat(mp, my, m);
    PSMTXMultVecSR(m, &z, &z);
    PSMTXMultVecSR(m, &y, &look->up);
    PSVECSubtract(&look->pos, &z, &look->target);
}

#pragma dont_inline off
void fn_1_17EF4(M726LOOK *look, f32 pitch)
{
    Vec x;
    Vec y;
    Vec z;
    Mtx m;
    f32 xx;
    f32 zz;

    fn_1_18214(look, &x, &y, &z);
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
void fn_1_1814C(M726LOOK *look, f32 roll)
{
    Mtx m;
    Vec dir;

    PSVECSubtract(&look->target, &look->pos, &dir);
    PSMTXRotAxisRad(m, &dir, 0.017453292f * roll);
    PSMTXMultVec(m, &look->up, &look->up);
}

#pragma dont_inline on
/* Levels the camera: up = forward x right with right flattened to the ground plane. */
void fn_1_181B8(M726LOOK *look)
{
    Vec x;
    Vec y;
    Vec z;

    fn_1_18214(look, &x, &y, &z);
    x.y = 0.0f;
    PSVECCrossProduct(&z, &x, &look->up);
}

#pragma dont_inline on
/* Camera basis (rows of the view matrix) into x, y, z. */
void fn_1_18214(M726LOOK *look, Vec *x, Vec *y, Vec *z)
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
/* Camera to world matrix. */
void fn_1_182BC(M726LOOK *look, Mtx m)
{
    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
}

#pragma dont_inline on
/* Moves the camera by v given in view space. */
void fn_1_18310(M726LOOK *look, Vec *v)
{
    Mtx m;
    Vec d;

    C_MTXLookAt(m, &look->pos, &look->up, &look->target);
    PSMTXInverse(m, m);
    PSMTXMultVecSR(m, v, &d);
    fn_1_18378(look, &d);
}

#pragma dont_inline on
/* Translates position and target by d. */
void fn_1_18378(M726LOOK *look, Vec *d)
{
    PSVECAdd(d, &look->target, &look->target);
    PSVECAdd(d, &look->pos, &look->pos);
}

#pragma dont_inline on
/* Default look: at (0, 0, 5000) looking at the origin, up = +Y. */
void fn_1_183CC(void *p)
{
#define LK ((M726LOOK *)p)
    LK->up.x = lbl_1_rodata_C20;
    LK->up.y = lbl_1_rodata_C24;
    LK->up.z = lbl_1_rodata_C20;
    LK->pos.x = lbl_1_rodata_C20;
    LK->pos.y = lbl_1_rodata_C20;
    LK->pos.z = lbl_1_rodata_C28;
    LK->target.x = lbl_1_rodata_C20;
    LK->target.y = lbl_1_rodata_C20;
    LK->target.z = lbl_1_rodata_C20;
#undef LK
}

#pragma dont_inline on
/* Moves the camera to pos, dragging the target along. */
void fn_1_18460(M726LOOK *look, Vec *pos)
{
    Vec d;

    PSVECSubtract(pos, &look->pos, &d);
    look->pos.x = pos->x;
    look->pos.y = pos->y;
    look->pos.z = pos->z;
    PSVECAdd(&look->target, &d, &look->target);
}

#pragma dont_inline on
/* Moves the camera to lerp(a, b, t), dragging the target along. */
void fn_1_184CC(M726LOOK *look, Vec *a, Vec *b, f32 t)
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

#pragma dont_inline off
/* fn_1_18584 0x18584: hand */
void fn_1_18584(void *thisP, u16 bit)
{
    Hu3DCameraPosSetV(bit, (Vec *)thisP, (Vec *)((u8 *)thisP + 0xC), (Vec *)((u8 *)thisP + 0x18));
}

#pragma dont_inline reset
#define NODE SPRNODE
#define PAIRF pair
#define TREE_SELF fn_1_11160
#define TREE_A fn_1_115C8
#define TREE_P fn_1_11DD0
#define TREE_R fn_1_115C0
#define TREE_D fn_1_11DA8
#define TREE_X1 fn_1_11DA4
#define TREE_X2 fn_1_11DA0
void fn_1_185C4(M726CAMENT *e, u16 bit)
{
    Hu3DCameraPosGet(bit, &e->a, &e->b, &e->c);
}
#undef NODE
#undef PAIRF
#undef TREE_SELF
#undef TREE_A
#undef TREE_P
#undef TREE_R
#undef TREE_D
#undef TREE_X1
#undef TREE_X2

#pragma dont_inline on
void fn_1_18604(M726LOOK *look)
{
    Hu3DShadowPosSet(&look->pos, &look->up, &look->target);
}

#pragma dont_inline on
/* fn_1_1863C 0x1863C: from near 1.00 m784DLL:fn_1_11FB4 */
/* Runs the camera solver over a list of targets; returns its result. */
f32 fn_1_1863C(M726LOOK *look, void *b, M726VEC *list)
{
    M726SOLVE s;
    M726SOLVE *sp = &s;
    M726VEC *va = &sp->a;
    M726VEC *va2 = va;
    M726VEC *vb;
    M726VEC *vb2;
    f32 res;

    va2->unk0 = 0;
    va2->count = 0;
    va2->data = NULL;
    vb = &sp->b;
    vb2 = vb;
    vb2->unk0 = 0;
    vb2->count = 0;
    vb2->data = NULL;
    fn_1_18B50(&s, look, b, list);
    res = s.result;
    if (s.b.data != 0) {
        void *d = s.b.data;

        OpDelete(d);
    }
    fn_1_1A388(&s.a, 0);
    return res;
}

#pragma dont_inline on
/* fn_1_18708 0x18708: from near 1.00 m784DLL:fn_1_12080 */
M726SOLVE *fn_1_18708(M726SOLVE *s, s16 del)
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
                fn_1_1A388(&s->a, 0);
            }
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

#pragma dont_inline reset
/* fn_1_187D4 0x187D4: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_187D4(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_18868 0x18868: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_18868(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* fn_1_188F4 0x188F4: from near 1.00 m784DLL:fn_1_1226C */
/* Single target version of fn_1_11FB4. */
f32 fn_1_188F4(M726LOOK *look, void *b, void *target)
{
    M726SOLVE s;
    M726VEC list;
    M726VEC *lp = &list;
    M726VEC *lp2;
    M726SOLVE *sp;
    M726VEC *va;
    M726VEC *va2;
    M726VEC *vb;
    M726VEC *vb2;
    void *d2;
    void *d;
    f32 ret;
    f32 res2;
    f32 res;

    lp2 = lp;
    lp2->unk0 = 0;
    lp2->count = 0;
    lp2->data = NULL;
    fn_1_198E8(lp2, 1, (s32 *)&target);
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
    fn_1_18B50(&s, look, b, &list);
    res = s.result;
    if (s.b.data != 0) {
        d = s.b.data;
        OpDelete(d);
    }
    fn_1_1A388(&s.a, 0);
    res2 = res;
    ret = res2;
    if (list.data != 0) {
        d2 = list.data;
        OpDelete(d2);
    }
    return ret;
}

#pragma dont_inline reset
/* fn_1_18A30 0x18A30: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_18A30(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_18AC4 0x18AC4: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_18AC4(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline on
/* Builds the solver state for a look and target list; runs the passes when the list is non-empty. */
void fn_1_18B50(M726SOLVE *s, M726LOOK *look, void *b, M726VEC *arr)
{
    if (fn_1_18BE0(s, look, arr) > 0) {
        fn_1_18DA8(s, b);
        fn_1_18F48(s);
        fn_1_19220(s);
        fn_1_192F4(s, b);
        fn_1_19604(s, look);
    }
}

#pragma dont_inline on
/* fn_1_18BE0 0x18BE0: from near 1.00 m784DLL:fn_1_12558 */
/* Collects the sphere centers and radii into the solver and moves them into view space. */
s32 fn_1_18BE0(M726SOLVE *s, M726LOOK *look, M726VEC *arr)
{
    f32 r;
    M726SPHERE **volatile ptmp;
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
    M726SPHERE *sp;
    M726SPHERE ***pd;
    M726SPHERE **pp;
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
    fn_1_1A32C(&s->a);
    s->b.count = 0;
    fn_1_1A108(&s->a, cnt);
    fn_1_199E0(&s->b, cnt);
    for (i = 0; i < cnt; i++) {
        pd = (M726SPHERE ***)&arr->data;
        ptmp = (M726SPHERE **)*pd + i;
        pp = ptmp;
        sp = *pp;
        rr = sp->radius;
        r = rr;
        if (r <= lbl_1_rodata_C6C) {
            continue;
        }
        pa = (Vec **)&s->a.data;
        dstA = *pa + s->a.count;
        fn_1_19B14(&s->a, dstA, 1, &sp->pos);
        pb = (f32 **)&s->b.data;
        dstB = *pb + s->b.count;
        fn_1_44A4((M726INTVEC *)&s->b, (s32 *)dstB, 1, (s32 *)&r);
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
/* fn_1_18DA8 0x18DA8: from near 1.00 m784DLL:fn_1_12720 */
/* Nearest depth over all spheres (z minus radius), then the projection factors of the layout. */
#pragma cplusplus on
namespace std {
namespace __fn_1_18DA8 {
extern "C" double tan(double x);
extern "C" const f32 lbl_1_rodata_C70; /* one half */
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
extern "C" void fn_1_18DA8(CameraFitter *self, CameraPerspective *perspective)
{
    s32 centerCount = self->centers.size();
    self->targetDepth = self->centers[0].z - self->radii[0];
    for (s32 index = 1; index < centerCount; ++index) {
        self->targetDepth = cameraMin(self->targetDepth, self->centers[index].z - self->radii[index]);
    }
    self->aspect = perspective->width / perspective->height;
    self->halfFovTangent = tan(perspective->fovRadians * lbl_1_rodata_C70);
    self->horizontalSlope = self->aspect * (self->halfFovTangent *
        ((perspective->width - (perspective->marginLeft + perspective->marginRight)) / perspective->width));
    self->verticalSlope = self->halfFovTangent *
        ((perspective->height - (perspective->marginTop + perspective->marginBottom)) / perspective->height);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_18F48 0x18F48: from near 1.00 m784DLL:fn_1_128C0 */
/* Bounding box (in view space at the nearest depth) of all spheres. */
#pragma optimization_level 0
static void **M751_VecBegin(M726VEC *v)
{
    return &v->data;
}
static f32 *M751_F32Ref(f32 *p)
{
    return p;
}
#pragma optimization_level reset
void fn_1_18F48(M726SOLVE *s)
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
        if (dz < lbl_1_rodata_C6C) {
            continue;
        }
        pr = &s->b.data;
        qv = (f32 *)*pr + i;
        ex = s->halfW * dz + *M751_F32Ref(qv);
        qv2 = (f32 *)*M751_VecBegin(&s->b) + i;
        ey = s->halfH * dz + *M751_F32Ref(qv2);
        s->xmin = M726_Min2(s->xmin, p->x - ex);
        s->xmax = M726_Max2(s->xmax, p->x + ex);
        s->ymax = M726_Max2(s->ymax, p->y + ey);
        s->ymin = M726_Min2(s->ymin, p->y - ey);
    }
}
#pragma optimization_level 0
#pragma optimization_level reset

#pragma dont_inline off
/* Scale needed on each axis; the larger one is the solver result (the camera distance). */
void fn_1_19220(M726SOLVE *s)
{

    s->sx = ((s->xmax - s->xmin) / 2) / s->halfW;
    s->sy = ((s->ymax - s->ymin) / 2) / s->halfH;
    s->result = M726_Max2(s->sx, s->sy);
}

#pragma dont_inline off
/* Pads the box to the layout aspect ratio (split by the bias values) and adds the layout margins. */
void fn_1_192F4(M726SOLVE *s, void *b)
{
#define vp ((M726VPORT *)b)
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
        k = M726_Clamp01(vp->biasY);
        s->ymax = s->ymax + (1.0 - k) * extra;
        s->ymin = s->ymin - k * extra;
    } else if (s->sy > s->sx) {
        f32 extra;
        f32 k;

        s->sy = s->ymax - s->ymin;
        s->sx = s->sy * (mx / my);
        extra = s->sx - (s->xmax - s->xmin);
        k = M726_Clamp01(vp->biasX);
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
void fn_1_19604(M726SOLVE *s, M726LOOK *look)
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

#pragma dont_inline on
/* Default layout: 576x480, 16/40 margins, fov 45 degrees, 0.5 biases. */
void fn_1_196CC(M726VPORT *v)
{
    v->w = lbl_1_rodata_C80;
    v->h = lbl_1_rodata_C84;
    v->mLeft = lbl_1_rodata_C88;
    v->mRight = lbl_1_rodata_C88;
    v->mTop = lbl_1_rodata_C8C;
    v->mBottom = lbl_1_rodata_C8C;
    v->fov = lbl_1_rodata_C90;
    v->biasX = lbl_1_rodata_C70;
    v->biasY = lbl_1_rodata_C70;
}

#pragma dont_inline on
/* Applies the layout fov (radians to degrees) and aspect to a camera, keeping its clip planes. */
void fn_1_19760(M726VPORT *v, u16 bit)
{
    f32 near;
    f32 far;
    f32 fov;

    Hu3DCameraPerspectiveGet(bit, &fov, &near, &far);
    Hu3DCameraPerspectiveSet(bit, lbl_1_rodata_C94 * v->fov, near, far, v->w / v->h);
}

#pragma dont_inline on
/* Reads the camera fov into the layout, converted to radians. */
void fn_1_197D8(M726VPORT *v, u16 bit)
{
    f32 tmp;

    Hu3DCameraPerspectiveGet(bit, &v->fov, &tmp, &tmp);
    v->fov = lbl_1_rodata_C98 * v->fov;
}

#pragma dont_inline off
/* fn_1_19830 0x19830: from near 1.00 m784DLL:fn_1_131A8 */
void *fn_1_19830(M726VEC *v, s16 del)
{
    if (v != 0) {
        if (v != 0) {
            fn_1_1A388(v, 0);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
/* fn_1_19890 0x19890: from near 1.00 m784DLL:fn_1_13208 */
void *fn_1_19890(M726VEC *v, s16 del)
{
    if (v != 0) {
        fn_1_1A388(v, 0);
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline on
/* fn_1_198E8 0x198E8: from near 1.00 m784DLL:fn_1_13260 */
/* vector<T*>(n, value): n copies of *valp. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_198E8 {
extern "C" char lbl_1_data_895[];
extern "C" char lbl_1_data_880[];
extern "C" void fn_1_198E8(__vector<u32, lbl_1_data_895> *self, u32 count, const u32 &value)
{
    if (count) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_880);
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

#pragma dont_inline on
/* fn_1_199E0 0x199E0: from near 1.00 m784DLL:fn_1_13358 */
/* vector<float>::reserve(n); the elements are moved as plain words. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_199E0 {
extern "C" char lbl_1_data_895[];
extern "C" char lbl_1_data_8CC[];
extern "C" void fn_1_199E0(__vector<u32, lbl_1_data_895> *self, u32 count)
{
    if (count <= self->capacity_ref()) {
        return;
    }
    if (count > self->max_size()) {
        __msl_error(lbl_1_data_8CC);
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

#pragma dont_inline on
/* fn_1_19B14 0x19B14: from near 1.00 m784DLL:fn_1_1348C */
/* vector<Vec>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_19B14 {
extern "C" char lbl_1_data_895[];
extern "C" char lbl_1_data_8AF[];
extern "C" void fn_1_19B14(__vector<__vec3, lbl_1_data_895> *self, __vec3 *position, u32 count, const __vec3 &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_8AF);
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
            __vector<__vec3, lbl_1_data_895> temporary(self->allocator_ref());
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

#pragma dont_inline on
/* fn_1_1A108 0x1A108: from near 1.00 m784DLL:fn_1_13A80 */
/* vector<Vec>::reserve(n). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1A108 {
extern "C" char lbl_1_data_895[];
extern "C" char lbl_1_data_8CC[];
extern "C" void fn_1_1A108(__vector<__vec3, lbl_1_data_895> *self, u32 count)
{
    if (count > self->capacity()) {
        if (count > self->max_size()) {
            __msl_error(lbl_1_data_8CC);
        }
        __vector<__vec3, lbl_1_data_895> temporary(self->allocator_ref());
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
namespace __fn_1_1A32C {
extern "C" void fn_1_1A32C(__vector<__vec3> *self)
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

#pragma dont_inline off
/* fn_1_1A388 0x1A388: from near 1.00 m784DLL:fn_1_13D00 */
/* vector<Vec> dtor shape: clear, free the buffer, free the object. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1A388 {
extern "C" __vector<__vec3> *fn_1_1A388(__vector<__vec3> *self, s16 flags)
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
/* fn_1_1A42C 0x1A42C: from near 1.00 m784DLL:fn_1_14128 */
/* Camera motion ctor: loads motion data `dataNum`, binds it to camera `bit`. */
M726CAMMOTION *fn_1_1A42C(M726CAMMOTION *thisP, s32 dataNum, u16 bit)
{
    thisP->model = -1;
    fn_1_20BC0((M726OBJ *)thisP->base, 0x3EA);
    thisP->vtbl2 = lbl_1_data_8F0;
    thisP->vtbl = lbl_1_data_8F0 + 8;
    thisP->motion = Hu3DMotionCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2));
    fn_1_1A554(thisP, bit);
    fn_1_24D3C((M726MODELREC *)thisP, 0x40000002);
    return thisP;
}

#pragma dont_inline on
/* fn_1_1A4C4 0x1A4C4: from near 1.00 m784DLL:fn_1_141C0 */
M726CAMMOTION *fn_1_1A4C4(M726CAMMOTION *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl2 = lbl_1_data_8F0;
        thisP->vtbl = lbl_1_data_8F0 + 8;
        Hu3DMotionKill(thisP->motion);
        fn_1_20C9C(thisP->base, 0);
        if (thisP != 0) {
            fn_1_24CF4((M726MODELREC *)thisP, -1);
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1A554 0x1A554: from near 1.00 m784DLL:fn_1_14250 */
void fn_1_1A554(M726CAMMOTION *thisP, u16 bit)
{
    s16 m;

    fn_1_24CF4((M726MODELREC *)thisP, Hu3DModelCameraCreate(thisP->motion, bit));
    m = (s16)(s32)thisP->model;
    Hu3DCameraMotionStart(m, bit);
    fn_1_250D0((M726MODELREC *)thisP, 0);
    fn_1_25E98((M726MODELREC *)thisP, lbl_1_rodata_CA0, 1);
}

#pragma dont_inline on
void fn_1_1A5E0(M726CAMMOTION *thisP, u16 bit)
{
    s16 m;

    if ((u8)fn_1_1A690(thisP)) {
        m = (s16)(s32)((M726MODELREC *)thisP)->model;
        Hu3DCameraMotionOn(m, bit);
    }
}

#pragma dont_inline on
void fn_1_1A63C(M726CAMMOTION *thisP)
{
    s16 m;

    if ((u8)fn_1_1A690(thisP)) {
        m = (s16)(s32)((M726MODELREC *)thisP)->model;
        Hu3DCameraMotionOff(m);
    }
}

#pragma dont_inline on
s32 fn_1_1A690(M726CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    return m != (s16)-1;
}

#pragma dont_inline on
/* fn_1_1A6C4 0x1A6C4: from near 1.00 m784DLL:fn_1_143C0 */
/* Progress of the camera motion (time / length), 0 when there is none. */
f32 fn_1_1A6C4(M726CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m == -1) {
        return lbl_1_rodata_CA4;
    }
    return fn_1_25D10((M726MODELREC *)thisP) / fn_1_25DFC((M726MODELREC *)thisP);
}

#pragma dont_inline on
/* fn_1_1A73C 0x1A73C: from near 1.00 m784DLL:fn_1_14438 */
/* Releases the model once the motion is done. */
void fn_1_1A73C(M726CAMMOTION *thisP)
{
    s16 m = (s16)(s32)thisP->model;

    if (m != -1 && fn_1_26040((M726MODELREC *)thisP)) {
        fn_1_24CF4((M726MODELREC *)thisP, -1);
    }
}

#pragma dont_inline on
asm void fn_1_1A79C(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_1A73C
}

#pragma dont_inline on
asm void fn_1_1A7A4(void)
{
    nofralloc
    subi r3, r3, 4
    b fn_1_1A4C4
}

#pragma dont_inline on
/* fn_1_1A7AC 0x1A7AC: from near 1.00 m784DLL:fn_1_144A8 */
M726MODELREC *fn_1_1A7AC(M726MODELREC *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_24CF4((M726MODELREC *)thisP, -1);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
/* fn_1_1A804 0x1A804: hand */
void fn_1_1A804(void)
{
}

#pragma dont_inline on
/* fn_1_1A808 0x1A808: hand */
void fn_1_1A808(void)
{
}

#pragma dont_inline on
/* fn_1_1A80C 0x1A80C: from near 1.00 m784DLL:fn_1_15720 */
/* Look holder ctor: flags 0/0/1 and the default look. */
void *fn_1_1A80C(void *p)
{
#define P ((M726LOOKEX *)p)
    P->f0 = 0;
    P->f1 = 0;
    P->f2 = 1;
    fn_1_183CC(p);
    return p;
#undef P
}

#pragma dont_inline on
/* fn_1_1A870 0x1A870: hand */
void fn_1_1A870(void)
{
}

#pragma dont_inline off
/* fn_1_1A874 0x1A874: hand */
extern void fn_1_1A874(M726LOOK *dst, M726LOOK *src)
{
    M726LOOK *self = dst;

    self->pos = src->pos;
    self->up = src->up;
    self->target = src->target;
}

#pragma dont_inline on
/* fn_1_1A8D4 0x1A8D4: from near 1.00 m751DLL:fn_1_1D488 */
/* World/event class ctor: base, two temporaries, registers itself in bss_80, clears +0x20/+0x24. */
void * fn_1_1A8D4(M725EVHUB *p)
{
    u8 t2;
    u8 t1;
    u8 t0;
    M784VEC vec;
    M725EVHUB *self = p;
    M784VEC *v1;
    M784VEC *v2;

    fn_1_1C9F0(&self->map, &t0, &t1);
    v1 = &vec;
    v2 = v1;
    v2->unk0 = 0;
    v2->count = 0;
    v2->data = NULL;
    fn_1_1F908((M726PQ *)((M783PQ *)&p->queue), (u8 *)&t2, (M726VEC *)((M783PQ *)&vec));
    (M784VEC *)fn_1_1EE84((M726VEC *)(&vec), 0);
    lbl_1_bss_68 = p;
    p->frame = 0;
    p->time = lbl_1_rodata_D18;
    return p;
}

#pragma dont_inline off
/* fn_1_1A98C 0x1A98C: near 1.00 m784DLL:fn_1_158A0 + */
void *fn_1_1A98C(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            if (p != 0) {
                fn_1_1EE84(p, 0);
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline off
/* fn_1_1A9F4 0x1A9F4: near 1.00 m784DLL:fn_1_15908 + */
void *fn_1_1A9F4(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_1EE84(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline off
/* fn_1_1AA54 0x1AA54: hand */
void *fn_1_1AA54(void *thisP, s16 del)
{
    if (thisP != 0) {
        fn_1_1EE84(thisP, 0);
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline off
/* fn_1_1AAAC 0x1AAAC: from near 1.00 m784DLL:fn_1_FAD0 */
SPRCACHE *fn_1_1AAAC(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_1C0BC((EVMAP *)m, (EVNODE *)*q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline on
/* Event hub dtor (body of the singleton owner). */
u8 *fn_1_1AB30(u8 *p, s16 del)
{
    if (p != 0) {
        lbl_1_bss_68 = NULL;
        if (p + 0x10 != 0) {
            if (p + 0x10 != 0) {
                if (p + 0x10 != 0) {
                    fn_1_1EE84((M726VEC *)(p + 0x10), 0);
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

                    fn_1_1C0BC((EVMAP *)p, (EVNODE *)*q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_1ABFC 0x1ABFC: from near 1.00 m784DLL:fn_1_15B10 */
/* Add functor f to the set for key, creating the set first when the key is new. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1ABFC {
extern "C" void fn_1_1CA30(__ptr_set *self, void *node);
struct __listener_less {
    __listener_less() {}
};
extern "C" void fn_1_1D0D0(void *self, const __listener_less &compare, const allocator<u32> &alloc);
extern "C" void fn_1_1CFCC(void *self, const void *other);
extern "C" pair<__iterator, bool> fn_1_1CE90(void *self, const u32 &value);
struct __set_iterator {
    __iterator cursor;
    __set_iterator(const __iterator &p) : cursor(p) {}
};
struct ReceiverTree {
    u32 words[3];
    __ptr_set &tree() { return reinterpret_cast<__ptr_set &>(*this); }
    ReceiverTree() { fn_1_1D0D0(this, __listener_less(), allocator<u32>()); }
    ReceiverTree(const ReceiverTree &other) { fn_1_1CFCC(this, &other); }
    ~ReceiverTree()
    {
        if (tree().root()) {
            fn_1_1CA30(&tree(), tree().root());
        }
    }
};
struct EventReceivers {
    ReceiverTree entries;
    EventReceivers() : entries() {}
    pair<__set_iterator, bool> insert(const u32 &value)
    {
        pair<__iterator, bool> result = fn_1_1CE90(&entries, value);
        return pair<__set_iterator, bool>(result.first, result.second);
    }
};
typedef pair<const s32, EventReceivers> __channel;
typedef __tree<__channel, __map_compare<s32, __channel> > __channel_map;
extern "C" pair<s32, EventReceivers> fn_1_1EB2C(s32 channel, EventReceivers receivers);
extern "C" __iterator fn_1_1BEF8(__channel_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1C89C(__channel_map *self, const __channel &value);
struct CEventBroadcaster : __channel_map {
    __iterator find(const s32 &key) { return fn_1_1BEF8(this, key); }
    pair<__iterator, bool> insert(const __channel &value) { return fn_1_1C89C(this, value); }
};
inline __channel &__channel_of(const __iterator &p)
{
    return static_cast<__channel_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1ABFC(CEventBroadcaster *self, s32 channel, u32 listener)
{
    __iterator position = self->find(channel);
    if (position == self->end()) {
        position = self->insert(fn_1_1EB2C(channel, EventReceivers())).first;
    }
    __channel_of(position).second.insert(listener);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_1ADA8 0x1ADA8: from near 1.00 m784DLL:fn_1_15D50 */
EVPAIR *fn_1_1ADA8(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1CA30(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* fn_1_1AE3C 0x1AE3C: from near 1.00 m784DLL:fn_1_15D50 */
EVPAIR *fn_1_1AE3C(EVPAIR *p, s16 del)
{
    if (p != 0) {
        if (&p->set != 0) {
            if (&p->set != 0) {
                FNNODE **r = &p->set.root;
                FNNODE **r1 = r;

                if (*r1 != 0) {
                    FNNODE **q = &p->set.root;
                    FNNODE **q1 = q;

                    fn_1_1CA30(&p->set, *q1);
                }
            }
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* fn_1_1AED0 0x1AED0: from near 1.00 m784DLL:fn_1_15DE4 */
/* Remove a listener functor from every key's set. */
void fn_1_1AED0(EVMAP *m, M726FUNCTOR *f)
{
    EVNODE *it;
    EVNODE *volatile e1;
    EVNODE *volatile b;
    EVNODE *volatile end;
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
    end = e2;
    e1 = end;
    while (it != e1) {
        pr = &it->pair;
        s = &pr->set;
        fn_1_1BE5C(s, &f);
        fn_1_1C004(&it);
    }
}

#pragma dont_inline on
/* fn_1_1AF60 0x1AF60: near 1.00 m784DLL:fn_1_15E74 + */
/* Hub holder ctor: registers itself in bss_4 and news the event hub (bss_80). */
void *fn_1_1AF60(void *self)
{
    M726EVHUB *hub;

    lbl_1_bss_C = self;
    hub = OpNew(sizeof(M726EVHUB));
    if (hub != 0) {
        M726EVHUB *h = hub;
        M726VEC vec;
        u8 t2;
        u8 t1;
        u8 t0;
        M726EVHUB *h3;
        M726EVHUB *h2;
        M726VEC *v;
        M726VEC *v2;

        h2 = h;
        fn_1_1C9F0((SPRCACHE *)h2, &t0, &t1);
        v = &vec;
        v2 = v;
        v2->unk0 = 0;
        v2->count = 0;
        v2->data = NULL;
        fn_1_1F908((M726PQ *)&h->queue, &t2, &vec);
        fn_1_1EE84(&vec, 0);
        lbl_1_bss_68 = h;
        h->frame = 0;
        h->time = lbl_1_rodata_D18;
        h3 = h;
        hub = h3;
    }
    return self;
}

#pragma dont_inline on
void *fn_1_1B034(void *self, s16 del)
{
    if (self != 0) {
        M726EVHUB *tmp = lbl_1_bss_68;
        M726EVHUB *hub = tmp;

        if (hub != 0) {
            lbl_1_bss_68 = NULL;
            if (&hub->queue != 0) {
                if (&hub->queue != 0) {
                    if (&hub->queue != 0) {
                        fn_1_1EE84(&hub->queue, 0);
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

                        fn_1_1C0BC((EVMAP *)hub, *q1);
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
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_1B138 0x1B138: from near 1.00 m784DLL:EngineUpdateA */
/* Per-frame: advance the hub clock and fire every queued event that is due. */
void fn_1_1B138(void)
{
    M726EVHUB *tmp = lbl_1_bss_68;
    M726EVHUB *hub = tmp;

    if (hub != 0) {
        f32 t;
        M726VEC *q;

        t = fn_1_1EC64((f32)(hub->frame = hub->frame + 1));
        hub->time = t;
        q = &hub->queue;
        while ((u32)q->count != 0) {
            void **dp = &q->data;
            M726QENT *e1 = (M726QENT *)*dp;
            M726QENT *e = e1;

            if (e->time > t) {
                break;
            }
            fn_1_1B208(hub, (M726EVMSG *)e);
            fn_1_1F7F0(q);
        }
    }
}

#pragma dont_inline on
/* fn_1_1B208 0x1B208: from near 1.00 m784DLL:fn_1_1611C */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B208 {
extern "C" void fn_1_1C004(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1B3D0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_910[];
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1C004(cursor.position);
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
extern "C" __iterator fn_1_1BEF8(__channel_map *self, const s32 &key);
extern "C" void fn_1_1B208(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1BEF8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1B3D0), packet));
            return;
        }
    }
    printf(lbl_1_data_910, packet.channel);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* Calls the functor's vfunc 3. */
#pragma cplusplus on
class M726FunctorV {
public:
    virtual ~M726FunctorV() = 0;
    virtual void receive(void *packet) = 0;
};
#pragma cplusplus reset

#pragma dont_inline off
#pragma cplusplus on
extern "C" s32 fn_1_1B3D0(M726FUNCTOR *volatile f, void *volatile arg) // MATCH HACK
{
    ((M726FunctorV *)f)->receive(arg);
    return 0;
}
#pragma cplusplus off
#pragma dont_inline on

#pragma dont_inline on
/* fn_1_1B410 0x1B410: from near 1.00 m784DLL:fn_1_16324 */
/* Post an event: delayed when delay > 0, else fired immediately. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B410 {
extern "C" void fn_1_1C004(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1B3D0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_910[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1F874(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_68;
extern "C" const f32 lbl_1_rodata_D18;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1C004(cursor.position);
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
extern "C" __iterator fn_1_1BEF8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1BEF8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1B3D0), packet));
            return;
        }
    }
    printf(lbl_1_data_910, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_68; }
extern "C" void fn_1_1B410(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D18) {
            fn_1_1F874(&owner->queue, EventEntry(packet, owner->current_time + delay));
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

#pragma dont_inline on
void fn_1_1B68C(void *p)
{
    *(void **)p = &lbl_1_data_214;
    *(void **)p = &lbl_1_data_948;
}

#pragma dont_inline on
/* Functor dtor: unregister from every event set of the hub. */
typedef struct M784EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ M726VEC queue; /* heap of M784QENT, data = top */
    /* 0x1C */ s32 pad;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} M784EVHUB;

void *fn_1_1B6A8(void *p, s16 del)
{
    M784EVHUB *hub;
    EVNODE **bp;
    FNSET *s;
    EVNODE *b0;
    EVNODE *e2;
    M784EVHUB *tmp;
    EVNODE *e0;
    EVPAIR *pr;
#define self ((M726FUNCTOR *)p)
    if (self != 0) {
        self->vtbl = &lbl_1_data_948;
        tmp = lbl_1_bss_68;
        hub = tmp;
        if (hub != 0) {
            EVNODE *volatile e1;
            EVNODE *volatile b;
            EVNODE *volatile end;
            EVNODE *it;
            M726FUNCTOR *fp;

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

                fn_1_1BE5C(s, &fp);
                fn_1_1C004(&it);
            }
        }
        if (self != 0) {
            self->vtbl = &lbl_1_data_214;
        }
        if (del > 0) {
            OpDelete(self);
        }
    }
    return p;
#undef self
}
#pragma dont_inline reset

#pragma dont_inline on
/* Register functor f for event key on the hub. */
void fn_1_1B794(void *f, s32 key)
{
    M726EVHUB *hub;
    M726EVHUB *tmp = lbl_1_bss_68;

    hub = tmp;
    fn_1_1ABFC(&hub->map, key, f);
}

#pragma dont_inline on
/* fn_1_1B7E8 0x1B7E8: from near 1.00 m784DLL:fn_1_166FC */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1B7E8 {
extern "C" void fn_1_1C004(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1B3D0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_910[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1F874(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_68;
extern "C" const f32 lbl_1_rodata_D18;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1C004(cursor.position);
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
extern "C" __iterator fn_1_1BEF8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1BEF8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1B3D0), packet));
            return;
        }
    }
    printf(lbl_1_data_910, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_68; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D18) {
            fn_1_1F874(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_1B7E8(s32 channel, u32 value, void *context, f32 delay)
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

#pragma dont_inline on
/* fn_1_1BAAC 0x1BAAC: from near 1.00 m784DLL:SeqLog */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1BAAC {
extern "C" void fn_1_1C004(const __node_base *&position); /* tree iterator increment */
extern "C" s32 fn_1_1B3D0(u32 receiver, const EventPacket &packet);
extern "C" int printf(const char *format, ...);
extern "C" const char lbl_1_data_910[];
struct EventQueue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1F874(EventQueue *self, const EventEntry &value);
struct CEventBroadcaster;
extern "C" CEventBroadcaster *lbl_1_bss_68;
extern "C" const f32 lbl_1_rodata_D18;
struct __receiver_iterator {
    __iterator cursor;
    __receiver_iterator(const __iterator &p) : cursor(p) {}
    const u32 &operator*() const
    {
        return static_cast<__ptr_set::node *>(const_cast<__node_base *>(cursor.position))->value;
    }
    __receiver_iterator &operator++()
    {
        fn_1_1C004(cursor.position);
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
extern "C" __iterator fn_1_1BEF8(__channel_map *self, const s32 &key);
inline void dispatch_event(CEventBroadcaster *owner, const EventPacket &packet)
{
    __iterator position = fn_1_1BEF8(owner, packet.channel);
    if (!(position == owner->end())) {
        EventReceivers &receivers = __channel_of(position).second;
        if (!receivers.empty()) {
            for_each(receivers.begin(), receivers.end(), bind2nd(ptr_fun(fn_1_1B3D0), packet));
            return;
        }
    }
    printf(lbl_1_data_910, packet.channel);
}
inline CEventBroadcaster *current_event_owner() { return lbl_1_bss_68; }
inline void sendEvent(const EventPacket &packet, f32 delay)
{
    CEventBroadcaster *owner = current_event_owner();
    if (owner) {
        if (delay > lbl_1_rodata_D18) {
            fn_1_1F874(&owner->queue, EventEntry(packet, owner->current_time + delay));
        } else {
            dispatch_event(owner, packet);
        }
    }
}
extern "C" void fn_1_1BAAC(s32 channel, u32 value, f32 delay)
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
/* fn_1_1BD64 0x1BD64: from near 1.00 m784DLL:fn_1_100E0 */
SPRCACHE *fn_1_1BD64(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_1C0BC((EVMAP *)m, (EVNODE *)*q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline off
/* fn_1_1BDE0 0x1BDE0: from near 1.00 m784DLL:fn_1_16CF4 */
/* Listener set dtor. */
FNSET *fn_1_1BDE0(FNSET *s, s16 del)
{
    if (s != 0) {
        FNNODE **p = FnRoot(s);

        if (*p != 0) {
            FNNODE **q = FnRoot(s);

            fn_1_1CA30(s, *q);
        }
        if (del > 0) {
            OpDelete(s);
        }
    }
    return s;
}

#pragma dont_inline on
/* Remove a functor from a listener set; true if it was there. */
u8 fn_1_1BE5C(FNSET *s, M726FUNCTOR **key)
{
    FNNODE *volatile it;
    FNNODE *tmp;
    FNNODE *volatile end;
    FNNODE **rp2;
    FNNODE **rp;

    fn_1_1D110(&tmp, s, key);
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

        fn_1_1DC10(s, px);
    }
    return 1;
}

#pragma dont_inline off
static EVNODE **EvRoot(EVMAP *m)
{
    return &m->root;
}

/* Signed std::less<s32>. */
static u8 EvLessR(u8 *self, s32 *a, s32 *b)
{
    return *a < *b;
}
#pragma dont_inline reset

#pragma dont_inline off
/* Event map find: *out = the node holding key, or end() (= &m->root). */
#pragma cplusplus on
namespace std {
namespace __fn_1_1BEF8 {
extern "C" __iterator fn_1_1BEF8(__int_map *self, const s32 &key)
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

#pragma dont_inline on
/* fn_1_1C004 0x1C004: from near 1.00 m784DLL:fn_1_16F18 */
#define IT ((FNNODE **)itp)
/* Tree iterator ++ (works for both node types). */
void fn_1_1C004(void *itp)
{
    if ((*((FNNODE **)itp))->right != 0) {
        FNNODE *x = (*((FNNODE **)itp))->right;
        FNNODE *y;

        while (x->left != 0) {
            x = x->left;
        }
        y = x;
        *((FNNODE **)itp) = y;
    } else {
        u32 *pp;
        u32 *pq;
        u32 *pp2;
        FNNODE *h;
        FNNODE *a;
        FNNODE *b;
        FNNODE *g;
        FNNODE *e;
        FNNODE *f;

        goto test;
    body:
        pp = &(*((FNNODE **)itp))->parent;
        a = (FNNODE *)(*pp & ~1);
        b = a;
        *((FNNODE **)itp) = b;
    test:
        pq = &(*((FNNODE **)itp))->parent;
        g = (FNNODE *)(*pq & ~1);
        h = g;
        if (*((FNNODE **)itp) != h->left) {
            goto body;
        }
        pp2 = &(*((FNNODE **)itp))->parent;
        e = (FNNODE *)(*pp2 & ~1);
        f = e;
        *((FNNODE **)itp) = f;
    }
}
#undef IT

/* EVMAP subtree erase (post order). */
#define FN_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1CA30(s, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1CA30(s, (c)->right); \
    } \
    fn_1_1ECB8(fn_1_1C88C(s), &(c)->key); \
    fn_1_1EC90(fn_1_1C884(s), (c), 1);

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
    fn_1_1C88C(s); \
    (void)(b); \
    fn_1_1C884(s); \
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
    fn_1_1EC80(s); \
    (void)(a); \
    fn_1_1EC7C(&s->root); \
    OpDelete(a);

#define EV_ERASE3(c) \
    if ((c)->left != 0) { \
        fn_1_1C0BC(m, (c)->left); \
    } \
    if ((c)->right != 0) { \
        fn_1_1C0BC(m, (c)->right); \
    } \
    fn_1_1ECE4(fn_1_1C898(m), &(c)->pair); \
    fn_1_1ECBC(fn_1_1C890(m), (c), 1);

#define EV_ERASE2(b, C0, C1) \
    if ((b)->left != 0) { \
        C0 = (b)->left; \
        EV_ERASE3(C0) \
    } \
    if ((b)->right != 0) { \
        C1 = (b)->right; \
        EV_ERASE3(C1) \
    } \
    fn_1_1C898(m); \
    fn_1_1ADA8(&(b)->pair, -1); \
    fn_1_1C890(m); \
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
    fn_1_1EC8C(m); \
    if (&(a)->pair != 0) { \
        fn_1_1EB84(&(a)->pair.set, -1); \
    } \
    fn_1_1EC88(&m->root); \
    OpDelete(a);

#pragma dont_inline on
/* Frees an event map subtree (post order), nested three levels deep. */
#pragma dont_inline off
#pragma optimization_level 0
#define s (&n->pair.set)
void fn_1_1C0BC(EVMAP *m, EVNODE *n)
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
                    tc = fn_1_1EC84(&(&n->pair.set)->root);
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
#pragma optimization_level reset
#pragma dont_inline reset
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_1C884 0x1C884: hand */
void *fn_1_1C884(void *p)
{
    return (u8 *)p + 4;
}

#pragma dont_inline on
/* fn_1_1C88C 0x1C88C: hand */
extern void *fn_1_1C88C(void *p)
{
}

#pragma dont_inline on
/* fn_1_1C890 0x1C890: hand */
void *fn_1_1C890(void *p)
{
    return (u8 *)p + 4;
}

#pragma dont_inline on
/* fn_1_1C898 0x1C898: hand */
void *fn_1_1C898(void *p)
{
    return p;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1C89C {
extern "C" const bool lbl_1_data_95A;
extern "C" const bool lbl_1_data_95B;
extern "C" __int_map::node *fn_1_1D1F8(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_1C89C(__int_map *self, const __int_pair &value)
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
        p = fn_1_1D1F8(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_95A);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_95B);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
void fn_1_1C9F0(void *pv, u8 *a, u8 *b)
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

#pragma dont_inline on
/* fn_1_1CA30 0x1CA30: hand */
void fn_1_1CA30(FNSET *m, FNNODE *volatile n)
{
    if (n->left != 0) {
        FNNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CA30(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CA30(m, (c)->right);      }      fn_1_1ECB8((FNSET *)(fn_1_1C88C(m)), &(c)->key);      fn_1_1EC90(fn_1_1C884((void *)((FNSET *)m)), (FNNODE *)((c)), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CA30(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CA30(m, (c)->right);      }      fn_1_1ECB8((FNSET *)(fn_1_1C88C(m)), &(c)->key);      fn_1_1EC90(fn_1_1C884((void *)((FNSET *)m)), (FNNODE *)((c)), 1);      }      fn_1_1C88C(m);      fn_1_1C884((void *)((FNSET *)m));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CA30(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CA30(m, (c)->right);      }      fn_1_1ECB8((FNSET *)(fn_1_1C88C(m)), &(c)->key);      fn_1_1EC90(fn_1_1C884((void *)((FNSET *)m)), (FNNODE *)((c)), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CA30(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CA30(m, (c)->right);      }      fn_1_1ECB8((FNSET *)(fn_1_1C88C(m)), &(c)->key);      fn_1_1EC90(fn_1_1C884((void *)((FNSET *)m)), (FNNODE *)((c)), 1);      }      fn_1_1C88C(m);      fn_1_1C884((void *)((FNSET *)m));      OpDelete(b);      }      fn_1_1EC80((FNSET *)m);      fn_1_1EC7C(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        FNNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          FNNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CA30(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CA30(m, (c)->right);      }      fn_1_1ECB8((FNSET *)(fn_1_1C88C(m)), &(c)->key);      fn_1_1EC90(fn_1_1C884((void *)((FNSET *)m)), (FNNODE *)((c)), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CA30(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CA30(m, (c)->right);      }      fn_1_1ECB8((FNSET *)(fn_1_1C88C(m)), &(c)->key);      fn_1_1EC90(fn_1_1C884((void *)((FNSET *)m)), (FNNODE *)((c)), 1);      }      fn_1_1C88C(m);      fn_1_1C884((void *)((FNSET *)m));      OpDelete(b);      }      if ((a)->right != 0) {          FNNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          FNNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_1CA30(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CA30(m, (c)->right);      }      fn_1_1ECB8((FNSET *)(fn_1_1C88C(m)), &(c)->key);      fn_1_1EC90(fn_1_1C884((void *)((FNSET *)m)), (FNNODE *)((c)), 1);      }      if ((b)->right != 0) {          FNNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_1CA30(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_1CA30(m, (c)->right);      }      fn_1_1ECB8((FNSET *)(fn_1_1C88C(m)), &(c)->key);      fn_1_1EC90(fn_1_1C884((void *)((FNSET *)m)), (FNNODE *)((c)), 1);      }      fn_1_1C88C(m);      fn_1_1C884((void *)((FNSET *)m));      OpDelete(b);      }      fn_1_1EC80((FNSET *)m);      fn_1_1EC7C(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline off
/* fn_1_1CE90 0x1CE90: from near 1.00 m784DLL:fn_1_17DA4 */
#pragma cplusplus on
namespace std {
namespace __fn_1_1CE90 {
extern "C" const bool lbl_1_data_958;
extern "C" const bool lbl_1_data_959;
extern "C" __ptr_set::node *fn_1_1D338(__ptr_set *self, __ptr_set::node *parent, bool left, bool first, const u32 &value);
extern "C" pair<__iterator, bool> fn_1_1CE90(__ptr_set *self, const u32 &value)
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
        p = fn_1_1D338(self, static_cast<__ptr_set::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_958);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_959);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_1CFCC 0x1CFCC: from near 1.00 m784DLL:fn_1_17EE0 */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1CFCC {
extern "C" __ptr_set::node *fn_1_1D484(__ptr_set *self, const __ptr_set::node *p);
extern "C" __ptr_set *fn_1_1CFCC(__ptr_set *self, const __ptr_set &other)
{
    self->allocation_count.second_ = other.allocation_count.second_;
    self->node_root.second_ = other.node_root.second_;
    self->ordering_first.second_ = other.ordering_first.second_;
    if (other.root() != 0) {
        self->root() = fn_1_1D484(self, other.root());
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

#pragma dont_inline on
void fn_1_1D0D0(FNSET *s, u8 *a, u8 *b)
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
/* fn_1_1D110 0x1D110: from near 1.00 m784DLL:fn_1_18024 */
#pragma cplusplus on
namespace std {
namespace __fn_1_1D110 {
extern "C" __iterator fn_1_1D110(__ptr_set *self, const u32 &key)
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
/* fn_1_1D1F8 0x1D1F8: from near 1.00 m784DLL:fn_1_1810C */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D1F8 {
extern "C" char lbl_1_data_971[];
extern "C" void fn_1_16570(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_98B[];
struct __event_pair {
    s32 first;
    __ptr_set second;
};
extern "C" void fn_1_1ED10(void *self, __event_pair *storage, const __event_pair &value);
typedef __tree<__event_pair, __map_compare<s32, __event_pair >, lbl_1_data_971> __map_lbl_1_data_971;
extern "C" __map_lbl_1_data_971::node *fn_1_1D1F8(__map_lbl_1_data_971 *self, __map_lbl_1_data_971::node *parent, bool left, bool first, const __event_pair &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_98B);
    }
    __map_lbl_1_data_971::node *added = self->node_alloc().allocate(1);
    fn_1_1ED10(&self->alloc(), &added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16570(added, self->root());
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

#pragma dont_inline on
/* fn_1_1D338 0x1D338: from near 1.00 m784DLL:fn_1_1824C */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1D338 {
extern "C" char lbl_1_data_971[];
extern "C" void fn_1_16570(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_98B[];
typedef __tree<u32, less<u32>, lbl_1_data_971> __set_lbl_1_data_971;
extern "C" __set_lbl_1_data_971::node *fn_1_1D338(__set_lbl_1_data_971 *self, __set_lbl_1_data_971::node *parent, bool left, bool first, const u32 &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_98B);
    }
    __set_lbl_1_data_971::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16570(added, self->root());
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

#pragma dont_inline on
/* fn_1_1D484 0x1D484: from near 1.00 m784DLL:fn_1_18398 */
FNNODE *fn_1_1D484(FNSET *dst, FNNODE *src)
{
    FNNODE **volatile vc4;
    FNNODE *volatile vc0;
    FNNODE *volatile vbc;
    u32 *volatile vb8;
    u32 *volatile vb4;
    M726FUNCTOR **volatile vb0;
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
    M726FUNCTOR **volatile v80;
    M726FUNCTOR **volatile v7c;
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
    M726FUNCTOR **volatile v50;
    M726FUNCTOR **volatile v4c;
    FNNODE *volatile v48;
    FNNODE **volatile v44;
    FNNODE **volatile v40;
    u32 *volatile v3c;
    u32 *volatile v38;
    void *volatile v34;
    M726FUNCTOR ***volatile v30;
    FNNODE *volatile v2c;
    FNNODE **volatile v28;
    u32 *volatile v24;
    u32 *volatile v20;
    void *volatile v1c;
    M726FUNCTOR ***volatile v18;
    FNNODE *volatile v14;
    M726FUNCTOR **volatile v10;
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
        fprintf(&__files[2], lbl_1_data_971);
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
            fn_1_1FEB4(lbl_1_data_971);
        }
        va0 = v9c;
        p2a = va0;
        p2a->left = p2a->right = 0;
        if (s2a->left != 0) {
            ls1 = s2a->left;
            c3a = fn_1_1EE20(fn_1_1C884(dst), 1, 0);
            c3a->left = c3a->right = 0;
            if (ls1->left != 0) {
                c3a->left = fn_1_1D484(dst, ls1->left);
                fn_1_1DBFC(&c3a->left->parent, (u32)c3a);
            }
            if (ls1->right != 0) {
                c3a->right = fn_1_1D484(dst, ls1->right);
                fn_1_1DBFC(&c3a->right->parent, (u32)c3a);
            }
            fn_1_1EDEC(fn_1_1C88C(dst), (s32 *)&c3a->key, (s32 *)&ls1->key);
            fn_1_1DBA0(c3a, fn_1_1DBCC(ls1));
            v98 = c3a;
            p2a->left = v98;
            v90 = (u32)p2a;
            v3c = v94 = &p2a->left->parent;
            *v94 = v90 | (*v94 & 1);
        }
        if (s2a->right != 0) {
            ls2 = s2a->right;
            c3b = fn_1_1EE20(fn_1_1C884(dst), 1, 0);
            c3b->left = c3b->right = 0;
            if (ls2->left != 0) {
                c3b->left = fn_1_1D484(dst, ls2->left);
                fn_1_1DBFC(&c3b->left->parent, (u32)c3b);
            }
            if (ls2->right != 0) {
                c3b->right = fn_1_1D484(dst, ls2->right);
                fn_1_1DBFC(&c3b->right->parent, (u32)c3b);
            }
            fn_1_1EDEC(fn_1_1C88C(dst), (s32 *)&c3b->key, (s32 *)&ls2->key);
            fn_1_1DBA0(c3b, fn_1_1DBCC(ls2));
            v8c = c3b;
            p2a->right = v8c;
            v84 = (u32)p2a;
            v38 = v88 = &p2a->right->parent;
            *v88 = v84 | (*v88 & 1);
        }
        v7c = &p2a->key;
        v34 = fn_1_1C88C(dst);
        if ((v80 = fn_1_1FEAC(4, v7c)) != 0) {
            *v80 = s2a->key;
        } else {
            (void)p2a;
        }
            v30 = (M726FUNCTOR ***)&v80;
            (void)v30;
        v0b = fn_1_1DBCC(s2a);
        v2c = v78 = p2a;
        fn_1_1DB74(&v78->parent, v0b != 0);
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
            fn_1_1FEB4(lbl_1_data_971);
        }
        v70 = v6c;
        p2b = v70;
        p2b->left = p2b->right = 0;
        if (s2b->left != 0) {
            ls3 = s2b->left;
            c3c = fn_1_1EE20(fn_1_1C884(dst), 1, 0);
            c3c->left = c3c->right = 0;
            if (ls3->left != 0) {
                c3c->left = fn_1_1D484(dst, ls3->left);
                fn_1_1DBFC(&c3c->left->parent, (u32)c3c);
            }
            if (ls3->right != 0) {
                c3c->right = fn_1_1D484(dst, ls3->right);
                fn_1_1DBFC(&c3c->right->parent, (u32)c3c);
            }
            fn_1_1EDEC(fn_1_1C88C(dst), (s32 *)&c3c->key, (s32 *)&ls3->key);
            fn_1_1DBA0(c3c, fn_1_1DBCC(ls3));
            v68 = c3c;
            p2b->left = v68;
            v60 = (u32)p2b;
            v24 = v64 = &p2b->left->parent;
            *v64 = v60 | (*v64 & 1);
        }
        if (s2b->right != 0) {
            ls4 = s2b->right;
            c3d = fn_1_1EE20(fn_1_1C884(dst), 1, 0);
            c3d->left = c3d->right = 0;
            if (ls4->left != 0) {
                c3d->left = fn_1_1D484(dst, ls4->left);
                fn_1_1DBFC(&c3d->left->parent, (u32)c3d);
            }
            if (ls4->right != 0) {
                c3d->right = fn_1_1D484(dst, ls4->right);
                fn_1_1DBFC(&c3d->right->parent, (u32)c3d);
            }
            fn_1_1EDEC(fn_1_1C88C(dst), (s32 *)&c3d->key, (s32 *)&ls4->key);
            fn_1_1DBA0(c3d, fn_1_1DBCC(ls4));
            v5c = c3d;
            p2b->right = v5c;
            v54 = (u32)p2b;
            v20 = v58 = &p2b->right->parent;
            *v58 = v54 | (*v58 & 1);
        }
        v4c = &p2b->key;
        v1c = fn_1_1C88C(dst);
        if ((v50 = fn_1_1FEAC(4, v4c)) != 0) {
            *v50 = s2b->key;
        } else {
            (void)p2b;
        }
            v18 = (M726FUNCTOR ***)&v50;
            (void)v18;
        v0a = fn_1_1DBCC(s2b);
        v14 = v48 = p2b;
        fn_1_1DB74(&v48->parent, v0a != 0);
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

#pragma dont_inline on
void fn_1_1DB74(u32 *p, u8 red)
{
    if (red != 0) {
        *p |= 1;
    } else {
        *p &= ~1;
    }
}

#pragma dont_inline on
void fn_1_1DBA0(FNNODE *n, u8 red)
{
    if (red != 0) {
        n->parent |= 1;
    } else {
        n->parent &= ~1;
    }
}

#pragma dont_inline on
u8 fn_1_1DBCC(FNNODE *n)
{
    u8 r = (n->parent & 1) != 0;

    return (u8)(r & 0xFF);
}

#pragma dont_inline on
void fn_1_1DBFC(u32 *p, u32 v)
{
    *p = v | (*p & 1);
}

#pragma dont_inline on
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1DC10 {
extern "C" void fn_1_1DD4C(__node_base *removed, __node_base *root);
extern "C" void fn_1_1DC10(__ptr_set *self, __iterator p)
{
    __ptr_set::node *victim = static_cast<__ptr_set::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__ptr_set::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1DD4C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline on

#pragma dont_inline on
/* fn_1_1DD4C 0x1DD4C: from near 1.00 m784DLL:fn_1_18C60 */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1DD4C {
extern "C" void fn_1_1DD4C(__node_base *removed, __node_base *root)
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

#pragma dont_inline on
EVPAIR *fn_1_1EB2C(EVPAIR *out, s32 key, FNSET *set)
{
    EVPAIR *self = out;
    FNSET *dst;

    self->key = key;
    dst = &self->set;
    fn_1_1CFCC(dst, set);
    return self;
}

#pragma dont_inline off
/* fn_1_1EB84 0x1EB84: from near 1.00 m784DLL:fn_1_19A98 */
void *fn_1_1EB84(void *sv, s16 del)
{
#define S ((FNSET *)sv)
    if (S != 0) {
        if (S != 0) {
            FNNODE **p = FnRoot(S);

            if (*p != 0) {
                FNNODE **q = FnRoot(S);

                fn_1_1CA30(S, *q);
            }
        }
        if (del > 0) {
            OpDelete(S);
        }
    }
    return S;
#undef S
}

#pragma dont_inline reset
/* fn_1_1EC08 0x1EC08: near 1.00 m784DLL:fn_1_BBB0 + */
/* Timer base release: clears the singleton. */
M726TIMER *fn_1_1EC08(M726TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        lbl_1_bss_C = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline on
f32 fn_1_1EC64(f32 x)
{
    return lbl_1_rodata_D40 * x;
}

#pragma dont_inline on
/* fn_1_1EC7C 0x1EC7C: hand */
void fn_1_1EC7C(void *p)
{
}

#pragma dont_inline on
/* fn_1_1EC80 0x1EC80: hand */
void fn_1_1EC80(FNSET *m)
{
}

#pragma dont_inline on
/* fn_1_1EC84 0x1EC84: hand */
void *fn_1_1EC84(void *p)
{
    return p;
}

#pragma dont_inline on
/* fn_1_1EC88 0x1EC88: hand */
void fn_1_1EC88(void *p)
{
}

#pragma dont_inline on
/* fn_1_1EC8C 0x1EC8C: hand */
void fn_1_1EC8C(void *p)
{
}

#pragma dont_inline on
/* fn_1_1EC90 0x1EC90: hand */
void fn_1_1EC90(void *alloc, FNNODE *n, s32 cnt)
{
    OpDelete(n);
}

#pragma dont_inline on
/* fn_1_1ECB8 0x1ECB8: hand */
void fn_1_1ECB8(FNSET *m, void *p)
{
}

#pragma dont_inline off
/* fn_1_1ECBC 0x1ECBC: hand */
void fn_1_1ECBC(void *alloc, void *p, s32 cnt)
{
    OpDelete(p);
}

#pragma dont_inline on
/* Destroy a map value (pair with a listener set). */
void fn_1_1ECE4(void *alloc, void *elem)
{
    fn_1_1ADA8(elem, -1);
}

#pragma dont_inline on
void fn_1_1ED10(void *alloc, void *dstv, void *srcv)
{
    void *dst = dstv;
    EVPAIR *p = dst;

    if (p != 0) {
        p = fn_1_1ED64(p, srcv);
    }
}

#pragma dont_inline on
EVPAIR *fn_1_1ED64(EVPAIR *dst, EVPAIR *src)
{
    dst->key = src->key;
    fn_1_1EDB0(&dst->set, &src->set);
    return dst;
}

#pragma dont_inline on
FNSET *fn_1_1EDB0(FNSET *dst, FNSET *src)
{
    fn_1_1CFCC(dst, src);
    return dst;
}

#pragma dont_inline on
void fn_1_1EDEC(void *alloc, s32 *dst, s32 *src)
{
    s32 *q = dst;
    s32 *volatile p = q;

    q != 0 ? (void)(*p = *src) : (void)0;
}

#pragma dont_inline on
/* fn_1_1EE20 0x1EE20: from near 1.00 m784DLL:fn_1_19D8C */
void *fn_1_1EE20(void *alloc, u32 n, void *hint)
{
    void *p = OpNew(n << 4);

    if (p == 0) {
        fprintf(&__files[2], lbl_1_data_971);
        fn_800F6464();
    }
    return p;
}

#pragma dont_inline on
/* fn_1_1EE84 0x1EE84: from near 1.00 m784DLL:fn_1_19DF0 */
/* vector<M726QENT> dtor shape: clear, free the buffer, free the object. */
M726VEC *fn_1_1EE84(M726VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_1EF10(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1EF10 {
extern "C" void fn_1_1EF10(__vector<__words<4> > *self)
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
/* fn_1_1EF6C 0x1EF6C: from near 1.00 m784DLL:fn_1_19ED8 */
/* vector<M726QENT> range construction: allocate and copy [first, last). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1EF6C {
extern "C" char lbl_1_data_95C[];
extern "C" char lbl_1_data_971[];
extern "C" void fn_1_1EF6C(__vector<EventEntry, lbl_1_data_971> *self, const EventEntry *first, const EventEntry *last, __forward_tag)
{
    u32 count = distance(first, last);
    if (self->size_ > self->max_size()) {
        __msl_error(lbl_1_data_95C);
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

#pragma dont_inline on
/* fn_1_1F0EC 0x1F0EC: from near 1.00 m784DLL:fn_1_1A058 */
/* vector<M726QENT>::insert(pos, n, value) from the MSL headers. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F0EC {
extern "C" char lbl_1_data_971[];
extern "C" char lbl_1_data_9A6[];
extern "C" void fn_1_1F0EC(__vector<EventEntry, lbl_1_data_971> *self, EventEntry *position, u32 count, const EventEntry &value)
{
    if (count != 0) {
        u32 limit = self->max_size();
        if (count > limit || self->size_ > limit - count) {
            __msl_error(lbl_1_data_9A6);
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
            __vector<EventEntry, lbl_1_data_971> temporary(self->allocator_ref());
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

#pragma dont_inline on
/* fn_1_1F7F0 0x1F7F0: from near 1.00 m784DLL:fn_1_1A75C */
/* pop: pop_heap then drop the last element. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1F7F0 {
struct __queue {
    __vector<EventEntry> c;
    less<EventEntry> comp;
};
extern "C" void fn_1_1FB14(EventEntry *first, EventEntry *last, less<EventEntry> compare);
extern "C" void fn_1_1F7F0(__queue *self)
{
    fn_1_1FB14(self->c.begin(), self->c.end(), self->comp);
    self->c.pop_back();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_1F874 0x1F874: from near 1.00 m784DLL:fn_1_1A7E0 */
/* push: append at the end, then push_heap. */
void fn_1_1F874(M726VEC *qv, M726QENT *volatile ent)
{
#define Q ((M726PQ *)qv)
    M726QENT **pd = &Q->data;
    M726QENT *end = *pd + Q->count;
    u8 c;
    u8 *pc;
    M726QENT **pd2;
    M726QENT *last;
    M726QENT **pd3;
    M726QENT *first;

    fn_1_1F0EC(qv, end, 1, ent);
    c = Q->cmp;
    pc = &c;
    pd2 = &Q->data;
    last = *pd2 + Q->count;
    pd3 = &Q->data;
    first = *pd3;
    fn_1_1F9EC(first, last, pc);
#undef Q
}

#pragma dont_inline on
/* fn_1_1F908 0x1F908: from near 1.00 m751DLL:fn_1_224BC */
/* priority_queue ctor from a vector: copy the elements, then make_heap. */
void *fn_1_1F908(M726PQ *v, u8 *volatile cmp, M726VEC *src) /* MATCH HACK */
{
    M726QENT **pd1;
    M726QENT **pd2;
    M726QENT **pd3;
    M726QENT **pd4;
    M726PQ *self = v;
    M726PQ *self2 = self;
    M726VEC *srcv = src;
    M726VEC *volatile src2 = srcv; /* MATCH HACK */
    u8 *pc1;
    M726QENT *last;
    M726QENT *first;
    u8 *pc2;
    M726QENT *mlast;
    M726QENT *mfirst;
    u8 c2;
    u8 al1;
    u8 c1;

    self2->cap = 0;
    self2->count = 0;
    self2->data = 0;
    c1 = al1;
    pc1 = &c1;
    pd1 = (M726QENT **)&src->data;
    last = *pd1 + src->count;
    pd2 = (M726QENT **)&src->data;
    first = *pd2;
    fn_1_1EF6C((M726VEC *)self2, first, last, pc1);
    v->cmp = *cmp;
    c2 = v->cmp;
    pc2 = &c2;
    pd3 = &v->data;
    mlast = *pd3 + v->count;
    pd4 = &v->data;
    mfirst = *pd4;
    fn_1_1FC38(mfirst, mlast, pc2);
    return v;
}

#pragma dont_inline off
/* fn_1_1F9EC 0x1F9EC: from near 1.00 m784DLL:fn_1_1A958 */
/* push_heap. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1F9EC {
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
extern "C" void fn_1_1F9EC(HeapEntry *first, HeapEntry *last, heap_less<HeapEntry> compare)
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

#pragma dont_inline off
/* fn_1_1FB14 0x1FB14: from near 1.00 m784DLL:fn_1_1AA80 */
/* pop_heap. */
void fn_1_1FB14(M726QENT *first, M726QENT *last, u8 *cmp)
{
    s32 n = last - first;
    u8 c;
    M726QENT t2;
    M726QENT t1;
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
            fn_1_1FDC0(first, n, 0, &t2, pc);
        }
    }
}

#pragma dont_inline off
/* fn_1_1FC38 0x1FC38: from near 1.00 m784DLL:fn_1_1ABA4 */
/* make_heap. */
static inline void M726HeapAdjust(M726QENT *first, s32 len, s32 hole, M726QENT *val, u8 cmp)
{
    u8 *pc = &cmp;

    fn_1_1FDC0(first, len, hole, val, pc);
}

void fn_1_1FC38(M726QENT *first, M726QENT *last, u8 *cmp)
{
    s32 n = last - first;
    s32 parent;
    M726QENT *pp;
    M726QENT *cr;
    M726QENT *cl;
    s32 ci;
    s32 child;
    M726QENT *cp;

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
                M726QENT tmp;

                QENT_TMP(tmp, pp)
                QENT_COPY(pp, cp)
                M726HeapAdjust(first, n, child, &tmp, *cmp);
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

#pragma dont_inline on
/* fn_1_1FDC0 0x1FDC0: from near 1.00 m784DLL:fn_1_1AD2C */
/* adjust_heap (sift down), the comparator is unused. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_1FDC0 {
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
extern "C" void fn_1_1FDC0(HeapEntry *first, s32 length, s32 hole, const HeapEntry &value, heap_less<HeapEntry> compare)
{
    HeapEntry *position = first + hole;
    s32 child = 2 * (hole + 1);
    while (child <= length) {
        HeapEntry *candidate = first + child;
        if (child == length || compare(*candidate, *(candidate - 1))) {
            --child;
            --candidate;
        }
        if (!compare(value, *candidate)) {
            break;
        }
        *position = *candidate;
        position = candidate;
        ++child;
        child *= 2;
    }
    *position = value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
void *fn_1_1FEAC(s32 size, void *p)
{
    return p;
}

#pragma dont_inline on
/* Print the message and abort (allocation failure). */
void fn_1_1FEB4(char *msg)
{
    fprintf(&__files[2], msg);
    fn_800F6464();
}

#pragma dont_inline on
/* fn_1_1FEF0 0x1FEF0: from near 1.00 m782DLL:fn_1_184BC */
/* Broadcaster ctor: listener base, then a new empty map. */
M726BCAST *fn_1_1FEF0(M726BCAST *b, s32 arg)
{
    BCMAP *m;
    u8 cmp[2];
    BCMAP *t;

    fn_1_1B68C(b);
    b->vtbl = &lbl_1_data_9C8;
    m = OpNew(0x10);
    if (m != 0) {
        BCMAP *self = m;
        BCMAP *res;
        BCMAP *base;

        base = self;
        fn_1_20A10(base, &cmp[0], &cmp[1]);
        res = self;
        m = res;
    }
    {
        t = m;

        b->tree = t;
    }
    fn_1_1B794(b, arg);
    return b;
}

#pragma dont_inline off
/* fn_1_1FF84 0x1FF84: from near 1.00 m782DLL:fn_1_18550 */
/* Broadcaster dtor: delete every listener, free the map. */
#pragma cplusplus on
namespace std {
namespace __fn_1_1FF84 {
struct Callback {
    virtual ~Callback();
    virtual void call(const s32 *event);
};
typedef pair<const s32, Callback *> __callback_entry;
typedef __tree<__callback_entry, __map_compare<s32, __callback_entry> > __callback_map;
struct Registry {
    void *vtable;
    __callback_map *map;
    __callback_map &callbacks() { return *map; }
};
inline __callback_entry &__callback_of(const __iterator &p)
{
    return static_cast<__callback_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1C004(const __node_base *&position);
extern "C" void *lbl_1_data_9C8[];
extern "C" void fn_1_204D0(__callback_map *self, void *node);
extern "C" void fn_1_1B6A8(Registry *self, s16 mode);
extern "C" Registry *fn_1_1FF84(Registry *self, s16 mode)
{
    if (self) {
        self->vtable = lbl_1_data_9C8;
        __callback_map &map = self->callbacks();
        __iterator position = map.begin();
        __iterator finish = map.end();
        for (; !(position == finish); fn_1_1C004(position.position)) {
            delete __callback_of(position).second;
        }
        if (&self->map) {
            __callback_map *old = self->map;
            if (old) {
                if (old) {
                    if (old) {
                        if (old->root()) {
                            fn_1_204D0(old, old->root());
                        }
                    }
                }
                STD_DELETE(old);
            }
        }
        fn_1_1B6A8(self, 0);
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

#pragma dont_inline on
/* Register functor f under key. */
void fn_1_200C4(M726BCAST *b, M726FUNCTOR *f, s32 key)
{
    BCPAIR pair;
    BCMAP *mp;
    BCMAP *m;
    BCNODE *out;

    pair.key = key;
    pair.f = f;
    m = b->tree;
    mp = m;
    fn_1_2093C(&out, mp, &pair);
}

#pragma dont_inline on
/* fn_1_2012C 0x2012C: from near 1.00 m782DLL:fn_1_186F8 */
/* Call every listener registered for the event's key. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2012C {
struct Callback {
    virtual ~Callback();
    virtual void call(const s32 *event);
};
typedef pair<const s32, Callback *> __callback_entry;
typedef __tree<__callback_entry, __map_compare<s32, __callback_entry> > __callback_map;
struct Registry {
    void *vtable;
    __callback_map *map;
    __callback_map &callbacks() { return *map; }
};
inline __callback_entry &__callback_of(const __iterator &p)
{
    return static_cast<__callback_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_1C004(const __node_base *&position);
extern "C" __iterator fn_1_203A0(__callback_map *self, const s32 &key);
extern "C" __iterator fn_1_20438(__callback_map *self, const s32 &key);
extern "C" void fn_1_2012C(Registry *self, const s32 *event)
{
    __callback_map &map = self->callbacks();
    __iterator position = fn_1_203A0(&map, event[1]);
    __iterator finish = fn_1_20438(&map, event[1]);
    for (; !(position == finish); fn_1_1C004(position.position)) {
        __callback_of(position).second->call(event);
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_201D4 0x201D4: from near 1.00 m782DLL:fn_1_187A0 */
/* Pointer holder dtor: free the map the holder points to. */
void *fn_1_201D4(void **pp, s16 del)
{
    if (pp != 0) {
        SPRCACHE *m = *pp;

        if (m != 0) {
            if (m != 0) {
                if (m != 0) {
                    SPRNODE **p = SprRoot(m);

                    if (*p != 0) {
                        SPRNODE **q = SprRoot(m);

                        fn_1_204D0((BCMAP *)m, (BCNODE *)(*q));
                    }
                }
            }
            OpDelete(m);
        }
        if (del > 0) {
            OpDelete(pp);
        }
    }
    return pp;
}

#pragma dont_inline off
/* fn_1_20274 0x20274: hand */
void *fn_1_20274(void *thisP, s16 del)
{
    if (((void *)thisP) != 0) {
        if (((void *)thisP) != 0) {
            SPRNODE **p = SprRoot(((void *)thisP));

            if (*p != 0) {
                SPRNODE **q = SprRoot(((void *)thisP));

                fn_1_204D0((BCMAP *)((void *)thisP), (BCNODE *)(*q));
            }
        }
        if (del > 0) {
            OpDelete(((void *)thisP));
        }
    }
    return ((void *)thisP);
}

#pragma dont_inline on
/* fn_1_202F8 0x202F8: hand */
void fn_1_202F8(void *alloc, BCNODE *n, s32 cnt)
{
    OpDelete(n);
}

#pragma dont_inline on
/* fn_1_20320 0x20320: hand */
void fn_1_20320(BCMAP *m, void *p)
{
}

#pragma dont_inline off
/* fn_1_20324 0x20324: hand */
void *fn_1_20324(void *thisP, s16 del)
{
    if (((void *)thisP) != 0) {
        SPRNODE **p = SprRoot(((void *)thisP));

        if (*p != 0) {
            SPRNODE **q = SprRoot(((void *)thisP));

            fn_1_204D0((BCMAP *)((void *)thisP), (BCNODE *)(*q));
        }
        if (del > 0) {
            OpDelete(((void *)thisP));
        }
    }
    return ((void *)thisP);
}

#pragma dont_inline off
/* fn_1_203A0 0x203A0: from near 1.00 m782DLL:fn_1_18A04 */
/* upper_bound(key). */
#pragma cplusplus on
namespace std {
namespace __fn_1_203A0 {
extern "C" __iterator fn_1_203A0(__int_map *self, const s32 &key)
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
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_20438 0x20438: from near 1.00 m782DLL:fn_1_18A04 */
/* upper_bound(key). */
#pragma cplusplus on
namespace std {
namespace __fn_1_20438 {
extern "C" __iterator fn_1_20438(__int_map *self, const s32 &key)
{
    __node_base *p = self->root();
    __node_base *found = reinterpret_cast<__node_base *>(&self->node_root.second());
    while (p) {
        if (self->comp()(key, static_cast<__int_map::node *>(p)->value)) {
            found = p;
            p = p->left;
        } else {
            p = p->right;
        }
    }
    return found;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_204D0 0x204D0: hand */
void fn_1_204D0(BCMAP *m, BCNODE *volatile n)
{
    if (n->left != 0) {
        BCNODE *a = n->left;
        (a);      (a);      (a);      if ((a)->left != 0) {          BCNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          BCNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_204D0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_204D0(m, (c)->right);      }      fn_1_20320((BCMAP *)(fn_1_20938(m)), &(c)->pair);      fn_1_202F8(fn_1_20930((void *)((BCMAP *)m)), (BCNODE *)((c)), 1);      }      if ((b)->right != 0) {          BCNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_204D0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_204D0(m, (c)->right);      }      fn_1_20320((BCMAP *)(fn_1_20938(m)), &(c)->pair);      fn_1_202F8(fn_1_20930((void *)((BCMAP *)m)), (BCNODE *)((c)), 1);      }      fn_1_20938(m);      fn_1_20930((void *)((BCMAP *)m));      OpDelete(b);      }      if ((a)->right != 0) {          BCNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          BCNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_204D0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_204D0(m, (c)->right);      }      fn_1_20320((BCMAP *)(fn_1_20938(m)), &(c)->pair);      fn_1_202F8(fn_1_20930((void *)((BCMAP *)m)), (BCNODE *)((c)), 1);      }      if ((b)->right != 0) {          BCNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_204D0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_204D0(m, (c)->right);      }      fn_1_20320((BCMAP *)(fn_1_20938(m)), &(c)->pair);      fn_1_202F8(fn_1_20930((void *)((BCMAP *)m)), (BCNODE *)((c)), 1);      }      fn_1_20938(m);      fn_1_20930((void *)((BCMAP *)m));      OpDelete(b);      }      fn_1_20BBC((BCMAP *)m);      fn_1_20BB8(&m->root);      OpDelete(a);
    }
    if (n->right != 0) {
        BCNODE *a = n->right;
        (a);      (a);      (a);      if ((a)->left != 0) {          BCNODE *b = (a)->left;          (b);      (b);      if ((b)->left != 0) {          BCNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_204D0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_204D0(m, (c)->right);      }      fn_1_20320((BCMAP *)(fn_1_20938(m)), &(c)->pair);      fn_1_202F8(fn_1_20930((void *)((BCMAP *)m)), (BCNODE *)((c)), 1);      }      if ((b)->right != 0) {          BCNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_204D0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_204D0(m, (c)->right);      }      fn_1_20320((BCMAP *)(fn_1_20938(m)), &(c)->pair);      fn_1_202F8(fn_1_20930((void *)((BCMAP *)m)), (BCNODE *)((c)), 1);      }      fn_1_20938(m);      fn_1_20930((void *)((BCMAP *)m));      OpDelete(b);      }      if ((a)->right != 0) {          BCNODE *b = (a)->right;          (b);      (b);      if ((b)->left != 0) {          BCNODE *c = (b)->left;          if ((c)->left != 0) {          fn_1_204D0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_204D0(m, (c)->right);      }      fn_1_20320((BCMAP *)(fn_1_20938(m)), &(c)->pair);      fn_1_202F8(fn_1_20930((void *)((BCMAP *)m)), (BCNODE *)((c)), 1);      }      if ((b)->right != 0) {          BCNODE *c = (b)->right;          if ((c)->left != 0) {          fn_1_204D0(m, (c)->left);      }      if ((c)->right != 0) {          fn_1_204D0(m, (c)->right);      }      fn_1_20320((BCMAP *)(fn_1_20938(m)), &(c)->pair);      fn_1_202F8(fn_1_20930((void *)((BCMAP *)m)), (BCNODE *)((c)), 1);      }      fn_1_20938(m);      fn_1_20930((void *)((BCMAP *)m));      OpDelete(b);      }      fn_1_20BBC((BCMAP *)m);      fn_1_20BB8(&m->root);      OpDelete(a);
    }
    (void)n;
    OpDelete(n);
}

#pragma dont_inline on
void *fn_1_20930(void *p)
{
    return (u8 *)p + 4;
}

#pragma dont_inline on
void *fn_1_20938(void *p)
{
    return p;
}

#pragma dont_inline off
/* fn_1_2093C 0x2093C: from near 1.00 m782DLL:fn_1_18F08 */
/* Broadcaster map: insert a (key, functor) pair (duplicates allowed); *out = the new node. */
#pragma cplusplus on
namespace std {
namespace __fn_1_2093C {
extern "C" __int_map::node *fn_1_20A50(__int_map *self, __node_base *parent, bool left, bool leftmost, const __int_pair &value);
extern "C" __iterator fn_1_2093C(__int_map *self, const __int_pair &value)
{
    __node_base *parent = reinterpret_cast<__node_base *>(&self->tail());
    __int_map::node *current = self->root();
    bool left = true;
    bool leftmost = true;
    while (current != 0) {
        parent = current;
        if (self->comp()(value, current->value)) {
            current = static_cast<__int_map::node *>(current->left);
            left = true;
        } else {
            current = static_cast<__int_map::node *>(current->right);
            left = false;
            leftmost = false;
        }
    }
    return fn_1_20A50(self, parent, left, leftmost, value);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline on
/* Broadcaster map ctor. */
void fn_1_20A10(BCMAP *m, u8 *a, u8 *b)
{
    m->size = 0;
    m->root = NULL;
    m->cmp = *a;
    {
        BCNODE *r = (BCNODE *)&m->root;
        BCNODE **bp = &m->begin;

        *bp = r;
    }
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_20A50 {
extern "C" char lbl_1_data_9F3[];
extern "C" void fn_1_16570(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_9D8[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_9F3> __map_lbl_1_data_9F3;
extern "C" __map_lbl_1_data_9F3::node *fn_1_20A50(__map_lbl_1_data_9F3 *self, __map_lbl_1_data_9F3::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_9D8);
    }
    __map_lbl_1_data_9F3::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16570(added, self->root());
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

#pragma dont_inline on
/* fn_1_20BB8 0x20BB8: hand */
void fn_1_20BB8(void *p)
{
}

#pragma dont_inline on
/* fn_1_20BBC 0x20BBC: hand */
void fn_1_20BBC(BCMAP *m)
{
}

#pragma dont_inline on
/* Base object ctor: list node, vtable (data_1508), type; registers itself under its type. */
void *fn_1_20BC0(M726OBJ *thisP, s32 type)
{
    M726OBJ *base = thisP;
    M726REG *tmp;
    M726REG *reg;

    fn_1_23260((LNODE *)base);
    thisP->vtbl = (void **)lbl_1_data_A10;
    thisP->type = type;
    tmp = lbl_1_bss_4;
    reg = tmp;
    fn_1_21044(reg, thisP);
    return thisP;
}

#pragma dont_inline reset
/* fn_1_20C44 0x20C44: from near 1.00 m784DLL:fn_1_1D330 */
void *fn_1_20C44(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2326C((LNODE *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_20C9C 0x20C9C: from near 1.00 m784DLL:fn_1_1AF38 */
/* Base object dtor: reset the vtable, unlink from the type list. */
void *fn_1_20C9C(void *obj, s16 del)
{
    if (obj != 0) {
        ((M726OBJ *)obj)->vtbl = (void **)lbl_1_data_A10;
        if (obj != 0) {
            fn_1_2326C((LNODE *)obj, 0);
        }
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* Registry ctor: becomes the singleton, builds the three maps. */
void *fn_1_20D08(void *obj)
{
#define reg ((M726REG *)obj)
    u8 c1[2];
    u8 c2[2];
    u8 c3[2];
    M726REG *self;
    REGMAP *m2;
    REGMAP *m3;

    lbl_1_bss_4 = reg;
    self = reg;
    fn_1_224FC((REGMAP *)((void *)((SPRCACHE *)&self->types)), (u8 *)&c1[0], (u8 *)&c1[1]);
    m2 = &reg->pre;
    fn_1_22AFC((REGMAP *)((void *)((SPRCACHE *)m2)), (u8 *)&c2[0], (u8 *)&c2[1]);
    m3 = &reg->post;
    fn_1_22AFC((REGMAP *)((void *)((SPRCACHE *)m3)), (u8 *)&c3[0], (u8 *)&c3[1]);
    return obj;
#undef reg
}

#pragma dont_inline off
/* fn_1_20D94 0x20D94: from near 1.00 m784DLL:fn_1_FAD0 */
SPRCACHE *fn_1_20D94(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_2253C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline off
/* Registry dtor: delete every object of every type (their dtors unlink them), free the list heads and the maps. */
#pragma cplusplus on
namespace std {
namespace __fn_1_20E18 {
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
extern "C" GameObjectManager *lbl_1_bss_4;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_4;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void STD_DELETE(void *p);
extern "C" void fn_1_1C004(const __node_base *&position);
extern "C" void fn_1_2326C(Node *self, s16 mode);
extern "C" void fn_1_2253C(__hook_map *self, void *node);
extern "C" void fn_1_21F3C(__group_map *self, void *node);
extern "C" GameObjectManager *fn_1_20E18(GameObjectManager *self, s16 mode)
{
    if (self) {
        __iterator position = self->groups.begin();
        __iterator finish = self->groups.end();
        for (; !(position == finish); fn_1_1C004(position.position)) {
            GameObjectGroup *group = __group_of(position).second;
            while (!group->empty()) {
                delete group->back();
            }
            GameObjectGroup *old = __group_of(position).second;
            if (old) {
                fn_1_2326C(old, 0);
                STD_DELETE(old);
            }
        }
        if (&self->postUpdate) {
            if (&self->postUpdate) {
                if (self->postUpdate.root()) {
                    fn_1_2253C(&self->postUpdate, self->postUpdate.root());
                }
            }
        }
        if (&self->preUpdate) {
            if (&self->preUpdate) {
                if (self->preUpdate.root()) {
                    fn_1_2253C(&self->preUpdate, self->preUpdate.root());
                }
            }
        }
        if (&self->groups) {
            if (&self->groups) {
                if (self->groups.entries.root()) {
                    fn_1_21F3C(&self->groups.entries, self->groups.entries.root());
                }
            }
        }
        if (self) {
            lbl_1_bss_4 = 0;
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

#pragma dont_inline on
/* fn_1_21044 0x21044: from near 1.00 m784DLL:fn_1_1B2E0 */
/* Add an object to the list of its type; creates the list (and map entry) the first time. */
void fn_1_21044(M726REG *reg, M726OBJ *obj)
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
    fn_1_21AB8(&found.n, &reg->types, &key);
    it = found;
    e1 = &reg->types.root;
    e2 = (REGNODE *)e1;
    end = e2;
    if (it.n == end) {
        head = OpNew(8);
        if (head != 0) {
            h2 = head;
            fn_1_23260(h2);
            h3 = h2;
            head = h3;
        }
        hv = head;
        kt2 = obj->type;
        tmpk = kt2;
        pair.key = tmpk;
        pair.val = hv;
        fn_1_223A8(&ins, &reg->types, &pair);
        pi = &ins;
        it.n = pi->it;
    }
    pp = &it.n->pair;
    lst = (LNODE *)pp->val;
    (void)obj; // MATCH HACK
    fn_1_23324((LNODE *)obj, lst);
}

#pragma dont_inline on
/* for_each callback: runs the object update (vtable +0xC). */
#pragma dont_inline off
#pragma cplusplus on
extern "C" void fn_1_2112C(void *volatile obj) // MATCH HACK
{
    ((M726ObjV *)obj)->update();
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_21160 0x21160: from near 1.00 m784DLL:fn_1_1B3FC */
/* Tick one type: pre hook, update of every object of the type, post hook. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_21160 {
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
extern "C" __iterator fn_1_21E30(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_21BC4(__hook_map *self, const s32 &key);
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
    __const_iterator find(const s32 &key) const { return fn_1_21E30(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_21BC4(this, key).second; }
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
extern "C" s32 fn_1_21718(s32 category);
extern "C" void fn_1_2112C(GameObject *object);
extern "C" void fn_1_22FA4(GameObjectGroup *group, void (*callback)(GameObject *));
extern "C" void fn_1_21160(GameObjectManager *self, const __group_entry &entry)
{
    s32 category = entry.first;
    if (fn_1_21718(category) == 0) {
        return;
    }
    if (self->preUpdate.count(category) != 0) {
        self->preUpdate[category]();
    }
    fn_1_22FA4(entry.second, fn_1_2112C);
    if (self->postUpdate.count(category) != 0) {
        self->postUpdate[category]();
    }
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline on
/* fn_1_212CC 0x212CC: near 1.00 m784DLL:EngineUpdateB + */
/* Per-frame engine tick: runs fn_1_1B3FC for every type. */
#pragma cplusplus on
typedef void (M726Cls::*M726PMFARG)(void *);
void fn_1_212CC(void)
{
    M726BOUND b3;
    M726BOUND b2;
    M726BOUND b;
    M726PTMF m3;
    M726PTMF m1;
    M726PTMF m2;
    REGNODE *volatile it;
    REGNODE *volatile it0;
    REGNODE *volatile end;
    REGNODE *volatile end0;
    M726REG *volatile t1;
    M726REG *volatile t2;
    M726PTMF *volatile pm3;
    M726BOUND *volatile pb0;
    M726BOUND *volatile pb1;
    REGNODE *volatile e0;
    REGNODE *volatile *volatile pe1;
    REGNODE *volatile *volatile pi1;
    REGPAIR *volatile pp0;
    M726REG *reg;
    M726BOUND *pb;
    M726BOUND *pb2;
    REGNODE *volatile *pe;
    REGNODE *volatile *pe2;
    REGNODE **pbeg;
    REGNODE *volatile *pi;
    REGNODE *volatile *pi2;
    M726REG *ra;
    M726REG *rb;
    REGPAIR *pp;
    M726REG *rc;
    void *o;
    REGNODE *e1;
    REGNODE *b0;

    t1 = lbl_1_bss_4;
    t2 = t1;
    reg = t2;
    m1 = *(M726PTMF *)&lbl_1_data_A20;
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
        (((M726Cls *)o)->*(*(M726PMFARG *)&b2.mfn))(pp);
        fn_1_1C004((void *)&it);
    }
    b3.mfn = b2.mfn;
    b3.obj = b2.obj;
}
#pragma cplusplus reset

#pragma dont_inline on
/* fn_1_2147C 0x2147C: from near 1.00 m784DLL:fn_1_1B820 */
/* Set (fn != 0) or clear the post hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2147C {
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
extern "C" __iterator fn_1_21E30(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_21BC4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_21CEC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_229A8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_229A8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_21E30(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_21BC4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_4;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_4;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_2147C(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_21CEC(&manager->preUpdate, category);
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

#pragma dont_inline on
/* fn_1_21584 0x21584: from near 1.00 m784DLL:fn_1_1B820 */
/* Set (fn != 0) or clear the post hook of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_21584 {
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
extern "C" __iterator fn_1_21E30(__hook_map *self, const s32 &key);
extern "C" __hook_entry &fn_1_21BC4(__hook_map *self, const s32 &key);
extern "C" u32 fn_1_21CEC(__hook_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_229A8(__hook_map *self, const __hook_entry &value);
struct __const_iterator {
    const __node_base *position;
    __const_iterator(const __node_base *p) : position(p) {}
    __const_iterator(const __iterator &p) : position(p.position) {}
    bool equal(const __const_iterator &other) const { return position == other.position; }
};
inline bool operator==(const __const_iterator &a, const __const_iterator &b) { return a.equal(b); }
struct HookMap : __hook_map {
    pair<__iterator, bool> insert(const __hook_entry &entry) { return fn_1_229A8(this, entry); }
    __const_iterator find(const s32 &key) const { return fn_1_21E30(const_cast<HookMap *>(this), key); }
    __const_iterator last() const { return reinterpret_cast<__node_base *>(&const_cast<__anchor &>(node_root.second())); }
    u32 count_one(const s32 &key) const { return !(find(key) == last()); }
    u32 count(const s32 &key) { return count_one(key); }
    Hook &operator[](const s32 &key) { return fn_1_21BC4(this, key).second; }
};
template <class T, class U> inline pair<T, U> make_pair(T a, U b) { return pair<T, U>(a, b); }
struct GameObjectManager {
    GroupMap groups;
    HookMap preUpdate;
    HookMap postUpdate;
    static GameObjectManager *instance();
};
extern "C" GameObjectManager *lbl_1_bss_4;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_4;
}
inline __group_entry &__group_of(const __iterator &p)
{
    return static_cast<__group_map::node *>(const_cast<__node_base *>(p.position))->value;
}
extern "C" void fn_1_21584(s32 category, Hook hook)
{
    GameObjectManager *manager = GameObjectManager::instance();
    if (hook == 0) {
        fn_1_21CEC(&manager->postUpdate, category);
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

#pragma dont_inline on
/* fn_1_2168C 0x2168C: from near 1.00 m784DLL:fn_1_1B928 */
/* The list head of a type, or NULL. */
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

LNODE *fn_1_2168C(s32 key)
{
    M726REG *reg;
    RPAIR *pr;
    RNODE *e1;
    M726REG *a;
    M726REG *b;
    RNODE *e0;
    RNODE *volatile it;
    RNODE *tmp;
    RNODE *volatile end;

    a = lbl_1_bss_4;
    b = a;
    reg = b;
    fn_1_21AB8((REGNODE * *)((SPRNODE * *)(&tmp)), (REGMAP *)((struct M782RMap_s *)reg), &key);
    it = tmp;
    e0 = (RNODE *)&reg->types.root;
    e1 = e0;
    end = e1;
    if (it == end) {
        return NULL;
    }
    pr = &it->pair;
    return pr->val;
}

#pragma dont_inline on
/* fn_1_21718 0x21718: from near 1.00 m784DLL:fn_1_1B9B4 */
/* Number of live objects of a type. */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_21718 {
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
extern "C" __iterator fn_1_21AB8(__group_map *self, const s32 &key);
extern "C" pair<__iterator, bool> fn_1_1CCB8(__group_map *self, const __group_entry &value);
struct GroupMap {
    pair<__iterator, bool> insert(const __group_entry &entry) { return fn_1_1CCB8(&entries, entry); }
    __group_map entries;
    __iterator find(const s32 &key) { return fn_1_21AB8(&entries, key); }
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
extern "C" GameObjectManager *lbl_1_bss_4;
inline GameObjectManager *GameObjectManager::instance()
{
    ((void)0); /* assert(self != 0), compiled out */
    return lbl_1_bss_4;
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
extern "C" s32 fn_1_21718(s32 category)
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

#pragma dont_inline on
/* fn_1_2180C 0x2180C: from near 1.00 m784DLL:fn_1_1BAA8 */
/* Collects the objects of a type into out (a vector of pointers). */
void fn_1_2180C(s32 key, M726INTVEC *out)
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
    M726REG *tmp3;
    LNODE *q2;
    REGPAIR *pp;
    s32 **pd;
    LNODE *hd2;
    M726REG *reg;
    M726REG *r23;
    REGNODE *e2;
    M726REG *tmp;
    M726REG *tmp2;
    REGNODE *e1;

    out->count = 0;
    keyc = key;
    tmp = lbl_1_bss_4;
    tmp2 = tmp;
    tmp3 = tmp2;
    reg = tmp3;
    fn_1_21AB8(&found, &reg->types, &keyc);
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
            fn_1_44A4(out, pos, 1, (s32 *)&cur.n);
            q2 = cur.n;
            t1b = q2->next;
            t2b = t1b;
            cur.n = t2b;
        }
    }
}

#pragma dont_inline off
/* fn_1_2193C 0x2193C: from near 1.00 m784DLL:fn_1_100E0 */
SPRCACHE *fn_1_2193C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_2253C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline off
/* fn_1_219B8 0x219B8: from near 1.00 m784DLL:fn_1_FAD0 */
SPRCACHE *fn_1_219B8(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        if (m != 0) {
            SPRNODE **p = SprRoot(m);

            if (*p != 0) {
                SPRNODE **q = SprRoot(m);

                fn_1_21F3C(m, *q);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline off
/* fn_1_21A3C 0x21A3C: from near 1.00 m784DLL:fn_1_100E0 */
SPRCACHE *fn_1_21A3C(SPRCACHE *m, s16 del)
{
    if (m != 0) {
        SPRNODE **p = SprRoot(m);

        if (*p != 0) {
            SPRNODE **q = SprRoot(m);

            fn_1_21F3C(m, *q);
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}

#pragma dont_inline off
/* fn_1_21AB8 0x21AB8: from near 1.00 m784DLL:fn_1_1C0CC */
#pragma cplusplus on
namespace std {
namespace __fn_1_21AB8 {
extern "C" __iterator fn_1_21AB8(__int_map *self, const s32 &key)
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

#pragma dont_inline off
/* fn_1_21BC4 0x21BC4: from near 1.00 m784DLL:fn_1_1BE60 */
/* map[key] (inserts a zeroed entry when missing); returns the key/value pair. */
#pragma cplusplus on
namespace std {
namespace __fn_1_21BC4 {
extern "C" __int_map::node *fn_1_22CA4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" __int_pair &fn_1_21BC4(__int_map *self, const s32 &key)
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
        return fn_1_22CA4(self, parent, left, first, __int_pair(key, 0))->value;
    }
    return before->value;
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline off
/* fn_1_21CEC 0x21CEC: from near 1.00 m784DLL:fn_1_1BF88 */
/* map::erase(key): returns 1 if the key was present. */

u8 fn_1_21CEC(REGMAP *m, s32 *key)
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
    fn_1_22E0C(m, &pit->n);
    return 1;
}

#pragma dont_inline off
/* fn_1_21E30 0x21E30: from near 1.00 m784DLL:fn_1_1C0CC */
#pragma cplusplus on
namespace std {
namespace __fn_1_21E30 {
extern "C" __iterator fn_1_21E30(__int_map *self, const s32 &key)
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
/* fn_1_21F3C 0x21F3C: hand */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_21F3C {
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
extern "C" void *fn_1_223A4(Tree *self);
extern "C" void *fn_1_2239C(Tree *self);
extern "C" void fn_1_23124(void *allocator, Element *element);
extern "C" void fn_1_230FC(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_230F0(Tree *self);
extern "C" void *fn_1_230EC(TreeNode **root);
extern "C" void fn_1_21F3C(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_21F3C(self, node->left);
    }
    if (node->right) {
        fn_1_21F3C(self, node->right);
    }
    fn_1_23124(fn_1_223A4(self), &node->value);
    fn_1_230FC(fn_1_2239C(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_223A4(self), &node->value);
    deallocateNode(fn_1_2239C(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_230F0(self), &node->value);
    deallocateNode(fn_1_230EC(&self->root), node, 1);
}
extern "C" void fn_1_21F3C(Tree *self, TreeNode *node)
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
/* fn_1_2239C 0x2239C: hand */
void *fn_1_2239C(void *p)
{
    return (u8 *)p + 4;
}

#pragma dont_inline on
/* fn_1_223A4 0x223A4: hand */
void fn_1_223A4(SPRCACHE *m)
{
}

#pragma dont_inline off
/* fn_1_223A8 0x223A8: from near 1.00 m784DLL:fn_1_1CC44 */
#pragma cplusplus on
namespace std {
namespace __fn_1_223A8 {
extern "C" const bool lbl_1_data_A2E;
extern "C" const bool lbl_1_data_A2F;
extern "C" __int_map::node *fn_1_22B3C(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_223A8(__int_map *self, const __int_pair &value)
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
        p = fn_1_22B3C(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_A2E);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_A2F);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
/* fn_1_224FC 0x224FC: from near 1.00 m784DLL:fn_1_1CD98 */
void fn_1_224FC(REGMAP *m, u8 *a, u8 *b)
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

#pragma dont_inline on
/* fn_1_2253C 0x2253C: hand */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_2253C {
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
extern "C" void *fn_1_229A4(Tree *self);
extern "C" void *fn_1_2299C(Tree *self);
extern "C" void fn_1_23150(void *allocator, Element *element);
extern "C" void fn_1_23128(void *allocator, TreeNode *node, u32 count);
extern "C" void *fn_1_230F8(Tree *self);
extern "C" void *fn_1_230F4(TreeNode **root);
extern "C" void fn_1_2253C(Tree *self, TreeNode *node);
inline void destroyElement(void *, Element *element) { element->~Element(); }
inline void deallocateNode(void *, TreeNode *node, u32) { STD_DELETE(node); }
inline void destroy3(Tree *self, TreeNode *node)
{
    if (node->left) {
        fn_1_2253C(self, node->left);
    }
    if (node->right) {
        fn_1_2253C(self, node->right);
    }
    fn_1_23150(fn_1_229A4(self), &node->value);
    fn_1_23128(fn_1_2299C(self), node, 1);
}
inline void destroy2(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy3(self, node->left);
    }
    if (node->right) {
        destroy3(self, node->right);
    }
    destroyElement(fn_1_229A4(self), &node->value);
    deallocateNode(fn_1_2299C(self), node, 1);
}
inline void destroy1(Tree *self, TreeNode *node)
{
    if (node->left) {
        destroy2(self, node->left);
    }
    if (node->right) {
        destroy2(self, node->right);
    }
    destroyElement(fn_1_230F8(self), &node->value);
    deallocateNode(fn_1_230F4(&self->root), node, 1);
}
extern "C" void fn_1_2253C(Tree *self, TreeNode *node)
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
/* fn_1_2299C 0x2299C: hand */
void *fn_1_2299C(void *p)
{
    return (u8 *)p + 4;
}

#pragma dont_inline on
/* fn_1_229A4 0x229A4: hand */
void fn_1_229A4(SPRCACHE *m)
{
}

#pragma dont_inline off
/* fn_1_229A8 0x229A8: from near 1.00 m784DLL:fn_1_1CC44 */
#pragma cplusplus on
namespace std {
namespace __fn_1_229A8 {
extern "C" const bool lbl_1_data_A2C;
extern "C" const bool lbl_1_data_A2D;
extern "C" __int_map::node *fn_1_22CA4(__int_map *self, __int_map::node *parent, bool left, bool first, const __int_pair &value);
extern "C" pair<__iterator, bool> fn_1_229A8(__int_map *self, const __int_pair &value)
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
        p = fn_1_22CA4(self, static_cast<__int_map::node *>(parent), left, first, value);
        return pair<__iterator, bool>(__iterator(p), lbl_1_data_A2C);
    }
    return pair<__iterator, bool>(__iterator(before), lbl_1_data_A2D);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
/* fn_1_22AFC 0x22AFC: from near 1.00 m784DLL:fn_1_1CD98 */
void fn_1_22AFC(REGMAP *m, u8 *a, u8 *b)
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

#pragma dont_inline reset
/* fn_1_22B3C 0x22B3C: from near 1.00 m784DLL:fn_1_1CF40 */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_22B3C {
extern "C" char lbl_1_data_A4D[];
extern "C" void fn_1_16570(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_A67[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_A4D> __map_lbl_1_data_A4D;
extern "C" __map_lbl_1_data_A4D::node *fn_1_22B3C(__map_lbl_1_data_A4D *self, __map_lbl_1_data_A4D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_A67);
    }
    __map_lbl_1_data_A4D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16570(added, self->root());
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

#pragma dont_inline reset
/* fn_1_22CA4 0x22CA4: from near 1.00 m784DLL:fn_1_1CF40 */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_22CA4 {
extern "C" char lbl_1_data_A4D[];
extern "C" void fn_1_16570(__node_base *p, __node_base *root);
extern "C" char lbl_1_data_A67[];
typedef __tree<pair<s32, void *>, __map_compare<s32, pair<s32, void *> >, lbl_1_data_A4D> __map_lbl_1_data_A4D;
extern "C" __map_lbl_1_data_A4D::node *fn_1_22CA4(__map_lbl_1_data_A4D *self, __map_lbl_1_data_A4D::node *parent, bool left, bool first, const pair<s32, void *> &value)
{
    if (self->size() > self->max_size() - 1) {
        __msl_error(lbl_1_data_A67);
    }
    __map_lbl_1_data_A4D::node *added = self->node_alloc().allocate(1);
    self->alloc().construct(&added->value, value);
    added->left = added->right = 0;
    added->parent = parent;
    if (left) {
        parent->left = added;
    } else {
        parent->right = added;
    }
    ++self->sz();
    fn_1_16570(added, self->root());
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

#pragma dont_inline reset
/* fn_1_22E0C 0x22E0C: from near 1.00 m784DLL:fn_1_1D0A8 */
/* Erases the node at *it (advances *it to the successor when it is the begin node). */
#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_22E0C {
extern "C" void fn_1_1DD4C(__node_base *removed, __node_base *root);
extern "C" void fn_1_22E0C(__int_map *self, __iterator p)
{
    __int_map::node *victim = static_cast<__int_map::node *>(const_cast<__node_base *>(p.position));
    if (p == self->begin()) {
        self->ordering_first.second() = static_cast<__int_map::node *>(const_cast<__node_base *>((++p).position));
    }
    fn_1_1DD4C(victim, self->root());
    self->alloc().destroy(&victim->value);
    self->node_alloc().deallocate(victim, 1);
    --self->sz();
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_22F48 0x22F48: from near 1.00 m784DLL:fn_1_1D1E4 */
/* Registry base release: clears the singleton. */
void *fn_1_22F48(void *obj, s16 del)
{
    if (obj != 0) {
        lbl_1_bss_4 = NULL;
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline reset
/* fn_1_22FA4 0x22FA4: from near 1.00 m784DLL:fn_1_1D240 */
/* for_each over a live list: moves each node to a temp list and back, calling fn(node) in between. */
void fn_1_22FA4(LNODE *list, void (*fn)(void *obj))
{
    u8 e1;
    u8 e2;

    e1 = 0;     if ((list)->next == (list) && (list)->next == (list)->prev) {         e1 = 1;     }
    if (e1 == 0) {
        LNODE tmp;
        LNODE *t = &tmp;

        fn_1_23260((LNODE *)((void **)t));
        fn_1_23354(list, &tmp);
        goto check;
        do {
            LNODE *a = tmp.next;
            LNODE *b = a;
            LNODE *n = b;

            fn_1_232D0(n);
            fn_1_23324(n, list);
            fn(n);
        check:
            e2 = 0;     if ((&tmp)->next == (&tmp) && (&tmp)->next == (&tmp)->prev) {         e2 = 1;     }
        } while (e2 == 0);
        fn_1_2326C(&tmp, 0);
    }
}

#pragma dont_inline reset
/* fn_1_23094 0x23094: from near 1.00 m784DLL:fn_1_1D330 */
void *fn_1_23094(void *obj, s16 del)
{
    if (obj != 0) {
        fn_1_2326C((LNODE *)obj, 0);
        if (del > 0) {
            OpDelete(obj);
        }
    }
    return obj;
}

#pragma dont_inline on
/* fn_1_230EC 0x230EC: hand */
void fn_1_230EC(void *p)
{
}

#pragma dont_inline on
/* fn_1_230F0 0x230F0: hand */
void fn_1_230F0(SPRCACHE *m)
{
}

#pragma dont_inline on
/* fn_1_230F4 0x230F4: hand */
void fn_1_230F4(void *p)
{
}

#pragma dont_inline on
/* fn_1_230F8 0x230F8: hand */
void fn_1_230F8(SPRCACHE *m)
{
}

#pragma dont_inline on
/* fn_1_230FC 0x230FC: hand */
void fn_1_230FC(void *alloc, SPRNODE *n, s32 cnt)
{
    OpDelete(n);
}

#pragma dont_inline on
/* fn_1_23124 0x23124: hand */
void fn_1_23124(SPRCACHE *m, void *p)
{
}

#pragma dont_inline on
/* fn_1_23128 0x23128: hand */
void fn_1_23128(void *alloc, SPRNODE *n, s32 cnt)
{
    OpDelete(n);
}

#pragma dont_inline on
/* fn_1_23150 0x23150: hand */
void fn_1_23150(SPRCACHE *m, void *p)
{
}

#pragma dont_inline off
/* fn_1_23154 0x23154: hand */
extern void *fn_1_23154(struct M726Hook_s *thisP)
{
    fn_1_24974((M726MODELREC *)thisP, (void *)fn_1_2321C);
    M726F(thisP, 0x4, void *) = lbl_1_data_A88;
    fn_1_2527C((M726MODELREC *)thisP, (M726MODELREC *)thisP);
    return thisP;
}

#pragma dont_inline off
/* fn_1_231A8 0x231A8: hand */
extern void *fn_1_231A8(void *thisP, s16 del)
{
    if (thisP != 0) {
        M726F(thisP, 0x4, void *) = lbl_1_data_A88;
        if (thisP != 0) {
            if (thisP != 0) {
                fn_1_24CF4((M726MODELREC *)thisP, -1);
            }
        }
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* Hu3D hook callback: forwards to the owner's virtual draw (vtbl +0xC). */
#pragma cplusplus on
namespace std {
namespace __fn_1_2321C {
struct HookOwner {
    u32 word;
    virtual ~HookOwner();
    virtual void draw(f32 (*matrix)[4]);
};
struct HU3D_MODEL {
    u8 pad0[0x120];
    HookOwner *hookData;
};
extern "C" void fn_1_2321C(HU3D_MODEL *model, f32 (*matrix)[4])
{
    model->hookData->draw(matrix);
}
class __done; /* instantiates the templates above, while C++ is on */
}
}
#pragma cplusplus reset

#pragma dont_inline reset
void fn_1_23260(LNODE *n)
{

    n->next = n;
    n->prev = n;
}

#pragma dont_inline reset
/* fn_1_2326C 0x2326C: from near 1.00 m784DLL:fn_1_1D508 */
/* Unlink (and optionally delete). */
void *fn_1_2326C(LNODE *n, s16 del)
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

#pragma dont_inline reset
/* Unlink and self-link. */
void fn_1_232D0(LNODE *n)
{
    n->next->prev = n->prev;
    n->prev->next = n->next;
    n->next = n;
    n->prev = n;
}

#pragma dont_inline reset
/* Insert n after pos. */
void fn_1_232F4(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->prev = p;
    n->next = p->next;
    p->next->prev = n;
    p->next = n;
}

#pragma dont_inline reset
/* Insert n before pos. */
void fn_1_23324(LNODE *n, LNODE *pos)
{
    LNODE *p = pos;

    n->next = p;
    n->prev = p->prev;
    p->prev->next = n;
    p->prev = n;
}

#pragma dont_inline reset
/* Moves every node of `this` before `other`. */
void fn_1_23354(LNODE *thisP, LNODE *other)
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

#pragma dont_inline reset
/* list::sort(cmp): sort the next chain, then rebuild the prev links. */
void fn_1_233DC(LNODE *thisP, LSNCMP cmp)
{
    u8 empty = 0;

    if (thisP->next == thisP && thisP->next == thisP->prev) {
        empty = 1;
    }
    if (empty == 0) {
        LSN *n;
        LNODE *p;

        thisP->prev->next = NULL;
        n = fn_1_23494(cmp, (LSN *)thisP->next);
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

#pragma dont_inline reset
/* fn_1_23494 0x23494: near 1.00 m784DLL:fn_1_1D730 + */
#pragma dont_inline off
LSN * fn_1_23494(LSNCMP cmp, LSN *head)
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
    second = fn_1_23B3C(first);
    first = fn_1_23494(cmp, first);
    second = fn_1_23494(cmp, second);
    return fn_1_23B90(cmp, first, second);
}
#pragma dont_inline reset

#pragma dont_inline on
LSN *fn_1_23B3C(LSN *a)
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

#pragma dont_inline on
LSN *fn_1_23B90(LSNCMP cmp, LSN *a, LSN *b)
{
    struct {
        LSN *next;
        LSN *prev;
    } head;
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

#pragma dont_inline reset
/* fn_1_23C3C 0x23C3C: from near 1.00 m784DLL:GameShell_ctor */
GAMESHELL *fn_1_23C3C(GAMESHELL *thisP)
{
    s32 i;

    ShellInst = thisP;
    thisP->vtbl = &lbl_1_data_A98;
    thisP->mode = 0;
    thisP->retHis = 1;
    ThreadBaseNop();
    for (i = 0; i < 8; i++) {
        thisP->winner[i] = -1;
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_23CC0 0x23CC0: from near 1.00 m784DLL:GameShell_dtor */
GAMESHELL *fn_1_23CC0(GAMESHELL *thisP, s16 del)
{
    if (thisP != 0) {
        thisP->vtbl = &lbl_1_data_A98;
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
/* GameShell_Start 0x23DC8: from m784DLL */
#pragma dont_inline off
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

#pragma dont_inline reset
/* GameShell_StartActor 0x23E4C: from m784DLL */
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

#pragma dont_inline reset
/* GameShell_SetNoFade 0x23EB4: from m784DLL */
void GameShell_SetNoFade(void)
{
    ShellNoFade = 1;
}

#pragma dont_inline reset
/* GameShell_ObjFunc 0x23EC8: from m784DLL */
void GameShell_ObjFunc(OMOBJ *obj)
{
    if (omSysExitReq != 0 && !WipeCheckEnd()) {
        WipeFadeOut();
        if (ShellNoFade == 0) {
            HuAudFadeOut(1000);
        }
        obj->objFunc = GameShell_ExitObjFunc;
    } else {
        GAMESHELL *shell = ShellGet();

        GameShell_IsFinal(shell);
    }
}

#pragma dont_inline reset
/* GameShell_IsFinal 0x23F6C: from m784DLL */
#pragma cplusplus on
/* C++ view of GAMESHELL (same layout, vptr at +0) for the virtual dispatch (as in m708dll.h). */
class M726GameShellV {
public:
    virtual M726GameShellV *vdtor(s16 del);
    virtual void setup(OMOBJMAN *objMan);
    virtual void update();
    virtual void onExit();
};
extern "C" void GameShell_IsFinal(GAMESHELL *shell)
{
    s32 done;

    ((M726GameShellV *)shell)->update();
    done = 0;
    if (shell->mode > 0 && --shell->mode == 0) {
        done = 1;
    }
}
#pragma cplusplus reset

#pragma dont_inline reset
/* GameShell_ExitObjFunc 0x23FD8: from m735DLL */
#pragma cplusplus on
extern "C" void GameShell_ExitObjFunc(OMOBJ *obj)
{
    GAMESHELL *shell = ShellGet_26354();
    GAMESHELL *del;
    s32 done;
    s32 ret;

    if (WipeCheckEnd()) {
        ((M726GameShellV *)shell)->update();
        done = 0;
        if (shell->mode > 0 && --shell->mode == 0) {
            done = 1;
        }
        (void)done; // MATCH HACK
        return;
    }
    ((M726GameShellV *)shell)->onExit();
    del = shell;
    if (del != 0) {
        del = (GAMESHELL *)((M726GameShellV *)del)->vdtor(1);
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

#pragma dont_inline reset
/* GameShell_WinnerAdd 0x240D4: from m735DLL */
void GameShell_WinnerAdd(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = ShellInst;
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

#pragma dont_inline reset
/* GameShell_IsWinner 0x24148: from m735DLL */
s32 GameShell_IsWinner(s32 player)
{
    GAMESHELL *shell;
    GAMESHELL *s;
    GAMESHELL *s2;
    s32 *winner;
    s32 i;

    s = ShellInst;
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

#pragma dont_inline reset
/* GameShell_MesStart 0x241BC: from m784DLL */
void GameShell_MesStart(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 0);
}

#pragma dont_inline reset
/* GameShell_MesFinish 0x2421C: from m784DLL */
void GameShell_MesFinish(void)
{
    GAMESHELL *a = ShellInst;
    GAMESHELL *b = a;
    GAMESHELL *c = b;

    c->mesId = (s16)GMesCreate(2, 1);
}

#pragma dont_inline reset
/* GameShell_MesDone 0x2427C: from m735DLL */
u8 GameShell_MesDone(void)
{
    GAMESHELL *a = ShellInst;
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

#pragma dont_inline reset
/* GameShell_ShowResult 0x242F8: from m735DLL */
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
    shell->mode = lbl_1_bss_74;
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
/* GameShell_ShowRecord 0x244D8: from m784DLL */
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

#pragma dont_inline reset
/* WipeFadeIn 0x24558: from m784DLL */
void WipeFadeIn(void)
{
    WipeCreate(1, 5, 60);
}

#pragma dont_inline reset
/* WipeFadeOut 0x24584: from m784DLL */
void WipeFadeOut(void)
{
    WipeCreate(2, 0, 60);
}

#pragma dont_inline reset
/* GameShell_Finish 0x245B0: from m784DLL */
void GameShell_Finish(void)
{
    ShellExitNormal = 1;
    omSysExitReq = 1;
}

#pragma dont_inline on
/* fn_1_245D4 0x245D4: hand */
void fn_1_245D4(void)
{
}

#pragma dont_inline reset
/* fn_1_245D8 0x245D8: from near 1.00 m784DLL:GameShell_FadeOutWait */
void fn_1_245D8(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(2, 0, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

#pragma dont_inline reset
/* fn_1_24638 0x24638: from near 1.00 m784DLL:GameShell_FadeOutWait */
void fn_1_24638(void *thread)
{
    WipeColorSet(0, 0, 0);
    WipeCreate(1, 5, 60);
    while (WipeCheckEnd()) {
        ThreadYield(thread, 0);
    }
}

#pragma dont_inline reset
/* fn_1_24698 0x24698: near 1.00 m784DLL:fn_1_BBB0 + */
/* Timer base release: clears the singleton. */
M726TIMER *fn_1_24698(M726TIMER *thisP, s16 del)
{
    if (thisP != 0) {
        ShellInst = NULL;
        if (del > 0) {
            OpDelete(thisP);
        }
    }
    return thisP;
}

#pragma dont_inline reset
/* fn_1_246F4 0x246F4: from near 1.00 m784DLL:fn_1_6FA8 */
/* Static initializer for the frame counts (2 s, 3.5 s, 3.5 s). */
void fn_1_246F4(void)
{
    lbl_1_bss_70 = SecToFrames(2);
    lbl_1_bss_74 = (s32)SecToFramesF(3.5);
    lbl_1_bss_78 = (s32)SecToFramesF(3.5);
}

#pragma dont_inline on
/* fn_1_24774 0x24774: hand */
void fn_1_24774(void)
{
}

#pragma dont_inline reset
/* Default attributes applied to every new model (set by the two flag setters at the end of this slice). */
void fn_1_24778(M726MODELREC *thisP)
{
    if (lbl_1_bss_80 != 0) {
        fn_1_24D3C(thisP, 0x4000);
    }
    if (lbl_1_bss_81 != 0) {
        fn_1_24D3C(thisP, 0x40000040);
        fn_1_24D3C(thisP, 0x40000001);
    }
}

#pragma dont_inline reset
#pragma dont_inline off
M726MODELREC *fn_1_247F4(M726MODELREC *thisP, void *data)
{
    s16 id = Hu3DModelCreate(data);

    thisP->model = id;
    fn_1_24778(thisP);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline reset
M726MODELREC *fn_1_24890(M726MODELREC *thisP, s32 dataNum)
{

    thisP->model = -1;
    fn_1_248D4(thisP, dataNum);
    return thisP;
}

#pragma dont_inline reset
#pragma dont_inline off
void fn_1_248D4(M726MODELREC *thisP, s32 dataNum)
{
    fn_1_24CF4(thisP, Hu3DModelCreate(HuDataSelHeapReadNum(dataNum, 0x10000000, 2)));
    fn_1_24778(thisP);
}
#pragma dont_inline reset

#pragma dont_inline reset
#pragma dont_inline off
void *fn_1_24974(M726MODELREC *thisP, void *fn)
{
    s16 id = Hu3DHookFuncCreate(fn);

    thisP->model = id;
    fn_1_24778(thisP);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline reset
/* Maps a character slot (0..4) to its CharModel flag bit. */
s32 fn_1_24A10(s32 n)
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

#pragma dont_inline off
/* fn_1_24A7C 0x24A7C: hand */
extern struct M726Model_s *fn_1_24A7C(struct M726Model_s *thisP, s32 charNo, s32 step)
{
    s32 flags = 0;
    s16 id;
    s32 f;

    switch (step) {
        case 0:
            flags = 1;
            break;
        case 1:
            flags = 2;
            break;
        case 2:
            flags = 4;
            break;
        case 3:
            flags = 8;
            break;
        case 4:
            flags = 0x10;
            break;
    }
    f = flags;
    id = CharModelCreate(charNo, f);
    *(s16 *)thisP = id;
    if (lbl_1_bss_80 != 0) {
        fn_1_24D3C((M726MODELREC *)thisP, 0x4000);
    }
    if (lbl_1_bss_81 != 0) {
        fn_1_24D3C((M726MODELREC *)thisP, 0x40000040);
        fn_1_24D3C((M726MODELREC *)thisP, 0x40000001);
    }
    return thisP;
}

#pragma dont_inline reset
/* Copy constructor: link to the source model. */
#pragma dont_inline off
M726MODELREC *fn_1_24B90(M726MODELREC *thisP, M726MODELREC *volatile src)
{
    s16 link;
    s16 id = (s16)src->model;

    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_24778(thisP);
    return thisP;
}
#pragma dont_inline reset

#pragma dont_inline reset
M726MODELREC *fn_1_24C40(M726MODELREC *thisP, M726MODELREC *src)
{
    s16 link;
    s16 id = (s16)src->model;
    link = Hu3DModelLink(id);

    thisP->model = link;
    fn_1_24778(thisP);
    return thisP;
}

#pragma dont_inline reset
/* Kills the current model (if any) and takes ownership of id. */
s16 fn_1_24CF4(M726MODELREC *thisP, s16 id)
{

    if (thisP->model >= 0) {
        Hu3DModelKill(thisP->model);
    }
    return thisP->model = id;
}

#pragma dont_inline off
/* fn_1_24D3C 0x24D3C: hand */
extern void fn_1_24D3C(M726MODELREC *thisP, s32 attr)
{
    Hu3DModelAttrSet(thisP->model, attr);
}

#pragma dont_inline off
/* fn_1_24D74 0x24D74: hand */
void fn_1_24D74(M726MODELREC *thisP, u32 attr)
{
    Hu3DModelAttrReset(thisP->model, attr);
}

#pragma dont_inline reset
u32 fn_1_24DAC(M726MODELREC *thisP)
{
    return Hu3DModelAttrGet((s16)thisP->model);
}

#pragma dont_inline reset
/* Pos, rot, scale from a 0x18-offset block of three Vecs. */
void fn_1_24DE0(M726MODELREC *thisP, f32 *src)
{
    s16 id = thisP->model;

    Hu3DModelPosSet(id, src[6], src[7], src[8]);
    Hu3DModelRotSet(id, src[9], src[10], src[11]);
    Hu3DModelScaleSet(id, src[12], src[13], src[14]);
}

#pragma dont_inline reset
void fn_1_24E5C(M726MODELREC *thisP, Vec *v)
{

    Hu3DModelPosSet(thisP->model, v->x, v->y, v->z);
}

#pragma dont_inline reset
Vec *fn_1_24EA4(M726MODELREC *thisP, Vec *v)
{
    Hu3DModelPosGet((s16)thisP->model, v);
    return v;
}

#pragma dont_inline reset
void fn_1_24EEC(M726MODELREC *thisP, Vec *v)
{

    Hu3DModelRotSet(thisP->model, v->x, v->y, v->z);
}

#pragma dont_inline reset
Vec *fn_1_24F34(M726MODELREC *thisP, Vec *v)
{
    Hu3DModelRotGet((s16)thisP->model, v);
    return v;
}

#pragma dont_inline reset
/* Y rotation only. */
void fn_1_24F7C(M726MODELREC *thisP, f32 y)
{
    Hu3DModelRotSet(thisP->model, 0.0f, y, 0.0f);
}

#pragma dont_inline reset
f32 fn_1_24FCC(M726MODELREC *thisP)
{
    Vec rot;

    Hu3DModelRotGet((s16)thisP->model, &rot);
    return rot.y;
}

#pragma dont_inline reset
void fn_1_25008(M726MODELREC *thisP, Vec *v)
{

    Hu3DModelScaleSet(thisP->model, v->x, v->y, v->z);
}

#pragma dont_inline reset
void fn_1_25050(M726MODELREC *thisP, f32 s)
{
    Hu3DModelScaleSet(thisP->model, s, s, s);
}

#pragma dont_inline reset
void fn_1_25098(M726MODELREC *thisP, f32 lvl)
{
    Hu3DModelTPLvlSet(thisP->model, lvl);
}

#pragma dont_inline reset
void fn_1_250D0(M726MODELREC *thisP, s16 layer)
{

    Hu3DModelLayerSet(thisP->model, layer);
}

#pragma dont_inline reset
void fn_1_25108(M726MODELREC *thisP, u16 bit)
{

    Hu3DModelCameraSet(thisP->model, bit);
}

#pragma dont_inline reset
u8 fn_1_25140(M726MODELREC *thisP, u16 bit)
{
    return Hu3DModelCameraInfoSet((s16)thisP->model, bit) != 0;
}

#pragma dont_inline reset
void fn_1_2518C(M726MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color)
{
    s16 light = Hu3DModelLightIdGet((s16)thisP->model, objName);

    Hu3DGLightParamGet((s16)light, pos, dir, color);
}

#pragma dont_inline reset
void fn_1_251F4(M726MODELREC *thisP, u8 dynamicF)
{
    Hu3DModelLightInfoSet(thisP->model, (u8)!dynamicF);
}

#pragma dont_inline reset
/* Ambient colour (R, B, G order as stored). */
void fn_1_25238(M726MODELREC *thisP, Vec *v)
{
    HU3D_MODEL *d = &Hu3DData[thisP->model];

    d->ambR = v->x;
    d->ambG = v->y;
    d->ambB = v->z;
}

#pragma dont_inline reset
void fn_1_2527C(M726MODELREC *thisP, void *p)
{

    Hu3DData[thisP->model].hookData = p;
}

#pragma dont_inline reset
Mtx *fn_1_2529C(M726MODELREC *thisP)
{
    return &Hu3DData[thisP->model].mtx;
}

#pragma dont_inline reset
void fn_1_252BC(M726MODELREC *thisP, Mtx src)
{
    Mtx *dst;
    Mtx *d0 = &Hu3DData[thisP->model].mtx;

    dst = d0;
    PSMTXCopy(src, *dst);

}

#pragma dont_inline reset
void fn_1_25324(M726MODELREC *thisP, char *objName, Mtx mtx)
{
    Hu3DModelObjMtxGet((s16)thisP->model, objName, mtx);
}

#pragma dont_inline reset
M726NODE *fn_1_25368(M726MODELREC *thisP, const char *name)
{
    M726NODE *obj = (M726NODE *)Hu3DModelObjPtrGet((s16)thisP->model, (char *)name);

    return obj;
}

#pragma dont_inline reset
/* fn_1_253B4 0x253B4: from near 1.00 m784DLL:fn_1_1F650 */
/* Collects the name of every HSF object of the model into out (vector of char *). */
void fn_1_253B4(M726MODELREC *thisP, M726VEC *out)
{
    out->count = 0;
    if (thisP->model >= 0) {
        HSF_DATA *hsf = Hu3DData[thisP->model].hsf;
        HSF_OBJECT *obj = hsf->object;
        s32 i;

        for (i = 0; i < hsf->objectNum;) {
            void **pd = (void **)&out->data;
            void **endp = (void **)*pd + out->count;

            fn_1_44A4((M726INTVEC *)out, (s32 *)endp, 1, (s32 *)((void **)obj));
            i++;
            obj += 1;
        }
    }
}

#pragma dont_inline reset
/* fn_1_25460 0x25460: from near 1.00 m784DLL:fn_1_1F6FC */
void fn_1_25460(M726MODELREC *thisP, M726VEC *out, char *name)
{
    M726VEC tmp;
    M726VEC *a = &tmp;
    M726VEC *b = a;

    b->unk0 = 0;
    b->count = 0;
    b->data = NULL;
    fn_1_198E8(b, 1, (s32 *)&name);
    fn_1_25618(thisP, out, &tmp);
    if (tmp.data != 0) {
        void *d = tmp.data;

        OpDelete(d);
    }
}

#pragma dont_inline reset
/* fn_1_254F8 0x254F8: from near 1.00 m784DLL:fn_1_6544 */
M726INTVEC *fn_1_254F8(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_2558C 0x2558C: from near 1.00 m784DLL:fn_1_65D8 */
M726INTVEC *fn_1_2558C(M726INTVEC *thisP, s16 del)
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

#pragma dont_inline reset
/* fn_1_25618 0x25618: from near 1.00 m784DLL:fn_1_1F8B4 */
#pragma cplusplus on
namespace std {
namespace __fn_1_25618 {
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
extern "C" void fn_1_44A4(WordList *self, u32 *position, u32 number, const u32 &value);
extern "C" u32 *fn_1_263A0(WordList *self, u32 *position);
template <> inline void PointerList<u32>::push_back(const u32 &value) { fn_1_44A4(this, end(), 1, value); }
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
        fn_1_44A4(&words, words.end(), 1, word);
    }
    iterator erase(iterator position)
    {
        return reinterpret_cast<iterator>(fn_1_263A0(&words, reinterpret_cast<u32 *>(position)));
    }
};
extern "C" void fn_1_25618(s16 *model, NameList *found, NameList *names)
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

#pragma dont_inline reset
/* fn_1_25794 0x25794: from near 1.00 m786dll:fn_1_10A70 */
void fn_1_25794(M726MODELREC *thisP)
{
    Hu3DModelShadowSet(thisP->model);
}

#pragma dont_inline reset
/* fn_1_257C4 0x257C4: from near 1.00 m784DLL:fn_1_1FA60 */
/* Object visibility bits live in the const data (+8) flags. */
void fn_1_257C4(M726MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags |= 0x400;
}

#pragma dont_inline reset
/* fn_1_25828 0x25828: from near 1.00 m784DLL:fn_1_1FBF0 */
void fn_1_25828(M726MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x400;
}

#pragma dont_inline reset
/* fn_1_2588C 0x2588C: from near 1.00 m786dll:fn_1_10A70 */
void fn_1_2588C(M726MODELREC *thisP)
{
    Hu3DModelShadowReset(thisP->model);
}

#pragma dont_inline reset
/* fn_1_258BC 0x258BC: from near 1.00 m786dll:fn_1_10A70 */
void fn_1_258BC(M726MODELREC *thisP)
{
    Hu3DModelShadowMapSet(thisP->model);
}

#pragma dont_inline reset
void fn_1_258EC(M726MODELREC *thisP, char *objName)
{
    Hu3DModelShadowMapObjSet(thisP->model, objName);
}

#pragma dont_inline reset
void fn_1_25924(M726MODELREC *thisP)
{
    Hu3DModelShadowMapReset(thisP->model);
}

#pragma dont_inline reset
/* fn_1_25954 0x25954: from near 1.00 m784DLL:fn_1_1FBF0 */
void fn_1_25954(M726MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;
    u32 *flags = obj->constData;

    *flags &= ~0x8;
}

#pragma dont_inline reset
/* fn_1_259B8 0x259B8: from near 1.00 m784DLL:fn_1_1FC54 */
/* Hide / show an object (flag bit 0x400 in the object flags; hide also zeroes its scale). */
void fn_1_259B8(M726MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags |= 0x400;
}

#pragma dont_inline reset
/* fn_1_25A18 0x25A18: from near 1.00 m784DLL:fn_1_1FCB4 */
void fn_1_25A18(M726MODELREC *thisP, char *objName)
{
    HSF_OBJECT *o1 = Hu3DModelObjPtrGet((s16)thisP->model, objName);
    HSF_OBJECT *o2 = o1;
    HSF_OBJECT *o3 = o2;
    HSF_OBJECT *obj = o3;

    obj->flags &= ~0x400;
}

#pragma dont_inline reset
/* fn_1_25A78 0x25A78: from near 1.00 m784DLL:fn_1_1FD14 */
void fn_1_25A78(M726MODELREC *thisP, char *objName)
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

#pragma dont_inline reset
/* fn_1_25B0C 0x25B0C: from near 1.00 m784DLL:fn_1_1FDA8 */
void fn_1_25B0C(M726MODELREC *thisP, char *objName)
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

#pragma dont_inline reset
Vec *fn_1_25BA0(M726MODELREC *thisP, char *objName, Vec *out)
{

    Hu3DModelObjPosGet((s16)thisP->model, objName, out);
    return out;
}

#pragma dont_inline reset
/* fn_1_25BF0 0x25BF0: from near 1.00 m784DLL:fn_1_1FEFC */
void fn_1_25BF0(M726MODELREC *thisP, f32 t)
{
    Hu3DMotionTimeSet(thisP->model, t);
}

#pragma dont_inline reset
/* fn_1_25C28 0x25C28: from near 1.00 m784DLL:fn_1_1FEFC */
void fn_1_25C28(M726MODELREC *thisP, f32 t)
{
    Hu3DMotionOverlayTimeSet(thisP->model, t);
}

#pragma dont_inline reset
/* fn_1_25C60 0x25C60: from near 1.00 m784DLL:fn_1_1FEFC */
void fn_1_25C60(M726MODELREC *thisP, f32 t)
{
    Hu3DMotionShapeTimeSet(thisP->model, t);
}

#pragma dont_inline reset
/* Sets the motion range on the shift motion when one is playing, else on the main motion. */
void fn_1_25C98(M726MODELREC *thisP, f32 start, f32 end)
{
    if (Hu3DMotionShiftIDGet(thisP->model) < 0) {
        Hu3DMotionStartEndSet(thisP->model, start, end);
    } else {
        Hu3DMotionShiftStartEndSet(thisP->model, start, end);
    }
}

#pragma dont_inline reset
f32 fn_1_25D10(M726MODELREC *thisP)
{
    f32 t;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0) {
        t = Hu3DMotionTimeGet((s16)thisP->model);
    } else {
        t = Hu3DMotionShiftTimeGet((s16)thisP->model) - 1.0f;
    }
    return t;
}

#pragma dont_inline reset
f32 fn_1_25D94(M726MODELREC *thisP)
{
    return Hu3DMotionOverlayTimeGet((s16)thisP->model);
}

#pragma dont_inline reset
f32 fn_1_25DC8(M726MODELREC *thisP)
{
    return Hu3DMotionShapeTimeGet((s16)thisP->model);
}

#pragma dont_inline reset
/* fn_1_25DFC 0x25DFC: from near 1.00 m784DLL:fn_1_20100 */
f32 fn_1_25DFC(M726MODELREC *thisP)
{
    return Hu3DMotionMaxTimeGet((s16)thisP->model);
}

#pragma dont_inline reset
/* fn_1_25E30 0x25E30: from near 1.00 m784DLL:fn_1_20100 */
f32 fn_1_25E30(M726MODELREC *thisP)
{
    return Hu3DMotionOverlayMaxTimeGet((s16)thisP->model);
}

#pragma dont_inline reset
f32 fn_1_25E64(M726MODELREC *thisP)
{
    return Hu3DMotionShapeMaxTimeGet((s16)thisP->model);
}

#pragma dont_inline reset
/* Motion speed (flag: value is in frames, convert to the engine unit) for main, shift and cluster motions. */
void fn_1_25E98(M726MODELREC *thisP, f32 speed, u8 inFrames)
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

#pragma dont_inline reset
void fn_1_25FA0(M726MODELREC *thisP, f32 speed, u8 inFrames)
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

#pragma dont_inline reset
u8 fn_1_26040(M726MODELREC *thisP)
{
    u8 r = 0;

    if (Hu3DMotionShiftIDGet((s16)thisP->model) < 0 && Hu3DMotionEndCheck((s16)thisP->model) != 0) {
        r = 1;
    }
    return r;
}

#pragma dont_inline reset
/* Shape motion finished? (1 when there is none) */
s32 fn_1_260A8(M726MODELREC *thisP)
{
    u32 attr;
    f32 mx;
    f32 t;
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

#pragma dont_inline reset
u8 fn_1_261D0(M726MODELREC *thisP)
{
    return Hu3DMotionOverlayEndCheck((s16)thisP->model) != 0;
}

#pragma dont_inline reset
/* fn_1_26214 0x26214: from near 1.00 m786dll:fn_1_10A70 */
void fn_1_26214(M726MODELREC *thisP)
{
    Hu3DMotionCalc(thisP->model);
}

#pragma dont_inline reset
/* fn_1_26244 0x26244: from near 1.00 m786dll:fn_1_10A70 */
void fn_1_26244(M726MODELREC *thisP)
{
    Hu3DMotionOverlayReset(thisP->model);
}

#pragma dont_inline reset
void fn_1_26274(M726MODELREC *thisP, char *objName, u32 attr)
{
    Hu3DMotionNoMotSet(thisP->model, objName, attr);
}

#pragma dont_inline reset
void fn_1_262B4(M726MODELREC *thisP, char *objName, s16 hookModel)
{
    Hu3DModelHookSet(thisP->model, objName, hookModel);
}

#pragma dont_inline reset
void fn_1_262F4(M726MODELREC *thisP)
{
    Hu3DModelHookReset(thisP->model);
}

#pragma dont_inline reset
/* Moves model `dst` to the position of an object of this model. */
void fn_1_26324(M726MODELREC *thisP, char *objName, s16 dst)
{
    Vec pos;

    Hu3DModelObjPosGet(thisP->model, objName, &pos);
    Hu3DModelPosSet(dst, pos.x, pos.y, pos.z);
}

#pragma dont_inline reset
void fn_1_26378(void)
{
    lbl_1_bss_80 = 1;
}

#pragma dont_inline reset
void fn_1_2638C(void)
{
    lbl_1_bss_81 = 1;
}

#pragma dont_inline off
/* fn_1_263A0 0x263A0: from near 1.00 m784DLL:fn_1_2063C */
void **fn_1_263A0(M726VEC *v, void **it)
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

#pragma dont_inline off
/* fn_1_26430 0x26430: hand */
M726CHAR *fn_1_26430(M726CHAR *thisP, s32 dataNum)
{
    M726VEC *a;
    M726VEC *v;

    fn_1_24890((M726MODELREC *)thisP, dataNum);
    a = (M726VEC *)((u8 *)thisP + 4);
    v = a;
    v->unk0 = 0;
    v->count = 0;
    v->data = 0;
    return thisP;
}

#pragma dont_inline off
/* fn_1_2649C 0x2649C: from near 1.00 m784DLL:fn_1_15908 */
void *fn_1_2649C(void *p, s16 del)
{
    if (p != 0) {
        if (p != 0) {
            fn_1_27344(p, 0);
        }
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline off
/* fn_1_264FC 0x264FC: from near 1.00 m784DLL:fn_1_15968 */
void *fn_1_264FC(void *p, s16 del)
{
    if (p != 0) {
        fn_1_27344(p, 0);
        if (del > 0) {
            OpDelete(p);
        }
    }
    return p;
}

#pragma dont_inline on
/* fn_1_26554 0x26554: hand */
M726CHAR *fn_1_26554(M726CHAR *thisP, M726CHAR *dataNum)
{
    s32 *w;
    s32 *v;

    fn_1_24C40((M726MODELREC *)thisP, (M726MODELREC *)(long)dataNum);
    w = (s32 *)((u8 *)thisP + 4);
    v = w;
    v[0] = 0;
    v[1] = 0;
    v[2] = 0;
    return thisP;
}

#pragma dont_inline off
/* fn_1_265C0 0x265C0: hand */
#pragma dont_inline on
void * fn_1_265C0(M727MODEL2 *m, s16 del)
{
    if (m != 0) {
        if (&m->motions != 0) {
            if (&m->motions != 0) {
                (extern M727VEC *)fn_1_27344((M726VEC *)(&m->motions), 0);
            }
        }
        if (m != 0) {
            if (m != 0) {
                fn_1_24CF4((M726MODELREC *)(&m->m), -1);
            }
        }
        if (del > 0) {
            OpDelete(m);
        }
    }
    return m;
}
#pragma dont_inline reset

#pragma dont_inline reset
/* fn_1_2664C 0x2664C: from near 1.00 m751DLL:fn_1_2955C */
/* Load a joint motion and append it to the list. */
void fn_1_2664C(M727MODEL2 *c, u32 key)
{
    void **pd;
    void *d;
    s16 mot;
    u32 k2;
    s16 m2;
    s16 mid;
    M727MOTENT *pos;
    M727MOTENT ent;

    d = HuDataSelHeapReadNum(key, 0x10000000, 2);
    mid = (s16)c->m.id;
    mot = Hu3DJointMotion(mid, d);
    m2 = (s16)(s32)mot;
    k2 = key;
    ent.key = k2;
    ent.mot = (s16)m2;
    pd = &c->motions.data;
    pos = (M727MOTENT *)*pd + c->motions.count;
    fn_1_26D0C((M726VEC *)((M727VEC *)&c->motions), (void *)pos, 1, (void *)(&ent));
}

#pragma dont_inline reset
/* fn_1_266E8 0x266E8: from near 1.00 m751DLL:fn_1_295F8 */
/* Load a list of joint motions. */
#pragma dont_inline on
void fn_1_266E8(M737CHAR *c, const u32 *keys, s32 n)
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
        fn_1_26D0C((M726VEC *)((M727VEC *)(&c->motions)), (void *)((void *)pos), 1, (void *)((void *)(&ent)));
    }
}
#pragma dont_inline reset

#pragma dont_inline off
/* fn_1_267AC 0x267AC: hand */
#pragma dont_inline on
void fn_1_267AC(M730CHAR *c, u32 key, u32 attr)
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

    e0 = (s16)(u32)c->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(u32)c->model;
        t = (s16)(u32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(u32)t;
    mot = fn_1_26B90((M726MODEL2 *)((M730MODEL2 *)c), key);
    if (mot != cur) {
        e1 = (s16)(u32)c->model;
        Hu3DMotionSet(e1, (s16)mot);
        e2 = (s16)(u32)c->model;
        Hu3DMotionSpeedSet(e2, lbl_1_rodata_EB0);
        setBits = attr & 0x40000007;
        resetBits = (0x40000007 & ~attr) | 0x40000000;
        fn_1_24D74((M726MODELREC *)((M730MODELREC *)((M730CHAR *)c)), resetBits);
        fn_1_24D3C((M726MODELREC *)((void *)((M730CHAR *)c)), setBits);
    }
}
#pragma dont_inline off

#pragma dont_inline off
/* fn_1_268A0 0x268A0: hand */
#pragma dont_inline on
void fn_1_268A0(void *cv, u32 key, f32 a, f32 b, u32 flags)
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

    e0 = (s16)(s32)((M726MODELREC *)cv)->model;
    if (Hu3DMotionEndCheck(e0)) {
        t = -1;
    } else {
        mdl = (s16)(s32)((M726MODELREC *)cv)->model;
        t = (s16)(s32)Hu3DMotionIDGet(mdl);
    }
    cur = (s16)(s32)t;
    e2 = (s16)(s32)((M726MODELREC *)cv)->model;
    shift = Hu3DMotionShiftIDGet(e2);
    if (shift > 0) {
        sel = shift;
    } else {
        sel = cur;
    }
    target = sel;
    mot = fn_1_26B90((M726MODEL2 *)((M726MODELREC *)cv), key);
    if (mot != target) {
        fn_1_24D3C((M726MODELREC *)((M726MODELREC *)cv), 0x40000002);
        e3 = (s16)(s32)((M726MODELREC *)cv)->model;
        Hu3DMotionShiftSet(e3, (s16)mot, b, a, flags);
        e4 = (s16)(s32)((M726MODELREC *)cv)->model;
        Hu3DMotionShiftSpeedSet(e4, lbl_1_rodata_EB0);
    }
}
#pragma dont_inline off

#pragma dont_inline on
#pragma dofft_inline on
void fn_1_269B4(M726MODEL2 *c, u32 key)
{
    s16 mdl = (s16)(s32)c->m.id;
    s16 mdl2;

    Hu3DMotionOverlaySet(mdl, fn_1_26B90(c, key));
    mdl2 = (s16)(s32)c->m.id;
    Hu3DMotionOverlaySpeedSet(mdl2, lbl_1_rodata_EB0);
}

#pragma dont_inline off
/* fn_1_26A2C 0x26A2C: hand */
#pragma dont_inline on
void fn_1_26A2C(M726MODEL2 *cv, u32 key, u32 attr)
{
    s16 mdl = (s16)(s32)cv->m.id;
    s16 mdl2;

    Hu3DMotionShapeSet(mdl, fn_1_26B90((M726MODEL2 *)cv, key));
    mdl2 = (s16)(s32)cv->m.id;
    Hu3DMotionShapeSpeedSet(mdl2, lbl_1_rodata_EB0);
    fn_1_24D74((M726MODELREC *)(&cv->m), 0x400001C0);
    fn_1_24D3C((M726MODELREC *)(&cv->m), attr & 0x400001C0);
    if (((attr & ~0x40000000U) & 0x40000100U) != 0) {
        fn_1_25C60((M726MODELREC *)(&cv->m), fn_1_25E64((M726MODELREC *)(&cv->m)));
    }
}
#pragma dont_inline off

#pragma dont_inline on
void fn_1_26AFC(M726MODEL2 *c, u32 key, u16 attr)
{
    Hu3DMotionAttrSet(fn_1_26B90(c, key), attr);
}

#pragma dont_inline on
/* True while no shift motion is playing (shift id < 0 is the sign bit test). */
s32 fn_1_26B38(M726MODEL2 *volatile c) // MATCH HACK
{
    s16 mdl = (s16)(s32)c->m.id;

    return Hu3DMotionShiftIDGet(mdl) < 0;
}

#pragma dont_inline on
/* Predicate for the motion cache search: entry key equals the wanted key. */
u32 fn_1_26B7C(M726MOTENT *e, u32 key)
{
    return e->key == key;
}

#pragma dont_inline off
/* fn_1_26B90 0x26B90: hand */
#pragma cplusplus on
namespace std {
namespace __fn_1_26B90 {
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

extern "C" void fn_1_26D0C(RecordList<MotionRecord> *self, MotionRecord *position, u32 number, const MotionRecord &value);
extern "C" u8 fn_1_26B7C(const MotionRecord &record, u32 dataNum);
void *HuDataSelHeapReadNum(u32 dataNum, s32 num, s16 heap);
extern "C" s16 Hu3DJointMotion(s16 model, void *data);
struct MotionModel {
    s16 model;
    s16 modelId() { return s32(model); }
    RecordList<MotionRecord> motions;
};
template <> inline void RecordList<MotionRecord>::push_back(const MotionRecord &value) { fn_1_26D0C(this, end(), 1, value); }
inline void createModelMotion(MotionModel *owner, u32 dataNum)
{
    void *data = HuDataSelHeapReadNum(dataNum, 0x10000000, 2);
    s16 motionId = Hu3DJointMotion(owner->modelId(), data);
    owner->motions.push_back(make_pair(dataNum, s16(motionId)));
}
extern "C" s16 fn_1_26B90(MotionModel *owner, u32 dataNum)
{
    MotionRecord *record = owner->motions.begin();
    MotionRecord *last = owner->motions.end();
    record = find_if(record, last, bind_second(record_test(fn_1_26B7C), dataNum));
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

#pragma dont_inline on
/* fn_1_26D0C 0x26D0C: from near 1.00 m784DLL:fn_1_14FF8 */
/* vector<M726MOTENT>::insert(pos, n, value) from the MSL headers. */
/* MATCH HACK: volatile temp chain ported from m708 fn_1_10338 (every inlined MSL accessor keeps its stack slot). */
#define M726_MOTENT_CONSTRUCT(P, S, ta, tb, tc, td, R) \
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

void fn_1_26D0C(M726VEC *v, M726MOTENT *volatile pos, u32 n, M726MOTENT *val)
{
    M726MOTENT *val2;
    M726MOTENT *end;
    M726MOTENT *p;
    M726MOTENT *p1;
    M726MOTENT *q1;
    M726MOTENT *q2;
    M726MOTENT *pf;
    M726MOTENT *r19;
    M726MOTENT *r18;
    M726MOTENT *r17;
    M726MOTENT *q;
    M726VEC tmp;
    u32 cap;
    volatile u32 maxn;
    volatile s32 after;
    M726MOTENT *volatile pe;
    volatile u32 newCount;
    M726MOTENT *volatile oldEnd;
    volatile u32 kk;
    M726VEC *volatile vp;
    M726VEC *volatile tp;
    void *volatile nb2;
    void *volatile nb1;
    M726MOTENT *volatile bs;
    M726MOTENT *volatile bd;


    M726MOTENT *volatile rl1;
    M726MOTENT *volatile rl2;
    M726MOTENT *volatile rl3;
    void *volatile dl;
    M726MOTENT *volatile t_c0;
    M726MOTENT *volatile t_bc;
    void *volatile sw_b8;
    volatile s32 sw_b4;
    volatile s32 sw_b0;
    M726VEC *volatile t_ac;
    volatile u32 t_a8;
    volatile u32 t_a4;
    volatile u32 t_a0;
    M726VEC *volatile t_9c;
    volatile s32 t_98;
    void **volatile t_94;
    M726MOTENT *volatile t_90;
    M726MOTENT *volatile t_8c;
    M726MOTENT *volatile t_88;
    M726MOTENT *volatile t_84;
    M726MOTENT *volatile t_80;
    M726MOTENT *volatile t_7c;
    M726MOTENT *volatile t_78;
    M726MOTENT *volatile t_74;
    M726MOTENT *volatile t_70;
    M726MOTENT *volatile t_6c;
    M726MOTENT *volatile t_68;
    M726MOTENT *volatile t_64;
    M726MOTENT *volatile t_60;
    M726VEC *volatile t_5c;
    M726VEC *volatile t_58;
    M726VEC *volatile t_54;
    volatile u32 t_50;
    s32 *volatile t_4c;
    void **volatile t_48;
    M726MOTENT *volatile t_44;
    void **volatile t_40;
    M726MOTENT *volatile t_3c;
    M726MOTENT *volatile t_38;
    M726MOTENT *volatile t_34;
    M726MOTENT *volatile t_30;
    M726MOTENT *volatile t_2c;
    M726MOTENT *volatile t_28;
    M726MOTENT *volatile t_24;
    M726MOTENT *volatile t_20;
    M726MOTENT *volatile t_1c;
    M726MOTENT *volatile t_18;
    M726MOTENT *volatile t_14;
    M726MOTENT *volatile t_10;
    M726MOTENT *volatile t_0c;

    if (n == 0) {
        return;
    }
    t_ac = v;
    t_a8 = 0x1FFFFFFF;
    t_a4 = t_a8;
    t_a0 = t_a4;
    maxn = t_a0;
    if (n > maxn || v->count > maxn - n) {
        fprintf(&__files[2], lbl_1_data_B00);
        fn_800F6464();
    }
    t_9c = v;
    t_98 = t_9c->unk0;
    if (v->count + n <= (u32)t_98) {
        t_94 = &v->data;
        t_90 = (M726MOTENT *)*t_94 + v->count;
        end = t_90;
        after = end - pos;
        val2 = val;
        if (n > (u32)after) {
            p1 = end;
            while (n > (u32)after) {
                M726_MOTENT_CONSTRUCT(p1, val, t_8c, t_88, t_84, t_80, r19);
                p1++;
                n--;
                v->count++;
            }
            q1 = pos;
            while (q1 < end) {
                M726_MOTENT_CONSTRUCT(p1, q1, t_7c, t_78, t_74, t_70, r18);
                q1++;
                p1++;
                v->count++;
            }
        } else {
            q2 = end - n;
            pe = end;
            while (q2 < end) {
                M726_MOTENT_CONSTRUCT(pe, q2, t_6c, t_68, t_64, t_60, r17);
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
            fprintf(&__files[2], lbl_1_data_B1D);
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
        t_3c = (M726MOTENT *)*t_40 + v->count;
        oldEnd = t_3c;
        while (q < pos) {
            M726_MOTENT_CONSTRUCT(p, q, t_38, t_34, t_30, t_2c, rl1);
            q++;
            p++;
            tmp.count++;
        }
        while (n != 0) {
            M726_MOTENT_CONSTRUCT(p, val, t_28, t_24, t_20, t_1c, rl2);
            p++;
            n--;
            tmp.count++;
        }
        while (q < oldEnd) {
            M726_MOTENT_CONSTRUCT(p, q, t_18, t_14, t_10, t_0c, rl3);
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
        fn_1_273D0(&tmp);
        if (tmp.data != 0) {
            dl = tmp.data;
            OpDelete(dl);
        }
    }
}

#pragma dont_inline on
/* fn_1_27344 0x27344: from near 1.00 m784DLL:fn_1_19DF0 */
/* vector<M726QENT> dtor shape: clear, free the buffer, free the object. */
M726VEC *fn_1_27344(M726VEC *v, s16 del)
{
    if (v != 0) {
        void **p2;
        void **p3;
        void *d;

        fn_1_273D0(v);
        p2 = (void **)&v->data;
        if (*p2 != 0) {
            p3 = (void **)&v->data;
            d = *p3;
            OpDelete(d);
        }
        if (del > 0) {
            OpDelete(v);
        }
    }
    return v;
}

#pragma dont_inline off
#pragma cplusplus on
namespace std {
namespace __fn_1_273D0 {
extern "C" void fn_1_273D0(__vector<__words<2> > *self)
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

#pragma dont_inline on
/* init_genrand. */
void fn_1_2742C(M726MT *r, u32 seed)
{
    r->mt[0] = seed;
    for (r->mti = 1; r->mti < 624; r->mti++) {
        r->mt[r->mti] = r->mti + 1812433253U * (r->mt[r->mti - 1] ^ (r->mt[r->mti - 1] >> 30));
    }
}

#pragma dont_inline on
/* init_by_array. */
void fn_1_274A0(M726MT *r, u32 *key, u32 len)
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
u32 fn_1_27664(M726MT *r)
{
    u32 y;
    u32 kk;

    if (r->mti >= 624) {
        for (kk = 0; kk < 227; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_EF0[y & 1] ^ ((y >> 1) ^ r->mt[kk + 397]);
        }
        for (; kk < 623; kk++) {
            y = (r->mt[kk] & 0x80000000) | (r->mt[kk + 1] & 0x7FFFFFFF);
            r->mt[kk] = lbl_1_rodata_EF0[y & 1] ^ ((y >> 1) ^ r->mt[kk - 227]);
        }
        y = (r->mt[623] & 0x80000000) | (r->mt[0] & 0x7FFFFFFF);
        r->mt[623] = ((y >> 1) ^ r->mt[396]) ^ lbl_1_rodata_EF0[y & 1];
        r->mti = 0;
    }
    y = r->mt[r->mti++];
    y ^= y >> 11;
    y ^= (y << 7) & 0x9D2C5680;
    y ^= (y << 15) & 0xEFC60000;
    y ^= y >> 18;
    return y;
}

#pragma dont_inline off
/* genrand_int31: the tempered word >> 1. */
u32 fn_1_277F0(M726MT *r)
{
    return fn_1_27664(r) >> 1;
}

#pragma dont_inline off
/* fn_1_27988 0x27988: from near 1.00 m784DLL:fn_1_20DEC */
f32 fn_1_27988(M726MT *r)
{
    return fn_1_27664(r) * 2.3283064e-10f;
}

#pragma dont_inline off
/* fn_1_27B4C 0x27B4C: from near 1.00 m784DLL:fn_1_20DEC */
f32 fn_1_27B4C(M726MT *r)
{
    return fn_1_27664(r) * 2.3283064e-10f;
}

#pragma dont_inline off
f32 fn_1_27D10(M726MT *r)
{
    return (0.5f + fn_1_27664(r)) * 2.3283064e-10f;
}

#pragma dont_inline reset
#pragma inline_depth(0) 
#pragma inline_depth(smart) 
f64 fn_1_27EE4(M726MT *r)
{
    u32 a = fn_1_27664(r) >> 5;
    u32 b = fn_1_27664(r) >> 6;

    return (67108864.0 * a + b) * 1.1102230246251565e-16;
}

#pragma dont_inline off
f32 fn_1_2825C(M726MT *r)
{
    u32 v = fn_1_27664(r) >> 9;

    return v * 1.1920929e-7f;
}

#pragma dont_inline on
/* RandSeed 0x2842C: from m701DLL */
void RandSeed(u32 seed)
{
    fn_1_2742C(&lbl_1_bss_88, seed);
}

#pragma dont_inline on
s32 fn_1_2845C(void)
{
    return fn_1_277F0(&lbl_1_bss_88);
}

#pragma dont_inline on
/* RandMod 0x28484: from m701DLL + */
s32 RandMod(s32 n)
{
    s32 r;

    if (n == 0) {
        r = 0;
    } else {
        r = (s32)fn_1_277F0(&lbl_1_bss_88) % n;
    }
    return r;
}

#pragma dont_inline on
f32 fn_1_284E0(void)
{
    return fn_1_2825C(&lbl_1_bss_88);
}

#pragma dont_inline reset
f32 fn_1_28508(f32 scale)
{
    return scale * fn_1_27EE4(&lbl_1_bss_88);
}

#pragma dont_inline on
f32 fn_1_28540(f32 a, f32 b)
{
    return a + (b - a) * fn_1_27988(&lbl_1_bss_88);
}

#pragma dont_inline on
void fn_1_28590(void)
{
    fn_1_2742C(&lbl_1_bss_88, 5489);
}
