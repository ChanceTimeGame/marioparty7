#ifndef M732DLL_H
#define M732DLL_H
#include "dolphin.h"
#include "game/audio.h"
#include "game/charman.h"
#include "game/flag.h"
#include "game/gamework.h"
#include "game/hu3d.h"
#include "game/pad.h"
#include "game/data.h"
#include "game/sprite.h"
#include "game/mgactor.h"
#include "game/mgdata.h"
#include "game/mgtimer.h"
#include "game/object.h"
#include "game/wipe.h"
#include "game/window.h"
#include "math.h"

/* Camera look-at setup: position, up vector and target. */
typedef struct Look_s {
    /* 0x00 */ Vec pos;
    /* 0x0C */ Vec up;
    /* 0x18 */ Vec target;
} LOOK;

/* ---- Camera solver types (same as m784/m782) ---- */
/* std::vector<T>: capacity, size, buffer. */
typedef struct CamVec_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} CAMVEC;

typedef struct CamEnt_s {
    /* 0x00 */ Vec a; /* current position */
    /* 0x0C */ Vec b; /* up */
    /* 0x18 */ Vec c; /* current target */
    /* 0x24 */ Vec d; /* goal position */
    /* 0x30 */ Vec e; /* goal target */
} CAMENT;

/* Camera solver object (0x78): result, view matrix, sphere centers and radii. Built by fn_1_14B98. */
typedef struct CamSolve_s {
    /* 0x00 */ f32 result;
    /* 0x04 */ Mtx mtx;
    /* 0x34 */ CAMVEC a; /* Vec[] sphere centers */
    /* 0x40 */ CAMVEC b; /* f32[] sphere radii */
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
} CAMSOLVE;

/* A sphere the camera solver has to keep in view. */
typedef struct CamSphere_s {
    /* 0x0 */ Vec pos;
    /* 0xC */ f32 radius;
} CAMSPHERE;

/* Screen layout the solver fits into: size, margins, fov (radians) and two bias values. */
typedef struct CamVport_s {
    /* 0x00 */ f32 w;
    /* 0x04 */ f32 h;
    /* 0x08 */ f32 mLeft;
    /* 0x0C */ f32 mRight;
    /* 0x10 */ f32 mTop;
    /* 0x14 */ f32 mBottom;
    /* 0x18 */ f32 fov;
    /* 0x1C */ f32 biasX;
    /* 0x20 */ f32 biasY;
} CAMVPORT;

/* Camera motion object: a model record (s16 handle at +0) with a camera motion id. */
typedef struct CamMotion_s {
    /* 0x00 */ s16 model;
    /* 0x02 */ u8 pad2[2];
    /* 0x04 */ u8 base[8];
    /* 0x0C */ void *vtbl;
    /* 0x10 */ u8 pad10[4];
    /* 0x14 */ void *vtbl2;
    /* 0x18 */ s16 motion;
} CAMMOTION;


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

/* Base shell (size 0x30); the derived game object is 0x370 bytes. */
typedef struct GameShell_s {
    /* 0x00 */ GAMESHELLVTBL *vtbl;
    /* 0x04 */ s32 winner[8]; /* player slots, -1 = empty; the group is packed in the high half while sorting */
    /* 0x24 */ s32 retHis;
    /* 0x28 */ s32 mesId;
    /* 0x2C */ s32 mode;
} GAMESHELL;

/* Derived game object (0x370): shell, thread subobject, MgTimer wrapper, 0x44 byte holder. */
typedef struct GameObj_s {
    /* 0x000 */ GAMESHELL base;
    /* 0x030 */ void *threadVtbl;
    /* 0x034 */ u8 thread[0x334];
    /* 0x368 */ MGTIMER **timer;
    /* 0x36C */ u8 *holder;
} GAMEOBJ;

#define VCALL(obj, fn) ((obj)->vtbl->fn((obj)))

/* Free-list heap behind OpNew/OpDelete (new.cpp). Blocks have a 0x20 byte header; size < 0 = in use. */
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

extern void __msl_assertion_failed(const char *cond, const char *file, s32 line);

/* Wrapping float range: min/max ordered, len = max - min, val wrapped into [min, max). */
typedef struct FRange_s {
    /* 0x0 */ f32 min;
    /* 0x4 */ f32 max;
    /* 0x8 */ f32 len;
    /* 0xC */ f32 val;
} FRANGE;

/* Angle tracker (size 0x24): id, angle range in [-pi, pi], two floats, two pointers. */
typedef struct AngleObj_s {
    /* 0x00 */ u16 id;
    /* 0x04 */ FRANGE range;
    /* 0x14 */ f32 f14;
    /* 0x18 */ f32 f18;
    /* 0x1C */ u32 btnDown;
    /* 0x20 */ u32 btn;
} ANGLEOBJ;

/* ---- Event hub containers (same as m784: map<s32, set<functor *>>) ---- */
typedef struct Functor_s FUNCTOR;

/* Listener set node (std::set<FUNCTOR *>, 0x10 bytes). */
typedef struct FnNode_s {
    /* 0x0 */ struct FnNode_s *left;
    /* 0x4 */ struct FnNode_s *right;
    /* 0x8 */ u32 parent; /* bit 0 = red */
    /* 0xC */ FUNCTOR *key;
} FNNODE;

/* std::set layout: size, root (also the end() header), begin. The empty comparator byte overlaps begin. */
typedef struct FnSet_s {
    /* 0x0 */ u32 size;
    /* 0x4 */ FNNODE *root;
    /* 0x8 */ FNNODE *begin;
} FNSET;

/* map<s32, set>::value_type. */
typedef struct EvPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ FNSET set;
} EVPAIR;

/* Event map node (0x1C bytes). */
typedef struct EvNode_s {
    /* 0x0 */ struct EvNode_s *left;
    /* 0x4 */ struct EvNode_s *right;
    /* 0x8 */ u32 parent;
    /* 0xC */ EVPAIR pair;
} EVNODE;

/* std::map<s32, set> layout: size, root (also end()), comparator byte, begin. */
typedef struct EvMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ EVNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ EVNODE *begin;
} EVMAP;

/* Result of set::insert / map::insert: iterator and "inserted" flag. */
typedef struct FnIns_s {
    FNNODE *it;
    u8 ok;
} FNINS;

typedef struct EvIns_s {
    EVNODE *it;
    u8 ok;
} EVINS;

/* An event: key plus two payload words. */
typedef struct EvMsg_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *c;
} EVMSG;

/* A queued event: due time follows the message. */
typedef struct QEnt_s {
    /* 0x0 */ EVMSG msg;
    /* 0xC */ f32 time;
} QENT;

/* Delayed event queue: vector<QENT> plus the comparator byte (std::priority_queue, min-heap on time). */
typedef struct Pq_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ QENT *data;
    /* 0xC */ u8 cmp;
} PQ;

/* for_each functor: calls fn(element, arg). */
typedef struct Caller_s {
    /* 0x0 */ s32 (*fn)(void *f, void *arg);
    /* 0x4 */ void *arg;
} CALLER;

/* The event hub (0x28 bytes, singleton lbl_1_bss_90). */
typedef struct EvHub_s {
    /* 0x00 */ EVMAP map;
    /* 0x10 */ PQ queue;
    /* 0x20 */ s32 frame;
    /* 0x24 */ f32 time;
} EVHUB;

/* ---- Listener / callback containers (map<s32, value> of 0x14 byte nodes) ---- */
typedef struct SprNode_s SPRNODE;
typedef struct SprPair_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ void *val;
} SPRPAIR;

struct SprNode_s {
    /* 0x00 */ SPRNODE *left;
    /* 0x04 */ SPRNODE *right;
    /* 0x08 */ u32 parent; /* bit 0 = red */
    /* 0x0C */ SPRPAIR pair;
};

/* std::map layout: size, root (also end()), comparator byte, begin. */
typedef struct SprMap_s {
    /* 0x0 */ s32 size;
    /* 0x4 */ SPRNODE *root;
    /* 0x8 */ u8 cmp;
    /* 0xC */ SPRNODE *begin;
} SPRMAP;

/* Object registry singleton (bss_1C): type -> list head, type -> pre hook, type -> post hook. */
typedef struct Registry_s {
    /* 0x00 */ SPRMAP types;
    /* 0x10 */ SPRMAP pre;
    /* 0x20 */ SPRMAP post;
} REGISTRY;

typedef struct SprIns_s {
    SPRNODE *it;
    u8 ok;
} SPRINS;

/* Singly linked view of a list node (merge sort works on the next chain). */
typedef struct Lsn_s {
    struct Lsn_s *next;
} LSN;

typedef u8 (*LSNCMP)(LSN *, LSN *);

/* Listener: registers itself in the event hub for `key` and owns a map of callbacks. */
typedef struct Listener_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ SPRMAP *map;
} LISTENER;

/* Member function pointer (adjustor, vtable index or -1, function). */
typedef struct Ptmf_s {
    /* 0x0 */ s32 adj;
    /* 0x4 */ s32 vidx;
    /* 0x8 */ void *fn;
} PTMF;

/* Delegate bound to an object (0x10 bytes). */
typedef struct Bound_s {
    /* 0x0 */ PTMF f;
    /* 0xC */ void *obj;
} BOUND;

/* Heap copy of a BOUND with a vtable (0x14 bytes). */
typedef struct BoundObj_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ BOUND b;
} BOUNDOBJ;

/* Vector with a data pointer at +8 (freed by the vector dtors). */
typedef struct IntVec_s {
    /* 0x0 */ s32 a;
    /* 0x4 */ s32 b;
    /* 0x8 */ s32 *data;
} INTVEC;

/* ---- Player controllers (created by fn_1_0: human pad or COM) ---- */
typedef struct CtrlOwner_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Vec pos;
    /* 0x1C */ u8 pad1C[0x1C];
    /* 0x38 */ s32 playerNo;
    /* 0x3C */ u8 pad3C[8];
    /* 0x44 */ u8 f44;
    /* 0x45 */ u8 pad45[3];
    /* 0x48 */ s32 f48;
    /* 0x4C */ u8 pad4C[0x18];
    /* 0x64 */ MGPLAYER *player;
} CTRLOWNER;

typedef struct CtrlBase_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[0x18];
    /* 0x1C */ CTRLOWNER *owner;
    /* 0x20 */ ANGLEOBJ ang;
} CTRLBASE;

/* Human controller (0x48 bytes). */
typedef struct PadCtrl_s {
    /* 0x00 */ CTRLBASE base;
    /* 0x44 */ s32 padNo;
} PADCTRL;

/* COM controller (0x80 bytes). */
typedef struct ComCtrl_s {
    /* 0x00 */ CTRLBASE base;
    /* 0x44 */ s32 dif;
    /* 0x48 */ Vec dir;
    /* 0x54 */ Vec vel;
    /* 0x60 */ u8 f60;
    /* 0x64 */ f32 f64;
    /* 0x68 */ s32 n68;
    /* 0x6C */ LISTENER lis;
    /* 0x74 */ PTMF cb;
} COMCTRL;

/* Object with a vtable of function pointers (dtor at slot 2). */
typedef struct VObj_s {
    struct VObjVtbl_s *vtbl;
} VOBJ;

typedef struct VObjVtbl_s {
    void *rtti[2];
    struct VObj_s *(*dtor)(VOBJ *, s16);
} VOBJVTBL;

/* Intrusive list node (size 0xC): prev, next, vtable. Objects start with it. */
typedef struct LNode_s {
    /* 0x0 */ struct LNode_s *prev;
    /* 0x4 */ struct LNode_s *next;
    /* 0x8 */ void *vtbl;
} LNODE;

/* Vector of s16 (size at +4, data at +8). */
typedef struct S16Vec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ s16 *data;
} S16VEC;

/* Input / control source with a vtable; update is called after a reset. */
typedef struct CtrlIn_s CTRLIN;
typedef struct CtrlInVtbl_s {
    /* 0x00 */ void *rtti[2];
    /* 0x08 */ CTRLIN *(*dtor)(CTRLIN *, s16);
    /* 0x0C */ void (*update)(CTRLIN *, f32 *);
} CTRLINVTBL;

struct CtrlIn_s {
    /* 0x00 */ CTRLINVTBL *vtbl;
    /* 0x04 */ f32 f4;
    /* 0x08 */ f32 f8;
    /* 0x0C */ f32 fC;
    /* 0x10 */ s32 n10;
};

/* Player brain base (vtbl data_AC for the COM one): list node, position, state, player, a controller,
 * a listener, a state delegate and a vector. */
typedef struct PlayerObj_s {
    /* 0x00 */ LNODE node;
    /* 0x0C */ u8 pad0C[4];
    /* 0x10 */ Vec cur;
    /* 0x1C */ Vec prev;
    /* 0x28 */ u8 pad28[4];
    /* 0x2C */ f32 rotY;
    /* 0x30 */ u8 pad30[4];
    /* 0x34 */ u8 f34;
    /* 0x35 */ u8 f35;
    /* 0x36 */ u8 pad36[2];
    /* 0x38 */ s32 playerNo;
    /* 0x3C */ s32 state;
    /* 0x40 */ s16 shadow;
    /* 0x42 */ s16 model;
    /* 0x44 */ u8 pad44[8];
    /* 0x4C */ u32 motCur;
    /* 0x50 */ s32 cnt50;
    /* 0x54 */ f32 fallVel;
    /* 0x58 */ u8 vibrated;
    /* 0x59 */ u8 pad59[3];
    /* 0x5C */ s32 cnt;
    /* 0x60 */ u8 mode;
    /* 0x61 */ u8 pad61[3];
    /* 0x64 */ MGPLAYER *player;
    /* 0x68 */ CTRLIN *sub;
    /* 0x6C */ LISTENER lis;
    /* 0x74 */ PTMF cb;
    /* 0x80 */ S16VEC motions;
} PLAYEROBJ;

/* Small state object: vtable, a listener at 0x2C and the state delegate at 0x34 (vtbl data_1B0 and kin). */
typedef struct FsmObj_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[0x18];
    /* 0x1C */ s32 val;
    /* 0x20 */ s32 kind; /* index into the rodata_148 / rodata_158 delay tables */
    /* 0x24 */ s32 timer; /* frames until the next event */
    /* 0x28 */ s32 phase; /* last event value: 0, 1 */
    /* 0x2C */ LISTENER lis;
    /* 0x34 */ PTMF cb;
} FSMOBJ;

extern s32 lbl_1_rodata_2F0[2]; /* stage sounds 0x5F7 (up), 0x5F8 (down) */
extern Vec lbl_1_rodata_314; /* zero vector */
extern Vec lbl_1_rodata_320; /* zero vector */
extern f32 lbl_1_rodata_344[]; /* hover offset per char */
extern Vec lbl_1_rodata_3B0;
extern Vec lbl_1_rodata_3BC;
extern Vec lbl_1_rodata_3C8;
extern f32 lbl_1_rodata_2E4; /* 0.0f */
extern Vec lbl_1_rodata_88; /* box half extents (x unused, y = 40, z = 70) */
extern Vec lbl_1_rodata_94; /* box margins */
extern f32 lbl_1_rodata_A0;
extern f32 lbl_1_rodata_A4;
extern f32 lbl_1_rodata_A8;
extern char lbl_1_data_BC[];
extern char lbl_1_data_DA[];
extern void *memmove(void *dst, const void *src, u32 n);
extern void *memcpy(void *dst, const void *src, u32 n);

/* Vector of pointers (size at +4, data at +8). */
typedef struct PtrVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ u32 size;
    /* 0x8 */ void **data;
} PTRVEC;

/* A model id owner (killed when replaced). */
typedef struct ModelRec_s {
    /* 0x0 */ s16 model;
} MODELREC;

/* Base of every engine object: list node (prev, next, vtbl at +8) and the type key it is registered under. */
typedef struct ObjBase_s {
    /* 0x0 */ LNODE node;
    /* 0xC */ s32 type;
} OBJBASE;

/* Stage object (singleton bss_28, type 1): two model records, a light direction and two listeners
 * that receive delegates from tables 510..534 (keys 0..2 on the first, 0 on the second). */
typedef struct StageObj_s {
    /* 0x00 */ OBJBASE obj;
    /* 0x10 */ Vec pos;
    /* 0x1C */ Vec dir;
    /* 0x28 */ f32 f28;
    /* 0x2C */ s32 n2C;
    /* 0x30 */ s32 n30;
    /* 0x34 */ MODELREC *floor;
    /* 0x38 */ MODELREC *wall;
    /* 0x3C */ LISTENER lisA;
    /* 0x44 */ LISTENER lisB;
    /* 0x4C */ PTMF cb;
} STAGEOBJ;

/* One entry of the char motion cache: motion key and the created motion id. */
typedef struct MotEnt_s {
    /* 0x0 */ s32 key;
    /* 0x4 */ s16 mot;
} MOTENT;

/* std::vector<MotEnt> layout: capacity, size, buffer. */
typedef struct MotVec_s {
    /* 0x0 */ s32 cap;
    /* 0x4 */ s32 count;
    /* 0x8 */ void *data;
} MOTVEC;

/* Char model wrapper: model id, char id, cache of created motions. */
typedef struct CharMod_s {
    /* 0x00 */ MODELREC rec;
    /* 0x04 */ s32 id;
    /* 0x08 */ MOTVEC motions;
} CHARMOD;

/* Owner list of MODELRECs: vtable (data_240), a vector of pointers at +4, registered as a listener key. */
typedef struct ModelMgr_s {
    /* 0x0 */ void *vtbl;
    /* 0x4 */ PTRVEC vec;
} MODELMGR;

/* Roaming actor kept in the manager's list (positions, a flag byte and a state delegate). */
typedef struct Actor_s {
    /* 0x00 */ u8 pad0[0x10];
    /* 0x10 */ Vec pos;
    /* 0x1C */ u8 pad1C[0xC];
    /* 0x28 */ Vec target;
    /* 0x34 */ f32 f34;
    /* 0x38 */ u8 pad38[8];
    /* 0x40 */ u8 flag;
    /* 0x41 */ u8 pad41[0x33];
    /* 0x74 */ PTMF cb;
} ACTOR;

/* Actor manager (singleton bss_14, 0xAC bytes): 20 actor slots, a table of slot ids and
 * the list of ACTOR pointers. */
typedef struct ActorMgr_s {
    /* 0x00 */ LNODE node;
    /* 0x0C */ s32 type;
    /* 0x10 */ s32 timer; /* 6..29 */
    /* 0x14 */ u8 f14;
    /* 0x18 */ f32 f18;
    /* 0x1C */ f32 f1C;
    /* 0x20 */ struct SlotObj_s *slots[20];
    /* 0x70 */ s32 slotId[10];
    /* 0x98 */ PTRVEC list;
    /* 0xA4 */ LISTENER lis;
} ACTORMGR;

/* One entry per camera bit: the range a sound pans over. */
typedef struct SndView_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 aspect;
} SNDVIEW;

/* Message passed to the per-state handlers: arg points at the payload (first word = player slot). */
typedef struct StateMsg_s {
    /* 0x0 */ s32 unk0;
    /* 0x4 */ s32 type;
    /* 0x8 */ s32 *arg;
} STATEMSG;

/* Delegate-like object (vtbl data_20C) holding a value at +0x1C. */
typedef struct Functor1C_s {
    /* 0x00 */ void *vtbl;
    /* 0x04 */ u8 pad4[0x18];
    /* 0x1C */ s32 val;
} FUNCTOR1C;

/* Object with a vtable whose first member is a controller (deleted through its vtable). */
typedef struct CtrlHolder_s {
    /* 0x0 */ CTRLIN *ctrl;
} CTRLHOLDER;

/* Input source: first word is the player slot. */
typedef struct InSlot_s {
    /* 0x0 */ s32 slot;
} INSLOT;

/* Pad sample written by the human controller update. */
typedef struct PadIn_s {
    /* 0x00 */ f32 x;
    /* 0x04 */ f32 y;
    /* 0x08 */ f32 len;
    /* 0x0C */ u32 btnDown;
    /* 0x10 */ u32 btn;
} PADIN;

typedef struct FileStub_s {
    u8 pad[0x50];
} FILESTUB;

extern FILESTUB __files[];
extern int fprintf(FILESTUB *file, const char *fmt, ...);
extern int printf(const char *fmt, ...);
extern void fn_800F6464(void); /* abort */

extern GAMESHELLVTBL ShellBaseVtbl;
extern GAMESHELL *ShellInst;
extern u8 ShellExitNormal;
extern u8 ShellNoFade;
extern s32 ShellTimeA;
extern s32 ShellTimeB;
extern s32 ShellTimeC;

extern void *OpNew(u32 size);
extern void OpDelete(void *ptr);
extern void ThreadBaseNop(void);
extern void ThreadYield(void *thread, s32 arg);
extern s32 SecToFrames(s32 sec);
extern f64 SecToFramesF(f64 sec);
/* Mersenne twister state: 624 words and the index. */
typedef struct Mt_s {
    /* 0x000 */ u32 mt[624];
    /* 0x9C0 */ u32 mti;
} MT;
extern MT Rng;
extern Vec lbl_1_rodata_574;
extern f32 lbl_1_rodata_570;
extern char lbl_1_data_1710[];
extern char lbl_1_data_1734[];
extern char lbl_1_data_1771[];
extern f32 lbl_1_rodata_C0;
extern s32 lbl_1_rodata_148[4]; /* max delay per kind */
extern s32 lbl_1_rodata_158[4]; /* min delay per kind */
extern f32 lbl_1_rodata_168;
extern f32 lbl_1_rodata_758;
extern f32 lbl_1_rodata_1A8;
extern f32 lbl_1_rodata_1AC;
extern f32 lbl_1_rodata_1B0;
extern char lbl_1_data_1488[];
extern f32 lbl_1_rodata_580;
extern u32 lbl_1_rodata_930[2];
extern GXColor lbl_1_rodata_208; /* opaque white */

/* Wraps t into the FRANGE r. */
#define WRAP_INTO(out, r, t)     do {         if ((t) < (r)->min) {             (out) = (r)->max - (f32)fmod((r)->min - (t), (r)->len);         } else if ((t) >= (r)->max) {             (out) = (r)->min + (f32)fmod((t) - (r)->max, (r)->len);         } else {             (out) = (t);         }     } while (0)
extern f32 lbl_1_rodata_938;

/* ---- .data / .bss objects (offsets are section-relative) ---- */
extern u8 lbl_1_data_0[0xC];
extern u8 lbl_1_data_C[0xC];
extern u8 lbl_1_data_18[0xC];
extern u8 lbl_1_data_24[0xC];
extern u8 lbl_1_data_30[0xC];
extern u8 lbl_1_data_3C[0xC];
extern u8 lbl_1_data_48[0xC];
extern u8 lbl_1_data_54[0xC];
extern u8 lbl_1_data_60[0xC];
extern u8 lbl_1_data_6C[0xC];
extern f32 lbl_1_data_78; /* .data 0x78: turn rate */
extern u8 lbl_1_data_7C[0xC];
extern u8 lbl_1_data_88[0xC];
extern u8 lbl_1_data_94[0xC];
extern u8 lbl_1_data_A0[0xC];
extern u8 lbl_1_data_AC[0x10];
extern u8 lbl_1_data_F7[0x1D];
extern u8 lbl_1_data_114[0x10];
extern u8 lbl_1_data_124[0x14];
extern u8 lbl_1_data_138[0xC];
extern u8 lbl_1_data_144[0xC];
extern u8 lbl_1_data_150[0xC];
extern u8 lbl_1_data_15C[0xC];
extern u8 lbl_1_data_168[0xC];
extern u8 lbl_1_data_174[0xC];
extern u8 lbl_1_data_180[0xC];
extern u8 lbl_1_data_18C[0xC];
extern u8 lbl_1_data_198[0xC];
extern u8 lbl_1_data_1A4[0xC];
extern u8 lbl_1_data_1B0[0x10];
extern u8 lbl_1_data_1C0[0x14];
extern u8 lbl_1_data_1D4[0x14];
extern u8 lbl_1_data_1E8[0x10];
extern u8 lbl_1_data_1F8[0x14];
extern u8 lbl_1_data_20C[0x10];
extern u8 lbl_1_data_21C[0x10];
extern u8 lbl_1_data_22C[0x14];
extern u8 lbl_1_data_240[0x10];
extern char lbl_1_data_15C5[]; /* "Memory allocation failure" (tree) */
extern char lbl_1_data_250[]; /* "vector::insert length error" */
extern u8 lbl_1_data_26D[0x1B];
extern u8 lbl_1_data_288[0x30];
extern u8 lbl_1_data_2B8[0x10];
extern u8 lbl_1_data_2C8[0x58];
extern s32 lbl_1_data_320;
extern u8 lbl_1_data_324[0xC];
extern u8 lbl_1_data_330[0xC];
extern u8 lbl_1_data_33C[0xC];
extern u8 lbl_1_data_348[0xC];
extern u8 lbl_1_data_354[0xC];
extern u8 lbl_1_data_360[0xC];
extern u8 lbl_1_data_36C[0xC];
extern u8 lbl_1_data_378[0xC];
extern u8 lbl_1_data_384[0x10];
extern u8 lbl_1_data_394[0x24];
extern u8 lbl_1_data_3B8[0x58];
extern u8 lbl_1_data_410[0x10];
extern u8 lbl_1_data_420[0xC];
extern u8 lbl_1_data_42C[0xC];
extern u8 lbl_1_data_438[0xC];
extern u8 lbl_1_data_444[0x30];
extern u8 lbl_1_data_474[0x14];
extern u8 lbl_1_data_488[0xC];
extern u8 lbl_1_data_494[0xC];
extern u8 lbl_1_data_4A0[0xC];
extern u8 lbl_1_data_4AC[0xC];
extern u8 lbl_1_data_4B8[0x48];
extern u8 lbl_1_data_500[0x10];
extern u8 lbl_1_data_510[0xC];
extern u8 lbl_1_data_51C[0xC];
extern u8 lbl_1_data_528[0xC];
extern u8 lbl_1_data_534[0xC];
extern u8 lbl_1_data_540[0xC];
extern u8 lbl_1_data_54C[0xC];
extern u8 lbl_1_data_558[0xC];
extern u8 lbl_1_data_564[0xC];
extern u8 lbl_1_data_570[0xC];
extern u8 lbl_1_data_57C[0xC];
extern u8 lbl_1_data_588[0xC];
extern u8 lbl_1_data_594[0x10];
extern u8 lbl_1_data_5A4[0x14];
extern u8 lbl_1_data_5B8[0xC];
extern u8 lbl_1_data_5C4[0xC];
extern u8 lbl_1_data_5D0[0xC];
extern u8 lbl_1_data_5DC[0xC];
extern u8 lbl_1_data_5E8[0xC];
extern u8 lbl_1_data_5F4[0xC];
extern u8 lbl_1_data_600[0xC];
extern u8 lbl_1_data_60C[0xC];
extern u8 lbl_1_data_618[0xC];
extern u8 lbl_1_data_624[0xC];
extern s32 lbl_1_data_630;
extern u8 lbl_1_data_634[0xC];
extern u8 lbl_1_data_640[0xC];
extern u8 lbl_1_data_64C[0xC];
extern u8 lbl_1_data_658[0xC];
extern u8 lbl_1_data_664[0xC];
extern u8 lbl_1_data_670[0x10];
extern u8 lbl_1_data_680[0x10];
extern u8 lbl_1_data_690[0xC];
extern u8 lbl_1_data_69C[0xC];
extern u8 lbl_1_data_6A8[0x20];
extern u8 lbl_1_data_6C8[0x20];
extern SNDVIEW lbl_1_data_6E8[16];
/* Sound volume curve: value range lo..hi over the distance range near..far. */
typedef struct SndRange_s {
    /* 0x0 */ s32 lo;
    /* 0x4 */ s32 hi;
    /* 0x8 */ f32 far;
    /* 0xC */ f32 near;
} SNDRANGE;
extern SNDRANGE lbl_1_data_7A8;
extern char lbl_1_data_7B8[0x1B];
extern char lbl_1_data_7D3[0x1D];
extern char lbl_1_data_804[0x14];
extern f32 lbl_1_rodata_618;
extern f32 lbl_1_rodata_61C;
extern f32 lbl_1_rodata_620;
extern f32 lbl_1_rodata_664;
extern f32 lbl_1_rodata_668;
extern f32 lbl_1_rodata_678;
extern f32 lbl_1_rodata_67C;
extern f32 lbl_1_rodata_680;
extern f32 lbl_1_rodata_684;
extern f32 lbl_1_rodata_688;
extern f32 lbl_1_rodata_68C;
extern f32 lbl_1_rodata_690;
extern f32 lbl_1_rodata_698;
extern f32 lbl_1_rodata_69C;
extern f32 lbl_1_rodata_6E0;
extern char lbl_1_data_818[0x15];
extern char lbl_1_data_82D[0x1A];
extern char lbl_1_data_847[0x1D];
extern char lbl_1_data_864[0x24];
extern u8 lbl_1_data_888[0x20];
extern u8 lbl_1_data_1114[0x310];
extern char lbl_1_data_1424[0x28]; /* .data 0x1424: "motion create" printf format */
extern char lbl_1_data_1469[0x1F]; /* .data 0x1469 "Memory allocation failure" */
extern char lbl_1_data_144C[0x1D]; /* .data 0x144C "vector::insert length error" */
extern u8 lbl_1_data_14C0[0x10];
extern char lbl_1_data_14D4[];
extern char lbl_1_data_14E9[];
extern u8 lbl_1_data_14D0;
extern u8 lbl_1_data_14D1;
extern u8 lbl_1_data_14D2;
extern u8 lbl_1_data_14D3;
extern u8 lbl_1_data_151E[0x22];
extern u8 lbl_1_data_1540[0x10];
extern char lbl_1_data_156B[0x1D];
extern u8 lbl_1_data_1588[0x10];
extern u8 lbl_1_data_1598[0xC];
extern u8 lbl_1_data_15A4;
extern u8 lbl_1_data_15A5;
extern u8 lbl_1_data_15A6;
extern u8 lbl_1_data_15A7[0x1E];
extern u8 lbl_1_data_15DF[0x21];
extern u8 lbl_1_data_1600[0x10];
extern u8 lbl_1_data_1678[0x1D];
extern u8 lbl_1_data_1695[0x1B];
extern u8 lbl_1_data_16B0;
extern s16 lbl_1_data_16B2;
extern char lbl_1_data_16B4[];
extern u32 lbl_1_rodata_968[4];
extern u8 lbl_1_data_16C9[0x37];
extern u8 lbl_1_data_1700[0x10];
extern s32 lbl_1_bss_0;
extern s32 lbl_1_bss_4;
extern s32 lbl_1_bss_8;
extern void *lbl_1_bss_10; /* .bss 0x10: object whose Vec at +0x14 the players face */
extern ACTORMGR *lbl_1_bss_14; /* .bss 0x14: actor manager */
struct PlayMgr_s;
extern struct PlayMgr_s *lbl_1_bss_18;
extern struct Registry_s *lbl_1_bss_1C; /* .bss 0x1C: object registry */
extern void *lbl_1_bss_20; /* .bss 0x20: wrapper singleton */
extern s32 lbl_1_bss_28[2];
extern struct ModelMgr_s *lbl_1_bss_30; /* .bss 0x30: singleton model list */
extern s32 lbl_1_bss_38;
extern s32 lbl_1_bss_3C;
extern s32 lbl_1_bss_40;
extern f32 lbl_1_bss_44;
extern s8 lbl_1_bss_48;
extern void *lbl_1_bss_4C; /* .bss 0x4C: memory card object */
extern u8 lbl_1_bss_50[0x8];
extern s32 lbl_1_bss_58;
extern s32 lbl_1_bss_5C;
extern s32 lbl_1_bss_60[2];
extern s32 lbl_1_bss_68;
extern s32 lbl_1_bss_6C;
extern s32 lbl_1_bss_70[2];
extern s32 lbl_1_bss_78;
extern s8 lbl_1_bss_7C;
extern SPRMAP *lbl_1_bss_80; /* .bss 0x80: sprite/listener map singleton (+4 unused) */
extern OPHEAP *lbl_1_bss_88; /* .bss 0x88: operator new heap */
extern EVHUB *lbl_1_bss_90; /* .bss 0x90: event hub singleton */
extern u8 lbl_1_bss_A8;
extern u8 lbl_1_bss_A9[0x7];
extern u8 lbl_1_bss_A78;

/* ---- function prototypes, address order (signatures are mechanical guesses unless noted) ---- */
void *fn_1_0(CTRLOWNER *owner, s32 idx);
PLAYEROBJ *fn_1_C8(PLAYEROBJ *thisP, s32 idx, s32 order);
INTVEC *fn_1_6F0(INTVEC *thisP, s16 del);
INTVEC *fn_1_784(INTVEC *thisP, s16 del);
void *fn_1_810(PLAYEROBJ *thisP, s16 del);
s32 fn_1_90C(void *thisP, EVMSG *msg);
void fn_1_994(struct PlayRec_s *rec);
void fn_1_9AC(PLAYEROBJ *thisP, u32 idx, u8 loop, f32 time);
void fn_1_A58(PLAYEROBJ *thisP, u32 dataNum);
void fn_1_ACC(struct PlayerObj_s *thisP);
void fn_1_C34(PLAYEROBJ *thisP);
void fn_1_CB4(void);
void fn_1_CB8(PLAYEROBJ *thisP);
void fn_1_F24(PLAYEROBJ *thisP);
void fn_1_1358(PLAYEROBJ *thisP);
void fn_1_14C4(PLAYEROBJ *thisP);
void fn_1_16C8(PLAYEROBJ *thisP);
void fn_1_1838(PLAYEROBJ *thisP);
void fn_1_187C(PLAYEROBJ *thisP);
void fn_1_18E8(PLAYEROBJ *thisP);
void fn_1_1960(PLAYEROBJ *thisP, STATEMSG *msg);
s32 fn_1_1A18(PLAYEROBJ *thisP, Vec *pos);
INTVEC *fn_1_1C1C(INTVEC *thisP, s16 del);
s16 *fn_1_1CA0(S16VEC *v, u32 idx);
void fn_1_1D18(S16VEC *v, s16 *pos, u32 n, s16 *val);
void *fn_1_20C8(void **thisP, s16 del);
CTRLHOLDER *fn_1_2134(CTRLHOLDER *thisP, s16 del);
void fn_1_21B0(LISTENER *thisP, BOUND *b, s32 key);
void *fn_1_2260(void **thisP, s16 del);
void fn_1_22B8(BOUNDOBJ *thisP, void *arg);
void fn_1_2304(void);
void fn_1_23A0(FUNCTOR1C *thisP, s32 val);
void *fn_1_23B4(void **thisP, s16 del);
void fn_1_240C(struct CtrlIn_s *thisP);
CTRLBASE *fn_1_2484(CTRLBASE *thisP, CTRLOWNER *owner);
CTRLBASE *fn_1_24E0(CTRLBASE *thisP, s16 del);
void fn_1_2544(CTRLIN *thisP);
FUNCTOR1C *fn_1_25BC(FUNCTOR1C *thisP, s32 val);
void fn_1_25DC(PADCTRL *thisP, PADIN *out); /* 0x25DC size 0x298: samples the owner pad */
PADCTRL *fn_1_2874(PADCTRL *thisP, CTRLOWNER *owner);
void fn_1_2910(PADCTRL *thisP, PADIN *out); /* 0x2910 size 0x264: samples the controller pad */
COMCTRL *fn_1_2B74(COMCTRL *thisP, CTRLOWNER *owner, s32 dif);
COMCTRL *fn_1_2DD4(COMCTRL *thisP, s16 del);
void fn_1_2E58(COMCTRL *thisP, void *arg); /* 0x2E58 size 0x80 guess */
void fn_1_2ED8(void);
void fn_1_2EDC(COMCTRL *thisP);
s32 fn_1_3B2C(void);
void fn_1_3B34(COMCTRL *thisP); /* 0x3B34 size 0x44 guess */
void fn_1_3B78(COMCTRL *thisP); /* 0x3B78 size 0x44 guess */
struct FsmObj_s *fn_1_3BBC(struct FsmObj_s *thisP, s32 val, s32 kind);
FSMOBJ *fn_1_3D8C(FSMOBJ *thisP, s16 del); /* 0x3D8C size 0x78 guess */
void fn_1_3E04(FSMOBJ *thisP, void *arg); /* 0x3E04 size 0x50 guess */
void fn_1_3E54(void);
void fn_1_3E58(FSMOBJ *thisP); /* 0x3E58 size 0x16C guess */
void fn_1_3FC4(FSMOBJ *thisP); /* 0x3FC4 size 0xE8 guess */
void fn_1_40AC(FSMOBJ *thisP); /* 0x40AC size 0x44 guess */
void fn_1_40F0(void);
PADCTRL *fn_1_40F4(PADCTRL *thisP, s16 del); /* 0x40F4 size 0x78 guess */
void *fn_1_416C(void **thisP, s16 del); /* 0x416C size 0x6C guess */
void fn_1_41D8(LISTENER *thisP, BOUND *b, s32 key);
void fn_1_4288(LISTENER *thisP, BOUND *b, s32 key);
void *fn_1_4338(void **thisP, s16 del); /* 0x4338 size 0x6C guess */
void *fn_1_43A4(void **thisP, s16 del); /* 0x43A4 size 0x6C guess */
void fn_1_4410(BOUNDOBJ *thisP, void *arg); /* 0x4410 size 0x4C guess */
void fn_1_445C(BOUNDOBJ *thisP, void *arg); /* 0x445C size 0x4C guess */
ANIMDATA *fn_1_44A8(s32 dataNum); /* 0x44A8 size 0x4C guess */
MODELMGR *fn_1_44F4(MODELMGR *thisP); /* 0x44F4 size 0xC8 guess */
INTVEC *fn_1_45BC(INTVEC *thisP, s16 del); /* 0x45BC size 0x94 guess */
INTVEC *fn_1_4650(INTVEC *thisP, s16 del); /* 0x4650 size 0x8C guess */
MODELMGR *fn_1_46DC(MODELMGR *thisP, s16 del); /* 0x46DC size 0xE0 guess */
void fn_1_47BC(s16 layer);
void fn_1_47DC(MODELMGR *thisP);
s32 fn_1_4A00(s32 slot); /* 0x4A00 size 0x7C guess */
void fn_1_4A7C(MODELMGR *mgr);
void fn_1_4B38(MODELMGR *mgr);
void fn_1_4BB4(MODELMGR *mgr);
void fn_1_4BB8(MODELMGR *mgr);
void fn_1_4BBC(void *thisP, s32 *msg); /* 0x4BBC size 0x78 guess */
void fn_1_4C34(void *thisP, s32 *msg);
void fn_1_4C38(void *thisP, s32 *msg);
INTVEC *fn_1_4C3C(INTVEC *thisP, s16 del); /* 0x4C3C size 0x84 guess */
void fn_1_4CC0(INTVEC *vec, s32 *pos, u32 n, s32 *val);
void *fn_1_5078(void *thisP, s16 del); /* 0x5078 size 0x5C guess */
void fn_1_50D4(PTRVEC *v); /* 0x50D4 size 0x9C guess */
GAMEOBJ *fn_1_5170(GAMEOBJ *thisP); /* 0x5170 size 0x118 override */
struct GameObj_s *fn_1_5288(struct GameObj_s *game, s16 del);
void fn_1_536C(struct GameObj_s *game, OMOBJMAN *objMan);
void fn_1_5474(struct GameObj_s *game);
void fn_1_54B0(GAMEOBJ *game); /* 0x54B0 size 0x214 guess */
u8 fn_1_56C4(GAMEOBJ *game); /* 0x56C4 size 0x110 guess */
u8 fn_1_57D4(GAMEOBJ *game); /* 0x57D4 size 0x80 guess */
s32 fn_1_5854(GAMEOBJ *game); /* 0x5854 size 0x70 guess */
void fn_1_58C4(void);
void fn_1_59AC(void);
void fn_1_5A2C(void);
void fn_1_5A34(void);
struct PlayMgr_s *fn_1_5A3C(struct PlayMgr_s *thisP);
void fn_1_5E7C(struct PlayMgr_s *thisP);
void fn_1_610C(struct PlayMgr_s *thisP);
struct PlayRec_s *fn_1_63EC(struct PlayMgr_s *thisP, s32 n);
void **fn_1_6450(struct PtrVec_s *thisP, u32 idx);
void **fn_1_91E4(struct PtrVec_s *v, void **it); /* 0x91E4 */
void fn_1_22298(struct ModelRec_s *thisP, f32 lvl); /* 0x22298 */
void fn_1_7384(void);
struct ActorMgr_s *fn_1_7994(struct ActorMgr_s *thisP);
void fn_1_82B0(ACTORMGR *thisP);
s32 fn_1_8AAC(ACTORMGR *thisP, Vec *out, s32 idx);
s32 fn_1_8B64(ACTORMGR *thisP, Vec *out, s32 idx);
s32 fn_1_8C1C(ACTORMGR *thisP, u8 *out, s32 idx);
s32 fn_1_8CAC(ACTORMGR *thisP, s32 idx);
void fn_1_8FCC(struct ActorMgr_s *p);
struct NodeHolder_s *fn_1_9074(struct NodeHolder_s *thisP, s16 del);
void fn_1_90F0(s32 *p);
struct SlotHolder_s *fn_1_911C(struct SlotHolder_s *thisP, s16 del);
void fn_1_91A8(s32 *p);
void fn_1_91D4(s32 *p, s32 v);
void fn_1_91DC(s32 *p, s32 v);
void fn_1_933C(LISTENER *thisP, BOUND *b, s32 key);
void fn_1_9438(void);
void fn_1_9440(void);
struct SprFx_s;
struct SprFx_s *fn_1_66B8(struct SprFx_s *thisP, s16 del);
struct SprFx_s *fn_1_8FF4(struct SprFx_s *thisP, s16 del);
void fn_1_684C(struct SprFx_s *thisP, Mtx mtx);
void fn_1_9448(void);
void ObjectSetup(void);
void fn_1_94A8(void);
struct CamObj_s *fn_1_9528(struct CamObj_s *thisP);
void fn_1_989C(void);
void fn_1_98A0(void);
struct CamObj_s;
void fn_1_98CC(struct CamObj_s *thisP, STATEMSG *msg);
void fn_1_9BD4(struct CamObj_s *thisP, f32 t);
void fn_1_9CAC(Vec *dst, void *src); /* 0x9CAC size 0x1C: copies the Vec at src+0x14 */
struct CamObj_s *fn_1_9CC8(struct CamObj_s *thisP, s16 del);
void *fn_1_9D50(void *thisP, s16 del);
void fn_1_9DAC(LISTENER *thisP, BOUND *b, s32 key);
void fn_1_9E5C(BOUNDOBJ *f, s32 arg);
void *fn_1_9EA8(void *thisP, s16 del);
struct McObj_s *fn_1_9F14(struct McObj_s *thisP);
struct McObj_s *fn_1_A308(struct McObj_s *thisP, s16 del);
struct McCtx_s;
void fn_1_A3FC(struct McCtx_s *ctx);
void fn_1_A4CC(register struct McObj_s *thisP);
void fn_1_A538(void);
void fn_1_A53C(void);
void fn_1_A540(struct McObj_s *thisP);
void fn_1_A5E0(void); /* 0xA5E0 size 0x28 guess */
void fn_1_A608(struct McObj_s *thisP);
void *fn_1_A628(void *thisP, s16 del);
void *fn_1_A694(void *thisP, s16 del);
void fn_1_A6F0(LISTENER *thisP, BOUND *b, s32 key);
void fn_1_A7A0(BOUNDOBJ *f, s32 arg);
struct StageObj_s *fn_1_A7EC(struct StageObj_s *thisP);
struct StageObj_s *fn_1_ACD4(struct StageObj_s *thisP, s16 del);
void fn_1_ADE0(struct StageObj_s *thisP);
void fn_1_AE78(void);
void fn_1_AE7C(struct StageObj_s *thisP);
void fn_1_AF9C(struct StageObj_s *thisP);
void fn_1_B0F4(struct StageObj_s *thisP);
void fn_1_B294(struct StageObj_s *thisP);
void fn_1_B308(struct StageObj_s *thisP);
void fn_1_B34C(struct StageObj_s *thisP);
void fn_1_B560(struct StageObj_s *thisP, STATEMSG *msg);
void *fn_1_B68C(MODELREC **thisP, s16 del);
void *fn_1_B708(void *thisP, s16 del);
void fn_1_B764(LISTENER *thisP, BOUND *b, s32 key);
void *fn_1_B814(void *thisP, s16 del);
void fn_1_B880(BOUNDOBJ *f, s32 arg);
void *fn_1_B8CC(s32 *owner, s32 idx);
struct ChrSlot_s *fn_1_B99C(struct ChrSlot_s *thisP, s32 idx, s32 order);
struct ChrSlot_s *fn_1_C1E0(struct ChrSlot_s *thisP, s16 del);
void fn_1_C2D4(struct CharAct_s *thisP, u32 mot, u8 loop, f32 time);
void fn_1_C364(struct ChrSlot_s *thisP);
void fn_1_C5A8(void);
void fn_1_C5AC(struct ChrSlot_s *thisP);
void fn_1_C638(struct ChrSlot_s *thisP);
void fn_1_C6E8(struct ChrSlot_s *thisP);
void fn_1_C830(struct ChrSlot_s *thisP);
void fn_1_C8DC(struct ChrSlot_s *thisP);
void fn_1_CA14(struct ChrSlot_s *thisP);
void fn_1_CA58(struct ChrSlot_s *thisP);
void fn_1_CA9C(u8 *p);
void fn_1_CAA8(struct ChrSlot_s *thisP, STATEMSG *msg);
void fn_1_CB40(struct ChrSlot_s *thisP, STATEMSG *msg);
void fn_1_CC28(struct ChrSlot_s *thisP, STATEMSG *msg);
f32 fn_1_CCF8(Vec *v);
s32 fn_1_CD50(f32 *cur, f32 *tgt, f32 *rate);
CTRLHOLDER *fn_1_D09C(CTRLHOLDER *thisP, s16 del);
void *fn_1_D118(struct Model2_s **p, s16 del);
void fn_1_D170(LISTENER *thisP, BOUND *b, s32 key);
void *fn_1_D220(void *thisP, s16 del);
void fn_1_D28C(BOUNDOBJ *f, s32 arg);
void fn_1_D2D8(void);
struct Scenery_s *fn_1_D358(struct Scenery_s *thisP, s32 dataNum);
MODELREC *fn_1_D51C(MODELREC *r, s16 del);
struct Scenery_s *fn_1_D57C(struct Scenery_s *thisP, s16 del);
void fn_1_D60C(struct Scenery_s *thisP);
void fn_1_D654(void);
void fn_1_D658(struct Scenery_s *thisP);
struct Scenery_s *fn_1_D738(struct Scenery_s *thisP, s32 dataNum);
struct Scenery_s *fn_1_D944(struct Scenery_s *thisP, s16 del);
void fn_1_D9D4(struct Scenery_s *thisP);
void fn_1_DA1C(void);
void fn_1_DA20(struct Scenery_s *thisP);
void fn_1_DB68(void);
void fn_1_DB70(void);
void fn_1_DB78(void);
void fn_1_DB80(void);
void fn_1_DB88(s32 *arr, s32 n);
void fn_1_DC3C(s32 *out);
void fn_1_DD18(s32 *out);
void fn_1_DDF4(s32 *out);
void fn_1_DED0(s32 *out);
void fn_1_DF8C(s32 *first, s32 *last);
void fn_1_E1F0(s32 *a, s32 *b, s32 *c);
s32 *fn_1_E2E0(s32 *first, s32 *last, struct SortCmp_s *cmp);
s32 *fn_1_E60C(s32 *first, s32 *last, struct SortCmp_s *cmp);
void fn_1_E9F4(s32 *first, s32 *last);
HU3D_CAMERA *fn_1_EA94(u16 mask);
SNDVIEW *fn_1_EAF8(u16 mask);
f32 fn_1_EB5C(Vec *pos, Vec *out, HU3D_CAMERA *cam, SNDVIEW *view);
s32 fn_1_ECB0(f32 dist);
s16 fn_1_EDA4(f32 *x, s32 *range);
s32 fn_1_EE94(s32 id);
void fn_1_EEBC(s32 id);
void fn_1_EEE4(s32 lo, s32 hi, f32 far, f32 near); /* 0xEEE4 sets the volume curve of data_7A8 */
void fn_1_EF10(void);
void fn_1_EF14(u16 mask, s32 lo, s32 hi, f32 aspect); /* 0xEF14 size 0x60 guess */
void fn_1_EF74(s32 layout); /* 0xEF74 */
s32 fn_1_F39C(u16 mask, Vec *pos); /* 0xF39C */
s16 fn_1_F520(u16 mask, Vec *pos); /* 0xF520 */
void fn_1_F7B8(u16 mask, Vec *pos, s32 *vol, s32 *pan); /* 0xF7B8 */
void fn_1_FB98(u16 mask, s32 id, Vec *pos); /* 0xFB98 size 0x2C0: play an effect panned by the cameras in mask */
void fn_1_FE58(u16 mask, s32 id, Vec *pos, u16 delay); /* 0xFE58 */
void fn_1_10120(u16 mask, s32 id, Vec *pos); /* 0x10120 */
void fn_1_10518(u16 mask, s32 id, Vec *pos, u16 delay); /* 0x10518 */
s16 fn_1_10918(u16 mask, s32 id, Vec *pos); /* 0x10918 */
void fn_1_10BE8(u16 mask, s32 charNo, Vec *pos); /* 0x10BE8 */
s32 fn_1_10EA8(u16 mask, s32 id, Vec *pos); /* 0x10EA8 */
void fn_1_11048(u16 mask, s32 charNo, Vec *pos); /* 0x11048 */
void fn_1_111E0(u16 mask, s32 charNo, Vec *pos); /* 0x111E0 */
s32 fn_1_1162C(s32 id, s16 pitch); /* 0x1162C */
void fn_1_11664(void); /* 0x11664 creates the map singleton bss_80 */
SPRMAP *fn_1_116E4(SPRMAP *m, s16 del); /* 0x116E4 map dtor */
void fn_1_11768(void); /* 0x11768 deletes the map singleton */
ANIMDATA *fn_1_11804(s32 id);
void fn_1_118C4(void);
void fn_1_11944(void);
void fn_1_119E0(s32 *ids, s32 count);
ANIMDATA *fn_1_11AD0(s32 id);
void fn_1_11BAC(s32 id, s32 bmp, s32 texMap, s32 wrapS, s32 wrapT);
SPRMAP *fn_1_11CF4(SPRMAP *m, s16 del);
SPRPAIR *fn_1_11D70(SPRMAP *m, s32 *key); /* 0x11D70 find or insert */
SPRNODE *fn_1_11E98(SPRNODE **out, SPRMAP *m, s32 *key); /* 0x11E98 find */
void fn_1_11FA4(SPRMAP *m, SPRNODE *n); /* 0x11FA4 erase subtree */
void *fn_1_12404(SPRMAP *m); /* 0x12404 */
void fn_1_1240C(SPRMAP *m); /* 0x1240C */
void fn_1_12410(SPRMAP *m, u8 *cmp, u8 *cmp2); /* 0x12410 map ctor */
SPRNODE *fn_1_12450(SPRMAP *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair); /* 0x12450 insert node */
void fn_1_125B8(FNNODE *x, FNNODE *root);
void fn_1_129F8(FNNODE *x, FNNODE **root);
void fn_1_12AC0(FNNODE *x, FNNODE **root);
void *fn_1_12B88(void *thisP, s16 del);
void fn_1_12BE4(void *a); /* 0x12BE4 */
void fn_1_12BE8(void *a); /* 0x12BE8 */
void fn_1_12BEC(void *alloc, void *p, s32 n); /* 0x12BEC */
void fn_1_12C14(void *alloc, void *p); /* 0x12C14 */
void *fn_1_12C18(s32 size);
void fn_1_12C9C(void);
s32 fn_1_12D68(PTMF *cb);
u8 fn_1_12D98(PTMF *a, PTMF *b);
void fn_1_12DD4(void);
void fn_1_12E08(void);
void fn_1_12E3C(void);
void fn_1_12E64(void);
PTMF *fn_1_12E8C(s32 adj, PTMF *src, PTMF *dst);
void *fn_1_12F30(u32 size); /* 0x12F30 size 0x80 guess */
void fn_1_13014(void *ptr); /* 0x13014 size 0x64 guess */
void *fn_1_13078(OPHEAP *h, HEAPBLK *blk, s32 size);
OPHEAP *fn_1_1310C(void *mem, s32 size);
void fn_1_1315C(OPHEAP *h, void *p);
void fn_1_13240(OPHEAP *h, HEAPBLK *blk);
void fn_1_13284(OPHEAP *h, void *base, s32 size);
void *fn_1_132FC(OPHEAP *h, s32 n);
HEAPBLK *fn_1_13364(OPHEAP *h, s32 size);
ANGLEOBJ *fn_1_133BC(ANGLEOBJ *o, u16 id, f32 v);
void *fn_1_13450(void *thisP, s16 del);
void fn_1_1349C(ANGLEOBJ *o, f32 v);
void fn_1_13504(ANGLEOBJ *o, u32 bits);
void fn_1_13514(ANGLEOBJ *o, u32 bits);
void fn_1_13524(ANGLEOBJ *o);
void fn_1_13534(ANGLEOBJ *o); /* 0x13534 size 0x10 guess */
void fn_1_13544(ANGLEOBJ *o); /* 0x13544 size 0x10 guess */
void fn_1_13554(ANGLEOBJ *o, Vec *dir, f32 speed); /* 0x13554 size 0x230 guess */
void fn_1_13784(ANGLEOBJ *o, MGPLAYER *player); /* 0x13784 size 0x19C guess */
void fn_1_13920(ANGLEOBJ *o); /* 0x13920 size 0x4C: damps the two floats and clears the pointers */
void fn_1_1396C(FRANGE *r, f32 v);
f32 fn_1_139A8(FRANGE *r, f32 target); /* 0x139A8 size 0x3C guess */
void fn_1_139E4(FRANGE *r, f32 target, f64 rate); /* 0x139E4 size 0x74 guess */
f32 fn_1_13A58(FRANGE *r, f32 v); /* 0x13A58 size 0x9C guess */
f32 fn_1_13AF4(f32 *p);
FRANGE *fn_1_13AFC(FRANGE *r, f32 a, f32 b, f32 v);
f32 fn_1_13C60(FRANGE *r, f32 a, f32 b); /* 0x13C60 size 0x218 guess */
void fn_1_13E78(LOOK *look, f32 pitch, f32 yaw);
void fn_1_13F3C(LOOK *look, f32 pitch);
void fn_1_14194(LOOK *look, f32 roll);
void fn_1_14200(LOOK *look);
void fn_1_1425C(LOOK *look, Vec *x, Vec *y, Vec *z);
void fn_1_14304(LOOK *look, Mtx m);
void fn_1_14358(LOOK *look, Vec *v);
void fn_1_143C0(LOOK *look, Vec *d);
void fn_1_14414(struct Look_s *thisP);
void fn_1_144A8(LOOK *look, Vec *pos);
void fn_1_14514(LOOK *look, Vec *a, Vec *b, f32 t);
void fn_1_1460C(CAMENT *e, u16 bit);
void fn_1_1464C(LOOK *look);
f32 fn_1_14684(LOOK *look, void *b, CAMVEC *list);
CAMSOLVE *fn_1_14750(CAMSOLVE *s, s16 del);
INTVEC *fn_1_1481C(INTVEC *thisP, s16 del);
INTVEC *fn_1_148B0(INTVEC *thisP, s16 del);
f32 fn_1_1493C(LOOK *look, void *b, void *target);
INTVEC *fn_1_14A78(INTVEC *thisP, s16 del);
INTVEC *fn_1_14B0C(INTVEC *thisP, s16 del);
void fn_1_14B98(CAMSOLVE *s, LOOK *look, void *b, CAMVEC *arr);
s32 fn_1_14C28(CAMSOLVE *s, LOOK *look, CAMVEC *arr);
void fn_1_14DF0(CAMSOLVE *s, void *b);
void fn_1_14F90(CAMSOLVE *s);
void fn_1_15268(CAMSOLVE *s);
void fn_1_1533C(CAMSOLVE *s, void *b);
void fn_1_1564C(CAMSOLVE *s, LOOK *look);
void fn_1_15714(CAMVPORT *v);
void fn_1_157A8(CAMVPORT *v, u16 bit);
void fn_1_15820(CAMVPORT *v, u16 bit);
CAMVEC *fn_1_15878(CAMVEC *v, s16 del);
CAMVEC *fn_1_158D8(CAMVEC *v, s16 del);
void fn_1_15930(CAMVEC *v, u32 n, s32 *valp);
void fn_1_15A28(CAMVEC *v, u32 n);
void fn_1_15B5C(CAMVEC *v, Vec *pos, u32 n, Vec *val);
void fn_1_16150(CAMVEC *v, u32 n);
void fn_1_16374(CAMVEC *v);
CAMVEC *fn_1_163D0(CAMVEC *v, s16 del);
CAMMOTION *fn_1_16474(CAMMOTION *thisP, s32 dataNum, u16 bit); /* 0x16474 size 0x98 guess */
CAMMOTION *fn_1_1650C(CAMMOTION *thisP, s16 del); /* 0x1650C size 0x90 guess */
void fn_1_1659C(CAMMOTION *thisP, u16 bit);
void fn_1_16628(CAMMOTION *thisP, u16 bit); /* 0x16628 size 0x5C guess */
void fn_1_16684(CAMMOTION *thisP); /* 0x16684 size 0x54 guess */
s32 fn_1_166D8(CAMMOTION *thisP); /* 0x166D8 size 0x34 guess */
f32 fn_1_1670C(CAMMOTION *thisP); /* 0x1670C size 0x78 guess */
void fn_1_16784(CAMMOTION *thisP); /* 0x16784 size 0x60 guess */
void fn_1_167E4(void);
void fn_1_167EC(void);
MODELREC *fn_1_167F4(MODELREC *thisP, s16 del); /* 0x167F4 size 0x58 guess */
struct CharMod_s *fn_1_1684C(struct CharMod_s *c, s32 id, s32 arg);
void *fn_1_168D8(MOTVEC *v, s16 del); /* 0x168D8 size 0x60 guess */
void *fn_1_16938(MOTVEC *v, s16 del); /* 0x16938 size 0x58 guess */
CHARMOD *fn_1_16990(CHARMOD *c); /* 0x16990 size 0x58 guess */
struct CharMod_s *fn_1_169E8(struct CharMod_s *c, s16 del);
void fn_1_16AFC(CHARMOD *c, s16 del, s32 id); /* 0x16AFC size 0x44 guess */
void fn_1_16B40(CHARMOD *c, u32 key); /* 0x16B40 size 0x90 guess */
void fn_1_16BD0(void *model, u32 *keys, s32 n);
void fn_1_16C88(CHARMOD *c, u32 key, u32 attr); /* 0x16C88 size 0xD0 guess */
void fn_1_16D58(struct CharMod_s *c, u32 anim, f32 a, f32 b, s32 flags);
void fn_1_16E48(CHARMOD *c, u32 key, u16 attr); /* 0x16E48 size 0x3C guess */
void fn_1_16E84(CHARMOD *c, f32 time); /* 0x16E84 size 0x3C guess */
f32 fn_1_16EC0(CHARMOD *c); /* 0x16EC0 size 0x6C guess */
f32 fn_1_16F2C(CHARMOD *c); /* 0x16F2C size 0x34 guess */
u8 fn_1_16F60(CHARMOD *c); /* 0x16F60 size 0x44 guess */
s32 fn_1_16FA4(CHARMOD *c); /* 0x16FA4 size 0x3C guess */
void fn_1_16FE0(CHARMOD *c, u32 key); /* 0x16FE0 size 0x54 guess */
void fn_1_17034(CHARMOD *c); /* 0x17034 size 0x48 guess */
void fn_1_1707C(CHARMOD *c); /* 0x1707C size 0x48 guess */
s32 fn_1_170C4(s32 *p, s32 v);
s16 fn_1_170D8(struct CharMod_s *c, u32 key);
struct MotEnt_s;
struct KillFn_s;
void fn_1_1726C(struct MotEnt_s *it, struct MotEnt_s *last, struct KillFn_s *f);
void fn_1_172E4(struct MotVec_s *vec, void *pos, u32 n, void *val);
struct MotVec_s *fn_1_1791C(struct MotVec_s *v, s16 del);
void fn_1_179A8(struct MotVec_s *v);
void fn_1_17A04(void);
void fn_1_17A08(void);
struct LookEx_s *fn_1_17A0C(struct LookEx_s *thisP);
void fn_1_17A70(void);
void fn_1_17A74(LOOK *dst, LOOK *src); /* 0x17A74 size 0x60 guess */
EVHUB *fn_1_17AD4(EVHUB *p); /* 0x17AD4 size 0xB8 guess */
PQ *fn_1_17B8C(PQ *p, s16 del); /* 0x17B8C size 0x68 guess */
PQ *fn_1_17BF4(PQ *v, s16 del); /* 0x17BF4 size 0x60 guess */
PQ *fn_1_17C54(PQ *v, s16 del); /* 0x17C54 size 0x58 guess */
EVMAP *fn_1_17CAC(EVMAP *m, s16 del); /* 0x17CAC size 0x84 guess */
u8 *fn_1_17D30(u8 *p, s16 del); /* 0x17D30 size 0xCC guess */
void fn_1_17DFC(EVMAP *m, s32 key, FUNCTOR *f);
EVPAIR *fn_1_17FA8(EVPAIR *p, s16 del); /* 0x17FA8 size 0x94 guess */
EVPAIR *fn_1_1803C(EVPAIR *p, s16 del); /* 0x1803C size 0x94 guess */
void fn_1_180D0(EVMAP *m, FUNCTOR *f); /* 0x180D0 size 0x90 guess */
void *fn_1_18160(void *self); /* 0x18160 size 0xD4 guess */
void *fn_1_18234(void *thisP, s16 del); /* 0x18234 size 0x104 guess */
void fn_1_18338(void);
void fn_1_18408(EVHUB *hub, EVMSG *msg);
s32 fn_1_185D0(FUNCTOR *f, void *arg); /* 0x185D0 size 0x40 guess */
void fn_1_18610(EVMSG *msg, f32 delay); /* 0x18610 size 0x27C guess */
void fn_1_1888C(void *thisP);
void *fn_1_188A8(LISTENER *thisP, s16 del);
void fn_1_18994(void *f, s32 key);
void fn_1_189E8(volatile s32 key, volatile s32 b, s32 *volatile c, f32 delay); /* 0x189E8 size 0x2C4 guess */
void fn_1_18CAC(s32 a, s32 b, f32 delay);
EVMAP *fn_1_18F64(EVMAP *m, s16 del); /* 0x18F64 size 0x7C guess */
SPRMAP *fn_1_18FE0(SPRMAP *m, s16 del); /* 0x18FE0 size 0x7C guess */
u8 fn_1_1905C(FNSET *s, FUNCTOR **key);
EVNODE *fn_1_190F8(EVNODE **out, EVMAP *m, s32 *key);
void fn_1_19204(void *itp);
void fn_1_192BC(EVMAP *m, EVNODE *n); /* 0x192BC size 0x7C8 guess */
void * fn_1_19A84(void *thisP);
void *fn_1_19A8C(void *a);
void * fn_1_19A90(void *thisP);
void fn_1_19A98(void *a);
EVINS *fn_1_19A9C(EVINS *out, EVMAP *m, EVPAIR *pair);
void fn_1_19BF0(EVMAP *m, u8 *cmp, u8 *cmp2); /* 0x19BF0 size 0x40 guess */
void fn_1_19C30(FNSET *s, FNNODE *n);
FNINS *fn_1_1A090(FNINS *out, FNSET *s, FUNCTOR **key);
FNSET *fn_1_1A1CC(FNSET *dst, FNSET *src);
void fn_1_1A2D0(FNSET *s, u8 *a, u8 *b);
FNNODE *fn_1_1A310(FNNODE **out, FNSET *s, FUNCTOR **key);
EVNODE *fn_1_1A3F8(EVMAP *m, EVNODE *parent, u8 left, u8 upd, EVPAIR *pair);
FNNODE *fn_1_1A538(FNSET *s, FNNODE *parent, u8 left, u8 upd, FUNCTOR **key);
FNNODE *fn_1_1A684(FNSET *dst, FNNODE *src);
void fn_1_1AD74(u32 *p, u8 red);
void fn_1_1ADA0(FNNODE *n, u8 red);
u8 fn_1_1ADCC(FNNODE *n);
void fn_1_1ADFC(u32 *p, u32 v);
void fn_1_1AE10(FNSET *s, FNNODE **it);
void fn_1_1AF4C(FNNODE *z, FNNODE *root); /* 0x1AF4C */
EVPAIR *fn_1_1BD2C(EVPAIR *out, s32 key, FNSET *set);
FNSET *fn_1_1BD84(FNSET *thisP, s16 del); /* 0x1BD84 size 0x84 guess */
void *fn_1_1BE08(void *thisP, s16 del); /* 0x1BE08 size 0x5C guess */
f32 fn_1_1BE64(f32 x);
void fn_1_1BE7C(void *a);
void fn_1_1BE80(void *a);
void *fn_1_1BE84(void *a);
void fn_1_1BE88(void *a);
void fn_1_1BE8C(void *a);
void fn_1_1BE90(void *alloc, void *p, s32 n);
void fn_1_1BEB8(void *a, void *b);
void fn_1_1BEBC(void *alloc, void *p, s32 n); /* 0x1BEBC size 0x28 guess */
void fn_1_1BEE4(void *alloc, void *p); /* 0x1BEE4 size 0x2C guess */
void fn_1_1BF10(void *alloc, void *dst, void *src);
EVPAIR *fn_1_1BF64(EVPAIR *dst, EVPAIR *src);
FNSET *fn_1_1BFB0(FNSET *dst, FNSET *src);
void fn_1_1BFEC(void *alloc, void *dst, s32 *src);
void *fn_1_1C020(void *alloc, u32 n, void *hint);
PQ *fn_1_1C084(PQ *q, s16 del); /* 0x1C084 size 0x8C guess */
void fn_1_1C110(PQ *q); /* 0x1C110 size 0x5C guess */
void fn_1_1C16C(MOTVEC *qv, QENT *first, QENT *last, u8 *a); /* 0x1C16C size 0x180 guess */
void fn_1_1C2EC(PQ *q, QENT *pos, u32 n, QENT *val); /* 0x1C2EC size 0x704 guess */
void fn_1_1C9F0(PQ *q);
void fn_1_1CA74(PQ *q, QENT *ent); /* 0x1CA74 size 0x94 guess */
PQ *fn_1_1CB08(PQ *v, u8 *cmp, MOTVEC *src); /* 0x1CB08 size 0xE4 guess */
void fn_1_1CBEC(QENT *first, QENT *last, u8 *cmp); /* 0x1CBEC size 0x128 guess */
void fn_1_1CD14(QENT *first, QENT *last, u8 *cmp);
void fn_1_1CE38(QENT *first, QENT *last, u8 *cmp); /* 0x1CE38 size 0x188 guess */
void fn_1_1CFC0(QENT *first, s32 len, s32 hole, QENT *val);
s32 fn_1_1D0AC(s32 a, s32 b);
void fn_1_1D0B4(char *msg);
LISTENER *fn_1_1D0F0(LISTENER *thisP, s32 key);
void *fn_1_1D184(LISTENER *thisP, s16 del);
void fn_1_1D2C4(LISTENER *thisP, void *obj, s32 key);
void fn_1_1D32C(LISTENER *thisP, EVMSG *msg);
SPRMAP **fn_1_1D3D4(SPRMAP **thisP, s16 del);
SPRMAP *fn_1_1D474(SPRMAP *m, s16 del); /* 0x1D474 size 0x84 guess */
void fn_1_1D4F8(void *alloc, void *p, s32 n);
void fn_1_1D520(void *a, void *b);
SPRMAP *fn_1_1D524(SPRMAP *m, s16 del); /* 0x1D524 size 0x7C guess */
void fn_1_1D5A0(SPRNODE **out, SPRMAP *m, s32 *key);
void fn_1_1D638(SPRNODE **out, SPRMAP *m, s32 *key);
void fn_1_1D6D0(SPRMAP *m, SPRNODE *n);
void * fn_1_1DB30(void *thisP);
void *fn_1_1DB38(void *a);
SPRNODE *fn_1_1DB3C(SPRNODE **out, SPRMAP *m, SPRPAIR *pair);
void fn_1_1DC10(EVMAP *m, u8 *cmp, u8 *cmp2);
SPRNODE *fn_1_1DC50(SPRMAP *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair);
void fn_1_1DDB8(void *a);
void fn_1_1DDBC(void *a);
struct ObjBase_s *fn_1_1DDC0(struct ObjBase_s *obj, s32 type);
void *fn_1_1DE44(LNODE *v, s16 del); /* 0x1DE44 size 0x58 guess */
void *fn_1_1DE9C(LNODE *thisP, s16 del);
REGISTRY *fn_1_1DF08(REGISTRY *thisP); /* 0x1DF08 size 0x8C guess */
SPRMAP *fn_1_1DF94(SPRMAP *m, s16 del); /* 0x1DF94 size 0x84 guess */
struct Registry_s;
void *fn_1_1E018(struct Registry_s *thisP, s16 del); /* 0x1E018 size 0x22C guess */
void fn_1_1E244(struct Registry_s *reg, struct ObjBase_s *obj);
void fn_1_1E32C(void *obj); /* 0x1E32C size 0x34 guess */
void fn_1_1E360(REGISTRY *reg, SPRPAIR *pair); /* 0x1E360 size 0x16C guess */
void fn_1_1E4CC(void);
void fn_1_1E67C(s32 key, void (*fn)(void)); /* 0x1E67C size 0x108 guess */
void fn_1_1E784(s32 key, void (*fn)(void)); /* 0x1E784 size 0x108 guess */
LNODE *fn_1_1E88C(s32 key); /* 0x1E88C size 0x8C guess */
s32 fn_1_1E918(s32 key); /* 0x1E918 size 0xF4 guess */
void fn_1_1EA0C(s32 key, struct IntVec_s *out);
SPRMAP *fn_1_1EB3C(SPRMAP *m, s16 del); /* 0x1EB3C size 0x7C guess */
SPRMAP *fn_1_1EBB8(SPRMAP *m, s16 del); /* 0x1EBB8 size 0x84 guess */
SPRMAP *fn_1_1EC3C(SPRMAP *m, s16 del); /* 0x1EC3C size 0x7C guess */
struct SprNode_s *fn_1_1ECB8(struct SprNode_s **out, struct SprMap_s *m, s32 *key);
SPRPAIR *fn_1_1EDC4(SPRMAP *m, s32 *key); /* 0x1EDC4 size 0x128 guess */
u8 fn_1_1EEEC(SPRMAP *m, s32 *key); /* 0x1EEEC size 0x144 guess */
SPRNODE *fn_1_1F030(SPRNODE **out, SPRMAP *m, s32 *key); /* 0x1F030 size 0x10C guess */
void fn_1_1F13C(SPRMAP *m, SPRNODE *n); /* 0x1F13C size 0x460 guess */
void * fn_1_1F59C(void *thisP);
void *fn_1_1F5A4(void *a);
struct SprIns_s *fn_1_1F5A8(struct SprIns_s *out, struct SprMap_s *m, struct SprPair_s *pair);
void fn_1_1F6FC(SPRMAP *m, u8 *cmp, u8 *cmp2); /* 0x1F6FC size 0x40 guess */
void fn_1_1F73C(SPRMAP *m, SPRNODE *n); /* 0x1F73C size 0x460 guess */
void * fn_1_1FB9C(void *thisP);
void *fn_1_1FBA4(void *a);
SPRINS *fn_1_1FBA8(SPRINS *out, SPRMAP *m, SPRPAIR *pair); /* 0x1FBA8 size 0x154 guess */
void fn_1_1FCFC(SPRMAP *m, u8 *cmp, u8 *cmp2); /* 0x1FCFC size 0x40 guess */
struct SprNode_s *fn_1_1FD3C(struct SprMap_s *m, struct SprNode_s *parent, u8 left, u8 upd, struct SprPair_s *pair);
SPRNODE *fn_1_1FEA4(SPRMAP *m, SPRNODE *parent, u8 left, u8 upd, SPRPAIR *pair); /* 0x1FEA4 size 0x168 guess */
void fn_1_2000C(SPRMAP *m, SPRNODE **it); /* 0x2000C size 0x13C guess */
void *fn_1_20148(void *thisP, s16 del); /* 0x20148 size 0x5C guess */
void fn_1_201A4(LNODE *list, void (*fn)(void *obj)); /* 0x201A4 size 0xF0 guess */
void *fn_1_20294(LNODE *v, s16 del); /* 0x20294 size 0x58 guess */
void fn_1_202EC(void *a);
void fn_1_202F0(void *a);
void fn_1_202F4(void *a);
void fn_1_202F8(void *a);
void fn_1_202FC(void *alloc, void *p, s32 n); /* 0x202FC size 0x28 guess */
void fn_1_20324(void *alloc, void *p);
void fn_1_20328(void *alloc, void *p, s32 n); /* 0x20328 size 0x28 guess */
void fn_1_20350(void *alloc, void *p);
struct Hook_s *fn_1_20354(struct Hook_s *thisP);
void fn_1_2041C(HU3D_MODEL *model, Mtx *mtx);
void fn_1_20460(s32 *p);
void *fn_1_2046C(LNODE *thisP, s16 del);
void fn_1_204D0(LNODE *n); /* 0x204D0 size 0x24 guess */
void fn_1_204F4(LNODE *n, LNODE *pos); /* 0x204F4 size 0x30 guess */
void fn_1_20524(struct LNode_s *n, struct LNode_s *pos);
void fn_1_20554(LNODE *thisP, LNODE *other); /* 0x20554 size 0x88 guess */
void fn_1_205DC(LNODE *thisP, LSNCMP cmp); /* 0x205DC size 0xB8 guess */
LSN *fn_1_20694(LSNCMP cmp, LSN *head); /* 0x20694 size 0x6A8 guess */
LSN *fn_1_20D3C(LSN *a); /* 0x20D3C size 0x54 guess */
LSN *fn_1_20D90(LSNCMP cmp, LSN *a, LSN *b); /* 0x20D90 size 0xAC guess */
GAMESHELL * GameShell_ctor(GAMESHELL *thisP);
GAMESHELL * GameShell_dtor(GAMESHELL *thisP, s16 del);
void GameShell_Start(GAMESHELL *shell, s16 objMax, s32 prio);
void GameShell_StartActor(GAMESHELL *shell);
void GameShell_SetNoFade(void);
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
void fn_1_217D4(void);
void GameShell_FadeOutWait(void *thread);
void GameShell_FadeInWait(void *thread);
GAMESHELL * GameShell_Release(GAMESHELL *thisP, s16 del);
void GameShell_InitTimes(void);
void fn_1_21974(void);
void fn_1_21978(MODELREC *thisP);
MODELREC *fn_1_219F4(MODELREC *thisP, void *data);
MODELREC *fn_1_21A90(MODELREC *thisP, s32 dataNum);
void fn_1_21AD4(MODELREC *thisP, s32 dataNum);
MODELREC *fn_1_21B74(MODELREC *thisP, HU3D_MODEL_HOOK hook);
s32 fn_1_21C10(s32 n);
MODELREC *fn_1_21C7C(MODELREC *thisP, s32 charNo, s32 kind);
MODELREC *fn_1_21D90(MODELREC *thisP, MODELREC *volatile src);
MODELREC *fn_1_21E40(MODELREC *thisP, MODELREC *src);
void fn_1_21EF4(MODELREC *thisP, s16 id); /* 0x21EF4 size 0x48 guess */
void fn_1_21F3C(MODELREC *thisP, s32 attr);
void fn_1_21F74(MODELREC *thisP, s32 attr);
u32 fn_1_21FAC(MODELREC *thisP);
void fn_1_21FE0(MODELREC *thisP, f32 *src);
void fn_1_2205C(MODELREC *thisP, Vec *v);
Vec *fn_1_220A4(MODELREC *thisP, Vec *v);
void fn_1_220EC(MODELREC *thisP, Vec *v);
Vec *fn_1_22134(MODELREC *thisP, Vec *v);
void fn_1_2217C(MODELREC *thisP, f32 y);
f32 fn_1_221CC(MODELREC *thisP);
void fn_1_22208(MODELREC *thisP, Vec *v);
void fn_1_22250(MODELREC *thisP, f32 s);
void fn_1_222D0(MODELREC *thisP, s16 layer);
void fn_1_22308(MODELREC *thisP, u16 bit);
u8 fn_1_22340(MODELREC *thisP, u16 bit);
void fn_1_2238C(MODELREC *thisP, char *objName, Vec *pos, Vec *dir, GXColor *color);
void fn_1_223F4(MODELREC *thisP, u8 dynamicF);
void fn_1_22438(MODELREC *thisP, Vec *v);
void fn_1_2247C(MODELREC *thisP, void *p);
Mtx *fn_1_2249C(MODELREC *thisP);
void fn_1_224BC(MODELREC *thisP, Mtx src);
void fn_1_22524(MODELREC *thisP, char *objName, Mtx mtx);
HSF_OBJECT *fn_1_22568(MODELREC *thisP, const char *name);
void fn_1_225B4(MODELREC *thisP, INTVEC *out);
void fn_1_22660(MODELREC *thisP, INTVEC *out, char *name);
INTVEC *fn_1_226F8(INTVEC *thisP, s16 del);
INTVEC *fn_1_2278C(INTVEC *thisP, s16 del);
void fn_1_22818(MODELREC *thisP, INTVEC *out, INTVEC *names);
void fn_1_22994(MODELREC *thisP);
void fn_1_229C4(MODELREC *thisP, char *objName);
void fn_1_22A28(MODELREC *thisP, char *objName);
void fn_1_22A8C(MODELREC *thisP);
void fn_1_22ABC(MODELREC *thisP);
void fn_1_22AEC(MODELREC *thisP, char *objName);
void fn_1_22B24(MODELREC *thisP);
void fn_1_22B54(MODELREC *thisP, char *objName);
void fn_1_22BB8(MODELREC *thisP, char *objName);
void fn_1_22C18(MODELREC *thisP, char *objName);
void fn_1_22C78(MODELREC *thisP, char *objName);
void fn_1_22D0C(MODELREC *thisP, char *objName);
Vec *fn_1_22DA0(MODELREC *thisP, char *objName, Vec *out);
void fn_1_22DF0(MODELREC *thisP, f32 t);
void fn_1_22E28(MODELREC *thisP, f32 t);
void fn_1_22E60(MODELREC *thisP, f32 t);
void fn_1_22E98(MODELREC *thisP, f32 start, f32 end);
f32 fn_1_22F10(MODELREC *thisP); /* 0x22F10 size 0x84 guess */
f32 fn_1_22F94(MODELREC *thisP);
f32 fn_1_22FC8(MODELREC *thisP);
f32 fn_1_22FFC(MODELREC *thisP); /* 0x22FFC size 0x34 guess */
f32 fn_1_23030(MODELREC *thisP);
f32 fn_1_23064(MODELREC *thisP);
void fn_1_23098(MODELREC *thisP, f32 speed, u8 inFrames);
void fn_1_231A0(MODELREC *thisP, f32 speed, u8 inFrames);
u8 fn_1_23240(MODELREC *thisP); /* 0x23240 size 0x68 guess */
s32 fn_1_232A8(MODELREC *thisP);
u8 fn_1_233D0(MODELREC *thisP);
void fn_1_23414(MODELREC *thisP);
void fn_1_23444(MODELREC *thisP);
void fn_1_23474(MODELREC *thisP, char *objName, u32 attr);
void fn_1_234B4(MODELREC *thisP, char *objName, s16 hookModel);
void fn_1_234F4(MODELREC *thisP);
void fn_1_23524(MODELREC *thisP, char *objName, s16 dst);
void fn_1_23578(void);
void fn_1_2358C(void);
struct Model2_s *fn_1_235A0(struct Model2_s *thisP, s32 dataNum);
MOTVEC *fn_1_2360C(MOTVEC *thisP, s16 del);
MOTVEC *fn_1_2366C(MOTVEC *thisP, s16 del);
struct Model2_s *fn_1_236C4(struct Model2_s *thisP, struct Model2_s *volatile src);
struct Model2_s *fn_1_23730(struct Model2_s *m, s16 del);
void fn_1_237BC(struct Model2_s *c, u32 key);
void fn_1_23858(struct Model2_s *c, u32 *keys, s32 n);
void fn_1_2391C(struct Model2_s *c, u32 volatile key, u32 attr);
void fn_1_23A10(struct Model2_s *c, u32 key, f32 a, f32 b, u32 flags);
void fn_1_23B24(struct Model2_s *c, u32 volatile key);
void fn_1_23B9C(struct Model2_s *c, u32 volatile key, u32 attr);
void fn_1_23C6C(struct Model2_s *c, u32 key, u16 attr);
s32 fn_1_23CA8(MODELREC *volatile thisP);
s32 fn_1_23CEC(s32 *p, s32 v);
s16 fn_1_23D00(struct Model2_s *c, u32 key);
void fn_1_23E7C(struct MotVec_s *vec, struct MotEnt_s *pos, s32 n, struct MotEnt_s *val);
struct MotVec_s *fn_1_244B4(struct MotVec_s *v, s16 del);
void fn_1_24540(struct MotVec_s *v);
void fn_1_2459C(MT *r, u32 seed); /* 0x2459C size 0x74 guess */
void fn_1_24610(MT *r, u32 *key, u32 len);
u32 fn_1_247D4(MT *r);
u32 fn_1_24960(MT *r); /* 0x24960 size 0x198 guess */
f32 fn_1_24AF8(MT *r); /* 0x24AF8 size 0x1C4 guess */
f32 fn_1_24CBC(MT *r);
f32 fn_1_24E80(MT *r);
f64 fn_1_25054(MT *r);
f32 fn_1_253CC(MT *r); /* 0x253CC size 0x1D0 guess */
void *fn_1_2559C(void *p, s32 slot, s32 arg);
struct CharObj_s *fn_1_25604(struct CharObj_s *p, s16 del);
void fn_1_2565C(s32 *p, s32 v);
s32 fn_1_25664(INSLOT *inp);
s16 fn_1_256CC(struct InSlot_s *p);
s16 fn_1_256E8(void *p);
s32 fn_1_25704(INSLOT *inp); /* 0x25704 size 0x2C: slot is a COM player */
s16 fn_1_25730(void *p);
void fn_1_2574C(s32 *self, s32 type, s32 time);
s32 fn_1_2581C(void);
u16 fn_1_259D4(void *p);
u16 fn_1_25A84(void *p);
u16 fn_1_25B34(void *p);
f32 fn_1_25BE4(void *p);
f32 fn_1_25CAC(void *p);
f32 fn_1_25D74(void *p);
f32 fn_1_25E3C(void *p);
f32 fn_1_25F04(void *p);
f32 fn_1_25FCC(void *p);
u8 fn_1_26094(void *p); /* 0x26094 size 0xAC guess */
u8 fn_1_26140(void *p); /* 0x26140 size 0xAC guess */
u8 fn_1_261EC(void *p); /* 0x261EC size 0xAC guess */
u16 fn_1_26298(void *p); /* 0x26298 size 0xAC guess */
u16 fn_1_26344(void *p); /* 0x26344 size 0xAC guess */
f32 fn_1_263F0(struct CharObj_s *o); /* 0x263F0 size 0x50 guess */
void fn_1_26440(u8 v);
void fn_1_26450(S16VEC *v, u32 n, u16 *valp);
void RandSeed(u32 seed); /* 0x2654C size 0x30 guess */
u32 RandNext(void); /* 0x2657C size 0x28 guess */
s32 RandMod(s32 n); /* 0x265A4 size 0x5C guess */
f32 fn_1_26600(void); /* 0x26600 size 0x28 guess */
f32 fn_1_26628(f32 af1); /* 0x26628 size 0x38 guess */
f32 fn_1_26660(f32 af1, f32 af2); /* 0x26660 size 0x50 guess */
void fn_1_266B0(void);
OSPriority ThreadCurrentPriority(void); /* 0x271C8 size 0x24 guess */
void *fn_1_271EC(void *thread, u32 stackSize); /* 0x271EC size 0x7C guess */
void *fn_1_27268(void **thisP, s16 del); /* 0x27268 size 0x64 guess */
u8 ThreadIsTerminated(void *thread); /* 0x272CC size 0x48 guess */
s32 ThreadResume(void *thread, s32 arg);
void *ThreadEntry(void *obj); /* 0x273F8 size 0x5C guess */
void *fn_1_27454(void *t, void *func, void *arg, u32 stackSize, s32 prio, u16 attr); /* 0x27454 size 0x88 guess */
void *fn_1_274DC(void *t, void *func, void *arg, u32 *stack, u32 stackSize, s32 prio, u16 attr); /* 0x274DC size 0x7C guess */
void fn_1_27558(void *t, void *func, void *arg, u32 *stack, s32 stackWords, s32 prio, u16 attr); /* 0x27558 size 0xC4 guess */
void *fn_1_2761C(OSThread *t, s16 del); /* 0x2761C size 0x118 guess */
u32 fn_1_27734(OSThread *t); /* 0x27734 size 0xA0 guess */
s32 fn_1_277D4(u32 *buf, s32 mode); /* 0x277D4 size 0x74 guess */
void fn_1_27848(u32 *stack, s32 words); /* 0x27848 size 0x4C guess */
void *fn_1_27894(void *t, s32 kind); /* 0x27894 size 0x98 guess */
void *fn_1_2792C(MGTIMER **thisP, s16 del); /* 0x2792C size 0x54 guess */
void fn_1_27980(MGTIMER **t, s32 maxTime, s32 endTime, s32 recordTime);
s32 fn_1_279C8(void *t); /* 0x279C8 size 0x30 guess */
void fn_1_279F8(void *t, f32 x, f32 y); /* 0x279F8 size 0x40 guess */
void fn_1_27A38(void *t, s32 xIdx, s32 yIdx); /* 0x27A38 size 0xB0 guess */
void fn_1_27AE8(void *t, f32 *x, f32 *y); /* 0x27AE8 size 0x40 guess */
void fn_1_27B28(MGTIMER **t, s32 onType);
void fn_1_27BAC(void *t); /* 0x27BAC size 0x30 guess */
void fn_1_27BDC(MGTIMER **t); /* 0x27BDC size 0x2C guess */
void fn_1_27C08(void *t); /* 0x27C08 size 0x30 guess */
void fn_1_27C38(void *t); /* 0x27C38 size 0x3C guess */
u8 fn_1_27C74(MGTIMER **t);
void fn_1_27CB4(void *t, s32 recordTime); /* 0x27CB4 size 0x4C guess */
void fn_1_27D00(void *t, u8 r, u8 g, u8 b); /* 0x27D00 size 0x48 guess */

#endif
